/* battle_hit_flash.h —— 受击闪亮（Hit Flash）的纯逻辑层
 *
 * 用户 2026-11-09：把铲子悬停那套「高光发亮」复用到植物 / 僵尸受击，
 * 用来表示「这个单位正在挨打」，要求轻微。
 *
 * 三份源码的口径：
 *  原版 XPLAT Lawn/Zombie.cpp:9374/9478/9513
 *      mJustGotShotCounter = 25;                  (100fps -> 0.25s)
 *    :6032-6041 / :6591-6596 / :6848-6850 绘制时
 *      aGrayness = mJustGotShotCounter * 10;     (峰值 250/255 ≈ 0.98x)
 *      SetDrawMode(DRAWMODE_ADDITIVE) + SetColorizeImages(true)
 *      -> **同一张精灵再画一遍、加法混合、灰阶线性淡出**
 *    植物侧 Plant.cpp:885 mEatenFlashCountdown = 25,
 *      :3336-3338 aGrayness = ClampInt(countdown*3, 0, 255)（峰值 75/255 ≈ 0.29x）
 *  杂交版 HitFlashComponent.cs:157/199
 *      Bright(init=0.5, rise=0.5, duration=0.2) / White(0.5, 0, 0.2)
 *    HurtComponent.cs:223-234 ApplyFeedback(flash=true)
 *      damageFlash ? owner.White(0.5,0,0.2) : owner.Bright()
 *    ShaderEffectComponent.cs:517 ApplyBrightness()
 *      SetRenderColorMultiplier(1 + strength)   -> 0.5 即 1.5x 亮度
 *    TowerDefenseBattleFeatureGlove.cs:280 铲子高光也是 shovelCharacter.Bright()
 *      —— 所以「铲子预览」和「受击」在原作里本来就是同一套 shader 参数。
 *
 * 移植版取值：vita2d 的 tint 是 0..1 乘法，和 v143 铲子高光一样用
 * 「同一张精灵再画一遍 + 加法混合」等价实现 1+strength。峰值刻意压到
 * 0.42x（低于铲子/杂交版的 0.5x、远低于原版僵尸的 0.98x，更接近原版
 * 植物的 0.29x），时长 0.20s 取杂交版；线性淡出，与原版/杂交版一致。
 * 想更明显/更淡只改 HIT_FLASH_PEAK 一个数。
 *
 * 这里只放状态推进与强度，不碰渲染 API；tint 由 battle_render.c 生成。
 */
#ifndef BATTLE_HIT_FLASH_H
#define BATTLE_HIT_FLASH_H

#define HIT_FLASH_SEC   0.20f  /* 杂交版 duration=0.2s / 原版 25 帧=0.25s */
#define HIT_FLASH_PEAK  0.42f  /* 加法混合峰值倍率（铲子高光 = 0.5f） */

/* 触发：原版用 max(mJustGotShotCounter, 25)，连续挨打不重启计时，
 * 也不会被后来的小伤害缩短 —— 表现就是「持续挨打 = 持续微亮」。 */
static inline void hit_flash_trigger(float *t) {
    if (*t < HIT_FLASH_SEC) *t = HIT_FLASH_SEC;
}

/* 每帧推进。用真实 dt（不是关卡加速后的 zdt）：这是视觉反馈，
 * 不该随 Chess timeScale / 小僵尸步频一起变速。 */
static inline void hit_flash_tick(float *t, float dt) {
    if (*t > 0.0f) {
        *t -= dt;
        if (*t < 0.0f) *t = 0.0f;
    }
}

/* 当前亮度倍率 0..HIT_FLASH_PEAK，线性淡出。 */
static inline float hit_flash_strength(float t) {
    if (t <= 0.0f) return 0.0f;
    float k = t / HIT_FLASH_SEC;
    if (k > 1.0f) k = 1.0f;
    return HIT_FLASH_PEAK * k;
}

#endif /* BATTLE_HIT_FLASH_H */
