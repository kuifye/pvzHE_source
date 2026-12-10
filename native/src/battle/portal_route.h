/* portal_route.h —— v162b：把「索敌射线」按传送门拆成分段路径
 *
 * 问题：v162 只在 wave_events.c::portal_teleport() 里让 **Bullet / Zombie**
 * 进门换行，植物是否开火却仍由 battle_plants.c::check_ray_hit() 按射手本行
 * 判。结果有两种错：
 *   1) 本行没僵尸 -> 不开火，但门后另一行的僵尸本可以被打到；
 *   2) 本行门后还有僵尸 -> 开火，子弹一进门就被传走，本行目标反而打不到。
 *
 * 逆向口径：原作 TowerDefensePortal.cs 的 PortalZone : IProjectileZone
 *   GridY / RowSpan / OnBulletIntersect 由 BulletField.RegisterZone 驱动，
 *   TeleportBulletData 把弹丸 gridPos 改到对门行；本文件用**完全相同的门框
 *   半宽和出膛偏移**把射线也走一遍，保证「判得到的行」= 「子弹实际会到的行」。
 *
 * 为什么是 header-only static inline：battle_plants.c 会被 PC 探针单独编译
 * （tools/host_probe/build_msvc.bat 不链接 wave_events.c），放成外部函数会
 * 让探针链接失败；放头文件里则 wave_events.c 与 battle_plants.c 共用同一份
 * 门框几何，不会出现两处 half 不一致。
 */
#ifndef PORTAL_ROUTE_H
#define PORTAL_ROUTE_H

#include <math.h>
#include "battle_internal.h"     /* Game / PortalPair / PortalPair.hittable */
#include "battle_geometry.h"     /* cell_cx / cell_shot_y / W2SX / GRID_X */

/* 最多 4 对门，每对最多跳一次（与 portal_teleport 的 guard 语义一致），
 * 因此一条射线最多 4 次换行 = 5 段。 */
#define PORTAL_ROUTE_MAX_SEG (PORTAL_MAX_PAIRS + 1)

typedef struct {
    int   row;        /* 本段所在行，0-based */
    float x_from;     /* 本段起点（屏幕 x，沿发射方向） */
    float x_to;       /* 本段终点（屏幕 x；dir<0 时小于 x_from） */
    float oy;         /* 本段水平射线的 y = cell_shot_y(row) */
    float dist;       /* 段起点在整条路径上的累计飞行距离（用于取最近目标） */
} PortalRouteSeg;

/* 门框半宽：必须与 wave_events.c::portal_teleport() 的
 * `fabsf(b->x - gate_x) < half` / `fabsf(z->x - gate_x) < half` 同源。 */
static inline float portal_gate_half_width(void) {
    float cw = cell_cx(1) - cell_cx(0);
    float half = cw * 0.45f;
    return half > 0.0f ? half : 20.0f;
}

/* 从 (row, sx) 沿 dir 打一条水平射线，遇到 active && hittable 的门就跳到
 * 对门、换到对门行、继续同一方向；每对门只用一次（防来回抖 / 环）。
 *
 * end_x: 场地边界（dir>0 用 GROUND_RIGHT_S，dir<0 用 W2SX(GRID_X)）。
 * base_y: 起点射线的 y；换行时按两行 cell_shot_y 的差平移（与
 *         portal_teleport 里 b->y += cell_cy(dest)-cell_cy(src) 等价）。
 * 返回段数 >= 1；没有任何门时退化为原来的单段 (sx -> end_x)，
 * 所以非传送门关卡的行为逐字节不变。
 */
static inline int portal_route_build(const Game *g, int row, float sx, int dir,
                                     float end_x, float base_y,
                                     PortalRouteSeg *out, int max_seg) {
    if (!out || max_seg < 1) return 0;
    const float half = portal_gate_half_width();
    int used[PORTAL_MAX_PAIRS] = {0};
    int n = 0;
    int cur_row = row;
    float cur_x = sx;
    float traveled = 0.0f;

    while (n < max_seg) {
        int bp = -1, bg = 0;
        float benter = 0.0f;
        if (g) {
            for (int k = 0; k < g->portal_count && k < PORTAL_MAX_PAIRS; ++k) {
                const PortalPair *p = &g->portals[k];
                if (!p->active || !p->hittable || used[k]) continue;
                for (int gate = 0; gate < 2; ++gate) {
                    int gr = (gate ? p->row2 : p->row1) - 1;
                    if (gr != cur_row) continue;
                    float gx = cell_cx((gate ? p->col2 : p->col1) - 1);
                    /* 进门瞬间：射线刚踏进门框近边（dir>0 是 gx-half）。
                     * 若起点本来就在门框里，弹丸当帧就会被传走 -> 零长度段。 */
                    int inside = fabsf(cur_x - gx) < half;
                    float enter = inside ? cur_x : gx - (float)dir * half;
                    if (!inside) {
                        if (dir > 0 ? enter <= cur_x : enter >= cur_x) continue;
                    }
                    if (dir > 0 ? enter > end_x : enter < end_x) continue;
                    if (bp < 0 || fabsf(enter - cur_x) < fabsf(benter - cur_x)) {
                        bp = k; bg = gate; benter = enter;
                    }
                }
            }
        }
        /* 段数用尽前一步就收尾，保证最后一段一定延伸到场地边界。 */
        if (bp < 0 || n >= max_seg - 1) {
            out[n].row = cur_row;
            out[n].x_from = cur_x;
            out[n].x_to = end_x;
            out[n].oy = base_y + cell_shot_y(cur_row) - cell_shot_y(row);
            out[n].dist = traveled;
            ++n;
            break;
        }
        out[n].row = cur_row;
        out[n].x_from = cur_x;
        out[n].x_to = benter;
        out[n].oy = base_y + cell_shot_y(cur_row) - cell_shot_y(row);
        out[n].dist = traveled;
        ++n;
        traveled += fabsf(benter - cur_x);

        /* 与 portal_teleport() 一致：b->x = 对门中心 + dir*half*1.2f，
         * b->row = 对门行，b->y 加两段 cell_shot_y 的差。 */
        const PortalPair *p = &g->portals[bp];
        int dgate = 1 - bg;
        int drow = (dgate ? p->row2 : p->row1) - 1;
        float dx = cell_cx((dgate ? p->col2 : p->col1) - 1);
        used[bp] = 1;
        cur_x = dx + (float)dir * half * 1.2f;
        cur_row = drow;
    }
    return n;
}

/* 点 (zrow, zx) 是否落在某一段上（沿 dir 的方向内），命中时把沿路径距离
 * 写进 *dist。给 catapult / 其它按点找目标的索敌用。 */
static inline int portal_route_locate(const PortalRouteSeg *segs, int nseg, int dir,
                                      int zrow, float zx, float *dist) {
    for (int s = 0; s < nseg; ++s) {
        const PortalRouteSeg *sg = &segs[s];
        if (sg->row != zrow) continue;
        if (dir > 0 ? (zx <= sg->x_from || zx >= sg->x_to)
                    : (zx >= sg->x_from || zx <= sg->x_to)) continue;
        if (dist) *dist = sg->dist + fabsf(zx - sg->x_from);
        return 1;
    }
    return 0;
}

#endif /* PORTAL_ROUTE_H */
