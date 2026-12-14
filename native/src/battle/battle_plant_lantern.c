/* 缠绕灯草 / 电磁路灯花（v302）：
 * 光环周期、死亡派生拖拽、双向电流关系与 pulse 去重由同一 TU 持有。
 * 原调度次序：冰霜光环 -> 缠绕灯草 -> 电磁路灯花 -> SunPad。
 * 全局 s_em_pulse_token 不在 battle_start 时新增 reset，避免旧行为偏移。
 * 不在此模块中运行整个植物/僵尸更新循环。
 */
#include "battle_plant_lantern.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_map.h"
#include "plant_behavior.h"
#include "audio_sfx.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ==================== v302：缠绕灯草 / 电磁路灯花 ====================
 *
 * 这两株的玩法都在 C# 脚本的 BatchUpdate 里，数据表只抓得到「近战位」，
 * 所以和 6 号路灯花一样按名接管、在组件层实现：
 *
 *   缠绕灯草 TowerDefensePlantPlanternTanglekelp.cs
 *     · attackComponent  (1,0)  本行 3 列近战 —— 数据表已覆盖，跑原路径；
 *     · attackComponent2 (1,1)  每 attackInterval(1.5s) 以自身为心炸 3x3
 *       （图鉴「真伤光环」），伤害走 eventList；
 *     · DestroySet() 亡语：把 attackComponent 目标列表里的僵尸
 *       「水里拖下水淹死 / 陆地 Hitrack 推到行尾 + 眩晕」。
 *
 *   电磁路灯花 TowerDefensePlantEMPlantern.cs
 *     · 3x3 光环每帧给电磁目标挂 EMSpeedDown（0.35s 刷新，×0.5 速度）；
 *     · 光环每 3 秒结算一次（普通 80 / 电磁目标 160）；
 *     · 右、下两个方向找最近的一株同类成对放电：每 3 秒一发，电流持续
 *       1.6667 秒，沿线段命中的僵尸各吃一次 200（电磁 400），
 *       20% / 40% 概率附 1 秒 EMP（完全麻痹），BOSS 免疫。
 */

/* ---- 缠绕灯草：3x3 真伤光环 ---- */
#define TLKELP_AURA_SEC   1.5f   /* = 数据表 meleeInterval（attackInterval） */
/* eventList 的内容没落到可读资源里（pck 未展开）。按 EventHurt 默认 20
 * 落地 —— 与 6 号路灯花 v141 那条「20 是 EventHurt.num 默认」同源。
 * 「真伤」= 跳过护甲直接打本体，所以走 damage_zombie_body。 */
/* v324（用户 2026-11-22）：「缠绕灯草攻击伤害有点高了，削弱成 1/3」。
 * 这株一轮 1.5 秒有两条伤害通道，原来两条都读到同一档 20：
 *   ① 3x3 真伤光环（本文件）                             20 -> 6.6667
 *   ② 本行近战 AttackComponent（TD_PLANTS 的 meleeDamage，
 *      原值 0 = 默认 20）                                 20 -> 6.6667（int 结算为 6）
 * 两条都按 1/3 下调，单轮合计 40 -> 约 12.7，比例与用户口径一致；
 * 只砍一条会变成 2/3，不符。 */
#define TLKELP_AURA_DMG  6.6667f

void battle_plant_lantern_tangle_update(Game *world, const BattlePlantEffects *effects,
                                       Plant *p, int r, int c,
                                       const TowerDefensePlantRow *d, float dt) {
    if (strcmp(d->saveName, "PlantPlanternTanglekelp") != 0) return;
    p->aura_timer -= dt;
    if (p->aura_timer > 0.0f) return;
    /* 用 += 而不是 =0：dt 偶尔会大过一整轮（读档/断点恢复），
     * 直接归零会悄悄吞掉一轮伤害。 */
    p->aura_timer += TLKELP_AURA_SEC;
    if (p->aura_timer <= 0.0f) p->aura_timer = TLKELP_AURA_SEC;
    float px = terrain_cell_cx(r, c);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &world->zombies[i];
        if (!z->used || z->hypno || z->dying) continue;
        if (z->air) continue;                       /* 光环贴地，不碰空中单位 */
        if (zombie_blown_hidden(z) || zombie_underground_hidden(z)) continue;
        if (abs(z->row - r) > 1) continue;           /* 行 ±1 */
        if (fabsf(z->x - px) > S(CELL_W * 1.5f)) continue;  /* 列 ±1（半宽 1.5 格） */
        effects->damage_zombie_body(z, TLKELP_AURA_DMG);
    }
}

/* ---- 缠绕灯草：亡语「致命拖拽」--------------------------------------
 * 原作 DestroySet()：
 *   targets = attackComponent.GetTargetList()   // (1,0) = 本行左右各一格
 *   水里：canDragIntoWater && !硬控免疫 && !BOSS -> DragTargetIntoWaterOnDestroy
 *         抓取动画 0.6s 后 Hurt(100000, dragHurt) 直接淹死
 *   陆地：!硬控免疫 -> Hitrack()
 *         ySpeed=-200 + 2s Tween 把 x 推到 groundRight-60，再挂 3s 眩晕
 *         车类（ZOMBIE_PHYSIQUE.CAR）不吃眩晕
 * 移植版：水里那一刻按「秒杀 + 水花」结算（抓取动画不单独做，本体此时已经
 * 在播死亡消失）；陆地用现成的击退通道 push_v/push_t —— 原作是 Tween 到
 * 行尾、移植版是匀速，落点一致。眩晕走 z->dizziness_t（会整帧冻结动作）。 */
#define TLKELP_DEATH_PUSH_SEC   2.0f
#define TLKELP_DEATH_DIZZY_SEC  3.0f
#define TLKELP_DEATH_KNOCK_PAD 60.0f   /* 原作 groundRight - 60 */

void battle_plant_lantern_tangle_death(Game *world, const BattlePlantEffects *effects,
                                      const TowerDefenseLevelConfig *level,
                                      Plant *p, int r, int c) {
    Game *w = world;
    int in_water = level && battle_map_cell_is_water(level, r, c);
    float px = terrain_cell_cx(r, c);
    /* 落点：整块草坪最右缘再往里 60 世界单位（原作 groundRight-60）。 */
    float right_x = terrain_cell_cx(r, COLS - 1) + S(CELL_W * 0.5f) - S(TLKELP_DEATH_KNOCK_PAD);
    int hits = 0;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &w->zombies[i];
        if (!z->used || z->dying) continue;
        if (z->air) continue;
        if (zombie_blown_hidden(z) || zombie_underground_hidden(z)) continue;
        if (z->row != r) continue;
        if (fabsf(z->x - px) > S(CELL_W * 1.5f)) continue;   /* (1,0)：左右各一格 */
        if (zdef(z)->physique == TD_ZP_BOSS) continue;         /* 原作 BOSS 拽不动 */
        if (in_water) {
            /* 拖下水：直接淹死（原作 Hurt(100000)），落一格水花。 */
            effects->damage_zombie(z, 100000.0f);
            for (int vi = 0; vi < IMPACT_POOL_MAX; ++vi) if (!w->impacts[vi].kind) {
                w->impacts[vi] = (ImpactVisual){z->x, cell_cy(r) + S(terrain_surface_dy_x(w, r, z->x)),
                                                0.0f, IMPACT_SPLASH, 0.0f, 0};
                break;
            }
        } else {
            if (z->push_t <= 0.0f && right_x > z->x) {
                z->push_v = (right_x - z->x) / TLKELP_DEATH_PUSH_SEC;
                z->push_t = TLKELP_DEATH_PUSH_SEC;
            }
            if (!td_zombie_is_vehicle(zdef(z)) && z->dizziness_t < TLKELP_DEATH_DIZZY_SEC)
                z->dizziness_t = TLKELP_DEATH_DIZZY_SEC;
        }
        hits++;
    }
    if (hits) audio_sfx_play(in_water ? "Gulp" : "Spike");
    (void)p;
}

/* ---- 电磁路灯花 ---- */
#define EMP_AURA_SEC        3.0f
/* v303：维护者把两档伤害都压到 40（原作 80 / 电磁 160）。
 * 电磁目标与非电磁目标现在同伤，电磁判定只剩「减速只对电磁目标生效」
 * 这一处语义 —— 减速那套（EMSpeedDown）本来就是只打 MACHINE 的。 */
#define EMP_AURA_DMG       40.0f   /* 普通目标 */
#define EMP_AURA_DMG_EM     40.0f   /* 电磁目标（MACHINE / 带金属护甲） */
#define EMP_PULSE_SEC       3.0f   /* 成对放电间隔 */
#define EMP_BEAM_SEC        1.6666667f  /* 电流持续（原作 CurrentDuration） */
#define EMP_BEAM_DMG       40.0f   /* v303：原作 200 */
#define EMP_BEAM_DMG_EM    40.0f   /* v303：原作 400 */
#define EMP_SLOW_SEC        0.35f  /* EMSpeedDown.time，每帧刷新 */
#define EMP_STUN_SEC        1.0f   /* EMP.time，timeScale *= 0 */
#define EMP_STUN_CHANCE     0.20f
#define EMP_STUN_CHANCE_EM  0.40f
#define EMP_PAIR_RIGHT      0
#define EMP_PAIR_DOWN       1

/* 全局递增的「一发电流」编号。0 保留给「从没被电流打到」，
 * 每次自增后跳过 0，避免回绕时把没打过当成打过。 */
static unsigned s_em_pulse_token = 0;

/* The saved em_pulse is the most recent hit, not a set: crossing A and B
 * used to overwrite each other every tick. Keep one bit per emitter/direction
 * for each live slot, outside the checkpoint ABI. No pointers or allocations.
 * A new pulse clears only its bit, in the existing zombie loop. */
enum { EM_CHANNELS = GRID_MAX_ROWS * GRID_MAX_COLS * 2 };
typedef struct {
    uint64_t generation;
    unsigned restored;
    uint32_t bits[(EM_CHANNELS + 31) / 32];
} EmHits;
static EmHits em_hits[ZOMBIE_COUNT];
static unsigned em_channel_token[EM_CHANNELS];
static int em_initialized;

void battle_lantern_reset_hits(void) {
    em_initialized = 0;
}

static void em_begin_if_needed(const Game *w) {
    if (em_initialized) return;
    memset(em_hits,0,sizeof(em_hits));
    memset(em_channel_token,0,sizeof(em_channel_token));
    /* A survival checkpoint can be restored after battle_start. Do not
     * reissue a pulse ID already recorded in the restored world. */
    for (int i=0; i<ZOMBIE_COUNT; ++i) {
        const Zombie *z=&w->zombies[i];
        if (!z->used) continue;
        em_hits[i].generation = z->generation;
        em_hits[i].restored = z->em_pulse;
        if (z->em_pulse > s_em_pulse_token) s_em_pulse_token = z->em_pulse;
    }
    for (int r=0; r<w->rows; ++r) for (int c=0; c<COLS; ++c)
        for (int sl=0; sl<TD_SLOT_COUNT; ++sl) {
            const Plant *p=&w->plants[r][c][sl];
            if (!p->used) continue;
            for (int dir=0;dir<2;++dir)
                if (p->em_token[dir]>s_em_pulse_token) s_em_pulse_token=p->em_token[dir];
        }
    em_initialized = 1;
}

/* 原作 IsElectromagneticTarget()：
 *   physiqueTypeFlags & MACHINE(0x800)，或身上任一件金属护甲
 *   （头 / 盾 / 盔 / 本体，IsMetallic()）。
 * 移植版僵尸侧只有静态的 `metal` 位（磁力可吸铁器）与运行期 armor_hp，
 * 所以两条合成：定义里是铁器 + 铁器还没被打掉；外加手持盾（铁门/梯子）。 */
static int em_is_em_target(const Zombie *z) {
    const TowerDefenseZombieDef *zd = zdef(z);
    if (!zd) return 0;
    if (zd->metal && z->armor_hp > 0.0f) return 1;
    if (z->shield_hp > 0.0f) return 1;
    return 0;
}

static int em_aura_hit_ok(const Zombie *z, int r, float center_x) {
    if (!z->used || z->hypno || z->dying) return 0;
    if (z->air) return 0;
    if (zombie_blown_hidden(z) || zombie_underground_hidden(z)) return 0;
    if (abs(z->row - r) > 1) return 0;
    if (fabsf(z->x - center_x) > S(CELL_W * 1.5f)) return 0;
    return 1;
}

/* 沿一组固定步长找最近的同类（原作 FindNearestPartner：逐格扫到地图边界，
 * 中间隔着空格也认）。 */
static Plant *em_find_partner(Game *w, int r, int c, int dr, int dc) {
    int rr = r + dr, cc = c + dc;
    while (rr >= 0 && rr < w->rows && cc >= 0 && cc < COLS) {
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            Plant *q = &w->plants[rr][cc][sl];
            if (!q->used) continue;
            if (strcmp(pb_save_name(q->type), "PlantEMPlantern") != 0) continue;
            return q;
        }
        rr += dr; cc += dc;
    }
    return NULL;
}

/* Keep the original cell-centred visual offset (distinct from the muzzle). */
static float em_node_y(const Game *w, int r, int c) {
    return cell_cy(r) + S(terrain_surface_dy_cell(w, r, c));
}

/* 电流线段的表现层（kind 42）：只在放电那一帧生成一次，life = 电流时长，
 * 渲染层按 age 做闪烁/淡出。 */
static void em_spawn_beam(Game *w, int r, int c, int pr, int pc) {
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
        if (w->impacts[i].kind) continue;
        ImpactVisual v = {0};
        v.x  = terrain_cell_cx(r, c);
        v.y  = em_node_y(w, r, c);
        v.x2 = terrain_cell_cx(pr, pc);
        v.y2 = em_node_y(w, pr, pc);
        v.kind = IMPACT_EMP_CURRENT;
        v.life = EMP_BEAM_SEC;
        w->impacts[i] = v;
        return;
    }
}

/* ---- v325：光环放电的表现层（纯程序化，零素材依赖）------------------
 * 用户 2026-11-26：「看不出他光环是怎么攻击的，就是他光环缺少一个攻击的
 * 视觉效果」。原来 ② 那一段只有 damage_zombie，一帧内结算完什么都没有：
 * 原作里至少还有 PointLight2D 在闪，移植版连点光源都没接，所以整株在放
 * 光环时是完全静默的。
 *
 * 补两层，都用 IMPACT_EMP_AURA 一个 kind：
 *   · 环   以自身为心的椭圆 —— 半径按判定走（水平 ±1.5 格 / 垂直 ±1.5 行），
 *          从 45% 涨到 100%，也就是「电场的边界正好推到能打到的边缘」；
 *   · 电弧 从植物躯干打向「每个方向最远能电到的那只」（v326 改，八方
 *          向封顶）。复用成对放电的 kind 42，任意方向由渲染侧补斜向分支。
 * 八方向封顶：光环一次可能同时打十几只，逐只画会把 IMPACT_POOL_MAX(64)
 * 吃掉一大半，反而挤掉命中/爆炸特效。
 *
 * 为什么不用 draw_line：PC 垫片 pc/vita2d.h 只有 rectangle / fill_circle /
 * texture 三类，没有 draw_line（真机 SDK 有，但 PC 端会编译不过）。
 * 网格化的「点阵」在像素风里本来也更像电弧，顺便规避了这个差异。 */
#define EMP_AURA_RING_LIFE  0.32f
#define EMP_AURA_ARC_LIFE   0.26f
/* v326（用户 2026-11-26）：电弧改「八方向、每方向只打最远那只」。
 * 原来「每只僵尸一条」会把 3×3 里十几只全画出来，又乱又吃池位；
 * 光环本来就是 AoE、伤害逐只结算，一条弧贯穿整列反而更清楚。 */
#define EMP_AURA_ARC_DIRS   8

static void em_spawn_aura_ring(Game *w, int r, int c) {
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
        if (w->impacts[i].kind) continue;
        ImpactVisual v = {0};
        v.x = terrain_cell_cx(r, c);
        v.y = em_node_y(w, r, c);
        v.kind = IMPACT_EMP_AURA;
        v.life = EMP_AURA_RING_LIFE;
        v.dir = 0;
        w->impacts[i] = v;
        return;
    }
}

static void em_spawn_aura_arc(Game *w, int r, int c, float tx, float ty) {
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
        if (w->impacts[i].kind) continue;
        ImpactVisual v = {0};
        v.x = terrain_cell_cx(r, c);
        v.y = terrain_cell_shot_y(w, r, c); /* 从躯干出电弧，而不是格心 */
        v.x2 = tx;
        v.y2 = ty;
        /* v326：复用成对放电的 kind 42（同一套六段锯齿 / 辉光 / 电极），
         * 只把时长压到 EMP_AURA_ARC_LIFE —— 光环是瞬发结算，不该留 1.67 秒。 */
        v.kind = IMPACT_EMP_CURRENT;
        v.life = EMP_AURA_ARC_LIFE;
        w->impacts[i] = v;
        return;
    }
}

/* 线段命中：水平电流 = 同一行 + x 落在两端之间；垂直电流 = 同一列的中心带
 * + 行号落在两端之间。原作是 SegmentIntersectsRect(僵尸命中框)，这里用
 * 僵尸中心 + 半格余量近似（僵尸宽约 24px）。 */
static void em_beam_apply(Game *world, const BattlePlantEffects *effects,
                          Plant *p, int r, int c,
                          int pr, int pc, int dir) {
    Game *w = world;
    if ((unsigned)r>=GRID_MAX_ROWS || (unsigned)c>=GRID_MAX_COLS || (unsigned)dir>=2) return;
    unsigned tok = p->em_token[dir];
    if (!tok) return;
    em_begin_if_needed(w);
    const int channel = 2*(r*GRID_MAX_COLS+c)+dir;
    const int word = channel/32;
    const uint32_t bit = UINT32_C(1) << (channel%32);
    const int fresh = em_channel_token[channel] != tok;
    em_channel_token[channel] = tok;
    float x1 = terrain_cell_cx(r, c), x2 = terrain_cell_cx(pr, pc);
    float lo = x1 < x2 ? x1 : x2;
    float hi = x1 > x2 ? x1 : x2;
    int r_lo = r < pr ? r : pr, r_hi = r > pr ? r : pr;
    int horizontal = (r == pr);
    /* A column can connect an elevated cell to a flat one. The visible beam
     * then runs diagonally, not through x1 for every row. Interpolate once
     * per logical row. Preserve the original half-cell and contact margins. */
    float beam_x[GRID_MAX_ROWS];
    if (!horizontal) {
        if (r_lo < 0 || r_hi >= GRID_MAX_ROWS) return;
        const float y1 = em_node_y(w, r, c), y2 = em_node_y(w, pr, pc);
        for (int row = r_lo; row <= r_hi; ++row) {
            float k = y1 != y2 ? (em_node_y(w, row, c) - y1) / (y2 - y1) : 0.0f;
            beam_x[row] = x1 + (x2 - x1) * k;
        }
    }
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        EmHits *seen = &em_hits[i];
        if (fresh) seen->bits[word] &= ~bit;
        Zombie *z = &w->zombies[i];
        if (!z->used || z->hypno || z->dying) continue;
        if (z->air) continue;
        if (zombie_blown_hidden(z) || zombie_underground_hidden(z)) continue;
        if (horizontal) {
            if (z->row != r) continue;
            if (z->x < lo - S(24.0f) || z->x > hi + S(24.0f)) continue;
        } else {
            if (z->row < r_lo || z->row > r_hi) continue;
            if (fabsf(z->x - beam_x[z->row]) > S(CELL_W * 0.5f) + S(24.0f)) continue;
        }
        if (seen->generation != z->generation || !z->em_pulse) {
            memset(seen->bits,0,sizeof(seen->bits));
            seen->generation=z->generation;
            seen->restored=0;
        }
        if (seen->bits[word] & bit) continue;
        seen->bits[word] |= bit;
        if (z->em_pulse == tok || seen->restored == tok) continue;
        z->em_pulse = tok;
        int em = em_is_em_target(z);
        effects->damage_zombie(z, em ? EMP_BEAM_DMG_EM : EMP_BEAM_DMG);
        if (z->generation != seen->generation) continue;
        /* 麻痹：BOSS 免疫；原作 20% / 电磁目标 40%，命中即刷新 1 秒。 */
        if (z->used && !z->dying && zdef(z)->physique != TD_ZP_BOSS &&
            !zombie_buff_immune(z, TD_BUF_DIZZINESS)) {
            float chance = em ? EMP_STUN_CHANCE_EM : EMP_STUN_CHANCE;
            if (effects->rndf(0.0f, 1.0f) < chance) z->dizziness_t = EMP_STUN_SEC;
        }
    }
}

void battle_plant_lantern_em_update(Game *world, const BattlePlantEffects *effects,
                                    Plant *p, int r, int c,
                                    const TowerDefensePlantRow *d, float dt) {
    if (strcmp(d->saveName, "PlantEMPlantern") != 0) return;
    Game *w = world;
    em_begin_if_needed(w);
    const float ox = terrain_cell_cx(r, c);

    /* ---- ① 光环减速：每帧刷新 0.35s（原作 ApplyAuraSlow）----
     * 只在「没有更强的冰减速 / 冻结」时上，且不缩短已有的长减速：
     * 移植版 z->slow 与 EMSpeedDown 都是 ×0.5，取 max 即可等价。 */
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &w->zombies[i];
        if (!em_aura_hit_ok(z, r, ox)) continue;
        if (!em_is_em_target(z)) continue;            /* 只对电磁目标生效 */
        if (zdef(z)->physique == TD_ZP_BOSS) continue;
        if (z->freeze > 0.0f) continue;
        if (z->slow < EMP_SLOW_SEC) z->slow = EMP_SLOW_SEC;
    }

    /* ---- ② 光环伤害：每 3 秒一次，3x3 ---- */
    p->aura_timer -= dt;
    if (p->aura_timer <= 0.0f) {
        p->aura_timer += EMP_AURA_SEC;
        if (p->aura_timer <= 0.0f) p->aura_timer = EMP_AURA_SEC;
        /* v325：先摆电场环。 */
        em_spawn_aura_ring(w, r, c);
        /* v326：八方向各取「最远能电到的那只」，弧线自然会穿过同方向的
         * 其余僵尸。方向按 45° 分扇区（屏幕坐标 0 = 右、顺时针增大），
         * 同扇区内只记距离最大的落点。 */
        float arc_d[EMP_AURA_ARC_DIRS], arc_x[EMP_AURA_ARC_DIRS], arc_y[EMP_AURA_ARC_DIRS];
        for (int k = 0; k < EMP_AURA_ARC_DIRS; ++k) arc_d[k] = -1.0f;
        float oy = terrain_cell_shot_y(w, r, c);
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &w->zombies[i];
            if (!em_aura_hit_ok(z, r, ox)) continue;
            float zx = z->x, zy = terrain_shot_y_x(w, z->row, z->x);
            effects->damage_zombie(z, em_is_em_target(z) ? EMP_AURA_DMG_EM : EMP_AURA_DMG);
            float ddx = zx - ox, ddy = zy - oy;
            float dist = sqrtf(ddx * ddx + ddy * ddy);
            int sec = (int)floorf(atan2f(ddy, ddx) / (6.2831853f / EMP_AURA_ARC_DIRS) + 0.5f);
            sec %= EMP_AURA_ARC_DIRS;
            if (sec < 0) sec += EMP_AURA_ARC_DIRS;
            if (dist > arc_d[sec]) { arc_d[sec] = dist; arc_x[sec] = zx; arc_y[sec] = zy; }
        }
        for (int k = 0; k < EMP_AURA_ARC_DIRS; ++k)
            if (arc_d[k] >= 0.0f) em_spawn_aura_arc(w, r, c, arc_x[k], arc_y[k]);
    }

    /* ---- ③ 成对放电：右、下两个方向各一条独立关系 ---- */
    for (int dir = 0; dir < 2; ++dir) {
        int dr = dir == EMP_PAIR_DOWN ? 1 : 0;
        int dc = dir == EMP_PAIR_RIGHT ? 1 : 0;
        Plant *q = em_find_partner(w, r, c, dr, dc);
        if (!q) {
            /* 同伴没了：本轮清零，下次接上时立刻放一发（原作新建 PairState
             * 的 NextPulse 初值就是 0）。 */
            p->em_next[dir] = 0.0f;
            p->em_active[dir] = 0.0f;
            continue;
        }
        if (p->em_active[dir] > 0.0f) {
            em_beam_apply(world, effects, p, r, c, q->row, q->col, dir);
            p->em_active[dir] -= dt;
            if (p->em_active[dir] < 0.0f) p->em_active[dir] = 0.0f;
        }
        p->em_next[dir] -= dt;
        if (p->em_next[dir] > 0.0f) continue;
        p->em_next[dir] += EMP_PULSE_SEC;
        if (p->em_next[dir] <= 0.0f) p->em_next[dir] = EMP_PULSE_SEC;
        p->em_active[dir] = EMP_BEAM_SEC;
        if (++s_em_pulse_token == 0) ++s_em_pulse_token;
        p->em_token[dir] = s_em_pulse_token;
        em_spawn_beam(w, r, c, q->row, q->col);
        audio_sfx_play("Spike");
        /* 两端都「开火」一下（原作两边各播 anim_shooting）。这株没有烘焙
         * 开火动作页，plant_visual_prepare 会退化成待机，故不调用。 */
    }
}

