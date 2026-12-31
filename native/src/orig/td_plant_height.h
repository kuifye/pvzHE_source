/* 自动生成，勿手改 —— tools/gen_plant_height.py
 * 来源：work/plant_full.json 的 height 字段
 *       （pck 内 Character Config 目录 .res 覆盖值 + C# 字段初值）
 *
 * 原作判据（两种用途，共用同一套 height 值）：
 *   1) TowerDefenseZombiePolevaulter.IsTallJumpBlocker
 *        -> candidate.instance.height >= CHARACTER_HEIGHT.TALL
 *      撑杆跳跳不过、跳跳僵尸要掉杆的「高植物」就是 height >= TALL 这类。
 *   2) TowerDefenseProjectile.CanHitCharacter
 *        -> checkHeight && projectileHeight > target.instance.height
 *      projectileHeight = min(2, 射手高度)，普通射手 = NORMAL(2)，
 *      所以豌豆打不到 LOW/GROUND 的矮植物（花盆 / 小喷菇 / 地刺…）。
 * PvZ1 硬编码 Tallnut / GiantWallnut 两种 seed，杂交版植物扩到 179 株，
 * 改成按高度数值判定，新增高植物只要重跑本脚本。
 *
 * 表外植物取默认 NORMAL(2) —— 未声明 height 的 282 株都是普通高度。
 * 注意：数值必须与 TowerDefenseEnum.CHARACTER_HEIGHT 一致
 *       （GROUND=0, LOW=1, NORMAL=2, TALL=3）。
 */
#ifndef TD_PLANT_HEIGHT_H
#define TD_PLANT_HEIGHT_H

#include <string.h>

/* TowerDefenseEnum.CHARACTER_HEIGHT */
#define TD_HEIGHT_GROUND 0
#define TD_HEIGHT_LOW    1
#define TD_HEIGHT_NORMAL 2
#define TD_HEIGHT_TALL   3

typedef struct { const char *name; int height; } TdPlantHeightRow;

static const TdPlantHeightRow TD_PLANT_HEIGHT[] = {
	{ "PlantCaltrop",                  1 },
	{ "PlantCaltropMelon",             1 },
	{ "PlantCaltropSnow",              1 },
	{ "PlantCaltropZ",                 1 },
	{ "PlantCatPot",                   1 },
	{ "PlantCherryMine",               1 },
	{ "PlantChomperPot",               0 },
	{ "PlantCorntrop",                 1 },
	{ "PlantFeverStar",                1 },
	{ "PlantFireTallnut",              3 },
	{ "PlantFumeSeaShroom",            1 },
	{ "PlantGardenSet",                1 },
	{ "PlantGarlic",                   1 },
	{ "PlantGarlicBird",               1 },
	{ "PlantGarlicTallnut",            3 },
	{ "PlantGatlingPot",               1 },
	{ "PlantGrowCoffeebean",           2 },
	{ "PlantHamburger",                3 },
	{ "PlantHotDog",                   1 },
	{ "PlantHurtTallnut",              3 },
	{ "PlantHypnoGarlic",              1 },
	{ "PlantHypnoPot",                 1 },
	{ "PlantHypnoSeed",                1 },
	{ "PlantIceSeaShroom",             1 },
	{ "PlantIceStinky",                1 },
	{ "PlantIceSunMine",               1 },
	{ "PlantIceTallnut",               3 },
	{ "PlantJalaPuffShroom",           1 },
	{ "PlantJalaSunShroom",            1 },
	{ "PlantLilyPad",                  1 },
	{ "PlantLilyPadMagic",             1 },
	{ "PlantLilyPot",                  1 },
	{ "PlantMagicRoot",                1 },
	{ "PlantMagnetMine",               1 },
	{ "PlantMedicPot",                 1 },
	{ "PlantMininut",                  1 },
	{ "PlantNutSeed",                  1 },
	{ "PlantPeaLilyPad",               1 },
	{ "PlantPeaPot",                   1 },
	{ "PlantPorTallnut",               3 },
	{ "PlantPot",                      1 },
	{ "PlantPotGarlic",                1 },
	{ "PlantPotQX",                    1 },
	{ "PlantPotSale",                  1 },
	{ "PlantPotSpike",                 0 },
	{ "PlantPotVampire",               1 },
	{ "PlantPotatoMine",               1 },
	{ "PlantPotatoMineQX",             1 },
	{ "PlantPotatoMineR",              1 },
	{ "PlantPotatoStar",               1 },
	{ "PlantPuffPot",                  1 },
	{ "PlantPuffShroom",               1 },
	{ "PlantPuffShroomCluster",        1 },
	{ "PlantPuffShroomElf",            1 },
	{ "PlantPumpkinFort",              3 },
	{ "PlantSeaNut",                   3 },
	{ "PlantSeaShroom",                1 },
	{ "PlantSeaShroomMagic",           1 },
	{ "PlantSeaStar",                  1 },
	{ "PlantSealeaf",                  1 },
	{ "PlantSpikeRock",                1 },
	{ "PlantStarCaltrop",              1 },
	{ "PlantStarRobot",                1 },
	{ "PlantStarfruit",                1 },
	{ "PlantSunMine",                  1 },
	{ "PlantSunPad",                   1 },
	{ "PlantSunPot",                   1 },
	{ "PlantSunShroomCharge",          1 },
	{ "PlantSunShroomO",               1 },
	{ "PlantTallnut",                  3 },
	{ "PlantTallnutArmed",             3 },
	{ "PlantTallnutPS",                3 },
	{ "PlantTallnutSurf",              3 },
	{ "PlantTallnutUmbrella",          3 },
	{ "PlantWaterPot",                 1 },
	{ "PlantWildMine",                 1 },
};
#define TD_PLANT_HEIGHT_COUNT \
	((int)(sizeof(TD_PLANT_HEIGHT) / sizeof(TD_PLANT_HEIGHT[0])))

/* 查植物高度；表外返回 NORMAL（C# 字段默认值）。 */
static inline int td_plant_height(const char *name) {
	if (!name) return TD_HEIGHT_NORMAL;
	for (int i = 0; i < TD_PLANT_HEIGHT_COUNT; ++i)
		if (!strcmp(TD_PLANT_HEIGHT[i].name, name))
			return TD_PLANT_HEIGHT[i].height;
	return TD_HEIGHT_NORMAL;
}

/* 高植物：撑杆跳跳不过 / 跳跳僵尸掉杆 / 投石车要抬高抛物线。 */
static inline int td_plant_is_tall(const char *name) {
	return td_plant_height(name) >= TD_HEIGHT_TALL;
}

#endif /* TD_PLANT_HEIGHT_H */
