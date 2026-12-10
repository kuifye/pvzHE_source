#ifndef ZOMBIE_SPECIAL_ACTION_H
#define ZOMBIE_SPECIAL_ACTION_H

#include "zombie_special_interrupt.h"

/* These operations are the *production gameplay transition logic* for two
 * long-running abilities. They are built into the Vita target and compiled
 * unchanged into host regression tests; they never query PNG residency.
 *
 * Effects are reported as events and executed by battle_zombies.c, so the
 * transition code cannot spawn an Imp, play audio, or depend on the renderer.
 * Gameplay still owns Zombie's existing timers and one-shot flags. */
typedef enum {
    ZSPECIAL_NONE = 0,
    ZSPECIAL_START,
    ZSPECIAL_ADVANCE,
    ZSPECIAL_HOLD,
    ZSPECIAL_FINISH,
    ZSPECIAL_ABORT
} ZombieSpecialPhase;

enum {
    ZSPECIAL_EVENT_NONE        = 0u,
    ZSPECIAL_EVENT_RELEASE_IMP = 1u << 0,
    ZSPECIAL_EVENT_CAST_ENTRY  = 1u << 1
};

typedef struct {
    ZombieSpecialPhase phase;
    unsigned int events;   /* emitted once, consumed by gameplay caller */
    int consumes_update;   /* match existing early-return semantics */
} ZombieSpecialStep;

/* Garg Fire: pending -> start -> advance -> release at event frame -> finish.
 * Eating delays the start. An authored clip's absence releases immediately,
 * preserving the old no-clip behavior. Death aborts without inventing an Imp.
 * Caller remains responsible for release_imp() and setting imp_thrown. */
ZombieSpecialStep zombie_special_step_garg(Zombie *z, float dt,
                                          int has_clip,
                                          float release_sec,
                                          float end_sec);

/* Necromancer: cooldown -> cast entry/effect (immediate, exactly once) ->
 * presentation countdown -> finish. The cooldown continues to accumulate
 * during active casting but not during hard control.
 * No game effect is applied by this pure transition function. */
ZombieSpecialStep zombie_special_step_necro(Zombie *z, float dt,
                                           float cooldown_sec,
                                           float cast_sec);

/* One presentation hint, independent of visual Clip numbers. Future special
 * action types should extend this mapping rather than add priority branches
 * in battle_render.c or the top-level zombie_visual_state() chain. */
typedef enum {
    ZSPECIAL_VISUAL_NONE = 0,
    ZSPECIAL_VISUAL_GARG_FIRE,
    ZSPECIAL_VISUAL_NECRO_CAST
} ZombieSpecialVisual;

ZombieSpecialVisual zombie_special_visual(const Zombie *z);

#endif
