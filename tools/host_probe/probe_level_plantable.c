/* 宿主探针：逐关卡核对「种植条件是否把这一关锁死」。
 *
 * 编译（仓库根目录，需要假的 vita2d.h，见 probe_plant_cond.c 的编译说明）：
 *   gcc -O0 -ffunction-sections -Wl,--gc-sections -o /tmp/probe_lv \
 *       tools/host_probe/probe_level_plantable.c native/src/gameplay/plant_behavior.c \
 *       native/src/battle/battle_map.c \
 *       -I native/src -I native/src/orig -I native/src/battle \
 *       -I native/src/gameplay -I native/src/rendering -I native/src/animation -I /tmp/hostinc
 *
 * 背景：v78 引入「格位种植条件」后，屋顶瓦片必须先放花盆、水面必须先放莲叶，
 * 于是「直接可种格数 == 0」不再是异常。整片水池关本来就靠莲叶/水面植物开局
 * （例：Level10_11 的卡组只有一张 PlantLilyPadMagic），全瓦片关靠预置花盆开局。
 * 真正会坏掉的情况只有一类：
 *
 *   A. 地形死锁：该关所有格子的条件掩码按位或为 0（全场都是废墟坑之类）。
 *
 * 「该关保底卡一张都种不下去」不在此列，因为 PacketBank.Value 是**保底卡**
 * 而不是完整卡组——scene_pick.c 的 apply_locked_cards() 把这几张前置进卡组，
 * 其余从已解锁卡池随机补足。所以保底卡用不了只是可疑，不等于这关没救。
 * 这类情况单独统计成告警，不判 FAIL。
 *
 * 判据（不再按格数拍脑袋）：
 *   1. 取关卡种子卡组：优先 LEVEL_SEEDBANK_META 的显式卡组；
 *      显式卡组为空（多数主线关走 GeneralPlant 分类卡包，卡池由选卡界面随机给）
 *      时只做地形检查——因为 GeneralPlant 里花盆/莲叶本身就在，水面/瓦片天然可解。
 *   2. 把全场格位条件掩码按位或，得到该关能接受的落点集合。
 *   3. 显式卡组：任一张卡的条件掩码与落点集合有交集即可；
 *      花盆/莲叶本身就是卡，它们与瓦片/水面的交集天然非空，
 *      所以「先放花盆再种普通植物」这种两步走也被覆盖。
 *
 * 另单独统计「卡组引用了 TD_PLANTS 里不存在的卡名」——这些卡在选卡界面会被
 * 静默丢弃（scene_pick.c 的 missing_locked），属于数据缺口而非地形问题，
 * 所以只列清单、不计入 FAIL。
 */
#include <stdio.h>
#include <string.h>

#include "battle_map.h"
#include "plant_behavior.h"

/* 这两个生成表要求先声明元素类型（与 scene_pick.c 的用法一致）。 */
typedef struct { const char *bank, *category, *name; } PacketCategoryEntry;
typedef struct { const char *level, *method; const char *const *cards; int count; } LevelSeedBankMeta;

#include "orig/td_levels_data.h"
#include "orig/td_preplant.h"
#include "orig/td_packet_categories.h"
#include "orig/td_level_seedbank.h"

#define PROBE_NORMAL_COND (MAP_COND_GRASS | MAP_COND_POT | MAP_COND_LILYPAD) /* 22 */
#define PROBE_MAX_MISS   64

static const LevelSeedBankMeta *find_meta(const char *level) {
	if (!level) return NULL;
	for (unsigned i = 0; i < sizeof(LEVEL_SEEDBANK_META) / sizeof(LEVEL_SEEDBANK_META[0]); i++)
		if (!strcmp(LEVEL_SEEDBANK_META[i].level, level)) return &LEVEL_SEEDBANK_META[i];
	return NULL;
}

/* 该关「所有格子的条件掩码」按位或；顺带统计各类格子数量。 */
static unsigned collect_field(const TowerDefenseLevelConfig *lv, int *rows_out,
                             int *grass, int *water, int *brick, int *dead) {
	int rows = battle_map_row_count(lv);
	unsigned field = 0;
	*grass = *water = *brick = *dead = 0;
	for (int r = 0; r < rows; r++) {
		for (int c = 0; c < COLS; c++) {
			unsigned cond = battle_map_cell_condition(lv, r, c);
			field |= cond;
			if (cond & MAP_COND_WATER) (*water)++;
			else if (cond & MAP_COND_ROOF) (*brick)++;
			else if (cond & PROBE_NORMAL_COND) (*grass)++;
			else (*dead)++;
		}
	}
	*rows_out = rows;
	return field;
}

static const char *miss_list[PROBE_MAX_MISS];
static int miss_n;

static void note_missing(const char *card) {
	if (!card) return;
	for (int i = 0; i < miss_n; i++) if (!strcmp(miss_list[i], card)) return;
	if (miss_n < PROBE_MAX_MISS) miss_list[miss_n++] = card;
}

int main(void) {
	int terrain_deadlock = 0, guaranteed_unusable = 0;
	int substrate_only = 0, no_explicit = 0, conveyor = 0;
	int miss_levels = 0;

	printf("=== 逐关卡「种植条件是否会锁死这一关」核对 ===\n");
	printf("  %-16s %-24s %3s %4s %4s %4s %4s %5s %s\n",
	       "关卡", "地图", "行", "草", "水", "瓦", "废墟", "可用卡", "判定");

	for (int i = 0; i < TD_LEVEL_TABLE_COUNT; i++) {
		const TowerDefenseLevelConfig *lv = &TD_LEVEL_TABLE[i];
		int rows, grass, water, brick, dead;
		unsigned field = collect_field(lv, &rows, &grass, &water, &brick, &dead);

		int deadlock_terrain = (field == 0);
		if (deadlock_terrain) terrain_deadlock++;

		const LevelSeedBankMeta *meta = find_meta(lv->name);
		int has_cards = meta && meta->count > 0 && meta->cards;
		int is_conveyor = meta && meta->method && !strcmp(meta->method, "Conveyor");

		if (is_conveyor && !has_cards) { conveyor++; continue; }
		if (!has_cards) no_explicit++;
		if (grass == 0 && !deadlock_terrain) substrate_only++;

		int playable = 0, miss_here = 0, verdict_dead = 0;

		if (has_cards) {
			for (int k = 0; k < meta->count; k++) {
				const char *card = meta->cards[k];
				int type = pb_type_of_name(card);
				if (type <= 0) { miss_here++; note_missing(card); continue; }
				if (pb_is_floating(type)) { playable++; continue; }   /* 漂浮只看空中层 */
				if (pb_plant_condition(type) & field) playable++;
			}
			if (playable == 0) { verdict_dead = 1; guaranteed_unusable++; }
		} else {
			/* 无显式卡组：GeneralPlant 卡池含花盆/莲叶，故只要还有草地或水面或瓦片就算可解。 */
			if (grass + water + brick == 0) { verdict_dead = 1; guaranteed_unusable++; }
			playable = grass + water + brick > 0 ? -1 : 0;   /* -1 = 未逐卡核算 */
		}

		if (miss_here) miss_levels++;

		/* 只打印异常关与少量抽样，避免刷屏 */
		if (verdict_dead || deadlock_terrain || i < 10) {
			if (playable < 0)
				printf("  %-16s %-24s %3d %4d %4d %4d %4d %5s %s\n",
				       lv->name, lv->map ? lv->map : "(null)", rows,
				       grass, water, brick, dead, "分类",
				       deadlock_terrain ? "<== 地形死锁" :
				       verdict_dead ? "<== 保底卡种不下(告警)" : "ok");
			else
				printf("  %-16s %-24s %3d %4d %4d %4d %4d %3d/%-2d %s\n",
				       lv->name, lv->map ? lv->map : "(null)", rows,
				       grass, water, brick, dead, playable, meta->count,
				       deadlock_terrain ? "<== 地形死锁" :
				       verdict_dead ? "<== 保底卡种不下(告警)" : "ok");
		}
	}

	printf("\n共 %d 关：显式卡组 %d 关，走分类卡包 %d 关，传送带 %d 关。\n",
	       TD_LEVEL_TABLE_COUNT, TD_LEVEL_TABLE_COUNT - no_explicit - conveyor,
	       no_explicit, conveyor);
	printf("直接可种格为 0（须靠花盆/莲叶/水面植物开局）%d 关。\n", substrate_only);
	printf("地形死锁 %d 关；保底卡一张都种不下（告警，卡池仍会补别的卡）%d 关。\n",
	       terrain_deadlock, guaranteed_unusable);

	if (miss_n) {
		printf("\n数据缺口：卡组引用了 TD_PLANTS 里不存在的卡 %d 张（涉及 %d 关，"
		       "会被选卡界面静默丢弃，需从 TD_PLANT_META 补录）：\n", miss_n, miss_levels);
		for (int i = 0; i < miss_n; i++) printf("    %s\n", miss_list[i]);
	} else {
		printf("\n卡组引用的卡名全部能在 TD_PLANTS 里找到。\n");
	}

	int bad = terrain_deadlock;
	printf("\n结果：%s（地形死锁 %d 关；数据缺口 %d 张卡、保底卡告警 %d 关均不计入判定）\n",
	       bad ? "FAIL" : "PASS", bad, miss_n, guaranteed_unusable);
	return bad ? 1 : 0;
}
