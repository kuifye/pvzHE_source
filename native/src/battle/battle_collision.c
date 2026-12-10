#include <math.h>
#include "battle_collision.h"

/* 线段-圆相交检测（用于抛射物轨迹是否命中僵尸的圆形碰撞体）。
 *
 * 参数：线段端点 (x0,y0)->(x1,y1)，圆心 (cx,cy)，半径平方 radius_squared，
 *       entry_t 用于回传「从起点出发首次进入圆」的参数 t∈[0,1]。
 * 返回：
 *   BATTLE_CIRCLE_ENDPOINT —— 起点本就在圆内（端点命中）；不写 entry_t。
 *   BATTLE_CIRCLE_ENTRY   —— 线段在行进途中穿入圆；写入 entry_t。
 *   BATTLE_CIRCLE_NONE    —— 不相交。
 * 约定：起点在圆内而终点在圆外，不算「穿入」命中（ENTRY 不置位、ENDPOINT 也不置位），
 *       仅当起点已在圆内才判 ENDPOINT。radius 以平方传入是为了让调用方避免开方、
 *       保持浮点计算一致。entry_t 仅 ENTRY 情形写入，其余保持调用前原值。 */
BattleCircleContact battle_segment_circle_contact(
    float x0, float y0, float x1, float y1,
    float cx, float cy, float radius_squared, float *entry_t) {
    float ex = x1 - cx, ey = y1 - cy;
    if (ex * ex + ey * ey <= radius_squared) return BATTLE_CIRCLE_ENDPOINT;
    float sx = x0 - cx, sy = y0 - cy;
    float dx = x1 - x0, dy = y1 - y0;
    float aa = dx * dx + dy * dy;
    if (aa > 1e-6f) {
        float bb = 2.0f * (sx * dx + sy * dy);
        float cc = sx * sx + sy * sy - radius_squared;
        float disc = bb * bb - 4.0f * aa * cc;
        if (disc >= 0.0f) {
            float t = (-bb - sqrtf(disc)) / (2.0f * aa);
            if (t >= 0.0f && t <= 1.0f) {
                if (entry_t) *entry_t = t;
                return BATTLE_CIRCLE_ENTRY;
            }
        }
    }
    return BATTLE_CIRCLE_NONE;
}
