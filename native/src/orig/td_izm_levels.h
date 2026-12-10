/* td_izm_levels.h —— v274 重写：改为「原版 PVZ1 我是僵尸」
 *
 * 【为什么重写】旧表（v193）是嫁接杂交版 pck 的 40 关：预置植物阵用的是
 * 豌豆向日葵、双发仙人掌这类杂交植物，僵尸卡费用按本体血量「50 + hp/20」
 * 现算，卡槽也和原版对不上。本文件改为逐条照抄原版数据。
 *
 * 【数据源】pvz原版、杂交版github代码参考/ports/PVZ-XPLAT-main/src/
 *   Lawn/Board.cpp     InitLevel()：GAMEMODE_PUZZLE_I_ZOMBIE_1..9 / _ENDLESS
 *                      的 mSeedBank 卡槽（哪几张僵尸卡）、mSunMoney = 150
 *   Lawn/Challenge.cpp IZombieInitLevel()：每关预置植物阵（固定格 + 随机铺）
 *   Lawn/Challenge.cpp IZombiePlacePlants()：随机规则 ——
 *                      ① 可用列数按关卡收紧（1~5 关 4 列 / 6~8 关 5 列 / 第 9 关 6 列）
 *                      ② 坚果墙与火炬树桩只出现在**最右 3 列**
 *                      ③ 格子里已有植物就跳过；随机挑、挑完不再复用
 *   Lawn/Plant.cpp     GetCost()：僵尸卡费用（表在 battle_izm.c 的 IZM_CARD_COST）
 *
 * 【与原版的差异（有意）】
 *  · 原版 I,Zombie 只在白天前院（Map=FrontLawn）、5 行 9 列；这里同样固定
 *    map="FrontlawnNight"、lineMask/plantMask=0x1F（5 行全开）。
 *  · 原版开局 mSunMoney 恒 150（Board::InitLevel 的 IsIZombieLevel 分支），
 *    所以 10 个关卡 begin 全是 150，不再逐关调初始脑子。
 *  · 原版第 10 关是 I,Zombie Endless（每轮换阵、越来越难）；这里标 endless=1，
 *    阵型由 battle_izm.c::izm_endless_formation() 按原版 mSurvivalStage 公式现生成。
 *
 * 【表结构】pre[] 每项两种语义（按 count 区分，与原版两个函数一一对应）：
 *   count == 0  → 等同 IZombiePlacePlantInSquare(seed, col, row)：钉死在 (col,row)
 *   count >  0  → 等同 IZombiePlacePlants(seed, count, row)：随机铺 count 株，
 *                 row >= 0 时限定该行，row = -1 时全 5 行随便挑
 * 表的顺序就是原版函数调用顺序（先钉死、再随机）：先铺的会占格，后面随机的
 * 候选格因此变少，顺序打乱就会得到不同阵形。
 */
#ifndef TD_IZM_LEVELS_H
#define TD_IZM_LEVELS_H

#include "td_level.h"

/* 预置植物阵的一项。plant = TD_PLANTS[].saveName。
 * 注意原版 IZombiePlacePlantInSquare 的参数顺序是 (seed, col, row)，
 * 本表沿用 col 在前的书写顺序，和原版源码对照时不必二次换算。 */
typedef struct {
	const char *plant;
	int count;    /* 0 = 固定格；>0 = 随机铺这么多株 */
	int row;      /* -1 = 任意行；>=0 = 只在该行 */
	int col;      /* 仅 count==0 时有效 */
} IzmPlantSpec;

typedef struct {
	const char *level;            /* 关卡内部名 IZM_LevelN */
	const char *label;            /* 解谜页展示名 */
	const char *map;
	const char *bgm;
	int begin;                    /* 初始脑子（原版恒 150） */
	int stripe;                   /* 分界列，1-based；可放条件 col+1 > stripe */
	int plant_cols;               /* 预置植物可用列数（原作 IZombiePlacePlants 的 aColumns） */
	int shuffle;                  /* 原作开局阵随机换行；本移植版逐个现铺，不用 */
	int cd_use;                   /* 原作 SeedBank.ColdDownUse：IZ 关为 false（无冷却） */
	int endless;                  /* 1 = 无尽：吃光一轮脑子进下一轮，不判胜 */
	/* 字段顺序必须与 IZM_LEVELS[] 每行的书写顺序一致：..., 卡表, 卡数, 预置数, 预置表。
	 * 若把 card_count 写回 cards 前面，10 行初始化会整片 -Wint-conversion 报错。 */
	const char *const *cards;     /* 预设僵尸卡配置名（TD_ZOMBIE_DEFS[].name） */
	int card_count;
	int pre_count;
	const IzmPlantSpec *pre;
} IzmLevel;

/* ================= 我是僵尸 1 =================
 * 原版：3 卡（普通 / 铁桶 / 橄榄球），4 列植物阵，固定 2 株向日葵 + 随机 18 株。 */
static const char *const IZM_L1_CARDS[] = {
	"ZombieNormal", "ZombieNormalBucket", "ZombieFootball"
};
static const IzmPlantSpec IZM_L1_PRE[] = {
	{ "PlantSunFlower",        0, 2,  3 },
	{ "PlantSunFlower",        0, 3,  3 },
	{ "PlantSunFlower",        7, -1, 0 },
	{ "PlantSquash",           3, -1, 0 },
	{ "PlantPeaShooterSingle", 6, -1, 0 },
	{ "PlantSnowPea",          2, -1, 0 },
};

/* ================= 我是僵尸 2 =================
 * 原版：普通 / 铁门 / 铁桶。三株钉死 + 限定行的随机，共 20 株铺满 4x5。 */
static const char *const IZM_L2_CARDS[] = {
	"ZombieNormal", "ZombieNormalScreendoor", "ZombieNormalBucket"
};
static const IzmPlantSpec IZM_L2_PRE[] = {
	{ "PlantCaltrop",          0, 0,  3 },
	{ "PlantSunFlower",        0, 0,  2 },
	{ "PlantSunFlower",        0, 3,  3 },
	{ "PlantCaltrop",          1, 0,  0 },
	{ "PlantPeaShooterSingle", 1, 0,  0 },
	{ "PlantSnowPea",          2, 3,  0 },
	{ "PlantSunFlower",        1, 3,  0 },
	{ "PlantSunFlower",        4, -1, 0 },
	{ "PlantCaltrop",          2, -1, 0 },
	{ "PlantSnowPea",          2, -1, 0 },
	{ "PlantPeaShooterSingle", 4, -1, 0 },
};

/* ================= 我是僵尸 3 =================
 * 原版：普通 / 铁桶 / 矿工。土豆雷 + 火炬，4 列。 */
static const char *const IZM_L3_CARDS[] = {
	"ZombieNormal", "ZombieNormalBucket", "ZombieDigger"
};
static const IzmPlantSpec IZM_L3_PRE[] = {
	{ "PlantPotatoMine",       0, 0,  3 },
	{ "PlantSunFlower",        0, 0,  2 },
	{ "PlantPotatoMine",       0, 2,  2 },
	{ "PlantSunFlower",        0, 4,  2 },
	{ "PlantTorchwood",        0, 3,  3 },
	{ "PlantTorchwood",        2, -1, 0 },
	{ "PlantSunFlower",        5, -1, 0 },
	{ "PlantPeaShooterSingle", 7, -1, 0 },
	{ "PlantSplitPea",         1, -1, 0 },
};

/* ================= 我是僵尸 4 =================
 * 原版：普通 / 铁桶 / 梯子。5 列，一整列坚果墙 + 每行一门炮。 */
static const char *const IZM_L4_CARDS[] = {
	"ZombieNormal", "ZombieNormalBucket", "ZombieLadder"
};
static const IzmPlantSpec IZM_L4_PRE[] = {
	{ "PlantWallnut",          0, 0,  3 },
	{ "PlantSunFlower",        0, 0,  2 },
	{ "PlantWallnut",          0, 1,  3 },
	{ "PlantWallnut",          0, 2,  3 },
	{ "PlantSunFlower",        0, 2,  2 },
	{ "PlantWallnut",          0, 3,  3 },
	{ "PlantWallnut",          0, 4,  3 },
	{ "PlantSunFlower",        0, 4,  2 },
	{ "PlantPeaShooterSingle", 1, 0,  0 },
	{ "PlantSnowPea",          1, 1,  0 },
	{ "PlantFumeShroom",       2, 2,  0 },
	{ "PlantSnowPea",          1, 3,  0 },
	{ "PlantPeaShooterSingle", 1, 4,  0 },
	{ "PlantPeaShooterSingle", 2, -1, 0 },
	{ "PlantSunFlower",        4, -1, 0 },
};

/* ================= 我是僵尸 5 =================
 * 原版：普通 / 铁桶 / 蹦极 / 气球。仙人掌 + 磁力菇，4 列。 */
static const char *const IZM_L5_CARDS[] = {
	"ZombieNormal", "ZombieNormalBucket", "ZombieBungi", "ZombieBalloon"
};
static const IzmPlantSpec IZM_L5_PRE[] = {
	{ "PlantSunFlower",        0, 2,  3 },
	{ "PlantSunFlower",        0, 3,  3 },
	{ "PlantCactus",           1, 1,  0 },
	{ "PlantCactus",           1, 4,  0 },
	{ "PlantMagnetsShroom",    1, -1, 0 },
	{ "PlantSunFlower",        5, -1, 0 },
	{ "PlantPeaShooterSingle", 8, -1, 0 },
	{ "PlantSnowPea",          2, -1, 0 },
};

/* ================= 我是僵尸 6 =================
 * 原版：普通 / 撑杆 / 铁桶 / 巨人。5 列，大蒜堵在第 5 列。 */
static const char *const IZM_L6_CARDS[] = {
	"ZombieNormal", "ZombiePolevaulter", "ZombieNormalBucket", "ZombieGargantuar"
};
static const IzmPlantSpec IZM_L6_PRE[] = {
	{ "PlantGarlic",           0, 1,  4 },
	{ "PlantGarlic",           0, 3,  4 },
	{ "PlantSunFlower",        3, 1,  0 },
	{ "PlantSunFlower",        3, 3,  0 },
	{ "PlantTorchwood",        2, -1, 0 },
	{ "PlantSunFlower",        2, -1, 0 },
	{ "PlantCaltrop",          3, -1, 0 },
	{ "PlantSnowPea",          1, -1, 0 },
	{ "PlantPeaShooterSingle", 5, -1, 0 },
	{ "PlantSquash",           2, -1, 0 },
	{ "PlantCornpult",         2, -1, 0 },
};

/* ================= 我是僵尸 7 =================
 * 原版：普通 / 撑杆 / 铁桶 / 舞王。土豆雷 9 + 大嘴花 8 的满场。 */
static const char *const IZM_L7_CARDS[] = {
	"ZombieNormal", "ZombiePolevaulter", "ZombieNormalBucket", "ZombieDancer"
};
static const IzmPlantSpec IZM_L7_PRE[] = {
	{ "PlantSunFlower",        0, 2,  4 },
	{ "PlantSunFlower",        0, 4,  4 },
	{ "PlantSunFlower",        6, -1, 0 },
	{ "PlantPotatoMine",       9, -1, 0 },
	{ "PlantChomper",          8, -1, 0 },
};

/* ================= 我是僵尸 8 =================
 * 原版：6 张卡且**没有普通僵尸**（小鬼 / 路障 / 铁桶 / 蹦极 / 矿工 / 梯子）。 */
static const char *const IZM_L8_CARDS[] = {
	"ZombieImp", "ZombieNormalCone", "ZombieNormalBucket",
	"ZombieBungi", "ZombieDigger", "ZombieLadder"
};
static const IzmPlantSpec IZM_L8_PRE[] = {
	{ "PlantWallnut",          3, -1, 0 },
	{ "PlantMagnetsShroom",    2, -1, 0 },
	{ "PlantPeaShooterSingle", 8, -1, 0 },
	{ "PlantSquash",           2, -1, 0 },
	{ "PlantPotatoMine",       2, -1, 0 },
	{ "PlantSunFlower",        8, -1, 0 },
};

/* ================= 我是僵尸 9 =================
 * 原版：8 张卡，6 列植物阵（30 格铺满），高坚果 + 火炬钉在最右列。 */
static const char *const IZM_L9_CARDS[] = {
	"ZombieImp", "ZombieNormalCone", "ZombiePolevaulter", "ZombieNormalBucket",
	"ZombieBungi", "ZombieDigger", "ZombieLadder", "ZombieFootball"
};
static const IzmPlantSpec IZM_L9_PRE[] = {
	{ "PlantTallnut",          0, 1,  5 },
	{ "PlantTorchwood",        0, 3,  5 },
	{ "PlantPotatoMine",       4, 0,  0 },
	{ "PlantSunFlower",        2, 0,  0 },
	{ "PlantSunFlower",        2, 1,  0 },
	{ "PlantThreePeater",      1, 1,  0 },
	{ "PlantSnowPea",          1, 1,  0 },
	{ "PlantSplitPea",         1, 1,  0 },
	{ "PlantChomper",          3, 2,  0 },
	{ "PlantSunFlower",        2, 2,  0 },
	{ "PlantSquash",           1, 2,  0 },
	{ "PlantPeaShooterSingle", 3, 3,  0 },
	{ "PlantSunFlower",        2, 3,  0 },
	{ "PlantSunFlower",        1, 4,  0 },
	{ "PlantFumeShroom",       1, 4,  0 },
	{ "PlantScaredyShroom",    1, 4,  0 },
	{ "PlantStarfruit",        1, 4,  0 },
	{ "PlantSplitPea",         1, 4,  0 },
	{ "PlantMagnetsShroom",    1, 4,  0 },
};

/* ================= 我是僵尸·无尽 =================
 * 原版 9 张卡（比第 9 关多一张舞王）。阵型不写死：由
 * izm_endless_formation() 按原版 mSurvivalStage 公式每轮现生成。 */
static const char *const IZM_LEND_CARDS[] = {
	"ZombieImp", "ZombieNormalCone", "ZombiePolevaulter", "ZombieNormalBucket",
	"ZombieBungi", "ZombieDigger", "ZombieLadder", "ZombieFootball", "ZombieDancer"
};

static const IzmLevel IZM_LEVELS[] = {
	/* level, label, map, bgm, begin, stripe, plant_cols, shuffle, cd_use, endless, cards, n, pre */
	{ "IZM_Level1",       "我是僵尸 1",    "FrontlawnNight", "Cerebraw", 150, 4, 4, 0, 0, 0, IZM_L1_CARDS,   3, 6,  IZM_L1_PRE },
	{ "IZM_Level2",       "我是僵尸 2",    "FrontlawnNight", "Cerebraw", 150, 4, 4, 0, 0, 0, IZM_L2_CARDS,   3, 11, IZM_L2_PRE },
	{ "IZM_Level3",       "我是僵尸 3",    "FrontlawnNight", "Cerebraw", 150, 4, 4, 0, 0, 0, IZM_L3_CARDS,   3, 9,  IZM_L3_PRE },
	{ "IZM_Level4",       "我是僵尸 4",    "FrontlawnNight", "Cerebraw", 150, 5, 5, 0, 0, 0, IZM_L4_CARDS,   3, 15, IZM_L4_PRE },
	{ "IZM_Level5",       "我是僵尸 5",    "FrontlawnNight", "Cerebraw", 150, 4, 4, 0, 0, 0, IZM_L5_CARDS,   4, 8,  IZM_L5_PRE },
	{ "IZM_Level6",       "我是僵尸 6",    "FrontlawnNight", "Cerebraw", 150, 5, 5, 0, 0, 0, IZM_L6_CARDS,   4, 11, IZM_L6_PRE },
	{ "IZM_Level7",       "我是僵尸 7",    "FrontlawnNight", "Cerebraw", 150, 5, 5, 0, 0, 0, IZM_L7_CARDS,   4, 5,  IZM_L7_PRE },
	{ "IZM_Level8",       "我是僵尸 8",    "FrontlawnNight", "Cerebraw", 150, 5, 5, 0, 0, 0, IZM_L8_CARDS,   6, 6,  IZM_L8_PRE },
	{ "IZM_Level9",       "我是僵尸 9",    "FrontlawnNight", "Cerebraw", 150, 6, 6, 0, 0, 0, IZM_L9_CARDS,   8, 19, IZM_L9_PRE },
	{ "IZM_LevelEndless", "我是僵尸·无尽", "FrontlawnNight", "Cerebraw", 150, 5, 5, 0, 0, 1, IZM_LEND_CARDS, 9, 0,  0 },
};

#define IZM_LEVEL_COUNT ((int)(sizeof(IZM_LEVELS)/sizeof(IZM_LEVELS[0])))

/* battle 需要的 TowerDefenseLevelConfig 视图。
 * IZ 关没有波次（waveCount=0），胜负由 battle_izm.c 的脑子判定接管；
 * sunManager.begin 会被 izm_init_level() 用 IZM_LEVELS[].begin 覆盖，
 * 这里写 150 只是占位，与原版 mSunMoney=150 一致。 */
static const TowerDefenseLevelConfig IZM_LEVEL_CONFIGS[] = {
	{ 0, 0x1F, 0x1F, "IZM_Level1", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
	{ 0, 0x1F, 0x1F, "IZM_Level2", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
	{ 0, 0x1F, 0x1F, "IZM_Level3", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
	{ 0, 0x1F, 0x1F, "IZM_Level4", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
	{ 0, 0x1F, 0x1F, "IZM_Level5", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
	{ 0, 0x1F, 0x1F, "IZM_Level6", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
	{ 0, 0x1F, 0x1F, "IZM_Level7", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
	{ 0, 0x1F, 0x1F, "IZM_Level8", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
	{ 0, 0x1F, 0x1F, "IZM_Level9", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
	{ 0, 0x1F, 0x1F, "IZM_LevelEndless", "FrontlawnNight", "Cerebraw", "GeneralPlant",
	  { 0, 150.0f, 12.0f, 50.0f, "Land" },
	  { "ZombieFlag", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },
};
#define IZM_LEVEL_CONFIG_COUNT \
    ((int)(sizeof(IZM_LEVEL_CONFIGS)/sizeof(IZM_LEVEL_CONFIGS[0])))

#endif /* TD_IZM_LEVELS_H */
