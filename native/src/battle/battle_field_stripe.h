#ifndef BATTLE_FIELD_STRIPE_H
#define BATTLE_FIELD_STRIPE_H
#include <string.h>

/* Shared visual/gameplay boundary for adventure 1-5. Other bowling levels
 * retain their own rules; do not infer a limit from conveyor mode alone. */
static inline int battle_bowling_stripe_column(const char *level_name) {
    return level_name && strcmp(level_name, "Level1_5") == 0 ? 3 : 0;
}
static inline int battle_bowling_column_allowed(const char *level_name, int column) {
    int boundary = battle_bowling_stripe_column(level_name);
    return !boundary || (column >= 0 && column < boundary);
}
#endif
