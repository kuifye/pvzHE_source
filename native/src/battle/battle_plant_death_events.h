#ifndef BATTLE_PLANT_DEATH_EVENTS_H
#define BATTLE_PLANT_DEATH_EVENTS_H
#include "battle_plants.h"
/* 事件表保持原定义，独立分发只接受显式 Game/Effects，不保管状态。 */
int battle_plant_death_event_try(Game *world, const BattlePlantEffects *effects,
                                Plant *p, int r, int c, const PbDeathEvent *ev);
/* 卡池数据属于旧翻译单元，唯一包装出口以避免重复大表。 */
int battle_plants_pick_death_type(const BattlePlantEffects *effects,
                                  const char *spec, int min_cost, int max_cost);
/* v380：礼物盒（抽奖盒子）亡语抽卡：只出冒险可得植物；坐在骄阳莲叶上只出冰火系。 */
int battle_plants_pick_present_box(const BattlePlantEffects *effects,
                                   const char *spec, const Game *world, int r, int c);
#endif
