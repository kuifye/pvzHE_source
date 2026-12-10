from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as td:
 d=Path(td); c=d/'test.c'
 c.write_text(r'''#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <psp2/kernel/processmgr.h>
#include "sprite_draw_stats.c"
static unsigned reads;static SceUInt64 clock_us=100;
SceUInt64 sceKernelGetProcessTimeWide(void){++reads;return clock_us;}
void png_sprite_cache_mark_draw(const vita2d_texture*t){(void)t;}
static unsigned rows;
static void emit(const char*f,...){(void)f;++rows;}
int main(void){sprite_profile_reset();for(int i=0;i<63;i++){sprite_profile_begin_frame();unsigned long long s=sprite_profile_begin(SDS_PHASE_ZOMBIE);sprite_profile_end(SDS_PHASE_ZOMBIE,s);sprite_profile_end_frame();assert(!sprite_profile_previous_frame());}assert(!reads);
 sprite_profile_begin_frame();unsigned long long a=sprite_profile_begin(SDS_PHASE_ZOMBIE);
 clock_us+=10;unsigned long long b=sprite_profile_begin(SDS_PHASE_ZOMBIE);
 clock_us+=10;sprite_profile_end(SDS_PHASE_ZOMBIE,b);clock_us+=10;sprite_profile_end(SDS_PHASE_ZOMBIE,a);sprite_profile_end_frame();
#if PVZ_PERF_STATS
 assert(reads==2&&sprite_profile_previous_frame()&&sds_frames==1);assert(sds_phases[SDS_PHASE_ZOMBIE].calls==1&&sds_phases[SDS_PHASE_ZOMBIE].us==30&&sds_percentile(SDS_PHASE_ZOMBIE,99)==100);sprite_profile_report(emit,1);assert(rows==SDS_PHASE_COUNT+1);
 sprite_profile_reset();for(int i=0;i<64;i++)sprite_profile_begin_frame();assert(sprite_profile_active);sprite_profile_reset();sprite_profile_end_frame();assert(sprite_profile_previous_frame()&&!sds_frames&&!sprite_profile_active);
#else
 assert(!reads&&!sprite_profile_previous_frame());sprite_profile_report(emit,1);assert(!rows);
#endif
 puts("PASS phase stride, nesting, histogram, transition exclusion, compile-off no timers");}
''')
 for flag in [0,1]:
  out=d/('test'+str(flag));subprocess.run(['gcc','-O2','-std=c11','-DPVZ_PERF_STATS='+str(flag),'-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src/animation'),str(c),'-o',str(out)],check=True);subprocess.run([str(out)],check=True)
