#define SDL_MAIN_HANDLED
#define inp pc_unused_port_inp
#include <SDL2/SDL.h>
#undef inp
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>
#include "app.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "battle.h"
#include "battle_perf.h"
#include "battle_internal.h"
#include "battle_geometry.h"
#include "battle_zombies.h"
#include "plant_behavior.h"
#include "plant_sprite.h"
#include "plant_visual_action.h"
#include "zombie_sprite.h"
#include "png_sprite_cache.h"
#include "sprite_pack.h"
#include "texture_retire.h"
#include "sprite_draw_stats.h"
#include "indexed_png.h"
#include "decoded_page_cache.h"
#include "pc_path.h"
#include <psp2/kernel/processmgr.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#endif

int pvz_perf_old_p8;int pvz_perf_compact_palettes=1;
static int aquatic_review;
static int delay_ms,scenario,night=1,sync_phase,paused,show_grid=1,show_shots=1,headless,real_grass;
static unsigned tick,capture_limit,run_id;
static unsigned long long injected_us;
static FILE *csv,*worklog;
static SpriteDrawStats hold_base;
static unsigned fail_base;
static TowerDefenseLevelConfig level;
static float zx[ZOMBIE_COUNT],phase[ZOMBIE_COUNT];
static unsigned char previous[SDL_NUM_SCANCODES];
static const char *case_names[]={"原反馈：32 株植物 + 10 只混合僵尸","相同僵尸，移除全部植物","相同植物，僵尸全部换普通","相同组合，动画起始时间同步","100 只普通僵尸","200 只普通僵尸","100 只混合僵尸 + 原植物","200 只混合僵尸 + 原植物"};
static unsigned long long clock_us(void){return sceKernelGetProcessTimeWide();}
void pvz_perf_decode_delay(void){unsigned long long t=clock_us();if(delay_ms)SDL_Delay((Uint32)delay_ms);injected_us+=clock_us()-t;}
void pvz_log_render_benchmark(int n){(void)n;}
unsigned pvz_render_benchmark_frames(void){return capture_limit;}
void pvz_render_benchmark_set_frames(unsigned n){capture_limit=n;}
void pvz_render_benchmark_parameters(int open){(void)open;}
void pvz_render_benchmark_done(unsigned ticks){(void)ticks;}
void pvz_log_scene_memory_event(const char *phase,int scene){(void)phase;(void)scene;}
void pvz_log_adventure_prewarm(unsigned step,unsigned long long elapsed_us,int target_index,int map_sprite){(void)step;(void)elapsed_us;(void)target_index;(void)map_sprite;}
void pvz_log_adventure_prewarm_skip(unsigned step,unsigned cdram_free,unsigned user_free){(void)step;(void)cdram_free;(void)user_free;}
void pvz_log_scene_transition(int scene,int completed){(void)scene;(void)completed;}
void boot_loading_overlay(float progress,int complete){(void)progress;(void)complete;}
vita2d_texture *sprite_load_png_buffer(void *data,size_t length){(void)length;return vita2d_load_PNG_buffer(data);}
static void log_work(const char *fmt,...){if(!worklog)return;va_list ap;va_start(ap,fmt);vfprintf(worklog,fmt,ap);va_end(ap);}
static float random_middle(float a,float b){return (a+b)*.5f;}
static int plant_type(const char *name){for(int i=0;i<TD_PLANT_COUNT;i++)if(!strcmp(TD_PLANTS[i].saveName,name))return i+1;return 0;}
static int zombie_type(const char *name){for(int i=0;i<TD_ZOMBIE_DEF_COUNT;i++)if(!strcmp(TD_ZOMBIE_DEFS[i].name,name))return i;return -1;}
static void plant(int row,int col,const char *name){
 int type=plant_type(name);if(!type)return;int slot=pb_slot_of(type);if(slot<0||slot>=TD_SLOT_COUNT)return;
 Plant *p=&g.plants[row][col][slot];memset(p,0,sizeof(*p));p->used=1;p->type=type;p->row=row;p->col=col;p->slot=slot;p->hp=TD_PLANTS[type-1].hitpoints;p->armed=1;p->visual_time=(row*7+col*11)*.113f;
 plant_sprite_new_instance(p);
}
static void spawn(int index,const char *name,int count){
 int type=zombie_type(name);if(type<0)return;
 int row=index%5;float col=count>10?5.9f+(index/5%16)*.145f:6.4f+(index/5)*1.25f;
 int slot=battle_zombies_spawn(&g,random_middle,type,row,W2SX(GRID_X+col*CELL_W));if(slot<0)return;
 Zombie *z=&g.zombies[slot];z->in_pool=1;z->pool_sink=!strncmp(name,"ZombieDuck",10)?0:40;z->zvar=index&1;
 zx[slot]=z->x;phase[slot]=(index*37%97)*.043f;
}
static void reset_case(void){
 int policy=png_sprite_cache_policy(),ahead=png_sprite_cache_lookahead(),warm=png_sprite_cache_warm();
 png_sprite_cache_init();png_sprite_cache_set_policy(policy);png_sprite_cache_set_lookahead(ahead);png_sprite_cache_set_warm(warm);
 memset(&level,0,sizeof(level));level.name="PC_PERF";level.map=night?"BackyardNightFull":"BackyardFull";level.lineMask=31;level.plantMask=31;level.sunManager.begin=9999;
 battle_start(&level,NULL,0);g.rng_state=0x13579bdu;g.plant_rng_state=0x13579bdu;g.sun=9999;g.is_day=!night;
 memset(g.mower_alive,0,sizeof(g.mower_alive));
 if(scenario!=1){
  for(int r=0;r<5;r++)for(int c=0;c<4;c++)plant(r,c,"PlantLilyPad");
  for(int r=0;r<5;r++)for(int c=4;c<6;c++)plant(r,c,"PlantCatTail");
  plant(2,0,"PlantHypnoShroomSun");plant(2,1,"PlantHypnoShroomSun");
 }
 int n=scenario==4||scenario==6?100:scenario==5||scenario==7?200:10;
 static const char *mixed[]={"ZombieNormal","ZombieNormal","ZombieNormal","ZombieNormal","ZombieNormal","ZombieFootball","ZombieFootball","ZombieGargantuar","ZombieNormalScreendoor","ZombieDuck"};
 for(int i=0;i<n;i++)spawn(i,(scenario==2||scenario==4||scenario==5)?"ZombieNormal":mixed[i%10],n);
 if(aquatic_review){
  memset(g.plants,0,sizeof(g.plants));memset(g.zombies,0,sizeof(g.zombies));
  static const char *names[]={"ZombieSnorkle","ZombieSnorkleTanglekelp","ZombieSnorkleDoomTanglekelp"};
  for(int i=0;i<6;++i){spawn(i,names[i%3],10);Zombie *z=&g.zombies[i];
   z->row=2+i/3;z->x=cell_cx(4+2*(i%3));zx[i]=z->x;z->in_pool=1;z->pool_sink=40;z->eating=i>=3;z->dolphin_eat_t=0;}
 }

 tick=0;paused=0;injected_us=0;++run_id;sprite_draw_stats_lifetime(&hold_base);fail_base=zombie_sprite_state_failures();
 png_sprite_cache_workset_group(3,level.map,case_names[scenario],0x13579bdu);
 png_sprite_cache_workset_correctness(sprite_draw_stats_lifetime,zombie_sprite_state_failures);
 if(worklog){fprintf(worklog,"PC_MODEL revision=%s palette=%s cpu_backing_budget=%llu physical_pixels=SDL_RGBA cpu_cache_actual_pixels=RGBA\n",PVZ_OPTIMIZATION_REVISION,pvz_perf_compact_palettes?"compact":"legacy",decoded_page_cache_get_budget());fprintf(worklog,"PC_RUN run=%u case=%d fixture=render_only fixed_step_hz=60 seed=20281789 budget_bytes=%llu page_frames=4 prepare_budget_us=5000 p8=%s injected_page_delay_ms=%d phase=%s platform=PC_SDL2 memory=Vita_model_not_PC_actual\n",run_id,scenario,png_sprite_cache_get_budget(),pvz_perf_old_p8?"old-threshold":"allocation-cost",delay_ms,(sync_phase||scenario==3)?"sync":"staggered");fflush(worklog);}
}
static void animate(void){
 float t=(float)tick/60.0f;g.t=t;g.frames=tick;
 if(aquatic_review){for(int i=0;i<6;++i)g.zombies[i].anim=t;return;}
 for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++)for(int s=0;s<TD_SLOT_COUNT;s++){
  Plant *p=&g.plants[r][c][s];if(!p->used)continue;
  float ph=(sync_phase||scenario==3)?0:(r*7+c*11)*.113f;p->visual_time=t+ph;
  const char *name=TD_PLANTS[p->type-1].saveName;
  const PlantActionProfile *action=plant_visual_profile(name,PLANT_VISUAL_FIRE);
  if(action && !strcmp(name,"PlantCatTail")){
   float a=fmodf(t+ph,1.5f);p->visual_action.kind=a<action->frames/action->fps?PLANT_VISUAL_FIRE:0;p->visual_action.elapsed=a;
  }
 }
 for(int i=0;i<ZOMBIE_COUNT;i++){
  Zombie *z=&g.zombies[i];if(!z->used)continue;
  float ph=(sync_phase||scenario==3)?0:phase[i];float a=t+ph;
  z->anim=a;z->x=zx[i]+S(4)*sinf(t*.5f);z->eating=fmodf(a,12)>8;z->hp=z->max_hp;
 }
 memset(g.bullets,0,sizeof(g.bullets));
 if(show_shots&&scenario!=1){
  for(int i=0;i<20;i++){
   Bullet *b=&g.bullets[i];float f=fmodf(t*1.1f+i*.17f,1.0f);b->used=1;b->row=i%5;b->ptype=3;b->track=1;b->dir=1;b->vx=300;b->speed=300;b->dmg=20;
   b->x=cell_cx(4)+S(CELL_W*3.8f)*f;b->y=cell_cy(i%5)-S(25)+S(8)*sinf(f*6.28f);
  }
 }
}
static void textf(float x,float y,const char *fmt,...){char b[256];va_list ap;va_start(ap,fmt);vsnprintf(b,sizeof(b),fmt,ap);va_end(ap);draw_text(x,y,1.65f,RGBA8(236,240,228,255),b);}
static void grid(void){
 if(!show_grid)return;
 for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++){
  float x=W2SX(GRID_X+c*CELL_W),y=W2SY(GRID_Y+r*CELL_H),w=S(CELL_W),h=S(CELL_H);
  vita2d_draw_line(x,y,x+w,y,RGBA8(250,230,100,100));vita2d_draw_line(x,y,x,y+h,RGBA8(250,230,100,100));
 }
 float x=W2SX(GRID_X),y=W2SY(GRID_Y),w=S(COLS*CELL_W),h=S(ROWS*CELL_H);vita2d_draw_line(x,y+h,x+w,y+h,RGBA8(250,230,100,100));vita2d_draw_line(x+w,y,x+w,y+h,RGBA8(250,230,100,100));
}
static void panel(unsigned long long frame_us,unsigned long long window_max,unsigned long long prepare_us){
 PngSpriteCacheStats m;SpriteDrawStats d;png_sprite_cache_metrics(&m);sprite_draw_stats_lifetime(&d);
 unsigned long long samples,p95,p99,mx;unsigned missing;png_sprite_cache_workset_timing_snapshot(&samples,&p95,&p99,&mx,&missing);
 vita2d_draw_rectangle(960,0,320,720,RGBA8(28,35,30,255));vita2d_draw_rectangle(0,544,960,176,RGBA8(28,35,30,255));
 textf(972,12,"PC 动画分页诊断");textf(972,43,"F%d：%s",scenario+1,paused?"已暂停":"运行中");
 textf(972,74,"预算 %llu MiB / 准备 5 ms",png_sprite_cache_get_budget()/1048576ULL);textf(972,101,"分页 4 帧；条目 512");textf(972,128,"缓存模型 %.2f MiB",m.resident_bytes/1048576.0);
 textf(972,155,"模型峰值 %.2f MiB",m.peak_resident_bytes/1048576.0);textf(972,182,"累计加载 %u",m.loads);textf(972,209,"累计淘汰 %u",m.evictions);
 textf(972,236,"短期重载 %u",m.short_reloads);textf(972,263,"缺页帧 %u",missing);textf(972,290,"僵尸保帧 %llu",(unsigned long long)(d.zombie_holds-hold_base.zombie_holds));
 textf(972,317,"植物保帧 %llu",(unsigned long long)(d.plant_holds-hold_base.plant_holds));textf(972,344,"加载失败 %u",m.failures);
 textf(972,371,"本帧 %.2f ms",frame_us/1000.0);textf(972,398,"最近窗口最大 %.2f ms",window_max/1000.0);
 textf(972,425,"本轮 P95 上界 %.2f ms",p95/1000.0);textf(972,452,"本轮 P99 上界 %.2f ms",p99/1000.0);textf(972,479,"本轮最长 %.2f ms",mx/1000.0);
 textf(972,506,"本次准备 %.2f ms",prepare_us/1000.0);textf(972,540,"F10 额外延迟：%d ms",delay_ms);textf(972,567,"F11 P8：%s",pvz_perf_old_p8?"旧门槛":"按实际成本");
 textf(972,594,"F12 淘汰：%s",png_sprite_cache_policy()?"动态":"LRU");textf(972,621,"L 预取：%s",png_sprite_cache_lookahead()?"开":"关");textf(972,648,"W 热页预取：%s",png_sprite_cache_warm()?"开":"关");
 textf(12,552,"F%d %s",scenario+1,case_names[scenario]);textf(12,580,"F1-F8 切场景  F9 真实战斗自动测试  R 重跑    空格 暂停    ESC 退出");
 textf(12,608,"N 满水白天/夜晚    G 网格    S 同步/错峰    P 发射物");
 textf(12,636,"满水网格已下移 25 屏幕像素；相位 %s；逻辑帧 %u",(sync_phase||scenario==3)?"同步":"错峰",tick);
 textf(12,664,"这是固定场景渲染测试。%llu MiB 是 Vita 缓存模型，不是 PC 实际显存或 CPU 速度。",png_sprite_cache_get_budget()/1048576ULL);
 textf(12,691,"C 主内存副本 %llu MiB   M 调色板模型 %s   CSV/工作集日志见 logs/",decoded_page_cache_get_budget()/1048576,pvz_perf_compact_palettes?"4KiB":"256KiB");
}
static int zombie_review,review_eat;static float review_time=0.8f;
static void draw_zombie_review(void){
 static const char *names[]={"ZombieNormal","ZombieNormalBucket","ZombieFlag","ZombieNormalScreendoor","ZombieLadder","ZombieLadderFB","ZombieLadderFumeShroom","ZombieShieldArmor","ZombieBobsledTeam","ZombieBobsledMember","ZombieDuckRider","ZombieGardener","ZombieGargantuarPaper","ZombieFatGold","ZombieShark"};
 vita2d_draw_rectangle(0,0,1280,720,RGBA8(148,155,148,255));
 for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);++i){
  const TowerDefenseZombieDef *def=td_zombie_find(names[i]);int type=(int)(def-TD_ZOMBIE_DEFS);
  float x=160+(i%4)*320,y=170+(i/4)*180;
  draw_text(x-150,y-165,1.0f,RGBA8(12,16,12,255),names[i]);
  zombie_sprite_set_preview((int)i,0x524556494557ULL);zombie_sprite_set_pool(0);zombie_sprite_set_dolphin(0);
  draw_zombie_sprite(type,x,y-120,120,review_eat?ZS_EAT:ZS_WALK,0,review_time,1,1,0,0,0);
 }
 zombie_sprite_set_entity(NULL,-1,0);
}
static int key(const Uint8 *keys,SDL_Scancode k){return keys[k]&&!previous[k];}
extern int pc_perf_save_bmp(const char*path);
int main(int argc,char **argv){
 const char *screenshot=NULL;
 (void)png_sprite_cache_set_budget(96ULL*1024*1024);decoded_page_cache_budget(64ULL*1024*1024);
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"--frames")&&i+1<argc)capture_limit=(unsigned)atoi(argv[++i]);
  else if(!strcmp(argv[i],"--scene")&&i+1<argc)scenario=atoi(argv[++i])%8;
  else if(!strcmp(argv[i],"--delay-ms")&&i+1<argc)delay_ms=atoi(argv[++i]);
  else if(!strcmp(argv[i],"--gpu-cache-mb")&&i+1<argc){if(!png_sprite_cache_set_budget((unsigned long long)atoi(argv[++i])*1024*1024))return 2;}
  else if(!strcmp(argv[i],"--cpu-cache-mb")&&i+1<argc)decoded_page_cache_budget((unsigned long long)atoi(argv[++i])*1024*1024);
  else if(!strcmp(argv[i],"--policy")&&i+1<argc)png_sprite_cache_set_policy(!strcmp(argv[++i],"dynamic"));
  else if(!strcmp(argv[i],"--legacy-palettes"))pvz_perf_compact_palettes=0;
  else if(!strcmp(argv[i],"--old-p8"))pvz_perf_old_p8=1;
  else if(!strcmp(argv[i],"--grass-fixture")&&i+1<argc)battle_perf_set_fixture(atoi(argv[++i]));
  else if(!strcmp(argv[i],"--grass-test"))real_grass=1;
  else if(!strcmp(argv[i],"--zombie-review"))zombie_review=1;
  else if(!strcmp(argv[i],"--aquatic-review"))aquatic_review=1;
  else if(!strcmp(argv[i],"--review-eat"))review_eat=1;
  else if(!strcmp(argv[i],"--review-time")&&i+1<argc)review_time=(float)atof(argv[++i]);
  else if(!strcmp(argv[i],"--headless"))headless=1;
  else if(!strcmp(argv[i],"--screenshot")&&i+1<argc)screenshot=argv[++i];
 }
 { extern const char *pc_datadir(void); unsigned long long bb=0; int rr=sprite_pack_probe("assets/game/plants_anim/LilyPad/Idle__part000.png",&bb); fprintf(stderr,"PROBE_DIAG r=%d bytes=%llu datadir=%s\n",rr,bb,pc_datadir()); }
 if(headless)SDL_setenv("SDL_VIDEODRIVER","dummy",1);
 SDL_SetMainReady();vita2d_init();
 const char *base=SDL_GetBasePath();if(base){
#ifdef _WIN32
 _chdir(base);
#else
 chdir(base);
#endif
 }
 char folder[128],workpath[160],csvpath[160];time_t stamp=time(NULL);struct tm *local=localtime(&stamp);
 snprintf(folder,sizeof(folder),"logs/%04d%02d%02d-%02d%02d%02d",local->tm_year+1900,local->tm_mon+1,local->tm_mday,local->tm_hour,local->tm_min,local->tm_sec);
#ifdef _WIN32
 _mkdir("logs");_mkdir(folder);
#else
 mkdir("logs",0777);mkdir(folder,0777);
#endif
 snprintf(workpath,sizeof(workpath),"%s/perf_workset.log",folder);snprintf(csvpath,sizeof(csvpath),"%s/perf_samples.csv",folder);
 worklog=fopen(workpath,"wb");csv=fopen(csvpath,"wb");if(worklog)setvbuf(worklog,NULL,_IOFBF,32768);if(csv)setvbuf(csv,NULL,_IOFBF,32768);
 if(csv)fprintf(csv,"run,case,tick,phase_sync,old_p8,delay_ms,policy,lookahead,frame_us,window_max_us,prepare_us,p95_upper_us,p99_upper_us,max_us,resident_bytes,peak_bytes,loads,evictions,short_reloads,misses,failures,missing_frames,zombie_holds,plant_holds,pose_failures,injected_us\n");
 input_init();render_init();zsprite_init();png_sprite_cache_workset_logger(log_work);app.scene=SCENE_BATTLE;reset_case();if(real_grass)battle_perf_start();
 unsigned long long prev=clock_us(),last_frame=0,window_max=0,prep=0;
 unsigned rendered=0;
 while(app.scene!=SCENE_COUNT){
  unsigned long long now=clock_us();last_frame=now-prev;prev=now;if(last_frame>window_max)window_max=last_frame;
  png_sprite_cache_workset_interval(last_frame);input_update(1.0f/60.0f);const Uint8 *keys=SDL_GetKeyboardState(NULL);int reset=0;
  for(int i=0;i<8;i++)if(key(keys,(SDL_Scancode)(SDL_SCANCODE_F1+i))){scenario=i;reset=1;}
  if(key(keys,SDL_SCANCODE_ESCAPE))break;
  if(key(keys,SDL_SCANCODE_F9)&&!battle_perf_active()){real_grass=1;battle_perf_start();}
  if(key(keys,SDL_SCANCODE_R))reset=1;
  if(key(keys,SDL_SCANCODE_SPACE))paused=!paused;
  if(key(keys,SDL_SCANCODE_N)){night=!night;reset=1;}
  if(key(keys,SDL_SCANCODE_G))show_grid=!show_grid;
  if(key(keys,SDL_SCANCODE_P)){show_shots=!show_shots;reset=1;}
  if(key(keys,SDL_SCANCODE_S)){sync_phase=!sync_phase;reset=1;}
  if(key(keys,SDL_SCANCODE_F10)){delay_ms=delay_ms==0?2:delay_ms==2?6:delay_ms==6?12:0;reset=1;}
  if(key(keys,SDL_SCANCODE_F11)){pvz_perf_old_p8=!pvz_perf_old_p8;reset=1;}
  if(key(keys,SDL_SCANCODE_F12)){png_sprite_cache_set_policy(!png_sprite_cache_policy());reset=1;}
  if(key(keys,SDL_SCANCODE_L)){png_sprite_cache_set_lookahead(!png_sprite_cache_lookahead());reset=1;}
  if(key(keys,SDL_SCANCODE_M)){pvz_perf_compact_palettes=!pvz_perf_compact_palettes;reset=1;}
  if(key(keys,SDL_SCANCODE_C)){decoded_page_cache_budget(decoded_page_cache_get_budget()?0:64ULL*1024*1024);reset=1;}
  if(key(keys,SDL_SCANCODE_W)){png_sprite_cache_set_warm(!png_sprite_cache_warm());reset=1;}
  memcpy(previous,keys,sizeof(previous));
  if(reset&&!real_grass){png_sprite_cache_workset_report(1);reset_case();window_max=0;prev=clock_us();}
  unsigned long long u0=clock_us();if(real_grass)battle_perf_update();else {if(!paused)++tick;if(!zombie_review)animate();}unsigned long long update_us=clock_us()-u0;
  unsigned long long p0=clock_us();png_sprite_cache_prepare();prep=clock_us()-p0;
  sprite_draw_stats_begin_frame();vita2d_start_drawing();vita2d_clear_screen();png_sprite_cache_begin_draw();unsigned long long d0=clock_us();if(real_grass)battle_perf_draw();else if(zombie_review)draw_zombie_review();else{battle_draw();if(!aquatic_review){grid();panel(last_frame,window_max,prep);}}unsigned long long draw_us=clock_us()-d0;png_sprite_cache_end_draw();
  if(screenshot&&((capture_limit&&rendered+1==capture_limit)||(real_grass&&battle_perf_finished())))pc_perf_save_bmp(screenshot);
  vita2d_end_drawing();vita2d_swap_buffers();texture_retire_finish_frame();if(real_grass)battle_perf_frame(update_us,prep,draw_us,0,0);
  if(++rendered%120==0 || (capture_limit&&rendered==capture_limit)){
   PngSpriteCacheStats m;SpriteDrawStats d;png_sprite_cache_metrics(&m);sprite_draw_stats_lifetime(&d);unsigned long long samples,p95,p99,mx;unsigned missing;png_sprite_cache_workset_timing_snapshot(&samples,&p95,&p99,&mx,&missing);
   if(csv){fprintf(csv,"%u,%d,%u,%d,%d,%d,%d,%d,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%u,%u,%u,%u,%u,%u,%llu,%llu,%u,%llu\n",run_id,scenario,tick,sync_phase||scenario==3,pvz_perf_old_p8,delay_ms,png_sprite_cache_policy(),png_sprite_cache_lookahead(),last_frame,window_max,prep,p95,p99,mx,m.resident_bytes,m.peak_resident_bytes,m.loads,m.evictions,m.short_reloads,m.misses,m.failures,missing,(unsigned long long)(d.zombie_holds-hold_base.zombie_holds),(unsigned long long)(d.plant_holds-hold_base.plant_holds),zombie_sprite_state_failures()-fail_base,injected_us);fflush(csv);}
   png_sprite_cache_workset_report(0);if(worklog)fflush(worklog);window_max=0;
  }
  if(real_grass&&battle_perf_finished())break;
  if(capture_limit&&rendered>=capture_limit)break;
  if(!headless){unsigned long long used=clock_us()-now;if(used<16000)SDL_Delay((Uint32)((16000-used)/1000));}
 }
 if(real_grass)battle_perf_end();png_sprite_cache_workset_logger(log_work);png_sprite_cache_workset_report(1);if(csv)fclose(csv);if(worklog)fclose(worklog);zsprite_shutdown();return 0;
}
