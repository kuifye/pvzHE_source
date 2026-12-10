#ifndef BATTLE_PLANT_EFFECT_RNG_H
#define BATTLE_PLANT_EFFECT_RNG_H
/* 单一共享随机序列：刺雨、宝石炸弹、黄油忧郁菇等均消费此状态。
 * next 只推进一轮；randf 也恰好推进一轮。 */
unsigned battle_plant_effect_rng_next(void);
float battle_plant_effect_randf(float lo, float hi);
#endif
