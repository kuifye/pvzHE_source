import sys
from pathlib import Path
import subprocess,tempfile,json
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as t:
 d=Path(t);(d/'workset.c').write_text(r'''#include <assert.h>
#include <stdio.h>
#define PNG_SPRITE_BUDGET_BYTES (4ULL*262144)
#include "png_sprite_cache.c"
#if PVZ_PERF_STATS
int sprite_profile_active;
unsigned long long sprite_profile_begin_active(int p){(void)p;return 0;}
void sprite_profile_end_active(int p,unsigned long long t){(void)p;(void)t;}
#endif

static unsigned long long pending;static unsigned next_texture=1,failed;
SceUInt64 sceKernelGetProcessTimeWide(void){static SceUInt64 t;return ++t;}
unsigned long long texture_retire_pending_bytes(void){return pending;}
int texture_retire(vita2d_texture*t,unsigned long long bytes){assert(t);pending+=bytes;return 1;}
void texture_retire_flush(void){pending=0;}
int sprite_pack_probe(const char*p,unsigned long long*b){(void)p;*b=262144;return 1;}
int sprite_pack_probe_cached(const char*p,unsigned long long*b){(void)p;*b=262144;return 1;}
void *sprite_pack_read(const char*p,size_t*n){(void)p;*n=32;return calloc(1,32);}
void sprite_pack_reset(void){}
int animation_data_path(char*p,size_t n,const char*r){(void)p;(void)n;(void)r;return 0;}
vita2d_texture *asset_load_png(const char*p){(void)p;return NULL;}
int sprite_clear_png_palette(void*p,size_t n){(void)p;(void)n;return 1;}
unsigned int sprite_clear_transparent_texture(vita2d_texture*t){(void)t;return 0;}
vita2d_texture *vita2d_load_PNG_buffer(const void*p){(void)p;return (void*)(uintptr_t)(++next_texture*4096);}
unsigned int sprite_desaturate_texture(vita2d_texture*t,int mode){(void)t;(void)mode;return 1;}
static vita2d_texture *use(const char *key){vita2d_texture*t=load_texture(key,4);if(!t)++failed;return t;}
static void draw(vita2d_texture*t){png_sprite_cache_begin_draw();png_sprite_cache_mark_draw(t);png_sprite_cache_end_draw();}
int main(int argc,char**argv){assert(argc==2);png_sprite_cache_init();png_sprite_cache_set_policy(!strcmp(argv[1],"dynamic"));png_sprite_cache_workset_group(3,"fixed-level","host-fixed-trace",12345);
 unsigned rng=12345;
 for(unsigned frame=3;frame<603;frame++){
  g_epoch=ws_clock=frame;g_prefetch_issued=2; /* same foreground trace; lookahead tested separately */
  int page=((frame-3)/6)%3;char hot[160];snprintf(hot,sizeof(hot),"plants_anim/Test/Idle__part%03d.png",page);
  png_sprite_cache_workset_context("PlantTest",0,1,12);png_sprite_cache_workset_layer("plants_anim/Test/Idle.png",12,page*4,0);
  vita2d_texture*t=use(hot);draw(t);
  if(frame%3==0){char cold[160],clip[160];rng=rng*1664525u+1013904223u;unsigned id=(rng>>16)%64;
   snprintf(clip,sizeof(clip),"zombies/Special%u/Attack.png",id);snprintf(cold,sizeof(cold),"zombies/Special%u/Attack__part000.png",id);
   png_sprite_cache_workset_context("ZombieTransient",42,0,12);png_sprite_cache_workset_layer(clip,4,0,0);draw(use(cold));
  }
 }
 unsigned repeated=0;for(unsigned i=0;i<ws_page_count;i++)if(ws_pages[i].loads>1)repeated+=ws_pages[i].loads-1;
 printf("{\"policy\":\"%s\",\"seed\":12345,\"frames\":600,\"budget\":%llu,\"loads\":%u,\"evictions\":%u,\"repeats\":%u,\"unready\":%u}\n",argv[1],(unsigned long long)PNG_SPRITE_BUDGET_BYTES,g_metrics.loads,g_metrics.evictions,repeated,failed);
 /* Identity, page and timing assertions are independent of eviction quality. */
 png_sprite_cache_set_policy(1);g_prefetch_issued=2;ws_clock=700;
 png_sprite_cache_workset_context("PlantNew",0,1,12);png_sprite_cache_workset_layer("plants_anim/New/Idle.png",12,0,0);
 assert(ws_priority("plants_anim/New/Idle__part000.png")==3);assert(ws_priority("plants_anim/New/Idle__part001.png")==2);assert(ws_priority("plants_anim/New/Idle__part002.png")==1);
 assert(ws_priority("plants_anim/Test/Idle__part000.png")==0);ws_clock=703;assert(ws_priority("plants_anim/New/Idle__part002.png")==0);
 png_sprite_cache_workset_replay(1);png_sprite_cache_workset_context("PlantNew",0,1,12);png_sprite_cache_workset_layer("plants_anim/New/Idle.png",12,0,0);png_sprite_cache_workset_replay(0);
 assert(ws_priority("plants_anim/New/Idle__part002.png")==0); /* replay holds one page, not the old loop */
 png_sprite_cache_workset_texture("atlas/New/atlas_000.png",1,0,0);assert(ws_find("atlas/New/atlas_000.png",0)&&!ws_find("atlas/New/atlas_000__part000.png",0));
 g_prefetch_issued=0;g_request_count=0;png_sprite_cache_set_lookahead(1);
 png_sprite_cache_prefetch_page("next/a.png",8,4,0);png_sprite_cache_prefetch_page("next/b.png",8,4,0);png_sprite_cache_prefetch_page("next/c.png",8,4,0);assert(g_request_count==2&&g_prefetch_issued==2);
 request("next/a__part001.png",4,0);assert(!g_requests[0].prefetch); /* foreground promotion */
 g_prefetching=1;defer_retry("next/fail.png");assert(retry_waiting("next/fail.png"));g_prefetching=0;assert(!retry_waiting("next/fail.png"));
 unsigned ev=g_metrics.evictions;g_prefetching=1;assert(!load_texture("future/Walk__part000.png",4));g_prefetching=0;assert(ev==g_metrics.evictions);
 for(int i=0;i<95;i++)png_sprite_cache_workset_interval(16000);for(int i=0;i<4;i++)png_sprite_cache_workset_interval(33000);png_sprite_cache_workset_interval(100000);
 assert(ws_percentile(95)==17000&&ws_percentile(99)==34000&&ws_interval_max==100000);
 png_sprite_cache_workset_group(10,"-","almanac",0);assert(!ws_page_count&&!ws_intervals&&!ws_clip_count);
 return 0;
}''')
 exe=d/'workset'
 subprocess.run(['gcc','-std=gnu11','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-ffunction-sections','-fdata-sections','-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections','-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src/animation'),'-I'+str(R/'native/src/rendering'),str(R/'native/pc/perf/platform/pvz_cache_stubs.c'),str(d/'workset.c'),'-o',str(exe)],check=True)
 rows=[]
 for policy in ['lru','dynamic']:
  result=subprocess.run([str(exe),policy],check=True,text=True,capture_output=True);row=json.loads(result.stdout);rows.append(row);print(json.dumps(row))
 assert rows[0]['seed']==rows[1]['seed'] and rows[0]['frames']==rows[1]['frames'] and rows[0]['budget']==rows[1]['budget']
 assert rows[1]['repeats']<rows[0]['repeats'] and rows[1]['unready']<=rows[0]['unready'],rows
 print('PASS production-cache deterministic host trace, changing-action priorities, expired loops, no-eviction prefetch, group isolation, quantile upper bounds; NOT device timing')
