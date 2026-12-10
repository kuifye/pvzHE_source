#ifndef ZOMBIE_POSE_ATOMIC_H
#define ZOMBIE_POSE_ATOMIC_H

/* Include png_sprite_cache.h before this header in the Vita renderer.
 * The small policy is intentionally platform-free so host tests exercise
 * exactly the readiness gate used by the game. */
#ifndef PNG_PAGE_PENDING
#error "include png_sprite_cache.h (PNG_PAGE_* constants) before zombie_pose_atomic.h"
#endif

/* A full body/armor/prop pose is drawable only when its main body page
 * and every EXPECTED overlay page are resident. Confirmed ABSENT optional
 * overlays are allowed: some baked clips legitimately have no such layer.
 * PENDING overlays are never silently dropped from a committed pose. */
static inline int zombie_pose_atomic_ready(int body_state,
                                            const int *optional_states,
                                            unsigned optional_count) {
    if (body_state != PNG_PAGE_RESIDENT) return 0;
    for (unsigned i = 0; i < optional_count; ++i)
        if (optional_states[i] == PNG_PAGE_PENDING) return 0;
    return 1;
}

/* Both ordinary ZVState and special-strip ZHold histories use this exact
 * generation + type compatibility rule. A reused pool slot, a transformed
 * zombie, or a changed preview entry can never inherit an old pose. */
static inline int zombie_pose_same_identity(int valid,
                                             unsigned long long stored_id,
                                             int stored_type,
                                             unsigned long long requested_id,
                                             int requested_type) {
    return valid && stored_id == requested_id && stored_type == requested_type;
}
#endif
