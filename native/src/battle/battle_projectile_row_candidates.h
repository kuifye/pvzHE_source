#ifndef BATTLE_PROJECTILE_ROW_CANDIDATES_H
#define BATTLE_PROJECTILE_ROW_CANDIDATES_H
/* T21: fixed-capacity row bitmap, independent of gameplay and rendering.
 * Query preserves ascending original zombie pool slot order even for unions. */
#include <stdint.h>
#include <string.h>
#define BP_ROW_WORDS ((ZOMBIE_COUNT + 63) / 64)
typedef struct {
    uint64_t row[GRID_MAX_ROWS][BP_ROW_WORDS];
    uint64_t bosses[BP_ROW_WORDS];
    uint64_t airborne[GRID_MAX_ROWS][BP_ROW_WORDS];
    /* Full-screen queries must retain used entities even with invalid rows. */
    uint64_t all_used[BP_ROW_WORDS];
    uint64_t all_airborne[BP_ROW_WORDS];
} ProjectileRowCandidates;
typedef struct {
    uint64_t bits[BP_ROW_WORDS];
    int word, full_slot, fallback;
} ProjectileRowCandidateQuery;
static inline void projectile_row_candidates_clear(ProjectileRowCandidates *p) {
    memset(p, 0, sizeof(*p));
}
static inline void projectile_row_candidates_add(ProjectileRowCandidates *p,
        int slot, int row, int boss) {
    if (slot < 0 || slot >= ZOMBIE_COUNT) return;
    uint64_t bit = UINT64_C(1) << (slot & 63);
    p->all_used[slot >> 6] |= bit;
    if (row >= 0 && row < GRID_MAX_ROWS) p->row[row][slot >> 6] |= bit;
    if (boss) p->bosses[slot >> 6] |= bit;
}
/* Air-first projectiles often face many ground units but few flying ones.
 * This secondary mask only filters membership, not targeting eligibility. */
static inline void projectile_row_candidates_add_airborne(
        ProjectileRowCandidates *p, int slot, int row) {
    if (slot < 0 || slot >= ZOMBIE_COUNT) return;
    uint64_t bit = UINT64_C(1) << (slot & 63);
    p->all_airborne[slot >> 6] |= bit;
    if (row >= 0 && row < GRID_MAX_ROWS)
        p->airborne[row][slot >> 6] |= bit;
}
static inline void projectile_row_candidates_query(const ProjectileRowCandidates *p,
        int first, int last, int include_boss, int enabled,
        ProjectileRowCandidateQuery *out) {
    memset(out, 0, sizeof(*out));
    if (!enabled || !p) { out->fallback = 1; return; }
    if (first < 0) first = 0;
    if (last >= GRID_MAX_ROWS) last = GRID_MAX_ROWS - 1;
    for (int r = first; r <= last; ++r)
        for (int w = 0; w < BP_ROW_WORDS; ++w) out->bits[w] |= p->row[r][w];
    if (include_boss)
        for (int w = 0; w < BP_ROW_WORDS; ++w) out->bits[w] |= p->bosses[w];
}
/* Read-only pool membership broad phase; gameplay eligibility/ranking stays
 * with the original caller. No row clamp or pool-slot priority change. */
static inline void projectile_row_candidates_pool_query(
        const ProjectileRowCandidates *p, int airborne_only, int enabled,
        ProjectileRowCandidateQuery *out) {
    memset(out, 0, sizeof(*out));
    if (!enabled || !p) { out->fallback = 1; return; }
    memcpy(out->bits, airborne_only ? p->all_airborne : p->all_used,
           sizeof(out->bits));
}
static inline int projectile_row_candidate_next(ProjectileRowCandidateQuery *q) {
    if (q->fallback) return q->full_slot < ZOMBIE_COUNT ? q->full_slot++ : -1;
    while (q->word < BP_ROW_WORDS) {
        uint64_t bits = q->bits[q->word];
        if (!bits) { ++q->word; continue; }
        int bit = __builtin_ctzll(bits);
        q->bits[q->word] = bits & (bits - 1);
        int slot = q->word * 64 + bit;
        if (slot < ZOMBIE_COUNT) return slot;
    }
    return -1;
}
#endif
