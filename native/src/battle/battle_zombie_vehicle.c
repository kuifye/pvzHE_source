/* T24: car contact, ice and shared body footprints were previously in
 * battle_zombies.c. No phase/order/threshold changes are intended here. */
#include <math.h>
#include <string.h>
#include "battle_zombie_vehicle.h"
#include "battle_internal.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_world.h"
#include "battle_render.h"
#include "battle_plant_life.h"
#include "battle_hit_flash.h"
#include "plant_behavior.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"

/* v194b：车头取「实测包围盒前缘」，这个系数是唯一的调参旋钮。
 * 1.0 = 完全按车体最前端那一个像素；想让它晚一点碾（车头压进植物一点才碾）
 * 就往下调，0.8 ≈ 各车早/晚各让 20%。正常情况下保持 1.0 —— 维护者
 * 2026-11-12 觉得「提前了」那次，其实是核对图切帧切错（见
 * tools/check_v194_crush_visual.py 文件头），数值本身没问题。 */
#ifndef ZCRUSH_FRONT_SCALE
#define ZCRUSH_FRONT_SCALE 1.0f
#endif

/* ---- v197：冰道（原作 TowerDefenseIceCap + TowerDefenseZombieBobsledVehicleBase）
 *
 * 谁铺冰、谁吃冰、谁跑不了，全按原作那三个导出开关分：
 *   createsIce  —— Zamboni 家族（冰车 / 机枪冰车 / 寒冰菇冰车 / 投冰车）、
 *                  雪橇车巨人（含红眼）、雪人雪橇。每帧把本行冰面前缘推到车尾。
 *   requiresIce —— 雪橇小队 ZombieBobsledTeam。只在冰上跑，跑到冰面前缘就散架
 *                  （BeginBreak(IceEnded) -> ReleaseAll 放出 4 名队员）。
 *   iceBoost    —— 雪人雪橇额外吃一次「已有冰道」加速：出生时本行已经有冰，
 *                  就先按冰上速度滑到那条冰的尽头，之后永远按慢速走。
 *                  原作 _iceBoostConsumed 的语义就是「只吃一次」。
 *
 * 魅惑（hypno）的车不铺冰、也不因为没冰散架 —— 原作两处都带 `!instance.hypnoses`。
 * 返回 1 = 本帧已被消费（散架），调用方不要再让它走路。
 */
static int zombie_lays_ice(const char *nm) {
    if (!strncmp(nm, "ZombieZamboni", 13)) return 1;            /* 冰车全家（含投冰车） */
    if (!strncmp(nm, "ZombieGargantuarZamboni", 23)) return 1;  /* 雪橇车巨人 / 红眼 */
    if (!strcmp(nm, "ZombieYetiBobsledTeam")) return 1;        /* 雪人雪橇 */
    return 0;
}

int battle_zombie_vehicle_ice(const BattleZombieVehicleContext *ctx, Zombie *z, float *spd, float dt) {
    const char *nm = zdef(z)->name;
    int creates = zombie_lays_ice(nm);
    int requires = !strcmp(nm, "ZombieBobsledTeam");
    /* 「已有冰道上加速」只有雪人雪橇有：图鉴「速度：慢，在冰道上快」。
     * 冰车（Zamboni 家族）是 TowerDefenseZombie 直系，原作不套用车底座的
     * ResolveCurrentSpeed，所以它压不压冰都一样慢。 */
    int boosts = !strcmp(nm, "ZombieYetiBobsledTeam");
    if (!creates && !requires) return 0;

    /* 第一次更新时抓一次「本行已有冰的前缘」。+inf = 这一行本来没有冰。 */
    if (z->ice_state == 0) {
        z->ice_state = 2;                      /* 默认：没有加速可用 */
        z->ice_front = battle_world_ice_front(ctx->world, z->row);
        if (z->ice_front != z->ice_front) {     /* NaN 防御 */
            z->ice_front = (float)INFINITY;
        }
        if (boosts && z->ice_front < (float)INFINITY) z->ice_state = 1;
        if (requires) {
            /* 雪橇小队：出生这一行没有冰 -> 立刻散架（原作 IceEnded）。 */
            if (!battle_world_ice_row(ctx->world, z->row)) {
                z->hp = 0.0f;
                ctx->effects->start_death(z);
                return 1;
            }
        }
    }

    /* 冰上速度：requiresIce 恒冰速；iceBoost 只在跑到抓住的那条冰尽头之前有效。 */
    if (requires) {
        if (battle_world_ice_row(ctx->world, z->row)) {
            if (!z->hypno && z->ice_front < (float)INFINITY &&
                z->x <= W2SX(z->ice_front + 1.0f)) {
                /* 跑到冰面尽头：车散架，乘员由 zombie_on_death 放出。 */
                z->hp = 0.0f;
                ctx->effects->start_death(z);
                return 1;
            }
            *spd *= ICE_TRAIL_SPEED_MULT;
        } else {
            z->hp = 0.0f;
            ctx->effects->start_death(z);
            return 1;
        }
    } else if (boosts && z->ice_state == 1) {
        if (z->x > W2SX(z->ice_front + 1.0f)) {
            *spd *= ICE_TRAIL_SPEED_MULT;
        } else {
            z->ice_state = 2;                  /* 用完了，此后按慢速 */
        }
    }

    /* 铺冰：从车尾开始，往右一直到草坪右缘。投冰车要等三枚冰弹投完才起步
     * （图鉴「最多投掷 3 枚冰炸弹，之后向前行驶……并留下冰道」）。 */
    if (creates && !z->hypno &&
        !(!strcmp(nm, "ZombieZambonipult") && z->fire_ammo > 0)) {
        float hz = zombie_sprite_world_h(z->type);
        if (hz <= 0.0f) hz = 140.0f;
        float body_h = S(hz);
        float bw = 0.0f, bdx = 0.0f;
        float back = body_h * 0.28f;           /* 量不到包围盒时的兜底（约半个车身） */
        if (zombie_sprite_body_box(z->type, body_h, &bw, &bdx)) {
            back = bw * 0.5f + bdx;            /* 锚点 -> 车尾 */
            if (back < 0.0f) back = 0.0f;
        }
        float rear_world = (z->x + back) / WORLD_SCALE + CAM_X;
        battle_world_ice_extend(ctx->world, z->row, rear_world);
    }
    (void)dt;
    return 0;
}


/* ---- v279：碾压载具（冰车 / 雪橇车巨人 / 雪人雪橇 / 床车…）的爆炸命中框 ----
 *
 * 【问题】爆炸取目标一直用 zombie_grid_col(z->x) —— 那是**锚点**所在格。
 * 车类精灵的锚点在车厢中下部、车头整段探在前面（见 animation/zombie_body_box.h
 * 与 v194 的碾压判定：ZombieZamboni 车头在锚点前 89 世界单位、雪人雪橇 148）。
 * 于是「车头已经压进爆炸范围、锚点还在隔壁格」时，樱桃炸弹 / 毁灭菇 / 辣椒 /
 * 加农炮弹落点全部判不到它 —— 玩家看到的就是「明明炸到了却炸不死」。
 *
 * 【做法】按包围盒给出僵尸实际占用的格列区间 [c0,c1]：普通僵尸仍是单列
 * （与原版 gridPos 口径一致，不放大爆炸范围），只有载具按 ZBODY_W / ZBODY_DX
 * 铺开。爆炸取目标的全部路径都改走 battle_zombie_in_grid_window() /
 * battle_zombie_spans_col()，「触发框 / 伤害框 / 附带效果框」自然还是同一批目标。
 *
 * ⚠ 只给爆炸 / 灰烬用。子弹逐颗碰撞、索敌、啃食仍按锚点算 —— 那是原作口径，
 * 且各有自己的 ±26px 贴脸约定，别混进来。
 *
 * 兜底与碾压判定（zombie_update_crush）保持一致：没有精灵条的按
 * 「渲染高 × 0.7」估宽（zombie_body_box.h 表头约定的兜底），h 用同一份
 * zombie_sprite_world_h()；表里的 -1 也走这条。 */
/* v359：与整数版同源的**连续**身体框 [lo,hi]，列坐标不取整。
 * 普通僵尸仍约一格宽；载具仍按 ZBODY_W/ZBODY_DX 铺开；hypno/dig 翻转照旧。
 * 地面 / 高原换算都走 terrain_point_grid_col_f()，与整数版逐条对齐。 */
void battle_zombie_body_col_span(const Zombie *z, float *out_lo, float *out_hi) {
    if (out_lo) *out_lo = 0.0f;
    if (out_hi) *out_hi = 0.0f;
    if (!z) return;
    float hz = zombie_sprite_world_h(z->type);
    if (hz <= 0.0f) hz = 140.0f;
    float h = S(hz);
    float bw = 0.0f, bdx = 0.0f;
    if (!zombie_sprite_body_box(z->type, h, &bw, &bdx)) {
        bw = h * 0.7f;
        bdx = 0.0f;
    }
    if(z->hypno || (z->dig==2 && z->dig_reversed))bdx=-bdx;
    float front = bw * 0.5f - bdx;   /* 锚点 -> 车头（屏幕像素） */
    float back  = bw * 0.5f + bdx;   /* 锚点 -> 车尾 */
    if (front < 0.0f) front = 0.0f;
    if (back  < 0.0f) back  = 0.0f;
    /* Body edges are already screen-space points: do not subtract the
     * historical humanoid anchor offset a second time. */
    float lo = terrain_point_grid_col_f(z->row, z->x - front);
    float hi = terrain_point_grid_col_f(z->row, z->x + back);
    if (lo > hi) { float t = lo; lo = hi; hi = t; }
    if (out_lo) *out_lo = lo;
    if (out_hi) *out_hi = hi;
}

void battle_zombie_body_cols(const Zombie *z, int *out_c0, int *out_c1) {
    int base = z ? terrain_zombie_col(z->row, z->x) : 0;
    if (out_c0) *out_c0 = base;
    if (out_c1) *out_c1 = base;
    if (!z) return;
    float lo = 0.0f, hi = 0.0f;
    battle_zombie_body_col_span(z, &lo, &hi);
    if (out_c0) *out_c0 = (int)floorf(lo);
    if (out_c1) *out_c1 = (int)floorf(hi);
}

int battle_zombie_spans_col(const Zombie *z, int col) {
    int c0 = 0, c1 = 0;
    battle_zombie_body_cols(z, &c0, &c1);
    return col >= c0 && col <= c1;
}

int battle_zombie_in_grid_window(int r0, int c0, int range_rows,
                                 int range_cols, const Zombie *z) {
    if (!z) return 0;
    if (range_rows < 0) range_rows = 0;
    if (range_cols < 0) range_cols = 0;
    if (z->row < r0 - range_rows || z->row > r0 + range_rows) return 0;
    int zc0 = 0, zc1 = 0;
    battle_zombie_body_cols(z, &zc0, &zc1);
    return zc1 >= c0 - range_cols && zc0 <= c0 + range_cols;
}

void battle_zombie_vehicle_crush(const BattleZombieVehicleContext *ctx, Zombie *z, Plant **target) {
    /* ---- 冰车（Zamboni）撞地刺：同归于尽 ----
     * 原作 TowerDefenseZombieZamboni.cs:124-143（**只有冰车有这段**）：
     *   if (attackComponent.CanAttack()) {
     *     if (target is Plant && target.cell.HasSpike()) target = target.cell.GetSpike();
     *     if ((target.instance.physiqueTypeFlags & 0x10) == 0)
     *         attackComponent.SmashAttackCell(smashAttack);
     *     else {
     *         if (target.instance.spikeHurt != -1.0)
     *             target.Hurt(100000.0, ..., damageLimit: spikeHurt);
     *         Die();
     *     }
     *   }
     *
     * v90 修正两处长期错误：
     *  1) 旧实现用 td_zombie_is_crush()（physique>=HUGE）把**巨人**也塞进
     *     这条冰车专用分支，于是一走到地刺格就直接 `sp->hp=0; sp->used=0`
     *     静默删掉地刺，既不播 Smash，也不需要砸好几下 —— 这正是用户说的
     *     「地刺王应该要砸好几下」在移植版里完全不成立的根因。
     *     巨人现在由 zombie_find_plant()（coll=41 命中 mask=8）正常锁定
     *     地刺，走 zombie_smash_resolve() 的 smashHurt 多次结算。
     *  2) 旧实现无条件 `sp->hp=0`，忽略 Hurt 的 damageLimit=spikeHurt。
     *     地刺王 spikeHurt=50 / HP450 -> 要挨 9 次碾压才碎；普通地刺
     *     spikeHurt=300 且没有独立 HP，按数据表 hitpoints 一次碾碎。 */
    if (!td_zombie_is_vehicle(zdef(z))) return;

    /* ---- v194（维护者 2026-11-12）：「碾压位置太靠后了，应该他的模型位置
     * 碰到就应该能碾压到」 ------------------------------------------------
     * 旧实现用 `z->x - 24` 当车头 —— 那是普通僵尸「锚点比格子中心靠前 24px」
     * 的经验值（zombie_find_plant 里同一口径）。车类的锚点在车厢中下部，
     * 精灵前端探出去大半格甚至一整格：
     *     ZombieBed           1.85×身高 -> 车头在锚点前 106 世界单位
     *     ZombieYetiBobsled   1.84     -> 148
     *     ZombieGargantuarZamboni 1.08 -> 135
     *     ZombieZamboni       1.05     -> 89（普通僵尸只有 44）
     * 于是车头早就压过植物、植物还立着，玩家看到的就是「碾得太晚」。
     * 现在按 zombie_body_box（tools/gen_zombie_body_box.py 实测的站立帧
     * 包围盒）取真实车头，并把「车头碰到哪几格」全部纳入碾压范围。 */
    float hz = zombie_sprite_world_h(z->type);
    if (hz <= 0.0f) hz = 140.0f;                 /* 车类贴地高度的兜底值 */
    float body_h = S(hz);
    float bw = 0.0f, bdx = 0.0f;
    float front = 24.0f;                          /* 没有精灵条时退回旧口径 */
    if (zombie_sprite_body_box(z->type, body_h, &bw, &bdx)) {
        front = (bw * 0.5f - bdx) * ZCRUSH_FRONT_SCALE;   /* 锚点 -> 车头 */
    } else {
        /* 没有独立精灵条的车（ZombieBobsledTeam 这类，画的是共享 zombie_walk）：
         * 按「车类大约 0.55 倍渲染高」兜底，仍比旧的 24px 靠前得多。 */
        front = body_h * 0.55f;
    }
    if (front < 24.0f) front = 24.0f;
    float head_x = z->x - front;
    /* Use the same terrain centers that place plants. Iterate the row so a
     * shifted platform or a longer vehicle cannot truncate the front cells. */
    for (int cc = 0; cc < COLS; ++cc) {
        float center = terrain_cell_cx(z->row, cc);
        if (head_x >= center + 26.0f || z->x < center - 26.0f) continue;

        for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
            Plant *sp = &ctx->world->plants[z->row][cc][sl];
            if (!sp->used || !pb_is_spike(sp->type)) continue;
            float limit = pb_spike_hurt(sp->type);
            float dmg = (limit < 0.0f || limit == 0.0f) ? 100000.0f : limit;
            int ptype = sp->type;
            /* v170：冰车碾压也走「受击闪一下」。这条路不经过 plant_apply_damage
             * （原版是 Hurt(damageLimit=spikeHurt)，移植版为保留「地刺王要碾好几下」
             * 的语义直接扣 hp），所以单独补一次置位，否则地刺被碾时完全没有反馈。 */
            hit_flash_trigger(&sp->hit_flash_t);
            sp->hp -= dmg;
            if (sp->hp <= 0.0f) {
                /* v313：残影快照必须赶在 plant_destroy() 之前 —— 里面读的是
                 * plant_visual_pose / plant_render_state 的当前取值，used 归零
                 * 之后槽位已空，抓到的就是一张空白饼。 */
                PlantSquashSnap snap;
                battle_squash_capture(ctx->world, sp, &snap);
                /* 被碾压离场：统一入口负责护盾解绑与槽位释放。原作这条走的是
                 * target.Hurt(100000, damageLimit=spikeHurt)，死亡事件照跑，
                 * 所以 fx 照传（地刺类恰好没有亡语，行为与传 NULL 相同）。 */
                plant_destroy(ctx->world, sp, PLANT_DIE_CRUSH, ctx->effects->plants);
                battle_squash_submit(ctx->world, ptype, z->row, &snap);
            }
            z->hp = 0.0f;             /* 冰车同归于尽 */
            ctx->effects->start_death(z);
            *target = NULL;
            return;
        }

        /* 第二段（v156）：碾压这一格内的普通地面植物（即死，边走边碾）。
         * 原作 TowerDefenseZombieZamboni / GargantuarZamboni 的 WalkProcessing
         * 是「每帧在走路态里 SmashAttackCell」——车辆一直在走，植物走
         * SmashHurtApply 的 100000 + 封顶分支 = 即死（碾压），两者都播压扁演出。
         * 移植版此前把车辆送进 zombie_smash_resolve()（巨人的「停下 + 33 帧前摇
         * + 事件帧砸下」），所以观感是「碾到植物先停一下」。这里按格直接
         * 销毁植物，车辆本身不置 eating、不减速，保持走路。
         * 漂浮植物（AIR 槽 / 飞行）从车底驶过，不碾；南瓜壳等地面槽一并碾掉。
         * v194：格号从 `col` 扩到「车头碰到的所有格」（cc）。 */
        for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
            Plant *sp = &ctx->world->plants[z->row][cc][sl];
            if (!sp->used) continue;
            if (sp->floating || sl == TD_SLOT_AIR) continue;
            if (battle_plants_magnet_mine_explode(ctx->world, ctx->effects->plants,
                                                 sp, z->row, cc)) {
                if (z->dying) { *target = NULL; return; }
                continue;
            }
            /* v279（维护者 2026-11-14）：「爆炸类植物会被冰车直接碾死，这个
             * 逻辑不正确」。樱桃炸弹 / 火爆辣椒 / 毁灭菇 / 阳光炸弹这些
             * 一次性爆炸植物身上挂着 ExplodeComponent 引信，被碾掉等于把
             * 这一发爆炸整个吞了 —— 植物消失、车毫发无伤。
             * 现在跳过它们：植物留在原地、引信照走，到点自爆就能把车一起
             * 带走（车体命中框已按包围盒算，见本文件 battle_zombie_body_cols）。
             * exploding=1 是「引信已归零、正在播爆炸动画」，同样不能碾。
             * v289：pb_explode_fuse() 对土豆雷恒 0，上面这道门挡不住它 ——
             * 上膛土豆雷此前照样被 plant_destroy() 碾掉，接触引爆整发被吞，
             * 正是用户报的「冰车碾过土豆雷不炸」。现在按原版 Plant::Squish()
             * 口径补上：已上膛的免伤株（含起跳倭瓜、引爆演出中的灰烬）一律
             * 不碾，留在原地；车头压进本格时植物侧 plant_try_explosion() 会用
             * battle_zombie_body_cols() 的车体框判到它并引爆，伤害框同源，
             * 车必定吃这一发。没上膛的土豆雷（armed=0）仍照常被碾掉 ——
             * 嫩芽不会炸，「种下去要等 15 秒」的设定不变。 */
            if (pb_explode_fuse(sp->type) > 0.0f || sp->exploding) continue;
            if (ctx->plant_immune(sp)) continue;   /* v289：可攻击但免伤，不许碾掉 */
            int ptype = sp->type;
            /* v313：同上 —— 先抓「这一刻的那一帧」，再销毁。 */
            PlantSquashSnap snap;
            battle_squash_capture(ctx->world, sp, &snap);
            plant_destroy(ctx->world, sp, PLANT_DIE_CRUSH, ctx->effects->plants);
            battle_squash_submit(ctx->world, ptype, z->row, &snap);
        }
    }
}

