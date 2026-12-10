#ifndef BATTLE_PLANT_REPLACEMENT_H
#define BATTLE_PLANT_REPLACEMENT_H
#include "battle_internal.h"

/* 非玩家路径在恢复实体之前需要再次核对宿主，普通玩家种植不走此检查。 */
int battle_plant_cell_has_shield_host(const Game *world, int row, int col);

/* 亡语事件中登记，在下一次 battle_plants_update() 的早期阶段消费。 */
void battle_plant_respawn_push(Game *world, int type, int row, int col,
                               int stage, float hp, float delay);
void battle_plant_respawn_consume(Game *world, float dt);
#endif
