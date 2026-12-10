from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
incs=['-I'+str(R/'native/pc/perf/platform/include'),'-I'+str(R/'native/src'),'-I'+str(R/'native/generated/animate')]+['-I'+str(R/'native/src'/x) for x in ['battle','animation','scenes','platform','rendering','gameplay','debug','zen','audio']]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);data=d/'data';data.mkdir();flags=['gcc','-std=gnu11','-ffunction-sections','-fdata-sections','-DPROFILE_ROOT="'+str(data)+'"',*incs]
 subprocess.run([*flags,'-c',str(R/'native/src/app.c'),'-o',str(d/'app.o')],check=True);subprocess.run(['objcopy','--weaken-symbol=app_goto',str(d/'app.o')],check=True)
 (d/'balance.c').write_text('''#define main progression_base_main
#include "progression_audit.c"
#undef main
#include <math.h>
#include "plant_behavior.h"
#include "battle_internal.h"
typedef struct {const char *level,*method;const char *const *cards;int count;} LevelSeedBankMeta;
#include "orig/td_level_seedbank.h"
static int type_of(const char*n){for(int i=0;i<TD_PLANT_COUNT;i++)if(!strcmp(TD_PLANTS[i].saveName,n))return i+1;assert(0);return 0;}
float CELL_W=80.0f,CELL_H=98.0f;
int main(void){setvbuf(stdout,NULL,_IONBF,0);assert(profile_init());memset(&app,0,sizeof(app));app_load_progress();
 const char *spikes[]={"PlantCaltrop","PlantCorntrop","PlantPotSpike","PlantCaltropSnow","PlantCaltropZ","PlantStarCaltrop"};
 for(unsigned i=0;i<sizeof(spikes)/sizeof(spikes[0]);i++){PbSpike cfg;printf("CHECK %s\\n",spikes[i]);assert(pb_spike(type_of(spikes[i]),&cfg));assert(cfg.damage==10);printf("SPIKE %s %d\\n",spikes[i],cfg.damage);}
 PbMelee rock;assert(pb_melee(type_of("PlantSpikeRock"),&rock)&&rock.damage==10);assert(TD_PLANTS[type_of("PlantSpikeRock")-1].explodeHurt==25);assert(TD_PLANTS[type_of("PlantStarCaltrop")-1].projectileDamage==10);
 PbSpike nope;assert(!pb_spike(type_of("PlantMelonpultSpike"),&nope));assert(!pb_spike(type_of("PlantSpikeShroom"),&nope));
 PbSpikeScatter scatter;assert(pb_spike_scatter(type_of("PlantCorntrop"),&scatter));assert(scatter.count==4&&scatter.normal_dmg==10&&scatter.butter_dmg==20&&fabsf(scatter.butter_chance-.15f)<.001f);
 assert(TD_PLANTS[type_of("PlantHypnoGarlic")-1].hitpoints==100);assert(fabsf(HYPNO_GARLIC_SEC-4.8f)<.001f);
 int count=0;const char *const*bases=pb_upgrade_bases(type_of("PlantGloompult"),&count);int found=0;for(int i=0;i<count;i++)found|=!strcmp(bases[i],"PlantSpringFumeShroom");assert(found);
 for(unsigned i=0;i<sizeof(LEVEL_SEEDBANK_META)/sizeof(LEVEL_SEEDBANK_META[0]);i++){const LevelSeedBankMeta*m=&LEVEL_SEEDBANK_META[i];if(!strcmp(m->level,"Level2_11")||!strcmp(m->level,"Level2_12"))assert(!m->count);if(!strcmp(m->level,"Level2_14"))assert(m->count==3&&!strcmp(m->cards[0],"PlantGloompult")&&!strcmp(m->cards[1],"PlantFumeShroom")&&!strcmp(m->cards[2],"PlantSpringFumeShroom"));}
 for(int i=0;i<app_chapter_count();i++)if(app_chapter_no(i)==2){app.level_index=app_chapter_first(i)+11;break;}
 assert(!strcmp(app_level_at(app.level_index)->name,"Level2_14"));
 int capacities[]={7,8,9,10,11,16};for(unsigned i=0;i<sizeof(capacities)/sizeof(capacities[0]);i++){app.seed_slot_capacity=capacities[i];assert(app_seed_capacity()==(capacities[i]==7?9:10));assert(app.seed_slot_capacity==capacities[i]);}
 for(int i=0;i<app_level_count();i++)if(!strcmp(app_level_at(i)->name,"Dave3_02")){app.level_index=i;break;}
 for(int cap=7;cap<=10;cap++){app.seed_slot_capacity=cap;assert(app_seed_capacity()==(cap<10?cap+1:10));assert(app.seed_slot_capacity==cap);}
 const char *rewards[APP_MAX_AWARD_PLANTS];int rn=app_level_reward_plants("Dave3_09",rewards,APP_MAX_AWARD_PLANTS),sunflower=0;
 for(int i=0;i<rn;i++)sunflower|=!strcmp(rewards[i],"PlantSunFlower");assert(sunflower);
 assert(!app_plant_unlocked("PlantSunFlower"));assert(app_mark_level_completed("Dave3_09"));int original_count=0;
 const char *const *originals=plant_dave_original_plants(&original_count);for(int i=0;i<original_count;i++)assert(app_plant_unlocked(originals[i]));
 const char *shop_cards[]={"PlantGatlingPea","PlantTwinSunflower","PlantGloomShroom","PlantCatTail",
  "PlantSpikeRock","PlantGoldMagnet","PlantWinterMelon","PlantCobCannon","PlantLmitater"};
 rn=app_level_reward_plants("Dave3_08",rewards,APP_MAX_AWARD_PLANTS);
 assert(rn==2 && !strcmp(rewards[0],"PlantGloompult") && !strcmp(rewards[1],"PlantFumeShroom"));
 assert(app_mark_level_completed("Dave3_08"));
 assert(app_plant_unlocked("PlantGloompult"));
 for(unsigned i=0;i<sizeof(shop_cards)/sizeof(*shop_cards);++i){
  const char *card=shop_cards[i];
  int owned_index=shop_orig_plant_index(card);
  assert(owned_index>=0 && plant_is_shop_only(card) && !app_plant_unlocked(card));
  app.shop_orig_owned[owned_index]=1;
  assert(app_plant_unlocked(card));
  app.shop_orig_owned[owned_index]=0;
 }
 for(int done=0;done<2;done++)assert(shop_hybrid_item_hidden(0,0,done));
 int slot_products=0;for(int pg=0;pg<4;pg++)for(int it=0;it<8;it++)slot_products+=shop_orig_is_slot(pg,it);assert(slot_products==1);
 app.level_index=0;app.seed_slot_capacity=7;assert(app_seed_capacity()==7);
 puts("PASS garlic HP/duration, spike and butter damage, QQ upgrade base, mandatory cards and nonpersistent 2-14 slot cap");return 0;}
''')
 sources=['gameplay/shop_rules.c','gameplay/plant_sources.c','battle/battle_map.c','gameplay/rain_rules.c','gameplay/conveyor_rules.c','gameplay/challenge_wave.c','profile.c','achievements.c','gameplay/plant_behavior.c']
 subprocess.run([*flags,'-I'+str(R/'native/pc'),str(d/'app.o'),str(d/'balance.c'),*[str(R/'native/src'/s) for s in sources],'-Wl,--gc-sections','-lm','-o',str(d/'balance')],check=True)
 subprocess.run([str(d/'balance')],check=True)
