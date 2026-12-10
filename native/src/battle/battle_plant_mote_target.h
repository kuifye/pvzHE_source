#ifndef BATTLE_PLANT_MOTE_TARGET_H
#define BATTLE_PLANT_MOTE_TARGET_H
#include "battle_plants.h"

/* Exact, ascending-slot full scan (also a reference fallback for sparse waves).
 * Never retain this returned Zombie pointer across frames. */
Zombie *battle_plant_mote_choose_target(Game *world, const Bullet *mote, int is_hypno);

/* High-density Mote targeting, scoped to exactly one producer Plant update.
 * Cache is local to the caller, never static and never persisted in Game.
 * 40 X bins cover the regular and 27-column boards, with unbounded edge
 * buckets for enemies still spawning or beyond the lawn. 4 priority tiers
 * implement v318 HypnoShroomSun semantics. */
#define MOTE_TARGET_BINS 40
#define MOTE_TARGET_TIERS 4
typedef struct {
    int valid;
    int hypno;
    int fallback;
    int heads[MOTE_TARGET_TIERS][MOTE_TARGET_BINS];
    int next[ZOMBIE_COUNT];
} MoteTargetIndex;

/* Zero once before first use; build lazily on first query. */
void battle_plant_mote_target_index_init(MoteTargetIndex *index);
Zombie *battle_plant_mote_choose_indexed(Game *world, const Bullet *mote,
                                         int is_hypno, MoteTargetIndex *index);
/* A hit (damage or hypnotize) may kill, transform, spawn or move Zombies;
 * invalidate immediately so the next Mote observes fresh target classes. */
void battle_plant_mote_target_index_invalidate(MoteTargetIndex *index);
#endif
