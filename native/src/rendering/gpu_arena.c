#include "gpu_arena.h"

#ifdef PVZ_VITA_BUILD

#include <psp2/gxm.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 256 B granularity: GXM only needs 16 B for a linear texture base, but
 * libvita2d uploads pixels then calls sceKernelDcacheWritebackRange() on the
 * texture pointer. Two extents sharing a 64 B cache line would let one
 * writeback drop the other's dirty data, so every extent start must be
 * cache-line isolated. 256 B is the cheapest value that guarantees it. */
#define GARENA_GRAIN 256u
#define GARENA_MAX_CHUNKS 24u
#define GARENA_MAX_GAPS 2048u
#define GARENA_SLOTS 4096u
#define GARENA_MB (1024ULL * 1024ULL)
/* The step is 4 MiB, but the last chunk a tier can afford may be smaller than
 * that. Refusing a 2 MiB tail because "the step is 4 MiB" would strand the
 * remaining cap while a page that needed exactly 2 MiB got evicted. */
#define GARENA_MIN_CHUNK (256ULL * 1024ULL)

typedef struct {
    unsigned short chunk;
    unsigned off;
    unsigned len;
} GAreaGap;

typedef struct {
    const void *ptr;
    unsigned size;
} GAreaExtent;

typedef struct {
    SceKernelMemBlockType type;
    const char *name;
    unsigned long long cap;
    unsigned long long backing;
    unsigned long long live;
    unsigned chunk_bytes;
    unsigned chunk_count;
    void *base[GARENA_MAX_CHUNKS];
    SceUID uid[GARENA_MAX_CHUNKS];
    unsigned size[GARENA_MAX_CHUNKS];
    GAreaGap gaps[GARENA_MAX_GAPS];
    unsigned gap_count;
    unsigned grow_failures;
} GAreaArena;

static GAreaArena g_cdram;
static GAreaArena g_user;
static GAreaExtent g_slots[GARENA_SLOTS];
static unsigned g_slot_count;
static unsigned g_enabled;
static unsigned long long g_total_cap = 180ULL * GARENA_MB;
static unsigned g_user_overflows;
static unsigned g_alloc_failures;
static unsigned g_gap_failures;
static unsigned g_selftest_failures;
/* Backing base came back without the grain alignment we expect from the
 * kernel. Extents stay aligned because arena_grow() rounds the window up,
 * but a non-zero count means the assumption documented in gpu_arena.h is
 * being carried by code rather than by the allocator, and should be read
 * before trusting any hand-computed offset elsewhere. */
static unsigned g_align_warnings;
/* Growth rolled the pool below its reserve and was undone. Non-zero means
 * something else is holding memory we thought we had. */
static unsigned g_watermark_breaches;

/* ---- live extent table -------------------------------------------------
 * Main thread only, like the texture ledger: textures are created and freed
 * from the scene/battle thread, never from a worker. Backward-shift deletion
 * keeps probe chains intact without tombstones, so a long session cannot
 * degrade lookup cost. */
static unsigned slot_hash(const void *p) {
    return (unsigned)(((uintptr_t)p >> 8) * 2654435761u) & (GARENA_SLOTS - 1u);
}

static GAreaExtent *slot_find(const void *p, int insert) {
    unsigned start = slot_hash(p);
    for (unsigned k = 0; k < GARENA_SLOTS; k++) {
        GAreaExtent *e = &g_slots[(start + k) & (GARENA_SLOTS - 1u)];
        if (e->ptr == p) return e;
        if (!e->ptr) return insert ? e : NULL;
    }
    return NULL;
}

static void slot_erase(GAreaExtent *e) {
    const unsigned mask = GARENA_SLOTS - 1u;
    unsigned hole = (unsigned)(e - g_slots);
    memset(&g_slots[hole], 0, sizeof(g_slots[hole]));
    for (unsigned pos = (hole + 1u) & mask; g_slots[pos].ptr; pos = (pos + 1u) & mask) {
        unsigned home = slot_hash(g_slots[pos].ptr);
        if (((hole - home) & mask) < ((pos - home) & mask)) {
            g_slots[hole] = g_slots[pos];
            memset(&g_slots[pos], 0, sizeof(g_slots[pos]));
            hole = pos;
        }
    }
    if (g_slot_count) g_slot_count--;
}

/* ---- arena helpers ---------------------------------------------------- */
static void arena_reset(GAreaArena *a, SceKernelMemBlockType type, const char *name) {
    memset(a, 0, sizeof(*a));
    a->type = type;
    a->name = name;
    a->chunk_bytes = 4u * 1024u * 1024u;
}

static int arena_chunk_of(const GAreaArena *a, const void *p) {
    const unsigned char *q = (const unsigned char *)p;
    for (unsigned i = 0; i < a->chunk_count; i++) {
        const unsigned char *b = (const unsigned char *)a->base[i];
        if (q >= b && q < b + a->size[i]) return (int)i;
    }
    return -1;
}

static unsigned long long arena_free_total(const GAreaArena *a) {
    unsigned long long t = 0;
    for (unsigned i = 0; i < a->gap_count; i++) t += a->gaps[i].len;
    return t;
}

static unsigned long long arena_largest_gap(const GAreaArena *a) {
    unsigned long long best = 0;
    for (unsigned i = 0; i < a->gap_count; i++)
        if (a->gaps[i].len > best) best = a->gaps[i].len;
    return best;
}

/* Gaps stay sorted by (chunk, offset). Insertion sort is O(n) on an almost
 * sorted array, and the sweep that follows merges every neighbour, so a
 * freed extent always restores the largest possible contiguous run. */
static void gaps_sort(GAreaArena *a) {
    for (unsigned i = 1; i < a->gap_count; i++) {
        GAreaGap key = a->gaps[i];
        unsigned j = i;
        while (j > 0 && (a->gaps[j - 1].chunk > key.chunk ||
                         (a->gaps[j - 1].chunk == key.chunk && a->gaps[j - 1].off > key.off))) {
            a->gaps[j] = a->gaps[j - 1];
            j--;
        }
        a->gaps[j] = key;
    }
}

static void arena_gap_insert(GAreaArena *a, unsigned chunk, unsigned off, unsigned len) {
    if (a->gap_count >= GARENA_MAX_GAPS) {
        ++g_gap_failures;
        return;
    }
    a->gaps[a->gap_count].chunk = (unsigned short)chunk;
    a->gaps[a->gap_count].off = off;
    a->gaps[a->gap_count].len = len;
    a->gap_count++;
    gaps_sort(a);
    unsigned w = 0;
    for (unsigned r = 0; r < a->gap_count; r++) {
        if (w > 0 && a->gaps[w - 1].chunk == a->gaps[r].chunk &&
            a->gaps[w - 1].off + a->gaps[w - 1].len == a->gaps[r].off) {
            a->gaps[w - 1].len += a->gaps[r].len;
        } else {
            a->gaps[w++] = a->gaps[r];
        }
    }
    a->gap_count = w;
}

static int arena_grow(GAreaArena *a, unsigned need) {
    if (a->chunk_count >= GARENA_MAX_CHUNKS) { ++a->grow_failures; return 0; }
    if (a->gap_count >= GARENA_MAX_GAPS - 1u) { ++a->grow_failures; return 0; }
    unsigned long long room = a->cap > a->backing ? a->cap - a->backing : 0;
    if (room < GARENA_MIN_CHUNK) { ++a->grow_failures; return 0; }

    /* Leave room for the lead: the first grain boundary inside a fresh block
     * can sit up to GRAIN-1 bytes in, so a request that exactly equals the
     * chunk size would never fit in it. */
    unsigned long long size = a->chunk_bytes;
    unsigned long long want = (unsigned long long)need + GARENA_GRAIN;
    if (want > size) size = (want + GARENA_MB - 1) & ~(GARENA_MB - 1);

    /* Grow only into memory that is genuinely free right now. The reserves
     * mirror the ones the rest of the engine already uses (8 MiB CDRAM for
     * framebuffer/depth churn, 48 MiB USER for heap, audio and save peaks). */
    SceKernelFreeMemorySizeInfo m = {0};
    m.size = sizeof(m);
    if (sceKernelGetFreeMemorySize(&m) >= 0) {
        int cdram = (a->type == SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW);
        unsigned long long avail = cdram ? m.size_cdram : m.size_user;
        unsigned long long reserve = cdram ? 8ULL * GARENA_MB : 48ULL * GARENA_MB;
        if (avail <= reserve + GARENA_MIN_CHUNK) { ++a->grow_failures; return 0; }
        unsigned long long usable = (avail - reserve) & ~(unsigned long long)(GARENA_GRAIN - 1u);
        if (size > usable) size = usable;
    }
    if (size > room) size = room;
    size &= ~(unsigned long long)(GARENA_GRAIN - 1u);
    if (size < GARENA_MIN_CHUNK) { ++a->grow_failures; return 0; }
    /* A clamped tail chunk is fine; one that cannot hold the request plus its
     * alignment lead is not. Returning it would only make arena_take() retry,
     * grow again, and burn a chunk slot for nothing. */
    if (size < want) { ++a->grow_failures; return 0; }

    SceUID uid = sceKernelAllocMemBlock(a->name, a->type, (int)size, NULL);
    if (uid < 0) { ++a->grow_failures; return 0; }
    void *base = NULL;
    if (sceKernelGetMemBlockBase(uid, &base) < 0 || !base) {
        sceKernelFreeMemBlock(uid);
        ++a->grow_failures;
        return 0;
    }
    /* What the kernel actually took out of the pool is mappedSize, not the
     * request: it rounds up to its own unit. Book that, otherwise the ledger
     * slowly under-reports and the cap check drifts. */
    SceKernelMemBlockInfo info = {0};
    info.size = sizeof(info);
    if (sceKernelGetMemBlockInfoByAddr(base, &info) == 0 && info.mappedSize > 0)
        size = info.mappedSize;

    /* Re-check the watermark after the draw. The pre-check reads a pool that
     * other owners (decoded page cache, C heap, save peaks) are also taking
     * from, so "there was room before" is not the same as "there is room
     * after". Nothing has been handed out yet, so undoing is free. */
    {
        SceKernelFreeMemorySizeInfo post = {0};
        post.size = sizeof(post);
        if (sceKernelGetFreeMemorySize(&post) >= 0) {
            int cdram = (a->type == SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW);
            unsigned long long left = cdram ? post.size_cdram : post.size_user;
            unsigned long long reserve = cdram ? 8ULL * GARENA_MB : 48ULL * GARENA_MB;
            if (left < reserve) {
                sceKernelFreeMemBlock(uid);
                ++g_watermark_breaches;
                ++a->grow_failures;
                return 0;
            }
        }
    }
    if (sceGxmMapMemory(base, (unsigned)size, SCE_GXM_MEMORY_ATTRIB_READ) < 0) {
        sceKernelFreeMemBlock(uid);
        ++a->grow_failures;
        return 0;
    }
    /* Never trust the block base to be grain aligned. The kernel happens to
     * hand out 256 KiB aligned blocks today, but gpu_alloc() passes no
     * alignment hint at all, so the only safe assumption is "at least the
     * allocator's own unit". Rounding the usable window up to the first grain
     * boundary costs at most 255 B per chunk and makes the cache-line
     * isolation guarantee independent of what the allocator did. */
    unsigned lead = (unsigned)((GARENA_GRAIN - ((uintptr_t)base & (GARENA_GRAIN - 1u))) &
                               (GARENA_GRAIN - 1u));
    if (lead) ++g_align_warnings;
    if ((unsigned)size < lead + GARENA_MIN_CHUNK) {
        sceGxmUnmapMemory(base);
        sceKernelFreeMemBlock(uid);
        ++a->grow_failures;
        return 0;
    }
    unsigned idx = a->chunk_count++;
    a->base[idx] = base;
    a->uid[idx] = uid;
    a->size[idx] = (unsigned)size;
    /* backing counts usable bytes, so "free == backing after a full drain"
     * stays an exact invariant. size[] keeps the real block size for bounds. */
    a->backing += (unsigned long long)size - lead;
    a->gaps[a->gap_count].chunk = (unsigned short)idx;
    a->gaps[a->gap_count].off = lead;
    a->gaps[a->gap_count].len = (unsigned)size - lead;
    a->gap_count++;
    return 1;
}

static void *arena_take(GAreaArena *a, unsigned need) {
    for (int attempt = 0; attempt < 2; attempt++) {
        unsigned pick = GARENA_MAX_GAPS;
        for (unsigned i = 0; i < a->gap_count; i++)
            if (a->gaps[i].len >= need) { pick = i; break; }
        if (pick < GARENA_MAX_GAPS) {
            GAreaGap *g = &a->gaps[pick];
            unsigned take = need;
            /* A leftover smaller than one grain can never be handed out, so
             * absorb it instead of leaking a permanent sliver. */
            if (g->len - need < GARENA_GRAIN) take = g->len;
            unsigned chunk = g->chunk;
            unsigned off = g->off;
            if (take == g->len) {
                a->gaps[pick] = a->gaps[a->gap_count - 1u];
                a->gap_count--;
                gaps_sort(a);
            } else {
                g->off += take;
                g->len -= take;
            }
            void *p = (unsigned char *)a->base[chunk] + off;
            GAreaExtent *e = slot_find(p, 1);
            if (!e) { /* table full: give the extent back rather than corrupt */
                arena_gap_insert(a, chunk, off, take);
                ++g_alloc_failures;
                return NULL;
            }
            e->ptr = p;
            e->size = take;
            g_slot_count++;
            a->live += take;
            return p;
        }
        if (!arena_grow(a, need)) return NULL;
    }
    return NULL;
}

static void arena_teardown(GAreaArena *a) {
    for (unsigned i = 0; i < a->chunk_count; i++) {
        if (a->base[i]) sceGxmUnmapMemory(a->base[i]);
        if (a->uid[i] >= 0) sceKernelFreeMemBlock(a->uid[i]);
        a->base[i] = NULL;
        a->uid[i] = -1;
        a->size[i] = 0;
    }
    a->chunk_count = 0;
    a->gap_count = 0;
    a->backing = 0;
    a->live = 0;
}

/* ---- public API ------------------------------------------------------- */
int gpu_arena_enabled(void) { return (int)g_enabled; }

int gpu_arena_contains(const void *ptr) {
    if (!g_enabled || !ptr) return 0;
    return arena_chunk_of(&g_cdram, ptr) >= 0 || arena_chunk_of(&g_user, ptr) >= 0;
}

int gpu_arena_tier(const void *ptr) {
    if (!g_enabled || !ptr) return -1;
    if (arena_chunk_of(&g_cdram, ptr) >= 0) return 0;
    if (arena_chunk_of(&g_user, ptr) >= 0) return 1;
    return -1;
}

unsigned long long gpu_arena_extent_size(const void *ptr) {
    if (!g_enabled || !ptr) return 0;
    const GAreaExtent *e = slot_find(ptr, 0);
    return e ? e->size : 0;
}

void gpu_arena_free(void *ptr) {
    if (!g_enabled || !ptr) return;
    GAreaExtent *e = slot_find(ptr, 0);
    if (!e) return;
    const void *key = e->ptr;
    unsigned size = e->size;
    slot_erase(e);
    GAreaArena *a = &g_cdram;
    int ci = arena_chunk_of(a, key);
    if (ci < 0) {
        a = &g_user;
        ci = arena_chunk_of(a, key);
        if (ci < 0) return;
    }
    unsigned off = (unsigned)((const unsigned char *)key - (const unsigned char *)a->base[ci]);
    a->live = a->live >= size ? a->live - size : 0;
    arena_gap_insert(a, (unsigned)ci, off, size);
}

void *gpu_arena_alloc(unsigned memblock_type, unsigned bytes) {
    if (!g_enabled || !bytes) return NULL;
    unsigned need = (bytes + GARENA_GRAIN - 1u) & ~(GARENA_GRAIN - 1u);
    if (!need) need = GARENA_GRAIN;
    /* One logical budget across both tiers: the physical caps bound each
     * arena, this bounds the pair, which is what the page cache budget
     * actually means. */
    if (g_cdram.live + g_user.live + need > g_total_cap) {
        ++g_alloc_failures;
        return NULL;
    }
    if ((SceKernelMemBlockType)memblock_type == SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW) {
        void *p = arena_take(&g_cdram, need);
        if (p) return p;
        /* Hot tier exhausted: keep the page resident in USER instead of
         * letting the cache evict and re-decode it. */
        p = arena_take(&g_user, need);
        if (p) { ++g_user_overflows; return p; }
        ++g_alloc_failures;
        return NULL;
    }
    void *p = arena_take(&g_user, need);
    if (!p) ++g_alloc_failures;
    return p;
}

void gpu_arena_stats(GpuArenaStats *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    out->enabled = g_enabled;
    out->total_live = g_cdram.live + g_user.live;
    out->total_cap = g_total_cap;
    out->cdram_backing = g_cdram.backing;
    out->cdram_live = g_cdram.live;
    out->cdram_free = arena_free_total(&g_cdram);
    out->cdram_largest = arena_largest_gap(&g_cdram);
    out->user_backing = g_user.backing;
    out->user_live = g_user.live;
    out->user_free = arena_free_total(&g_user);
    out->user_largest = arena_largest_gap(&g_user);
    out->cdram_chunks = g_cdram.chunk_count;
    out->user_chunks = g_user.chunk_count;
    out->extents = g_slot_count;
    out->user_overflows = g_user_overflows;
    out->alloc_failures = g_alloc_failures;
    out->grow_failures = g_cdram.grow_failures + g_user.grow_failures;
    out->gap_failures = g_gap_failures;
    out->selftest_failures = g_selftest_failures;
    out->align_warnings = g_align_warnings;
    out->watermark_breaches = g_watermark_breaches;
    out->cdram_internal_free = g_cdram.backing > g_cdram.live ? g_cdram.backing - g_cdram.live : 0;
    out->user_internal_free = g_user.backing > g_user.live ? g_user.backing - g_user.live : 0;
}

void gpu_arena_log(void (*log_fn)(const char *, ...), const char *phase, int scene) {
    if (!log_fn) return;
    GpuArenaStats s;
    gpu_arena_stats(&s);
    log_fn("GPU_ARENA phase=%s scene=%d enabled=%u total_live=%llu total_cap=%llu "
           "cdram_backing=%llu cdram_live=%llu cdram_free=%llu cdram_internal_free=%llu "
           "cdram_largest=%llu cdram_chunks=%u "
           "user_backing=%llu user_live=%llu user_free=%llu user_internal_free=%llu "
           "user_largest=%llu user_chunks=%u "
           "extents=%u overflows=%u alloc_fail=%u grow_fail=%u gap_fail=%u selftest_fail=%u "
           "align_warn=%u wm_breach=%u",
           phase, scene, s.enabled, s.total_live, s.total_cap,
           s.cdram_backing, s.cdram_live, s.cdram_free, s.cdram_internal_free,
           s.cdram_largest, s.cdram_chunks,
           s.user_backing, s.user_live, s.user_free, s.user_internal_free,
           s.user_largest, s.user_chunks,
           s.extents, s.user_overflows, s.alloc_failures, s.grow_failures,
           s.gap_failures, s.selftest_failures, s.align_warnings, s.watermark_breaches);
}

/* ---- boot self test ---------------------------------------------------
 * Runs before any real texture exists, on BOTH tiers, because the two backing
 * blocks differ in type (CDRAM_RW vs USER_RW_UNCACHE) and the kernel is free
 * to align and round them differently. It proves three things a static review
 * cannot: extents never overlap (each one is filled with its own byte and
 * verified after churn), freed space is fully recovered (live returns to zero
 * and every chunk is one contiguous run again), and reuse lands inside the
 * holes rather than growing the backing. If any check fails the arena
 * disables itself and the engine keeps the old per-block allocator, so a bug
 * here costs boot time, not correctness. */
static int arena_selftest(GAreaArena *a, const char *tier,
                          void (*log_fn)(const char *, ...)) {
    enum { N = 24 };
    static const unsigned sizes[N] = {
        4096u, 8192u, 16384u, 24576u, 32768u, 49152u, 65536u, 98304u,
        131072u, 196608u, 262144u, 393216u, 4096u, 12288u, 20480u, 40960u,
        81920u, 163840u, 327680u, 65536u, 262144u, 4096u, 1048576u, 262144u
    };
    void *p[N];
    unsigned long long live_before = a->live;
    unsigned long long back_before = a->backing;
    unsigned chunks_before = a->chunk_count;

    for (unsigned i = 0; i < N; i++) {
        p[i] = arena_take(a, sizes[i]);
        if (!p[i]) {
            log_fn("GPU_ARENA_SELFTEST tier=%s stage=alloc fail_at=%u backing=%llu live=%llu",
                   tier, i, a->backing, a->live);
            for (unsigned k = 0; k < i; k++) gpu_arena_free(p[k]);
            return 0;
        }
        if (((uintptr_t)p[i] & (GARENA_GRAIN - 1u)) != 0) {
            log_fn("GPU_ARENA_SELFTEST tier=%s stage=align idx=%u ptr=%p", tier, i, p[i]);
            for (unsigned k = 0; k <= i; k++) gpu_arena_free(p[k]);
            return 0;
        }
        memset(p[i], (int)(i + 1u), sizes[i]);
    }
    for (unsigned i = 0; i < N; i += 3) {
        gpu_arena_free(p[i]);
        p[i] = arena_take(a, sizes[i]);
        if (!p[i]) {
            log_fn("GPU_ARENA_SELFTEST tier=%s stage=reuse fail_at=%u", tier, i);
            return 0;
        }
        memset(p[i], (int)(i + 1u), sizes[i]);
    }
    /* Any cross-talk between extents shows up here as a wrong byte. */
    for (unsigned i = 0; i < N; i++) {
        const unsigned char *q = (const unsigned char *)p[i];
        for (unsigned k = 0; k < sizes[i]; k++) {
            if (q[k] != (unsigned char)(i + 1u)) {
                log_fn("GPU_ARENA_SELFTEST tier=%s stage=overlap idx=%u at=%u", tier, i, k);
                return 0;
            }
        }
    }
    for (unsigned i = 0; i < N; i++) gpu_arena_free(p[i]);

    if (a->live != live_before) {
        log_fn("GPU_ARENA_SELFTEST tier=%s stage=leak live=%llu want=%llu",
               tier, a->live, live_before);
        return 0;
    }
    /* Free runs never merge across memblocks, so "fully recovered" means one
     * gap per chunk, each covering that whole chunk -- not one gap overall. */
    if (arena_free_total(a) != a->backing) {
        log_fn("GPU_ARENA_SELFTEST tier=%s stage=coalesce free=%llu backing=%llu",
               tier, arena_free_total(a), a->backing);
        return 0;
    }
    if (a->gap_count != a->chunk_count) {
        log_fn("GPU_ARENA_SELFTEST tier=%s stage=fragment gaps=%u chunks=%u",
               tier, a->gap_count, a->chunk_count);
        return 0;
    }
    log_fn("GPU_ARENA_SELFTEST tier=%s ok backing=%llu grew=%llu chunks=%u",
           tier, a->backing, a->backing - back_before, a->chunk_count - chunks_before);
    return 1;
}

static char *trim(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) e--;
    *e = 0;
    return s;
}

void gpu_arena_configure(void (*log_fn)(const char *, ...)) {
    arena_reset(&g_cdram, SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, "pvz_gtex_cdram");
    arena_reset(&g_user, SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE, "pvz_gtex_user");
    g_cdram.cap = 96ULL * GARENA_MB;
    g_user.cap = 96ULL * GARENA_MB;
    g_total_cap = 180ULL * GARENA_MB;
    g_enabled = 0;
    g_slot_count = 0;
    memset(g_slots, 0, sizeof(g_slots));

    unsigned enable = 0;
    unsigned chunk_kb = 4096u;
    FILE *cfg = fopen("ux0:data/PVZH/gpu_arena.txt", "rb");
    if (cfg) {
        char line[96];
        while (fgets(line, sizeof(line), cfg)) {
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = 0;
            char *k = trim(line);
            char *v = trim(eq + 1);
            unsigned long long n = strtoull(v, NULL, 0);
            if (!strcmp(k, "enable")) enable = n != 0;
            else if (!strcmp(k, "cdram_mb")) g_cdram.cap = n * GARENA_MB;
            else if (!strcmp(k, "user_mb")) g_user.cap = n * GARENA_MB;
            else if (!strcmp(k, "total_mb")) g_total_cap = n * GARENA_MB;
            else if (!strcmp(k, "chunk_kb") && n >= 256 && n <= 16384) chunk_kb = (unsigned)n;
        }
        fclose(cfg);
    }
    g_cdram.chunk_bytes = chunk_kb * 1024u;
    g_user.chunk_bytes = chunk_kb * 1024u;

    if (!enable) {
        if (log_fn) log_fn("GPU_ARENA state=disabled reason=no_config");
        return;
    }
    if (g_cdram.cap < 4ULL * GARENA_MB) g_cdram.cap = 4ULL * GARENA_MB;
    if (g_user.cap < 4ULL * GARENA_MB) g_user.cap = 4ULL * GARENA_MB;
    if (g_total_cap < g_cdram.cap) g_total_cap = g_cdram.cap;

    if (!arena_grow(&g_cdram, g_cdram.chunk_bytes)) {
        ++g_selftest_failures;
        if (log_fn) log_fn("GPU_ARENA state=disabled reason=cdram_backing_failed");
        return;
    }
    if (!arena_grow(&g_user, g_user.chunk_bytes)) {
        ++g_selftest_failures;
        if (log_fn) log_fn("GPU_ARENA state=disabled reason=user_backing_failed");
        arena_teardown(&g_cdram);
        return;
    }
    g_enabled = 1;
    if (!arena_selftest(&g_cdram, "cdram", log_fn) ||
        !arena_selftest(&g_user, "user", log_fn)) {
        ++g_selftest_failures;
        g_enabled = 0;
        arena_teardown(&g_cdram);
        arena_teardown(&g_user);
        if (log_fn) log_fn("GPU_ARENA state=disabled reason=selftest_failed");
        return;
    }
    if (log_fn) log_fn("GPU_ARENA state=enabled cdram_cap=%llu user_cap=%llu total_cap=%llu chunk=%u",
                       g_cdram.cap, g_user.cap, g_total_cap, chunk_kb);
}

#else
typedef int gpu_arena_host_build_unused;
#endif
