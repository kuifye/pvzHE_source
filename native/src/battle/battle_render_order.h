#ifndef BATTLE_RENDER_ORDER_H
#define BATTLE_RENDER_ORDER_H
#include "battle_internal.h"
/* Row order, then original pool order. Returns the number of visible slots. */
int battle_zombie_draw_order(const Zombie zombies[ZOMBIE_COUNT], int row_count, int out[ZOMBIE_COUNT]);
#endif
