/* Opt-in real battle workload. No campaign settlement, profile writes or fake sprites. */
#include "battle_perf.h"
#include "app.h"
#include "battle_internal.h"
#include "battle.h"
#include "battle_actions.h"
#include "battle_achievements.h"
#include "battle_zombies.h"
#include "battle_render.h"
#include "png_sprite_cache.h"
#include "sprite_draw_stats.h"
#include "zombie_sprite.h"
#include "texture_retire.h"
#include "decoded_page_cache.h"
#include "texture_memory.h"
#include "input.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/io/stat.h>
#ifdef PVZ_VITA_BUILD
#include <psp2/kernel/sysmem.h>
#include <malloc.h>
#endif
static int active,stage,done,old_policy,old_ahead,old_warm,io_error;
static int forced_fixture=-1;
void battle_perf_set_fixture(int fixture){forced_fixture=fixture>=0&&fixture<4?fixture:-1;}
static int fixture_index(void){return forced_fixture>=0?forced_fixture:stage%4;}
static unsigned tick,total_tick,prng,death_begins;
static uint64_t death_generation[ZOMBIE_COUNT];
static unsigned long long stage_start,previous,flush_us,old_cpu_budget,old_gpu_budget;
static App saved_app;
static TowerDefenseLevelConfig level;
static TowerDefenseLevelWaveConfig empty_wave;
static FILE *frames,*details,*summary;
static char label[96],directory[160],csv_buffer[65536],detail_buffer[32768];
static unsigned used;
static int fixture[GRID_MAX_ROWS][GRID_MAX_COLS][TD_SLOT_COUNT];
static char rows[120][640];
static PngSpriteCacheStats previous_cache_stats;

static unsigned long long counter_delta(unsigned long long current,
                                        unsigned long long previous_value) {
    return current >= previous_value ? current - previous_value : current;
}
static unsigned long long now_us(void){return sceKernelGetProcessTimeWide();}
int battle_perf_active(void){return active;}
int battle_perf_finished(void){return done;}
const char *battle_perf_label(void){return label;}
void battle_perf_log(const char *fmt,...){
 if(!details)return;va_list ap,copy;va_start(ap,fmt);va_copy(copy,ap);
 if(vfprintf(details,fmt,ap)<0)io_error=1;va_end(ap);
 if(summary&&(!strncmp(fmt,"SUMMARY",7)||!strncmp(fmt,"STAGE",5)||!strncmp(fmt,"GAMEPLAY_DIGEST",15)||!strncmp(fmt,"BATTLE_PERF",11)))if(vfprintf(summary,fmt,copy)<0)io_error=1;
 va_end(copy);
}
static unsigned random_u(void){prng^=prng<<13;prng^=prng>>17;prng^=prng<<5;return prng;}
static float range(float a,float b){return a+(b-a)*(random_u()&65535)/65535.0f;}
static int ptype(const char *name){for(int i=0;i<TD_PLANT_COUNT;i++)if(!strcmp(name,TD_PLANTS[i].saveName))return i+1;return 0;}
static int ztype(const char *name){for(int i=0;i<TD_ZOMBIE_DEF_COUNT;i++)if(!strcmp(name,TD_ZOMBIE_DEFS[i].name))return i;return -1;}
static void flush_rows(void){unsigned long long start=now_us();if(frames){for(unsigned i=0;i<used;i++)if(fputs(rows[i],frames)<0)io_error=1;if(fflush(frames))io_error=1;}used=0;if(details&&fflush(details))io_error=1;if(summary&&fflush(summary))io_error=1;flush_us=now_us()-start;}
static void put(int r,int c,const char *name){int type=ptype(name);if(type)battle_actions_preplant(&g,type,r,c);else battle_perf_log("MISSING_PLANT %s\n",name);}
static const char *mixed[]={"ZombieNormal","ZombieNormal","ZombieNormal","ZombieNormal","ZombieNormal","ZombieFootball","ZombieFootball","ZombieGargantuar","ZombieNormalScreendoor","ZombieDuck"};
static int population(void){int n=0;for(int i=0;i<ZOMBIE_COUNT;i++)n+=g.zombies[i].used&&!g.zombies[i].dying&&g.zombies[i].hp>0;return n;}
static void fill(void){
 for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++)for(int k=0;k<TD_SLOT_COUNT;k++)if(fixture[r][c][k]&&!g.plants[r][c][k].used)battle_actions_preplant(&g,fixture[r][c][k],r,c);
 int load=fixture_index(),target=load==0?10:load==1?100:load==2?200:30;int n=population();for(int i=n;i<target;i++){
 static const char *extra[]={"ZombieNormalCone","ZombieNormalBucket","ZombiePogo","ZombiePolevaulter","ZombieJackbox","ZombieBalloon","ZombieDuckRider","ZombieNormalScreendoor","ZombieFootball","ZombieGargantuar"};
 static const char *death[]={"ZombieGargantuar","ZombieGargantuarDiamond","ZombieGargantuarPaper","ZombieGargantuarDigger","ZombieDiscoGargantuar","ZombieFootballGargantuar"};
 const char *name=load==3?death[i%6]:load==0?mixed[i%10]:extra[random_u()%10];
 int type=ztype(name);if(type<0)continue;
 int row=i%5;float x=W2SX(GRID_X+(6.1f+range(0,2.5f))*CELL_W);
 int slot=battle_zombies_spawn(&g,range,type,row,x);
 if(slot<0)break;
 if(load==3){g.zombies[slot].hp=g.zombies[slot].max_hp=1.0f;g.zombies[slot].armor_hp=0.0f;}
 battle_perf_log("SPAWN tick=%u slot=%d type=%s row=%d x=%.2f generation=%llu\n",tick,slot,name,row,x,(unsigned long long)g.zombies[slot].generation);
 }}
static void begin_stage(void){
 prng=0x13579bdu;tick=0;death_begins=0;memset(death_generation,0,sizeof(death_generation));stage_start=now_us();
 /* The fixture measures the same GPU budget as real play, while keeping
  * its original LRU/dynamic and CPU 48/64 MiB comparison matrix intact. */
 unsigned gpu_mb=(unsigned)(old_gpu_budget/(1024ULL*1024ULL));
 unsigned cpu_mb=stage>=8?64:48;
 snprintf(label,sizeof(label),"grass-real-%d-%s-gpu%u-cpu%u-seed13579bd",fixture_index(),stage%8<4?"LRU":"dynamic",gpu_mb,cpu_mb);
 png_sprite_cache_init();(void)png_sprite_cache_set_budget((unsigned long long)gpu_mb*1024*1024);decoded_page_cache_budget((unsigned long long)cpu_mb*1024*1024);png_sprite_cache_set_policy(stage%8>=4);png_sprite_cache_set_lookahead(old_ahead);png_sprite_cache_set_warm(old_warm);
 memset(&level,0,sizeof(level));level.name="PERF_GRASS";level.map=fixture_index()==0?"BackyardNightFull":"Frontlawn";level.lineMask=31;level.plantMask=31;level.waveManager.wave=&empty_wave;level.waveManager.waveCount=1;level.waveManager.flagWaveInterval=100000;level.sunManager.begin=9999;
 g.rng_state=prng;g.plant_rng_state=prng;battle_start(&level,NULL,0);g.rng_state=prng;g.plant_rng_state=prng;g.sun=9999;g.wave_timer=100000;g.state=ST_PLAY;
 if(fixture_index()==0){for(int r=0;r<5;r++){for(int c=0;c<4;c++)put(r,c,"PlantLilyPad");for(int c=4;c<6;c++)put(r,c,"PlantCatTail");}put(2,0,"PlantHypnoShroomSun");put(2,1,"PlantHypnoShroomSun");}
 else {static const char *plants[]={"PlantPeaShooterSingle","PlantPeaShooter","PlantSunFlower","PlantWallnut","PlantFumeShroom","PlantPuffShroom","PlantCactus","PlantSnowPea"};for(int r=0;r<5;r++)for(int c=0;c<6;c++)put(r,c,plants[random_u()%8]);}
 memset(fixture,0,sizeof(fixture));
 for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++)for(int k=0;k<TD_SLOT_COUNT;k++)if(g.plants[r][c][k].used)fixture[r][c][k]=g.plants[r][c][k].type;
 battle_render_prepare_resources(&level);fill();
 png_sprite_cache_workset_group(SCENE_GALLERY,level.name,label,0x13579bdu);
 battle_perf_log("STAGE index=%d label=%s map=%s fixed_dt=1/60 max_ticks=600 wall_limit_s=45 policy=%d lookahead=%d warm=%d budget=%llu ai=real audio=normal reset=cold\n",stage,label,level.map,png_sprite_cache_policy(),old_ahead,old_warm,png_sprite_cache_get_budget());
 for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++)for(int s=0;s<TD_SLOT_COUNT;s++){Plant *p=&g.plants[r][c][s];if(p->used)battle_perf_log("PLANT r=%d c=%d slot=%d type=%s hp=%.3f\n",r,c,s,TD_PLANTS[p->type-1].saveName,p->hp);}
 if(fixture_index()==3)battle_perf_log("FIXTURE death_stress hp=1 armor=0 kills=normal_projectiles death_animations=full corpses=normal_lifetime\n");
 previous=0;
 memset(&previous_cache_stats,0,sizeof(previous_cache_stats));
}
static unsigned long long gameplay_digest(void){
 unsigned long long hash=14695981039346656037ULL;
 #define PERF_HASH(value) do{const unsigned char *perf_bytes=(const unsigned char*)&(value);for(unsigned k=0;k<sizeof(value);k++){hash^=perf_bytes[k];hash*=1099511628211ULL;}}while(0)
 PERF_HASH(g.rng_state);PERF_HASH(g.plant_rng_state);
 for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++)for(int slot=0;slot<TD_SLOT_COUNT;slot++){Plant *p=&g.plants[r][c][slot];PERF_HASH(p->used);if(p->used){PERF_HASH(p->type);PERF_HASH(p->hp);}}
 for(int i=0;i<ZOMBIE_COUNT;i++){Zombie *z=&g.zombies[i];PERF_HASH(z->used);if(z->used){PERF_HASH(z->type);PERF_HASH(z->row);PERF_HASH(z->x);PERF_HASH(z->hp);PERF_HASH(z->dying);PERF_HASH(z->hypno);}}
 #undef PERF_HASH
 return hash;
}
static void finish_stage(const char *reason){png_sprite_cache_workset_report(1);
 battle_perf_log("GAMEPLAY_DIGEST stage=%d tick=%u value=%016llx scope=health_positions_membership_rng excludes=render_history_generation\n",stage,tick,gameplay_digest());
 if(fixture_index()==0){battle_perf_log("END_RNG stage=%d game=%u plant=%u spawn=%u\n",stage,g.rng_state,g.plant_rng_state,prng);
  for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++)for(int k=0;k<TD_SLOT_COUNT;k++){Plant*p=&g.plants[r][c][k];if(p->used)battle_perf_log("END_PLANT stage=%d r=%d c=%d slot=%d type=%d hp=%.3f\n",stage,r,c,k,p->type,p->hp);}
  for(int i=0;i<ZOMBIE_COUNT;i++){Zombie*z=&g.zombies[i];if(z->used)battle_perf_log("END_ZOMBIE stage=%d slot=%d type=%d row=%d x=%.4f hp=%.3f dying=%d hypno=%d\n",stage,i,z->type,z->row,z->x,z->hp,z->dying,z->hypno);}
 }

 PngSpriteCacheStats m;png_sprite_cache_metrics(&m);SpriteDrawStats d;sprite_draw_stats_lifetime(&d);
 unsigned long long count,p95,p99,max;unsigned missing;png_sprite_cache_workset_timing_snapshot(&count,&p95,&p99,&max,&missing);
 DecodedPageStats cpu;decoded_page_cache_stats(&cpu);PaletteMemoryStats palette;texture_palette_stats(&palette);
 battle_perf_log("SUMMARY_MEMORY stage=%d resident_bytes=%llu cdram_bytes=%llu other_gpu_bytes=%llu cpu_budget_bytes=%llu cpu_bytes=%llu cpu_peak_bytes=%llu cpu_hits=%u cpu_stores=%u cpu_reused_stores=%u cpu_store_us=%llu cpu_evictions=%u packed_read_us=%llu packed_read_max_us=%llu texture_create_us=%llu texture_create_max_us=%llu pal_direct_total=%u pal_failures_total=%u page_format_hits=%u page_format_misses=%u\n",stage,m.resident_bytes,m.cdram_bytes,m.other_gpu_bytes,cpu.budget_bytes,cpu.bytes,cpu.peak_bytes,cpu.hits,cpu.stores,cpu.reused_stores,cpu.store_us,cpu.evictions,m.read_us,m.read_max_us,m.texture_create_us,m.texture_create_max_us,palette.direct_requests,palette.failures,m.page_key_hits,m.page_key_misses);

 battle_perf_log("SUMMARY stage=%d samples=%llu p95_upper_us=%llu p99_upper_us=%llu max_us=%llu missing_frames=%u decode_attempts=%u absent=%u probe_failures=%u read_failures=%u decode_gpu_failures=%u oversized=%u pending_expired=%u protected_stalls=%u pressure_wait_us=%llu pressure_wait_max_us=%llu load_us=%llu load_max_us=%llu visual_failures=%u spawn_drops=%u draws_zombie=%llu draws_plant=%llu texture_transitions=%llu texture_unique_peak=%u io_error=%d\n",stage,count,p95,p99,max,missing,m.decode_attempts,m.absent_pages,m.probe_failures,m.read_failures,m.decode_failures,m.oversized_pages,m.request_expired,m.protected_stalls,m.pressure_wait_us,m.pressure_wait_max_us,m.load_us,m.load_max_us,zombie_sprite_state_failures(),battle_spawn_drops(),d.zombie_draws,d.plant_draws,d.texture_switches,d.texture_unique_peak,io_error);
TextureLedgerSnapshot ledger;texture_ledger_snapshot(&ledger);
 TextureRetireStats retired;texture_retire_stats(&retired);
 battle_perf_log("SUMMARY_LEDGER stage=%d confirmed_cdram=%llu confirmed_user_gpu=%llu estimated_bytes=%llu textures=%u fonts=%u retiring_cdram=%llu retiring_user_gpu=%llu retiring_estimated=%llu overflow=%u unobserved_frees=%u evict_bytes=%u evict_slots=%u prewarm_skips=%u retire_wait_total_us=%llu retire_queue_full_total=%u\n",
 stage,ledger.total.cdram,ledger.total.user_gpu,ledger.total.estimated_bytes,ledger.total.textures,ledger.fonts,
 ledger.kind[TEX_LEDGER_RETIRING].cdram,ledger.kind[TEX_LEDGER_RETIRING].user_gpu,
 ledger.kind[TEX_LEDGER_RETIRING].estimated_bytes,ledger.overflow,ledger.unobserved_frees,
 m.evict_byte_budget,m.evict_slot_limit,m.prewarm_memory_skips,retired.wait_us,retired.queue_full);
 battle_perf_log("SUMMARY_LOAD_SCHEDULER stage=%d no_budget_frames=%u single_page_overruns=%u predicted_stops=%u\n",
 stage,m.no_budget_frames,m.single_page_overruns,m.predicted_prepare_stops);
battle_perf_log("SUMMARY_DEATH stage=%d death_begins=%u fixture=%d\n",stage,death_begins,fixture_index());
battle_perf_log("STAGE_END index=%d ticks=%u duration_us=%llu reason=%s\n",stage,tick,now_us()-stage_start,reason);flush_rows();}
void battle_perf_end(void){if(!done)finish_stage("user_cancel");png_sprite_cache_workset_group(SCENE_GALLERY,"-","grass-return",0);if(frames){fclose(frames);frames=NULL;}if(details){fclose(details);details=NULL;}if(summary){fclose(summary);summary=NULL;}app=saved_app;achievements_battle_invalidate();zombie_sprite_reset_history();battle_render_reset_history();active=0;decoded_page_cache_budget(old_cpu_budget);png_sprite_cache_init();(void)png_sprite_cache_set_budget(old_gpu_budget);png_sprite_cache_clear_requests();png_sprite_cache_set_policy(old_policy);png_sprite_cache_set_lookahead(old_ahead);png_sprite_cache_set_warm(old_warm);}
void battle_perf_start(void){
#ifdef PVZ_NO_DIAGNOSTIC_FILES
 return;
#endif
 if(active)return;saved_app=app;old_cpu_budget=decoded_page_cache_get_budget();old_gpu_budget=png_sprite_cache_get_budget();old_policy=png_sprite_cache_policy();old_ahead=png_sprite_cache_lookahead();old_warm=png_sprite_cache_warm();active=1;stage=done=io_error=0;total_tick=used=0;
 sceIoMkdir("ux0:data/PVZH/perf",0777);snprintf(directory,sizeof(directory),"ux0:data/PVZH/perf/grass-%llu",now_us());sceIoMkdir(directory,0777);char path[200];snprintf(path,sizeof(path),"%s/frames.csv",directory);frames=fopen(path,"wb");if(frames)setvbuf(frames,csv_buffer,_IOFBF,sizeof(csv_buffer));snprintf(path,sizeof(path),"%s/workset.log",directory);details=fopen(path,"wb");if(details)setvbuf(details,detail_buffer,_IOFBF,sizeof(detail_buffer));snprintf(path,sizeof(path),"%s/summary.log",directory);summary=fopen(path,"wb");if(summary)setvbuf(summary,NULL,_IOFBF,8192);if(!frames||!details||!summary){io_error=1;done=1;return;}
 battle_perf_log("BATTLE_PERF revision=%s groups=16 seed=20281789 fixed_step_hz=60 gpu_mb=%llu cpu_profiles_mb=48,64\n",PVZ_OPTIMIZATION_REVISION,old_gpu_budget/(1024ULL*1024ULL));
 fputs("stage,tick,total_tick,interval_us,update_us,prepare_us,draw_us,retire_wait_us,swap_us,previous_flush_us,zombies,plants,loads,failures,evictions,short_reloads,resident_bytes,peak_bytes,retire_pending_bytes,pose_replays,zombie_holds,plant_holds,user_free,cdram_free,phycont_free,heap_used,heap_free_in_arena,dying_zombies,death_begins,cache_pressure_wait_us,cache_load_us,cache_read_us,texture_create_us\n",frames);
 png_sprite_cache_workset_logger(battle_perf_log);begin_stage();}
void battle_perf_update(void){if(inp.pressed&SCE_CTRL_CIRCLE){battle_perf_end();return;}if(done)return;
 if(tick>=600||now_us()-stage_start>=45000000ULL){finish_stage(tick>=600?"tick_limit":"wall_limit");if(++stage>=16){done=1;snprintf(label,sizeof(label),"grass-complete");return;}begin_stage();return;}
 InputState saved=inp;memset(&inp,0,sizeof(inp));g.state=ST_PLAY;g.wave_timer=100000;(void)battle_update(1.0f/60.0f);inp=saved;
 if(tick%120==0)fill();battle_render_prepare_resources(&level);++tick;++total_tick;
 if(used>=120)flush_rows();
}
void battle_perf_draw(void){if(!done)battle_draw();char text[200];snprintf(text,sizeof(text),"真实草坪 %d/16  %s  %u/600帧  ○保存返回",stage<16?stage+1:16,done?"完成":(stage%8<4?"LRU":"动态"),tick);ui_panel(120,490,800,48,RGBA8(0,0,0,200),RGBA8(180,190,150,255));ui_text_center(520,500,1.8f,RGBA8(255,240,180,255),text);if(done){ui_text_center(480,210,3,RGBA8(255,240,180,255),io_error?"日志保存失败，请检查可用空间":"测试完成，日志已保存");ui_text_center(480,260,1.8f,RGBA8(220,230,210,255),directory);}}
void battle_perf_frame(unsigned long long update,unsigned long long prepare,unsigned long long draw,unsigned long long wait,unsigned long long swap){if(!active||done||!frames||used>=120)return;unsigned long long now=now_us(),interval=previous?now-previous:0;previous=now;PngSpriteCacheStats m;png_sprite_cache_metrics(&m);SpriteDrawStats s;sprite_draw_stats_lifetime(&s);int plants=0;for(int r=0;r<ROWS;r++)for(int c=0;c<COLS;c++)for(int k=0;k<TD_SLOT_COUNT;k++)plants+=g.plants[r][c][k].used;
 int dying=0;
 for(int i=0;i<ZOMBIE_COUNT;i++){
  Zombie*z=&g.zombies[i];if(!z->used||!z->dying)continue;++dying;
  if(death_generation[i]!=z->generation){death_generation[i]=z->generation;++death_begins;
   battle_perf_log("DEATH_BEGIN stage=%d tick=%u type=%s slot=%d generation=%llu anim=%.4f\n",stage,tick,TD_ZOMBIE_DEFS[z->type].name,i,(unsigned long long)z->generation,z->anim);
  }
 }
 int uf=-1,cf=-1,pf=-1,heap_used=-1,heap_free=-1;
#ifdef PVZ_VITA_BUILD
 if(tick%120==1){struct mallinfo heap=mallinfo();heap_used=heap.uordblks;heap_free=heap.fordblks;SceKernelFreeMemorySizeInfo mem={0};mem.size=sizeof(mem);if(sceKernelGetFreeMemorySize(&mem)>=0){uf=mem.size_user;cf=mem.size_cdram;pf=mem.size_phycont;}}
#endif
 /* These deltas are measured inside prepare_us. Report them separately
  * so a pressure fence cannot be mistaken for decoding or a frame-end wait. */
 unsigned long long pressure_us=counter_delta(m.pressure_wait_us,previous_cache_stats.pressure_wait_us);
 unsigned long long load_us=counter_delta(m.load_us,previous_cache_stats.load_us);
 unsigned long long read_us=counter_delta(m.read_us,previous_cache_stats.read_us);
 unsigned long long create_us=counter_delta(m.texture_create_us,previous_cache_stats.texture_create_us);
 previous_cache_stats=m;
 snprintf(rows[used++],sizeof(rows[0]),"%d,%u,%u,%llu,%llu,%llu,%llu,%llu,%llu,%llu,%d,%d,%u,%u,%u,%u,%llu,%llu,%llu,%u,%llu,%llu,%d,%d,%d,%d,%d,%d,%u,%llu,%llu,%llu,%llu\n",stage,tick,total_tick,interval,update,prepare,draw,wait,swap,flush_us,population(),plants,m.loads,m.failures,m.evictions,m.short_reloads,m.resident_bytes,m.peak_resident_bytes,texture_retire_pending_bytes(),m.atomic_pose_replays,s.zombie_holds,s.plant_holds,uf,cf,pf,heap_used,heap_free,dying,death_begins,pressure_us,load_us,read_us,create_us);flush_us=0;
}
