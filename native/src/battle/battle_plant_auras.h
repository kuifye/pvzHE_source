#ifndef BATTLE_PLANT_AURAS_H
#define BATTLE_PLANT_AURAS_H
#include "battle_plants.h"
/* caller 保管唯一的 plant_fire_rate_mult，不能在光环模块复制倍率公式。 */
void battle_plant_aura_firepatch(Game *world, const BattlePlantEffects *effects,
                                 Plant *p, int row, int col, const TowerDefensePlantRow *def,
                                 float dt, float fire_rate);
/* 6号路灯花和冰炬系弱冰冻，保持 3x3 植物与僵尸两种范围判定。 */
int battle_plant_has_cold_aura(const char *name);
void battle_plant_aura_cold(Game *world, Plant *p, int row, int col,
                            const TowerDefensePlantRow *def, float dt);
/* 骄阳睡莲每帧驱雾，定时灼烧直接走 damage_zombie。 */
void battle_plant_aura_sunpad(Game *world, const BattlePlantEffects *effects,
                              Plant *p, int row, int col, const TowerDefensePlantRow *def,
                              float dt);
#endif
