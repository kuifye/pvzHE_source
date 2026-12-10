from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2];incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src/animation'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate'),'-I'+str(R/'native/src/rendering')]
with tempfile.TemporaryDirectory() as td:
 d=Path(td)
 (d/'stats.c').write_text('''#include <assert.h>
#include <stdint.h>
#include "sprite_draw_stats.h"
#include <psp2/kernel/processmgr.h>
SceUInt64 sceKernelGetProcessTimeWide(void){return 1;}
static unsigned marks;
void png_sprite_cache_mark_draw(const vita2d_texture *t){(void)t;++marks;}
int main(void){sprite_draw_stats_begin_frame();for(int i=1;i<=300;i++){sprite_draw_stats_record((void*)(uintptr_t)(i*16),1);sprite_draw_stats_record((void*)(uintptr_t)(i*16),1);}SpriteDrawStats s;sprite_draw_stats_snapshot(&s);assert(marks==600&&sprite_draw_stats_serial(1)==600);
#if PVZ_PERF_STATS
assert(s.plant_draws==600&&s.texture_switches==300&&s.texture_unique_peak==300&&!s.texture_unique_overflows);
#else
assert(!s.plant_draws&&!s.texture_switches&&!s.texture_unique_peak);
#endif
sprite_draw_stats_reset_window();assert(sprite_draw_stats_serial(1)==600);sprite_draw_stats_snapshot(&s);assert(!s.plant_draws);return 0;}
''')
 for enabled in [0,1]:
  out=d/('stats'+str(enabled));subprocess.run(['gcc','-std=c11','-O2','-DPVZ_PERF_STATS='+str(enabled),*incs,str(d/'stats.c'),str(R/'native/src/animation/sprite_draw_stats.c'),'-o',str(out)],check=True);subprocess.run([str(out)],check=True)
 (d/'zombies.c').write_text('''#include <assert.h>
#include "zombie_sprite.c"
int main(void){zombie_sprite_reset_history();for(int i=0;i<300;i++){ZVState *s=zvs_slot((void*)(uintptr_t)(i+1),i,i+1,i%5);assert(s);s->valid=1;s->type=i%5;s->stage=i%3;g_zvs_states[i].last_drawn.valid=1;g_zvs_states[i].last_drawn.identity=i+1;}
for(int i=0;i<300;i++){ZVState *s=zvs_slot((void*)(uintptr_t)(i+1),i,i+1,i%5);assert(s->valid&&s->type==i%5&&s->stage==i%3);assert(!zvs_compatible(s,i+1000,i%5));s=zvs_slot((void*)(uintptr_t)(i+1),i,i+1000,i%5);assert(!s->valid&&s->identity==(unsigned)(i+1000));s->valid=1;}
zombie_sprite_reset_history();for(int i=0;i<300;i++){assert(!g_zvs_states[i].valid&&!g_zvs_states[i].last_drawn.valid);ZVState*s=zvs_slot((void*)(uintptr_t)(i+1),i,i+1,i%5);assert(s&&!s->valid);}return 0;}
''')
 out=d/'zombies';subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(d/'zombies.c'),'-Wl,--gc-sections','-lm','-o',str(out)],check=True);subprocess.run([str(out)],check=True)
 print('PASS diagnostics on/off, unique textures, protection with diagnostics off, serial continuity; 300 zombie generation identities and both caches cleared on new world')
