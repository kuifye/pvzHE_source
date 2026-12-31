#ifndef T07_ZOMBIE_SPECIAL_MOCK_H
#define T07_ZOMBIE_SPECIAL_MOCK_H
/* Compile the exact production zombie_special_action.c with the same field
 * names and C types but without platform-specific battle_internal.h.
 * This header is force-included into BOTH translation units. */
#define BATTLE_INTERNAL_H
typedef struct { int phase; float t; } GarlicState;
static inline int garlic_active(const GarlicState *g) {
    return g && g->phase != 0;
}
typedef struct {
    int used, dying, ash_die, squashed, hypno;
    float hp, freeze, butter_time, seal_t, dizziness_t;
    GarlicState garlic;
    int throw_pending, throwing, imp_thrown, eating, attacking;
    float throw_t, necro_cast_t, necro_spawn_t;
    double atk_t;
} Zombie;
#endif
