#ifndef BATTLE_ZOMBIE_CONTACT_SPECIAL_H
#define BATTLE_ZOMBIE_CONTACT_SPECIAL_H
/* T30: contact-only exceptions shared by the post-status zombie contact
 * phase. No walk, projectile or main contact scheduler in this module.
 *
 * The caller preserves the original order:
 *   crush -> holo filter -> Chomper hold -> gardener/ladder -> pole/pogo/
 *   dolphin -> dancer -> foe selection -> squash/chomper/kelp -> vehicle.
 * Helpers are synchronous and never cache Plant/Zombie pointers. */
#include "battle_zombies.h"

typedef struct {
    Game *world;
    const BattleZombieEffects *effects;
    float (*walk_var)(const Zombie *z);
} BattleZombieContactSpecialContext;

void battle_zombie_contact_filter_holo(Zombie *z, int col, Plant **target);
int battle_zombie_contact_sucked(const BattleZombieContactSpecialContext *ctx,
                                Zombie *z, Plant *target, float dt);
void battle_zombie_contact_obstacles(const BattleZombieContactSpecialContext *ctx,
                                    Zombie *z, Plant **target);
int battle_zombie_contact_dancer(const BattleZombieContactSpecialContext *ctx,
                                Zombie *z, Plant *target, float *speed);
#endif
