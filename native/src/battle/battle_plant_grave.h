#ifndef BATTLE_PLANT_GRAVE_H
#define BATTLE_PLANT_GRAVE_H
#include "battle_plants.h"
/* 返回 1 表示消费本次独占主动动作。 */
int battle_plant_grave_try(Game *world, const BattlePlantEffects *fx,
                          Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt);
#endif
