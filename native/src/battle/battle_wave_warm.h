#ifndef BATTLE_WAVE_WARM_H
#define BATTLE_WAVE_WARM_H

#include "battle_level_override.h"
#include "battle_map.h"
#include "orig/td_zombie.h"

/* Snapshot only the asset keys: several level overrides reuse scratch wave
 * arrays. Never retain spawn pointers or run a random spawn to predict art. */
enum { WAVE_WARM_MAX = 6 };
typedef struct { int type, water, flight; } WaveWarmPage;
typedef struct {
    WaveWarmPage pages[WAVE_WARM_MAX];
    int count, cursor, wave, initialized;
    float last_t, next_t;
    const TowerDefenseLevelConfig *level;
} WaveWarmPlan;

static inline void wave_warm_add(WaveWarmPlan *plan, const char *name, int water, int flight) {
    if (!name || !*name || plan->count >= WAVE_WARM_MAX) return;
    int type = (int)(td_zombie_find(name) - TD_ZOMBIE_DEFS);
    for (int i = 0; i < plan->count; ++i) {
        WaveWarmPage p = plan->pages[i];
        if (type == p.type && water == p.water && flight == p.flight) return;
    }
    plan->pages[plan->count++] = (WaveWarmPage){type, water, flight};
}

static inline void wave_warm_plan(WaveWarmPlan *plan, const TowerDefenseLevelConfig *level,
                                  int wave, int rows) {
    *plan = (WaveWarmPlan){.wave=wave, .level=level, .initialized=1};
    if (!level || wave < 0) return;
    const TowerDefenseLevelWaveManagerConfig *wm = level_wave_manager(level);
    if (!wm || !wm->wave || wave >= wm->waveCount) return;
    const TowerDefenseLevelWaveConfig *w = &wm->wave[wave];
    /* Match battle_wave_update: first authored flag wins (even with num=0).
     * Periodic flags are ordinary ZombieFlag, not wm->flagZombie. */
    if (battle_wave_is_huge(wm, wave)) {
        const TowerDefenseLevelSpawnConfig *flag = NULL;
        for (int i = 0; w->spawn && i < w->spawnCount; ++i)
            if (battle_wave_flag_name(w->spawn[i].zombie)) { flag = &w->spawn[i]; break; }
        int water = flag && flag->line > 0 && flag->line <= rows &&
                    battle_map_row_is_water(level, flag->line - 1);
        wave_warm_add(plan, flag ? flag->zombie : "ZombieFlag", water, 0);
    }
    if (!w->spawn || w->spawnCount <= 0) return;
    for (int i = 0; i < w->spawnCount && plan->count < WAVE_WARM_MAX; ++i) {
        const TowerDefenseLevelSpawnConfig *sp = &w->spawn[i];
        if (!sp->zombie || sp->num <= 0 || battle_wave_flag_name(sp->zombie)) continue;
        int water = sp->line > 0 && sp->line <= rows &&
                    battle_map_row_is_water(level, sp->line - 1);
        wave_warm_add(plan, sp->zombie, water, 0);
        if (!strcmp(sp->zombie, "ZombieSwanRider"))
            wave_warm_add(plan, sp->zombie, 0, 1);
    }
}

/* One hint per eligible frame, at least 100 ms apart. An expired wave
 * discards its remaining hints; drawing never waits for the forecast. */
static inline int wave_warm_next(WaveWarmPlan *plan, const TowerDefenseLevelConfig *level,
                                 int wave, int rows, float t, float countdown,
                                 WaveWarmPage *page) {
    if (!level || wave < 0) return 0;
    if (!plan->initialized || plan->level != level || plan->wave != wave || t < plan->last_t)
        wave_warm_plan(plan, level, wave, rows);
    plan->last_t = t;
    if (plan->cursor >= plan->count || t < plan->next_t ||
        (wave == 0 ? t < 5.0f : countdown > 4.0f)) return 0;
    *page = plan->pages[plan->cursor++];
    plan->next_t = t + 0.10f;
    return 1;
}
#endif
