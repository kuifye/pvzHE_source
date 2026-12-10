/* Timed Groom impact effect: target-attached or fixed to the landing point. */
#include <math.h>
#include <stdlib.h>
#include "battle_gloom.h"
#include "battle_entities.h"
#include "battle_geometry.h"
#include "battle_projectile_policy.h"

void battle_gloom_spawn(Game *world, const Bullet *b, Zombie *target) {
    for (int i = 0; i < GLOOM_BURST_POOL_MAX; ++i) if (!world->gloom_bursts[i].remaining) {
        GloomBurst *v = &world->gloom_bursts[i];
        *v = (GloomBurst){4, b->target_row, b->air_hit, b->x, b->target_y, 0.0f, {0}};
        if (target) v->target = battle_zombie_handle(world->zombies, (int)(target - world->zombies));
        return;
    }
}

void battle_gloom_update(Game *world, float dt, void (*damage)(Zombie *, float)) {
    for (int i = 0; i < GLOOM_BURST_POOL_MAX; ++i) {
        GloomBurst *v = &world->gloom_bursts[i];
        if (!v->remaining) continue;
        v->timer -= dt;
        while (v->remaining && v->timer <= 0.0f) {
            Zombie *target = battle_zombie_resolve(world->zombies, v->target);
            if (target) { v->x = target->x; v->y = cell_shot_y(target->row); v->row = target->row; }
            for (int k = 0; k < IMPACT_POOL_MAX; ++k) if (!world->impacts[k].kind) {
                world->impacts[k] = (ImpactVisual){v->x, v->y, 0.0f, 10, 0.0f}; break;
            }
            Bullet filter = {0}; filter.air_hit = v->air_hit;
            for (int k = 0; k < ZOMBIE_COUNT; ++k) {
                Zombie *z = &world->zombies[k];
                if (!battle_projectile_target_allowed(z, &filter, BATTLE_TARGET_ACQUIRE)) continue;
                if (fabsf(z->x - v->x) > S(CELL_W * 1.5f) || abs(z->row - v->row) > 1) continue;
                damage(z, 20.0f);
            }
            --v->remaining;
            v->timer += 0.2f;
        }
    }
}
