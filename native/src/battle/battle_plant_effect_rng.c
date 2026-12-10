/* 战斗植物特效共享的确定性 LCG。
 * 曾由 spike_randf / blower_rain_setup 同时更新的 s_spike_rng 统一在此拥有。
 * 宝石炸弹、黄油忧郁菇与仙人三叶草必须使用同一状态：拆成两份 RNG
 * 会改变既有帧的消耗顺序和可复现结果。不要在关卡切换时额外重置：
 * 原实现只有静态初始化，没有 per-level reset。 */
#include "battle_plant_effect_rng.h"

static unsigned s_spike_rng = 0x1B7F3D2Eu;

unsigned battle_plant_effect_rng_next(void) {
    s_spike_rng = s_spike_rng * 1664525u + 1013904223u;
    return s_spike_rng;
}

float battle_plant_effect_randf(float lo, float hi) {
    unsigned state = battle_plant_effect_rng_next();
    float t = (float)(state >> 8) / (float)0x00FFFFFFu;
    return lo + (hi - lo) * t;
}
