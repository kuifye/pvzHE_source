#ifndef BATTLE_PLANT_SPRING_H
#define BATTLE_PLANT_SPRING_H
#include "battle_plants.h"
/* QQ弹弹大喷菇独占动作：返回 1 表示取消普通开火/近战分支。
 * 仅按 PBOV_SPRING 生效，原有 0.7 格命中范围/2 格位移/0.5 秒冷却
 * 及冰系变体 3 秒冻结均不改；每命中一次自身扣 1/4 最大血量。 */
int battle_plant_spring_try(Game *world, const BattlePlantEffects *effects,
                            Plant *p, int row, int col,
                            const TowerDefensePlantRow *def, float dt);
#endif
