#ifndef BATTLE_ZOMBIE_VEHICLE_H
#define BATTLE_ZOMBIE_VEHICLE_H
/* Owner of car crush contact, ice lanes, and body footprint calculations.
 * Keep the general attack/immune predicate in the original contact module;
 * it is passed into this module so changes cannot diverge across callsites. */
#include "battle_zombies.h"

typedef struct {
    Game *world;
    const BattleZombieEffects *effects;
    int (*plant_immune)(const Plant *plant);
} BattleZombieVehicleContext;

/* Ice lifecycle: 1 = ice-dependent vehicle disintegrates this tick. */
int battle_zombie_vehicle_ice(const BattleZombieVehicleContext *ctx,
                              Zombie *z, float *speed, float dt);
/* Mutates collided plants; spike contact also kills the vehicle and clears
 * *target. Runs before ordinary walking, preserving the existing ordering. */
void battle_zombie_vehicle_crush(const BattleZombieVehicleContext *ctx,
                                 Zombie *z, Plant **target);
#endif
