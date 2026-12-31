/* battle_burn.h —— 火豌豆的持续燃烧（BuffBurn）与红热（BuffRedHeat）（v94）
 *
 * 仅依赖标准 C + battle_internal.h（Zombie 结构），可以被宿主探针单独 include。
 *
 * 原作依据（resources/pvz_src/TowerDefenseCharacterBuffBurn.cs +
 * pck 解出的 Asset/Config/Projectile/Pea/FirePeaS.tres）：
 *
 * v171：FirePea（女王弹）也走本通道，但 dps=30、3 秒合计 90；
 *   见 battle.c::fire_pea_after_hit()，本文件只提供 dps/time 参数化入口。
 *
 *   FirePeaS.tres
 *     baseDamage = 40 / useRange = true / rangeSize = (0.5, 0.25)
 *     hitPesontage = 0.3 / damageFlags = 7 / fireMethodFlags = 5
 *     hitTargetEventList    = [BuffBurn(dpsAttack = 40,
 *                                       splatSceneType = "Sprite",
 *                                       splatScene = FireSplats)]
 *     hitCharacterEventList = [BuffRedHeat]（time 默认 15.0s）
 *
 *   TowerDefenseCharacterBuffBurn
 *     Enter()  : splatTime = splatInterval(1.0)   // 第一次 Step 立刻冒一团
 *     Step(dt) : currentTime += dt
 *                StepSplatVisual(dt) -> splatTime += dt，超过 1.0 就在该角色
 *                    的 LogicalGlobalPosition 再补一团 FireSplats（0.767s 播完）
 *                character.FlagHurt(dpsAttack * dt, 6)   // 按 delta **连续**掉血
 *                currentTime > time(3.0) -> 结束
 *     Refresh(): time = max(time, 配置.time); currentTime = 0（不叠加伤害）
 *
 *   也就是说一发火豌豆打中之后是「直击 40 + 3 秒内持续 40dps」，
 *   期间每秒在僵尸身上重新冒一团火。旧移植只做了命中那一下的视觉，
 *   伤害和挂身火焰都没接，用户反馈「只烧不掉血」。
 *
 *   BuffRedHeat：time = 15s、无伤害，只把整帧乘色设成 RED_HEAT_COLOR
 *   (0.78, 0, 0)。直击目标与同格溅射目标都会挂（FirePeaS 把它放在
 *   hitCharacterEventList 里，而范围爆炸正是对范围内角色执行这张表）。
 */
#ifndef BATTLE_BURN_H
#define BATTLE_BURN_H

#include "battle_internal.h"

/* TowerDefenseCharacterBuffBurn 的默认值；FirePeaS 只覆盖了 dpsAttack=40，
 * time / splatInterval 走类默认（3.0 / 1.0）。 */
#define BURN_TIME_SEC       3.0f
#define BURN_DPS            40.0f
#define BURN_SPLAT_INTERVAL 1.0f

/* TowerDefenseCharacterBuffRedHeat.time 默认值。
 *   time = 15.0，Refresh 时 = max(time, 配置.time + RandRange(-0.2, 0.2))
 * 这是原作（pck）里的真实配置：被火豌豆打中的僵尸会整帧染红 15 秒。
 *
 * v98：但本移植只有一张烘焙 PNG，染色期间明暗层次全被压掉，连续红 15 秒
 * 在掌机上非常刺眼。用户 2026-11-06 反馈「红色的烧红动画有点久，应该
 * 0.3 秒或者短时间一下就没了」。所以：
 *   - RED_HEAT_ORIG_SEC 只作为原作数据的记录（探针 / 文档引用）；
 *   - 运行时实际染色时长压到 RED_HEAT_FLASH_SEC，做成「灼伤闪红」。
 * 伤害不走这条通道（BuffBurn 的 40dps × 3s 才是伤害来源），所以改短
 * 不影响数值平衡。 */
#define RED_HEAT_ORIG_SEC   15.0f
#define RED_HEAT_FLASH_SEC  0.3f
/* RED_HEAT_COLOR = new Color(0.78f, 0f, 0f, 1f)，整帧乘法染色的 RGB。
 * 原作是 frame mesh 乘色，网格本身还有描边/自发光层，纯 (0.78,0,0) 在原作里
 * 仍然有层次；本移植只有一张烘焙 PNG，照搬会退化成红色剪影、明暗全丢
 * （v94 预览里就是一团深红），所以红通道保留原值、绿蓝各留一点，
 * 观感是「烧红的僵尸」而不是「红色剪影」。 */
#define RED_HEAT_R          0.78f
#define RED_HEAT_G          0.35f
#define RED_HEAT_B          0.30f

/* FireSplats = Fire.tres 的 "Done" 片段：46 帧 / 60fps ≈ 0.767s。
 * 每 1 秒补一团，所以两团之间有约 0.23 秒空档（不是一直有火）。 */
#define FIRE_SPLAT_SEC      (46.0f / 60.0f)
#define FIRE_SPLAT_FPS      60.0f

/* 挂燃烧。Refresh 语义与 BuffBurn.Refresh() 一致：时间取 max 而不是累加，
 * 但 splat 计时重置（Enter/Refresh 之后第一步就冒火，命中当帧就能看到）。 */
static inline void zombie_apply_burn_vals(Zombie *z, float dps, float sec) {
    if (!z || !z->used || z->dying) return;
    if (sec <= 0.0f) sec = BURN_TIME_SEC;
    if (dps <= 0.0f) dps = BURN_DPS;
    if (z->burn_t < sec) z->burn_t = sec;
    /* 同类燃烧重叠时取较高 dps，持续时间取 max（Refresh 语义，不叠层）。 */
    if (dps > z->burn_dps) z->burn_dps = dps;
    /* v382：非叠层火源把层数重置回 1（清掉之前女王叠出来的层数）。 */
    z->burn_layers = 1;
    z->burn_splat_t = BURN_SPLAT_INTERVAL;
    /* v242：连续模式清掉离散跳伤状态，避免上一次离散燃烧残留 */
    z->burn_tick_dmg = 0.0f;
    z->burn_tick_int = 0.0f;
    z->burn_ticks_total = 0;
    z->burn_ticks_fired = 0;
    z->burn_tick_acc = 0.0f;
}

/* 默认燃烧：点燃豌豆 FirePeaS 的 40dps x 3s。 */
static inline void zombie_apply_burn(Zombie *z) {
    zombie_apply_burn_vals(z, BURN_DPS, BURN_TIME_SEC);
}

/* v382（用户「向日葵女王的范围 AOE 灼烧可以叠加」）：叠层燃烧。
 * 每次命中在原有层数上 +1（不设硬上限），持续时间仍按 max 刷新；
 * 每层贡献 dps，最终每帧伤害 = dps * 层数（见 zombie_burn_step）。 */
static inline void zombie_apply_burn_stack(Zombie *z, float dps, float sec) {
    if (!z || !z->used || z->dying) return;
    if (sec <= 0.0f) sec = BURN_TIME_SEC;
    if (dps <= 0.0f) dps = BURN_DPS;
    if (z->burn_t < sec) z->burn_t = sec;
    if (z->burn_layers < 1) {
        /* 之前没有层数（新挂 / 刚被别的火源刷新过）：建第一层。 */
        if (dps > z->burn_dps) z->burn_dps = dps;
        z->burn_layers = 1;
    } else {
        /* 已有层数：底 dps 取较高者，再叠一层。 */
        if (dps > z->burn_dps) z->burn_dps = dps;
        z->burn_layers += 1;
    }
    z->burn_splat_t = BURN_SPLAT_INTERVAL;
    /* 叠层只走连续模式：清掉离散跳伤状态，避免两套结算混在一起。 */
    z->burn_tick_dmg = 0.0f;
    z->burn_tick_int = 0.0f;
    z->burn_ticks_total = 0;
    z->burn_ticks_fired = 0;
    z->burn_tick_acc = 0.0f;
}

/* v242：离散跳伤（火炬版 FirePeaS）。每 interval 秒结算一次 dmg，共 ticks 次，
 * 持续时长 = interval * ticks；burn_t 仍管压制时长与挂身火焰周期。
 * 与连续模式互斥：进入离散即清掉 dps，确保本帧走跳伤分支。 */
static inline void zombie_apply_burn_ticks(Zombie *z, float dmg, int ticks, float interval) {
    if (!z || !z->used || z->dying) return;
    if (ticks <= 0 || dmg <= 0.0f || interval <= 0.0f) return;
    float sec = interval * (float)ticks;
    if (z->burn_t < sec) z->burn_t = sec;
    z->burn_tick_dmg     = dmg;
    z->burn_tick_int     = interval;
    z->burn_ticks_total  = ticks;
    z->burn_ticks_fired  = 0;
    z->burn_tick_acc     = 0.0f;
    z->burn_dps          = 0.0f;   /* 离散模式不走连续 dps */
    z->burn_layers       = 0;      /* v382：离散模式不参与叠层 */
    z->burn_splat_t      = BURN_SPLAT_INTERVAL;
}

/* 挂红热。原作直击 / 同格溅射都是 15 秒、FirePeaU 8 秒；本移植统一压成
 * RED_HEAT_FLASH_SEC（0.3s）的一次闪红，见上面的说明。参数仍然保留，
 * 方便以后按 buff 配置区分时长。 */
static inline void zombie_apply_red_heat(Zombie *z, float sec) {
    if (!z || !z->used || z->dying) return;
    if (sec <= 0.0f || sec > RED_HEAT_FLASH_SEC) sec = RED_HEAT_FLASH_SEC;
    if (sec > z->red_heat_t) z->red_heat_t = sec;
}

/* v242：推进一帧燃烧，直接返回**这一帧应结算的伤害**（普通伤害通道，
 * 含护甲/断肢/抛小鬼/死亡动画都走同一条既有链路）。连续模式返回 dps*dt；
 * 离散模式（burn_tick_dmg>0）每跨过一个 burn_tick_int 跳一次 burn_tick_dmg，
 * 时长耗尽时补齐剩余次数，保证总跳满 burn_ticks_total 次。返回 0 表示没在烧。 */
static inline float zombie_burn_step(Zombie *z, float dt) {
    if (!z || z->burn_t <= 0.0f || dt <= 0.0f) return 0.0f;
    float used = (dt < z->burn_t) ? dt : z->burn_t;   /* 不越过结束点 */
    float dmg = 0.0f;
    z->burn_t -= used;
    if (z->burn_tick_dmg > 0.0f && z->burn_tick_int > 0.0f) {
        z->burn_tick_acc += used;
        while (z->burn_tick_acc >= z->burn_tick_int &&
               z->burn_ticks_fired < z->burn_ticks_total) {
            z->burn_tick_acc -= z->burn_tick_int;
            z->burn_ticks_fired++;
            dmg += z->burn_tick_dmg;
        }
    } else {
        float dps = (z->burn_dps > 0.0f) ? z->burn_dps : BURN_DPS;
        /* v382：多层的燃烧按层数线性累加伤害（未叠层时 burn_layers<=1）。 */
        int layers = z->burn_layers > 1 ? z->burn_layers : 1;
        dmg = dps * (float)layers * used;
    }
    if (z->burn_t < 1e-4f) {
        /* 离散模式补齐剩余次数，确保总跳数达标（不漏最后一跳） */
        if (z->burn_tick_dmg > 0.0f) {
            int remain = z->burn_ticks_total - z->burn_ticks_fired;
            if (remain > 0) {
                dmg += (float)remain * z->burn_tick_dmg;
                z->burn_ticks_fired = z->burn_ticks_total;
            }
        }
        z->burn_t = 0.0f;
        z->burn_dps = 0.0f;
        z->burn_layers = 0;
        z->burn_tick_dmg = 0.0f;
        z->burn_tick_int = 0.0f;
        z->burn_ticks_total = 0;
        z->burn_ticks_fired = 0;
        z->burn_tick_acc = 0.0f;
    }
    /* 每秒补一团火：splat 计时在 (0, 1] 内循环，
     * 渲染层用它算「当前这团播到第几帧」。 */
    z->burn_splat_t -= dt;
    while (z->burn_splat_t <= 0.0f) z->burn_splat_t += BURN_SPLAT_INTERVAL;
    return dmg;
}

/* 挂身火焰当前该画第几帧；返回 <0 表示这 0.23 秒空档里没有火。 */
static inline float zombie_burn_flame_frame(const Zombie *z) {
    if (!z || z->burn_t <= 0.0f) return -1.0f;
    float elapsed = BURN_SPLAT_INTERVAL - z->burn_splat_t;
    if (elapsed < 0.0f) elapsed = 0.0f;
    if (elapsed >= FIRE_SPLAT_SEC) return -1.0f;
    return elapsed * FIRE_SPLAT_FPS;
}

#endif /* BATTLE_BURN_H */
