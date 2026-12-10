#include "sprite_draw_stats.h"
#include "png_sprite_cache.h"
#include <stdint.h>
#include <psp2/kernel/processmgr.h>
#include <string.h>
static unsigned long long draw_serial[2];
static SpriteDrawStats stats;
static unsigned long long lifetime_holds[3];
#if PVZ_PERF_STATS
static const vita2d_texture *last_texture;
#define UNIQUE_SLOTS 1024
static struct {const vita2d_texture *texture;unsigned epoch;} unique[UNIQUE_SLOTS];
static unsigned epoch,unique_count;
#endif
void sprite_draw_stats_begin_frame(void) {
#if PVZ_PERF_STATS
 last_texture=NULL;unique_count=0;
 if(!++epoch){memset(unique,0,sizeof(unique));epoch=1;}
#endif
}
void sprite_draw_stats_record(const vita2d_texture *texture,int is_plant) {
 if(!texture)return;
 png_sprite_cache_mark_draw(texture);
 ++draw_serial[is_plant!=0];
#if PVZ_PERF_STATS
 if(is_plant)++stats.plant_draws;else ++stats.zombie_draws;
 if(texture!=last_texture)++stats.texture_switches;
 last_texture=texture;
 unsigned bucket=(unsigned)(((uintptr_t)texture>>4)&(UNIQUE_SLOTS-1));
 for(unsigned n=0;n<UNIQUE_SLOTS;n++){
  unsigned i=(bucket+n)&(UNIQUE_SLOTS-1);
  if(unique[i].epoch!=epoch){
   unique[i].epoch=epoch;unique[i].texture=texture;++unique_count;
   if(unique_count>stats.texture_unique_peak)stats.texture_unique_peak=unique_count;
   return;
  }
  if(unique[i].texture==texture)return;
 }
 ++stats.texture_unique_overflows;
#endif
}
void sprite_draw_stats_snapshot(SpriteDrawStats *out){if(out)*out=stats;}
void sprite_draw_stats_lifetime(SpriteDrawStats *out){if(out){memset(out,0,sizeof(*out));out->plant_draws=draw_serial[1];out->zombie_draws=draw_serial[0];out->plant_holds=lifetime_holds[1];out->zombie_holds=lifetime_holds[0];out->empty_fallbacks=lifetime_holds[2];}}
void sprite_draw_stats_reset_window(void){memset(&stats,0,sizeof(stats));}
unsigned long long sprite_draw_stats_serial(int plant){return draw_serial[plant!=0];}
void sprite_draw_stats_hold(int plant,int empty){
#if PVZ_PERF_STATS
 ++lifetime_holds[empty?2:(plant!=0)];
 if(empty)++stats.empty_fallbacks;
 else if(plant)++stats.plant_holds;else ++stats.zombie_holds;
#else
 (void)plant;(void)empty;
#endif
}
#include "sprite_profile.inc"
#ifdef PVZ_VITA_BUILD
#include <psp2/kernel/processmgr.h>
void __real_vita2d_wait_rendering_done(void);
void __wrap_vita2d_wait_rendering_done(void){
#if PVZ_PERF_STATS
 unsigned long long start=sceKernelGetProcessTimeWide();
#endif
 __real_vita2d_wait_rendering_done();
#if PVZ_PERF_STATS
 unsigned long long elapsed=sceKernelGetProcessTimeWide()-start;
 ++stats.gpu_wait_calls;stats.gpu_wait_us+=elapsed;
 if(elapsed>stats.gpu_wait_max_us)stats.gpu_wait_max_us=elapsed;
#endif
}
#endif
