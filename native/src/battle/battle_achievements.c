#include "battle_achievements.h"
#include "achievements.h"
#include "battle_map.h"
#include "app.h"
#include "orig/td_plant.h"
#include "orig/td_zombie.h"
#include "gameplay/plant_behavior.h"
#include <string.h>
static struct { int valid,planted,pea,lob,mushroom,other,coins,cobs,won;
 int bowling_kills[BOWLING_POOL_MAX]; } run;
void achievements_battle_begin(void){memset(&run,0,sizeof(run));run.valid=1;}
/* Older checkpoints have no history of removed plants: never infer a clean run. */
void achievements_battle_invalidate(void){run.valid=0;run.coins=run.cobs=0;}
void achievements_battle_plant(int type){
 if(type<1||type>TD_PLANT_COUNT)return;
 const char *n=TD_PLANTS[type-1].saveName;run.planted++;
 if(strstr(n,"Pea")||strstr(n,"Threepeater")||strstr(n,"Repeater"))run.pea=1;
 PbShot f;if(pb_shot(type,&f)&&f.lob)run.lob=1;
 int mushroom=strstr(n,"Shroom")!=0 || pb_sleeps_at_day(type);
 if(mushroom)run.mushroom=1;
 if(!mushroom&&!strstr(n,"Coffee"))run.other=1;
}
void achievements_battle_coin(int collected){
 if(!collected){run.coins=0;return;}
 if(++run.coins>=30)achievements_unlock(ACH_COINS);
}
int achievements_living(const Game *w,int fullsize){
 int n=0;for(int i=0;i<ZOMBIE_COUNT;i++){const Zombie *z=&w->zombies[i];
  if(z->used&&!z->dying&&!z->hypno&&z->hp>0&&z->type>=0&&z->type<TD_ZOMBIE_DEF_COUNT
   && (!fullsize || !strstr(TD_ZOMBIE_DEFS[z->type].name,"Imp")))n++;}return n;
}
void achievements_battle_explosion(const char *n,int kills){
 if(kills>=1&&!strcmp(n,"PlantPotatoMine"))achievements_unlock(ACH_SPUDOW);
 if(kills>=10&&!strcmp(n,"PlantCherryBomb"))achievements_unlock(ACH_CHERRY);
}
void achievements_battle_cob_kill(void){if(++run.cobs>=2)achievements_unlock(ACH_POPCORN);}
void achievements_battle_bowling(const Game *w,const BowlingBall *b,int killed){
 int slot=(int)(b-w->balls);if(slot<0||slot>=BOWLING_POOL_MAX)return;
 if(b->hits==1)run.bowling_kills[slot]=0;
 if(killed && ++run.bowling_kills[slot]>=5 && app_level_is_minigame()
    && !app_level_is_challenge()&&!app_level_is_vase()&&!app_level_is_izm())
  achievements_unlock(ACH_BOWLING);
}
void achievements_battle_tick(const Game *w,const TowerDefenseLevelConfig *lv){
 if(w->sun>=8000)achievements_unlock(ACH_SUN);
 if(!achievements_earned(ACH_YETI)){
  for(int i=0;i<ZOMBIE_COUNT;i++){const Zombie *z=&w->zombies[i];
   if(z->used&&z->type>=0&&z->type<TD_ZOMBIE_DEF_COUNT
    && !strcmp(TD_ZOMBIE_DEFS[z->type].name,"ZombieYeti")){
     achievements_unlock(ACH_YETI);break;
   }
  }
 }
 if(w->state!=ST_WIN||run.won)return;run.won=1;
 if(!run.valid||!run.planted||!lv||app_level_is_vase()||app_level_is_izm()
   ||app_level_is_survival()||app_level_is_challenge()||app_level_is_minigame())return;
 /* Restrictions apply to ordinary adventure levels, not conveyor/preset puzzles. */
 if(w->conveyor_active)return;
 int night=battle_map_is_night(lv),roof=battle_map_is_roof(lv);
 if(!night&&battle_map_pool_rows(lv)&&!run.pea)achievements_unlock(ACH_POOL);
 if(roof&&!run.lob)achievements_unlock(ACH_ROOF);
 if(!night&&!run.other)achievements_unlock(ACH_MORNING);
 if(night&&!run.mushroom)achievements_unlock(ACH_NO_FUNGUS);
}
