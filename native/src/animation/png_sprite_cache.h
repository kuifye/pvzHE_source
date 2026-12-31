#ifndef PNG_SPRITE_CACHE_H
#define PNG_SPRITE_CACHE_H
#define PVZ_OPTIMIZATION_REVISION "alpha-preview-20261123-r4-gpu96-cpu64"
#include <vita2d.h>
#include "sprite_draw_stats.h"
/* Single source of truth for the GPU-mapped page budget ceiling. main.c uses
 * this as its default and png_sprite_cache_set_budget() refuses larger values;
 * keeping one constant avoids a default that its own setter silently rejects.
 * This is a policy ceiling, not a preallocation -- pages commit on demand.
 * v376：用户要求战斗动画预算 +20 MiB（198 -> 218）。 */
#ifndef PNG_SPRITE_BUDGET_MAX_BYTES
#define PNG_SPRITE_BUDGET_MAX_BYTES (268ULL * 1024 * 1024)  /* v390（用户）：再 +30 MiB */
#endif
/* Counters are cumulative since initialization; Vita resident_bytes includes
 * aligned pixel and palette allocations, excluding temporary decoder memory. */
typedef struct {
    unsigned hits, misses, evictions, loads, failures;
    unsigned header_reads, decode_attempts,page_key_hits,page_key_misses;
    unsigned long long lookup_steps,draw_lookup_steps;
    unsigned long long resident_bytes, peak_resident_bytes;
    unsigned long long cdram_bytes,other_gpu_bytes;unsigned allocation_estimates;
    unsigned long long load_us, load_max_us;
    unsigned long long read_us,read_max_us,texture_create_us,texture_create_max_us;
    unsigned long long probe_us, probe_max_us;
    unsigned allocation_underestimates, post_upload_rejects;
    unsigned long long upload_estimate_bytes, upload_actual_bytes, upload_live_bytes, upload_pending_bytes;
    unsigned long long pressure_wait_us, pressure_wait_max_us;
    /* v156：供给端观测（100/200/300 档极限测试用）。
     * prepare_frames/pages 是累计帧数与累计解码页数，prepare_max_pages
     * 是单帧峰值；prepare_budget_stops 是时间预算耗尽提前收工的帧数；
     * request_evicted 队列满被替换的旧请求数，request_expired 老化丢弃数。 */
    unsigned prepare_frames, prepare_pages, prepare_max_pages;
    unsigned prepare_budget_stops, request_evicted, request_expired;
    unsigned no_budget_frames,single_page_overruns;
    unsigned predicted_prepare_stops; /* T17: skipped known expensive next pages before sync decode */
    unsigned protected_stalls, redundant_requests;
    unsigned evict_byte_budget,evict_slot_limit,prewarm_memory_skips;
    unsigned short_reloads,evicted_recent_draws;
    /* T08: atomic presentation attempts, not unique entities or wall frames.
     * "overlay" means a body page was available but an expected optional
     * visual layer was still pending. Histories are tracked separately. */
    unsigned atomic_pose_waits, atomic_overlay_waits, atomic_pose_replays;
    unsigned absent_pages,probe_failures,read_failures,decode_failures,oversized_pages;
} PngSpriteCacheStats;
void png_sprite_cache_metrics(PngSpriteCacheStats *out);
/* T08 counters are cheap and intentionally no-op with PVZ_PERF_STATS=0. */
void png_sprite_cache_note_atomic_wait(int overlay_pending);
void png_sprite_cache_note_atomic_replay(void);
/* Runtime experiment switch: same budget, requests and draw protections. */
void png_sprite_cache_set_policy(int dynamic);
int png_sprite_cache_policy(void);
void png_sprite_cache_set_lookahead(int enabled);
int png_sprite_cache_lookahead(void);
/* T22 opt-in: bounded warm-up from observed animation workset. */
void png_sprite_cache_set_warm(int enabled);
int png_sprite_cache_warm(void);
void png_sprite_cache_workset_logger(void (*log)(const char*,...));
void png_sprite_cache_workset_correctness(void (*read)(SpriteDrawStats*),unsigned (*failures)(void));
void png_sprite_cache_workset_group(int scene,const char *level,const char *load,unsigned seed);
void png_sprite_cache_workset_interval(unsigned long long us);
void png_sprite_cache_workset_timing_snapshot(unsigned long long *samples,unsigned long long *p95,unsigned long long *p99,unsigned long long *maximum,unsigned *missing);
void png_sprite_cache_workset_interval_profiled(unsigned long long us,int sampled);
void png_sprite_cache_workset_profiling(void(*reset)(void),void(*report)(void(*)(const char*,...),unsigned));
void png_sprite_cache_workset_report(int force);
void png_sprite_cache_workset_context(const char *owner,int action,int loop,float fps);
void png_sprite_cache_workset_timing(int loop,float fps);
void png_sprite_cache_workset_replay(int begin);
void png_sprite_cache_workset_layer(const char *path,int frames,int frame,int gray);
void png_sprite_cache_workset_texture(const char *path,int frames,int frame,int gray);
void png_sprite_cache_workset_entity(const char *owner,int action);
/* At most two speculative requests/frame; they never evict a resident page. */
void png_sprite_cache_prefetch_page(const char *path,int frames,int frame,int gray);
/* Cheap guard for bulk spawn before resolving a clip name; no I/O. */
int png_sprite_cache_prefetch_room(void);
/* Shared, bounded PNG page cache for plant and zombie animation. */
void png_sprite_cache_init(void);
/* Valid only at an empty/cold cache boundary; total mapped animation bytes. */
int png_sprite_cache_set_budget(unsigned long long bytes);
unsigned long long png_sprite_cache_get_budget(void);
/* Scene transitions cancel obsolete queued loads; resident pages stay valid. */
unsigned png_sprite_cache_pending_requests(void);
void png_sprite_cache_clear_requests(void);
/* Scene transition only, after dropping draw-history references. */
void png_sprite_cache_drop_matching(int (*match)(const char *, const void *), const void *context);
/* Scene-level GPU reclaim: release every resident animation page, its CPU
 * decoded copy and all queued requests. Unlike shutdown() the cache stays
 * initialized and every configured setting (budget/policy/lookahead/warm)
 * is preserved, so the next scene can reuse it without re-initialization.
 * Call only at a scene boundary, never inside begin_draw()/end_draw().
 * Returns the number of GPU bytes that were resident before the purge. */
unsigned long long png_sprite_cache_purge_idle(void);
/* Flushes outstanding GPU work before releasing all cached textures. */
void png_sprite_cache_shutdown(void);
/* Also retain pages submitted during the previous draw across the next prepare.
 * Under pressure, stall new pages instead of evicting the visible baseline. */
void png_sprite_cache_begin_draw(void);
void png_sprite_cache_end_draw(void);
/* O(1) average texture-pointer lookup; call only for an actual sprite draw. */
void png_sprite_cache_mark_draw(const vita2d_texture *texture);
/* v156: decode queued PNGs outside the drawing pass under a time budget. */
void png_sprite_cache_prepare(void);
/* Remaining soft frame budget after fixed-art preparation. A first demand
 * page may still run for a nonzero budget. Zero postpones all page loads;
 * the main loop supplies periodic demand progress if fixed art is expensive. */
void png_sprite_cache_prepare_budget(unsigned long long budget_us);
void png_sprite_cache_stats(unsigned *loads, unsigned *failures);
/* Exact frame with normal request/legacy-strip handling; never borrows a page. */
vita2d_texture *png_sprite_page_exact_ex(const char *relative,int frames,int frame,int *local,int *count,int gray);
vita2d_texture *png_sprite_texture(const char *relative, int frames);
/* Short-lived fragments receive bounded priority; the call never loads. */
vita2d_texture *png_sprite_texture_urgent(const char *relative, int frames);
/* Scene derivatives that never animate (ice trails, Doom-shroom craters,
 * ground decals): loaded once into USER RAM, outside the page cache and
 * outside the animation budget. Same contract as png_sprite_page() for
 * images that are their own page. */
vita2d_texture *png_sprite_steady_texture(const char *relative);
vita2d_texture *png_sprite_steady_page(const char *relative, int frames, int frame,
                                       int *local, int *count);
void png_sprite_cache_drop_steady(void);
/* Returns the displayed frame, which can differ when an older page is used.
 * Set allow_nearest=0 for overlays that must match a body frame exactly. */
vita2d_texture *png_sprite_page_aligned(const char *relative, int frames, int frame,
    int *local_frame, int *page_frames, int *displayed_frame, int allow_nearest);
/* Look up an already resident page without queuing another load. */
vita2d_texture *png_sprite_page_cached(const char *relative, int frames, int frame,
    int *local_frame, int *page_frames);
vita2d_texture *png_sprite_page(const char *relative, int frames, int frame,
                                int *local_frame, int *page_frames);
/* v135 运行时降饱和变体：desaturate!=0 时走独立的灰页缓存键，
 * 页号 / 帧序 / 彩色版完全一致，只是纹理解码后被套了一次滤镜。
 * 这三个 *_ex 是原接口的超集，desaturate=0 时行为逐字节相同。 */
vita2d_texture *png_sprite_page_ex(const char *relative, int frames, int frame,
                                   int *local_frame, int *page_frames, int desaturate);
vita2d_texture *png_sprite_page_cached_ex(const char *relative, int frames, int frame,
                                          int *local_frame, int *page_frames, int desaturate);
/* 只排入某一页的解码请求（预热用），不返回纹理。 */
void png_sprite_page_request_ex(const char *relative, int frames, int frame, int desaturate);

/* v154：区分「页加载中」与「素材确实不存在」。
 * RESIDENT = 目标帧所在页已驻留（含旧数据包未拆页的整条）；
 * PENDING  = 已排队但尚未解码，或从未请求过；
 * ABSENT   = 分页与整条都已有确定的负条目（文件不存在）。
 * 本查询只刷新 LRU；跨帧保护由实际绘制的 mark_draw 续期，
 * 不能把尚未组成完整画面的查页行为当成绘制。新上传页有短暂交接宽限。 */
#define PNG_PAGE_PENDING  0
#define PNG_PAGE_RESIDENT 1
#define PNG_PAGE_ABSENT   2
int png_sprite_page_state(const char *rel, int frames, int frame);
#endif
