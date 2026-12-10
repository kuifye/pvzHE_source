/* 自动生成，勿手改 —— 由 tools/gen_lookstar.py 从 pck 关卡 json 生成。
 * 「观星 / 看星星」：把星星种成指定图案即通关；未种到的格子显示半透明虚影。
 *
 * 原作：TowerDefenseBattleFeatureLookStar.cs
 *   EnsureCheckPreview() —— GetCharacterSprite(packetName) + previewOpacity
 *   FreshGround()        —— mapCell.HasCharacter(packetName) 全中 -> TryFinish()
 *   OnWaveReachFinal()  —— 图案未完成前循环最后一组旗帜波
 *
 * GridPos 是 1-based 的 [列,行]（GetMapCellPlantPos 里 -= Vector2I.One），
 * 这里已转成 0-based。plant 是 TD_PLANTS[] 的 1-based 索引（同 pdef()）。
 * v161：越界坐标按该关地图 .tres gridNum 的 (cols,rows) clamp，
 *       网格已还原原作尺寸（Big 11x7 / SuperBig 27x15），不再一律按 9x8。
 *       明细见 work/lookstar_report.json 的 grid / clamped 字段。
 * ⚠️ plant 是 TD_PLANTS[] 的下标，依赖 td_plant.h 的行序；
 *    td_plant.h 增删植物后必须重跑 tools/gen_lookstar.py，否则索引会错位。
 */
#ifndef TD_LOOKSTAR_H
#define TD_LOOKSTAR_H

typedef struct {
	unsigned char col, row;  /* 0-based，列在前、行在后 */
	int plant;               /* TD_PLANTS[] 的 1-based 索引 */
} LookStarCheck;

typedef struct {
	const char *level;
	const LookStarCheck *checks;
	int count;
} LookStarLevel;

/* Challenge_Level15_3 | FrontlawnBig | Challenge_Level15_3.json | 10 格 */
static const LookStarCheck LOOKSTAR_CHK_0[] = {
	{ 7, 0, 318 },  /* GridPos[8,1] PlantSpikeChomper */
	{ 7, 1, 318 },  /* GridPos[8,2] PlantSpikeChomper */
	{ 7, 2, 318 },  /* GridPos[8,3] PlantSpikeChomper */
	{ 7, 3, 318 },  /* GridPos[8,4] PlantSpikeChomper */
	{ 7, 4, 318 },  /* GridPos[8,5] PlantSpikeChomper */
	{ 7, 5, 318 },  /* GridPos[8,6] PlantSpikeChomper */
	{ 7, 6, 318 },  /* GridPos[8,7] PlantSpikeChomper */
	{ 8, 1, 318 },  /* GridPos[9,2] PlantSpikeChomper */
	{ 8, 3, 318 },  /* GridPos[9,4] PlantSpikeChomper */
	{ 8, 5, 318 },  /* GridPos[9,6] PlantSpikeChomper */
};

/* Level6_5 | RoofNight | Level6_5.json | 14 格 */
static const LookStarCheck LOOKSTAR_CHK_1[] = {
	{ 3, 0, 166 },  /* GridPos[4,1] PlantStarfruit */
	{ 3, 1, 166 },  /* GridPos[4,2] PlantStarfruit */
	{ 4, 1, 166 },  /* GridPos[5,2] PlantStarfruit */
	{ 1, 2, 166 },  /* GridPos[2,3] PlantStarfruit */
	{ 2, 2, 166 },  /* GridPos[3,3] PlantStarfruit */
	{ 3, 2, 166 },  /* GridPos[4,3] PlantStarfruit */
	{ 4, 2, 166 },  /* GridPos[5,3] PlantStarfruit */
	{ 5, 2, 166 },  /* GridPos[6,3] PlantStarfruit */
	{ 6, 2, 166 },  /* GridPos[7,3] PlantStarfruit */
	{ 3, 3, 166 },  /* GridPos[4,4] PlantStarfruit */
	{ 4, 3, 166 },  /* GridPos[5,4] PlantStarfruit */
	{ 5, 3, 166 },  /* GridPos[6,4] PlantStarfruit */
	{ 3, 4, 166 },  /* GridPos[4,5] PlantStarfruit */
	{ 6, 4, 166 },  /* GridPos[7,5] PlantStarfruit */
};

/* MiniGames_Level7_1 | FrontlawnNight | MiniGames_Level7_1.json | 14 格 */
static const LookStarCheck LOOKSTAR_CHK_2[] = {
	{ 1, 2, 166 },  /* GridPos[2,3] PlantStarfruit */
	{ 2, 2, 166 },  /* GridPos[3,3] PlantStarfruit */
	{ 3, 2, 166 },  /* GridPos[4,3] PlantStarfruit */
	{ 3, 1, 166 },  /* GridPos[4,2] PlantStarfruit */
	{ 4, 1, 166 },  /* GridPos[5,2] PlantStarfruit */
	{ 3, 0, 166 },  /* GridPos[4,1] PlantStarfruit */
	{ 4, 2, 166 },  /* GridPos[5,3] PlantStarfruit */
	{ 5, 2, 166 },  /* GridPos[6,3] PlantStarfruit */
	{ 6, 2, 166 },  /* GridPos[7,3] PlantStarfruit */
	{ 3, 3, 166 },  /* GridPos[4,4] PlantStarfruit */
	{ 3, 4, 166 },  /* GridPos[4,5] PlantStarfruit */
	{ 4, 3, 166 },  /* GridPos[5,4] PlantStarfruit */
	{ 5, 3, 166 },  /* GridPos[6,4] PlantStarfruit */
	{ 6, 4, 166 },  /* GridPos[7,5] PlantStarfruit */
};

/* MiniGames_Level7_2 | BackyardNightFull | MiniGames_Level7_2.json | 18 格 */
static const LookStarCheck LOOKSTAR_CHK_3[] = {
	{ 3, 0, 85 },  /* GridPos[4,1] PlantSeaStar */
	{ 3, 1, 85 },  /* GridPos[4,2] PlantSeaStar */
	{ 4, 1, 85 },  /* GridPos[5,2] PlantSeaStar */
	{ 1, 2, 85 },  /* GridPos[2,3] PlantSeaStar */
	{ 2, 2, 85 },  /* GridPos[3,3] PlantSeaStar */
	{ 3, 2, 85 },  /* GridPos[4,3] PlantSeaStar */
	{ 4, 2, 85 },  /* GridPos[5,3] PlantSeaStar */
	{ 5, 2, 85 },  /* GridPos[6,3] PlantSeaStar */
	{ 6, 2, 85 },  /* GridPos[7,3] PlantSeaStar */
	{ 3, 3, 85 },  /* GridPos[4,4] PlantSeaStar */
	{ 4, 3, 85 },  /* GridPos[5,4] PlantSeaStar */
	{ 5, 3, 85 },  /* GridPos[6,4] PlantSeaStar */
	{ 6, 4, 85 },  /* GridPos[7,5] PlantSeaStar */
	{ 3, 4, 85 },  /* GridPos[4,5] PlantSeaStar */
	{ 0, 2, 85 },  /* GridPos[1,3] PlantSeaStar */
	{ 3, 5, 85 },  /* GridPos[4,6] PlantSeaStar */
	{ 7, 5, 85 },  /* GridPos[8,6] PlantSeaStar */
	{ 7, 2, 85 },  /* GridPos[8,3] PlantSeaStar */
};

/* MiniGames_Level7_3 | TreasureIslandFrontLawn | MiniGames_Level7_3.json | 14 格 */
static const LookStarCheck LOOKSTAR_CHK_4[] = {
	{ 3, 0, 15 },  /* GridPos[4,1] PlantFeverStar */
	{ 3, 1, 15 },  /* GridPos[4,2] PlantFeverStar */
	{ 3, 2, 15 },  /* GridPos[4,3] PlantFeverStar */
	{ 3, 3, 15 },  /* GridPos[4,4] PlantFeverStar */
	{ 3, 4, 15 },  /* GridPos[4,5] PlantFeverStar */
	{ 4, 1, 15 },  /* GridPos[5,2] PlantFeverStar */
	{ 4, 2, 15 },  /* GridPos[5,3] PlantFeverStar */
	{ 4, 3, 15 },  /* GridPos[5,4] PlantFeverStar */
	{ 2, 2, 15 },  /* GridPos[3,3] PlantFeverStar */
	{ 1, 2, 15 },  /* GridPos[2,3] PlantFeverStar */
	{ 5, 2, 15 },  /* GridPos[6,3] PlantFeverStar */
	{ 6, 2, 15 },  /* GridPos[7,3] PlantFeverStar */
	{ 5, 3, 15 },  /* GridPos[6,4] PlantFeverStar */
	{ 6, 4, 15 },  /* GridPos[7,5] PlantFeverStar */
};

/* MiniGames_Level7_4 | TreasureIslandFrontLawnNight | MiniGames_Level7_4.json | 14 格 */
static const LookStarCheck LOOKSTAR_CHK_5[] = {
	{ 2, 2, 296 },  /* GridPos[3,3] PlantPotatoStar */
	{ 1, 2, 296 },  /* GridPos[2,3] PlantPotatoStar */
	{ 3, 2, 296 },  /* GridPos[4,3] PlantPotatoStar */
	{ 4, 2, 296 },  /* GridPos[5,3] PlantPotatoStar */
	{ 5, 2, 296 },  /* GridPos[6,3] PlantPotatoStar */
	{ 6, 2, 296 },  /* GridPos[7,3] PlantPotatoStar */
	{ 3, 3, 296 },  /* GridPos[4,4] PlantPotatoStar */
	{ 3, 1, 296 },  /* GridPos[4,2] PlantPotatoStar */
	{ 3, 0, 296 },  /* GridPos[4,1] PlantPotatoStar */
	{ 4, 1, 296 },  /* GridPos[5,2] PlantPotatoStar */
	{ 3, 4, 296 },  /* GridPos[4,5] PlantPotatoStar */
	{ 4, 3, 296 },  /* GridPos[5,4] PlantPotatoStar */
	{ 5, 3, 296 },  /* GridPos[6,4] PlantPotatoStar */
	{ 6, 4, 296 },  /* GridPos[7,5] PlantPotatoStar */
};

/* MiniGames_Level7_5 | UndeadVillageLawn | MiniGames_Level7_5.json | 14 格 */
static const LookStarCheck LOOKSTAR_CHK_6[] = {
	{ 1, 2, 322 },  /* GridPos[2,3] PlantStarCaltrop */
	{ 2, 2, 322 },  /* GridPos[3,3] PlantStarCaltrop */
	{ 3, 2, 322 },  /* GridPos[4,3] PlantStarCaltrop */
	{ 3, 1, 322 },  /* GridPos[4,2] PlantStarCaltrop */
	{ 3, 0, 322 },  /* GridPos[4,1] PlantStarCaltrop */
	{ 3, 3, 322 },  /* GridPos[4,4] PlantStarCaltrop */
	{ 3, 4, 322 },  /* GridPos[4,5] PlantStarCaltrop */
	{ 4, 2, 322 },  /* GridPos[5,3] PlantStarCaltrop */
	{ 5, 2, 322 },  /* GridPos[6,3] PlantStarCaltrop */
	{ 6, 2, 322 },  /* GridPos[7,3] PlantStarCaltrop */
	{ 4, 1, 322 },  /* GridPos[5,2] PlantStarCaltrop */
	{ 4, 3, 322 },  /* GridPos[5,4] PlantStarCaltrop */
	{ 5, 3, 322 },  /* GridPos[6,4] PlantStarCaltrop */
	{ 6, 4, 322 },  /* GridPos[7,5] PlantStarCaltrop */
};

/* MiniGames_Level7_6 | FrontlawnNightBig | MiniGames_Level7_6.json | 24 格 */
static const LookStarCheck LOOKSTAR_CHK_7[] = {
	{ 6, 3, 166 },  /* GridPos[7,4] PlantStarfruit */
	{ 5, 3, 166 },  /* GridPos[6,4] PlantStarfruit */
	{ 4, 2, 296 },  /* GridPos[5,3] PlantPotatoStar */
	{ 3, 2, 296 },  /* GridPos[4,3] PlantPotatoStar */
	{ 3, 1, 296 },  /* GridPos[4,2] PlantPotatoStar */
	{ 2, 3, 85 },  /* GridPos[3,4] PlantSeaStar */
	{ 1, 3, 85 },  /* GridPos[2,4] PlantSeaStar */
	{ 3, 3, 85 },  /* GridPos[4,4] PlantSeaStar */
	{ 4, 4, 15 },  /* GridPos[5,5] PlantFeverStar */
	{ 3, 4, 15 },  /* GridPos[4,5] PlantFeverStar */
	{ 3, 5, 15 },  /* GridPos[4,6] PlantFeverStar */
	{ 4, 3, 316 },  /* GridPos[5,4] PlantShootingStars */
	{ 5, 4, 322 },  /* GridPos[6,5] PlantStarCaltrop */
	{ 6, 5, 322 },  /* GridPos[7,6] PlantStarCaltrop */
	{ 5, 0, 296 },  /* GridPos[6,1] PlantPotatoStar */
	{ 6, 1, 296 },  /* GridPos[7,2] PlantPotatoStar */
	{ 7, 1, 166 },  /* GridPos[8,2] PlantStarfruit */
	{ 8, 2, 166 },  /* GridPos[9,3] PlantStarfruit */
	{ 8, 5, 322 },  /* GridPos[9,6] PlantStarCaltrop */
	{ 9, 6, 322 },  /* GridPos[10,7] PlantStarCaltrop */
	{ 0, 5, 15 },  /* GridPos[1,6] PlantFeverStar */
	{ 1, 6, 15 },  /* GridPos[2,7] PlantFeverStar */
	{ 0, 0, 85 },  /* GridPos[1,1] PlantSeaStar */
	{ 1, 1, 85 },  /* GridPos[2,2] PlantSeaStar */
};

static const LookStarLevel LOOKSTAR_LEVELS[] = {
	{ "Challenge_Level15_3", LOOKSTAR_CHK_0, 10 },
	{ "Level6_5", LOOKSTAR_CHK_1, 14 },
	{ "MiniGames_Level7_1", LOOKSTAR_CHK_2, 14 },
	{ "MiniGames_Level7_2", LOOKSTAR_CHK_3, 18 },
	{ "MiniGames_Level7_3", LOOKSTAR_CHK_4, 14 },
	{ "MiniGames_Level7_4", LOOKSTAR_CHK_5, 14 },
	{ "MiniGames_Level7_5", LOOKSTAR_CHK_6, 14 },
	{ "MiniGames_Level7_6", LOOKSTAR_CHK_7, 24 },
};
#define LOOKSTAR_LEVEL_COUNT \
	((int)(sizeof(LOOKSTAR_LEVELS) / sizeof(LOOKSTAR_LEVELS[0])))

#endif /* TD_LOOKSTAR_H */
