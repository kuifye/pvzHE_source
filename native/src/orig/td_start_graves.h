/* td_start_graves.h —— 自动生成，勿手改（tools/gen_start_graves.py）
 *
 * v190 全库扩展：所有关卡「开局就立着」的占格障碍
 * （符文石 / 宝箱 / 夜晚墓碑 / 亡灵村打靶墓碑）。原作把它们挂在
 * Event.EventInit / EventReady / EventStart，进关时一次性铺好；
 * td_grave_events.h 只收 Wave[].Event[] 里那些「某一波才长出来」
 * 的，两者互补。少了这张表，右侧几列开局全空，玩家能在不该种
 * 的石头 / 墓碑地形上种植物。
 *
 * 收录 Chapter2 / Chapter7 / Chapter8 / Challenge(Diamond+Gold) /
 * MiniGames 中移植版可达的关卡。排除：*_D.json；锤僵尸 3 关
 * （走 td_hammer_levels.h::hammer_prepare）；Survival 与 Shooting
 * （移植版不可达，关卡名对不上 g_level->name）。
 *
 * x0/y0/x1/y1 为 1-based 闭区间（列, 行），语义同 TDGraveEvent；
 * num 为要生成的个数，names 为候选障碍名，运行时随机挑空格与名字。
 */
#ifndef TD_START_GRAVES_H
#define TD_START_GRAVES_H

#define TD_START_GRAVE_MAX_NAMES 6

typedef struct {
	const char *level;        /* 关卡名（g_level->name） */
	unsigned char x0, y0;     /* 1-based 闭区间左上（列, 行） */
	unsigned char x1, y1;     /* 1-based 闭区间右下（列, 行） */
	unsigned char num;        /* GravestoneNum */
	unsigned char name_count; /* names 有效个数 */
	const char *names[TD_START_GRAVE_MAX_NAMES];
} TDStartGrave;

static const TDStartGrave TD_START_GRAVES[] = {
	{ "Challenge_Level_Diamond11_1", 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0, 0, 0 } },   /* Challenge/Diamond EventStart */
	{ "Challenge_Level_Diamond11_4", 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0, 0, 0 } },   /* Challenge/Diamond EventInit */
	{ "Challenge_Level_Diamond1_1", 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Diamond EventInit */
	{ "Challenge_Level_Diamond3_6", 5, 1, 9, 5, 8, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Diamond EventReady */
	{ "Challenge_Level_Diamond5_1", 6, 1, 9, 5, 4, 4, { "ChestCoin", "ChestCoinGold", "RuneStonesLow", "RuneStones", 0, 0 } },   /* Challenge/Diamond EventInit */
	{ "Challenge_Level_Diamond5_2", 6, 1, 9, 5, 6, 4, { "ChestCoin", "ChestCoinGold", "RuneStones", "RuneStonesD", 0, 0 } },   /* Challenge/Diamond EventInit */
	{ "Challenge_Level_Diamond5_3", 6, 1, 9, 5, 6, 2, { "RuneStones", "ChestCoinGold", 0, 0, 0, 0 } },   /* Challenge/Diamond EventInit */
	{ "Challenge_Level_Diamond5_4", 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Diamond EventInit */
	{ "Challenge_Level_Diamond5_6", 7, 1, 11, 7, 9, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Diamond EventInit */
	{ "Challenge_Level_Diamond8_2", 6, 1, 9, 5, 4, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Diamond EventReady */
	{ "Challenge_Level3_1", 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Gold EventInit */
	{ "Challenge_Level3_1", 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Gold EventInit */
	{ "Challenge_Level3_2", 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Gold EventInit */
	{ "Challenge_Level3_2", 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Gold EventInit */
	{ "Challenge_Level6_3", 1, 1, 9, 5, 45, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Challenge/Gold EventInit */
	{ "Level2_1", 5, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_10", 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_11", 5, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_12", 5, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_13", 5, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_14", 5, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_15", 5, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_2", 5, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_3", 5, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_4", 5, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_5", 4, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_6", 4, 1, 9, 5, 10, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_7", 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_8", 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level2_9", 4, 1, 9, 5, 6, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* Chapter2 EventInit */
	{ "Level7_1", 6, 1, 9, 5, 2, 1, { "RuneStones", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_10", 1, 1, 9, 5, 4, 2, { "RuneStones", "RuneStonesLow", 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_10", 1, 1, 9, 5, 3, 1, { "ChestCoin", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_10", 4, 1, 9, 5, 2, 1, { "RuneStonesD", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_11", 6, 1, 9, 5, 3, 2, { "ChestCoin", "ChestCoinGold", 0, 0, 0, 0 } },   /* Chapter7 EventReady */
	{ "Level7_12", 8, 1, 9, 5, 2, 1, { "RuneStonesD", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_12", 5, 1, 9, 5, 2, 1, { "RuneStones", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_12", 5, 1, 9, 5, 1, 1, { "ChestCoin", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_14", 8, 1, 9, 5, 2, 1, { "RuneStonesD", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_14", 5, 1, 9, 5, 2, 1, { "RuneStones", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_14", 5, 1, 9, 5, 1, 1, { "ChestCoin", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_15", 8, 1, 9, 5, 2, 1, { "RuneStonesD", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_15", 5, 1, 9, 5, 2, 1, { "RuneStones", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_15", 5, 1, 9, 5, 1, 1, { "ChestCoin", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_16", 6, 1, 9, 5, 4, 4, { "ChestCoin", "ChestCoinGold", "RuneStones", "RuneStonesLow", 0, 0 } },   /* Chapter7 EventReady */
	{ "Level7_17", 5, 1, 9, 5, 3, 3, { "ChestCoinGold", "ChestCoin", "RuneStones", 0, 0, 0 } },   /* Chapter7 EventReady */
	{ "Level7_19", 6, 1, 9, 5, 5, 6, { "RuneStonesLow", "RuneStones", "RuneStonesDLow", "RuneStonesD", "ChestCoin", "ChestCoinGold" } },   /* Chapter7 EventReady */
	{ "Level7_2", 6, 1, 9, 5, 3, 1, { "RuneStones", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_20", 6, 1, 9, 5, 4, 4, { "ChestCoin", "ChestCoinGold", "RuneStonesLow", "RuneStones", 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_3", 6, 1, 9, 5, 5, 3, { "RuneStones", "RuneStonesLow", "RuneStonesD", 0, 0, 0 } },   /* Chapter7 EventReady */
	{ "Level7_4", 6, 1, 9, 5, 3, 2, { "RuneStones", "RuneStonesLow", 0, 0, 0, 0 } },   /* Chapter7 EventReady */
	{ "Level7_5", 6, 1, 9, 5, 1, 1, { "ChestCoin", 0, 0, 0, 0, 0 } },   /* Chapter7 EventReady */
	{ "Level7_5", 6, 1, 9, 5, 1, 1, { "RuneStones", 0, 0, 0, 0, 0 } },   /* Chapter7 EventReady */
	{ "Level7_5", 6, 1, 9, 5, 1, 1, { "RuneStonesLow", 0, 0, 0, 0, 0 } },   /* Chapter7 EventReady */
	{ "Level7_6", 6, 1, 9, 5, 3, 1, { "RuneStonesLow", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_6", 6, 1, 9, 5, 1, 1, { "RuneStones", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_6", 6, 1, 9, 5, 1, 1, { "ChestCoin", 0, 0, 0, 0, 0 } },   /* Chapter7 EventInit */
	{ "Level7_8", 6, 1, 9, 5, 5, 4, { "RuneStonesLow", "RuneStones", "ChestCoinGold", "ChestCoin", 0, 0 } },   /* Chapter7 EventReady */
	{ "Level8_12", 6, 1, 9, 5, 2, 1, { "GraveStoneTargetSheild", 0, 0, 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_13", 6, 1, 9, 5, 5, 2, { "GraveStoneTargetHealth", "GraveStoneTargetGhost", 0, 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_14", 6, 1, 9, 5, 4, 1, { "GraveStoneTargetHealth", 0, 0, 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_14", 6, 1, 6, 5, 1, 1, { "GraveStoneTargetGhost", 0, 0, 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_15", 6, 1, 9, 5, 7, 2, { "GraveStoneTargetHealth", "GraveStoneTarget", 0, 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_16", 5, 1, 9, 5, 3, 2, { "GraveStoneTargetSkeleton", "GraveStoneTargetMagnet", 0, 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_17", 6, 1, 9, 5, 3, 1, { "GraveStoneTargetMagnet", 0, 0, 0, 0, 0 } },   /* Chapter8 EventStart */
	{ "Level8_17", 6, 1, 9, 5, 2, 1, { "GraveStoneTargetSheild", 0, 0, 0, 0, 0 } },   /* Chapter8 EventStart */
	{ "Level8_19", 6, 1, 9, 5, 6, 3, { "GraveStoneTargetMagnet", "GraveStoneTargetSkeleton", "GraveStoneTargetBomb", 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_3", 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0, 0, 0 } },   /* Chapter8 EventStart */
	{ "Level8_3", 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0, 0, 0 } },   /* Chapter8 EventStart */
	{ "Level8_4", 6, 1, 9, 5, 4, 2, { "GraveStoneDefault", "GraveStoneTarget", 0, 0, 0, 0 } },   /* Chapter8 EventReady */
	{ "Level8_4", 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0, 0, 0 } },   /* Chapter8 EventStart */
	{ "Level8_4", 6, 1, 9, 5, 1, 1, { "GraveStoneTargetSkeleton", 0, 0, 0, 0, 0 } },   /* Chapter8 EventStart */
	{ "Level8_5", 6, 1, 9, 5, 6, 2, { "GraveStoneTarget", "GraveStoneDefault", 0, 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_6", 6, 1, 9, 5, 4, 3, { "GraveStoneTargetSkeleton", "GraveStoneTargetGhost", "GraveStoneTargetMagnet", 0, 0, 0 } },   /* Chapter8 EventReady */
	{ "Level8_7", 6, 1, 9, 5, 4, 1, { "GraveStoneTarget", 0, 0, 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_7", 7, 1, 9, 5, 3, 1, { "GraveStoneTargetSkeleton", 0, 0, 0, 0, 0 } },   /* Chapter8 EventInit */
	{ "Level8_8", 5, 1, 9, 5, 8, 3, { "GraveStoneTargetSkeleton", "GraveStoneTargetSheild", "GraveStoneTarget", 0, 0, 0 } },   /* Chapter8 EventReady */
	{ "MiniGames_Level13_6", 6, 1, 9, 5, 5, 1, { "GraveStoneTarget", 0, 0, 0, 0, 0 } },   /* MiniGames EventStart */
	{ "MiniGames_Level17_2", 5, 1, 9, 5, 8, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* MiniGames EventReady */
	{ "MiniGames_Level1_2", 5, 1, 9, 5, 5, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* MiniGames EventReady */
	{ "MiniGames_Level1_8", 5, 1, 9, 5, 3, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* MiniGames EventReady */
	{ "MiniGames_Level6_3", 6, 1, 11, 7, 8, 1, { "GraveStoneDefault", 0, 0, 0, 0, 0 } },   /* MiniGames EventInit */
	{ "MiniGames_Level7_4", 6, 1, 9, 5, 4, 4, { "ChestCoin", "ChestCoinGold", "RuneStonesLow", "RuneStones", 0, 0 } },   /* MiniGames EventInit */
	{ "MiniGames_Level7_4", 8, 1, 9, 5, 1, 2, { "RuneStonesD", "RuneStonesDLow", 0, 0, 0, 0 } },   /* MiniGames EventInit */
	{ "MiniGames_Level7_5", 6, 1, 9, 5, 4, 3, { "GraveStoneDefault", "GraveStoneTarget", "GraveStoneTargetCold", 0, 0, 0 } },   /* MiniGames EventReady */
};
#define TD_START_GRAVE_COUNT 85

#endif /* TD_START_GRAVES_H */
