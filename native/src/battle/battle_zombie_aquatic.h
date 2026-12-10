#ifndef BATTLE_ZOMBIE_AQUATIC_H
#define BATTLE_ZOMBIE_AQUATIC_H
/* T38: water entry, dolphin vault and snorkel surface transitions.
 * Owns no render cache or new Zombie state fields. */
#include "battle_zombies.h"

static inline int battle_zombie_above_water(const Zombie *z) {
    return z->air || z->balloon_pop_t > 0.0f || z->imp_fly || z->drop_z > 0.0f ||
           (z->zbh & TD_ZBF_BUNGEE);
}

static inline int battle_zombie_touches_water(const Zombie *z) {
    return z->in_pool && !battle_zombie_above_water(z);
}

int battle_zombie_aquatic_name_has_dolphin(const char *name);
void battle_zombie_aquatic_update(Game *world, const TowerDefenseLevelConfig *level,
                                  Zombie *z, float dt);
int battle_zombie_aquatic_snorkel_contact(Zombie *z, Plant *target, float dt);
/* 1 means this tick is owned by JumpIn, Jump or UpToEat. */
int battle_zombie_aquatic_dolphin_contact(Game *world, Zombie *z, float dt,
                                           float scale, Plant *target);
#endif
