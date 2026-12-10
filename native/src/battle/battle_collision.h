#ifndef BATTLE_COLLISION_H
#define BATTLE_COLLISION_H

typedef enum {
    BATTLE_CIRCLE_NONE,
    BATTLE_CIRCLE_ENDPOINT,
    BATTLE_CIRCLE_ENTRY
} BattleCircleContact;

/* Legacy projectile policy: test the endpoint first, then the segment's entry
 * root. An inside start with an outside endpoint is not treated as a hit.
 * radius_squared avoids changing the callers' floating-point calculations.
 * entry_t is written only for ENTRY; all other outcomes leave it unchanged. */
BattleCircleContact battle_segment_circle_contact(
    float x0, float y0, float x1, float y1,
    float cx, float cy, float radius_squared, float *entry_t);
#endif
