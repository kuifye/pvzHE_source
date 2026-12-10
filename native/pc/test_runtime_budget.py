from pathlib import Path
import tempfile,subprocess
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(p) for p in [R/'native/pc/perf/platform/include',R/'native/src/animation',R/'native/src',R/'native/generated/animate',R/'native/src/rendering']]
with tempfile.TemporaryDirectory() as t:
 p=Path(t)/'test.c';p.write_text(r'''
#include <assert.h>
#include <stdio.h>
#include "png_sprite_cache.c"
static unsigned long long pending;
unsigned long long texture_retire_pending_bytes(void){return pending;}
int main(void){assert(png_sprite_cache_get_budget()==64ULL*1024*1024);assert(png_sprite_cache_set_budget(96ULL*1024*1024));assert(png_sprite_cache_get_budget()==96ULL*1024*1024);
assert(png_sprite_cache_set_budget(198ULL*1024*1024));assert(!png_sprite_cache_set_budget(0)&&!png_sprite_cache_set_budget(PNG_SPRITE_BUDGET_MAX_BYTES+1));g_metrics.resident_bytes=4096;assert(!png_sprite_cache_set_budget(64ULL*1024*1024));g_metrics.resident_bytes=0;pending=4096;assert(!png_sprite_cache_set_budget(64ULL*1024*1024));pending=0;g_drawing=1;assert(!png_sprite_cache_set_budget(64ULL*1024*1024));g_drawing=0;assert(png_sprite_cache_set_budget(64ULL*1024*1024));puts("PASS cold-only GPU budget selection, range validation, live/resident/retired guards and restore");}
''');out=Path(t)/'test';subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections',*incs,str(p),'-Wl,--gc-sections','-lm','-o',str(out)],check=True);subprocess.run([str(out)],check=True)
