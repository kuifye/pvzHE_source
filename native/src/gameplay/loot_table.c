#include <stddef.h>   /* NULL：本文件原来直接用 NULL 却没包含，独立编译会报未声明 */

#include "loot_table.h"

/* ==================== 僵尸死亡 ====================
 * 前四项权重直接沿用杂交版 pck 的
 *   Asset/Config/FallingObject/ZombieDeathFallingObject.tres
 *   weightItem = [ empty 539, CoinSilver 50, CoinGold 10, Diamond 1 ]
 * 这张表原先写死在 battle_internal.h 的 COIN_DROP_* 宏里（v122），
 * v201 挪到这里，原宏保留给旧调用点/回归脚本，两者数值必须一致。
 *
 * v201 新增两项（维护者要求「僵尸死亡也要小概率掉巧克力、禅境花园植物」）：
 *   巧克力 weight 4、禅境盆栽 weight 3（v234：维护者要求把盆栽提到 0.5%）。
 * 相对于 607 的总权重：
 *   空 88.8% / 银 8.24% / 金 1.65% / 钻 0.165% / 巧克力 0.66% / 盆栽 0.494%
 *
 * 盆栽从 1 提到 3：weight 只有整数，1/605=0.165% 是这张表最小的一档，
 * 提到 3/607=0.494%，四舍五入就是维护者要的 0.5%。
 * 参考原版 Board::DropLootPiece 的 aDropHit=Rand(30000)、
 * aPottedPlantChance=12（冒险非首轮 24、生存无尽 3），即 0.01%~0.08%；
 * 移植版这边刻意放得比原作宽松很多 —— 温室盆栽是长期收集向的内容，
 * 按原作概率一局几千只僵尸才出一盆，手感接近"不存在"。
 * 真正的稀有度还叠了一层：app 只在「禅境已激活 && 温室有空盆」时才开闸
 * （battle_loot_spawn 的 zen_loot_enabled），园子满了根本不掉。
 * 把某个 weight 改成 0 就等于关掉那一项；想让某样东西更容易掉，只改这一行。 */
static const LootEntry kZombieDeath[] = {
    { LOOT_NONE,          539,  0 },
    { LOOT_COIN_SILVER,    50,  0 },
    { LOOT_COIN_GOLD,      10,  0 },
    { LOOT_COIN_DIAMOND,    1,  0 },
    { LOOT_CHOCOLATE,       4,  0 },
    { LOOT_ZEN_PLANT,       3, -1 },   /* -1 = 从禅境可养白名单里随机 */
};
const LootTable LOOT_TABLE_ZOMBIE_DEATH = {
    "ZombieDeath", kZombieDeath, (int)(sizeof(kZombieDeath) / sizeof(kZombieDeath[0]))
};

/* ==================== 财主僵尸死亡（v300） ====================
 * 财主原本挂着「入场后每 3 秒向前抛一枚随机货币」，等于无限刷钱，已整个去掉。
 * 现在只剩死亡时必掉一枚货币：银 70% / 金 29.5% / 钻 0.5%。
 * 这张表没有 LOOT_NONE 行 —— 财主死了必须给钱。
 * 分母 1000，钻石正好 5/1000 = 0.5%。 */
static const LootEntry kFatGoldDeath[] = {
    { LOOT_COIN_SILVER,  700, 0 },
    { LOOT_COIN_GOLD,    295, 0 },
    { LOOT_COIN_DIAMOND,   5, 0 },
};
const LootTable LOOT_TABLE_FAT_GOLD_DEATH = {
    "FatGoldDeath", kFatGoldDeath,
    (int)(sizeof(kFatGoldDeath) / sizeof(kFatGoldDeath[0]))
};

/* ==================== 墓碑被吞噬 ====================
 * 维护者要求：所有「墓碑吞噬类」植物吃掉墓碑后**必掉**一枚银币或金币。
 * 所以这张表没有 LOOT_NONE 行 —— 抽到什么都得给点东西。
 * 85 : 15 ≈ 银 85% / 金 15%，期望面值 0.85*2 + 0.15*10 = 3.2 金币。
 *
 * 要按植物区分（比如「宝藏吞噬者」给得更肥），加一张同样结构的表即可：
 *   static const LootEntry kGraveTreasure[] = { {LOOT_COIN_GOLD,60,0}, ... };
 *   const LootTable LOOT_TABLE_GRAVE_TREASURE = { "GraveTreasure", ... };
 * 调用点把表指针换掉就行，抽取逻辑一个字都不用改。 */
static const LootEntry kGraveEaten[] = {
    { LOOT_COIN_SILVER, 85, 0 },
    { LOOT_COIN_GOLD,   15, 0 },
};
const LootTable LOOT_TABLE_GRAVE_EATEN = {
    "GraveEaten", kGraveEaten, (int)(sizeof(kGraveEaten) / sizeof(kGraveEaten[0]))
};

/* ==================== 抽取 ==================== */

unsigned loot_table_total(const LootTable *table) {
    unsigned total = 0;
    if (!table || !table->items) return 0;
    for (int i = 0; i < table->count; ++i) total += table->items[i].weight;
    return total;
}

const LootEntry *loot_table_pick(const LootTable *table, unsigned roll) {
    if (!table || !table->items || table->count <= 0) return NULL;
    for (int i = 0; i < table->count; ++i) {
        unsigned w = table->items[i].weight;
        if (w == 0) continue;          /* 禁用行：既不占区间，也不会被选中 */
        if (roll < w) return &table->items[i];
        roll -= w;
    }
    return NULL;                       /* roll 越界 */
}

const LootEntry *loot_table_roll(const LootTable *table, unsigned r) {
    unsigned total = loot_table_total(table);
    if (total == 0) return NULL;
    return loot_table_pick(table, r % total);
}
