#include "asset_diagnostics.h"
#include "texture_memory.h"
#if PVZ_ASSET_LOAD_DIAGNOSTICS
#include <stdio.h>
#include <string.h>
#ifdef PVZ_VITA_BUILD
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
static unsigned long long clock_us(void){return sceKernelGetProcessTimeWide();}
static AssetDiagMemory memory_now(void){
 SceKernelFreeMemorySizeInfo m={0};m.size=sizeof(m);
 if(sceKernelGetFreeMemorySize(&m)<0)return (AssetDiagMemory){0,-1,-1,-1};
 return (AssetDiagMemory){1,m.size_user,m.size_cdram,m.size_phycont};
}
#define DIAG_PLATFORM "PSV"
#else
#include <time.h>
static unsigned long long clock_us(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return (unsigned long long)t.tv_sec*1000000ULL+t.tv_nsec/1000;}
static AssetDiagMemory memory_now(void){return (AssetDiagMemory){0,-1,-1,-1};}
#define DIAG_PLATFORM "HOST_TEST_NOT_DEVICE"
#endif
#ifndef PVZ_ASSET_DIAG_LOG_PATH
#define PVZ_ASSET_DIAG_LOG_PATH "ux0:data/PVZH/asset-load.log"
#endif
#define ASSET_DIAG_EVENTS 64
typedef struct {int kind,success,view,zombie,frames;char path[192],source[32];AssetLoadSample load;} DiagEvent;
static DiagEvent events[ASSET_DIAG_EVENTS];
static unsigned event_count,dropped;
static int active,focus_view=-1,focus_zombie=-1,initialized;
static FILE *log_file;
static AssetLoadSample *current_sample;
static unsigned gpu_depth;
static unsigned long long last_flush,previous_flush_us;
static struct {unsigned count,pages,queue_peak;unsigned long long total,max;} prepare;
static DiagEvent *event_new(int kind){
 if(event_count==ASSET_DIAG_EVENTS){++dropped;return NULL;}
 DiagEvent *e=&events[event_count++];memset(e,0,sizeof(*e));e->kind=kind;e->view=focus_view;e->zombie=focus_zombie;return e;
}
void asset_diag_init(void){
 if(initialized)return;
 initialized=1;last_flush=clock_us();
 log_file=fopen(PVZ_ASSET_DIAG_LOG_PATH,"w");
 if(log_file){setvbuf(log_file,NULL,_IOFBF,8192);fprintf(log_file,"asset_diagnostics platform=%s synchronous=1 decode_gpu_combined=1 memory_unit=bytes\n",DIAG_PLATFORM);fflush(log_file);}
}
static void flush(void){
 if(!event_count&&!prepare.count&&!dropped)return;
 unsigned long long start=clock_us();
 if(log_file){
  fprintf(log_file,"diag_window previous_flush_us=%llu\n",previous_flush_us);
  for(unsigned i=0;i<event_count;i++){
   DiagEvent *e=&events[i];AssetLoadSample *s=&e->load;
   if(e->kind==0){
    fprintf(log_file,"UI_SYNC path=%s resolved=%s status=%s source=%s read_us=%llu decode_gpu_us=%llu gpu_create_us=%llu gpu_create_calls=%u decode_other_us=%llu total_us=%llu memory_valid=%d before_user=%d after_user=%d delta_user=%d before_cdram=%d after_cdram=%d delta_cdram=%d before_phycont=%d after_phycont=%d delta_phycont=%d\n",
     e->path,s->resolved,e->success?"LOADED":"FAILED",e->source,s->read_us,s->decode_gpu_us,s->gpu_create_us,s->gpu_create_calls,s->decode_gpu_us>=s->gpu_create_us?s->decode_gpu_us-s->gpu_create_us:0,s->total_us,s->before.valid&&s->after.valid,
     s->before.user,s->after.user,s->before.valid&&s->after.valid?s->after.user-s->before.user:0,
     s->before.cdram,s->after.cdram,s->before.valid&&s->after.valid?s->after.cdram-s->before.cdram:0,
     s->before.phycont,s->after.phycont,s->before.valid&&s->after.valid?s->after.phycont-s->before.phycont:0);
   }else if(e->kind==1)fprintf(log_file,"ANIM_REQUEST view=%d zombie_type=%d path=%s page_frames=%d\n",e->view,e->zombie,e->path,e->frames);
   else fprintf(log_file,"ALMANAC_FOCUS view=%d zombie_type=%d\n",e->view,e->zombie);
  }
  if(prepare.count)fprintf(log_file,"ANIM_PREPARE samples=%u pages_attempted=%u total_us=%llu max_us=%llu queue_peak=%u last_view=%d last_zombie=%d\n",prepare.count,prepare.pages,prepare.total,prepare.max,prepare.queue_peak,focus_view,focus_zombie);
  if(dropped)fprintf(log_file,"DIAG_DROPPED events=%u incomplete_detail=1\n",dropped);
  fflush(log_file);
 }
 event_count=dropped=0;memset(&prepare,0,sizeof(prepare));last_flush=clock_us();previous_flush_us=last_flush-start;
}
void asset_diag_shutdown(void){flush();if(log_file)fclose(log_file);log_file=NULL;initialized=0;}
void asset_diag_begin(AssetLoadSample *s,const char *path){
 memset(s,0,sizeof(*s));s->path=path;s->source="unresolved";
 s->enabled=path&&strstr(path,"assets/game/almanac/")!=NULL;
 if(s->enabled){s->before=memory_now();s->started=clock_us();current_sample=s;gpu_depth=0;}
}
unsigned long long asset_diag_now(const AssetLoadSample *s){return s->enabled?clock_us():0;}
void asset_diag_read_done(AssetLoadSample *s,unsigned long long start){if(s->enabled)s->read_us+=clock_us()-start;}
void asset_diag_decode_done(AssetLoadSample *s,unsigned long long start){if(s->enabled)s->decode_gpu_us+=clock_us()-start;}
void asset_diag_source(AssetLoadSample *s,const char *source){if(s->enabled)s->source=source;}
void asset_diag_resolved(AssetLoadSample *s,const char *resolved){if(s->enabled)snprintf(s->resolved,sizeof(s->resolved),"%s",resolved?resolved:"");}
void asset_diag_end(AssetLoadSample *s,const vita2d_texture *texture){
 if(!s->enabled)return;
 if(current_sample==s)current_sample=NULL;
 s->total_us=clock_us()-s->started;s->after=memory_now();DiagEvent *e=event_new(0);if(!e)return;
 e->success=texture!=NULL;e->load=*s;snprintf(e->path,sizeof(e->path),"%s",s->path);snprintf(e->source,sizeof(e->source),"%s",s->source);
 /* Do not retain caller-owned path pointers in queued records. */
 e->load.path=NULL;e->load.source=NULL;
}
void asset_diag_almanac(int on){if(!on){flush();active=0;focus_view=focus_zombie=-1;}else{active=1;focus_view=focus_zombie=-1;}}
void asset_diag_focus(int view,int zombie){
 if(!active||(view==focus_view&&zombie==focus_zombie))return;
 focus_view=view;focus_zombie=zombie;(void)event_new(2);
}
void asset_diag_animation_request(const char *path,int frames){
 if(!active)return;
 DiagEvent *e=event_new(1);if(!e)return;
 snprintf(e->path,sizeof(e->path),"%s",path);e->frames=frames;
}
unsigned long long asset_diag_prepare_begin(void){return active?clock_us():0;}
void asset_diag_prepare_end(unsigned long long start,unsigned pages,unsigned queued){
 if(!start)return;
 unsigned long long elapsed=clock_us()-start;
 ++prepare.count;prepare.pages+=pages;prepare.total+=elapsed;
 if(elapsed>prepare.max)prepare.max=elapsed;
 if(queued>prepare.queue_peak)prepare.queue_peak=queued;
}
void asset_diag_poll(void){if(clock_us()-last_flush>=2000000ULL)flush();}
#ifdef PVZ_VITA_BUILD
/* Public factory wrappers stay on the caller's rendering thread. They time
 * CPU-side allocation/mapping/initialization, not asynchronous GPU execution. */
vita2d_texture *__real_vita2d_create_empty_texture(unsigned int w,unsigned int h);
vita2d_texture *__real_vita2d_create_empty_texture_format(unsigned int w,unsigned int h,SceGxmTextureFormat format);
static unsigned long long gpu_begin(void){
 if(!current_sample)return 0;
 if(gpu_depth++)return 0;
 ++current_sample->gpu_create_calls;return clock_us();
}
static void gpu_end(unsigned long long start){
 if(!current_sample)return;
 if(gpu_depth)--gpu_depth;
 if(start)current_sample->gpu_create_us+=clock_us()-start;
}
vita2d_texture *__wrap_vita2d_create_empty_texture(unsigned int w,unsigned int h){
 unsigned long long factory=texture_factory_begin();unsigned long long start=gpu_begin();vita2d_texture *t=__real_vita2d_create_empty_texture(w,h);texture_memory_compact_palette(t);texture_ledger_observe(t,TEX_LEDGER_FACTORY);gpu_end(start);texture_factory_end(factory);return t;
}
vita2d_texture *__wrap_vita2d_create_empty_texture_format(unsigned int w,unsigned int h,SceGxmTextureFormat format){
 unsigned long long factory=texture_factory_begin();unsigned long long start=gpu_begin();int indexed=format==SCE_GXM_TEXTURE_FORMAT_P8_ABGR;if(indexed)texture_palette_factory_scope(1);vita2d_texture *t=__real_vita2d_create_empty_texture_format(w,h,format);if(indexed)texture_palette_factory_scope(0);texture_memory_compact_palette(t);texture_ledger_observe(t,TEX_LEDGER_FACTORY);gpu_end(start);texture_factory_end(factory);return t;
}
#endif
#endif
