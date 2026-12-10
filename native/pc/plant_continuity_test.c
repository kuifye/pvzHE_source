#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "plant_sprite.c"
#if PVZ_PERF_STATS
int sprite_profile_active;
unsigned long long sprite_profile_begin_active(int p){(void)p;return 0;}
void sprite_profile_end_active(int p,unsigned long long t){(void)p;(void)t;}
#endif

struct vita2d_texture {int page,action,back;};
static struct vita2d_texture tex[3][32];
static unsigned ready_idle=~0u,ready_action=~0u,ready_back=~0u;
static unsigned long long serial;
static int gpu_calls,last_frame,last_action,last_back;static unsigned submitted_pages;
unsigned long long sprite_draw_stats_serial(int p){(void)p;return serial;}
void sprite_draw_stats_record(const vita2d_texture *t,int p){(void)t;(void)p;++serial;}
void sprite_draw_stats_hold(int p,int e){(void)p;(void)e;}
vita2d_texture *png_sprite_page_exact_ex(const char *path,int frames,int frame,int *local,int *count,int gray){
 (void)gray;int action=strstr(path,"Fire")!=NULL,back=strstr(path,"Back")!=NULL;
 unsigned ready=back?ready_back:action?ready_action:ready_idle;int page=frame/4;
 if(!(ready&(1u<<page)))return NULL;
 int kind=back?2:action;tex[kind][page]=(struct vita2d_texture){page,action,back};
 *local=frame%4;*count=frames-page*4<4?frames-page*4:4;return &tex[kind][page];
}
vita2d_texture *png_sprite_page_ex(const char *p,int f,int n,int*l,int*c,int g){return png_sprite_page_exact_ex(p,f,n,l,c,g);}
void png_sprite_page_request_ex(const char*p,int f,int n,int g){(void)p;(void)f;(void)n;(void)g;}
int vita2d_texture_get_width(const vita2d_texture*t){(void)t;return 512;}
int vita2d_texture_get_height(const vita2d_texture*t){(void)t;return 128;}
void vita2d_draw_texture_tint_part_scale(const vita2d_texture*t,float x,float y,float u,float v,float w,float h,float sx,float sy,unsigned c){
 (void)x;(void)y;(void)v;(void)w;(void)h;(void)sx;(void)sy;(void)c;
 submitted_pages|=1u<<t->page;++gpu_calls;last_frame=t->page*4+(int)(u/128);last_action=t->action;last_back=t->back;
}
void *vita2d_pool_memalign(unsigned n,unsigned a){(void)n;(void)a;static vita2d_texture_vertex v[4];return v;}
void vita2d_draw_array_textured(vita2d_texture*t,SceGxmPrimitiveType k,const vita2d_texture_vertex*v,size_t n,unsigned c){(void)k;(void)v;(void)n;(void)c;++gpu_calls;last_frame=t->page*4;}
static int draw(const char *name,double t,int action,double at){return plant_sprite_draw_ex_facing_state(name,100,200,128,t,action,at,0,0,~0u,PLANT_STATE_IDLE,0);}
void png_sprite_cache_workset_replay(int begin){(void)begin;}
void png_sprite_cache_workset_context(const char*n,int a,int l,float f){(void)n;(void)a;(void)l;(void)f;}
void png_sprite_cache_workset_layer(const char*p,int n,int f,int g){(void)p;(void)n;(void)f;(void)g;}
int main(void){
 int entities[320]={0};const char *name="PlantSunPeashooter";
 plant_sprite_reset_instances();plant_sprite_new_instance(&entities[0]);plant_sprite_bind_instance(&entities[0]);
 ready_idle=1;assert(draw(name,0,0,0)==1&&last_frame==0);int n=gpu_calls;
 assert(draw(name,.7,0,0)==1&&gpu_calls==n+1&&last_frame==0);
 ready_idle|=4;assert(draw(name,.7,0,0)==1&&last_frame==8);
 ready_action=0;n=gpu_calls;assert(draw(name,.8,PLANT_VISUAL_FIRE,.8)==1&&gpu_calls==n+1&&!last_action&&last_frame==8);
 ready_action=~0u;assert(draw(name,.8,PLANT_VISUAL_FIRE,.8)==1&&last_action);
 ready_action=0;ready_idle=0;n=gpu_calls;plant_sprite_new_instance(&entities[0]);plant_sprite_bind_instance(&entities[0]);
 assert(draw(name,.7,0,0)==1&&gpu_calls==n); /* no predecessor, no borrowed placeholder */
 ready_idle=~0u;plant_sprite_reset_instances();
 for(int i=0;i<300;i++){plant_sprite_new_instance(&entities[i]);plant_sprite_bind_instance(&entities[i]);assert(draw(name,(i%4)/12.0+.001,0,0)==1);}
 ready_idle=1;
 for(int i=0;i<300;i++){plant_sprite_bind_instance(&entities[i]);assert(draw(name,.7,0,0)==1);assert(last_frame==i%4);}
 /* The same entity can move, while its identity remains stable. */
 plant_sprite_bind_instance(&entities[3]);assert(plant_sprite_draw_ex_facing_state(name,700,100,128,.8,0,0,0,0,~0u,0,0)==1&&last_frame==3);
 /* Rewinding time must invalidate a snapshot rather than resurrect a future pose. */
 ready_idle=0;n=gpu_calls;assert(draw(name,.1,0,0)==1&&gpu_calls==n);
 ready_idle=ready_back=~0u;plant_sprite_new_instance(&entities[0]);plant_sprite_bind_instance(&entities[0]);
 assert(plant_sprite_draw_split_facing("PlantPumpkin",100,200,128,0,0,0,0,0,0,~0u)==1);
 assert(plant_sprite_draw_split_facing("PlantPumpkin",100,200,128,0,0,0,0,1,0,~0u)==1);
 ready_back=1;n=gpu_calls;
 assert(plant_sprite_draw_split_facing("PlantPumpkin",100,200,128,.7,0,0,0,0,0,~0u)==1&&last_frame==0&&last_back);
 assert(plant_sprite_draw_split_facing("PlantPumpkin",100,200,128,.7,0,0,0,1,0,~0u)==1&&last_frame==0&&!last_back&&gpu_calls==n+2);
 ready_idle=ready_back=~0u;plant_sprite_new_instance(&entities[1]);plant_sprite_bind_instance(&entities[1]);submitted_pages=0;
 assert(draw(PUFF_CLUSTER_PLANT,0,0,0)==1);unsigned baseline_pages=submitted_pages;
 ready_idle=baseline_pages;n=gpu_calls;assert(draw(PUFF_CLUSTER_PLANT,1.3,0,0)==1&&gpu_calls==n+PUFF_CLUSTER_N);
 ready_idle=ready_back=~0u;plant_sprite_new_instance(&entities[2]);plant_sprite_bind_instance(&entities[2]);assert(draw("PlantPumpkin",0,0,0)==1);
 ready_back=1;n=gpu_calls;assert(draw("PlantPumpkin",.7,0,0)==1&&gpu_calls==n+2&&last_frame==0);
 plant_sprite_reset_instances();n=gpu_calls;ready_idle=ready_back=0;plant_sprite_bind_instance(&entities[0]);assert(draw(name,.7,0,0)==1&&gpu_calls==n);
 puts("PASS plant exact-pose replay, action loading, 300 identities, slot reuse, movement, time rewind, split layer pairing and scene reset");
}
