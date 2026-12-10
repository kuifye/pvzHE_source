#ifndef BATTLE_ZOMBIE_MELEE_TARGET_H
#define BATTLE_ZOMBIE_MELEE_TARGET_H
/* T29: melee target selection owns shield/slot/collision eligibility and
 * the within-frame enemy zombie row index. The authoritative smash rule is
 * in battle_zombie_melee_attack, not copied here.
 * World, Zombie and save layouts remain unchanged. */
#include "battle_zombies.h"

int battle_zombie_melee_plant_target_for(const Zombie *z, int type);
Plant *battle_zombie_melee_find_plant(Game *world, Zombie *z,
                                     int col, int *out_col);
Zombie *battle_zombie_melee_find_foe(Game *world, Zombie *z, int dir);

/* Candidate index belongs to battle_zombie_row_index.h, also used by ranged
 * ally fire and special ability lookup; this header only owns melee policy. */
#endif
