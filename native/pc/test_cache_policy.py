from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2];PC=R/'native/pc/perf/platform'
with tempfile.TemporaryDirectory() as td:
 d=Path(td);(d/'policy.c').write_text('''#include <assert.h>
#include <stdio.h>
#include "png_sprite_cache.c"
#if PVZ_PERF_STATS
int sprite_profile_active;
unsigned long long sprite_profile_begin_active(int p){(void)p;return 0;}
void sprite_profile_end_active(int p,unsigned long long t){(void)p;(void)t;}
#endif

SceUInt64 sceKernelGetProcessTimeWide(void){return 1;}
static unsigned retired;
int texture_retire(vita2d_texture*t,unsigned long long n){(void)n;assert(t);++retired;return 1;}
void texture_retire_flush(void){}void sprite_pack_reset(void){}
int vita2d_texture_get_width(const vita2d_texture*t){(void)t;return 512;}
int vita2d_texture_get_height(const vita2d_texture*t){(void)t;return 128;}
static void add(int i,const char *key,uintptr_t texture){ZCache*c=&g_cache[i];memset(c,0,sizeof(*c));strcpy(c->key,key);c->valid=1;c->tex=(void*)texture;c->hash=key_hash(key);c->frames=4;c->bytes=texture?262144:0;c->last=++g_seq;c->hash_next=g_hash_heads[c->hash%PNG_HASH_BUCKETS];g_hash_heads[c->hash%PNG_HASH_BUCKETS]=i;g_metrics.resident_bytes+=c->bytes;if(texture){unsigned b=texture_bucket(c->tex);c->texture_next=g_texture_heads[b];g_texture_heads[b]=i;}}
int main(void){png_sprite_cache_init();add(0,"a__part000.png",0x1000);int local=0,count=0;
 assert(png_sprite_page_exact_ex("a.png",8,1,&local,&count,0)==(void*)0x1000&&local==1&&count==4);
 assert(!png_sprite_page_exact_ex("a.png",8,5,&local,&count,0)); /* no nearest frame */
 assert(png_sprite_page_state("a.png",8,5)==PNG_PAGE_PENDING); /* Waiting animation is not a failed UI resource. */
 assert(!png_sprite_page_exact_ex("a.png",8,1,&local,&count,1)); /* no color/gray alias */
 unsigned requests=g_request_count;png_sprite_page_exact_ex("a.png",8,5,&local,&count,0);assert(g_request_count==requests);
 add(1,"legacy__part001.png",0);add(2,"legacy.png",0x2000);
 assert(png_sprite_page_exact_ex("legacy.png",8,7,&local,&count,0)==(void*)0x2000&&local==7&&count==8);
 g_epoch=100;g_cache[0].draw_seen=1;g_cache[0].draw_epoch=100;g_cache[0].last=0;
 assert(oldest_entry()!=0); /* visible baseline cannot be evicted */
 g_drawing=1;png_sprite_cache_mark_draw((void*)0x2000);g_drawing=0;assert(g_cache[2].draw_epoch==100);
 g_epoch=102;assert(oldest_entry()==0);assert(evict_entry(0));assert(retired==1&&g_metrics.evicted_recent_draws==1);
 assert(recently_evicted[0].valid&&!strcmp(recently_evicted[0].key,"a__part000.png"));
 png_sprite_cache_clear_requests();assert(!g_request_count&&g_cache[2].valid); /* transitions cancel I/O, not resident ownership */
 puts("PASS exact pages, gray keys, legacy strips, request deduplication, visible protection, deferred retirement and churn records");}
''')
 subprocess.run(['gcc','-std=gnu11','-O1','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-I'+str(PC/'include'),'-I'+str(R/'native/src/animation'),'-I'+str(R/'native/src/rendering'),str(PC/'pvz_cache_stubs.c'),str(d/'policy.c'),'-o',str(d/'policy')],check=True)
 subprocess.run([str(d/'policy')],check=True)
