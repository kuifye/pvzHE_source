#ifndef PVZ_GPU_ARENA_H
#define PVZ_GPU_ARENA_H

/* T40: two physical GPU arenas behind one logical texture budget.
 *
 * Why this exists: libvita2d's gpu_alloc() rounds every request up to a
 * 256 KiB CDRAM memblock (get_aligned_size()), so a 40 KiB page costs the
 * same block as a 246 KiB page. Measured against the real page set that
 * rounding burns about 20% of the animation working set -- exactly the
 * difference between "112 MiB CDRAM evicts 37 of 187 pages and re-decodes
 * them" and "187 of 187 stay resident".
 *
 * Shape: each tier owns a few large backing memblocks and hands out 256 B
 * aligned extents. Both tiers share one free-list implementation and one
 * live-extent table, but keep separate backing and separate accounting.
 * CDRAM is the hot tier (zombie pages); USER is the stable tier (plants,
 * UI, menu) and the overflow tier for CDRAM.
 *
 * Placement is deliberately NOT decided here. gpu_alloc() already receives
 * the caller's SceKernelMemBlockType, and png_sprite_cache/asset_path
 * already pick it with vita2d_texture_set_alloc_memblock_type(). The arena
 * only honours that choice and spills CDRAM to USER when the hot tier is
 * exhausted.
 *
 * Backing grows on demand (4 MiB at a time) behind a free-memory watermark
 * instead of being reserved up front: USER RAM is the same pool the decoded
 * page cache and the C heap live in, and that cache is lazy by design. A
 * hard 80 MiB commit would turn "underused" into "unavailable" and force
 * re-decodes -- the opposite of the goal.
 *
 * Enable with ux0:data/PVZH/gpu_arena.txt containing "enable=1".
 * Optional keys: cdram_mb, user_mb, total_mb, chunk_kb.
 */

typedef struct {
    unsigned enabled;
    unsigned long long total_live, total_cap;
    unsigned long long cdram_backing, cdram_live, cdram_free, cdram_largest;
    unsigned long long user_backing, user_live, user_free, user_largest;
    /* backing - live. Kept explicit because "how much did I claim" and "how
     * much is actually holding a texture" answer different questions: a tier
     * can sit at 96 MiB backing with 4 MiB live. The gap table and the extent
     * table are static arrays, so no pool bytes go to metadata and this is
     * numerically equal to *_free; it is reported separately so a future
     * header-based allocator cannot silently change that. */
    unsigned long long cdram_internal_free, user_internal_free;
    unsigned cdram_chunks, user_chunks, extents;
    unsigned user_overflows, alloc_failures, grow_failures, gap_failures;
    unsigned selftest_failures;
    unsigned align_warnings, watermark_breaches;
} GpuArenaStats;

#ifdef PVZ_VITA_BUILD
void gpu_arena_configure(void (*log_fn)(const char *, ...));
int gpu_arena_enabled(void);
void *gpu_arena_alloc(unsigned memblock_type, unsigned bytes);
int gpu_arena_contains(const void *ptr);
int gpu_arena_tier(const void *ptr); /* -1 outside, 0 CDRAM, 1 USER */
unsigned long long gpu_arena_extent_size(const void *ptr);
void gpu_arena_free(void *ptr);
void gpu_arena_stats(GpuArenaStats *out);
void gpu_arena_log(void (*log_fn)(const char *, ...), const char *phase, int scene);
#else
/* Host builds have no Vita memory blocks; keep callers compiling. */
static inline void gpu_arena_configure(void (*log_fn)(const char *, ...)) { (void)log_fn; }
static inline void gpu_arena_log(void (*log_fn)(const char *, ...), const char *phase, int scene) {
    (void)log_fn; (void)phase; (void)scene;
}
#endif

#endif
