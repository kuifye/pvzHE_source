#ifndef BATTLE_PLANT_BLOWER_H
#define BATTLE_PLANT_BLOWER_H
#include "battle_plants.h"
/* 三叶草消耗型独占组件：返回 1 表示阻止后续独占组件与普通攻击。
 * 游戏状态和实体池由 Game 拥有；没有新建计时或 RNG 副本。 */
int battle_plant_blower_try(Game *world, Plant *p, int row, int col,
                           const TowerDefensePlantRow *def, float dt);
#endif
