#ifndef BATTLE_HIGHLAND_COLD_H
#define BATTLE_HIGHLAND_COLD_H
#include "battle_internal.h"
#include "battle_plants.h"
/* T18：DaveHighlandSnow 专属机制，植物基础更新只调一次，不直接决定抗寒规则。 */
void battle_highland_cold_update(Game *world, float dt, const BattlePlantEffects *effects);
#endif
