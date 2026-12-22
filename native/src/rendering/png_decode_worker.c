#include "png_decode_worker.h"

#if defined(PVZ_VITA_BUILD) && defined(PVZ_PNG_DECODE_WORKER)

#include "../animation/animation_data_path.h"
#include "../animation/sprite_pack.h"
#include <psp2/io/fcntl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WORKER_QUEUE   24
/* One finished page is at most 1 MiB (pak limit 2048x2048, measured p99 =
 * 1 MiB), so 16 slots cap the idle ring at ~16 MiB worst case and ~2 MiB
 * typical. Eight slots were routinely recycled within two frames, throwing
 * away results the render thread still wanted. */
#define WORKER_DONE    16
#define WORKER_STACK    0x20000
/* Vita uses the opposite convention to the PSP: a SMALLER number is a HIGHER
 * priority. The main and audio threads both run at 0x10000100, so the decoder
 * must sit above that value to stay below them. The previous 0x10000090 was
 * 0x70 higher than the main thread and preempted the very thread it exists to
 * unblock. */
#define WORKER_PRIORITY 0x10000140
#define WORKER_KEY_MAX  160
#define WORKER_REL_MAX  144
#define WORKER_FILE_MAX (16u * 1024u * 1024u)
/* PNG_COLOR_TYPE_PALETTE, spelled out so this file needs no libpng header. */
#define WORKER_COLOR_PALETTE 3
#define WORKER_RETRY_US 2000000ULL

typedef struct {
    char key[WORKER_KEY_MAX];
    char relative[WORKER_REL_MAX];
    unsigned char packed, cancelled;
} PngJob;

typedef struct {
    char key[WORKER_KEY_MAX];
    PngCpuImage image;
    int not_indexed, valid;
    unsigned seq;
} PngDone;

static PngJob g_jobs[WORKER_QUEUE];
static unsigned g_job_head, g_job_count;
static PngDone g_done[WORKER_DONE];
static unsigned g_done_seq;

static SceUID g_thread = -1;
static SpritePackReader *g_reader;
static SceKernelLwMutexWork g_lock;
static SceKernelLwCondWork g_cond;
/* Lifecycle and retry scheduling are owned by the render thread. */
static unsigned long long g_start_retry_at, g_reader_retry_at;

static volatile int g_running;
static volatile int g_stop;
static char g_active_key[WORKER_KEY_MAX];
static int g_cancel_active;

static unsigned g_submitted, g_decoded, g_dropped, g_cancelled, g_not_indexed;
static unsigned long long g_decode_us, g_decode_max_us;

static void *worker_read_file(const char *relative, size_t *length) {
    char full[160];
    if (!animation_data_path(full, sizeof(full), relative)) return NULL;
    SceUID fd = sceIoOpen(full, SCE_O_RDONLY, 0);
    if (fd < 0) return NULL;
    SceOff size = sceIoLseek(fd, 0, SCE_SEEK_END);
    if (size <= 0 || (unsigned long long)size > WORKER_FILE_MAX) {
        sceIoClose(fd);
        return NULL;
    }
    sceIoLseek(fd, 0, SCE_SEEK_SET);
    void *buffer = malloc((size_t)size);
    if (!buffer) {
        sceIoClose(fd);
        return NULL;
    }
    int got = sceIoRead(fd, buffer, (SceSize)size);
    sceIoClose(fd);
    if (got != (int)size) {
        free(buffer);
        return NULL;
    }
    *length = (size_t)size;
    return buffer;
}

static void worker_handle(const PngJob *job, SpritePackReader *reader) {
    size_t length = 0;
    void *bytes = NULL;
    int status = PNG_CPU_DECODE_ERROR;
    if (job->packed && reader) {
        /* The pak index stores no colour type, so a 26-byte IHDR read decides
         * whether this page is even a P8 candidate. Without it every RGBA8
         * page was read in full (up to 1 MiB) only to be rejected here. */
        int color = sprite_pack_reader_color(reader, job->relative);
        if (color == WORKER_COLOR_PALETTE)
            bytes = sprite_pack_reader_read(reader, job->relative, &length);
        else if (color >= 0)
            status = PNG_CPU_DECODE_NOT_INDEXED;
    } else {
        bytes = worker_read_file(job->relative, &length);
    }

    PngCpuImage image;
    memset(&image, 0, sizeof(image));
    unsigned long long started = sceKernelGetProcessTimeWide();
    if (bytes) status = png_cpu_decode_indexed(bytes, length, &image);
    unsigned long long elapsed = sceKernelGetProcessTimeWide() - started;
    free(bytes);

    if (status == PNG_CPU_DECODE_ERROR) {
        /* Nothing decoded: the page is missing from the pack, the read
         * failed, or libpng rejected it. Stay silent so the render thread
         * takes its original path and keeps the exact same negative-cache
         * and retry behaviour; a synthetic empty result would be mistaken
         * for a decode failure and change those counters. */
        png_cpu_image_free(&image);
        sceKernelLockLwMutex(&g_lock, 1, NULL);
        if (!strcmp(g_active_key, job->key)) {
            g_active_key[0] = 0;
            g_cancel_active = 0;
        }
        ++g_dropped;
        sceKernelUnlockLwMutex(&g_lock, 1);
        return;
    }

    PngCpuImage evicted;
    memset(&evicted, 0, sizeof(evicted));

    sceKernelLockLwMutex(&g_lock, 1, NULL);
    int cancelled_now = job->cancelled;
    if (!strcmp(g_active_key, job->key)) {
        if (g_cancel_active) cancelled_now = 1;
        g_active_key[0] = 0;
        g_cancel_active = 0;
    }
    if (g_stop || cancelled_now) {
        ++g_dropped;
        sceKernelUnlockLwMutex(&g_lock, 1);
        png_cpu_image_free(&image);
        return;
    }
    PngDone *slot = NULL;
    for (unsigned i = 0; i < WORKER_DONE; ++i)
        if (!g_done[i].valid) { slot = &g_done[i]; break; }
    if (!slot) {
        slot = &g_done[0];
        for (unsigned i = 1; i < WORKER_DONE; ++i)
            if (g_done[i].seq < slot->seq) slot = &g_done[i];
        evicted = slot->image;
        memset(&slot->image, 0, sizeof(slot->image));
        slot->valid = 0;
        ++g_dropped;
    }
    memset(slot, 0, sizeof(*slot));
    snprintf(slot->key, sizeof(slot->key), "%s", job->key);
    slot->image = image;
    memset(&image, 0, sizeof(image));
    slot->not_indexed = status == PNG_CPU_DECODE_NOT_INDEXED;
    slot->valid = 1;
    slot->seq = ++g_done_seq;
    if (status == PNG_CPU_DECODE_OK) {
        ++g_decoded;
        g_decode_us += elapsed;
        if (elapsed > g_decode_max_us) g_decode_max_us = elapsed;
    } else if (status == PNG_CPU_DECODE_NOT_INDEXED) {
        ++g_not_indexed;
    } else {
        ++g_dropped;
    }
    sceKernelUnlockLwMutex(&g_lock, 1);
    png_cpu_image_free(&evicted);
}

static int worker_entry(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    for (;;) {
        sceKernelLockLwMutex(&g_lock, 1, NULL);
        while (!g_stop && g_job_count == 0) sceKernelWaitLwCond(&g_cond, NULL);
        if (g_stop) {
            sceKernelUnlockLwMutex(&g_lock, 1);
            break;
        }
        PngJob job = g_jobs[g_job_head];
        g_job_head = (g_job_head + 1) % WORKER_QUEUE;
        --g_job_count;
        snprintf(g_active_key, sizeof(g_active_key), "%s", job.key);
        g_cancel_active = 0;
        SpritePackReader *reader = g_reader;
        sceKernelUnlockLwMutex(&g_lock, 1);
        worker_handle(&job, reader);
    }
    return sceKernelExitThread(0);
}

/* Only before thread start or after join. No queue can still use the reader. */
static void worker_release_resources(void) {
    if (g_thread >= 0) sceKernelDeleteThread(g_thread);
    g_thread = -1;
    if (g_reader) sprite_pack_reader_close(g_reader);
    g_reader = NULL;
    g_reader_retry_at = 0;
    sceKernelDeleteLwCond(&g_cond);
    sceKernelDeleteLwMutex(&g_lock);
}

static int worker_try_start(void) {
    if (sceKernelCreateLwMutex(&g_lock, "pvz_png_dec_mtx", 0, 0, NULL) < 0) return 0;
    if (sceKernelCreateLwCond(&g_cond, "pvz_png_dec_cond", 0, &g_lock, NULL) < 0) {
        sceKernelDeleteLwMutex(&g_lock);
        return 0;
    }
    /* Opened on the render thread: open_pack() is not reentrant, and the
     * worker then owns this handle for exclusive fseek/fread use. */
    g_reader = sprite_pack_reader_open();
    memset(g_jobs, 0, sizeof(g_jobs));
    memset(g_done, 0, sizeof(g_done));
    g_job_head = g_job_count = 0;
    g_done_seq = 0;
    g_active_key[0] = 0;
    g_cancel_active = 0;
    g_stop = 0;
    g_submitted = g_decoded = g_dropped = g_cancelled = g_not_indexed = 0;
    g_decode_us = g_decode_max_us = 0;
    g_thread = sceKernelCreateThread("pvz_png_dec", worker_entry, WORKER_PRIORITY,
                                     WORKER_STACK, 0,
                                     SCE_KERNEL_THREAD_CPU_AFFINITY_MASK_DEFAULT, NULL);
    if (g_thread < 0 || sceKernelStartThread(g_thread, 0, NULL) < 0) {
        worker_release_resources();
        return 0;
    }
    g_running = 1;
    return 1;
}

void png_decode_worker_start(void) {
    if (g_running) return;
    /* One delayed retry per explicit start. Persistent failure stays on
     * synchronous decode until the next explicit start or cache restart. */
    g_start_retry_at = worker_try_start() ? 0 :
                       sceKernelGetProcessTimeWide() + WORKER_RETRY_US;
}

/* Render-thread only. sprite_pack_reader_open() runs open_pack(), which
 * mutates global pack state and is not reentrant, so the worker must never
 * call it itself. Opening once in start() was not enough: if the pack was not
 * mounted yet, g_reader stayed NULL forever and every job fell through to the
 * loose-file path, which does not exist in a compact pack (100% misses). */
void png_decode_worker_ensure_reader(void) {
    if (!g_running) {
        if (g_start_retry_at && sceKernelGetProcessTimeWide() >= g_start_retry_at) {
            g_start_retry_at = 0;
            (void)worker_try_start();
        }
        return;
    }
    if (g_reader || sceKernelGetProcessTimeWide() < g_reader_retry_at) return;
    /* Do not hold the queue lock during fopen/index I/O. A worker that
     * already took a NULL snapshot will finish that job on the loose path. */
    SpritePackReader *reader = sprite_pack_reader_open();
    if (!reader) {
        g_reader_retry_at = sceKernelGetProcessTimeWide() + WORKER_RETRY_US;
        return;
    }
    sceKernelLockLwMutex(&g_lock, 1, NULL);
    g_reader = reader;
    sceKernelUnlockLwMutex(&g_lock, 1);
}

void png_decode_worker_stop(void) {
    g_start_retry_at = 0;
    if (!g_running) return;
    g_running = 0;
    sceKernelLockLwMutex(&g_lock, 1, NULL);
    g_stop = 1;
    sceKernelSignalLwCondAll(&g_cond);
    sceKernelUnlockLwMutex(&g_lock, 1);
    if (g_thread >= 0) {
        int state = 0;
        sceKernelWaitThreadEnd(g_thread, &state, NULL);
    }
    for (unsigned i = 0; i < WORKER_DONE; ++i) {
        if (!g_done[i].valid) continue;
        png_cpu_image_free(&g_done[i].image);
        g_done[i].valid = 0;
    }
    g_job_count = 0;
    g_job_head = 0;
    g_active_key[0] = 0;
    worker_release_resources();
}

int png_decode_worker_running(void) { return g_running; }

void png_decode_worker_submit(const char *key, const char *relative, int packed) {
    if (!g_running || !key || !relative) return;
    if (strlen(key) >= WORKER_KEY_MAX || strlen(relative) >= WORKER_REL_MAX) return;
    sceKernelLockLwMutex(&g_lock, 1, NULL);
    int dup = !strcmp(g_active_key, key);
    if (!dup)
        for (unsigned i = 0; i < g_job_count; ++i) {
            unsigned at = (g_job_head + i) % WORKER_QUEUE;
            if (!strcmp(g_jobs[at].key, key)) { dup = 1; break; }
        }
    if (!dup)
        for (unsigned i = 0; i < WORKER_DONE; ++i)
            if (g_done[i].valid && !strcmp(g_done[i].key, key)) { dup = 1; break; }
    if (dup) {
        sceKernelUnlockLwMutex(&g_lock, 1);
        return;
    }
    if (g_job_count == WORKER_QUEUE) {
        /* Drop the oldest unstarted job; it is the least likely to still be
         * wanted, and dropping it here keeps submit O(1). */
        g_jobs[g_job_head].cancelled = 1;
        g_job_head = (g_job_head + 1) % WORKER_QUEUE;
        --g_job_count;
        ++g_dropped;
    }
    unsigned at = (g_job_head + g_job_count) % WORKER_QUEUE;
    memset(&g_jobs[at], 0, sizeof(g_jobs[at]));
    snprintf(g_jobs[at].key, sizeof(g_jobs[at].key), "%s", key);
    snprintf(g_jobs[at].relative, sizeof(g_jobs[at].relative), "%s", relative);
    g_jobs[at].packed = packed ? 1 : 0;
    ++g_job_count;
    ++g_submitted;
    /* Signal while still holding the mutex: the worker checks the count and
     * waits atomically, so a signal outside the lock could be missed. */
    sceKernelSignalLwCondAll(&g_cond);
    sceKernelUnlockLwMutex(&g_lock, 1);
}

void png_decode_worker_cancel(const char *key) {
    if (!g_running || !key) return;
    sceKernelLockLwMutex(&g_lock, 1, NULL);
    for (unsigned i = 0; i < g_job_count; ++i) {
        unsigned at = (g_job_head + i) % WORKER_QUEUE;
        if (!strcmp(g_jobs[at].key, key)) {
            g_jobs[at].cancelled = 1;
            ++g_cancelled;
            break;
        }
    }
    if (!strcmp(g_active_key, key) && !g_cancel_active) {
        g_cancel_active = 1;
        ++g_cancelled;
    }
    sceKernelUnlockLwMutex(&g_lock, 1);
}

int png_decode_worker_take(const char *key, PngCpuImage *out, int *not_indexed) {
    if (!g_running || !key || !out) return 0;
    int found = 0;
    sceKernelLockLwMutex(&g_lock, 1, NULL);
    for (unsigned i = 0; i < WORKER_DONE; ++i) {
        PngDone *d = &g_done[i];
        if (!d->valid || strcmp(d->key, key)) continue;
        *out = d->image;
        if (not_indexed) *not_indexed = d->not_indexed;
        memset(&d->image, 0, sizeof(d->image));
        d->valid = 0;
        found = 1;
        break;
    }
    sceKernelUnlockLwMutex(&g_lock, 1);
    return found;
}

int png_decode_worker_wait(const char *key, PngCpuImage *out, int *not_indexed,
                           unsigned long long timeout_us) {
    if (!g_running || !key || !out) return 0;
    if (png_decode_worker_take(key, out, not_indexed)) return 1;
    sceKernelLockLwMutex(&g_lock, 1, NULL);
    int pending = !strcmp(g_active_key, key);
    if (!pending)
        for (unsigned i = 0; i < g_job_count; ++i) {
            unsigned at = (g_job_head + i) % WORKER_QUEUE;
            if (!strcmp(g_jobs[at].key, key)) { pending = 1; break; }
        }
    unsigned depth = g_job_count;
    sceKernelUnlockLwMutex(&g_lock, 1);
    if (!pending) return 0;
    /* A backed-up queue means this page is not what the worker is about to
     * finish, so waiting would only burn prepare() budget. */
    if (depth > 4) return 0;
    /* One yield, not a poll loop. A page needs 5-15 ms to decode while the
     * thread quantum on Vita is about 1 ms, so a second and third poll can
     * never succeed; they only eat the 5 ms prepare() window that this whole
     * worker exists to protect. */
    sceKernelDelayThread((SceUInt)timeout_us);
    return png_decode_worker_take(key, out, not_indexed);
}

void png_decode_worker_stats(unsigned *submitted, unsigned *decoded,
                             unsigned *dropped, unsigned *cancelled,
                             unsigned *not_indexed, unsigned *queue_depth,
                             unsigned long long *decode_us,
                             unsigned long long *decode_max_us) {
    if (g_running) sceKernelLockLwMutex(&g_lock, 1, NULL);
    if (submitted) *submitted = g_submitted;
    if (decoded) *decoded = g_decoded;
    if (dropped) *dropped = g_dropped;
    if (cancelled) *cancelled = g_cancelled;
    if (not_indexed) *not_indexed = g_not_indexed;
    if (queue_depth) *queue_depth = g_job_count;
    if (decode_us) *decode_us = g_decode_us;
    if (decode_max_us) *decode_max_us = g_decode_max_us;
    if (g_running) sceKernelUnlockLwMutex(&g_lock, 1);
}

#else

void png_decode_worker_start(void) {}
void png_decode_worker_ensure_reader(void) {}
void png_decode_worker_stop(void) {}
int  png_decode_worker_running(void) { return 0; }
void png_decode_worker_submit(const char *key, const char *relative, int packed) {
    (void)key; (void)relative; (void)packed;
}
void png_decode_worker_cancel(const char *key) { (void)key; }
int png_decode_worker_take(const char *key, PngCpuImage *out, int *not_indexed) {
    (void)key; (void)out; (void)not_indexed;
    return 0;
}
int png_decode_worker_wait(const char *key, PngCpuImage *out, int *not_indexed,
                           unsigned long long timeout_us) {
    (void)key; (void)out; (void)not_indexed; (void)timeout_us;
    return 0;
}
void png_decode_worker_stats(unsigned *submitted, unsigned *decoded,
                             unsigned *dropped, unsigned *cancelled,
                             unsigned *not_indexed, unsigned *queue_depth,
                             unsigned long long *decode_us,
                             unsigned long long *decode_max_us) {
    if (submitted) *submitted = 0;
    if (decoded) *decoded = 0;
    if (dropped) *dropped = 0;
    if (cancelled) *cancelled = 0;
    if (not_indexed) *not_indexed = 0;
    if (queue_depth) *queue_depth = 0;
    if (decode_us) *decode_us = 0;
    if (decode_max_us) *decode_max_us = 0;
}

#endif
