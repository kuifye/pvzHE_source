/* battle_garlic.h —— 大蒜驱赶的三段演出状态机（v82 / v13x，仅依赖标准 C）
 *
 * 原作依据（resources/pvz_src/）：
 *
 *   TowerDefensePlantGarlic.cs —— 触发点与「啃一口」的伤害：
 *     _Ready():  instance.invincibleHurt = true       // 只免疫普通伤害
 *     AttackDeal(character, type, num):
 *       case "Eat":   SkipInvincibleHurt(Mathf.Max(10.0, num));  // 绕过无敌，
 *                                        // 这一口至少给大蒜掉 10 血
 *                     character.Garlic();            // 啃完才被熏换行
 *       case "Smash"/"Chomp": Destroy();             // 砸/吞直接毁蒜，不换行
 *     v82 只看了 invincibleHurt 就注释成「被啃不结算伤害」，是误读：
 *     SkipInvincibleHurt 恰恰是绕过它、把啃的这一口结算掉（见
 *     TowerDefenseCharacterInstance.cs:1360 BypassInvincibility）。
 *     所以原作是「走到植物前 → 啃一口（有伤害、有 Chomp 音）→ 恶心反应」。
 *
 *   GarlicComponent.cs —— Garlic() -> GarlicAsync():
 *     isGarlic = true; SendStateEvent("ToGarlic")    // 反应：原地站住
 *     await WaitDelayAsync(reactionDelay = 0.5s)
 *     AudioPlay("Yuck"); ApplyGrossoutVisual(zombie) // 把 Zombie_head.png 换成
 *         grossoutTexture（uid://bbidqxovk4j7y = ZombieHeadGrossout.png，绿脸吐舌）
 *         并关闭 garlicFliters，持续 grossoutDuration = 0.5s
 *     RestoreGrossoutVisual(); zombie.Walk(); await ChangeLine()
 *   —— 注意 Yuck 是在 reactionDelay 走完、绿脸出现那一刻播，不是触发瞬间。
 *
 *   ChangeLine():
 *     dir = ResolveMoveDirection()（gridPos 1-based：第 1 行必向下、最后一行必向上，
 *           中间行按 moveDownChance=0.5 随机）
 *     zombie.gridPos.Y += dir                        // 逻辑行在 tween 起点就改
 *     CreateTween().SetEase(EASE_IN_OUT=2).SetTrans(TRANS_LINEAR=0)
 *       TweenMethod(SetLogicalGlobalPositionY, y, y + gridSize.Y*dir, 1.0s)
 *     影子 / 携带单位一起 tween
 *
 * 移植版此前（v75）只有 `move_t = 1.0f`，一秒倒数结束直接 `z->row = move_row`：
 * 视觉上瞬间跳行，既没有「走过去」也没有「被熏」演出。v82 把三段时序收敛成
 * 一个可独立编译的小状态机：
 *   phase 1 REACTION  0.5s  不移动、不推进走路帧
 *             └ 开头 0.2s 是「啃一口」子段（garlic_biting）：播 Eat，结算一口伤害
 *   phase 2 GROSSOUT  0.5s  渲染层画绿脸 / 蒜味臭气，入口播 Yuck
 *   phase 3 CHANGE    1.0s  播 Walk、x 继续向左、y 按 ease-in-out 跨一行
 *   结束                     cooldown 0.5s 内不再触发（原作 _garlicRunning/isGarlic 守卫）
 *
 * 「啃一口」做成 REACTION 内部的子段而不是新 phase：三段总时长与 phase 编号
 * 保持不变，tools/verify_v82.py 的 F/G 组逐帧时间线（2.0s）与 host probe
 * 仍然逐点吻合；逻辑层只多一个入口事件，动画由渲染层按 garlic_biting() 播。
 *
 * 为什么状态机单独放头文件：host probe（tools/host_probe/probe_garlic.c）
 * 只 include 本文件就能把 2 秒时间线完整跑一遍，不必拖进 vita2d / battle_internal.h。
 * 渲染层读 phase / move_t / t 画插值与特效，逻辑层只调 garlic_step()。
 */
#ifndef BATTLE_GARLIC_H
#define BATTLE_GARLIC_H

/* GarlicComponentDefinition.cs 的导出默认值；pck 里没有覆盖这些字段的 .res。 */
#define GARLIC_REACTION_SEC  0.5f
#define GARLIC_GROSSOUT_SEC  0.5f
#define GARLIC_CHANGE_SEC    1.0f
#define GARLIC_COOLDOWN_SEC  0.5f
#define GARLIC_TOTAL_SEC     (GARLIC_REACTION_SEC + GARLIC_GROSSOUT_SEC + GARLIC_CHANGE_SEC)

/* 「啃一口」子段时长（REACTION 内，不改变总时间线）与一口伤害。
 * 伤害取 Mathf.Max(10.0, num) 的净效果：移植版啃食是 dps*dt 连续结算，
 * 单次 num 远小于 10，所以原作每口实际就是固定 10 点、能逐步把大蒜啃死。 */
#define GARLIC_BITE_SEC      0.2f
#define GARLIC_BITE_DAMAGE  10.0f

#define GARLIC_PHASE_NONE     0
#define GARLIC_PHASE_REACTION 1
#define GARLIC_PHASE_GROSSOUT 2
#define GARLIC_PHASE_CHANGE   3

typedef struct {
    int   phase;      /* GARLIC_PHASE_* */
    float t;          /* 当前段已播秒数 */
    float move_t;     /* CHANGE 段剩余秒数；渲染插值用 */
    float cooldown;   /* 演出结束后的再触发冷却 */
    int   from_row;   /* 视觉插值起点行（0-based） */
    int   move_row;   /* 目标行（0-based） */
    int   src_col;    /* 触发大蒜所在列，臭气从这儿飘出来 */
    int   src_row;    /* 触发大蒜所在行 */
    int   yuck_pending; /* 跨入 GROSSOUT 时置 1，逻辑层消费一次播 "Yuck" */
} GarlicState;

static inline float garlic_phase_duration(int phase) {
    if (phase == GARLIC_PHASE_REACTION) return GARLIC_REACTION_SEC;
    if (phase == GARLIC_PHASE_GROSSOUT) return GARLIC_GROSSOUT_SEC;
    if (phase == GARLIC_PHASE_CHANGE)   return GARLIC_CHANGE_SEC;
    return 0.0f;
}

static inline float garlic_clamp01(float t) {
    if (t < 0.0f) return 0.0f;
    if (t > 1.0f) return 1.0f;
    return t;
}

/* changeLineEase = EASE_IN_OUT(2)、changeLineTransition = TRANS_LINEAR(0)。
 * Godot 的 Tween 先用 ease 归一化时间再跑 transition，TRANS_LINEAR 下就是
 * smoothstep：两端速度为 0，中间最快，视觉上是「起步—走过去—收住」。 */
static inline float garlic_ease(float t) {
    t = garlic_clamp01(t);
    return t * t * (3.0f - 2.0f * t);
}

/* 「啃一口」子段：REACTION 开头 0.2 秒。原作这一口发生在 Garlic() 之前
 * （Eat 动画的 AttackDeal 事件里），所以必须在演出最前面，且不能被摇晃/
 * 臭气覆盖。渲染层据此播 ZS_EAT；逻辑层在它的入口结算一口伤害 + Chomp 音。
 * 不新增 phase、不改 garlic_step 的时间线，v82 的逐帧回归仍然成立。
 * 必须定义在 garlic_wobble 之前（C 没有后置声明的隐式函数）。 */
static inline int garlic_biting(const GarlicState *g) {
    return g && g->phase == GARLIC_PHASE_REACTION && g->t < GARLIC_BITE_SEC;
}

/* CHANGE 段的垂直进度（0=还在起始行，1=到目标行）；其它段恒 0。 */
static inline float garlic_progress(const GarlicState *g) {
    if (!g || g->phase != GARLIC_PHASE_CHANGE) return 0.0f;
    return garlic_ease(1.0f - g->move_t / GARLIC_CHANGE_SEC);
}

/* 整段演出已播秒数，供臭气粒子做随时间飘散的相位。 */
static inline float garlic_elapsed(const GarlicState *g) {
    if (!g) return 0.0f;
    if (g->phase == GARLIC_PHASE_REACTION) return g->t;
    if (g->phase == GARLIC_PHASE_GROSSOUT) return GARLIC_REACTION_SEC + g->t;
    if (g->phase == GARLIC_PHASE_CHANGE)
        return GARLIC_REACTION_SEC + GARLIC_GROSSOUT_SEC + g->t;
    return 0.0f;
}

/* 反应 / 被熏两段的左右摇晃，[-1,1] 三角波（不依赖 math.h）。
 * v171：维护者要求去掉「反复抖动」，只保留「啃一口 -> 恶心脸 -> 换行」。
 * 函数保留为恒 0，渲染层两处调用不用各改一遍；返回 0 后僵尸在
 * REACTION/GROSSOUT 两段完全站定。 */
static inline float garlic_wobble(const GarlicState *g) {
    (void)g;
    return 0.0f;
}

static inline int  garlic_active(const GarlicState *g) { return g && g->phase != GARLIC_PHASE_NONE; }
static inline int  garlic_can_trigger(const GarlicState *g) {
    return g && g->phase == GARLIC_PHASE_NONE && g->cooldown <= 0.0f;
}

static inline void garlic_abort(GarlicState *g) {
    if (!g) return;
    g->phase = GARLIC_PHASE_NONE;
    g->t = 0.0f;
    g->move_t = 0.0f;
    g->cooldown = 0.0f;
    g->yuck_pending = 0;
}

static inline void garlic_trigger(GarlicState *g, int from_row, int to_row,
                                 int src_col, int src_row) {
    if (!g) return;
    g->phase    = GARLIC_PHASE_REACTION;
    g->t        = 0.0f;
    g->move_t   = GARLIC_CHANGE_SEC;
    g->cooldown = 0.0f;
    g->from_row = from_row;
    g->move_row = to_row;
    g->src_col  = src_col;
    g->src_row  = src_row;
    g->yuck_pending = 0;
}

/* 推进一帧。row/x/anim 由调用方传入（Zombie 的对应字段）：
 *   - REACTION / GROSSOUT：三者都不动，僵尸原地僵住；
 *   - CHANGE：播 Walk（anim 前进）、继续向左走（x 减）、逻辑行已是目标行；
 *   - 结束：清状态、留 0.5s 冷却。
 * 返回 1 = 本帧被演出独占（调用方应停止后续啃食/索敌逻辑）。
 * 用 while 把 dt 分摊到各段，掉帧（dt > 0.5s）也不会跳过整段演出。 */
static inline int garlic_step(GarlicState *g, float dt, int *row,
                              float *x, float *anim, float spd) {
    if (!g) return 0;
    if (!g->phase) {
        if (g->cooldown > 0.0f) {
            g->cooldown -= dt;
            if (g->cooldown < 0.0f) g->cooldown = 0.0f;
        }
        return 0;
    }
    if (dt <= 0.0f) return 1;

    float left = dt;
    for (int guard = 0; left > 0.000001f && g->phase && guard < 8; ++guard) {
        float dur  = garlic_phase_duration(g->phase);
        float step = dur - g->t;
        if (step > left) step = left;
        if (step < 0.0f) step = 0.0f;
        if (g->phase == GARLIC_PHASE_CHANGE) {
            if (anim) *anim += step;
            if (x)    *x -= spd * step;
            g->move_t -= step;
        }
        g->t += step;
        left -= step;
        if (g->t + 0.000001f >= dur) {
            if (g->phase == GARLIC_PHASE_REACTION) {
                /* 原作 AudioPlay(reactionAudio="Yuck") 在 reactionDelay 走完、
                 * ApplyGrossoutVisual 的同一刻。状态机不依赖音频层，只置标志，
                 * 由 zombie_try_garlic() 消费一次（掉帧跨多段也不会漏播）。 */
                g->phase = GARLIC_PHASE_GROSSOUT;
                g->t = 0.0f;
                g->yuck_pending = 1;
            } else if (g->phase == GARLIC_PHASE_GROSSOUT) {
                g->phase  = GARLIC_PHASE_CHANGE;
                g->t      = 0.0f;
                g->move_t = GARLIC_CHANGE_SEC;
                if (row) *row = g->move_row;   /* 原作 tween 起点改 gridPos.Y */
            } else {
                g->phase    = GARLIC_PHASE_NONE;
                g->t        = 0.0f;
                g->move_t   = 0.0f;
                g->cooldown = GARLIC_COOLDOWN_SEC;
                if (row) *row = g->move_row;
            }
        }
    }
    return 1;
}

#endif /* BATTLE_GARLIC_H */
