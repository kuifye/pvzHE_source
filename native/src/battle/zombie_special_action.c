#include "zombie_special_action.h"

/* No image, frame cache, renderer or device dependency in this file. */

static ZombieSpecialStep result(ZombieSpecialPhase phase, int consume,
                                unsigned int events) {
    ZombieSpecialStep r = {phase, events, consume};
    return r;
}

ZombieSpecialStep zombie_special_step_garg(Zombie *z, float dt,
                                          int has_clip,
                                          float release_sec,
                                          float end_sec) {
    if (!z || (!z->throw_pending && !z->throwing))
        return result(ZSPECIAL_NONE, 0, ZSPECIAL_EVENT_NONE);

    ZombieSpecialGate gate = zombie_special_gate(z);
    if (gate == ZSA_ABORT) {
        zombie_special_abort(z);
        return result(ZSPECIAL_ABORT, 0, ZSPECIAL_EVENT_NONE);
    }
    if (gate == ZSA_HOLD)
        return result(ZSPECIAL_HOLD, z->throwing != 0, ZSPECIAL_EVENT_NONE);

    /* Once the event fired in an earlier update, stale pending state must
     * not start another throw. An in-flight Fire clip still finishes. */
    if (z->imp_thrown && !z->throwing) {
        z->throw_pending = 0;
        return result(ZSPECIAL_NONE, 0, ZSPECIAL_EVENT_NONE);
    }

    ZombieSpecialPhase phase = ZSPECIAL_ADVANCE;
    if (!z->throwing) {
        /* The original Fire action may start only from Idle/Walk. */
        if (z->eating)
            return result(ZSPECIAL_NONE, 0, ZSPECIAL_EVENT_NONE);
        z->throw_pending = 0;
        if (!has_clip)
            return result(ZSPECIAL_FINISH, 0, ZSPECIAL_EVENT_RELEASE_IMP);
        z->throwing = 1;
        z->throw_t = 0.0f;
        z->eating = 0;
        z->attacking = 0;
        phase = ZSPECIAL_START;
    }

    const float prev = z->throw_t;
    z->throw_t += dt;
    unsigned int events = ZSPECIAL_EVENT_NONE;
    if (!z->imp_thrown &&
        zombie_special_crossed_event(prev, z->throw_t, release_sec))
        events |= ZSPECIAL_EVENT_RELEASE_IMP;

    if (z->throw_t >= end_sec) {
        z->throwing = 0;
        z->throw_t = 0.0f;
        /* The original caller falls through to Walk/Eat in this frame. */
        return result(ZSPECIAL_FINISH, 0, events);
    }
    return result(phase, 1, events);
}

ZombieSpecialStep zombie_special_step_necro(Zombie *z, float dt,
                                           float cooldown_sec,
                                           float cast_sec) {
    if (!z)
        return result(ZSPECIAL_ABORT, 0, ZSPECIAL_EVENT_NONE);
    ZombieSpecialGate gate = zombie_special_gate(z);
    if (gate == ZSA_ABORT) {
        zombie_special_abort(z);
        return result(ZSPECIAL_ABORT, 0, ZSPECIAL_EVENT_NONE);
    }
    if (gate == ZSA_HOLD)
        return result(ZSPECIAL_HOLD, z->necro_cast_t > 0.0f,
                      ZSPECIAL_EVENT_NONE);

    if (z->necro_cast_t > 0.0f) {
        z->necro_cast_t -= dt;
        if (z->necro_cast_t < 0.0f) z->necro_cast_t = 0.0f;
        /* Mirrors the old BatchUpdate: this cast window also contributes
         * to the next cooldown, but never resets or repeats the effect. */
        if (z->necro_spawn_t < cooldown_sec)
            z->necro_spawn_t += dt;
        z->eating = 0;
        z->attacking = 0;
        z->atk_t = 0.0f;
        /* A completed cast still consumes this frame, as before. */
        return result(z->necro_cast_t > 0.0f ? ZSPECIAL_ADVANCE
                                              : ZSPECIAL_FINISH,
                      1, ZSPECIAL_EVENT_NONE);
    }

    z->necro_spawn_t += dt;
    if (z->necro_spawn_t < cooldown_sec)
        return result(ZSPECIAL_NONE, 0, ZSPECIAL_EVENT_NONE);

    z->necro_spawn_t = 0.0f;
    z->necro_cast_t = cast_sec;
    z->eating = 0;
    return result(ZSPECIAL_START, 1, ZSPECIAL_EVENT_CAST_ENTRY);
}

ZombieSpecialVisual zombie_special_visual(const Zombie *z) {
    if (!z || z->dying || z->ash_die || z->squashed)
        return ZSPECIAL_VISUAL_NONE;
    if (z->throwing) return ZSPECIAL_VISUAL_GARG_FIRE;
    if (z->necro_cast_t > 0.0f) return ZSPECIAL_VISUAL_NECRO_CAST;
    return ZSPECIAL_VISUAL_NONE;
}
