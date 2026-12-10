#ifndef BATTLE_RENDER_NIGHT_H
#define BATTLE_RENDER_NIGHT_H
#include "battle_internal.h"
#include "orig/td_level.h"
/* Night mask and additive halos draw at the original fog/HUD ordering point.
 * Never schedule I/O in this stage or reorder translucent geometry. */
void battle_render_night_draw(const Game *world, const TowerDefenseLevelConfig *level);
void battle_render_night_snow(const Game *world, const TowerDefenseLevelConfig *level);

#endif
