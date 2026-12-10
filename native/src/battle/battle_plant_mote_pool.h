#ifndef BATTLE_PLANT_MOTE_POOL_H
#define BATTLE_PLANT_MOTE_POOL_H
#include "battle_plants.h"
#define CAT_MOTE_DMG 20.0f
#define SUNPEA_WAKE_DELAY 1.0f
#define SUNPEA_MOTE_REACH_CELLS 3.0f

int battle_plant_mote_owner_name(const char *name);
int battle_plant_mote_count(Game *world, int row, int col);
/* Mint once per new Plant life from a monotonic per-Game nonzero sequence. */
uint64_t battle_plant_mote_ensure_identity(Game *world, Plant *owner);
void battle_plant_mote_spawn(Game *world, const BattlePlantEffects *effects, Plant *owner,
                             int row, int col, int ptype, float wander_r);
/* Claimant location + Plant generation is cached on Bullet. These functions
 * never scan the board for each Mote: direct lookup is O(1).
 * Plant remembers Bullet generation, so pool-slot reuse cannot consume a
 * different projectile during the same 1-second wake animation. */
int battle_plant_mote_claimed(Game *world, int bullet_index);
int battle_plant_mote_claim(Game *world, Plant *p, int row, int col, int bullet_index);
int battle_plant_mote_begin_wake(Game *world, Plant *p, int row, int col, int bullet_index);
Bullet *battle_plant_mote_resolve_claim(Game *world, const Plant *p);
/* Release preserves any still-living Mote for its original producer. */
void battle_plant_mote_release_claim(Game *world, Plant *p);
/* This infrequent 20-second Sun lookup is separate from per-Mote claims. */
int battle_plant_mote_sun_claimed(Game *world, int sun_index);
void battle_plant_motes_sweep(Game *world);
#endif
