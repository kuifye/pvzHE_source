/* T33: Dancer owner state machine (moonwalk, walk, point, dance).
 * All transitions and one-shot spawn timing preserved from battle_zombies.c;
 * the four-slot generation handles are still managed by the original
 * callbacks and never cached as naked pointers. */
#include <math.h>
#include <string.h>
#include "battle_zombie_dancer.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_entities.h"

static const TowerDefenseDancerDef *dancer_def(const Zombie *z) {
    const TowerDefenseZombieDef *d = zdef(z);
    for (int i = 0; i < TD_DANCER_COUNT; i++)
        if (strcmp(TD_DANCER_DEFS[i].owner, d->name) == 0) return &TD_DANCER_DEFS[i];
    return NULL;
}

/* Intro is special to ZombieDisco; its first Point trigger must consume
 * the entry frame, but normal MoonWalk motion remains in zombie_walk(). */
static int dancer_moonwalk(const BattleZombieDancerContext *ctx, Zombie *z) {
    float threshold = S(CELL_W * 2.5f);
    int arrived = z->dance_intro_inside
        ? fabsf(z->x - z->dance_intro_x) > threshold
        : z->x < LAWN_RIGHT_S - threshold;
    if (arrived || ctx->find_plant(ctx->opaque, z, zombie_col(z->x), NULL)) {
        z->dance_state = 1;
        z->dance_t = 0.0f;
        z->spawn_done = 0;
        z->anim = 0.0f;
        return 1;
    }
    return 0;
}

/* Walk continues into normal attack/movement unless child combat holds the
 * formation. On timer expiry it changes stage but does not consume this tick. */
static int dancer_walk(const BattleZombieDancerContext *ctx, Zombie *z,
                       const TowerDefenseDancerDef *dd, float dt) {
    int blocked = 0;
    for (int i = 0; i < 4; ++i) {
        Zombie *child = battle_zombie_resolve(ctx->world->zombies, z->dancer_slots[i]);
        if (child && !child->dying && child->rise_t <= 0.0f &&
            (child->eating || child->attacking)) { blocked = 1; break; }
    }
    z->dancer_hold = blocked;
    if (blocked && !ctx->find_plant(ctx->opaque, z, zombie_col(z->x), NULL)) {
        z->anim += dt;
        return 1;
    }
    z->dance_t += dt;
    if (z->dance_t >= dd->walk_sec) {
        z->dance_state = ctx->has_vacancy(ctx->opaque, z) ? 1 : 2;
        z->dance_t = 0.0f;
        z->spawn_done = 0;
    }
    return 0;
}

/* Point is exclusive. Spawn is latched and may occur earlier than completion,
 * but cannot trigger a second time on slow / repeated frames. */
static int dancer_point(const BattleZombieDancerContext *ctx, Zombie *z,
                        const TowerDefenseDancerDef *dd, float dt) {
    z->eating = 0;
    z->dance_t += dt;
    if (!z->spawn_done && z->dance_t >= dd->spawn_sec) {
        ctx->spawn_backups(ctx->opaque, z, dd);
        z->spawn_done = 1;
    }
    if (z->dance_t >= dd->point_sec) {
        z->dance_state = !strcmp(zdef(z)->name, "ZombieDisco") ? 0 : 2;
        z->dance_t = 0.0f;
        z->anim = 0.0f;
        return 1;
    }
    z->anim += dt;
    return 1;
}

/* Dance yields to existing plant attack without advancing the dance timer.
 * Otherwise it keeps the owner and children in the same ArmRise phase. */
static int dancer_dance(const BattleZombieDancerContext *ctx, Zombie *z,
                        const TowerDefenseDancerDef *dd, float dt) {
    if (ctx->find_plant(ctx->opaque, z, zombie_col(z->x), NULL)) return 0;
    z->eating = 0;
    z->dance_t += dt;
    if (z->dance_t >= dd->dance_sec) {
        z->dance_state = ctx->has_vacancy(ctx->opaque, z) ? 1 : 0;
        z->dance_t = 0.0f;
        z->spawn_done = 0;
    }
    z->anim += dt;
    return 1;
}

/* T33b: a state dispatcher, not four intertwined pieces of logic.
 * As before, PogoJackson only reaches this call after the earlier Pogo
 * phase permits it. Unknown dance_state values use the old Dance fallback. */
int battle_zombie_dancer_tick(const BattleZombieDancerContext *ctx, Zombie *z, float dt) {
    if (!(z->zbh & TD_ZBF_DANCER)) return 0;
    const TowerDefenseDancerDef *dd = dancer_def(z);
    if (!dd) return 0;
    if (z->dance_state == 3 && !strcmp(zdef(z)->name, "ZombieDisco"))
        return dancer_moonwalk(ctx, z);
    if (z->dance_state == 0) return dancer_walk(ctx, z, dd, dt);
    if (z->dance_state == 1) return dancer_point(ctx, z, dd, dt);
    return dancer_dance(ctx, z, dd, dt);
}
