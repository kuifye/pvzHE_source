/* v317：植物获取途径登记表 + 卡池成员合法性判定。 *
 * 用户口径（2026-11-15）：「把所有种子雨、传送带关卡里面可能出现的
 * 坚果保龄球之类的植物都去掉。让种子雨、传送带之类的池子，限定在
 * 只可能拿到能在冒险、挑战或者商店里买到的植物。」
 * 追加两条边界（同一天，用户原话）：
 *   ·「猫砂盆之类底座可以留着。」
 *   ·「1-5 和小游戏里的坚果保龄球关，本来就是特殊关卡，除外。」（见 conveyor_rules.c）
 *
 * 登记渠道与 app_plant_unlocked() 的放行口逐条对齐：
 *   ① PLANT_UNLOCK_INITIAL   初始植物           （orig/td_plant_unlocks.h）
 *   ② PLANT_UNLOCK_REWARDS   冒险关卡奖励       （同上）
 *   ③ CHALLENGE_REWARDS      挑战关 Packet 奖励 （orig/td_challenge_levels.h）
 *   ④ DAVE_REWARDS           戴夫关卡奖励（第三章）
 *   ⑤ DAVE_ORIGINAL_PLANTS   Dave3_09 通关后整批原版植物
 *   ⑥ plant_is_shop_only    原版货架专属植物
 *   ⑦ Packet 货架买断制植物卡（shop_packet_plant_index）
 *   ⑧ 原版货架植物卡        （shop_orig_plant_index）
 *
 * ④⑤⑥ 原先写死在 app.c 里（static），本文件接管后 app.c 改为调访问器 ——
 * 两边共用一份数据，以后加卡不会只改一处、另一处漏掉。
 */
#include <string.h>
#include "plant_sources.h"
#include "orig/td_plant.h"
#include "orig/td_plant_unlocks.h"
#include "orig/td_challenge_levels.h"
#include "shop_rules.h"

/* 网格槽位类型：与 gameplay/plant_behavior.h 的 TD_GRID_LILYPAD(5) /
 * TD_GRID_POT(6) 同值。这里不 include plant_behavior.h —— 它会拖进
 * battle_internal.h 整条战斗依赖链，规则层用不到。 */
#define PS_GRID_LILYPAD 5
#define PS_GRID_POT     6

/* 独立关卡 ID 保证旧第三章的通关记录不会误触发新奖励。
 * v286（维护者 2026-11-14）：第三章奖励按新清单调整 ——
 *   3-5 西瓜坚果 → 小猫向日葵（西瓜坚果移到 6-1）
 *   3-6 小喷菇   → 骄阳仙人掌（小喷菇改由 2-3 附带发放）
 *   3-8 发忧郁菇投手和大喷菇，忧郁菇在戴夫商店购买
 *   3-10 豌豆睡莲 + 骄阳睡莲（普通睡莲一对）
 * 同一关多条 = 一关发多张卡，奖励页会一页页翻。
 * v288：3-4 由寒冰仙人掌改为骄阳豌豆射手；寒冰仙人掌移到第六章 6-19。
 * v290：全表去重 —— 同一株植物只在**玩家进度最早**的那一关发一次。
 * v292：3-2 重新发奖励 —— 磁力土豆雷（由 2-8 次卡移来）。 */
static const PlantRewardPair DAVE_REWARDS[] = {
    {"Dave3_01","PlantCactus"},
    {"Dave3_01","PlantSunBean"},          /* 3-1  阳光豆（v375 用户加） */
    {"Dave3_01","PlantSnowCornpult"},     /* 3-1  寒冰投射手（v375 用户加） */
    {"Dave3_02","PlantMagnetMine"},         /* 3-2  磁力土豆雷（由 2-8 次卡移来，v292） */
    {"Dave3_02","PlantHypnoBean"},        /* 3-2  魅惑咖啡豆（v375 用户加） */
    {"Dave3_03","PlantNutpult"}, {"Dave3_04","PlantSunPeashooter"},
    {"Dave3_05","PlantCatFlower"}, {"Dave3_06","PlantSunCactus"},
    {"Dave3_07","PlantSunpult"},
    {"Dave3_08","PlantGloompult"}, {"Dave3_08","PlantFumeShroom"},
    {"Dave3_09","PlantSunFlower"}, /* Token card for the existing original-plant bundle. */
    {"Dave3_10","PlantPeaLilyPad"}, {"Dave3_10","PlantSunPad"}
};
static const char *const DAVE_ORIGINAL_PLANTS[] = {
    "PlantPeaShooterSingle","PlantSunFlower","PlantCherryBomb","PlantWallnut",
    "PlantPotatoMine","PlantSnowPea","PlantChomper","PlantPeaShooter",
    "PlantPuffShroom","PlantSunShroomO","PlantFumeShroom","PlantGravebuster",
    "PlantHypnoShroom","PlantScaredyShroom","PlantIceShroom","PlantDoomShroom",
    "PlantLilyPad","PlantSquash","PlantTanglekelp","PlantTallnut","PlantThreePeater",
    "PlantJalapeno","PlantCaltrop","PlantTorchwood","PlantSeaShroom","PlantPlantern",
    "PlantCactus","PlantBlover","PlantSplitPea","PlantStarfruit","PlantPumpkin",
    "PlantMagnetsShroom","PlantCabbagepult","PlantPot","PlantCornpult","PlantCoffeebean",
    "PlantGarlic","PlantMarigold","PlantUmbrellaleaf","PlantMelonpult"
};
/* v380（用户）：VIPNutBowling 不要了 —— 隐藏（不再出现在图鉴 / 选卡 / 卡池）。 */
int plant_is_hidden(const char *name) {
    return name && !strcmp(name, "PlantVIPNutBowling");
}

/* v384（用户）：狭义原版植物。原来这段判定写死在 scene_pick.c；
 * 原版卡槽要同时被选卡界面 / 存档恢复 / app.c 的卡组整理使用，收到这里一份。
 * 口径：PacketBank 的 OriginalPlant 包里标 Original 的 49 株，
 *       外加坚果保龄球（WallnutBowling 小游戏的原版卡）。 */
typedef struct { const char *bank, *category, *name; } PacketCategoryEntry;
#include "orig/td_packet_categories.h"
#include "packet_extra.h"

static int s_narrow_orig_flag[TD_PLANT_COUNT];
static int s_narrow_orig_ready;

/* v389（用户）：底座类植物（花盆 / 莲叶 / 盛水陶盆家族）——「底座卡槽」
 * 只收这一族。判据用显式名单而不用 gridMask 位掩码：豆类花盆（豌豆花盆 /
 * 机枪花盆等）全都是“盆上长功能”的底座，而 gridMask 位混着地形信息，
 * 名单口径稳定、不会把土豆（Potato）这类名字撞进来。 */
static const char *const PLANT_BASE_NAMES[] = {
    /* 花盆族 */
    "PlantPot",          /* 花盆 */
    "PlantWaterPot",     /* 盛水陶盆（水盆） */
    "PlantPotQX",        /* 全息投影花盆 */
    "PlantSunPot",       /* 阳光花盆 */
    "PlantPotGarlic",    /* 大蒜花盆 */
    "PlantPotSpike",     /* 地刺花盆 */
    "PlantPeaPot",       /* 豌豆花盆 */
    "PlantGatlingPot",   /* 机枪花盆 */
    "PlantHypnoPot",     /* 魅惑花盆 */
    "PlantMedicPot",     /* 治愈花盆 */
    "PlantChomperPot",   /* 大嘴花盆 */
    "PlantPuffPot",      /* 小喷菇花盆 */
    "PlantCatPot",       /* 猫尾花盆 */
    "PlantPotSale",      /* 花盆甩卖 */
    "PlantPotVampire",   /* 吸血花盆 */
    "PlantLilyPot",      /* 花盆睡莲（盆/莲双底座） */
    /* 莲叶族 */
    "PlantLilyPad",      /* 睡莲 */
    "PlantLilyPadMagic", /* 魔法睡莲 */
    "PlantPeaLilyPad",   /* 豌豆睡莲 */
    "PlantSunPad",       /* 骄阳睡莲 */
    "PlantLilyLeaf",     /* 莲叶叶面 */
};

int plant_is_base(const char *name) {
    if (!name || !*name) return 0;
    for (unsigned i = 0; i < sizeof(PLANT_BASE_NAMES)/sizeof(PLANT_BASE_NAMES[0]); ++i)
        if (!strcmp(name, PLANT_BASE_NAMES[i])) return 1;
    return 0;
}

int plant_is_narrow_original(const char *name) {
    if (!name || !*name) return 0;
    if (!s_narrow_orig_ready) {
        s_narrow_orig_ready = 1;
        memset(s_narrow_orig_flag, 0, sizeof(s_narrow_orig_flag));
        for (int i = 0; i < PACKET_ALL_COUNT; ++i) {
            const PacketCategoryEntry *e = packet_entry_at(i);
            if (!e || strcmp(e->bank, "OriginalPlant") || strcmp(e->category, "Original")) continue;
            for (int k = 0; k < TD_PLANT_COUNT; ++k)
                if (!strcmp(TD_PLANTS[k].saveName, e->name)) { s_narrow_orig_flag[k] = 1; break; }
        }
        for (int k = 0; k < TD_PLANT_COUNT; ++k)
            if (!strcmp(TD_PLANTS[k].saveName, "PlantWallnutBowling")) s_narrow_orig_flag[k] = 1;
    }
    for (int k = 0; k < TD_PLANT_COUNT; ++k)
        if (!strcmp(TD_PLANTS[k].saveName, name)) return s_narrow_orig_flag[k];
    return 0;
}

/* 原版货架的植物卡都由戴夫商店独占，直接使用货架配置。 */
int plant_is_shop_only(const char *name) {
    return shop_orig_plant_index(name) >= 0;
}

const PlantRewardPair *plant_dave_rewards(int *count) {
    if (count) *count = (int)(sizeof(DAVE_REWARDS)/sizeof(DAVE_REWARDS[0]));
    return DAVE_REWARDS;
}

const char *const *plant_dave_original_plants(int *count) {
    if (count) *count = (int)(sizeof(DAVE_ORIGINAL_PLANTS)/sizeof(DAVE_ORIGINAL_PLANTS[0]));
    return DAVE_ORIGINAL_PLANTS;
}

int plant_has_source(const char *name) {
    if (!name || !*name) return 0;
    /* GiftDave6 礼物关的骄阳阳光菇：app_plant_unlocked() 里的老特例，这里同步，
     * 否则它会因为「表里没登记」被卡池过滤误删（小游戏种子雨池里有它）。 */
    if (!strcmp(name, "PlantJalaSunShroom")) return 1;
    for (unsigned i=0;i<sizeof(PLANT_UNLOCK_INITIAL)/sizeof(PLANT_UNLOCK_INITIAL[0]);++i)
        if (!strcmp(name, PLANT_UNLOCK_INITIAL[i])) return 1;
    for (unsigned i=0;i<sizeof(PLANT_UNLOCK_REWARDS)/sizeof(PLANT_UNLOCK_REWARDS[0]);++i)
        if (!strcmp(name, PLANT_UNLOCK_REWARDS[i].plant)) return 1;
    for (int i=0;i<CHALLENGE_REWARD_COUNT;++i)
        if (CHALLENGE_REWARDS[i].plant[0] && !strcmp(name, CHALLENGE_REWARDS[i].plant)) return 1;
    for (unsigned i=0;i<sizeof(DAVE_REWARDS)/sizeof(DAVE_REWARDS[0]);++i)
        if (!strcmp(name, DAVE_REWARDS[i].plant)) return 1;
    for (unsigned i=0;i<sizeof(DAVE_ORIGINAL_PLANTS)/sizeof(DAVE_ORIGINAL_PLANTS[0]);++i)
        if (!strcmp(name, DAVE_ORIGINAL_PLANTS[i])) return 1;
    if (plant_is_shop_only(name)) return 1;
    if (shop_packet_plant_index(name) >= 0) return 1;
    if (shop_orig_plant_index(name) >= 0) return 1;
    return 0;
}

/* v386：冒险侧 + 挑战侧渠道（不含商店货架）。渠道清单与 plant_has_source
 * 的 ①-⑤ 逐条对齐；⑥⑦⑧（原版货架 / Packet 货架 / 原版货架植物卡）明确
 * 排除 —— 用户口径：「只会随机出冒险模式和挑战模式里能获得的卡」。 */
int plant_has_advchallenge_source(const char *name) {
    if (!name || !*name) return 0;
    for (unsigned i=0;i<sizeof(PLANT_UNLOCK_INITIAL)/sizeof(PLANT_UNLOCK_INITIAL[0]);++i)
        if (!strcmp(name, PLANT_UNLOCK_INITIAL[i])) return 1;
    for (unsigned i=0;i<sizeof(PLANT_UNLOCK_REWARDS)/sizeof(PLANT_UNLOCK_REWARDS[0]);++i)
        if (!strcmp(name, PLANT_UNLOCK_REWARDS[i].plant)) return 1;
    for (int i=0;i<CHALLENGE_REWARD_COUNT;++i)
        if (CHALLENGE_REWARDS[i].plant[0] && !strcmp(name, CHALLENGE_REWARDS[i].plant)) return 1;
    for (unsigned i=0;i<sizeof(DAVE_REWARDS)/sizeof(DAVE_REWARDS[0]);++i)
        if (!strcmp(name, DAVE_REWARDS[i].plant)) return 1;
    for (unsigned i=0;i<sizeof(DAVE_ORIGINAL_PLANTS)/sizeof(DAVE_ORIGINAL_PLANTS[0]);++i)
        if (!strcmp(name, DAVE_ORIGINAL_PLANTS[i])) return 1;
    return 0;
}

int plant_is_base_holder(const char *name) {
    if (!name || !*name) return 0;
    for (int i=0;i<TD_PLANT_COUNT;++i) {
        if (strcmp(name, TD_PLANTS[i].saveName)) continue;
        return TD_PLANTS[i].gridOverride == PS_GRID_LILYPAD ||
               TD_PLANTS[i].gridOverride == PS_GRID_POT;
    }
    return 0;
}

int pool_plant_allowed(const char *name) {
    if (!name || !*name) return 0;
    /* Zombie* 是魅惑僵尸卡，由 battle_world 解码成友军单位，不在植物表里
     * （既有口径见 rain_rules.c::rain_level_supported）。 */
    if (name[0] == 'Z') return 1;
    return plant_has_source(name) || plant_is_base_holder(name);
}
