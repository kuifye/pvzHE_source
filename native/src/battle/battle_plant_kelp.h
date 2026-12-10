#ifndef BATTLE_PLANT_KELP_H
#define BATTLE_PLANT_KELP_H
#include "battle_plants.h"
/* 原有 BOSS 排除判定也用于阳光魅惑菇孢子，不复制判断规则。 */
int battle_plant_kelp_is_undragable(const Zombie *z);
/* 独占组件：只保存 battle_zombie_handle 代际句柄；
 * 目标槽位失效只取消抓取，完成抓取后统一销毁植物。 */
int battle_plant_kelp_try(Game *world, const BattlePlantEffects *effects,
                          Plant *p, int row, int col,
                          const TowerDefensePlantRow *def, float dt);
#endif
