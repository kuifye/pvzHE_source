/* Minimal implementations of the psp2/Sce* symbols the unmodified game source
 * references, plus an fopen redirection so save files and data-pack paths
 * (ux0:data/PVZH/...) land inside the PC data directory.
 *
 * Threading and file I/O are REAL here (not stubs): the audio mixer thread
 * (audio.c) and the MP3 file reader (audio_bgm.c) depend on them, so sound
 * cannot work without real threads and real sceIoOpen/Read/Lseek/Close. */

#include "pc_path.h"
#include <psp2/kernel/sysmem.h>
#include "psp2/io/stat.h"
#include "psp2/io/fcntl.h"
#include "psp2/kernel/processmgr.h"
#include "psp2/display.h"
#include "psp2/power.h"
#include "psp2/ctrl.h"
#include "psp2/touch.h"
#include "psp2/kernel/threadmgr.h"
#include "psp2/sysmodule.h"

#include <stdio.h>
#include <time.h>
#include <stdint.h>
#include <string.h>

#include <sys/stat.h>
#include <sys/types.h>

#include <SDL2/SDL.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

/* ---- psp2/kernel/processmgr ---- */
unsigned long long sceKernelGetProcessTimeWide(void) {
    struct timespec ts;
#if defined(CLOCK_MONOTONIC)
    clock_gettime(CLOCK_MONOTONIC, &ts);
#else
    clock_gettime(CLOCK_REALTIME, &ts);
#endif
    return (unsigned long long)ts.tv_sec * 1000000ULL + (unsigned long long)ts.tv_nsec / 1000ULL;
}
void sceKernelExitProcess(int status) { exit(status); }

/* ---- psp2/display ---- */
void sceDisplayWaitVblankStart(void) { /* SDL present already vsyncs */ }

/* ---- psp2/power ---- */
int scePowerSetArmClockFrequency(int f) { (void)f; return 0; }
int scePowerSetBusClockFrequency(int f) { (void)f; return 0; }

/* ---- psp2/ctrl & touch (no-ops; input is driven by SDL in pc_input.c) ---- */
int sceCtrlSetSamplingMode(int mode) { (void)mode; return 0; }
int sceCtrlPeekBufferPositive(int port, SceCtrlData *pad, int count) {
    (void)port; (void)pad; (void)count; return 0;
}
int sceTouchSetSamplingState(int port, int state) { (void)port; (void)state; return 0; }
int sceTouchPeek(int port, SceTouchData *p, int n) { (void)port; (void)p; (void)n; return 0; }

/* ---- psp2/io/stat ---- */
int sceIoGetstat(const char *file, SceIoStat *st) {
    char buf[2048];
    const char *p = pc_resolve_path(file, buf, sizeof(buf));
    struct stat s;
    (void)st;
    return (stat(p, &s) == 0) ? 0 : -1;
}

/* ---- psp2/io/fcntl: real file I/O (used by audio_bgm.c to read MP3s) ---- */

#define IO_FD_MAX 64
static FILE *g_io_fds[IO_FD_MAX];
static int g_io_init = 0;

static void io_ensure_init(void) {
    if (!g_io_init) {
        memset(g_io_fds, 0, sizeof(g_io_fds));
        g_io_init = 1;
    }
}

static int make_dirs(const char *path) {
    char tmp[2048];
    strncpy(tmp, path, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = 0;
    int len = (int)strlen(tmp);
    for (int i = 1; i < len; i++) {
        if (tmp[i] == '/') {
            tmp[i] = 0;
#ifdef _WIN32
            CreateDirectoryA(tmp, NULL);
#else
            mkdir(tmp, 0755);
#endif
            tmp[i] = '/';
        }
    }
#ifdef _WIN32
    if (CreateDirectoryA(tmp, NULL)) return 0;
    return (GetLastError() == ERROR_ALREADY_EXISTS) ? 0 : -1;
#else
    return mkdir(tmp, 0755);
#endif
}

int sceIoMkdir(const char *dir, int mode) {
    char buf[2048];
    const char *p = pc_resolve_path(dir, buf, sizeof(buf));
    (void)mode;
    return make_dirs(p);
}

SceUID sceIoOpen(const char *file, int flags, int mode) {
    char buf[2048];
    const char *p = pc_resolve_path(file, buf, sizeof(buf));
    (void)flags; (void)mode;

    io_ensure_init();
    FILE *fp = fopen(p, "rb");   /* the game only ever opens audio for read */
    if (!fp) return -1;

    for (int i = 0; i < IO_FD_MAX; i++) {
        if (g_io_fds[i] == NULL) {
            g_io_fds[i] = fp;
            return (SceUID)(i + 1);   /* fd 0 is "invalid"; return 1..N */
        }
    }
    fclose(fp);
    return -1;
}

int sceIoClose(SceUID fd) {
    io_ensure_init();
    if (fd < 1 || fd > IO_FD_MAX) return -1;
    FILE *fp = g_io_fds[fd - 1];
    if (!fp) return -1;
    g_io_fds[fd - 1] = NULL;
    fclose(fp);
    return 0;
}

int sceIoRead(SceUID fd, void *buf, SceSize size) {
    io_ensure_init();
    if (fd < 1 || fd > IO_FD_MAX) return -1;
    FILE *fp = g_io_fds[fd - 1];
    if (!fp) return -1;
    size_t n = fread(buf, 1, (size_t)size, fp);
    return (int)n;   /* Vita sceIoRead returns bytes read (>=0), -1 on error */
}

long long sceIoLseek(SceUID fd, long long offset, int whence) {
    io_ensure_init();
    if (fd < 1 || fd > IO_FD_MAX) return -1;
    FILE *fp = g_io_fds[fd - 1];
    if (!fp) return -1;

    int w = SEEK_SET;
    if (whence == SCE_SEEK_SET) w = SEEK_SET;
    /* other whence values not used by the game */
    if (fseek(fp, (long)offset, w) != 0) return -1;
    return (long long)ftell(fp);
}

/* ---- psp2/kernel/threadmgr: REAL threads + REAL mutexes (SDL2).
 *      audio.c spawns a mixer thread via sceKernelCreateThread + StartThread;
 *      that thread must actually run for sound to work. audio_bgm.c uses a
 *      mutex to pass play requests between the game thread and the mixer
 *      thread, so mutexes must be real too (no-op would race). ---- */

#define THREAD_MAX 16
#define MUTEX_MAX 32
static SDL_Thread *g_threads[THREAD_MAX];
static SceKernelThreadEntry g_thread_entry[THREAD_MAX];
static char g_thread_name[THREAD_MAX][32];

static SDL_mutex *g_mutex[MUTEX_MAX];

/* SDL_Thread runs `int f(void*)`; Vita entry is `int f(SceSize, void*)`. */
typedef struct {
    SceKernelThreadEntry entry;
    SceSize args;
    void *argp;
} ThreadCtx;

static int thread_wrapper(void *p) {
    ThreadCtx *c = (ThreadCtx *)p;
    int rc = c->entry(c->args, c->argp);
    free(c);
    return rc;
}

SceUID sceKernelCreateMutex(const char *name, int attr, int prio, void *opt) {
    (void)name; (void)attr; (void)prio; (void)opt;
    for (int i = 0; i < MUTEX_MAX; i++) {
        if (g_mutex[i] == NULL) {
            g_mutex[i] = SDL_CreateMutex();
            return (SceUID)(i + 1);
        }
    }
    return -1;
}
int sceKernelLockMutex(SceUID mutex, int count, void *dummy) {
    (void)count; (void)dummy;
    if (mutex < 1 || mutex > MUTEX_MAX || !g_mutex[mutex - 1]) return -1;
    return SDL_LockMutex(g_mutex[mutex - 1]);
}
int sceKernelUnlockMutex(SceUID mutex, int count) {
    (void)count;
    if (mutex < 1 || mutex > MUTEX_MAX || !g_mutex[mutex - 1]) return -1;
    return SDL_UnlockMutex(g_mutex[mutex - 1]);
}
int sceKernelDeleteMutex(SceUID mutex) {
    if (mutex < 1 || mutex > MUTEX_MAX || !g_mutex[mutex - 1]) return -1;
    SDL_DestroyMutex(g_mutex[mutex - 1]);
    g_mutex[mutex - 1] = NULL;
    return 0;
}

SceUID sceKernelCreateThread(const char *name, SceKernelThreadEntry entry,
                             int priority, int stackSize, int attr,
                             int affinity, void *opt) {
    (void)priority; (void)stackSize; (void)attr; (void)affinity; (void)opt;
    for (int i = 0; i < THREAD_MAX; i++) {
        if (g_thread_entry[i] == NULL) {
            g_thread_entry[i] = entry;
            g_threads[i] = NULL;
            strncpy(g_thread_name[i], name ? name : "thread", 31);
            g_thread_name[i][31] = 0;
            return (SceUID)(i + 1);
        }
    }
    return -1;
}

int sceKernelStartThread(SceUID thid, SceSize argSize, void *argp) {
    if (thid < 1 || thid > THREAD_MAX) return -1;
    int i = thid - 1;
    if (g_thread_entry[i] == NULL || g_threads[i] != NULL) return -1;

    ThreadCtx *ctx = (ThreadCtx *)malloc(sizeof(ThreadCtx));
    if (!ctx) return -1;
    ctx->entry = g_thread_entry[i];
    ctx->args  = argSize;
    ctx->argp  = argp;

    g_threads[i] = SDL_CreateThread(thread_wrapper, g_thread_name[i], ctx);
    if (!g_threads[i]) { free(ctx); return -1; }
    return 0;
}

int sceKernelWaitThreadEnd(SceUID thid, void *timeout, void *status) {
    (void)timeout; (void)status;
    if (thid < 1 || thid > THREAD_MAX) return -1;
    int i = thid - 1;
    if (g_threads[i] == NULL) return 0;   /* never started */
    SDL_WaitThread(g_threads[i], NULL);
    g_threads[i] = NULL;
    return 0;
}

int sceKernelDeleteThread(SceUID thid) {
    if (thid < 1 || thid > THREAD_MAX) return -1;
    int i = thid - 1;
    if (g_threads[i] != NULL) return -1;   /* still running; caller should wait */
    g_thread_entry[i] = NULL;
    return 0;
}

void sceKernelDelayThread(unsigned int usec) {
    SDL_Delay((usec + 999) / 1000);
}

/* ---- psp2/sysmodule ---- */
int sceSysmoduleLoadModule(int id) { (void)id; return 0; }

/* ---- fopen redirection: Vita-style paths -> data dir ---- */
FILE *__real_fopen(const char *path, const char *mode);
FILE *__wrap_fopen(const char *path, const char *mode) {
    char buf[2048];
    const char *m = pc_resolve_path(path, buf, sizeof(buf));
    return __real_fopen(m, mode);
}

/* ---- rename redirection: profile.c 的 .tmp -> 正式名 迁移也带 ux0: 前缀。
 * 不重定向的话 Windows 上 rename 拿到 "ux0:data/..." 直接失败，
 * profile_init 迁移中断 -> profile_ready()=0 -> 菜单报「玩家档案读取失败」。 */
int __real_rename(const char *from, const char *to);
int __wrap_rename(const char *from, const char *to) {
    char a[2048], b[2048];
    const char *fa = pc_resolve_path(from, a, sizeof(a));
    const char *fb = pc_resolve_path(to, b, sizeof(b));
    int r = __real_rename(fa, fb);
#ifdef _WIN32
    /* Windows 的 rename 不覆盖已存在的目标；迁移只在目标缺失时发生，
     * 但并发/残留文件会让它走到这一步，此时先删旧再试一次。 */
    if (r != 0) { remove(fb); r = __real_rename(fa, fb); }
#endif
    return r;
}

int __real_remove(const char *path);
int __wrap_remove(const char *path) {
    char buf[2048];
    return __real_remove(pc_resolve_path(path, buf, sizeof(buf)));
}

/* PC shim for the Vita free-memory probe. Fixed model numbers keep the
 * admission gates open; they are not host measurements. */
int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo *info) {
    if (!info) return -1;
    info->size_user   = 400 * 1024 * 1024;
    info->size_cdram  = 112 * 1024 * 1024;
    info->size_phycont=  64 * 1024 * 1024;
    return 0;
}
int sceKernelGetMemBlockInfoByAddr(void *ptr, SceKernelMemBlockInfo *info) {
    (void)ptr; (void)info;
    return -1;
}
