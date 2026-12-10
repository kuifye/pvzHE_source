#ifndef BATTLE_ZOMBIE_POLE_H
#define BATTLE_ZOMBIE_POLE_H
/* T34: pole-run and jump animation phases. Caller owns the exact plant
 * eligibility and tall-blocker selection rule; no duplicate plant scan. */
#include "battle_zombies.h"
typedef struct {
    void *opaque;
    Plant *(*lookahead)(void *, const Zombie *, int col, int *out_col);
} BattleZombiePoleContext;
int battle_zombie_pole_tick(const BattleZombiePoleContext *, Zombie *,
                            float dt, int col, Plant **target);
#endif
