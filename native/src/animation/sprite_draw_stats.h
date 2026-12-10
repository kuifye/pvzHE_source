#ifndef SPRITE_DRAW_STATS_H
#define SPRITE_DRAW_STATS_H
#include <vita2d.h>
#ifndef PVZ_PERF_STATS
#define PVZ_PERF_STATS 1
#endif
typedef struct { unsigned long long zombie_draws,plant_draws,texture_switches;
 unsigned long long zombie_holds,plant_holds,empty_fallbacks;
 unsigned texture_unique_peak,texture_unique_overflows;
 unsigned long long gpu_wait_calls,gpu_wait_us,gpu_wait_max_us;
} SpriteDrawStats;
/* Animation calls only, not a count of all UI primitives. Serial counters and
 * cache lifetime protection remain active even with diagnostics compiled out. */
void sprite_draw_stats_begin_frame(void);
void sprite_draw_stats_record(const vita2d_texture *texture,int is_plant);
void sprite_draw_stats_snapshot(SpriteDrawStats *out);
/* Lifetime counters reuse the same draw/hold collection sites. */
void sprite_draw_stats_lifetime(SpriteDrawStats *out);
void sprite_draw_stats_reset_window(void);
unsigned long long sprite_draw_stats_serial(int is_plant);
void sprite_draw_stats_hold(int is_plant,int empty);
enum {SDS_PHASE_ZOMBIE,SDS_PHASE_PLANT,SDS_PHASE_LOOKUP,SDS_PHASE_WORKSET,SDS_PHASE_SDK_DRAW,SDS_PHASE_VERTEX_POOL,SDS_PHASE_GXM_BIND,SDS_PHASE_GXM_DRAW,SDS_PHASE_FRAME_BEGIN,SDS_PHASE_FRAME_END,SDS_PHASE_SWAP,SDS_PHASE_VBLANK,SDS_PHASE_SCENE_DRAW,SDS_PHASE_QUAD_MATH,SDS_PHASE_UPDATE_PLANTS,SDS_PHASE_UPDATE_ZOMBIES,SDS_PHASE_UPDATE_PROJECTILES,SDS_PHASE_COUNT};
#if PVZ_PERF_STATS
extern int sprite_profile_active;
unsigned long long sprite_profile_begin_active(int phase);
void sprite_profile_end_active(int phase,unsigned long long start);
static inline unsigned long long sprite_profile_begin(int phase){return sprite_profile_active?sprite_profile_begin_active(phase):0;}
static inline void sprite_profile_end(int phase,unsigned long long start){if(sprite_profile_active)sprite_profile_end_active(phase,start);}
void sprite_profile_begin_frame(void);
void sprite_profile_end_frame(void);
int sprite_profile_previous_frame(void);
void sprite_profile_reset(void);
void sprite_profile_report(void(*emit)(const char*,...),unsigned group);
#else
static inline unsigned long long sprite_profile_begin(int p){(void)p;return 0;}
static inline void sprite_profile_end(int p,unsigned long long t){(void)p;(void)t;}
static inline void sprite_profile_begin_frame(void){}
static inline void sprite_profile_end_frame(void){}
static inline int sprite_profile_previous_frame(void){return 0;}
static inline void sprite_profile_reset(void){}
static inline void sprite_profile_report(void(*e)(const char*,...),unsigned g){(void)e;(void)g;}
#endif
#endif
