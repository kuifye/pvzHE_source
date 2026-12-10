#ifndef BATTLE_ZOMBIE_BOSS_H
#define BATTLE_ZOMBIE_BOSS_H
/* Boss-only adapter between the shared zombie tick and the independent Boss
 * state machines. No Game/Zombie layout changes and no implicit global state.
 *
 * The three ports deliberately preserve existing synchronous gameplay:
 *  - smash_impact: the giant's shared presentation/effect channel
 *  - projectile_index: shared by regular zombie fire and vehicle throws
 *  - plant_target: existing collision/mask/eat eligibility
 * No callback may replace world or effects during this tick. */
#include "battle_zombies.h"

typedef struct {
    Game *world;
    const TowerDefenseLevelConfig *level;
    const BattleZombieEffects *effects;
    void (*smash_impact)(Game *world, float x, int row);
    int (*projectile_index)(const char *name);
    int (*plant_target)(int type);
} BattleZombieBossContext;

/* Return 1 when this frame is consumed by the Boss FSM; 0 for non-Boss.
 * Preserve event thresholds, RNG consumption and summon/impact order. */
int battle_zombie_boss_try(const BattleZombieBossContext *ctx,
                           Zombie *z, float dt);
int battle_zombie_boss_is_boss(const Zombie *z);
#endif
