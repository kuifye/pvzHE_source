/* Host-only regression for the *real* zombie_special_interrupt.h.
 * Predefine BATTLE_INTERNAL_H to supply the minimal Zombie fields used by
 * the policy. No VitaSDK required. */
#include <assert.h>
#include <stdio.h>

#define BATTLE_INTERNAL_H
typedef struct {
    int phase;
} GarlicState;
static inline int garlic_active(const GarlicState *g) {
    return g && g->phase != 0;
}
typedef struct {
    int used, dying, ash_die, squashed;
    float hp, freeze, butter_time, seal_t, dizziness_t;
    GarlicState garlic;
    int throw_pending, throwing, imp_thrown;
    float throw_t, necro_cast_t, necro_spawn_t;
} Zombie;
#include "zombie_special_interrupt.h"

static Zombie alive(void) {
    Zombie z = {0};
    z.used = 1;
    z.hp = 1000.0f;
    z.throw_pending = 1;
    z.throwing = 1;
    z.throw_t = 0.75f;
    z.necro_cast_t = 0.45f;
    z.necro_spawn_t = 7.5f;
    return z;
}
static void held_unchanged(Zombie *z) {
    const float t = z->throw_t, cast = z->necro_cast_t, cooldown = z->necro_spawn_t;
    const int pending = z->throw_pending, throwing = z->throwing;
    assert(zombie_special_gate(z) == ZSA_HOLD);
    assert(z->throw_t == t && z->necro_cast_t == cast &&
           z->necro_spawn_t == cooldown && z->throw_pending == pending &&
           z->throwing == throwing);
}
int main(void) {
    Zombie z = alive();
    assert(zombie_special_gate(&z) == ZSA_ADVANCE);
    z.freeze = 3.0f; held_unchanged(&z); z.freeze = 0.0f;
    assert(zombie_special_gate(&z) == ZSA_ADVANCE);
    z.butter_time = 2.0f; held_unchanged(&z); z.butter_time = 0.0f;
    z.seal_t = 2.0f; held_unchanged(&z); z.seal_t = 0.0f;
    z.dizziness_t = 2.0f; held_unchanged(&z); z.dizziness_t = 0.0f;
    z.garlic.phase = 1; held_unchanged(&z); z.garlic.phase = 0;

    /* Event crossing is independent of page residency and only fires once.
     * A frozen 0.75->0.75 update must not release the Imp. */
    assert(!zombie_special_crossed_event(.75f, .75f, 1.0f));
    assert(!zombie_special_crossed_event(.75f, .99f, 1.0f));
    assert(zombie_special_crossed_event(.99f, 1.01f, 1.0f));
    assert(!zombie_special_crossed_event(1.01f, 1.03f, 1.0f));

    z.dying = 1;
    assert(zombie_special_gate(&z) == ZSA_ABORT);
    zombie_special_abort(&z);
    assert(!z.throwing && !z.throw_pending && z.throw_t == 0.0f);
    assert(z.necro_cast_t == 0.0f && z.necro_spawn_t == 7.5f);
    assert(!z.imp_thrown);
    /* After the event frame, death must not roll back imp_thrown. */
    z = alive(); z.imp_thrown = 1; z.ash_die = 1;
    assert(zombie_special_gate(&z) == ZSA_ABORT);
    zombie_special_abort(&z); assert(z.imp_thrown == 1);
    z = alive(); z.hp = 0.0f; assert(zombie_special_gate(&z) == ZSA_ABORT);
    z = alive(); z.used = 0; assert(zombie_special_gate(&z) == ZSA_ABORT);
    z = alive(); z.squashed = 1; assert(zombie_special_gate(&z) == ZSA_ABORT);
    assert(zombie_special_gate(NULL) == ZSA_ABORT);
    puts("zombie special interrupt host probe PASS");
    return 0;
}
