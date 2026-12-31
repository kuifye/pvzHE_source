/* This program LINKS the production zombie_special_action.c; unlike the
 * older header-only gate probe it actually executes the gameplay transition
 * and event emission code that is called by battle_zombies.c. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "zombie_special_action.h"

static int eq(float a, float b) { return fabsf(a - b) < .0001f; }

static Zombie alive(void) {
    Zombie z = {0};
    z.used = 1;
    z.hp = 1000.0f;
    return z;
}
static unsigned int apply_imp(Zombie *z, ZombieSpecialStep step,
                              unsigned int *release_count) {
    if (step.events & ZSPECIAL_EVENT_RELEASE_IMP) {
        ++*release_count;
        z->imp_thrown = 1;
        z->throw_pending = 0;
    }
    return step.events;
}
static void assert_held(Zombie *z, float release_sec, float end_sec) {
    float t = z->throw_t, cast = z->necro_cast_t, cool = z->necro_spawn_t;
    int throwing = z->throwing;
    ZombieSpecialStep g = zombie_special_step_garg(z, .2f, 1, release_sec, end_sec);
    ZombieSpecialStep n = zombie_special_step_necro(z, .2f, 10.0f, 1.4f);
    assert(g.phase == ((z->throw_pending || throwing)
                          ? ZSPECIAL_HOLD : ZSPECIAL_NONE));
    assert(g.consumes_update == throwing);
    assert(n.phase == ZSPECIAL_HOLD && n.consumes_update == (cast > 0));
    assert(g.events == 0 && n.events == 0);
    assert(eq(z->throw_t,t) && eq(z->necro_cast_t,cast));
    assert(eq(z->necro_spawn_t,cool));
}
static void test_garg_lifecycle(void) {
    Zombie z = alive();
    unsigned int releases = 0u;
    z.throw_pending = 1;
    z.eating = 1;
    ZombieSpecialStep s = zombie_special_step_garg(&z,.25f,1,2.0f,2.8f);
    assert(s.phase == ZSPECIAL_NONE && !s.consumes_update);
    assert(z.throw_pending && !z.throwing);
    z.eating = 0;
    s = zombie_special_step_garg(&z,.75f,1,2.0f,2.8f);
    assert(s.phase == ZSPECIAL_START && s.consumes_update);
    assert(eq(z.throw_t,.75f) && z.throwing && !z.throw_pending);
    assert(!apply_imp(&z,s,&releases));
    assert(zombie_special_visual(&z) == ZSPECIAL_VISUAL_GARG_FIRE);

    /* Five independent interruption sources preserve real progress. */
    z.freeze = 3.0f; assert_held(&z,2.0f,2.8f); z.freeze=0.0f;
    z.butter_time = 2.0f; assert_held(&z,2.0f,2.8f); z.butter_time=0.0f;
    z.seal_t = 2.0f; assert_held(&z,2.0f,2.8f); z.seal_t=0.0f;
    z.dizziness_t = 2.0f; assert_held(&z,2.0f,2.8f); z.dizziness_t=0.0f;
    z.garlic.phase = 2; assert_held(&z,2.0f,2.8f); z.garlic.phase=0;

    /* Hypnosis is not an interruption; the callback uses current faction. */
    z.hypno = 1;
    assert(zombie_special_visual(&z) == ZSPECIAL_VISUAL_GARG_FIRE);
    s = zombie_special_step_garg(&z,1.20f,1,2.0f,2.8f);
    assert(s.phase == ZSPECIAL_ADVANCE && s.events == 0);
    assert(eq(z.throw_t,1.95f));
    s = zombie_special_step_garg(&z,.10f,1,2.0f,2.8f);
    assert(s.phase == ZSPECIAL_ADVANCE && s.events == ZSPECIAL_EVENT_RELEASE_IMP);
    assert(eq(z.throw_t,2.05f));
    apply_imp(&z,s,&releases);
    assert(releases==1u && z.imp_thrown==1);
    s = zombie_special_step_garg(&z,.2f,1,2.0f,2.8f);
    apply_imp(&z,s,&releases);
    assert(releases==1u);
    s = zombie_special_step_garg(&z,.6f,1,2.0f,2.8f);
    assert(s.phase == ZSPECIAL_FINISH && !s.consumes_update);
    assert(!z.throwing && eq(z.throw_t,0.0f));
    assert(!zombie_special_step_garg(&z,1.0f,1,2.0f,2.8f).events);
    assert(releases==1u && z.imp_thrown==1);
}
static void test_garg_edges(void) {
    Zombie z = alive();
    unsigned int n=0;
    z.throw_pending=1; z.eating=1;
    ZombieSpecialStep s = zombie_special_step_garg(&z,.2f,0,2.0f,2.8f);
    assert(s.events==0 && z.throw_pending);
    z.eating=0;
    s = zombie_special_step_garg(&z,.2f,0,2.0f,2.8f);
    assert(s.phase==ZSPECIAL_FINISH && !s.consumes_update);
    assert(apply_imp(&z,s,&n)==ZSPECIAL_EVENT_RELEASE_IMP && n==1u);
    assert(!zombie_special_step_garg(&z,.2f,0,2.0f,2.8f).events);

    z=alive(); z.throw_pending=1;
    s=zombie_special_step_garg(&z,1.2f,1,1.0f,1.1f);
    assert(s.phase==ZSPECIAL_FINISH && !s.consumes_update);
    assert(s.events==ZSPECIAL_EVENT_RELEASE_IMP);apply_imp(&z,s,&n);
    assert(n==2u && z.imp_thrown);
    z=alive();z.throw_pending=1;z.throwing=1;z.throw_t=.8f;z.dying=1;
    s=zombie_special_step_garg(&z,.8f,1,1.0f,2.0f);
    assert(s.phase==ZSPECIAL_ABORT && !s.events);
    assert(!z.throwing && !z.throw_pending && !z.imp_thrown);
    z=alive();z.throw_pending=1;z.throwing=1;z.throw_t=1.4f;
    z.imp_thrown=1;z.ash_die=1;
    s=zombie_special_step_garg(&z,.4f,1,1.0f,2.0f);
    assert(s.phase==ZSPECIAL_ABORT && z.imp_thrown==1 && !s.events);
    z=alive();z.throw_pending=1;z.squashed=1;
    assert(zombie_special_step_garg(&z,.1f,1,1.0f,2.0f).phase==ZSPECIAL_ABORT);
    z=alive();z.throw_pending=1;z.hp=0.0f;
    assert(zombie_special_step_garg(&z,.1f,1,1.0f,2.0f).phase==ZSPECIAL_ABORT);
}
static void test_necro_lifecycle(void) {
    Zombie z=alive();unsigned int casts=0u;
    z.necro_spawn_t=9.5f;z.freeze=2.0f;
    ZombieSpecialStep s=zombie_special_step_necro(&z,.5f,10.0f,1.4f);
    assert(s.phase==ZSPECIAL_HOLD && s.events==0 && eq(z.necro_spawn_t,9.5f));
    z.freeze=0.0f;
    s=zombie_special_step_necro(&z,.5f,10.0f,1.4f);
    if(s.events & ZSPECIAL_EVENT_CAST_ENTRY) ++casts;
    assert(s.phase==ZSPECIAL_START && s.consumes_update && casts==1u);
    assert(eq(z.necro_cast_t,1.4f) && eq(z.necro_spawn_t,0.0f));
    assert(zombie_special_visual(&z)==ZSPECIAL_VISUAL_NECRO_CAST);
    z.hypno=1;z.freeze=1.0f;assert_held(&z,2.0f,3.0f);z.freeze=0.0f;
    z.garlic.phase=1;assert_held(&z,2.0f,3.0f);z.garlic.phase=0;
    z.eating=1;z.attacking=1;z.atk_t=7.0;
    s=zombie_special_step_necro(&z,.5f,10.0f,1.4f);
    if(s.events & ZSPECIAL_EVENT_CAST_ENTRY) ++casts;
    assert(s.phase==ZSPECIAL_ADVANCE && s.consumes_update && !s.events);
    assert(eq(z.necro_cast_t,.9f) && eq(z.necro_spawn_t,.5f));
    assert(!z.eating && !z.attacking && z.atk_t==0.0f);
    s=zombie_special_step_necro(&z,1.0f,10.0f,1.4f);
    if(s.events & ZSPECIAL_EVENT_CAST_ENTRY) ++casts;
    assert(s.phase==ZSPECIAL_FINISH && s.consumes_update);
    assert(eq(z.necro_cast_t,0.0f) && eq(z.necro_spawn_t,1.5f));
    assert(casts==1u);
    s=zombie_special_step_necro(&z,.1f,10.0f,1.4f);
    assert(s.phase==ZSPECIAL_NONE && !s.consumes_update && !s.events);
    assert(casts==1u);
    z.necro_cast_t=.3f;z.necro_spawn_t=5.0f;z.ash_die=1;
    s=zombie_special_step_necro(&z,1.0f,10.0f,1.4f);
    assert(s.phase==ZSPECIAL_ABORT && !s.events);
    assert(z.necro_cast_t==0 && eq(z.necro_spawn_t,5.0f));
}
static void test_mixed_abort(void) {
    Zombie z=alive();z.throwing=1;z.throw_pending=1;
    z.throw_t=1.0f;z.necro_cast_t=.7f;z.imp_thrown=1;
    z.dying=1;
    ZombieSpecialStep g=zombie_special_step_garg(&z,.2f,1,2.0f,3.0f);
    ZombieSpecialStep n=zombie_special_step_necro(&z,.2f,10.0f,1.4f);
    assert(g.phase==ZSPECIAL_ABORT && n.phase==ZSPECIAL_ABORT);
    assert(!z.throwing && !z.throw_pending && !z.necro_cast_t);
    assert(z.imp_thrown);
}
/* Deterministic cross-state matrix: combinations of four control sources,
 * a faction change and death before/after an authored event. Repeatedly
 * entering/leaving HOLD must never duplicate gameplay effects. This runs
 * the same production transition functions as battle_zombies.c. */
static void test_cross_state_matrix(void) {
    for (unsigned int mask = 0; mask < 64; ++mask) {
        Zombie g = alive();
        Zombie n = alive();
        g.throw_pending = 1;
        n.necro_spawn_t = 9.5f;
        unsigned int releases = 0, casts = 0;
        for (unsigned int frame = 0; frame < 90; ++frame) {
            g.freeze = n.freeze =
                ((mask & 1u) && frame % 7u == 0u) ? .5f : 0.0f;
            g.butter_time = n.butter_time =
                ((mask & 2u) && frame % 11u == 0u) ? .5f : 0.0f;
            g.seal_t = n.seal_t =
                ((mask & 4u) && frame % 13u == 0u) ? .5f : 0.0f;
            g.garlic.phase = n.garlic.phase =
                ((mask & 8u) && frame % 9u == 0u) ? 2 : 0;
            if ((mask & 16u) && frame == 10u) {
                g.hypno = 1;
                n.hypno = 1;
            }
            /* At 25*0.1 sec an unblocked Garg has released the Imp.
             * If death arrives earlier, no deferred event may escape. */
            if ((mask & 32u) && frame == 25u) {
                g.dying = 1;
                n.dying = 1;
            }
            float before_throw = g.throw_t, before_cast = n.necro_cast_t;
            ZombieSpecialGate gate_g = zombie_special_gate(&g);
            ZombieSpecialGate gate_n = zombie_special_gate(&n);
            ZombieSpecialStep gs = zombie_special_step_garg(
                &g, .1f, 1, 2.0f, 2.8f);
            ZombieSpecialStep ns = zombie_special_step_necro(
                &n, .1f, 10.0f, 1.4f);
            if (gs.events & ZSPECIAL_EVENT_RELEASE_IMP) {
                ++releases;
                g.imp_thrown = 1;
            }
            if (ns.events & ZSPECIAL_EVENT_CAST_ENTRY) ++casts;
            assert(releases <= 1u);
            assert(casts <= 1u);
            if (gate_g == ZSA_HOLD && gs.phase == ZSPECIAL_HOLD)
                assert(eq(before_throw, g.throw_t));
            if (gate_n == ZSA_HOLD && ns.phase == ZSPECIAL_HOLD)
                assert(eq(before_cast, n.necro_cast_t));
            if (gs.phase == ZSPECIAL_ABORT)
                assert(!g.throwing && !g.throw_pending && !gs.events);
            if (ns.phase == ZSPECIAL_ABORT)
                assert(!n.necro_cast_t && !ns.events);
        }
        if (!(mask & 32u)) {
            assert(releases == 1u);
            assert(casts == 1u);
        }
    }
}

int main(void) {
    test_cross_state_matrix();
    test_garg_lifecycle();
    test_garg_edges();
    test_necro_lifecycle();
    test_mixed_abort();
    puts("T07 production special-action lifecycle PASS");
    return 0;
}
