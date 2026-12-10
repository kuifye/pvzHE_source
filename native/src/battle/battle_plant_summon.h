#ifndef BATTLE_PLANT_SUMMON_H
#define BATTLE_PLANT_SUMMON_H
#include "battle_plants.h"
/* 创建->魅惑->Rise 共用调用，严禁绕过效果回调直接复用池槽。 */
void battle_plant_summon_ally_at(Game *world, const BattlePlantEffects *fx,
                                 int type, int row, float x, float rise);
void battle_plant_summon_ally_type(Game *world, const BattlePlantEffects *fx,
                                  int type, int row, int col, float rise);
void battle_plant_summon_ally_named(Game *world, const BattlePlantEffects *fx,
                                   const char *name, int row, int col, float rise);
#endif
