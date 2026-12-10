/* T32: frame-local row candidate index shared by close-combat, ranged
 * friendly targeting and special-ability proximity checks. The index is
 * rebuilt once at battle update entry and lazily on spawn/row mutation.
 * Outside the active pool traversal, fall back to unfiltered slot iteration;
 * no persistent Game/Zombie fields and no per-shot allocation. */
#include "battle_zombie_row_index.h"

/* T16：帧内按行宽相位索引，只加速僵尸对立阵营的短距离近战索敌。
 * 链表按原池位升序，原本「等距离优先先扫描到者」不变；阵营不进入索引，
 * 魅惑/恢复阵营后仍在查询时实时判定，避免缓存阵营造成漏敌。
 * 不在 Game/Zombie 中新增字段或每帧堆分配。 */
typedef struct {
    const Game *world;
    uint64_t sequence;
    int first[GRID_MAX_ROWS];
    int next[ZOMBIE_COUNT];
    int active, dirty;
} ZombieFoeRowIndex;
static ZombieFoeRowIndex g_foe_rows;
static void zombie_foe_rows_rebuild(const Game *world) {
    for (int r = 0; r < GRID_MAX_ROWS; ++r) g_foe_rows.first[r] = -1;
    for (int i = ZOMBIE_COUNT - 1; i >= 0; --i) {
        const Zombie *z = &world->zombies[i];
        g_foe_rows.next[i] = -1;
        if (!z->used || z->row < 0 || z->row >= GRID_MAX_ROWS) continue;
        g_foe_rows.next[i] = g_foe_rows.first[z->row];
        g_foe_rows.first[z->row] = i;
    }
    g_foe_rows.world = world;
    g_foe_rows.sequence = world->zombie_sequence;
    g_foe_rows.dirty = 0;
}
static int zombie_foe_rows_available(const Game *world, int row) {
    if (!g_foe_rows.active || g_foe_rows.world != world ||
        row < 0 || row >= GRID_MAX_ROWS) return 0;
    /* 新生僵尸可填入此前没有实体的池位，立即刷新，不能只等下一帧。 */
    if (g_foe_rows.dirty || g_foe_rows.sequence != world->zombie_sequence)
        zombie_foe_rows_rebuild(world);
    return 1;
}


/* These adapter hooks replace the original begin/end/dirty manipulation.
 * A newly spawned zombie still changes world->zombie_sequence and rebuilds
 * lazily, while row changes mark the same index dirty. */
void battle_zombie_row_index_begin(const Game *world) {
    zombie_foe_rows_rebuild(world);
    g_foe_rows.active = 1;
}
static uint64_t row_revision;
uint64_t battle_zombie_row_revision(void) { return row_revision; }
void battle_zombie_row_index_moved(int previous_row, int current_row) {
    if (previous_row == current_row) return;
    ++row_revision;
    if (g_foe_rows.active) g_foe_rows.dirty = 1;
}
void battle_zombie_row_index_end(void) {
    g_foe_rows.active = 0;
}


int battle_zombie_row_index_first(const Game *world, int row) {
    if (!world || row < 0 || row >= GRID_MAX_ROWS) return -1;
    if (zombie_foe_rows_available(world, row)) return g_foe_rows.first[row];
    return 0;   /* outside the active pool, caller keeps its row filter */
}

/* A caller can have obtained its current slot just before another actor
 * moved or killed that zombie. A lazy rebuild drops it from the row chain,
 * so next[index] would be -1 and incorrectly skip the rest of the row.
 * Resuming from the first live row candidate strictly after index preserves
 * original slot order. The slow path is only used for such stale cursors. */
int battle_zombie_row_index_next(const Game *world, int row, int index) {
    if (!world || index < 0 || index >= ZOMBIE_COUNT ||
        row < 0 || row >= GRID_MAX_ROWS) return -1;
    if (zombie_foe_rows_available(world, row)) {
        const Zombie *current = &world->zombies[index];
        if (!current->used || current->row != row) {
            for (int i = g_foe_rows.first[row]; i >= 0; i = g_foe_rows.next[i])
                if (i > index) return i;
            return -1;
        }
        return g_foe_rows.next[index];
    }
    return index + 1 < ZOMBIE_COUNT ? index + 1 : -1;
}
