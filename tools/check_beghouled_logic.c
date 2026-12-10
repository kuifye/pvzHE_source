/* check_beghouled_logic.c —— 宝石迷阵纯逻辑的 PC 端单元测试。
 *
 * 构建机上运行（临时产物全部落在 /tmp，不写 NAS、不做 Vita 构建）：
 *   gcc -std=c11 -O1 -I <native/src> \
 *       tools/check_beghouled_logic.c native/src/gameplay/beghouled.c \
 *       -o /tmp/bgh_test && /tmp/bgh_test
 *
 * 只依赖 gameplay/beghouled.h/.c，不碰 vita2d / 平台头。
 */
#include <stdio.h>
#include <string.h>
#include "gameplay/beghouled.h"

static int g_pass, g_fail;

static void chk(int ok, const char *what) {
	if (ok) { g_pass++; printf("PASS  %s\n", what); }
	else    { g_fail++; printf("FAIL  %s\n", what); }
}

static int board_full(const BghState *s) {
	int x, y;
	for (x = 0; x < BGH_COLS; x++)
		for (y = 0; y < BGH_ROWS; y++)
			if (bgh_cell_gem(s, x, y) == BGH_NONE) return 0;
	return 1;
}

static int board_clean(const BghState *s) {
	BghState tmp;
	memcpy(&tmp, s, sizeof(tmp));
	return !bgh_board_has_match(&tmp);
}

/* 用状态副本试探，不污染真实棋盘。 */
static int find_swap(const BghState *s, int *x1, int *y1, int *x2, int *y2) {
	int x, y;
	BghState t;
	for (y = 0; y < BGH_ROWS; y++)
		for (x = 0; x < BGH_COLS; x++) {
			if (x + 1 < BGH_COLS) {
				memcpy(&t, s, sizeof(t));
				if (bgh_try_swap(&t, x, y, x + 1, y)) {
					*x1 = x; *y1 = y; *x2 = x + 1; *y2 = y;
					return 1;
				}
			}
			if (y + 1 < BGH_ROWS) {
				memcpy(&t, s, sizeof(t));
				if (bgh_try_swap(&t, x, y, x, y + 1)) {
					*x1 = x; *y1 = y; *x2 = x; *y2 = y + 1;
					return 1;
				}
			}
		}
	return 0;
}

static int find_twist(const BghState *s, int *x, int *y) {
	int a, b;
	BghState t;
	for (b = 0; b < BGH_ROWS - 1; b++)
		for (a = 0; a < BGH_COLS - 1; a++) {
			memcpy(&t, s, sizeof(t));
			if (bgh_try_twist(&t, a, b)) { *x = a; *y = b; return 1; }
		}
	return 0;
}

static void settle(BghState *s) {
	int guard;
	for (guard = 0; guard < 400; guard++) {
		if (s->phase == BGH_PHASE_IDLE || s->phase == BGH_PHASE_WIN) return;
		bgh_update(s, 0.05f);
	}
}

int main(void) {
	BghState s, t;
	int x1, y1, x2, y2;
	int moves, found;

	printf("=== 1. 原版常量对账 ===\n");
	chk(BGH_COLS == 8 && BGH_ROWS == 5, "棋盘 8x5（Challenge.h:9-10）");
	chk(BGH_KINDS == 6, "6 种宝石（BeghouledPickSeed）");
	chk(BGH_WIN_SCORE == 75, "75 分通关（BEGHOULED_WINNING_SCORE）");
	chk(bgh_cost(BGH_BUY_SHUFFLE) == 100 &&
	    bgh_cost(BGH_BUY_CRATER) == 200 &&
	    bgh_cost(BGH_BUY_REPEATER) == 1000 &&
	    bgh_cost(BGH_BUY_FUME) == 500 &&
	    bgh_cost(BGH_BUY_TALLNUT) == 250,
	    "商店价格 100/200/1000/500/250（Plant.cpp:5050-5068）");
	chk(BGH_HINT_SEC == 15.0f && BGH_STUCK_SEC == 5.0f,
	    "1500cs 提示 / 500cs 无解洗牌");

	printf("=== 2. 初始棋盘 ===\n");
	bgh_init(&s, BGH_MODE_SWAP, 0xA5A5A5A5u);
	chk(board_full(&s), "开局 40 格全部填满");
	chk(board_clean(&s), "开局没有任何现成三连");
	chk(bgh_has_possible_move(&s), "开局至少存在一个可行交换");
	chk(s.score == 0 && s.sun == 0 && s.craters == 0, "分数/阳光/弹坑归零");
	chk(s.phase == BGH_PHASE_IDLE, "开局处于可操作相位");

	printf("=== 3. 交换 / 消除 / 下落 ===\n");
	chk(find_swap(&s, &x1, &y1, &x2, &y2), "找到第一个可行交换");
	{
		int ga = bgh_cell_gem(&s, x1, y1);
		int gb = bgh_cell_gem(&s, x2, y2);
		chk(bgh_try_swap(&s, x1, y1, x2, y2) == 1, "有效交换被接受");
		chk(bgh_cell_gem(&s, x1, y1) == gb &&
		    bgh_cell_gem(&s, x2, y2) == ga, "交换真的换了两个格");
	}
	chk(s.phase == BGH_PHASE_SWAP, "进入交换动画相位");
	chk(bgh_try_swap(&s, 0, 0, 1, 0) == 0, "动画期间拒绝再次操作");
	{
		int guard;
		for (guard = 0; guard < 20 && s.score == 0; guard++)
			bgh_update(&s, 0.05f);
	}
	chk(s.score > 0, "交换后确实结算了匹配分数");
	chk(s.sun > 0, "匹配产生阳光");
	settle(&s);
	chk(board_full(&s), "下落补齐后没有空洞");
	chk(board_clean(&s), "连锁结束后棋盘没有残留三连");
	chk(s.matches_this_move == 0, "连锁计数在一步结束时归零");

	printf("=== 4. 非法交换不影响棋盘 ===\n");
	{
		int swapped = 0, x, y, a, b;
		int gems[BGH_COLS][BGH_ROWS];
		int score_before, sun_before;
		settle(&s);
		for (a = 0; a < BGH_COLS; a++)
			for (b = 0; b < BGH_ROWS; b++)
				gems[a][b] = bgh_cell_gem(&s, a, b);
		score_before = s.score;
		sun_before = s.sun;
		for (y = 0; y < BGH_ROWS && !swapped; y++)
			for (x = 0; x < BGH_COLS && !swapped; x++) {
				BghState t2;
				if (x + 1 < BGH_COLS) {
					memcpy(&t2, &s, sizeof(t2));
					if (!bgh_try_swap(&t2, x, y, x + 1, y)) {
						chk(bgh_try_swap(&s, x, y, x + 1, y) == 0,
						    "无效交换返回 0");
						swapped = 1;
					}
				}
			}
		swapped = 1;
		for (a = 0; a < BGH_COLS; a++)
			for (b = 0; b < BGH_ROWS; b++)
				if (gems[a][b] != bgh_cell_gem(&s, a, b)) swapped = 0;
		chk(swapped, "无效交换不改动任何一格的宝石");
		chk(score_before == s.score && sun_before == s.sun,
		    "无效交换不加分、不产阳光");
	}

	printf("=== 5. 商店与升级 ===\n");
	s.sun = 5000;
	chk(bgh_buy(&s, BGH_BUY_SHUFFLE) == 1, "洗牌可购买");
	chk(s.sun == 4900, "洗牌扣 100 阳光");
	settle(&s);
	chk(board_full(&s) && board_clean(&s), "洗牌后棋盘合法");
	chk(bgh_buy(&s, BGH_BUY_FUME) == 1, "忧郁菇升级可购买");
	chk(s.upgrades[BGH_BUY_FUME] == 1, "升级标记已置位");
	/* bgh_gem_plant 必须返回 saveName，plant_sprite_draw() 才能命中已有素材。 */
	chk(strcmp(bgh_gem_plant(0, s.upgrades), "PlantFumeShroom") == 0,
	    "升级后同类宝石换外观（返回 saveName）");
	chk(strncmp(bgh_gem_plant(1, s.upgrades), "Plant", 5) == 0,
	    "基础宝石也返回 saveName 前缀");
	chk(bgh_buy(&s, BGH_BUY_FUME) == 0, "重复购买被拒绝");

	printf("=== 6. 弹坑与清除 ===\n");
	s.sun = 5000;
	s.zombie_t = BGH_ZOMBIE_SEC - 0.01f;
	s.phase = BGH_PHASE_IDLE;
	s.phase_t = 0.0f;
	bgh_update(&s, 0.05f);
	chk(s.craters == 1, "僵尸来袭留下 1 个弹坑");
	{
		int a, b, seen = 0;
		for (a = 0; a < BGH_COLS; a++)
			for (b = 0; b < BGH_ROWS; b++)
				if (bgh_cell_gem(&s, a, b) == BGH_CRATER) seen = 1;
		chk(seen, "弹坑确实登记在棋盘格上");
	}
	chk(bgh_buy(&s, BGH_BUY_CRATER) == 1, "清坑可购买");
	chk(s.craters == 0, "弹坑已清除");
	settle(&s);
	chk(board_full(&s), "清坑后该格重新补满");

	printf("=== 7. Beghouled Twist（2x2 顺时针旋转）===\n");
	bgh_init(&t, BGH_MODE_TWIST, 0x13579BDFu);
	chk(board_full(&t) && board_clean(&t), "Twist 开局棋盘合法");
	chk(find_twist(&t, &x1, &y1), "找到可行旋转");
	{
		int a = bgh_cell_gem(&t, x1, y1);
		int b = bgh_cell_gem(&t, x1 + 1, y1);
		int c = bgh_cell_gem(&t, x1, y1 + 1);
		int d = bgh_cell_gem(&t, x1 + 1, y1 + 1);
		chk(bgh_try_twist(&t, x1, y1) == 1, "有效旋转被接受");
		chk(bgh_cell_gem(&t, x1, y1) == c &&
		    bgh_cell_gem(&t, x1 + 1, y1) == a &&
		    bgh_cell_gem(&t, x1, y1 + 1) == d &&
		    bgh_cell_gem(&t, x1 + 1, y1 + 1) == b,
		    "四格按顺时针各就各位");
	}
	settle(&t);
	chk(board_full(&t) && board_clean(&t), "Twist 结算后棋盘合法");

	printf("=== 8. 整局可通关 ===\n");
	bgh_init(&s, BGH_MODE_SWAP, 0xCAFEBABEu);
	for (moves = 0; moves < 600 && !s.win; moves++) {
		settle(&s);
		if (s.win) break;
		if (s.phase == BGH_PHASE_NO_MOVES) {
			bgh_update(&s, BGH_STUCK_SEC + 0.1f);
			continue;
		}
		found = find_swap(&s, &x1, &y1, &x2, &y2);
		if (!found) { bgh_update(&s, 0.2f); continue; }
		bgh_try_swap(&s, x1, y1, x2, y2);
	}
	chk(s.win == 1, "按规则一直玩可以打到 75 分通关");
	chk(s.score == BGH_WIN_SCORE, "通关时分数封顶 75");
	chk(s.phase == BGH_PHASE_WIN, "进入通关相位");
	printf("     （用了 %d 步，阳光 %d，弹坑 %d）\n",
	       moves, s.sun, s.craters);

	printf("\n=== 结果：%d PASS / %d FAIL ===\n", g_pass, g_fail);
	return g_fail ? 1 : 0;
}
