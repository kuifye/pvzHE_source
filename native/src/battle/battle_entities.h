#ifndef BATTLE_ENTITIES_H
#define BATTLE_ENTITIES_H
#include "battle_internal.h"
/* Begin a new life in a free slot. All creation paths must use this helper.
 * Sequence exhaustion fails without resetting the slot or wrapping IDs. */
int battle_zombie_begin_lifetime(Zombie *slot, uint64_t *sequence);
ZombieHandle battle_zombie_handle(const Zombie zombies[ZOMBIE_COUNT], int index);
Zombie *battle_zombie_resolve(Zombie zombies[ZOMBIE_COUNT], ZombieHandle handle);
#endif
