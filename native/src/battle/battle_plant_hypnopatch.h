#ifndef BATTLE_PLANT_HYPNOPATCH_H
#define BATTLE_PLANT_HYPNOPATCH_H
#include "battle_plants.h"
/* 被啃记录函数 battle_plants_hypnopatch_capture 的公开声明仍在 battle_plants.h，
 * 以兼容 battle_zombies.c 的同步回调；此入口仅负责植物更新阶段。 */
int battle_plant_hypnopatch_try(Game *world, const BattlePlantEffects *effects,
                                Plant *p, int row, int col,
                                const TowerDefensePlantRow *def, float dt);
#endif
