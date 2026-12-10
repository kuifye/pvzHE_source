#ifndef BATTLE_ACHIEVEMENTS_H
#define BATTLE_ACHIEVEMENTS_H
#include "battle_internal.h"
void achievements_battle_begin(void);
void achievements_battle_invalidate(void);
void achievements_battle_plant(int type);
void achievements_battle_coin(int collected);
void achievements_battle_tick(const Game *w,const TowerDefenseLevelConfig *lv);
int achievements_living(const Game *w,int fullsize);
void achievements_battle_explosion(const char *name,int kills);
void achievements_battle_cob_kill(void);
void achievements_battle_bowling(const Game *w,const BowlingBall *b,int killed);
#endif
