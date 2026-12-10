/* td_hammer_levels.h —— 自动生成，勿手改（tools/gen_hammer_levels.py）
 *
 * v167「锤僵尸」3 关（MODE_GROUPS_TAB0 第 11 组 = 小游戏 48..50）
 * 的**开局墓碑**。这三关 WaveManager.Wave[].Spawn 全为空，僵尸全部
 * 由 GravestoneSpawnZombie 从场上已有的墓碑里冒出来，所以开局必须
 * 先把碑铺好，否则整关没有出怪点。
 *
 * 开局碑不在 Wave[] 里，而是散在三个初始化阶段（原作三关各不相同）：
 *   MiniGames_Level14_1    EventInit    num=10 rect=(4,1)-(9,5)
 *   MiniGames_Level14_2    EventReady   num=12 rect=(5,1)-(11,7)
 *   MiniGames_Level14_3    EventStart   num=6  rect=(4,1)-(9,5)
 *
 * GravestonePos 的字段是 {x,y,z,w}，与 Wave[] 那套 1-based 闭区间
 * (x0,y0,x1,y1) 同构：x=x0 / y=y0 / z=x1 / w=y1。
 */
#ifndef TD_HAMMER_LEVELS_H
#define TD_HAMMER_LEVELS_H

/* 开局墓碑：1-based 闭区间，语义同 TDGraveEvent。 */
typedef struct {
	const char *level;   /* 关卡名 */
	int num;             /* GravestoneNum */
	int x0, y0;          /* 左上（列, 行） */
	int x1, y1;          /* 右下（列, 行） */
	const char *name;    /* 墓碑名（GravestoneNames[0]） */
} HammerStartGrave;

static const HammerStartGrave HAMMER_START_GRAVES[] = {
	{ "MiniGames_Level14_1", 10, 4, 1, 9, 5, "GraveStoneDefault" },   /* 锤僵尸 1 EventInit */
	{ "MiniGames_Level14_2", 12, 5, 1, 11, 7, "GraveStoneDefault" },   /* 锤僵尸 2 EventReady */
	{ "MiniGames_Level14_3", 6, 4, 1, 9, 5, "GraveStoneDefault" },   /* 锤僵尸 3 EventStart */
};
#define HAMMER_START_GRAVE_COUNT 3

/* 三关元信息（只用于校验与调试显示；运行时按关卡名走既有小游戏表）。 */
typedef struct {
	const char *level;
	const char *label;
	const char *map;
	int waves;          /* WaveManager.Wave 长度 */
	int zombies;        /* GravestoneSpawnZombie 的 ZombieNum 合计 */
} HammerLevelInfo;

static const HammerLevelInfo HAMMER_LEVELS[] = {
	{ "MiniGames_Level14_1", "锤僵尸 1", "FrontlawnNight", 20, 185 },
	{ "MiniGames_Level14_2", "锤僵尸 2", "FrontlawnNightBig", 30, 400 },
	{ "MiniGames_Level14_3", "锤僵尸 3", "UndeadVillageHalfLawn", 20, 241 },
};
#define HAMMER_LEVEL_COUNT 3

#endif /* TD_HAMMER_LEVELS_H */
