import sys
from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as t:
 d=Path(t);(d/'budget.c').write_text('''#include <assert.h>
#include <stdio.h>
#define PNG_SPRITE_BUDGET_BYTES (3ULL*262144)
#include "png_sprite_cache.c"
#if PVZ_PERF_STATS
int sprite_profile_active;
unsigned long long sprite_profile_begin_active(int p){(void)p;return 0;}
void sprite_profile_end_active(int p,unsigned long long t){(void)p;(void)t;}
#endif

static unsigned long long pending;static int waits,retired;
SceUInt64 sceKernelGetProcessTimeWide(void){static unsigned long long t;return ++t;}
unsigned long long texture_retire_pending_bytes(void){return pending;}
int texture_retire(vita2d_texture*t,unsigned long long bytes){assert(t);pending+=bytes;++retired;return 1;}
void texture_retire_flush(void){assert(pending);assert(retired==2);pending=0;++waits;}
int sprite_pack_probe(const char*p,unsigned long long*b){(void)p;*b=2*262144;return 1;}
int sprite_pack_probe_cached(const char*p,unsigned long long*b){(void)p;*b=262144;return 1;}
void *sprite_pack_read(const char*p,size_t*n){(void)p;*n=32;return calloc(1,32);}
void sprite_pack_reset(void){}
int animation_data_path(char*p,size_t n,const char*r){(void)p;(void)n;(void)r;return 0;}
vita2d_texture *asset_load_png(const char*p){(void)p;return NULL;}
int sprite_clear_png_palette(void*p,size_t n){(void)p;(void)n;return 1;}
unsigned int sprite_clear_transparent_texture(vita2d_texture*t){(void)t;return 0;}
vita2d_texture *vita2d_load_PNG_buffer(const void*p){(void)p;return (void*)0x4000;}
unsigned int sprite_desaturate_texture(vita2d_texture*t,int mode){(void)t;(void)mode;return 1;}
static void add(int i){ZCache*c=&g_cache[i];c->valid=1;c->tex=(void*)(uintptr_t)((i+1)*4096);c->bytes=262144;c->last=++g_seq;snprintf(c->key,sizeof(c->key),"old%d",i);c->hash=key_hash(c->key);c->hash_next=g_hash_heads[c->hash%PNG_HASH_BUCKETS];g_hash_heads[c->hash%PNG_HASH_BUCKETS]=i;unsigned b=texture_bucket(c->tex);c->texture_next=g_texture_heads[b];g_texture_heads[b]=i;g_metrics.resident_bytes+=c->bytes;}
int main(void){png_sprite_cache_init();for(int i=0;i<3;i++)add(i);assert(load_texture("new.png",4)==(void*)0x4000);assert(waits==1&&retired==2&&!pending);assert(g_metrics.resident_bytes==PNG_SPRITE_BUDGET_BYTES);assert(g_cache[2].valid);puts("PASS two texture victims share one GPU retirement fence, survivor retained, total residency respects unchanged budget");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections','-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections','-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src/animation'),'-I'+str(R/'native/src/rendering'),str(R/'native/pc/perf/platform/pvz_cache_stubs.c'),str(d/'budget.c'),'-o',str(d/'budget')],check=True)
 subprocess.run([str(d/'budget')],check=True)
