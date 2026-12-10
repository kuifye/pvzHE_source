#ifndef BATTLE_ZOMBIE_DANCER_H
#define BATTLE_ZOMBIE_DANCER_H
/* T33: Disco / Jackson owner phase logic only. The owner maintains
 * generation-checked slots and authoritative plant selection in the caller. */
#include "battle_zombies.h"
#include "orig/td_dancer.h"
typedef struct {
    Game *world;
    void *opaque;
    Plant *(*find_plant)(void *, Zombie *, int col, int *out_col);
    int (*has_vacancy)(void *, Zombie *);
    void (*spawn_backups)(void *, Zombie *, const TowerDefenseDancerDef *);
} BattleZombieDancerContext;
/* Returns 1 if Point/Dance/formation hold consumed the current tick. */
int battle_zombie_dancer_tick(const BattleZombieDancerContext *, Zombie *, float dt);
#endif
