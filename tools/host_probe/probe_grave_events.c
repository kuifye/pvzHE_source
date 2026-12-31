/* probe_grave_events.c —— 波次墓碑事件表复核（纯数据探针）
 *
 * 只 include 生成表，不需要编译任何 .c，用来卡住 gen_grave_tables.py 的产物：
 *
 *   1. td_gravestone.h             16 种占格障碍（名字 -> hp + 外观）
 *   2. td_grave_events.h           250 条 GravestoneCreateRandom 事件
 *   3. td_grave_zombie_events.h    65 条 GravestoneSpawnZombie 事件（v83）
 *
 * 检查项：
 *   - 事件里出现的每个障碍名都能在障碍表里查到（否则运行时静默跳过）
 *   - 冒僵尸事件里每个僵尸名都能在 td_zombie.h 里查到
 *   - 矩形 (x0,y0)-(x1,y1) 落在 9 列 × 5 行内且 x0<=x1、y0<=y1
 *   - num 合理（1..GRAVE_POOL_MAX），name_count 在各自上限内
 *   - 每关的 wave 下标单调不减（生成器按 (level,wave) 排序，运行时可提前 break）
 *   - 总数 / 覆盖关卡数固定
 *
 * 编译：
 *   gcc -O0 -Wall -o /tmp/probe_ge tools/host_probe/probe_grave_events.c \
 *       -I native/src -I native/src/orig
 */
#include <stdio.h>
#include <string.h>

#include "orig/td_gravestone.h"
#include "orig/td_grave_events.h"
#include "orig/td_grave_zombie_events.h"
#include "orig/td_zombie.h"

static int failures = 0;

static void report(int cond, const char *msg, const char *detail) {
	if (cond) return;
	printf("  FAIL: %s%s%s\n", msg, detail ? " " : "", detail ? detail : "");
	failures++;
}

static const TDGravestoneInfo *grave_of(const char *name) {
	for (int i = 0; i < TD_GRAVESTONE_COUNT; i++)
		if (!strcmp(TD_GRAVESTONES[i].name, name)) return &TD_GRAVESTONES[i];
	return NULL;
}

static const TowerDefenseZombieDef *zombie_of(const char *name) {
	for (int i = 0; i < TD_ZOMBIE_DEF_COUNT; i++)
		if (!strcmp(TD_ZOMBIE_DEFS[i].name, name)) return &TD_ZOMBIE_DEFS[i];
	return NULL;
}

int main(void) {
	printf("== 波次墓碑事件表复核 ==\n");
	printf("障碍表 %d 条，生成事件 %d 条，冒僵尸事件 %d 条\n\n",
	       TD_GRAVESTONE_COUNT, TD_GRAVE_EVENT_COUNT, TD_GRAVE_ZOMBIE_EVENT_COUNT);

	/* ---- 障碍表自身 ---- */
	printf("占格障碍表：\n");
	for (int i = 0; i < TD_GRAVESTONE_COUNT; i++) {
		const TDGravestoneInfo *g = &TD_GRAVESTONES[i];
		const char *look = "?";
		switch (g->look) {
		case TD_GRAVE_LOOK_STONE:      look = "石牌"; break;
		case TD_GRAVE_LOOK_RUNE:       look = "符文石"; break;
		case TD_GRAVE_LOOK_CHEST_COIN: look = "银箱"; break;
		case TD_GRAVE_LOOK_CHEST_GOLD: look = "金箱"; break;
		}
		printf("  %-26s hp=%-7.0f %s\n", g->name, (double)g->hp, look);
		report(g->hp > 0.0f, "障碍 hp 必须为正:", g->name);
		if (i > 0) report(strcmp(TD_GRAVESTONES[i - 1].name, g->name) < 0,
		                  "障碍表未按名字升序:", g->name);
	}

	/* ---- 生成事件表 ---- */
	const char *last_level = NULL;
	int last_wave = -1;
	int level_count = 0, ch7_events = 0, ch7_levels = 0;
	const char *ch7_last = NULL;
	int total_num = 0;

	for (int i = 0; i < TD_GRAVE_EVENT_COUNT; i++) {
		const TDGraveEvent *ev = &TD_GRAVE_EVENTS[i];
		char buf[128];

		if (!last_level || strcmp(last_level, ev->level)) {
			level_count++;
			last_level = ev->level;
			last_wave = -1;
		} else {
			snprintf(buf, sizeof(buf), "%s wave%d", ev->level, ev->wave);
			report((int)ev->wave >= last_wave, "同一关的 wave 下标必须不减:", buf);
		}
		last_wave = ev->wave;

		report(ev->name_count >= 1 && ev->name_count <= 4, "name_count 越界:", ev->level);
		for (int k = 0; k < ev->name_count && k < 4; k++) {
			report(ev->names[k] != NULL, "候选名为空:", ev->level);
			if (ev->names[k]) report(grave_of(ev->names[k]) != NULL,
			                         "候选名不在障碍表里:", ev->names[k]);
		}

		snprintf(buf, sizeof(buf), "%s wave%d rect(%d,%d)-(%d,%d)",
		         ev->level, ev->wave, ev->x0, ev->y0, ev->x1, ev->y1);
		report(ev->x0 >= 1 && ev->x1 <= 9 && ev->x0 <= ev->x1, "列区间非法:", buf);
		report(ev->y0 >= 1 && ev->y1 <= 5 && ev->y0 <= ev->y1, "行区间非法:", buf);

		report(ev->num >= 1 && ev->num <= 32, "num 越界:", buf);
		total_num += ev->num;

		if (!strncmp(ev->level, "Level7_", 7)) {
			ch7_events++;
			if (!ch7_last || strcmp(ch7_last, ev->level)) {
				ch7_levels++;
				ch7_last = ev->level;
			}
		}
	}

	printf("\n生成事件统计：%d 条，覆盖 %d 关，累计要生成 %d 个障碍\n",
	       TD_GRAVE_EVENT_COUNT, level_count, total_num);
	printf("第 7 章：%d 条事件，覆盖 %d 关\n", ch7_events, ch7_levels);

	report(TD_GRAVE_EVENT_COUNT == 250, "生成事件总数应为 250，实际见上", NULL);
	report(level_count == 50, "生成事件覆盖关卡数应为 50，实际见上", NULL);
	report(ch7_levels == 16, "第 7 章应有 16 关带墓碑事件，实际见上", NULL);

	/* ---- v83：冒僵尸事件表 ---- */
	printf("\n冒僵尸事件（GravestoneSpawnZombie）：\n");
	const char *zlast_level = NULL;
	int zlast_wave = -1, zlevel_count = 0, ztotal = 0;
	int znames_seen = 0;
	const char *seen[32];

	for (int i = 0; i < TD_GRAVE_ZOMBIE_EVENT_COUNT; i++) {
		const TDGraveZombieEvent *ev = &TD_GRAVE_ZOMBIE_EVENTS[i];
		char buf[128];

		if (!zlast_level || strcmp(zlast_level, ev->level)) {
			zlevel_count++;
			zlast_level = ev->level;
			zlast_wave = -1;
		} else {
			snprintf(buf, sizeof(buf), "%s wave%d", ev->level, ev->wave);
			report((int)ev->wave >= zlast_wave, "冒僵尸事件 wave 下标必须不减:", buf);
		}
		zlast_wave = ev->wave;

		report(ev->name_count >= 1 && ev->name_count <= 6, "僵尸候选数越界:", ev->level);
		report(ev->num >= 1 && ev->num <= 32, "冒僵尸 num 越界:", ev->level);
		ztotal += ev->num;
		for (int k = 0; k < ev->name_count && k < 6; k++) {
			report(ev->names[k] != NULL, "僵尸候选名为空:", ev->level);
			if (!ev->names[k]) continue;
			report(zombie_of(ev->names[k]) != NULL,
			       "僵尸名不在 td_zombie.h 里:", ev->names[k]);
			int known = 0;
			for (int j = 0; j < znames_seen; j++)
				if (!strcmp(seen[j], ev->names[k])) known = 1;
			if (!known && znames_seen < 32) seen[znames_seen++] = ev->names[k];
		}
	}
	printf("  %d 条事件，覆盖 %d 关，累计冒出 %d 只僵尸，%d 种候选\n",
	       TD_GRAVE_ZOMBIE_EVENT_COUNT, zlevel_count, ztotal, znames_seen);
	for (int i = 0; i < znames_seen; i++) printf("    %s\n", seen[i]);

	report(TD_GRAVE_ZOMBIE_EVENT_COUNT == 65, "冒僵尸事件总数应为 65，实际见上", NULL);
	report(zlevel_count == 21, "冒僵尸事件覆盖关卡数应为 21，实际见上", NULL);
	report(znames_seen == 12, "冒僵尸候选应有 12 种，实际见上", NULL);

	printf("\n结果：%s（%d 处断言失败）\n", failures ? "FAIL" : "PASS", failures);
	return failures ? 1 : 0;
}
