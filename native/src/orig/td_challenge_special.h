/* v296（2026-11-15）：白天关卡卡池补齐唤醒卡与底座。
 *   · CH_CONV_P2 补 豌豆睡莲（Challenge_Level8_2 是后院满水，无需陶盆）。
 *   · CH_CONV_P9 / P14 / P15 补 PlantCoffeebean：这些白天关卡卡池里有
 *     会白天睡觉的植物却没有普通咖啡豆；CHALLENGE_CONVEYOR 的 count 同步。 */
/* 自动生成，勿手改 —— 由 tools/gen_challenge_level.py 产出。
 * 挑战关的传送带 / 种子雨配置（复用 gameplay/conveyor_rules.c、rain_rules.c）。
 * 卡池里的植物均已过滤为 td_plant.h 中存在的名字，保证 *_level_supported() 通过。
 */
#ifndef TD_CHALLENGE_SPECIAL_H
#define TD_CHALLENGE_SPECIAL_H
#include "gameplay/conveyor_rules.h"
#include "gameplay/rain_rules.h"

static const RainPacketConfig CH_CONV_P0[] = { { "PlantFireSnowPea", 20, 5, 3, -1, 0 }, { "PlantHotDog", 10, 5, 3, -1, 0 }, { "PlantPeaWell", 10, 5, 4, -1, 0 }, { "PlantPuffPot", 15, 5, 2, -1, 0 }, { "PlantPotatoCobCannon", 5, 2, 2, -1, 0 }, { "PlantGarlicChomper", 10, 5, 2, -1, 0 }, { "PlantSquashKing", 5, 1, 2, -1, 0 }, { "PlantWallnutSquash", 5, 5, 2, -1, 0 }, { "PlantPumpkinCannon", 5, 2, 2, -1, 0 }, { "PlantCherryPea", 10, 1, 2, -1, 0 }, { "PlantJalaTorch", 10, 1, 2, -1, 0 } };
static const RainPacketConfig CH_CONV_P1[] = { { "PlantPeaPot", 30, 2, 3, -1, 0 }, { "PlantPeaCannon", 10, 1, 3, -1, 0 }, { "PlantSplitPea", 20, -1, 0, -1, 0 }, { "PlantNutleaf", 10, -1, 0, -1, 0 }, { "PlantPumpkinPea", 10, 3, 3, -1, 0 }, { "PlantFirenut", 20, 3, 3, -1, 0 } };
static const RainPacketConfig CH_CONV_P2[] = { { "PlantPeaCat", 35, -1, 0, 12, 0.1 }, { "PlantKabbageTail", 20, -1, 0, 9, 0.1 }, { "PlantWinterMelonCat", 10, 1, 5, 6, 0.1 }, { "PlantCatPumpkin", 10, -1, 0, -1, 0 }, { "PlantSeaNut", 10, 6, 3, -1, 0 }, { "PlantTanglekelp", 5, -1, 0, -1, 0 }, { "PlantTanglekelpH", 5, -1, 0, -1, 0 }, { "PlantPlanternTanglekelp", 5, -1, 0, -1, 0 }, { "PlantPeaLilyPad", 35, -1, 0, 12, 0.1 }
};
static const RainPacketConfig CH_CONV_P3[] = { { "PlantVIPNut", 10, 5, 5, -1, 0 }, { "PlantNutFlower", 5, 1, 3, -1, 0 }, { "PlantSunPad", 20, 8, 3, 12, 0.5 }, { "PlantWallnutSquash", 10, -1, 0, -1, 0 }, { "PlantPotatoCobCannon", 5, 5, 10, -1, 0 }, { "PlantPresentBox", 50, -1, 0, -1, 0 } };
static const RainPacketConfig CH_CONV_P4[] = { { "PlantGloompult", 15, 2, 2, -1, 0 }, { "PlantGloomSquash", 10, 1, 2, -1, 0 }, { "PlantButterGloomShroom", 10, 1, 2, -1, 0 }, { "PlantPot", 20, 8, 3, -1, 0 }, { "PlantPotGarlic", 15, -1, 0, -1, 0 }, { "PlantStarleaf", 10, -1, 0, -1, 0 }, { "PlantDoomShroomF", 5, -1, 0, -1, 0 }, { "PlantDisguiserCherry", 5, -1, 0, -1, 0 } };
static const RainPacketConfig CH_CONV_P5[] = { { "PlantHypnoShroomShooter", 10, 1, 3, -1, 0 }, { "PlantPeaPot", 10, 5, 3, -1, 0 }, { "PlantPot", 20, -1, 0, -1, 0 }, { "PlantPeaShooter", 20, 5, 2, -1, 0 }, { "PlantFirenut", 10, 5, 2, 5, 0.2 }, { "PlantHypnoShroom", 10, 1, 2, -1, 0 }, { "PlantHypnoGarlic", 10, 3, 2, -1, 0 }, { "PlantGargantuarShroom", 10, 1, 2, -1, 0 } };
static const RainPacketConfig CH_CONV_P6[] = { { "PlantDoomShroom", 10, -1, 0, -1, 0 }, { "PlantHypnoDoomShroom", 5, -1, 0, -1, 0 }, { "PlantHypnoShroom", 25, -1, 0, -1, 0 }, { "PlantGargantuarShroom", 10, -1, 0, -1, 0 }, { "PlantHypnoGarlic", 10, -1, 0, -1, 0 }, { "PlantWallnutSquash", 20, -1, 0, -1, 0 }, { "PlantJalaNut", 10, -1, 0, -1, 0 }, { "PlantMagnetMine", 10, -1, 0, -1, 0 } };
static const RainPacketConfig CH_CONV_P7[] = { { "PlantHypnoDoomShroom", 5, -1, 0, -1, 0 }, { "PlantGloompult", 10, -1, 0, -1, 0 }, { "PlantWinterMelonShroom", 5, -1, 0, -1, 0 }, { "PlantReCactus", 10, -1, 0, -1, 0 }, { "PlantFireSnowPea", 10, -1, 0, -1, 0 }, { "PlantMagnetnut", 10, -1, 0, -1, 0 }, { "PlantHypnoGarlic", 20, -1, 0, -1, 0 }, { "PlantGargantuarShroom", 10, -1, 0, -1, 0 }, { "PlantIcenut", 10, -1, 0, -1, 0 }, { "PlantPlanternSix", 10, -1, 0, -1, 0 } };
static const RainPacketConfig CH_CONV_P8[] = { { "ZombieNormal", 20, -1, 0, -1, 0 }, { "ZombieNormalCone", 15, -1, 0, -1, 0 }, { "ZombieNormalBucket", 10, -1, 0, -1, 0 }, { "ZombiePolevaulter", 10, -1, 0, -1, 0 }, { "ZombieNormalScreendoor", 10, -1, 0, -1, 0 }, { "ZombieNormalPeaShooterSingle", 15, -1, 0, -1, 0 }, { "ZombieNormalGatlingPea", 5, -1, 0, -1, 0 }, { "ZombieFootball", 5, -1, 0, -1, 0 }, { "ZombieJackson", 5, -1, 0, -1, 0 }, { "ZombieGargantuar", 5, -1, 0, -1, 0 }, { "PlantHypnoDoomShroom", 5, -1, 0, -1, 0 } };
static const RainPacketConfig CH_CONV_P9[] = { { "PlantMarigoldG", 10, 2, 3, 5, 0.1 }, { "PlantKabbageTail", 10, -1, 0, 3, 0.1 }, { "PlantCornpultM", 10, 2, 3, 3, 0.1 }, { "PlantWallnutABC_A", 8, -1, 0, 4, 0.1 }, { "PlantPumpkinPea", 20, 1, 3, 5, 0.2 }, { "PlantPotatoCobCannon", 10, -1, 0, 2, 0.1 }, { "PlantWallnutHole", 8, -1, 0, 3, 0.1 }, { "PlantIceSquash", 10, -1, 0, 2, 0.1 }, { "PlantJalaCherryBomb", 5, -1, 0, 1, 0.1 }, { "PlantCoffeebean", 10, -1, 0, -1, 0 }
};
static const RainPacketConfig CH_CONV_P10[] = { { "PlantGravebusterG", 6, -1, 0, -1, 0 }, { "PlantMariGoldMagnet", 2, -1, 0, -1, 0 }, { "PlantWallnutHole", 2, -1, 0, -1, 0 }, { "PlantHammerLight", 1, 1, 3, 1, 0.1 }, { "PlantFumeShroomC", 4, -1, 0, -1, 0 }, { "PlantImitaterW", 2, -1, 0, -1, 0 }, { "PlantTabooDoomShroom", 1, -1, 0, -1, 0 }, { "PlantSnowShroom", 1, -1, 0, -1, 0 }, { "PlantFeverBlover", 1, 1, 2, 1, 0.1 } };
static const RainPacketConfig CH_CONV_P11[] = { { "PlantCoffeeSheild", 30, -1, 0, -1, 0 }, { "PlantIceSquash", 5, -1, 0, -1, 0 }, { "PlantSunBomb", 5, -1, 0, -1, 0 }, { "PlantCornpultM", 20, -1, 0, -1, 0 }, { "PlantWinterMelonX", 20, -1, 0, -1, 0 }, { "PlantGWC", 10, -1, 0, -1, 0 }, { "PlantCatPot", 10, -1, 0, -1, 0 } };
static const RainPacketConfig CH_CONV_P12[] = { { "PlantThreePeaterZ", 40, 3, 3, 5, 0.1 }, { "PlantTorchwoodZ", 35, 3, 2.5, 5, 0.1 }, { "PlantCaltropZ", 30, 3, 2.5, 5, 0.1 }, { "PlantWallnutZ", 35, 3, 3, 5, 0.1 }, { "PlantCatTailZ", 40, 3, 3, 5, 0.1 }, { "PlantPot", 35, 3, 3, 6, 0.1 }, { "PlantHypnoBlover", 20, 1, 3, 2, 0.1 }, { "PlantCoffeeBlover", 20, 1, 3, 2, 0.1 }, { "PlantMoonGodBean", 60, -1, 0, 2, 0.1 } };
static const RainPacketConfig CH_CONV_P13[] = { { "PlantChomper", 20, 3, 3, 6, 0.1 }, { "PlantChomperBlow", 30, 3, 2.5, 6, 0.1 }, { "PlantChomperZ", 40, 5, 3, 15, 0.1 }, { "PlantPot", 50, 18, 2.5, 30, 0.5 }, { "PlantPumpkin", 25, 3, 2.5, 8, 0.5 }, { "PlantCherryBomb", 20, 1, 2.5, 3, 0.1 }, { "PlantMoonGodBean", 35, 1, 3, 3, 0.1 } };
static const RainPacketConfig CH_CONV_P14[] = { { "PlantHypnoShroomGhost", 4, 1, 3, 3, 0 }, { "PlantGloompult", 10, -1, 0, -1, 0 }, { "PlantPeashooterZ", 22, -1, 0, -1, 0 }, { "PlantMoonGodBean", 5, -1, 0, 2, 0 }, { "PlantChomperZ", 15, -1, 0, -1, 0 }, { "PlantNutpult", 15, -1, 0, -1, 0 }, { "PlantIceSquash", 5, -1, 0, 3, 0.1 }, { "PlantCoffeebean", 10, -1, 0, -1, 0 }
};
static const RainPacketConfig CH_CONV_P15[] = { { "PlantIceShroomGene", 50, 2, 3, 4, 0.1 }, { "PlantIceShroom", 15, -1, 0, 2, 0.1 }, { "PlantSnowBlover", 35, 1, 3, 3, 0.1 }, { "PlantIceSquash", 30, 2, 1.5, 3, 0.1 }, { "PlantIceBomb", 25, 1, 3, 2, 0.1 }, { "PlantJewelBomb", 50, 2, 3, -1, 0 }, { "PlantPlanternTanglekelp", 35, 1, 3, -1, 0 }, { "PlantCoffeebean", 10, -1, 0, -1, 0 }
};
static const ConveyorLevelConfig CHALLENGE_CONVEYOR[] = {
	{ "Challenge_Level5_1", "Default", 3, 4, 0.5, 10, CH_CONV_P0, 11, 0, 0, 0, 0 },
	{ "Challenge_Level7_3", "Default", 4, 2, 0.5, 10, CH_CONV_P1, 6, 0, 0, 0, 0 },
	{ "Challenge_Level8_2", "Default", 6, 4, 0.25, 10, CH_CONV_P2, 9, 0, 0, 0, 0 },
	{ "Challenge_Level9_2", "Default", 4, 4, 0.25, 10, CH_CONV_P3, 6, 0, 0, 0, 0 },
	{ "Challenge_Level10_2", "Default", 4, 2, 0.5, 10, CH_CONV_P4, 8, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond1_2", "Default", 3, 4, 0.5, 10, CH_CONV_P5, 8, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond2_1", "Default", 4, 2, 0.5, 10, CH_CONV_P6, 8, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond2_5", "Default", 4, 5, 0.5, 10, CH_CONV_P7, 10, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond2_6", "Default", 3, 1000000, 1, 10, CH_CONV_P8, 11, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond3_2", "Default", 6, 1, 0.1, 10, CH_CONV_P9, 10, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond5_2", "Default", 5, 3, 0.1, 10, CH_CONV_P10, 9, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond10_4", "Default", 8, 1, 1, 10, CH_CONV_P11, 7, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond11_2", "Default", 4, 2, 0.5, 10, CH_CONV_P12, 9, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond11_6", "Default", 4, 2, 0.25, 10, CH_CONV_P13, 7, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond12_5", "Sun", 5, 1, 1, 10, CH_CONV_P14, 8, 0, 0, 0, 0 },
	{ "Challenge_Level_Diamond13_3", "Default", 5, 3, 0.3, 10, CH_CONV_P15, 8, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};
#define CHALLENGE_CONVEYOR_COUNT 16

static const RainPacketConfig CH_RAIN_P0[] = { { "PlantGravebusterG", 10, -1, 0, -1, 0 }, { "PlantHammerLight", 5, -1, 0, -1, 0 }, { "PlantSunBean", 5, -1, 0, -1, 0 }, { "PlantCatFlower", 10, -1, 0, -1, 0 }, { "PlantFumeShroom", 5, -1, 0, -1, 0 }, { "PlantThreePeater", 5, -1, 0, -1, 0 }, { "PlantPeaShooter", 10, -1, 0, -1, 0 }, { "PlantSunflowerPea", 5, -1, 0, -1, 0 }, { "PlantCoffeebean", 5, -1, 0, -1, 0 }, { "PlantWallnut", 5, -1, 0, -1, 0 }, { "PlantTallnut", 5, -1, 0, -1, 0 }, { "PlantMagnetnut", 5, -1, 0, -1, 0 }, { "PlantJalapeno", 5, -1, 0, -1, 0 }, { "PlantSunBomb", 5, -1, 0, -1, 0 }, { "PlantReCactus", 5, -1, 0, -1, 0 }, { "PlantSnowPea", 5, -1, 0, -1, 0 }, { "PlantMelonpult", 5, -1, 0, -1, 0 } };
static const RainLevelConfig CHALLENGE_RAIN[] = {
	{ "Challenge_Level_Diamond5_5", "Default", 30.0000f, 6.0000f, CH_RAIN_P0, 17 },
	{ 0, 0, 0, 0, 0, 0 },
};
#define CHALLENGE_RAIN_COUNT 1

#endif /* TD_CHALLENGE_SPECIAL_H */
