/* T35: Bungee exclusive state-machine and its exact plant interactions.
 * Target selection and scream still happen in the existing spawn phase. */
#include <string.h>
#include "battle_zombie_bungee.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_umbrella.h"
#include "zombie_sprite.h"

/* ---- 蹦极行为（v75，TD_ZBF_BUNGEE）----------------------------------
 * 原作把植物 die=true / Destroy(freeInstance:false) / Reparent 到
 * spriteGroup，让植物精灵挂在绳上一起升走。native 没有节点重父化，
 * 这里清空该格植物并记住 type，交给 battle_render.c 画在僵尸脚下。
 *   Bungi     基础款：cell.GetTarget 取单个目标 -> 只偷一株
 *   BungiSP   StealAllPlants() 遍历 cell.characterList -> 偷整格
 *   BungiBin  AnimeEvent("grab") 同样遍历整格（原作另生成 TrashBin 作为
 *             payload，native 暂无 TrashBin 植物资源，先按偷整格实现）
 * ------------------------------------------------------------------- */
/* v190：偷取顺序 —— 先植物本体，容器槽放最后。
 *
 * 旧实现按槽号从 0 扫（GROUND / AIR / POT / LILYPAD / WATER / SURROUND），
 * 遇到「花盆 + 植物」「南瓜壳 + 植物」这种分层格会**先删花盆**，
 * 植物本体留在原地：玩家看到的是「蹦极抓着个花盆升走，植物还在」，
 * 或者因为该格少了一层而以为偷错了目标。 */
static const int BUNGI_SLOT_ORDER[TD_SLOT_COUNT] = {
    TD_SLOT_GROUND, TD_SLOT_WATER, TD_SLOT_AIR,
    TD_SLOT_POT, TD_SLOT_LILYPAD, TD_SLOT_SURROUND,
};

static void bungi_steal_plants(const BattleZombieBungeeContext *ctx, Zombie *z) {
    int r = z->bungi_row, c = z->bungi_col;
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return;
    int hypno_bungi = (z->zbh & TD_ZBF_HYPNO) != 0;
    for (int k = 0; k < TD_SLOT_COUNT; ++k) {
        Plant *p = &ctx->world->plants[r][c][BUNGI_SLOT_ORDER[k]];
        if (!p->used) continue;
        /* v171：地刺王扎在地里，普通蹦极偷不走；只有催眠蹦极能连根拔起。 */
        if (!hypno_bungi) {
            const TowerDefensePlantRow *pd = pdef(p->type);
            if (pd && pd->saveName && !strcmp(pd->saveName, "PlantSpikeRock"))
                continue;
        }
        if (!z->bungi_plant) z->bungi_plant = p->type;  /* 挂在绳下画的那株 */
        memset(p, 0, sizeof(*p));                       /* 等价 Destroy() */
        if (!z->bungi_all) break;
    }
}

/* v152：催眠蹦极抓到的这一格植物**永久沉睡**（用户口径：无论是不是蘑菇，
 * 咖啡豆也唤不醒），10 秒后才真正被偷走。和 asleep 分开记一位，
 * 因为 asleep 有 16 个唤醒源，催眠沉睡不该被任何一个清掉。 */
static void bungi_sleep_plants(const BattleZombieBungeeContext *ctx, Zombie *z) {
    int r = z->bungi_row, c = z->bungi_col;
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return;
    for (int k = 0; k < TD_SLOT_COUNT; ++k) {
        Plant *p = &ctx->world->plants[r][c][BUNGI_SLOT_ORDER[k]];
        if (!p->used) continue;
        p->hypno_sleep = 1;
        if (!z->bungi_all) break;
    }
}

/* Undo only the sleep reservation released by this interrupted bungee.
 * A second hypno bungee may still own the same cell: clearing all sleep
 * flags would wake its victim early. Sleep is a Plant bit (no owner field in
 * saves), so recompute the remaining claims at this rare interrupt boundary.
 * Never scan the zombie pool in the per-frame Drop/Wait/Grab hot path. */
static int bungi_other_claims_slot(const BattleZombieBungeeContext *ctx,
                                   const Zombie *interrupted, int slot) {
    const int r = interrupted->bungi_row, c = interrupted->bungi_col;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        const Zombie *other = &ctx->world->zombies[i];
        if (other == interrupted || !other->used || other->dying || other->hypno ||
            !(other->zbh & TD_ZBF_BUNGEE) || !(other->zbh & TD_ZBF_HYPNO) ||
            other->bungi_row != r || other->bungi_col != c ||
            (other->bungi_state != 4 && other->bungi_state != 2) ||
            other->bungi_grabbed) continue;
        if (other->bungi_all) return 1;
        /* Single-target hypno bungees sleep the first occupied slot only,
         * using the same order as bungi_sleep_plants(). */
        for (int k = 0; k < TD_SLOT_COUNT; ++k) {
            const int target_slot = BUNGI_SLOT_ORDER[k];
            if (ctx->world->plants[r][c][target_slot].used)
                return target_slot == slot;
        }
    }
    return 0;
}

static void bungi_wake_plants(const BattleZombieBungeeContext *ctx, Zombie *z) {
    int r = z->bungi_row, c = z->bungi_col;
    if (r < 0 || r >= ROWS || c < 0 || c >= COLS) return;
    for (int k = 0; k < TD_SLOT_COUNT; ++k) {
        const int slot = BUNGI_SLOT_ORDER[k];
        Plant *p = &ctx->world->plants[r][c][slot];
        if (p->used && !bungi_other_claims_slot(ctx, z, slot))
            p->hypno_sleep = 0;
    }
}

/* v152：保护伞（Umbrellaleaf）把蹦极弹回去 —— 原作里这只植物的作用之一
 * 就是「蹦极落地瞬间被弹开」。判定按 3x3（保护伞护住自己周围一圈），
 * 命中就整段放弃：不偷、不下落等待，直接升回去。
 * 只认 PlantUmbrellaleaf；火炬保护伞（PlantUmbrellaTorch）是火炬变体，
 * 数据里它的语义是反弹子弹，不参与蹦极拦截。 */
static int bungi_umbrella_blocks(const BattleZombieBungeeContext *ctx, Zombie *z) {
    /* v305：被弹开的那一株伞播一次 Block 抖动（原作 BlockComponent.OnBlock）。
     * 注：v308 的「友军蹦极不吃伞」豁免随陷阱窝瓜的召唤形态一起撤除了
     * （见 battle_plants.c::bungi_squash_update），现在场上只有敌方蹦极。 */
    Plant *umb = battle_umbrella_cover(ctx->world, z->bungi_row, z->bungi_col);
    if (!umb) return 0;
    battle_umbrella_block_anim(umb);
    return 1;
}

/* 各段时长优先取素材表（帧数 / fps），表里没有才退回旧常量。 */
static float bungi_sec(const Zombie *z, int st, float fallback) {
    float s = zombie_sprite_bungi_sec(z->type, st);
    return s > 0.0f ? s : fallback;
}

/* T35b: all branches keep the original bungi_t/anim clocks from the
 * outer tick; stage transitions reset them exactly once at the former
 * switch-case locations. None of these helpers re-ticks time or moves x. */
/* v337：空投 payload 的站立高度，和绘制侧算挂载高度用的是同一个函数，
 * 否则载体「以为」放平了、画面却还差几十像素。 */
float battle_bungi_carry_end_z(int payload_type) {
    if (payload_type > 0) {
        float h = zombie_sprite_world_h(payload_type);
        if (h > 0.0f) return h;
        const TowerDefenseZombieDef *d = zdef_of(payload_type);
        int ph = d ? d->physique : TD_ZP_NORMAL;
        if (ph >= TD_ZP_HUGE) return 258.0f;
        if (ph == TD_ZP_VEHICLE) return 140.0f;
        if (ph == TD_ZP_SMALL) return 100.0f;
    }
    return 166.0f;
}

static void bungi_drop(const BattleZombieBungeeContext *ctx, Zombie *z) {
    float t = z->bungi_t / BUNGI_DROP_SEC;
    if (t > 1.0f) t = 1.0f;
    z->bungi_z = BUNGI_TOP_Z * (1.0f - t);
    /* v337：空投载体。降到 payload 站立高度即视为「放完」，直接切 Rise；
     * 不走 Wait/Grab —— 载体只负责把僵尸送到地面，不偷植物。
     * 保护伞不拦空投：伞拦的是「偷」，而 payload 此刻已经在下落途中。 */
    if (z->bungi_carry) {
        float end_z = battle_bungi_carry_end_z(z->bungi_payload_type);
        if (z->bungi_z <= end_z || t >= 1.0f) {
            z->bungi_state = 3;
            z->bungi_t = BUNGI_RISE_SEC * z->bungi_z / BUNGI_TOP_Z;
            z->anim = 0.0f;
        }
        return;
    }
    if (z->bungi_z <= 40.0f && bungi_umbrella_blocks(ctx, z)) {
        z->bungi_state = 3;
        z->bungi_t = BUNGI_RISE_SEC * z->bungi_z / BUNGI_TOP_Z;
        z->anim = 0.0f;
    } else if (t >= 1.0f) {
        z->bungi_state = 1; /* Ground contact makes the thief attackable. */
        z->bungi_t = 0.0f;
        z->anim = 0.0f;
    }
}

static void bungi_wait(const BattleZombieBungeeContext *ctx, Zombie *z) {
    if (z->bungi_t < BUNGI_WAIT_SEC) return;
    /* Hypno bungee sleeps the target for the full 10 s before Grab. */
    if (z->zbh & TD_ZBF_HYPNO) {
        bungi_sleep_plants(ctx, z);
        z->bungi_state = 4;
    } else {
        z->bungi_state = 2;
    }
    z->bungi_t = 0.0f;
    z->anim = 0.0f;
}

static void bungi_hypno_wait(Zombie *z) {
    if (z->bungi_t < BUNGI_HYPNO_HOLD_SEC) return;
    z->bungi_state = 2;
    z->bungi_t = 0.0f;
    z->anim = 0.0f;
}

static void bungi_grab(const BattleZombieBungeeContext *ctx, Zombie *z) {
    float grab = bungi_sec(z, ZS_BUNGI_GRAB, 15.0f / 12.0f) * 0.5f;
    float event = grab;
    double source_event, source_duration;
    if (zombie_sprite_native_event_time(z->type, ZS_BUNGI_GRAB, 0, "grab",
                                       &source_event, &source_duration)) {
        grab = (float)(source_duration * 0.5);
        event = (float)(source_event * 0.5);
    }
    if (!z->bungi_grabbed && (z->bungi_t >= event || z->bungi_t >= grab)) {
        z->bungi_grabbed = 1;
        bungi_steal_plants(ctx, z);
    }
    if (z->bungi_t >= grab) {
        z->bungi_state = 3;
        z->bungi_t = 0.0f;
        z->anim = 0.0f;
    }
}

static void bungi_rise(Zombie *z) {
    float t = z->bungi_t / BUNGI_RISE_SEC;
    if (t > 1.0f) t = 1.0f;
    z->bungi_z = BUNGI_TOP_Z * t;
    if (t >= 1.0f) z->used = 0;
}

int battle_zombie_bungee_tick(const BattleZombieBungeeContext *ctx, Zombie *z, float dt,
                              int control_held) {
    if (!(z->zbh & TD_ZBF_BUNGEE)) return 0;
    /* v299：抓取演出中被魅惑 -> 立刻放弃偷取，从当前高度升回去离场。
     * 旧状态机整段没有 hypno 判定：魅惑毁灭菇 / 全场魅惑可以在 Drop /
     * Wait / Grab 任意阶段翻阵营，bungi_t 照走，时间一到照样
     * bungi_steal_plants() 把植物偷走（用户反馈「被魅惑了还偷植物」）。
     * 只拦「还没抓到手」的阶段：bungi_plant>0 说明格子已被清空，Plant
     * 结构是 memset 掉的、没有备份可还原，那一帧不再介入以免植物凭空
     * 消失得更突兀。切到 Rise 时用当前 bungi_z 反推 t，避免从半空被
     * 硬拽回地面再升。 */
    if (z->hypno && z->bungi_state != 3 && z->bungi_plant == 0) {
        float cur = z->bungi_z / BUNGI_TOP_Z;
        if (cur < 0.0f) cur = 0.0f;
        if (cur > 1.0f) cur = 1.0f;
        bungi_wake_plants(ctx, z);
        z->bungi_grabbed = 0;
        z->bungi_state = 3;
        z->bungi_t = BUNGI_RISE_SEC * cur;
        z->anim = 0.0f;
    }
    /* v190：整段演出以出生时定的目标格为准。
     * 魅惑 / 推挤 / 吹飞 / 边界夹取这些分支都可能改写 z->x 或 z->row，
     * 一旦发生，立绘就会和「偷哪一格」脱节（用户看到的就是
     * 「蹦极跑到别的格，却把远处那株偷了」）。每帧钉回去，两边永远一致。 */
    z->row = z->bungi_row;
    z->x   = cell_cx(z->bungi_col);
    z->eating = 0;
    z->attacking = 0;
    /* v383：冻结 / 黄油 / 冰封期间整段演出停表（原作 timeScale=0）。
     * control_held 是进入本帧时的状态快照：即使冻结恰在本帧到期，也
     * 不多走这一帧 dt。停表时仍保留上面的目标格钉位与魅惑接管，解冻
     * 后从原来的下降高度 / 等待 / 抓取进度继续，总时长 = 原时长 + 受控
     * 秒数（用户口径：被控 y 秒就该晚 y 秒偷走）。 */
    if (control_held) return 1;
    z->bungi_t += dt;
    /* 每段用自己的时间轴：切段时把 anim 归零，绘制侧才能从第 0 帧播起。
     * 之前只有 Drop 段推进 anim，Grab/Hold/Raise 全是冻结的 Idle。 */
    z->anim += dt;
    switch (z->bungi_state) {
    case 0: bungi_drop(ctx, z); break;
    case 1: bungi_wait(ctx, z); break;
    case 4: bungi_hypno_wait(z); break;
    case 2: bungi_grab(ctx, z); break;
    case 3: bungi_rise(z); break;
    default: z->used = 0; break;
    }
    return 1;   /* 整段演出独占这一帧：不走路 / 不啃食 / 不进房子 */
}

