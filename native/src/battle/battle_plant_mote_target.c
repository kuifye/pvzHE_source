/* 索敌策略独立翻译单元：小猫找平面最近；魅惑孢子先扫最大 max_hp，
 * 再按 v318 飞行距家/最大 HP/其他飞行/地面优先级选中同档最近目标。
 * 不抽 RNG、不分配池位、不造成伤害。 */
#include "battle_plant_mote_target.h"
#include "battle_plant_kelp.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include <math.h>

/* v318：阳光孢子的魅惑优先级（用户 2026-11-17 口径）。返回 0..3，越小越优先：
 *   0 = 离家 HYPNO_CHARM_HOME_COLS 列以内的飞行单位
 *   1 = 场上 max_hp 最高的单位（不分飞行 / 地面）
 *   2 = 其余飞行单位
 *   3 = 其余地面单位
 * 「血量」取 max_hp（本体满血上限；护甲被磁力吸走时这段上限会同步扣减），
 * 而不是当前 hp —— 用户说的是「巨人等高血量单位」，讲的是单位种类，残血的
 * 巨人仍应排在普通僵尸前面。zombie_col() 以草坪左缘为第 0 列、家在最左，
 * 已经走到草坪外（负数列）同样算「离家更近」。 */
#define HYPNO_CHARM_HOME_COLS 5
static int hypno_spore_tier(Zombie *q, float top_hp) {
    if (q->air && zombie_col(q->x) < HYPNO_CHARM_HOME_COLS) return 0;
    if (top_hp > 0.0f && q->max_hp >= top_hp - 0.01f) return 1;
    if (q->air) return 2;
    return 3;
}

Zombie *battle_plant_mote_choose_target(Game *world, const Bullet *b, int is_hypno) {
    Zombie *zt = NULL;
    float bd = 1e9f;
    int btier = 99;   /* v318：仅阳光孢子用，越小越优先 */
    /* v318（用户 2026-11-17）：「让阳光魅惑菇优先攻击飞行单位、巨人等
     * 高血量单位」，魅惑顺序定为
     *   ① 离家 5 列内的飞行单位  ② 血量最高的单位
     *   ③ 其他飞行单位          ④ 其他单位
     * 分层口径见 hypno_spore_tier()；同档内仍按 v215 的全图平面距离取
     * 最近的一只。小猫向日葵（is_hypno == 0）完全不进这套分层。
     * 先扫一遍求 top_hp：判定要「与全场最高同档」，逐个比较会在遇到更
     * 高血量单位时把先前选中的同档目标降级，结果取决于遍历顺序。 */
    float top_hp = -1.0f;
    if (is_hypno) {
        for (int k = 0; k < ZOMBIE_COUNT; ++k) {
            Zombie *q = &world->zombies[k];
            if (!q->used || q->hypno || q->dying) continue;
            if (zombie_blown_hidden(q) || zombie_underground_hidden(q)) continue;
            /* 只对魅惑孢子生效：免疫目标不能进入“最高血量”优先级。 */
            if (zombie_buff_immune(q, TD_BUF_HYPNOSES)) continue;
            if (battle_plant_kelp_is_undragable(q)) continue;
            if (q->max_hp > top_hp) top_hp = q->max_hp;
        }
    }
    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        Zombie *q = &world->zombies[k];
        if (!q->used || q->hypno || q->dying) continue;
        if (zombie_blown_hidden(q) || zombie_underground_hidden(q)) continue;
        if (is_hypno && zombie_buff_immune(q, TD_BUF_HYPNOSES)) continue;
        if (is_hypno && battle_plant_kelp_is_undragable(q)) continue;  /* 魅惑不了 BOSS */
        /* v215：全图追踪 —— 不再限定本行、也不再排除身后的目标，
         * 按 (x,y) 平面距离挑最近的一只；命中段本来就用 zt->row
         * 算 dy，跨行扑击无需改动。 */
        float dx = q->x - b->x;
        float dy = cell_shot_y(q->row) - b->y;
        float d2 = dx * dx + dy * dy;
        if (!is_hypno) {
            if (d2 < bd) { bd = d2; zt = q; }
            continue;
        }
        /* v318：先比优先级档位，同档再比距离。 */
        int tier = hypno_spore_tier(q, top_hp);
        if (tier > btier) continue;
        if (tier == btier && d2 >= bd) continue;
        btier = tier; bd = d2; zt = q;
    }

    return zt;
}

/* ---- vNext: per-owner, temporary X-bin index --------------------------
 * The original full scan above is retained as an oracle / sparse fallback.
 *
 * In a 200-300 zombie scene each mote formerly repeated 320 slot checks;
 * hypno spores repeated a separate max-HP pass too. The index scans all 320
 * once per owner build (twice for hypno priority), then searches only bins
 * whose X-interval can beat the current distance. Hits invalidate and rebuild. Zombies are evaluated
 * in the *same* arithmetic as the original: dx^2 + dy^2, cell_shot_y(row).
 *
 * This is not a cross-frame cache: a different Plant update can spawn, move,
 * transform or remove Zombies. The caller invalidates after each successful
 * hit (including a hypnotize); otherwise nothing in the Mote motion loop
 * mutates Zombie geometry/status.
 *
 * IMPORTANT: bins change visitation order. Equal-distance ties resolve by
 * the original ascending zombie pool index, NOT by X-bin visitation order.
 */
#define MOTE_BIN_OFFSET 5

static int mote_target_eligible(const Zombie *q, int hypno) {
    if (!q->used || q->hypno || q->dying) return 0;
    if (zombie_blown_hidden(q) || zombie_underground_hidden(q)) return 0;
    if (hypno && zombie_buff_immune(q, TD_BUF_HYPNOSES)) return 0;
    if (hypno && battle_plant_kelp_is_undragable(q)) return 0;
    return 1;
}

/* Keep exact bucket bounds for pruning: the first/last buckets are open-ended.
 * A correction after floorf ensures the chosen bin and pruning bounds agree
 * even near an imprecisely representable cell boundary. */
static int mote_bin_for_x(float x, float width) {
    float raw = floorf(x / width) + (float)MOTE_BIN_OFFSET;
    if (raw <= 0.0f) return 0;
    if (raw >= (float)(MOTE_TARGET_BINS - 1)) return MOTE_TARGET_BINS - 1;
    int bin = (int)raw;
    while (bin > 0 && x < (float)(bin - MOTE_BIN_OFFSET) * width) --bin;
    while (bin < MOTE_TARGET_BINS - 1 &&
           x >= (float)(bin + 1 - MOTE_BIN_OFFSET) * width) ++bin;
    return bin;
}
static float mote_bin_min_dx2(float x, float width, int bin) {
    float delta = 0.0f;
    /* Clamp buckets have no bound on the exterior side. */
    if (bin > 0) {
        float left = (float)(bin - MOTE_BIN_OFFSET) * width;
        if (x < left) delta = left - x;
    }
    if (bin < MOTE_TARGET_BINS - 1) {
        float right = (float)(bin + 1 - MOTE_BIN_OFFSET) * width;
        if (x > right) delta = x - right;
    }
    /* Conservative 1px expansion absorbs float rounding at cell boundaries:
     * we may visit an extra bin, but must never prune a nearer candidate. */
    if (delta > 1.0f) delta -= 1.0f;
    else delta = 0.0f;
    return delta * delta;
}

void battle_plant_mote_target_index_init(MoteTargetIndex *index) {
    if (!index) return;
    index->valid = 0;
    index->hypno = 0;
    index->fallback = 0;
}
void battle_plant_mote_target_index_invalidate(MoteTargetIndex *index) {
    if (index) index->valid = 0;
}

static void mote_target_build(Game *world, int hypno, MoteTargetIndex *index) {
    for (int tier = 0; tier < MOTE_TARGET_TIERS; ++tier)
        for (int bin = 0; bin < MOTE_TARGET_BINS; ++bin)
            index->heads[tier][bin] = -1;
    index->hypno = !!hypno;
    index->valid = 1;
    index->fallback = 0;

    float width = S(CELL_W);
    if (!(width > 0.0f) || !isfinite(width)) { index->fallback = 1; return; }

    /* Hypno priority tier 1 is the *global* max HP, not the nearest bucket's.
     * Preserve both immunity and BOSS exclusions in the first pass. */
    float top_hp = -1.0f;
    if (hypno) {
        for (int k = 0; k < ZOMBIE_COUNT; ++k) {
            Zombie *q = &world->zombies[k];
            if (!mote_target_eligible(q, 1)) continue;
            if (q->max_hp > top_hp) top_hp = q->max_hp;
        }
    }

    /* Reverse insertion preserves ascending slot order *within* each bin.
     * Cross-bin ties are resolved explicitly by smaller slot below. */
    for (int k = ZOMBIE_COUNT - 1; k >= 0; --k) {
        Zombie *q = &world->zombies[k];
        if (!mote_target_eligible(q, hypno)) continue;
        if (!isfinite(q->x)) {
            /* Bad coordinates are rare; do not let an index misbucket them. */
            index->fallback = 1;
            return;
        }
        int tier = hypno ? hypno_spore_tier(q, top_hp) : 0;
        int bin = mote_bin_for_x(q->x, width);
        index->next[k] = index->heads[tier][bin];
        index->heads[tier][bin] = k;
    }
}

Zombie *battle_plant_mote_choose_indexed(Game *world, const Bullet *b,
                                         int is_hypno, MoteTargetIndex *index) {
    if (!world || !b) return NULL;
    if (!index) return battle_plant_mote_choose_target(world, b, is_hypno);
    if (!index->valid || index->hypno != !!is_hypno)
        mote_target_build(world, is_hypno, index);
    if (index->fallback || !isfinite(b->x) || !isfinite(b->y))
        return battle_plant_mote_choose_target(world, b, is_hypno);

    float width = S(CELL_W);
    int tiers = is_hypno ? MOTE_TARGET_TIERS : 1;
    for (int tier = 0; tier < tiers; ++tier) {
        int best_slot = -1;
        /* Cat's old initial bound is 1e9; Hypno accepts the first member of
         * the highest available tier even when very far from the board. */
        float best_d2 = 1e9f;
        for (int bin = 0; bin < MOTE_TARGET_BINS; ++bin) {
            float x_min_d2 = mote_bin_min_dx2(b->x, width, bin);
            if (is_hypno) {
                if (best_slot >= 0 && x_min_d2 > best_d2) continue;
            } else if (x_min_d2 > best_d2) continue;
            for (int k = index->heads[tier][bin]; k >= 0; k = index->next[k]) {
                Zombie *q = &world->zombies[k];
                /* Defensive live validation: normal changes inside this owner
                 * tick are also followed by explicit cache invalidation. */
                if (!mote_target_eligible(q, is_hypno)) continue;
                float dx = q->x - b->x;
                float dy = cell_shot_y(q->row) - b->y;
                float d2 = dx * dx + dy * dy;
                if (is_hypno) {
                    if (best_slot < 0 || d2 < best_d2 ||
                        (d2 == best_d2 && k < best_slot)) {
                        best_d2 = d2; best_slot = k;
                    }
                } else if (d2 < best_d2 ||
                           (best_slot >= 0 && d2 == best_d2 && k < best_slot)) {
                    best_d2 = d2; best_slot = k;
                }
            }
        }
        /* Higher-priority tiers always win, regardless of distance. */
        if (best_slot >= 0) return &world->zombies[best_slot];
    }
    return NULL;
}
