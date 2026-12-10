#ifndef PLANT_SOURCES_H
#define PLANT_SOURCES_H
/* v317：植物「玩家能不能拿到」的静态登记 —— 种子雨 / 传送带卡池过滤的唯一口径。
 *
 * 用户口径（2026-11-15）：
 *   「让种子雨、传送带之类的池子，限定在只可能拿到能在冒险、挑战或者
 *     商店里买到的植物。」「猫砂盆之类底座可以留着。」
 *
 * 为什么不能用 app_plant_unlocked()：那个函数带玩家进度（通关记录 / 购买
 * 记录）。卡池必须与进度无关 —— 否则新手进关会因为没解锁而抽不到卡。
 * 这里只看**数据表登记**：某株植物在任一渠道有登记，池子就允许出现。
 */
typedef struct { const char *level, *plant; } PlantRewardPair;

/* 1 = 这株植物在初始 / 冒险 / 挑战 / 戴夫 / 商店任一渠道有登记。 */
int plant_has_source(const char *name);

/* 1 = 底座类（花盆 / 莲叶 / 陶盆 …：占的是莲叶或花盆槽位）。
 * 它们是种植载体，不是玩家的收藏卡 —— 池子可以直接发，不要求拥有。 */
int plant_is_base_holder(const char *name);

/* 卡池成员合法性 = 有获取途径 ∪ 底座 ∪ Zombie*（魅惑僵尸卡，不是植物）。
 * rain_rules.c / conveyor_rules.c 的池子过滤统一调这一个。 */
int pool_plant_allowed(const char *name);

/* ---- 戴夫关卡奖励 / 商店紫卡：app.c 与卡池过滤共用同一份数据 ---- */
const PlantRewardPair *plant_dave_rewards(int *count);
const char *const *plant_dave_original_plants(int *count);
int plant_is_shop_only(const char *name);

#endif
