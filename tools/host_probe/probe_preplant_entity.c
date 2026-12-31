/* probe_preplant_entity.c —— 预置表实体分类复核（宿主探针，无 PSV 依赖）
 *
 * 预置表 TD_PREPLANTS[] 里存的是原作 PreSpawn.Packet[].Name，一张表混了四类东西：
 *
 *   A. 可种植植物        pb_type_of_name() > 0（在 TD_PLANTS 里，有选卡立绘）
 *   B. 缺立绘的植物      不在 TD_PLANTS 但 TD_PLANT_META 里有（已知数据缺口，只列清单）
 *   C. 占格障碍          在 orig/td_gravestone.h 的 TD_GRAVESTONES 里（宝箱等）
 *   D. 纯角色            白名单（僵王），开局预置不落位
 *
 * 要防的回归：C/D 之外的名字一旦出现，battle_actions 会把它 continue 掉，
 * 格子就变成「空地可种」。第 7 章宝藏岛 4 关的 17 个宝箱最初就是这么丢掉占位的。
 *
 * 编译（宿主，不需要 vitasdk；-I /tmp/hostinc 里放 vita2d/SceLib 桩）：
 *   gcc -O0 -Wall -o /tmp/probe_pp tools/host_probe/probe_preplant_entity.c \
 *       native/src/gameplay/plant_behavior.c native/src/battle/battle_map.c \
 *       -I native/src -I native/src/orig -I native/src/battle -I native/src/gameplay \
 *       -I native/src/rendering -I native/src/animation -I /tmp/hostinc
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "orig/td_preplant.h"
#include "orig/td_plant_meta.h"
#include "orig/td_gravestone.h"
#include "orig/td_levels_data.h"
#include "battle_map.h"
#include "plant_behavior.h"

/* D 类：在 PreSpawn 里出现、但不占格的纯角色。
 * 关底僵王是怪，开局不该在格子上留障碍。新增时在这里加一行。 */
static const char *const NONBLOCKERS[] = { "ZombieBoss" };
#define NONBLOCKER_COUNT ((int)(sizeof(NONBLOCKERS)/sizeof(NONBLOCKERS[0])))

static int failures = 0;

static void report(int cond, const char *fmt, ...) {
	if (cond) return;
	va_list ap;
	va_start(ap, fmt);
	printf("  FAIL: ");
	vprintf(fmt, ap);
	printf("\n");
	va_end(ap);
	failures++;
}

static const TDGravestoneInfo *grave_of(const char *name) {
	for (int i = 0; i < TD_GRAVESTONE_COUNT; i++)
		if (!strcmp(TD_GRAVESTONES[i].name, name)) return &TD_GRAVESTONES[i];
	return NULL;
}

static int in_meta_table(const char *name) {
	if (!name) return 0;
	for (int i = 0; i < TD_META_NAME_COUNT; i++)
		if (!strcmp(TD_META_NAME_INDEX[i].name, name)) return 1;
	return 0;
}

static int is_nonblocker(const char *name) {
	for (int i = 0; i < NONBLOCKER_COUNT; i++)
		if (!strcmp(NONBLOCKERS[i], name)) return 1;
	return 0;
}

static const TowerDefenseLevelConfig *level_of(const char *name) {
	for (int i = 0; i < TD_LEVEL_TABLE_COUNT; i++)
		if (!strcmp(TD_LEVEL_TABLE[i].name, name)) return &TD_LEVEL_TABLE[i];
	return NULL;
}

int main(void) {
	printf("== 预置表：实体分类复核 ==\n");
	printf("TD_PREPLANTS %d 条，占格障碍表 %d 条，元数据全集 %d 条\n\n",
	       TD_PREPLANT_COUNT, TD_GRAVESTONE_COUNT, TD_META_NAME_COUNT);

	int blockers = 0, ignorable = 0, unclassified = 0;
	int stripless_total = 0;
	struct { const char *name; int count; } tally[16];
	int tally_n = 0;

	for (int i = 0; i < TD_PREPLANT_COUNT; i++) {
		const TDPreplant *pp = &TD_PREPLANTS[i];
		if (pb_type_of_name(pp->plant) > 0) continue;      /* A 类 */

		if (in_meta_table(pp->plant)) {                    /* B 类：缺立绘植物 */
			stripless_total++;
			int seen = 0;
			for (int k = 0; k < tally_n; k++)
				if (!strcmp(tally[k].name, pp->plant)) { tally[k].count++; seen = 1; break; }
			if (!seen && tally_n < 16) {
				tally[tally_n].name = pp->plant;
				tally[tally_n].count = 1;
				tally_n++;
			}
			continue;
		}

		const TDGravestoneInfo *gv = grave_of(pp->plant);
		if (gv) {                                          /* C 类：占格障碍 */
			blockers++;
			report(gv->hp > 0.0f, "%s 是占格障碍但 hp=%.0f", gv->name, (double)gv->hp);
			const TowerDefenseLevelConfig *lv = level_of(pp->level);
			report(lv != NULL, "%s 不在关卡表里", pp->level);
			if (lv) {
				int rows = battle_map_row_count(lv);
				report(pp->row >= 0 && pp->row < rows,
				       "%s (%d,%d) 行越界，该图只有 %d 行",
				       pp->level, pp->row, pp->col, rows);
				report(pp->col >= 0 && pp->col < 9,
				       "%s (%d,%d) 列越界", pp->level, pp->row, pp->col);
			}
			continue;
		}

		if (is_nonblocker(pp->plant)) { ignorable++; continue; }   /* D 类 */

		printf("  未分类的预置条目: %-18s @ %s (%d,%d)\n",
		       pp->plant, pp->level, pp->row, pp->col);
		unclassified++;
	}

	printf("分类统计：占格障碍 %d 条，纯角色 %d 条，缺立绘植物 %d 条，未分类 %d 条\n",
	       blockers, ignorable, stripless_total, unclassified);

	/* 占格障碍按名字汇总 */
	printf("\n占格障碍明细（PreSpawn 里出现的）：\n");
	for (int i = 0; i < TD_GRAVESTONE_COUNT; i++) {
		const TDGravestoneInfo *gv = &TD_GRAVESTONES[i];
		int count = 0;
		for (int k = 0; k < TD_PREPLANT_COUNT; k++)
			if (!strcmp(TD_PREPLANTS[k].plant, gv->name)) count++;
		if (!count) continue;
		printf("  %-18s hp=%-7.0f look=%d  预置 %d 条\n",
		       gv->name, (double)gv->hp, gv->look, count);
	}

	if (stripless_total) {
		printf("\n缺选卡立绘的植物（元数据有、TD_PLANTS 没有，预置会被跳过）— %d 条：\n",
		       stripless_total);
		for (int k = 0; k < tally_n; k++)
			printf("  %-22s x%d\n", tally[k].name, tally[k].count);
	}

	/* ---- 断言 ---- */
	report(unclassified == 0,
	       "有 %d 条预置条目既不是植物、也不在占格障碍表/白名单里（会被静默丢弃）",
	       unclassified);
	report(blockers == 17, "PreSpawn 里的占格障碍应为 17 条（金币箱），实际 %d", blockers);
	report(ignorable == 1, "纯角色应为 1 条（僵王），实际 %d", ignorable);

	int gold = 0, gold_levels = 0;
	const char *levels[8];
	int level_n = 0;
	for (int i = 0; i < TD_PREPLANT_COUNT; i++) {
		if (strcmp(TD_PREPLANTS[i].plant, "ChestCoinGold")) continue;
		gold++;
		int seen = 0;
		for (int k = 0; k < level_n; k++)
			if (!strcmp(levels[k], TD_PREPLANTS[i].level)) { seen = 1; break; }
		if (!seen && level_n < 8) levels[level_n++] = TD_PREPLANTS[i].level;
	}
	gold_levels = level_n;
	report(gold == 17, "ChestCoinGold 应为 17 个（Ch7 Level7_7/9/13/18），实际 %d", gold);
	report(gold_levels == 4, "ChestCoinGold 应分布在 4 关，实际 %d 关", gold_levels);

	printf("\n结果：%s（%d 处断言失败）\n", failures ? "FAIL" : "PASS", failures);
	return failures ? 1 : 0;
}
