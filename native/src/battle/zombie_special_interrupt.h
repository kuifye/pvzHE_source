#ifndef ZOMBIE_SPECIAL_INTERRUPT_H
#define ZOMBIE_SPECIAL_INTERRUPT_H

#include "battle_internal.h"

/* One shared contract for the long-running Gargantuar Fire and Necromancer
 * cast presentations. Neither PNG residency nor rendering snapshot state
 * participates in this decision. Gameplay timers are the source of truth. */
typedef enum {
    ZSA_ADVANCE = 0, /* ordinary simulation dt; may reach one-shot event */
    ZSA_HOLD = 1,    /* hard control / garlic reaction; preserve progress */
    ZSA_ABORT = 2    /* death/destruction; never fire deferred event */
} ZombieSpecialGate;

/* Called by both ability paths after special action eligibility is checked.
 * Existing update ordering preempts most of these conditions; the explicit
 * gate also protects action handlers when their call order later changes. */
static inline ZombieSpecialGate zombie_special_gate(const Zombie *z) {
    if (!z || !z->used || z->dying || z->hp <= 0.0f ||
        z->ash_die || z->squashed)
        return ZSA_ABORT;
    if (z->freeze > 0.0f || z->butter_time > 0.0f ||
        z->seal_t > 0.0f || z->dizziness_t > 0.0f ||
        garlic_active(&z->garlic))
        return ZSA_HOLD;
    return ZSA_ADVANCE;
}

/* A one-shot Fire event is released only on a forward crossing.
 * This remains true after an arbitrary number of held updates: the gameplay
 * clock must not move while ZSA_HOLD, and a completed event is never replayed. */
static inline int zombie_special_crossed_event(float previous,
                                               float current, float event_time) {
    return previous < event_time && current >= event_time;
}

/* No damage/spawn callbacks here. Cancellation does NOT set imp_thrown:
 * a Gargantuar killed before the event frame must not magically have
 * released its Imp. If the event already fired, imp_thrown remains true.
 * Do not reset necro_spawn_t: the cast timer is distinct from ability CD. */
static inline void zombie_special_abort(Zombie *z) {
    if (!z) return;
    z->throw_pending = 0;
    z->throwing = 0;
    z->throw_t = 0.0f;
    z->necro_cast_t = 0.0f;
}
#endif
