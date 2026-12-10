#ifndef ZOMBIE_WALK_POLICY_H
#define ZOMBIE_WALK_POLICY_H
#include <string.h>

/* v160：按原版逆向重新定标橄榄球 / 撑杆跳的步速。
 * v161：按同一份原版倍率补齐快速组 / 舞者组其余成员。
 *
 * 依据（原版 PvZ，非杂交版）：
 *   pvz原版、杂交版github代码参考/ports/PVZ-XPLAT-main/src/Lawn/Zombie.cpp
 *   :1110 PickRandomSpeed()（逻辑 100Hz，mVelX = 像素/逻辑帧）
 *     普通组  RandRangeFloat(0.23, 0.37)  均值 0.30
 *     舞者组  0.45  = DANCER / BACKUP_DANCER / POGO / FLAG
 *     快速组  RandRangeFloat(0.66, 0.68)  均值 0.67
 *       = PHASE_POLEVAULTER_PRE_VAULT / ZOMBIE_FOOTBALL /
 *         ZOMBIE_SNORKEL / ZOMBIE_JACK_IN_THE_BOX / PHASE_DIGGER_TUNNELING
 *     （其它分层：雪人 0.40、扛梯 0.80、读报暴走 / 海豚 0.90）
 *   :6669 UpdateAnimSpeed() 走路时 aAnimRate ∝ mVelX —— 腿速与步速同比，
 *     位移由 _ground 轨道驱动，天然不滑步。
 *   :6736 StartWalkAnim() 首句 PickRandomSpeed()；撑杆跳跳完进
 *     PHASE_POLEVAULTER_POST_VAULT 时经此落回普通组，即「跳前快、跳后慢」，
 *     与移植图鉴 td_almanac_zombies.h「移速：快，跳跃后慢」一致。
 *
 * 移植 td_zombie.h 的 speed 是「世界单位/秒」（杂交版 .res 字段，基准
 * ZombieNormal = 17.0），与原版像素/帧不是同一尺度，只能取相对倍率：
 *     0.67 / 0.275 ≈ 2.436  ->  17.0 * 2.436 ≈ 41.4 世界单位/秒
 *     0.45 / 0.275 ≈ 1.636  ->  17.0 * 1.636 ≈ 27.8 世界单位/秒
 * 不改 td_zombie.h：那张表由生成器维护，且与僵尸精灵索引位置耦合。
 *
 * v161 采纳范围（用户拍板「按原版倍率」）：
 *   快速组 ZombieSnorkle / ZombieJackbox（原表 17 -> 41.4）
 *   舞者组 ZombieDancer / ZombieBackup / ZombieFlag（原表 17 -> 27.8）
 * 只认精确名字：杂交版变体（FootballBlack / PolevaulterHelmet /
 * SnorkleTanglekelp / Jackson / Disco…）原版无对应物或状态专属，保持表值。
 * 特别是 ZombieDisco（原版 ZOMBIE_DANCER 本体）不在此列：杂交版舞王有
 * 「出场滑步快、召唤后原地跳舞」的专属状态机，统一乘倍率会打乱召唤节奏。 */
#define ZWALK_FAST_MULT   (0.67f / 0.275f)
#define ZWALK_DANCE_MULT  (0.45f / 0.275f)
#define ZWALK_BASE_SPEED  17.0f                         /* ZombieNormal.speed */
/* Football 原有杂交版校准：Walk 地面点 30 世界单位 / 29 个 12fps 间隔，
 * scene 的 walkSpeedScale=2.0 -> ≈24.83 世界单位/秒，配腿速 2.0。 */
#define ZFOOTBALL_CALIB   (30.0f * 12.0f * 2.0f / 29.0f)

/* 精确名字分派：不用前缀匹配，避免误伤同名杂交变体。 */
static inline int zwalk_is_fast(const char *name) {
    return name && (!strcmp(name, "ZombieFootball") ||
                    !strcmp(name, "ZombiePolevaulter") ||
                    !strcmp(name, "ZombieSnorkle") ||
                    !strcmp(name, "ZombieJackbox"));
}

static inline int zwalk_is_dancer(const char *name) {
    return name && (!strcmp(name, "ZombieDancer") ||
                    !strcmp(name, "ZombieBackup") ||
                    !strcmp(name, "ZombieFlag"));
}

/* ---- v271：被巨人抛出的小鬼步速 ----------------------------------------
 * 维护者 2026-11-14：「小鬼的行走速度好像慢了」。
 *
 * td_zombie.h 里 ZombieImp.speed = 20（杂交版 .res 真值，不改那张生成表），
 * 只比普通僵尸 17 快 18%；而它还吃普通组 PickRandomSpeed 的 ±23.3% 抽签
 * （0.767~1.233），抽到下限就是 16.7，比普通僵尸还慢。落地位置又因落点
 * 语义偏差偏右（见 battle_zombies.c 的 v271），要多走一段才到屋子，观感上
 * 就更拖沓。
 *
 * 依据：本文件 v194 那段已经写明「本移植的步速标尺整体比原版慢约 1.6 倍
 * （普通僵尸 17 ÷ 格宽 80 ≈ 0.21 格/秒，旧标尺 27.5÷80 ≈ 0.34）」；杂交版
 * 图鉴里多个小鬼变体（钻石 / 骷髅 / 胆小鬼）也标注「速度：快」。
 * 取 1.5 倍 → 20 * 1.5 = 30 世界单位/秒，正好落在 td_zombie.h 已有的
 * 30 档，不引入新数值；相对普通僵尸 17 ≈ 1.76 倍，明显快但没到
 * ZWALK_FAST_MULT(2.436) 那种冲刺。
 *
 * 只认精确名字 ZombieImp（v225 抛出的固定类型）。其它 ZombieImp* 变体
 * 各有专属状态机（云小鬼飞行 / 蜗牛壳 / 投石车 / 矿工挖地…），按 v161
 * 「只认精确名字，别误伤杂交变体」的口径保持表值。 */
#define ZWALK_IMP_MULT  1.5f

static inline int zwalk_is_imp(const char *name) {
    return name && !strcmp(name, "ZombieImp");
}

static inline float zombie_initial_walk_speed(const char *name, float fallback) {
    if (zwalk_is_imp(name))    return fallback * ZWALK_IMP_MULT;
    if (zwalk_is_fast(name))   return fallback * ZWALK_FAST_MULT;
    if (zwalk_is_dancer(name)) return fallback * ZWALK_DANCE_MULT;
    return fallback;
}

/* ---- v-next 个体步速随机量（原版 Zombie.cpp:1110 PickRandomSpeed()）------
 * 基础速度沿用移植版现有定标；个体差异按原版各组范围归一化。
 * 原版 StartWalkAnim() 首句会为**每一只**僵尸调 PickRandomSpeed() 抽一次，
 * 抽完 mVelX 在该次行走周期内恒定：
 *   普通组  RandRangeFloat(0.23, 0.37)  均值 0.30  -> ±23.3%
 *   快速组  RandRangeFloat(0.66, 0.68)  均值 0.67   -> ±1.5%
 *   舞者组  0.45 定值（无随机，伴舞要跟舞王保持队形）
 * 这里给出「相对本组均值」的扰动系数，乘在已定标的 z->speed 上，
 * **不重复乘倍率**。通常在出生时抽签，普通撑杆僵尸落地时切换到普通组重新抽签。
 * ZWALK_VAR_SPAN：1.0 = 原版幅度；调小（如 0.5）= 更轻微。 */
#ifndef ZWALK_VAR_SPAN
#define ZWALK_VAR_SPAN 1.0f
#endif
#define ZWALK_VAR_NORMAL_LO (0.23f / 0.30f)   /* ≈ 0.7667 */
#define ZWALK_VAR_NORMAL_HI (0.37f / 0.30f)   /* ≈ 1.2333 */
#define ZWALK_VAR_FAST_LO   (0.66f / 0.67f)    /* ≈ 0.9851 */
#define ZWALK_VAR_FAST_HI   (0.68f / 0.67f)    /* ≈ 1.0149 */

static inline float zombie_pick_walk_var(const char *name,
                                         float (*random_float)(float, float)) {
    if (zwalk_is_dancer(name) ||
        (name && (!strcmp(name, "ZombieDisco") ||
                  !strcmp(name, "ZombiePogo") ||
                  !strcmp(name, "ZombieYeti") ||
                  !strcmp(name, "ZombieBobsledTeam") ||
                  !strcmp(name, "ZombieYetiBobsledTeam")))) return 1.0f;
    if (!random_float)         return 1.0f;
    float lo = zwalk_is_fast(name) ? ZWALK_VAR_FAST_LO : ZWALK_VAR_NORMAL_LO;
    float hi = zwalk_is_fast(name) ? ZWALK_VAR_FAST_HI : ZWALK_VAR_NORMAL_HI;
    float v = random_float(lo, hi);
    if (v <= 0.0f) return 1.0f;
    return 1.0f + (v - 1.0f) * ZWALK_VAR_SPAN;
}

/* ---- v194：舞王入场太空步（DancingComponent.MoonWalk*）------------------
 * 维护者 2026-11-12：「舞王僵尸入场太空步滑进去特别慢（真的激活了太空步吗？）」。
 * 动画是对的（ZS_DISCO_MOONWALK，27 帧 24fps，精灵镜像），缺的是两处速度：
 *
 *   MoonWalkEntered    sprite.SetAnimation("MoonWalk", loop:true, 0.2)
 *                      sprite.timeScale = timeScale * moonWalkAnimeTimeScale(=2)
 *   MoonWalkProcessing 走的是普通 groundMove，没有额外加速
 *
 * 也就是说**动画 2 倍速，位移是舞者组步速**。本移植两样都没做：动画 1x
 * （27 帧 → 1.125s 一个循环，看着像慢动作），位移是表值 17（普通僵尸步速）。
 *
 * 为什么位移要给到 1.636 × 1.6：
 *   · 1.636 = 旧标尺下舞者组 0.45 / 普通组 0.275（与 ZWALK_DANCE_MULT 同源）；
 *   · 再 ×1.6 是因为本移植的步速标尺整体比原版慢约 1.6 倍
 *     （普通僵尸 17 世界单位/秒 ÷ 格宽 80 ≈ 0.21 格/秒，旧标尺 27.5÷80 ≈ 0.34）。
 *     只乘 1.636 的话，动画翻倍了、人却还在慢慢挪，脚下一格要走两个循环，
 *     仍然不是「滑进去」。乘完 ≈ 2.62，每动画循环位移约 0.3 格，
 *     与原版一致（0.31 格），入场 4 格左右从 19 秒降到约 7 秒。
 * 动画倍率取 moonWalkAnimeTimeScale = 2.0，与 .res 默认值一致。 */
#define ZWALK_MOONWALK_MULT       (ZWALK_DANCE_MULT * 1.6f)
#define ZWALK_MOONWALK_ANIM_MULT  2.0f

static inline float zombie_walk_animation_rate(const char *name, int paper_angry) {
    if (paper_angry) return 3.0f;
    /* v271：小鬼步速 ×1.5 后腿速同比（原版 aAnimRate ∝ mVelX），
     * 否则会出现「走得快却迈慢步」的滑步。 */
    if (zwalk_is_imp(name)) return ZWALK_IMP_MULT;
    if (name && !strcmp(name, "ZombieFootball")) {
        /* 步速由 24.83 提到 41.4 后腿速须同比放大才不滑步
         * （原版 aAnimRate ∝ mVelX）：2.0 * (41.4/24.83) ≈ 3.33。 */
        return 2.0f * zombie_initial_walk_speed(name, ZWALK_BASE_SPEED) / ZFOOTBALL_CALIB;
    }
    /* 撑杆跳助跑的腿速由 zombie_try_pole() 额外补 dt*2（合计 ×3），
     * 这里必须保持 1.0，否则会叠成 ×5.4；跳完 pole_done 后步速已降回
     * 表值，剩下的 1.0 正好配套。 */
    if (name && !strcmp(name, "ZombiePolevaulter")) return 1.0f;
    /* v161：步速提高后腿速同比放大（原版 aAnimRate ∝ mVelX），避免滑步。 */
    if (zwalk_is_fast(name))   return ZWALK_FAST_MULT;
    if (zwalk_is_dancer(name)) return ZWALK_DANCE_MULT;
    return 1.0f;
}
#endif
