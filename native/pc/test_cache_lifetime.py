import sys
from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as t:
 d=Path(t);(d/'cache.c').write_text('''#include <assert.h>
#include <stdio.h>
#include "png_sprite_cache.c"
static int retired, running, starts, stops;
void png_decode_worker_start(void){assert(!running);running=1;starts++;}
void png_decode_worker_stop(void){assert(running);running=0;stops++;}
void vita2d_free_texture(vita2d_texture *t){(void)t;assert(!"unexpected direct free");}
SceUInt64 sceKernelGetProcessTimeWide(void){ return 0; }
int texture_retire(vita2d_texture *t,unsigned long long n){(void)n;assert(t);retired++;return 1;}
void texture_retire_flush(void){}
void sprite_pack_reset(void){assert(!running);}
int main(void){
 png_sprite_cache_init();
 g_cache[0].valid=1;g_cache[0].tex=(vita2d_texture*)0x1000;g_cache[0].bytes=1024;
 g_cache[1].valid=1;g_cache[1].tex=(vita2d_texture*)0x2000;g_cache[1].bytes=1024;
 g_metrics.resident_bytes=2048;
 png_sprite_cache_init();assert(retired==2);assert(g_metrics.resident_bytes==0);
 for(int i=0;i<PNG_SPRITE_CACHE_LIMIT;i++)assert(!g_cache[i].valid);
 png_sprite_cache_shutdown();png_sprite_cache_init();assert(retired==2);
 assert(running && starts==3 && stops==2);png_sprite_cache_shutdown();
 assert(!running && stops==3);
 puts("PASS cache reinitialization retires old textures before clearing records");
}
''')
 subprocess.run(['gcc','-O2','-ffunction-sections','-fdata-sections','-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections','-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src/animation'),'-I'+str(R/'native/src/rendering'),str(d/'cache.c'),'-o',str(d/'cache')],check=True)
 subprocess.run([str(d/'cache')],check=True)
