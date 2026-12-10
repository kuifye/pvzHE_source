#ifndef BATTLE_LADDER_VISUAL_H
#define BATTLE_LADDER_VISUAL_H

/* Pure visual path over an already placed ladder.
 * signed_gap is the zombie anchor minus the ladder plant center measured in
 * the WALKING direction: positive before the obstacle, negative after it.
 * Both left-moving and hypnotized/right-moving zombies use the same curve.
 *
 *  +0.85 cell  -> begin ascending (0)
 *  +0.15 cell  -> reach ladder top (1)
 *  -0.15 cell  -> begin descending (1)
 *  -0.85 cell  -> ground again (0)
 *
 * Each ramp uses smoothstep (zero slope at entry/top/exit) to avoid an abrupt
 * vertical hop. No entity state, timers, save fields or GPU allocations. */
static inline float battle_ladder_visual_fraction(float signed_gap,
                                                   float cell_width) {
    if (cell_width <= 0.0f) return 0.0f;
    float d = signed_gap / cell_width;
    if (d >= 0.85f || d <= -0.85f) return 0.0f;
    if (d >= 0.15f) {
        float t = (0.85f - d) / 0.70f;
        return t * t * (3.0f - 2.0f * t);
    }
    if (d >= -0.15f) return 1.0f;
    float t = (d + 0.85f) / 0.70f;
    return t * t * (3.0f - 2.0f * t);
}

#endif /* BATTLE_LADDER_VISUAL_H */
