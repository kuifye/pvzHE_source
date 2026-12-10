#ifndef BATTLE_ZOMBIE_VEHICLE_FIRE_H
#define BATTLE_ZOMBIE_VEHICLE_FIRE_H
/* Owns vehicle-only target, projectile release, summon and animation FSM.
 * The eligibility/ally target rules remain in general zombie combat. */
#include "battle_zombies.h"
typedef struct {
    Game *world;
    const BattleZombieEffects *effects;
    int (*plant_target)(int type);
    int (*ally_row_target)(const Game *world, int row, float x, float *out_x);
} BattleZombieVehicleFireContext;
int battle_zombie_vehicle_fire_try(const BattleZombieVehicleFireContext *ctx,
                                   Zombie *z, float dt);
#endif
