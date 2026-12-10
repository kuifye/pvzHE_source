/* Mote 弹池生命周期：槽位分配、owner 身份、随机锚点、
 * 唤醒认领查询和失去主人的回收。沿用原有随机数调用顺序和池索引规则。
 * sweep 在每帧植物循环前执行；已认领的 mote 允许原主人提前离场。 */
#include "battle_plant_mote_pool.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "gameplay/plant_element.h"
#include <string.h>
#include <stdint.h>

/* Per-world allocator. Zero is never a legal lifetime; exhaustion fails closed. */
static uint64_t mote_next_id(Game *w) {
    if (!w || w->mote_sequence == UINT64_MAX) return 0;
    return ++w->mote_sequence;
}
uint64_t battle_plant_mote_ensure_identity(Game *w, Plant *p) {
    if (!w || !p || !p->used) return 0;
    if (!p->mote_identity) p->mote_identity = mote_next_id(w);
    return p->mote_identity;
}

/* v291：两种 mote 主人（小猫向日葵 / 阳光魅惑菇）共用一套生成与推进，
 * 这里只抽一个「是不是 mote 生产者」的判断，供生成、清扫、推进三处复用。 */
int battle_plant_mote_owner_name(const char *name) {
    return name && (!strcmp(name, "PlantCatFlower") ||
                    !strcmp(name, "PlantHypnoShroomSun"));
}

int battle_plant_mote_count(Game *w, int r, int c) {
    int n = 0;
    for (int i = 0; i < BULLET_COUNT; ++i) {
        const Bullet *b = &w->bullets[i];
        if (!b->used || !b->mote) continue;
        if (b->mote_row == r && b->mote_col == c) n++;
    }
    return n;
}

/* Search around the producer before sending an unclaimed Mote to a fog cell. */
static void mote_offer_to_solar_plant(Game *w, int idx, int r, int c) {
    Plant *nearest = NULL;
    float x = cell_cx(c), y = cell_cy(r);
    float reach = S(CELL_W) * SUNPEA_MOTE_REACH_CELLS;
    float best = reach * reach;
    for (int rr = 0; rr < w->rows; ++rr) {
        for (int cc = 0; cc < w->cols; ++cc) {
            float dx = cell_cx(cc) - x, dy = cell_cy(rr) - y;
            float distance = dx * dx + dy * dy;
            if (distance > best || (nearest && distance == best)) continue;
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                Plant *p = &w->plants[rr][cc][sl];
                if (!p->used || !p->asleep || p->hypno_sleep || p->sunwake_t > 0.0f ||
                    !plant_is_solar_sleeper(pdef(p->type)->saveName)) continue;
                nearest = p;
                best = distance;
                break;
            }
        }
    }
    if (nearest && battle_plant_mote_begin_wake(w, nearest, nearest->row, nearest->col, idx)) {
        Bullet *b = &w->bullets[idx];
        b->x = b->mote_ox = x;
        b->y = b->mote_oy = y;
    }
}

/* 通用 mote 生成：ptype 决定图元（小猫向日葵用小阳光 / 阳光魅惑菇用小阳光孢子），
 * wander_r 决定悬停游走的半径。其余字段（mote 标记 / 归属 / 时序）两种完全一致。 */
void battle_plant_mote_spawn(Game *w, const BattlePlantEffects *effects, Plant *p,
                             int r, int c, int ptype, float wander_r) {
    int slot = -1;
    for (int i = 0; i < BULLET_COUNT; ++i) if (!w->bullets[i].used) { slot = i; break; }
    if (slot < 0) return;
    uint64_t owner_id = battle_plant_mote_ensure_identity(w, p);
    if (!owner_id) return;
    uint64_t bullet_id = mote_next_id(w);
    if (!bullet_id) return;
    Bullet *b = &w->bullets[slot];
    memset(b, 0, sizeof(*b));
    b->used = 1;
    b->mote = 1;
    b->camp = BULLET_CAMP_PLANT;
    b->row = r;
    b->ptype = ptype;
    b->dmg = CAT_MOTE_DMG;
    b->mote_row = r;
    b->mote_col = c;
    b->mote_owner_slot = p->slot;
    b->mote_owner_identity = owner_id;
    b->mote_identity = bullet_id;
    b->mote_t = effects->rndf(0.0f, 6.28f);
    b->mote_wait = effects->rndf(1.2f, 2.6f);

    /* 锚点：优先挑附近雾最浓的格子（±4 列 / ±1 行），照亮那里；
     * 没有雾就停在植物身边。 */
    float ax = cell_cx(c) + effects->rndf(-wander_r, wander_r);
    float ay = cell_cy(r) + effects->rndf(-12.0f, 8.0f);
    if (w->fog_on) {
        float best = 30.0f;
        int bc = -1, br = -1;
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -4; dc <= 4; ++dc) {
                int cc2 = c + dc, rr2 = r + dr;
                if (cc2 < 0 || cc2 >= COLS || rr2 < 0 || rr2 >= ROWS) continue;
                if (rr2 >= FOG_GRID_Y || cc2 >= FOG_GRID_X) continue;
                float v = w->fog_cel[cc2][rr2];
                if (v > best) { best = v; bc = cc2; br = rr2; }
            }
        }
        if (bc >= 0) {
            ax = cell_cx(bc) + effects->rndf(-14.0f, 14.0f);
            ay = cell_cy(br) + effects->rndf(-10.0f, 10.0f);
        }
    }
    b->mote_ax = ax;
    b->mote_ay = ay;
    b->x = ax;
    b->y = ay;
    mote_offer_to_solar_plant(w, slot, r, c);
}

/* Claim lookup: at most one plant slot, never scan the entire board.
 * The caller's Bullet and Plant generations must both agree. */
static Plant *mote_claimant(Game *w, const Bullet *b) {
    if (!w || !b || !b->mote_claim_identity) return NULL;
    int r = b->mote_claim_row, c = b->mote_claim_col, sl = b->mote_claim_slot;
    if (r < 0 || r >= w->rows || c < 0 || c >= COLS ||
        sl < 0 || sl >= TD_SLOT_COUNT) return NULL;
    return &w->plants[r][c][sl];
}
int battle_plant_mote_claimed(Game *w, int idx) {
    if (!w || idx < 0 || idx >= BULLET_COUNT) return 0;
    Bullet *b = &w->bullets[idx];
    if (!b->used || !b->mote || !b->mote_identity || !b->mote_claim_identity)
        return 0;
    Plant *p = mote_claimant(w, b);
    if (p && p->used && p->mote_identity == b->mote_claim_identity &&
        p->sunwake_t > 0.0f && p->sunwake_mote == idx + 1 &&
        p->sunwake_mote_generation == b->mote_identity)
        return 1;
    b->mote_claim_identity = 0; /* canceled, dead or replaced claimant */
    return 0;
}
Bullet *battle_plant_mote_resolve_claim(Game *w, const Plant *p) {
    if (!w || !p || !p->used || !p->mote_identity ||
        !p->sunwake_mote_generation || p->sunwake_mote <= 0 ||
        p->sunwake_mote > BULLET_COUNT) return NULL;
    Bullet *b = &w->bullets[p->sunwake_mote - 1];
    if (!b->used || !b->mote || b->mote_identity != p->sunwake_mote_generation ||
        b->mote_claim_identity != p->mote_identity) return NULL;
    int r = b->mote_claim_row, c = b->mote_claim_col, sl = b->mote_claim_slot;
    if (r < 0 || r >= w->rows || c < 0 || c >= COLS ||
        sl < 0 || sl >= TD_SLOT_COUNT || &w->plants[r][c][sl] != p)
        return NULL;
    return b;
}
void battle_plant_mote_release_claim(Game *w, Plant *p) {
    if (!p) return;
    Bullet *b = battle_plant_mote_resolve_claim(w, p);
    if (b) b->mote_claim_identity = 0; /* do not free Mote */
    p->sunwake_mote = 0;
    p->sunwake_mote_generation = 0;
}
int battle_plant_mote_claim(Game *w, Plant *p, int r, int c, int idx) {
    if (!w || !p || !p->used || idx < 0 || idx >= BULLET_COUNT ||
        r < 0 || r >= w->rows || c < 0 || c >= COLS ||
        p->slot < 0 || p->slot >= TD_SLOT_COUNT ||
        &w->plants[r][c][p->slot] != p) return 0;
    Bullet *b = &w->bullets[idx];
    if (!b->used || !b->mote || !b->mote_identity ||
        battle_plant_mote_claimed(w, idx)) return 0;
    uint64_t id = battle_plant_mote_ensure_identity(w, p);
    if (!id) return 0;
    battle_plant_mote_release_claim(w, p);
    b->mote_claim_row = r; b->mote_claim_col = c;
    b->mote_claim_slot = p->slot;
    b->mote_claim_identity = id;
    p->sunwake_mote = idx + 1;
    p->sunwake_mote_generation = b->mote_identity;
    return 1;
}

int battle_plant_mote_begin_wake(Game *w, Plant *p, int r, int c, int idx) {
    if (!battle_plant_mote_claim(w, p, r, c, idx)) return 0;
    Bullet *m = &w->bullets[idx];
    m->mote_ox = m->x;
    m->mote_oy = m->y;
    p->sunwake_t = SUNPEA_WAKE_DELAY;
    return 1;
}

/* v208：小阳光（mote）的归属存活校验。
 * battle_plant_mote_update 只有在「主人还活着」时才会被调到，所以主人被铲掉 /
 * 被啃死之后，那几颗停在草里的小阳光会永远定在原处 —— 它们被弹道模块
 * 整颗跳过（b->mote -> continue），既没有寿命也没人回收。
 * 每颗只验证 owner 槽位和代际身份；新主人不能继承旧 Mote。 */
void battle_plant_motes_sweep(Game *w) {
    if (!w) return;
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &w->bullets[i];
        if (!b->used || !b->mote) continue;
        /* v297：正在飞去唤醒骄阳植物的这一颗，已经离开花身边了。
         * 途中就算主人（小猫向日葵 / 阳光魅惑菇）被铲掉，也让它把这一程
         * 飞完；认领者若也消失了，battle_plant_mote_claimed 下一帧自然变 0，
         * 回到下面的常规回收，不会留下悬空弹。 */
        if (battle_plant_mote_claimed(w, i)) continue;
        int r = b->mote_row, c = b->mote_col, sl = b->mote_owner_slot;
        if (r < 0 || r >= w->rows || c < 0 || c >= COLS ||
            sl < 0 || sl >= TD_SLOT_COUNT) { b->used = 0; continue; }
        const Plant *o = &w->plants[r][c][sl];
        if (!o->used || !b->mote_owner_identity ||
            o->mote_identity != b->mote_owner_identity ||
            o->type < 1 || o->type > TD_PLANT_COUNT ||
            !pdef(o->type)->saveName ||
            !battle_plant_mote_owner_name(pdef(o->type)->saveName))
            b->used = 0;
    }
}

/* v296：某枚阳光是否正被骄阳豌豆射手锁定吸收（sunpea_wake_tick ③）。
 * 不能用 Sun.auto_collect_timer<0 来判 —— 商店没买「自动收集阳光」时
 * 全场阳光（天空的、向日葵产的、僵尸掉的）生成即 -1，用它会把所有来源
 * 一起漏掉，这株植物就完全不工作了。这里按锁定者手里的下标精确排除。 */
int battle_plant_mote_sun_claimed(Game *w, int idx) {
    for (int rr = 0; rr < w->rows; ++rr)
        for (int cc = 0; cc < COLS; ++cc)
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                const Plant *p = &w->plants[rr][cc][sl];
                if (p->used && p->sunwake_t > 0.0f && p->sunwake_sun == idx + 1)
                    return 1;
            }
    return 0;
}

