/* battle_loot.h —— 掉落表的战场侧执行器（v201）
 *
 * 分工：
 *   gameplay/loot_table.*   「掉什么、概率多少」的纯数据 + 抽取
 *   battle/battle_loot.*    把抽到的那一条变成场上的实体
 *   battle/battle_world.c   捡到之后怎么入账（battle_world_grant_coin）
 *
 * 这样概率调整不用碰战斗代码，加新掉落物也不用碰概率表。
 */
#ifndef BATTLE_LOOT_H
#define BATTLE_LOOT_H

#include "battle_internal.h"
#include "gameplay/loot_table.h"

/* 掷一张表并在 (x, y) 生成结果。roll 由调用方给，用哪个随机源由调用点决定
 * （战斗内是 g.rng_state 那条 LCG，保证与其它随机行为共用同一条序列）。
 * 返回 1 = 真的生成了东西；0 = 空手 / 池满 / 品种解析失败。 */
int battle_loot_drop(Game *world, const LootTable *table, float x, float y, unsigned roll);

/* 生成一条已知结果（表里 payload 为 -1 的禅境盆栽会用 roll 现挑品种）。 */
int battle_loot_spawn(Game *world, const LootEntry *entry, float x, float y, unsigned roll);

/* 禅境可养植物白名单里随机取一个 type（1-based）；池子为空返回 0。
 * 单独暴露是为了让"盆栽掉什么品种"可回归（同 roll 必得同一株）。 */
int battle_loot_zen_seed(unsigned roll);

#endif /* BATTLE_LOOT_H */
