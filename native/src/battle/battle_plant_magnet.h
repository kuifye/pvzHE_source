#ifndef BATTLE_PLANT_MAGNET_H
#define BATTLE_PLANT_MAGNET_H
#include "battle_internal.h"

/* 一次推进磁力组件。调用者保留植物更新的原始组件顺序。 */
void battle_plant_magnet_update(Game *world, Plant *p, int row, int col,
                                const TowerDefensePlantRow *def, float dt);
int battle_plant_is_magnet_mine(int type);
void battle_plant_magnet_mine_collect(Game *world, int row, int col);

/* v320 磁力樱桃炸弹（PlantMagnetBomb）：落位当帧吸引 5x5 内带铁器的僵尸
 * 到身边 3x3，并记下只数（Plant.magnet_pull_n）供爆炸加伤。 */
#define MAGNET_BOMB_PULL_DMG 100.0f   /* 每吸到一只，爆炸伤害 +100（原作无上限） */
int battle_plant_is_magnet_bomb(int type);
void battle_plant_magnet_bomb_pull(Game *world, Plant *p, int row, int col);
#endif
