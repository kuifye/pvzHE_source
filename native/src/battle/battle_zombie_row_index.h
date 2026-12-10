#ifndef BATTLE_ZOMBIE_ROW_INDEX_H
#define BATTLE_ZOMBIE_ROW_INDEX_H
/* T32: shared row index is only a candidate set, never a cached camp or
 * damage eligibility policy. Same pool-slot order as the original scan.
 * For valid rows, first/next return -1 at end. Callers MUST still test
 * used, faction, hidden/dying and their own range/geometry.
 * Outside an active battle_zombies_update() cycle it returns all pool slots
 * in ascending order, preserving direct-call fallbacks. */
#include "battle_internal.h"
void battle_zombie_row_index_begin(const Game *world);
void battle_zombie_row_index_moved(int prior_row, int current_row);
uint64_t battle_zombie_row_revision(void);
void battle_zombie_row_index_end(void);
int battle_zombie_row_index_first(const Game *world, int row);
int battle_zombie_row_index_next(const Game *world, int row, int index);
#endif
