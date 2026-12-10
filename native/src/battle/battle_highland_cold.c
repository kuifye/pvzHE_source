/* T18：雪夜寒潮与植物主动更新解耦。
 * 本地模块负责热源判定/免疫/气温损伤，不修改一般植物的行为调度。 */
#include "battle_highland_cold.h"
#include "battle_map.h"
#include "battle_plant_life.h"
#include "battle_night_light.h"
#include "highland_cold_rules.h"
#include <string.h>

#define HIGHLAND_COLD_DAMAGE_PER_SEC 1.0f

static int highland_is_fire_source(const Plant *p) {
    if (!p || !p->used || p->type < 1 || p->type > TD_PLANT_COUNT) return 0;
    return battle_night_light_kind(TD_PLANTS[p->type - 1].saveName) == NIGHT_LIGHT_HEAT;
}

/* 本帧一次性建立热源保护图（仅 15x27 byte，不做动态分配）。
 * 等价于此前每个待检查格都检查周围 3x3 是否存在热源，
 * 但移除了 405 格 * 9 格 * 6 槽的重复搜索。 */
static void highland_heat_coverage(const Game *w,
                                  unsigned char covered[GRID_MAX_ROWS][GRID_MAX_COLS]) {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            int heat = 0;
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl)
                if (highland_is_fire_source(&w->plants[r][c][sl])) { heat = 1; break; }
            if (!heat) continue;
            for (int rr = r - 1; rr <= r + 1; ++rr) {
                if (rr < 0 || rr >= ROWS) continue;
                for (int cc = c - 1; cc <= c + 1; ++cc) {
                    if (cc < 0 || cc >= COLS) continue;
                    covered[rr][cc] = 1;
                }
            }
        }
    }
}

void battle_highland_cold_update(Game *w, float dt, const BattlePlantEffects *effects) {
    if (!w || !effects || dt <= 0 || w->state != ST_PLAY ||
        battle_map_dave_highland(g_level) != 3) return;
    unsigned char covered[GRID_MAX_ROWS][GRID_MAX_COLS] = {{0}};
    highland_heat_coverage(w, covered);
    const int damage_tick = (int)w->t > (int)(w->t - dt);
    for (int r = 0; r < ROWS; ++r) for (int c = 0; c < COLS; ++c) {
        const int protected_cell = covered[r][c];
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            Plant *p = &w->plants[r][c][sl];
            if (!p->used || protected_cell || highland_cold_immune_type(p->type)) continue;
            /* 不改变原有冻伤延长、整秒伤害和壳宿主避免重复结算的语义。 */
            /* v340：烈焰毁灭菇免疫窗口内不挂弱冷冻（冻伤伤害照旧）。 */
            if (!plant_cold_guard_active(p) && p->cold_weak_t < dt + 0.2f) p->cold_weak_t = dt + 0.2f;
            if (!damage_tick) continue;
            if (p->slot == TD_SLOT_SURROUND) {
                int bound = 0;
                for (int k = 0; k < TD_SLOT_COUNT; ++k) {
                    Plant *host = &w->plants[r][c][k];
                    if (host != p && host->used && host->shield == p->type) { bound = 1; break; }
                }
                if (bound) continue;
            }
            plant_apply_damage(w, p, HIGHLAND_COLD_DAMAGE_PER_SEC, PLANT_HURT_WEATHER, effects);
        }
    }
}
