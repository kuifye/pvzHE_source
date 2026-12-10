#ifndef BATTLE_ZOMBIE_FIRE_PROJECTILE_H
#define BATTLE_ZOMBIE_FIRE_PROJECTILE_H
/* Shared FireComponent emitter: only creates bullets. Cadence, target and
 * ammo are the caller's responsibility; never advance timers here. */
#include "battle_internal.h"
#include "zombie_fire_policy.h"
int battle_zombie_projectile_index(const char *name);
void battle_zombie_fire_bullet(Game *world, const Zombie *z, const ZombieFireDef *def,
                              int row, int src_row, float target_x, int ally);
#endif
