/*
 * 逐行转写自《植物大战僵尸杂交版》0.30 反编译源码中的关卡配置类型。
 *
 * 转写原则（与用户约定的"逐行转写级"）：
 *   - 字段名、字段类型、默认值、顺序保持与 C# 源码一致；
 *   - Godot 的导出/绑定样板不属于业务逻辑，由 shim 层一次性等价替换；
 *   - 任何算法/公式/分支一律照搬。
 *
 * 对应原文件：
 *   Resource/TowerDefense/Level/Spawn/TowerDefenseLevelSpawnConfig.cs
 *   Resource/TowerDefense/Level/Wave/TowerDefenseLevelWaveConfig.cs
 *   Resource/TowerDefense/Level/Wave/TowerDefenseLevelWaveManagerConfig.cs
 *   Resource/TowerDefense/Level/Sun/TowerDefenseLevelSunManagerConfig.cs
 *   Resource/TowerDefense/Level/TowerDefenseLevelConfig.cs
 *
 * 关卡数据本身不在这里手写，由 tools/gen_levels.py 从 pck 内的 json
 * 生成到 `td_levels_data.h`（Chapter1~10 主线）。
 */
#ifndef TD_LEVEL_H
#define TD_LEVEL_H

/* ---- TowerDefenseLevelSpawnConfig ---- */
typedef struct {
	const char *zombie;   /* public string zombie = ""; */
	int line;             /* public int line = -1;   -1 = 随机行 */
	int num;              /* public int num = 1; */
} TowerDefenseLevelSpawnConfig;

/* ---- TowerDefenseLevelWaveConfig ---- */
typedef struct {
	const TowerDefenseLevelSpawnConfig *spawn;
	int spawnCount;
	const int *dynamicPlantfood;   /* Array[int]（本版仅占位） */
} TowerDefenseLevelWaveConfig;

/* ---- TowerDefenseLevelWaveManagerConfig ---- */
typedef struct {
	const char *flagZombie;            /* = "ZombieFlag" */
	float flagWaveInterval;            /* = 5 */
	float maxNextWaveHealthPercentage; /* = 0.15 */
	float minNextWaveHealthPercentage; /* = 0.1 */
	float beginCol;                    /* = 6 */
	float spawnColStart;               /* = 10 */
	float spawnColEnd;                 /* = 20 */
	const TowerDefenseLevelWaveConfig *wave;
	int waveCount;
} TowerDefenseLevelWaveManagerConfig;

/* ---- TowerDefenseLevelSunManagerConfig ---- */
typedef struct {
	int open;                /* = true */
	float begin;             /* 起始阳光 */
	float spawnInterval;     /* 天空阳光间隔 */
	float spawnNum;          /* 每次阳光值 */
	const char *movingMethod;/* = "Land" */
} TowerDefenseLevelSunManagerConfig;

/* ---- TowerDefenseLevelConfig（子集：身份 + 阳光 + 波次） ---- */
typedef struct {
	int chapter;             /* 所属章节（本工程附加，便于选关分组） */
	int lineMask;            /* 车道可用行掩码（bit0=第 1 行）：决定出怪与小推车 */
	int plantMask;           /* 可种地面植物的行掩码（bit0=第 1 行） */
	const char *name;        /* data.Name，如 "Level1_1" */
	const char *map;         /* data.Map */
	const char *bgm;         /* data.BGM */
	const char *packetBankType; /* PacketBank.Type */
	TowerDefenseLevelSunManagerConfig sunManager;
	TowerDefenseLevelWaveManagerConfig waveManager;
} TowerDefenseLevelConfig;

/* 章节分组索引 */
typedef struct {
	int chapter;
	int first;
	int count;
} TowerDefenseChapterIndex;

#endif
