#ifndef ZOMBIE_POOL_TICK_H
#define ZOMBIE_POOL_TICK_H

#include "battle_internal.h"
#include "battle_hit_flash.h"

/* The actual battle_zombies_update() entity iteration contract. Keep this
 * platform-free so the same source can drive 320 host entities and the Vita
 * game. Callbacks remain the existing real zombie_update_one() in production.
 *
 * Newly spawned entities in a FUTURE pool slot run later in the same tick;
 * entities spawned into slots already visited run next tick. This mirrors
 * the original for-loop, and is verified in the host integration probe.
 *
 * hit_flash uses original dt; gameplay uses dt * per-entity time_scale.
 * A win/house entry return interrupts iteration immediately. */
typedef int (*ZombiePoolUpdateOne)(void *context, Zombie *z, float scaled_dt);

static inline int zombie_pool_tick(Game *world, int capacity, float dt,
                                   void *context,
                                   ZombiePoolUpdateOne update_one) {
    if (!world || capacity <= 0 || !update_one) return 0;
    for (int i = 0; i < capacity; ++i) {
        Zombie *z = &world->zombies[i];
        if (!z->used) continue;
        hit_flash_tick(&z->hit_flash_t, dt);
        float zdt = dt * (z->time_scale > 0.0f ? z->time_scale : 1.0f);
        if (update_one(context, z, zdt)) return 1;
    }
    return 0;
}

#endif
