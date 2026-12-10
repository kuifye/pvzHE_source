#ifndef BATTLE_COLD_AURA_H
#define BATTLE_COLD_AURA_H
#include "battle_geometry.h"

enum { COLD_AURA_SNOW = 1, COLD_AURA_FROST = 2 };
#define COLD_AURA_SEC 3.0f

/* Shared footprint for simulation and snow rendering. Overlap does not stack. */
static inline void battle_cold_aura_cells(const Game *world, int source_type,
                                          unsigned char cells[GRID_MAX_ROWS][GRID_MAX_COLS]) {
    if (!source_type || world->izm_mode) return;
    int cols = battle_grid_cols();
    for (int r = 0; r < world->rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const Plant *p = &world->plants[r][c][TD_SLOT_GROUND];
            if (!p->used || p->type != source_type || p->hp <= 0.0f) continue;
            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    int row = r + dr, col = c + dc;
                    if (row < 0 || row >= world->rows || col < 0 || col >= cols) continue;
                    cells[row][col] |= COLD_AURA_SNOW;
                    if ((dr == 0 && dc != 0) || (dc == 0 && dr != 0)) cells[row][col] |= COLD_AURA_FROST;
                }
            }
        }
    }
}
#endif
