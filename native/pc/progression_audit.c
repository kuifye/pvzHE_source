#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "app.h"
#include "battle_map.h"
#include "battle_perf.h"
#include "orig/td_level_order.h"
#include "orig/td_plant.h"
#include "plant_sources.h"
#include "shop_rules.h"
#include "achievements.h"
#include "profile.h"
#include "zen_garden.h"
#include "orig/td_survival_levels.h"
#include "orig/td_vase_levels.h"
#include "orig/td_izm_levels.h"
#include "orig/td_challenge_levels.h"
#include "orig/td_minigame_levels.h"
ZenState zen;
int battle_perf_active(void){return 0;}
void audio_sfx_play(const char *n){(void)n;}
int almanac_zombie_defeated(const char *n){(void)n;return 0;}
int cheat_full_slots(void){return 0;}
int cheat_all_plants(void){return 0;}int cheat_all_levels(void){return 0;}
static TowerDefenseLevelConfig test_survival;
void battle_survival_begin(const SurvivalLevel *sl){test_survival=*sl->cfg;}
TowerDefenseLevelConfig *battle_survival_level(void){return &test_survival;}
int battle_survival_active_for(const TowerDefenseLevelConfig *p){return p==&test_survival;}
void battle_checkpoint_clear(void){}void battle_checkpoint_begin(int i){(void)i;}
void beghouled_request(int mode){(void)mode;}
void app_goto(int scene){app.scene=scene;}
int main(void){setvbuf(stdout,NULL,_IONBF,0);
 assert(profile_init());achievements_load();
 memset(&app,0,sizeof(app));app_load_progress();int n=app_level_count();printf("MAIN %d\n",n);
 for(int i=0;i<APP_SHOP_ORIG_MAX;i++)app.shop_orig_owned[i]=1;
 memset(app.shop_packet_owned,1,sizeof(app.shop_packet_owned));
 achievements_sync();assert(!achievements_earned(ACH_PLANTS));
 memset(app.shop_orig_owned,0,sizeof(app.shop_orig_owned));memset(app.shop_packet_owned,0,sizeof(app.shop_packet_owned));
 for(int i=0;i<n;i++){
  const TowerDefenseLevelConfig *lv=app_level_at(i);assert(lv && lv->name && !strcmp(lv->name,TD_MAIN_ORDER[i]));assert(battle_map_supported(lv));
  app.level_index=i;assert(app_seed_capacity()>=app_level_required_slots(lv->name) || app_level_required_slots(lv->name)>APP_MAX_SEEDS);
  const char *reward[APP_MAX_AWARD_PLANTS];int nr=app_level_reward_plants(lv->name,reward,APP_MAX_AWARD_PLANTS);
  printf("LEVEL %d %s",i,lv->name);for(int j=0;j<nr;j++)printf(" %s",reward[j]);puts("");
  assert(app_mark_level_completed(lv->name));
  for(int j=0;j<nr;j++)if(reward[j][0]!='@' && !app_plant_unlocked(reward[j]))printf("BROKEN_REWARD %s %s\n",lv->name,reward[j]);
  if(app_level_required_slots(lv->name)>APP_MAX_SEEDS)printf("BROKEN_CAPACITY %s %d\n",lv->name,app_level_required_slots(lv->name));
  app.level_index=i;app.max_unlocked=i+1<n?i+1:i;app_save_progress();app_load_progress();assert(app_level_completed(lv->name));app_goto_next_level();
  if(i+1<n){assert(app.level_index==i+1 && app.scene==SCENE_PICK);}else assert(app.scene==SCENE_SELECT);
 }
 achievements_sync();assert(!achievements_earned(ACH_PLANTS));
 for(int i=0;i<APP_SHOP_ORIG_MAX;i++)app.shop_orig_owned[i]=1;
 memset(app.shop_packet_owned,1,sizeof(app.shop_packet_owned));
 int hidden=shop_packet_plant_index("PlantHypnoShroomIce");assert(hidden>=0);
 assert(!shop_plant_card_available("PlantHypnoShroomIce"));app.shop_packet_owned[hidden]=0;
 int visible=-1;
 for(int i=0;i<shop_packet_count();i++)if(shop_plant_card_available(shop_packet_plant_at(i)) && shop_orig_plant_index(shop_packet_plant_at(i))<0){visible=i;break;}
 assert(visible>=0);app.shop_packet_owned[visible]=0;
 achievements_sync();assert(!achievements_earned(ACH_PLANTS));
 app.shop_packet_owned[visible]=1;achievements_sync();assert(achievements_earned(ACH_PLANTS));
 for(int tab=0;tab<4;tab++)for(int i=0;i<mode_tab_real_count(tab);i++){
  const char *key=app_mode_level_key(tab,i);if(!key){printf("EXCLUDE %d %d %s\n",tab,i,tab==3?CHALLENGE_LEVELS[i].name:tab==0?MINIGAME_LEVELS[i].name:tab==2?SURVIVAL_LEVELS[i].cfg->name:i<VASE_LEVEL_COUNT?VASE_LEVELS[i].name:IZM_LEVELS[i-VASE_LEVEL_COUNT].level);if(tab==3)assert(!app_enter_challenge(i));continue;}
  int unlocked=tab==0?minigame_unlocked(i):tab==1?(i<VASE_LEVEL_COUNT?vase_unlocked(i):izm_unlocked(i-VASE_LEVEL_COUNT)):tab==2?survival_unlocked(i):challenge_unlocked(i);
  if(tab==1 && i<VASE_LEVEL_COUNT){
   assert(!mode_level_locked(1,i));
   if(i+1<VASE_LEVEL_COUNT && !VASE_LEVELS[i+1].unsupported)
    assert(mode_level_locked(1,i+1));
  }
  if(!unlocked)printf("BROKEN_CHAIN %d %d %s\n",tab,i,key);
  const char *mode_rewards[APP_MAX_AWARD_PLANTS];int mr=app_level_reward_plants(key,mode_rewards,APP_MAX_AWARD_PLANTS);
  assert(!app_gold_sunflower());
  int entered=tab==0?app_enter_minigame(i):tab==1?(i<VASE_LEVEL_COUNT?app_enter_vase(i):app_enter_izm(i-VASE_LEVEL_COUNT)):tab==2?app_enter_survival(i):app_enter_challenge(i);
  assert(entered);
  if(tab!=2)assert(!strcmp(app_level()->name,key));
  if(!app_mark_level_completed(key)){printf("BROKEN_RECORD %d %d %s bytes=%zu\n",tab,i,key,strlen(key));return 2;}for(int j=0;j<mr;j++)if(mode_rewards[j][0]!='@' && !app_plant_unlocked(mode_rewards[j]))printf("BROKEN_REWARD %s %s\n",key,mode_rewards[j]);
  printf("MODE %d %d %s\n",tab,i,key);
 }
 app_mark_level_completed("SeenDaveShop");app_mark_level_completed("GiftDave6");
 for(int i=0;i<APP_SHOP_ORIG_MAX;i++)app.shop_orig_owned[i]=1;memset(app.shop_packet_owned,1,sizeof(app.shop_packet_owned));
 for(int i=0;i<TD_PLANT_COUNT;i++)printf("PLANT %s %d %d %d %s\n",TD_PLANTS[i].saveName,plant_has_source(TD_PLANTS[i].saveName),app_plant_obtainable(TD_PLANTS[i].saveName),app_plant_unlocked(TD_PLANTS[i].saveName),TD_PLANTS[i].cnName);
 int d,t;int gold=app_sunflower_progress(&d,&t);printf("GOLD %d %d %d %d\n",d,t,gold,app_gold_sunflower());
 assert(gold && app_gold_sunflower());
 app_save_progress();int saved=app.completed_count;memset(&app,0,sizeof(app));app_load_progress();assert(app.completed_count==saved && app_gold_sunflower());
 achievements_sync();assert(achievements_earned(ACH_GOLD) && achievements_earned(ACH_PLANTS) && achievements_earned(ACH_MINIGAMES));
 zen.tree_height=99;achievements_sync();assert(!achievements_earned(ACH_TREE));zen.tree_height=100;achievements_sync();assert(achievements_earned(ACH_TREE));
 achievements_endless_round(0,0);achievements_endless_round(1,0);assert(!achievements_earned(ACH_IZOMBIE) && !achievements_earned(ACH_VASE));
 achievements_endless_round(0,1);achievements_endless_round(1,1);assert(achievements_earned(ACH_IZOMBIE) && achievements_earned(ACH_VASE));
 achievements_load();assert(achievements_earned(ACH_GOLD) && achievements_earned(ACH_IZOMBIE) && achievements_earned(ACH_VASE));
 assert(!achievements_mustache());achievements_toggle_mustache();assert(achievements_mustache());
 achievements_load();assert(achievements_mustache() && achievements_earned(ACH_MUSTACHE));
 achievements_toggle_mustache();assert(!achievements_mustache());achievements_load();assert(!achievements_mustache() && achievements_earned(ACH_MUSTACHE));
 puts("PASS_COMPLETE_AND_RELOAD");return 0;
}
void modes_request_tab(int tab){(void)tab;}
