#ifndef BATTLE_PLANT_MAGNET_H
#define BATTLE_PLANT_MAGNET_H
#include "battle_internal.h"

/* 一次推进磁力组件。调用者保留植物更新的原始组件顺序。 */
void battle_plant_magnet_update(Game *world, Plant *p, int row, int col,
                                const TowerDefensePlantRow *def, float dt);
int battle_plant_is_magnet_mine(int type);
void battle_plant_magnet_mine_collect(Game *world, int row, int col);
/* v385：磁力土豆雷的「可吸引目标 / 在吸引范围内」判定，触发扫描与真正
 * 吸引共用同一份口径（原作 MagnetComponent 的 checkRange=(2.5,2.5) 与
 * TryGetFirstMetalArmor）。 */
int battle_plant_magnet_mine_eligible(const Zombie *z);
int battle_plant_magnet_mine_in_range(const Zombie *z, int row, int col);

/* v320 磁力樱桃炸弹（PlantMagnetBomb）：落位当帧吸引 5x5 内带铁器的僵尸
 * 到身边 3x3，并记下只数（Plant.magnet_pull_n）供爆炸加伤。 */
#define MAGNET_BOMB_PULL_DMG 100.0f   /* 每吸到一只，爆炸伤害 +100（原作无上限） */
int battle_plant_is_magnet_bomb(int type);
void battle_plant_magnet_bomb_pull(Game *world, Plant *p, int row, int col);
#endif
