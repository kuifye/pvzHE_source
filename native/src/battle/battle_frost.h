/* battle_frost.h —— 冰焰豌豆的「冻伤」（v303）
 *
 * 维护者 2026-11-15 规格：
 *   「冰焰豌豆的效果是，让僵尸陷入强减速，并造成 40 点伤害，
 *     并造成每秒 10 点冻伤，持续 4 秒。」
 * 即：直伤 40（弹伤通道）+ 强减速（Bullet.frozen -> Zombie.slow）
 *     + 冻伤 10dps x 4 秒（本文件，合计 40）。
 *
 * 冻伤与燃烧（battle_burn.h）是两条**完全独立**的计时器：同一只僵尸可以
 * 同时被烧和被冻伤，互不覆盖、各自结算。口径与 BuffBurn 一致，都是
 * 「按 delta 连续扣血」（FlagHurt(dps * delta)），不是每秒跳一次，
 * 所以护甲 / 断肢 / 抛小鬼 / 死亡动画全部复用 damage_zombie 那条链路。
 *
 * Refresh 语义：同类冻伤重叠时「时长取 max、dps 取 max」，不叠层。
 */
#ifndef BATTLE_FROST_H
#define BATTLE_FROST_H

#include "battle_internal.h"

#define FROST_DPS       10.0f   /* 每秒冻伤 */
#define FROST_TIME_SEC   4.0f   /* 持续 4 秒 -> 合计 40 */

static inline void zombie_apply_frost_vals(Zombie *z, float dps, float sec) {
    if (!z || !z->used || z->dying) return;
    if (sec <= 0.0f) sec = FROST_TIME_SEC;
    if (dps <= 0.0f) dps = FROST_DPS;
    if (z->frost_t < sec) z->frost_t = sec;
    if (dps > z->frost_dps) z->frost_dps = dps;
}

static inline void zombie_apply_frost(Zombie *z) {
    zombie_apply_frost_vals(z, FROST_DPS, FROST_TIME_SEC);
}

/* 推进一帧，返回本帧应结算的伤害（0 表示没在冻伤）。 */
static inline float zombie_frost_step(Zombie *z, float dt) {
    if (!z || z->frost_t <= 0.0f || dt <= 0.0f) return 0.0f;
    float used = (dt < z->frost_t) ? dt : z->frost_t;
    float dps = (z->frost_dps > 0.0f) ? z->frost_dps : FROST_DPS;
    z->frost_t -= used;
    if (z->frost_t < 1e-4f) {
        z->frost_t = 0.0f;
        z->frost_dps = 0.0f;
    }
    return dps * used;
}

#endif /* BATTLE_FROST_H */
