#ifndef BATTLE_ZOMBIE_ABILITY_H
#define BATTLE_ZOMBIE_ABILITY_H
/* T36: periodic zombie abilities, separate from contact, movement and
 * passive special tick. All periodic skill timing and side effects remain
 * in one module; callers are deliberately thin and preserve priority. */
#include "battle_zombies.h"
typedef struct {
    Game *world;
    const BattleZombieEffects *effects;
} BattleZombieAbilityContext;

/* Initial delay is equal to the configured full cycle (0 when absent).
 * Called during spawn and after a type transformation; keep one table. */
float battle_zombie_ability_first_delay(const char *name);

/* Returns 1 if the cast consumed this tick, 0 if downstream stages run.
 * Never advances while hard-controlled, dying, or before its timer expires. */
int battle_zombie_ability_tick(const BattleZombieAbilityContext *ctx,
                              Zombie *z, float dt);
#endif
