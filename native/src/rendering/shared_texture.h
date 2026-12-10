#ifndef PVZ_SHARED_TEXTURE_H
#define PVZ_SHARED_TEXTURE_H
#include <vita2d.h>
/* Reference-counted, path-keyed IMMUTABLE artwork (main/render thread only).
 * Runtime-desaturated art must use a separate GRAY variant. Animated PNG
 * pages remain owned by png_sprite_cache, not this table.
 * Only the manager may destroy textures obtained with shared_texture_acquire.
 */
enum { SHARED_TEXTURE_COLOR=0, SHARED_TEXTURE_GRAY=1 };
typedef struct {
    unsigned live_textures,active_refs,cache_hits,loads,failures;
    unsigned table_full,unknown_releases,retired;
    unsigned long long cdram_bytes,user_gpu_bytes,total_bytes;
    unsigned estimated_allocations;
} SharedTextureStats;
vita2d_texture *shared_texture_acquire(const char *path,int variant);
void shared_texture_release(vita2d_texture **slot);
void shared_texture_stats(SharedTextureStats *out);
#endif
