#ifndef BATTLE_ZOMBIE_SPECIAL_H
#define BATTLE_ZOMBIE_SPECIAL_H
/* T26: autonomous per-zombie special reactions (sleep, transform, magnetron,
 * scaredy hop, chess hop, shark bite and witch contact). Not a new global
 * scheduling layer: the normal exclusive priority chain still invokes it. */
#include "battle_zombies.h"

typedef struct {
    Game *world;
    const BattleZombieEffects *effects;
    /* Existing contact/plant selection is private to battle_zombies.c.
     * Pass the exact invoking context so target preference is not copied. */
    void *find_context;
    Plant *(*find_plant)(void *context, Zombie *z, int col, int *out_col);
} BattleZombieSpecialContext;

/* Return 1 when this zombie's tick was consumed (no later walk or attack).
 * 0 permits the original downstream action/contact phases to continue. */
int battle_zombie_special_tick(const BattleZombieSpecialContext *ctx,
                               Zombie *z, float *spd, float dt);
#endif
