from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src')]+['-I'+str(R/'native/src'/x) for x in ['animation','rendering','scenes','platform','gameplay','battle','audio','debug']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'fixed.c').write_text(r'''#include <assert.h>
#include "scene_gallery.c"
int battle_perf_active(void){return 0;}
void battle_perf_update(void){}
void battle_perf_start(void){}
InputState inp;static unsigned resets,reports,done_frames,capture_frames=3600;static int cache_policy,lookahead,parameters;
void pvz_log_render_benchmark(int n){(void)n;}
unsigned pvz_render_benchmark_frames(void){return capture_frames;}
void pvz_render_benchmark_set_frames(unsigned n){capture_frames=n;}
void pvz_render_benchmark_parameters(int n){parameters=n;}
int png_sprite_cache_policy(void){return cache_policy;}
void png_sprite_cache_set_policy(int n){cache_policy=n;}
int png_sprite_cache_lookahead(void){return lookahead;}
void png_sprite_cache_set_lookahead(int n){lookahead=n;}
int ui_hit_rect(int tx,int ty,float x,float y,float w,float h){return tx>=x&&ty>=y&&tx<x+w&&ty<y+h;}
void pvz_render_benchmark_done(unsigned n){done_frames=n;}
void png_sprite_cache_init(void){++resets;}
void png_sprite_cache_workset_report(int force){assert(force);++reports;}
void zombie_sprite_reset_history(void){}
void zombie_sprite_set_visual(unsigned int f){(void)f;}
int input_repeat(unsigned int m){(void)m;return 0;}
void app_goto(int n){(void)n;}
int main(void){gallery_enter();inp.pressed=SCE_CTRL_SELECT;gallery_update(1.f/60);assert(benchmark&&benchmark_tick==0&&resets==1);inp.pressed=0;
 unsigned draws=1;while(!paused){gallery_update(1.f/60);if(!paused)++draws;}
 assert(draws==3600&&done_frames==3600&&reports==1);
 for(int i=0;i<10;i++)gallery_update(1.f/60);assert(reports==1);
 inp.pressed=SCE_CTRL_START;gallery_update(1.f/60);assert(!paused&&benchmark_tick==0&&resets==2);inp.pressed=0;draws=1;while(!paused){gallery_update(1.f/60);if(!paused)++draws;}assert(draws==3600);
 puts("PASS actual gallery update: cold cache/history reset, exactly 3600 fixed draws, one final capture, paused draws excluded by group label, restart");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'fixed.c'),'-Wl,--gc-sections','-lm','-o',str(d/'fixed')],check=True)
 subprocess.run([str(d/'fixed')],check=True)
