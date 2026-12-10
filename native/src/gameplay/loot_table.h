/* loot_table.h —— 掉落表（v201）
 *
 * 这一层只做两件事：
 *   1) 用数据描述「哪个来源、掉什么、权重多少」；
 *   2) 给一个随机数，抽出一条结果。
 *
 * 它**不碰**实体池、渲染、音效、存档，也不知道 Coin / Packet / zen 的存在。
 * 那些在 battle/battle_loot.c（生成实体）和 battle/battle_world.c（入账）里。
 *
 * 为什么单独抽一层：
 *   僵尸死亡、墓碑吞噬、宝箱、砸罐子……掉落来源会越来越多，概率也各不相同。
 *   如果每个调用点各写一段 `rnd() % N` + if-else，改一次概率要翻好几个文件，
 *   而且很容易把两张表的百分比抄串。现在新增一种掉落物 = 在 LootKind 加个
 *   枚举值 + 在某张表加一行；调整概率只动 weight 一个数字。
 *
 * 纯函数、无外部依赖，可以脱离 Vita 直接编译跑回归（见 pc/ 的用法约定）。
 */
#ifndef LOOT_TABLE_H
#define LOOT_TABLE_H

/* 掉落物种类 —— 只描述「是什么」，不含数量/面值。
 * 面值与结算规则在 battle_world.c 的 grant 里按 kind 分派。 */
enum {
    LOOT_NONE = 0,        /* 空手：这次不掉东西（权重项，不是错误） */
    LOOT_COIN_SILVER,     /* 银币 */
    LOOT_COIN_GOLD,       /* 金币 */
    LOOT_COIN_DIAMOND,    /* 钻石 */
    LOOT_CHOCOLATE,       /* 巧克力（禅境花园加速道具） */
    LOOT_ZEN_PLANT        /* 禅境花园盆栽（payload 指定品种，-1 = 随机） */
};

typedef struct {
    unsigned char  kind;     /* LOOT_* */
    unsigned short weight;   /* 相对权重；写 0 等于保留这一行但不参与抽取 */
    short          payload;  /* LOOT_ZEN_PLANT：TD_PLANTS 的 1-based type；-1 = 随机 */
} LootEntry;

typedef struct {
    const char *name;            /* 调试/日志用，不参与逻辑 */
    const LootEntry *items;
    int count;
} LootTable;

/* 权重总和（每次现算：表最多几十项，没必要缓存，也就不会忘记同步）。 */
unsigned loot_table_total(const LootTable *table);

/* roll 必须落在 0..total-1；越界或表为空返回 NULL（调用方按「不掉」处理）。 */
const LootEntry *loot_table_pick(const LootTable *table, unsigned roll);

/* 任取一个无符号数，内部对它取模；调用方不用先知道 total。 */
const LootEntry *loot_table_roll(const LootTable *table, unsigned r);

/* ---- 内置表 ----
 * 声明为 extern 而不是头文件里的 static 表：两张表会被 battle 与工具多处引用，
 * 放头文件里每个 TU 都会复制一份，改一处忘一处。 */
extern const LootTable LOOT_TABLE_ZOMBIE_DEATH;   /* 僵尸死亡 */
extern const LootTable LOOT_TABLE_FAT_GOLD_DEATH; /* 财主僵尸死亡（必掉一枚货币） */
extern const LootTable LOOT_TABLE_GRAVE_EATEN;    /* 墓碑被吞噬 */

#endif /* LOOT_TABLE_H */
