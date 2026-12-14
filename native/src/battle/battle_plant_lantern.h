#ifndef BATTLE_PLANT_LANTERN_H
#define BATTLE_PLANT_LANTERN_H
#include "battle_plants.h"
#include "orig/td_level.h"
void battle_lantern_reset_hits(void);
/* 附加光环，返回 void，不短路普通射击/近战。 */
void battle_plant_lantern_tangle_update(Game *world, const BattlePlantEffects *effects,
                                       Plant *p, int row, int col,
                                       const TowerDefensePlantRow *def, float dt);
void battle_plant_lantern_em_update(Game *world, const BattlePlantEffects *effects,
                                    Plant *p, int row, int col,
                                    const TowerDefensePlantRow *def, float dt);
/* 亡语只能由 plant_death_spawn 原阶段触发，传当关地图配置，水陆结果不能
 * 从格子静态属性猜测，也不能在光环每帧更新里触发。 */
void battle_plant_lantern_tangle_death(Game *world, const BattlePlantEffects *effects,
                                      const TowerDefenseLevelConfig *level,
                                      Plant *p, int row, int col);
#endif
