#ifndef BATTLE_REBOUND_H
#define BATTLE_REBOUND_H
#include "battle_geometry.h"
#include "plant_behavior.h"

static inline int battle_rebound_cell(const Game *world, int row, int col) {
    if (row < 0 || row >= world->rows || col < 0 || col >= world->cols) return 0;
    for (int slot = 0; slot < TD_SLOT_COUNT; ++slot) {
        const Plant *p = &world->plants[row][col][slot];
        if (p->used && pb_is_rebounder(p->type)) return 1;
    }
    return 0;
}

/* The live bounce requires both the zombie-column test and the plant cell
 * bounds. Use their intersection to trace the same region during acquisition. */
static inline int battle_rebound_first(const Game *world, int row, float from,
                                       float to, int skip_col, float *hit) {
    int direction = to >= from ? 1 : -1;
    int first = direction > 0 ? 0 : world->cols - 1;
    for (int col = first; col >= 0 && col < world->cols; col += direction) {
        if (col == skip_col || !battle_rebound_cell(world, row, col)) continue;
        float edge = W2SX(GRID_X + col * CELL_W);
        float lo = edge + (col == 0 ? 0.0f : 24.0f);
        float hi = edge + S(CELL_W);
        if (fmaxf(from, to) < lo || fminf(from, to) > hi) continue;
        *hit = direction > 0 ? fmaxf(from, lo) : fminf(from, hi);
        return col;
    }
    return -1;
}
#endif
