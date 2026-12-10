/* lookstar_rules.c —— 「观星 / 看星星」拼图判定
 *
 * 全部按 TowerDefenseBattleFeatureLookStar.cs 的 FreshGround() 口径：
 *     bool has = TowerDefenseManager.GetMapCell(check.gridPos)
 *                  .HasCharacter(check.packetName);
 *     preview.Visible = !has;        // 种上了就把虚影藏起来
 *     if (!has) allDone = false;
 *     ...
 *     if (anyValidCell && allDone) control.process.TryFinish();
 *
 * 这里不缓存 isfinish / checkDictionary：每次调用直接读 world->plants，
 * 所以「铲掉一格 -> 虚影立刻回来」「种错植物 -> 虚影仍在」都自动成立。
 * 原作是 0.5s 轮询一次，移植版每帧算，122 格上限、只比一个 int，成本可忽略。
 */
#include <string.h>

#include "lookstar_rules.h"

const LookStarLevel *lookstar_level(const char *name) {
    if (!name) return 0;
    for (int i = 0; i < LOOKSTAR_LEVEL_COUNT; ++i)
        if (!strcmp(name, LOOKSTAR_LEVELS[i].level)) return &LOOKSTAR_LEVELS[i];
    return 0;
}

int lookstar_cell_filled(const Game *world, const LookStarCheck *ck) {
    if (!world || !ck || ck->plant <= 0) return 0;
    int r = ck->row, c = ck->col;
    if (r < 0 || r >= world->rows || c < 0 || c >= COLS) return 0;
    for (int s = 0; s < TD_SLOT_COUNT; ++s) {
        const Plant *p = &world->plants[r][c][s];
        if (p->used && p->type == ck->plant) return 1;
    }
    return 0;
}

int lookstar_complete(const Game *world, const LookStarLevel *cfg) {
    if (!world || !cfg || cfg->count <= 0 || !cfg->checks) return 0;
    int valid = 0;
    for (int i = 0; i < cfg->count; ++i) {
        const LookStarCheck *ck = &cfg->checks[i];
        if (ck->row < 0 || ck->row >= world->rows ||
            ck->col < 0 || ck->col >= COLS) continue;   /* 原作：无效格跳过 */
        ++valid;
        if (!lookstar_cell_filled(world, ck)) return 0;
    }
    return valid > 0;
}

int lookstar_wave_loop(int wave_count, float flag_wave_interval) {
    if (wave_count <= 1) return 0;
    int n = (int)flag_wave_interval;
    if (n < 1) n = 1;
    int start = (wave_count - 1) / n * n;
    if (start < 0) start = 0;
    if (start >= wave_count) start = wave_count - 1;
    return start;
}
