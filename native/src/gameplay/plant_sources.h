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

/* v380（用户）：已下线、不再向玩家开放的植物（当前仅 VIPNutBowling）。
 * 图鉴 / 选卡 / 解锁判定一律当不存在。 */
int plant_is_hidden(const char *name);

/* v384（用户）：狭义原版植物（原版植物 49 株 + 坚果保龄球），
 * 供选卡「原版」页 / 模仿者灰层 / 原版卡槽共用同一判定。 */
int plant_is_narrow_original(const char *name);

/* v389（用户）：底座类植物（花盆 / 莲叶 / 盛水陶盆家族），
 * 供「底座卡槽」的入选 / 过滤判定。 */
int plant_is_base(const char *name);

/* 1 = 这株植物在初始 / 冒险 / 挑战 / 戴夫 / 商店任一渠道有登记。 */
int plant_has_source(const char *name);

/* v386（用户 2026-12-31）：「只会随机出冒险模式和挑战模式里能获得的卡」。
 * 1 = 这株植物在**冒险侧**（初始 / 冒险关卡奖励 / 戴夫关卡奖励 / 戴夫原版
 * 整批）或**挑战侧**（挑战关 Packet 奖励）任一渠道有登记 —— 商店货架 /
 * Packet 货架植物卡**不算**。坚果模仿者的变身池用这一口径过滤。 */
int plant_has_advchallenge_source(const char *name);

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
