#include "battle_loot.h"
#include "battle_world.h"
#include "battle_map.h"    /* v260：按关卡主题（昼夜/屋顶/水池）过滤掉落品种 */
#include "plant_behavior.h"

/* ==================== 禅境盆栽的品种池 ====================
 * 原版 PvZ 的禅境花园只收「普通可养」的植物，迷你游戏/关卡专属植物进不去。
 * 这里用 saveName 白名单而不是 type 常量：TD_PLANTS 每次重跑生成器都可能
 * 整体挪位，写死下标会在下次换表时指向别的植物。
 * 第一次用到时翻译成 type 并缓存；表里不存在的名字直接跳过（不报错），
 * 所以删除/改名某个植物不会牵连掉落模块。 */
static const char *const kZenSeedNames[] = {
    /* v260 修正拼写：这张表是照原版 PvZ 的 saveName 抄的，而杂交版 TD_PLANTS
     * 的写法不一样，pb_type_of_name() 又是严格 strcmp —— 查不到就静默跳过。
     * 结果 39 个名字里只有 27 个真正进了池子（豌豆射手、向日葵、坚果、双发、
     * 三线、高坚果、玉米投手、猫尾草、缠绕海草、磁力菇全漏），已逐个按
     * TD_PLANTS 的 cnName 核对后改正。注意两个容易搞反的：
     *   - 杂交版 PlantPeaShooter    = 双发射手（原版 Repeater 位）
     *     杂交版 PlantPeaShooterSingle = 豌豆射手（原版 Peashooter 位）
     *   - PlantMagnetsShroom（多一个 s）= 磁力菇，见 orig/td_award_descriptions.h
     * 唯一留空的是「地刺」（原版 Spikeweed）：杂交版只有地刺王 PlantSpikeRock
     * 和一堆变体，没有普通地刺，不拿别的植物顶替。 */
    "PlantPeaShooterSingle", "PlantSunFlower",  "PlantCherryBomb",  "PlantWallnut",
    "PlantPotatoMine",   "PlantSnowPea",     "PlantChomper",     "PlantPeaShooter",
    "PlantPuffShroom",   "PlantSunShroom",   "PlantFumeShroom",  "PlantGravebuster",
    "PlantHypnoShroom",  "PlantScaredyShroom","PlantIceShroom",  "PlantDoomShroom",
    "PlantLilyPad",      "PlantSquash",      "PlantThreePeater", "PlantTanglekelp",
    "PlantJalapeno",     "PlantTorchwood",   "PlantTallnut",
    "PlantSeaShroom",    "PlantCactus",      "PlantSplitPea",    "PlantStarfruit",
    "PlantPumpkin",      "PlantMagnetsShroom", "PlantCabbagepult", "PlantCornpult",
    "PlantGarlic",       "PlantUmbrellaleaf", "PlantMelonpult",
    "PlantGatlingPea",   "PlantCatTail",     "PlantWinterMelon", "PlantGoldMagnet",
    /* v202：金盏花不在这里 —— 原作 ZenGarden::PickRandomSeedType() 明确排除
     * SEED_MARIGOLD（金盏花只能从戴夫商店买），排掉免得礼盒开出买断货。 */
};

static int s_zen_seed[64];
static int s_zen_seed_count = -1;   /* -1 = 还没初始化过 */

static void zen_seed_pool_init(void) {
    if (s_zen_seed_count >= 0) return;
    int n = 0;
    const int cap = (int)(sizeof(s_zen_seed) / sizeof(s_zen_seed[0]));
    const int total = (int)(sizeof(kZenSeedNames) / sizeof(kZenSeedNames[0]));
    for (int i = 0; i < total && n < cap; ++i) {
        int t = pb_type_of_name(kZenSeedNames[i]);
        if (t > 0 && t <= TD_PLANT_COUNT) s_zen_seed[n++] = t;
    }
    s_zen_seed_count = n;
}

/* ==================== v260：掉落品种跟关卡主题走 ====================
 * 用户口径（2026-11-13）：「掉落的植物和当前主题有关，比如蘑菇只有夜晚掉，
 * 投手屋顶掉，水生植物带水的才掉。」
 *
 * 做法：把白名单按植物自身属性分成三类标签，再按当前这关激活了哪些主题
 * 取**并集**——夜里带水的关（后院夜）既能掉蘑菇也能掉水生，屋顶关只掉投手；
 * 三种都不沾的白天草坪只掉「普通系」（非蘑菇、非水生、非投手）。
 *
 * 三个标签全部取自现有数据，不另维护名单（换表不用改这里）：
 *   夜晚 = saveName 含 "Shroom"      （与 zen_model.c::zen_is_nocturnal 同一条规则）
 *   水生 = gridMask 的 WATER 位      （与 zen_model.c::zen_is_aquatic 同一条规则）
 *   投手 = TD_AF_LOB 能力位           （原作 lob 弹道；杂交表里冬西瓜也算）
 * 之所以在这里重写一遍而不是调 zen_is_*：战斗层**不认识** zen 模块
 * （见 battle_internal.h 里 loot_zen_credit 的说明，反向依赖会把 PC 侧
 * 只编 battle_world.c 的回归测试拖进 zen 的链接依赖）。
 *
 * 主题池为空时（数据表里这一主题一株都没解析出来）退回整池：
 * 宁可这次掉落不按主题，也不能凭空吃掉一次该有的礼盒。 */
#define ZEN_DROP_THEME_NIGHT 1u
#define ZEN_DROP_THEME_ROOF  2u
#define ZEN_DROP_THEME_WATER 4u
#define ZEN_DROP_THEME_PLAIN 8u

static unsigned zen_drop_theme_mask(void) {
    unsigned m = 0;
    if (g_level) {
        if (battle_map_is_night(g_level)) m |= ZEN_DROP_THEME_NIGHT;
        if (battle_map_is_roof(g_level)) m |= ZEN_DROP_THEME_ROOF;
        if (battle_map_pool_rows(g_level) != 0) m |= ZEN_DROP_THEME_WATER;
    }
    return m ? m : ZEN_DROP_THEME_PLAIN;   /* 三种都不沾 = 白天草坪 */
}

static int zen_seed_in_theme(int type, unsigned mask) {
    const TowerDefensePlantRow *plant = &TD_PLANTS[type - 1];
    const char *name = plant->saveName;
    int shroom = name && strstr(name, "Shroom") != NULL;
    int water  = (plant->gridMask & (1 << 3)) != 0;
    int pult   = (plant->flags & TD_AF_LOB) != 0;
    if ((mask & ZEN_DROP_THEME_NIGHT) && shroom) return 1;
    if ((mask & ZEN_DROP_THEME_WATER) && water)  return 1;
    if ((mask & ZEN_DROP_THEME_ROOF)  && pult)   return 1;
    if ((mask & ZEN_DROP_THEME_PLAIN) && !shroom && !water && !pult) return 1;
    return 0;
}

/* 从白名单里挑一个符合当前关卡主题的品种。roll 由调用方给（同一次掉落的
 * 随机数），同一 roll 在同一关内结果稳定，方便复现。 */
int battle_loot_zen_seed(unsigned roll) {
    zen_seed_pool_init();
    if (s_zen_seed_count <= 0) return 0;
    const int cap = (int)(sizeof(s_zen_seed) / sizeof(s_zen_seed[0]));
    int pick[64];
    int n = 0;
    unsigned mask = zen_drop_theme_mask();
    for (int i = 0; i < s_zen_seed_count && n < cap; ++i)
        if (zen_seed_in_theme(s_zen_seed[i], mask)) pick[n++] = s_zen_seed[i];
    if (n <= 0)   /* 主题池空 -> 退回整池，别吞掉这次掉落 */
        for (int i = 0; i < s_zen_seed_count && n < cap; ++i) pick[n++] = s_zen_seed[i];
    if (n <= 0) return 0;
    return pick[roll % (unsigned)n];
}

/* 掉落池是否还有空位。池满时宁可让这次掉落"没发生"（调用方据此不播成功音），
 * 也不要写进一个正在用的槽位。 */
static int loot_slot_free(const Game *world) {
    for (int i = 0; i < COIN_POOL_MAX; ++i)
        if (!world->coins[i].used) return 1;
    return 0;
}

int battle_loot_spawn(Game *world, const LootEntry *entry, float x, float y, unsigned roll) {
    if (!world || !entry) return 0;
    if (entry->kind == LOOT_NONE) return 0;
    if (!loot_slot_free(world)) return 0;

    switch (entry->kind) {
    case LOOT_COIN_SILVER:
        battle_world_spawn_coin(world, x, y, COIN_KIND_SILVER, COIN_VALUE_SILVER);
        return 1;
    case LOOT_COIN_GOLD:
        battle_world_spawn_coin(world, x, y, COIN_KIND_GOLD, COIN_VALUE_GOLD);
        return 1;
    case LOOT_COIN_DIAMOND:
        battle_world_spawn_coin(world, x, y, COIN_KIND_DIAMOND, COIN_VALUE_DIAMOND);
        return 1;
    case LOOT_CHOCOLATE:
        /* value 给 1：巧克力是"一件道具"，不吃面值；渲染/入账都按 kind 走。 */
        battle_world_spawn_loot(world, x, y, COIN_KIND_CHOCOLATE, 1, 0);
        return 1;
    case LOOT_ZEN_PLANT: {
        /* v202：禅境没激活、或温室已经满了，就不掉礼盒 —— 原版
         * ZenGarden::CanDropPottedPlantLoot() 为假时 aPottedPlantChance 直接是 0，
         * 连这一个空礼盒都不该出现在战场上。 */
        if (!world->zen_loot_enabled) return 0;
        int seed = entry->payload > 0 ? (int)entry->payload : battle_loot_zen_seed(roll);
        if (seed <= 0) return 0;
        battle_world_spawn_loot(world, x, y, COIN_KIND_ZEN_PLANT, 0, seed);
        return 1;
    }
    default:
        break;
    }
    return 0;
}

int battle_loot_drop(Game *world, const LootTable *table, float x, float y, unsigned roll) {
    const LootEntry *entry = loot_table_roll(table, roll);
    return battle_loot_spawn(world, entry, x, y, roll);
}
