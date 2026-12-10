#ifndef ZOMBIE_ARMOR_VISUAL_H
#define ZOMBIE_ARMOR_VISUAL_H
/* Source Cone and Bucket armor thresholds are 0.666 and 0.333. */
static inline int zombie_armor_visual_stage(float ratio) {
    if (ratio <= 0.333f) return 2;
    if (ratio <= 0.666f) return 1;
    return 0;
}
#endif
