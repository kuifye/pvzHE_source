/* Unified zombie visual intent, initially extracted byte-for-byte from
 * battle_render.c. Interrupt improvements are deliberately narrow:
 * death has an authoritative clock and garlic can visually preempt a held
 * Gargantuar Fire / Necromancer cast. Other action priority stays intact.
 *
 * This file knows Zombie's gameplay state but does not edit it or look up
 * PNG pages. Gameplay pause/abort belongs to zombie_special_interrupt.h
 * and the simulation, not to visual snapshots or texture availability. */
#include <string.h>
#include "zombie_visual_decision.h"
#include "battle_common.h"
#include "zombie_pogo.h"
#include "battle_garlic.h"
#include "zombie_sprite.h"
#include "zombie_special_action.h"

_Static_assert(ZS_NECRO_SPAWN != ZS_DOLPHIN_JUMP_IN,
               "Necromancer and dolphin visual action IDs must be distinct");

/* Special actions register clip + priority here, not as additional
 * top-level state-machine if branches. The gameplay kernel supplies only
 * a visual *hint* and never depends on these sprite-state numbers.
 *
 * Priority checkpoints intentionally preserve the existing ordering:
 * Garg Fire after vehicles, before dolphin; Necro cast after dolphin,
 * before balloon and generic reactions. */
typedef struct {
    ZombieSpecialVisual kind;
    int clip;
    int checkpoint;
} ZombieSpecialVisualRoute;

enum { ZSV_BEFORE_DOLPHIN = 1, ZSV_AFTER_DOLPHIN = 2 };

static int special_clip_at(ZombieSpecialVisual active, int checkpoint,
                           int type) {
    static const ZombieSpecialVisualRoute routes[] = {
        { ZSPECIAL_VISUAL_GARG_FIRE, ZS_GARG_THROW, ZSV_BEFORE_DOLPHIN },
        { ZSPECIAL_VISUAL_NECRO_CAST, ZS_NECRO_SPAWN, ZSV_AFTER_DOLPHIN }
    };
    for (unsigned int i = 0; i < sizeof(routes)/sizeof(routes[0]); ++i) {
        if (routes[i].kind != active || routes[i].checkpoint != checkpoint)
            continue;
        if (active == ZSPECIAL_VISUAL_GARG_FIRE &&
            !zombie_sprite_garg_throw_info(type, 0, 0, 0))
            return -1;
        return routes[i].clip;
    }
    return -1;
}

int zombie_visual_state(const Zombie *z) {
    /* v88：砸扁优先于所有状态，冻结在走路首帧（不播死亡动画）。 */
    if (z->squashed) return ZS_WALK;
    /* v193g 灰烬死亡：不播 Death 条，冻在走路姿势上（配合纯黑 tint）。 */
    if (z->ash_die) return ZS_WALK;
    if (z->dying) return z->arm_off ? ZS_DEATH_NOARM : ZS_DEATH;
    /* v152：蹦极系。四段姿态是整套替换条（挂在绳上 → 下探 → 抱 → 升），
     * 以前只有 Idle，靠 bungi_z 插高度，看着像「姿势不变的僵尸在平移」。 */
    if (z->zbh & TD_ZBF_BUNGEE) {
        if (z->bungi_state == 0) return ZS_BUNGI_DROP;
        if (z->bungi_state == 2) return ZS_BUNGI_GRAB;
        if (z->bungi_state == 3) return ZS_BUNGI_RAISE;
        /* state 1 = 落地等待：仍是挂在绳上的 Idle（原作 IdleProcessing） */
    }

    if(zombie_is_snorkel(z) && z->in_pool){if(z->dolphin_eat_t>0)return ZS_SNORKEL_RISE;if(!z->eating)return z->dolphin_eat_t<0?ZS_SNORKEL_DIVE:ZS_SNORKEL_SWIM;}
    /* Garlic runs before Garg Fire / Necromancer cast in gameplay update.
     * When it interrupts either long-running special, show its own bite /
     * reaction / walk presentation; leave the special's elapsed/remaining
     * timer untouched so the original clip resumes at the same point.
     * Do not change precedence for other zombie types or Bungee/Snorkel. */
    ZombieSpecialVisual special = zombie_special_visual(z);
    if (special != ZSPECIAL_VISUAL_NONE && garlic_active(&z->garlic)) {
        return garlic_biting(&z->garlic) ? ZS_EAT : ZS_WALK;
    }
    /* v225：巨人半血抛小鬼的抬手动作（Fire = 原版 anim_throw）。
     * 只有登记了投掷条的变体才进这个显示态；其余变体照常走路/啃食，
     * 由状态机当帧把小鬼放到地上（不会出现「定格在走路首帧」的呆滞感）。 */
    if(z->vehicle_firing)return ZS_VEHICLE_THROW;
    if(z->vehicle_wait)return ZS_VEHICLE_IDLE;
    {
        int clip = special_clip_at(special, ZSV_BEFORE_DOLPHIN, z->type);
        if (clip >= 0) return clip;
    }
    /* v193h 海豚系在水里的四段：入水跳 -> 水面滑行 -> 跃起 -> （丢海豚后）
     * 上浮啃咬。都是整套替换条，交给 draw_dolphin_state()。 */
    if (z->in_pool && zombie_sprite_has_dolphin_clips(z->type)) {
        if (z->dolphin_in_t > 0.0f) return ZS_DOLPHIN_JUMP_IN;
        if (z->dolphin_jt > 0.0f) return ZS_DOLPHIN_JUMP;
        if (z->dolphin && !z->eating) return ZS_DOLPHIN_RUN;
        if (!z->dolphin && z->eating && z->dolphin_eat_t > 0.0f)
            return ZS_DOLPHIN_UP_EAT;
    }
    /* v190 死灵法师举杖召唤：1.389 秒的施法演出优先于走路/啃食，
     * 但排在死亡之后 —— 施法途中被打死仍然播死亡动画。 */
    {
        int clip = special_clip_at(special, ZSV_AFTER_DOLPHIN, z->type);
        if (clip >= 0) return clip;
    }
    /* v150：气球僵尸。飞行是**整套换条**（图里就带气球、悬挂身体和螺旋桨），
     * 不能拿地面 Walk 去顶，也不能再在头顶画代码椭圆。
     * 破裂瞬间播一次 Pop（条里已经包含落体），播完才回地面 Walk/Eat。 */
    if (zombie_sprite_has_balloon_flight(z->type)) {
        if (z->balloon_pop_t > 0.0f) return ZS_BALLOON_POP;
        if (z->air) return z->eating ? ZS_BALLOON_FLY_EAT : ZS_BALLOON_FLY;
    }
    /* v323：白天鹅升空 —— 整套换 Fly 条（人前倾、天鹅展翅、双脚悬空）。
     * 这条素材自带离地高度，所以不再走地面 Walk/Eat；死亡已在上面 return，
     * 升空途中被打死仍然播 Death。 */
    if (z->air && zombie_sprite_has_swan_flight(z->type)) return ZS_SWAN_FLY;
    if (z->gasp_play) return ZS_GASP;
    /* v13x：反应段开头 0.2s 是「啃一口」（原作 Eat 的 AttackDeal 事件
     * 先结算伤害再 Garlic()），这里播 Eat 而不是定格 WALK。
     * 注意：这只是姿态适配，绿脸的「头部图层重渲染」仍需改造整条烘焙
     * 渲染管线（当前是叠画第二个脑袋），本轮不动。 */
    if (garlic_biting(&z->garlic)) return ZS_EAT;
    /* v82：反应 / 被熏两段僵尸是站住的（原作 SendStateEvent("ToGarlic")，
     * 且 GarlicAsync 在 WaitDelay 期间不调 Walk）。烘焙资源里没有独立的
     * ToGarlic clip，这里冻结 WALK 帧 + 渲染层摇晃/绿脸/臭气来表现。 */
    /* v324c：植物头僵尸这两段改播 Idle1 —— 它们有真正的待机条，
     * 不用再「冻住走路首帧」凑合（这条 return 在 attacking 之前，
     * 所以待机判定必须写在这里，写在下面对开火的判定里永远走不到）。 */
    if (z->garlic.phase == GARLIC_PHASE_REACTION ||
        z->garlic.phase == GARLIC_PHASE_GROSSOUT)
        return zombie_sprite_has_pea_clips(z->type) ? ZS_PEA_IDLE : ZS_WALK;
    /* v76：矿工状态按「行为位」判定，不再按名字前缀。
     * 旧代码只认 "ZombieDigger*" 三个名字，而雪人矿工
     * (ZombieYetiDigger) 在 td_zombie.h 里 behave 同样带 TD_ZBF_DIGGER，
     * 状态机（zombie_try_digger）照常让它钻地/出土/反向，渲染却整段
     * 退回 ZS_WALK —— 玩家看到的是「在地面上走路挖地」，出土三段
     * Drill/Land/Dizzy 也完全没播。 */
    if (z->zbh & TD_ZBF_DIGGER) {
        if (z->dig == 1) return ZS_DIGGER_DIG;
        if (z->dig == 2 && z->dig_t < 0.75f) return ZS_DIGGER_DRILL;
        if (z->dig == 2 && z->dig_t < 2.0f) return ZS_DIGGER_LAND;
        if (z->dig == 2 && z->dig_t < 3.75f) return ZS_DIGGER_DIZZY;
        /* dig_t >= 3.75：出土动画播完，落回普通 WALK/EAT —— 但此时
         * dig_reversed 已经置位，draw_zombie_body 会把精灵镜像过来，
         * 这就是原作「眩晕结束后反向吃植物，而不是继续往家走」。 */
    }
    /* v76：attacking 判定必须在矿工四段之后 —— Drill/Land/Dizzy 是
     * 状态机里的强制动画，期间不啃食也不该被上一帧残留的 attacking
     * 顶掉（磁镐提前出土等路径会保留旧标志）。否则出土瞬间直接跳到
     * ZS_ATTACK，玩家看到的就是「动画没了 / 贴图不对」。 */
    if (z->attacking) return ZS_ATTACK;
    /* v324c：植物头僵尸（僵尸三线豌豆射手）的开火姿态。
     * 这只僵尸没有 attacking 动作（FireComponent 只射弹、不停步），开火必须
     * 自带一个显示态，否则三个豌豆头会一直挂着走路、豌豆凭空飞出。
     * 啃食优先：正在啃植物时仍播 Eat，不被打断。
     * 只有登记了 pea 条的变体才进这个显示态，其余变体照常 Walk/Eat。 */
    if (z->pea_atk_t > 0.0f && !z->eating &&
        zombie_sprite_has_pea_clips(z->type)) return ZS_PEA_ATTACK;
    /* v324c：植物头僵尸出土（还没进战场）在原作里就是 Idle 状态。 */
    if (z->rise_t > 0.0f && zombie_sprite_has_pea_clips(z->type))
        return ZS_PEA_IDLE;
    /* v193h：伴舞僵尸破土那一段，原作播的是 ArmRise（双手举起，22 帧循环），
     * 不是 Walk —— TowerDefenseZombieBackup.Rise() 里就是
     * SetAnimation("ArmRise", loop:true)。此前 rise_t>0 期间 state 落到
     * ZS_WALK，看上去是「一只普通僵尸从地里走上来的」。 */
    if (z->rise_t > 0.0f && !strcmp(zdef(z)->name, "ZombieBackup"))
        return ZS_BACKUP_DANCE;
    if (z->dancer_dancing && !z->eating) return ZS_BACKUP_DANCE;
    if (!strcmp(zdef(z)->name, "ZombieDisco")) {
        if (z->dance_state == 3) return ZS_DISCO_MOONWALK;
        if (z->dance_state == 1) return z->dance_t < 0.6111f ? ZS_DISCO_POINT_UP : ZS_DISCO_POINT_DOWN;
        if (z->dance_state == 2 && !z->eating) return ZS_DISCO_DANCE;
    }
    if ((z->zbh & TD_ZBF_POLE) && (!z->pole_done || z->pole_state == 2))
        return z->pole_state == 2 ? ZS_JUMP : ZS_RUN;
    if((z->zbh&TD_ZBF_POGO) && z->pogo && !z->eating)return ZS_POGO;
    int state = ZS_WALK;
    if (z->eating) state = z->paper_angry ? ZS_ANGEREAT : ZS_EAT;
    else if (z->paper_angry) state = ZS_ANGER;
    if (z->arm_off) {
        if (state == ZS_WALK) state = ZS_WALK_NOARM;
        else if (state == ZS_EAT) state = ZS_EAT_NOARM;
    }
    return state;
}

float zombie_visual_time(const Zombie *z, int zst) {
    if(zst==ZS_SNORKEL_DIVE)return z->dolphin_eat_t<0?-z->dolphin_eat_t:0;
    if(zst==ZS_SNORKEL_RISE){float t=zombie_sprite_snorkel_rise_sec(z->type)-z->dolphin_eat_t;return t>0?t:0;}
    if(zst==ZS_POGO)return z->pole_jt/zombie_pogo_period(z)*(11.0f/12.0f);
    /* v193g 灰烬死亡：姿势完全冻住（原作 sprite.pause=true），用死前那一路
     * 的走路时钟，不推进 die_t。 */
    if (z->ash_die) return z->anim;
    if(zst==ZS_BUNGI_DROP || zst==ZS_BUNGI_GRAB) return z->bungi_t * 2.0f;
    if(zst==ZS_BUNGI_RAISE) return z->anim;
    /* v193h：海豚系三条一次性显示态各有自己的时间轴（剩余秒数倒数），
     * 从 0 起播到条末帧停下。DolphinRun 是循环，仍用走路时钟。 */
    if (zst == ZS_DOLPHIN_JUMP_IN || zst == ZS_DOLPHIN_JUMP ||
        zst == ZS_DOLPHIN_UP_EAT) {
        float sec = zombie_sprite_dolphin_sec(z->type, zst);
        float left = (zst == ZS_DOLPHIN_JUMP_IN) ? z->dolphin_in_t * 2.0f
                   : (zst == ZS_DOLPHIN_JUMP) ? z->dolphin_jt
                   : z->dolphin_eat_t;
        float t = sec - left;
        return t < 0.0f ? 0.0f : t;
    }
    /* v225：巨人抛小鬼的抬手条有独立时间轴（z->anim 在抬手期间停着不推进）。 */
    if (zst == ZS_GARG_THROW) return z->throw_t;
    if (zst == ZS_VEHICLE_THROW || zst == ZS_VEHICLE_IDLE) return z->vehicle_t;
    /* Death animation must keep its own clock even when an old attack
     * marker survives into the death frame. This changes presentation
     * only; the game state machine still owns both timers. */
    float zanim = (zst == ZS_DEATH || zst == ZS_DEATH_NOARM)
                ? (z->die_t * z->die_scale)
                : (z->attacking ? z->atk_t
                : (z->dying ? (z->die_t * z->die_scale)
                : (z->gasp_play ? z->gasp_t : z->anim)));
    if (zst == ZS_DISCO_POINT_UP) zanim = z->dance_t * 0.75f;
    else if (zst == ZS_DISCO_POINT_DOWN) zanim = (z->dance_t - 0.6111f) * 0.75f;
    else if (zst == ZS_DISCO_DANCE) zanim = z->dance_t;
    else     if (zst == ZS_DIGGER_DRILL) zanim = z->dig_t * 2.0f;
    else if (zst == ZS_DIGGER_LAND) zanim = z->dig_t - 0.75f;
    else if (zst == ZS_DIGGER_DIZZY) zanim = z->dig_t - 2.0f;
    /* v190 死灵法师施法：独立时间轴，从掌杖的那一帧开始播（不用 z->anim，
     * 那是走路累积时间，从中途接入会看到动画"跳半截"）。 */
    else if (zst == ZS_NECRO_SPAWN) {
        zanim = NECRO_CAST_SEC - z->necro_cast_t;
        if (zanim < 0.0f) zanim = 0.0f;
    }
    /* v150：爆破裂演出的时间轴。Pop 条按 24fps 播，elapsed 从 0 起算，
     * 播完由 balloon_pop_t 归零自然切回 Walk（不依赖条本身的 loop 标志）。 */
    else if (zst == ZS_BALLOON_POP) {
        float sec = zombie_sprite_balloon_pop_sec(z->type);
        zanim = (sec > 0.0f ? sec : ZOMBIE_BALLOON_POP_SEC) - z->balloon_pop_t;
    }
    /* v324c：植物头僵尸的开火姿态从 0 起播一遍（13 帧 / 12fps = 1.083s），
     * 播完由 pea_atk_t 归零自然回落到 Walk/Eat，不依赖条的 loop 标志。
     * 待机（ZS_PEA_IDLE）是循环条，仍用 z->anim 这个走路时钟。 */
    else if (zst == ZS_PEA_ATTACK) {
        float sec = zombie_sprite_pea_attack_sec(z->type);
        zanim = (sec > 0.0f ? sec : 1.0f) - z->pea_atk_t;
        if (zanim < 0.0f) zanim = 0.0f;
    }
    if (z->squashed) zanim = 0.0f;      /* v88：压扁后冻结在首帧 */
    /* v13x：啃一口子段只有 0.2s，用加速时间把一次咬合动作播完；
     * 不动 z->anim（状态机时间线与 v82 逐帧回归都依赖它保持冻结）。 */
    if (garlic_biting(&z->garlic)) zanim = z->garlic.t * 5.0f;
    /* v190 骷髅小鬼：原作 TowerDefenseZombieImpSkeleton.AttackProcessing 把
     * sprite.timeScale 固定成 timeScale * 2.0，即啃食循环播两倍速
     * （死亡那侧的 2 倍速在 battle_damage_start_death 的 die_scale 里）。
     * 只改动画时间轴：啃食伤害是按 dps 连续结算的，与帧号无关。 */
    if (zst == ZS_EAT && strcmp(zdef(z)->name, "ZombieImpSkeleton") == 0)
        zanim *= 2.0f;
    return zanim;
}


unsigned int zombie_visual_local_flags(const Zombie *z) {
    return z->garlic.phase == GARLIC_PHASE_GROSSOUT ? ZVIS_GROSSOUT : 0u;
}

ZombieVisualDecision zombie_visual_decide(const Zombie *z) {
    ZombieVisualDecision out;
    out.animation = zombie_visual_state(z);
    out.animation_time = zombie_visual_time(z, out.animation);
    out.local_visual_flags = zombie_visual_local_flags(z);
    return out;
}
