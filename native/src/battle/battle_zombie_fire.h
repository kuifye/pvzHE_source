#ifndef BATTLE_ZOMBIE_FIRE_H
#define BATTLE_ZOMBIE_FIRE_H
/* T28: autonomous FireComponent for standard plant-zombies.
 * Owns target selection, burst clocks, volley, Fume and Gloom effects.
 * The shared projectile emitter owns Bullet construction instead.
 *
 * All ports are synchronous. No Game/Zombie layout change or new RNG state. */
#include "battle_zombies.h"

typedef struct {
    Game *world;
    const BattleZombieEffects *effects;
    /* Deliberately use the unchanged collision/physique eligibility rule. */
    int (*plant_target)(int type);
} BattleZombieFireContext;

/* Called after vehicle FireComponent had a chance to consume the tick and
 * before ProduceComponent / plant contact. */
void battle_zombie_fire_tick(const BattleZombieFireContext *ctx,
                            Zombie *z, float dt);

/* Shared target rule: charmed vehicle shooters and ordinary plant-zombies
 * acquire the same closest hostile zombie in the same lane. */
int battle_zombie_fire_ally_row_target(const Game *world, int row,
                                       float zx, float *out_x);
#endif
