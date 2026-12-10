/* Sampled CPU-side rendering timing. Nested phases are inclusive, not additive. */
#if PVZ_PERF_STATS
#define SDS_PROFILE_STRIDE 64u
#define SDS_PROFILE_BINS 1026u
static struct {unsigned long long us,max_us,max_call,calls;unsigned hist[SDS_PROFILE_BINS];} sds_phases[SDS_PHASE_COUNT];
static unsigned long long sds_frame_us[SDS_PHASE_COUNT],sds_frame_calls[SDS_PHASE_COUNT];
static unsigned sds_depth[SDS_PHASE_COUNT],sds_tick,sds_frames,sds_timer_reads;
static int sds_any,sds_previous;
int sprite_profile_active;
unsigned long long sprite_profile_begin_active(int phase){
 if(phase<0||phase>=SDS_PHASE_COUNT)return 0;
 if(sds_depth[phase]++)return 0;
 ++sds_timer_reads;return sceKernelGetProcessTimeWide();
}
void sprite_profile_end_active(int phase,unsigned long long start){
 if(phase<0||phase>=SDS_PHASE_COUNT||!sds_depth[phase])return;
 --sds_depth[phase];if(!start)return;
 ++sds_timer_reads;unsigned long long us=sceKernelGetProcessTimeWide()-start;
 sds_frame_us[phase]+=us;++sds_frame_calls[phase];
 if(us>sds_phases[phase].max_call)sds_phases[phase].max_call=us;
}
void sprite_profile_begin_frame(void){
 memset(sds_frame_us,0,sizeof(sds_frame_us));memset(sds_frame_calls,0,sizeof(sds_frame_calls));memset(sds_depth,0,sizeof(sds_depth));
 sprite_profile_active=(++sds_tick%SDS_PROFILE_STRIDE)==0;sds_any=sprite_profile_active;
}
void sprite_profile_end_frame(void){
 sds_previous=sds_any;
 if(sprite_profile_active){
  ++sds_frames;
  for(int i=0;i<SDS_PHASE_COUNT;i++){
   unsigned long long us=sds_frame_us[i];sds_phases[i].us+=us;sds_phases[i].calls+=sds_frame_calls[i];
   if(us>sds_phases[i].max_us)sds_phases[i].max_us=us;
   unsigned long long bin=(us+99)/100;if(bin>=SDS_PROFILE_BINS)bin=SDS_PROFILE_BINS-1;
   ++sds_phases[i].hist[bin];
  }
 }
 sprite_profile_active=0;
}
int sprite_profile_previous_frame(void){return sds_previous;}
void sprite_profile_reset(void){
 memset(sds_phases,0,sizeof(sds_phases));memset(sds_depth,0,sizeof(sds_depth));
 sds_frames=sds_tick=sds_timer_reads=0;sprite_profile_active=0;
}
static unsigned long long sds_percentile(int phase,unsigned pct){
 if(!sds_frames)return 0;
 unsigned target=(sds_frames*pct+99)/100,sum=0;
 for(unsigned i=0;i<SDS_PROFILE_BINS;i++){sum+=sds_phases[phase].hist[i];if(sum>=target)return i==SDS_PROFILE_BINS-1?sds_phases[phase].max_us:(unsigned long long)i*100;}
 return sds_phases[phase].max_us;
}
void sprite_profile_report(void(*emit)(const char*,...),unsigned group){
 if(!emit||!sds_frames)return;
 static const char *names[]={"zombie_total","plant_total","cache_lookup","workset_tracking","sdk_draw","vertex_pool","gxm_texture_bind","gxm_draw","frame_begin","frame_end","swap","vblank","scene_draw","zombie_quad_math","update_plants","update_zombies","update_projectiles"};
 emit("RENDER_PROFILE group=%u sampled_frames=%u stride=%u timer_reads=%u quantile_bin_us=100 scope=cpu_calls inclusive=1\n",group,sds_frames,SDS_PROFILE_STRIDE,sds_timer_reads);
 for(int i=0;i<SDS_PHASE_COUNT;i++)emit("RENDER_PHASE group=%u phase=%s calls=%llu total_us=%llu avg_sampled_frame_us=%llu p95_upper_us=%llu p99_upper_us=%llu frame_max_us=%llu call_max_us=%llu\n",group,names[i],sds_phases[i].calls,sds_phases[i].us,sds_phases[i].us/sds_frames,sds_percentile(i,95),sds_percentile(i,99),sds_phases[i].max_us,sds_phases[i].max_call);
}
#endif
#if defined(PVZ_VITA_BUILD) && PVZ_PERF_STATS
int __real_sceGxmDraw(SceGxmContext*,SceGxmPrimitiveType,SceGxmIndexFormat,const void*,unsigned);
int __wrap_sceGxmDraw(SceGxmContext*c,SceGxmPrimitiveType p,SceGxmIndexFormat f,const void*d,unsigned n){unsigned long long t=sprite_profile_begin(SDS_PHASE_GXM_DRAW);int r=__real_sceGxmDraw(c,p,f,d,n);sprite_profile_end(SDS_PHASE_GXM_DRAW,t);return r;}
int __real_sceGxmSetFragmentTexture(SceGxmContext*,unsigned,const SceGxmTexture*);
int __wrap_sceGxmSetFragmentTexture(SceGxmContext*c,unsigned i,const SceGxmTexture*t){unsigned long long s=sprite_profile_begin(SDS_PHASE_GXM_BIND);int r=__real_sceGxmSetFragmentTexture(c,i,t);sprite_profile_end(SDS_PHASE_GXM_BIND,s);return r;}
void *__real_vita2d_pool_memalign(unsigned,unsigned);
void *__wrap_vita2d_pool_memalign(unsigned n,unsigned a){unsigned long long s=sprite_profile_begin(SDS_PHASE_VERTEX_POOL);void*p=__real_vita2d_pool_memalign(n,a);sprite_profile_end(SDS_PHASE_VERTEX_POOL,s);return p;}
void __real_vita2d_draw_array_textured(const vita2d_texture*,SceGxmPrimitiveType,const vita2d_texture_vertex*,size_t,unsigned);
void __wrap_vita2d_draw_array_textured(const vita2d_texture*t,SceGxmPrimitiveType p,const vita2d_texture_vertex*v,size_t n,unsigned color){unsigned long long s=sprite_profile_begin(SDS_PHASE_SDK_DRAW);__real_vita2d_draw_array_textured(t,p,v,n,color);sprite_profile_end(SDS_PHASE_SDK_DRAW,s);}
void __real_vita2d_draw_texture_tint_part_scale(const vita2d_texture*,float,float,float,float,float,float,float,float,unsigned);
void __wrap_vita2d_draw_texture_tint_part_scale(const vita2d_texture*t,float x,float y,float tx,float ty,float tw,float th,float sx,float sy,unsigned col){unsigned long long s=sprite_profile_begin(SDS_PHASE_SDK_DRAW);__real_vita2d_draw_texture_tint_part_scale(t,x,y,tx,ty,tw,th,sx,sy,col);sprite_profile_end(SDS_PHASE_SDK_DRAW,s);}
#endif
