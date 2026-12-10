#ifndef BATTLE_PLANT_MOTE_BEHAVIOR_H
#define BATTLE_PLANT_MOTE_BEHAVIOR_H
#include "battle_plants.h"
/* 保留原 additive 阶段，不接管普通植物开火。 */
void battle_plant_mote_update(Game *world, const BattlePlantEffects *effects,
                              Plant *p, int row, int col,
                              const TowerDefensePlantRow *d, float dt);
#endif
