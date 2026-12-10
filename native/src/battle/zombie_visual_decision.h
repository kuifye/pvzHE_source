#ifndef ZOMBIE_VISUAL_DECISION_H
#define ZOMBIE_VISUAL_DECISION_H

#include "battle_internal.h"

/* Read-only presentation decision. Never mutate Zombie or advance any
 * gameplay timer here. The game simulation owns attack, cast, death and
 * movement decisions; this module maps those values to the same visual
 * priority rules previously embedded in battle_render.c.
 *
 * local_visual_flags includes per-entity modifications only (currently
 * garlic grossout). Mustache/water environment flags stay owned by the
 * existing zombie sprite/presentation system.
 *
 * The resolved animation time is NOT the full-pose resident frame. PNG page
 * misses are handled independently by zombie_sprite.c's generation-bound
 * last-known-complete snapshot; they never suspend simulation clocks. */
typedef struct {
    int animation;
    float animation_time;
    unsigned int local_visual_flags;
} ZombieVisualDecision;

int zombie_visual_state(const Zombie *z);
float zombie_visual_time(const Zombie *z, int animation);
unsigned int zombie_visual_local_flags(const Zombie *z);
ZombieVisualDecision zombie_visual_decide(const Zombie *z);

#endif
