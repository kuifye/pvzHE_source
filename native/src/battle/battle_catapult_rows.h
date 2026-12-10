#ifndef BATTLE_CATAPULT_ROWS_H
#define BATTLE_CATAPULT_ROWS_H
#include "battle_zombie_row_index.h"
#include <stdint.h>

/* Stack-owned by one plant pass; no save fields or borrowed Game pointers.
 * state: 0 unused, 1 one ordinary shot, 2 built. Never retain eligibility,
 * x coordinates or targets; transparent to same-step damage and charm. */
typedef struct {
    int state;
    int16_t head[GRID_MAX_ROWS], next[ZOMBIE_COUNT];
    uint64_t birth, move;
} CatapultRows;
_Static_assert(ZOMBIE_COUNT <= INT16_MAX, "lob row slots fit in int16_t");

/* NULL means original full-slot iteration. Do not pay a build when a pass
 * produces only one shot; callers still apply a cheap live row gate. */
static inline const int16_t *catapult_row_chain(CatapultRows *rows, const Game *g,
                                                int row, int *first) {
    *first = 0;
    if (!rows || g->portal_count || row < 0 || row >= GRID_MAX_ROWS) return NULL;
    if (rows->state == 0) { rows->state = 1; return NULL; }
    uint64_t move = battle_zombie_row_revision();
    if (rows->state != 2 || rows->birth != g->zombie_sequence || rows->move != move) {
        for (int r = 0; r < GRID_MAX_ROWS; ++r) rows->head[r] = -1;
        for (int i = ZOMBIE_COUNT-1; i >= 0; --i) {
            const Zombie *z = &g->zombies[i];
            if (!z->used || z->row < 0 || z->row >= GRID_MAX_ROWS) continue;
            rows->next[i] = rows->head[z->row];
            rows->head[z->row] = (int16_t)i;
        }
        rows->state = 2; rows->birth = g->zombie_sequence; rows->move = move;
    }
    *first = rows->head[row];
    return rows->next;
}
#endif
