/* 自动生成，勿手改 —— tools/gen_plant_anchor.py
 *
 * 每株植物的「根茎锚点修正」与「弹丸出膛点」，单位均为世界单位
 *（1 美术像素 = 1 世界单位），x 向右 / y 向下为正。
 *
 * anchor_dx : 加到 plant_visual_pose() 的 px 上，把「内容包围盒中心」
 *             对齐格子中心改为让「舞台 -sprite.offset」对齐格子中心。
 *             依据 AdobeAnimateSlot.cs:624 的 Translated(sprite.offset)。
 *             垂直方向暂不接入（cell_bottom / pad / floating_offset 的
 *             既有补偿链需要单独一轮验证），anchor_dy 仅留数据。
 * muzzle_x/y: 相对格子中心的出膛点，直接来自
 *             work/plant_muzzle_report.json 的 muzzle（gen_plant_muzzle.py
 *             已按 followSlotId / Head / 纯父链逐株决定是否补 offset，
 *             本表不再换算；report 的 offset_applied 可追溯）。
 * has_muzzle: 0 表示这株植物没有 FireComponent 发射点，C 侧应回退到
 *             原来的 grid_plant_muzzle_x / cell_shot_y，不要用 (0,0)。
 */
#ifndef PLANT_ANCHOR_CATALOG_H
#define PLANT_ANCHOR_CATALOG_H
#include <string.h>

/* 关掉即可整体回退到 v160 的「内容中心对齐 + 固定 ±22px 出膛」。 */
#ifndef PLANT_ROOT_ANCHOR_ENABLE
#define PLANT_ROOT_ANCHOR_ENABLE 1
#endif

typedef struct {
	const char *name;
	float anchor_dx;   /* 根茎锚点水平修正（世界单位） */
	float anchor_dy;   /* 根茎锚点垂直修正（暂未接入，仅留数据） */
	float muzzle_x;    /* 出膛点相对格子中心 x */
	float muzzle_y;    /* 出膛点相对格子中心 y（+ 向下） */
	unsigned char has_muzzle;
} PlantAnchor;

static const PlantAnchor PLANT_ANCHORS[] = {
	{ "PlantBYWZ",    0.025f,   -3.434f,    0.000f,    0.000f, 0 }, /* 备用物资 */
	{ "PlantButterGloomShroom",    0.363f,   -3.628f,    0.000f,    0.000f, 0 }, /* 黄油忧郁菇 */
	{ "PlantCactusBlover",   -0.223f,   -4.330f,    0.000f,    0.000f, 0 }, /* 仙人三叶草 */
	{ "PlantCardless",   -0.578f,   -5.778f,    0.000f,    0.000f, 0 }, /* 全息卡牌投影 */
	{ "PlantCatFlower",   -4.951f,   -2.888f,  -19.972f,  -16.456f, 1 }, /* 小猫向日葵 */
	{ "PlantCatPot",   -7.389f,   14.778f,   -7.000f,  -10.000f, 1 }, /* 猫砂盆 */
	{ "PlantCatPumpkin",  -13.336f,   11.738f,  -55.191f,   11.646f, 1 }, /* 猫窝 */
	{ "PlantCherryPea",    1.517f,   -4.309f,    0.000f,    0.000f, 0 }, /* 豌豆炸弹 */
	{ "PlantCoffeeleaf",   -2.484f,  -23.460f,    0.000f,    0.000f, 0 }, /* 咖啡伞 */
	{ "PlantCornpultM",   -5.846f,   -7.731f,  -41.308f,  -20.247f, 1 }, /* 磁力玉米投手 */
	{ "PlantCorntrop",    0.344f,   14.094f,    0.000f,    0.000f, 0 }, /* 玉米地刺 */
	{ "PlantDoomCobCannon",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 毁灭加农炮 */
	{ "PlantDoomShroomF",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 烈焰毁灭菇 */
	{ "PlantDoomTanglekelp",   -1.345f,   14.497f,    0.000f,    0.000f, 0 }, /* 毁灭海草 */
	{ "PlantFeverStar",   -0.902f,    5.415f,    0.000f,    0.000f, 0 }, /* 狂热星 */
	{ "PlantFireSnowPea",   -7.449f,  -17.843f,   30.600f,  -15.929f, 1 }, /* 冰火裂荚射手 */
	{ "PlantFireTallnut",   -8.385f,  -27.131f,    0.000f,    0.000f, 0 }, /* 冰炬高坚果 */
	{ "PlantFirenut",    2.835f,  -14.647f,    0.000f,    0.000f, 0 }, /* 火炬坚果 */
	{ "PlantFumeShroom",    4.710f,   -4.797f,    0.000f,    0.000f, 0 }, /* 大喷菇 */
	{ "PlantFumeShroomC",    1.215f,   -7.319f,    0.000f,    0.000f, 0 }, /* 樱桃大喷菇 */
	{ "PlantGargantuarShroom",   -4.767f,   -2.860f,    0.000f,    0.000f, 0 }, /* 红眼菇 */
	{ "PlantGarlicChomper",   23.002f,  -36.375f,    0.000f,    0.000f, 0 }, /* 大蒜大嘴花 */
	{ "PlantGarlicJalapeno",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 大蒜辣椒 */
	{ "PlantGatlingCat",    0.890f,   -2.739f,  -26.341f,  -26.134f, 1 }, /* 机枪香蒲 */
	{ "PlantGloomShroom",    0.455f,   -5.455f,    0.000f,    0.000f, 0 }, /* 忧郁菇 */
	{ "PlantSplitPea",   16.426f,   -2.383f,   30.504f,  -15.600f, 1 }, /* 裂荚射手 */
	{ "PlantGloomSquash",    0.258f,   -5.378f,    0.000f,    0.000f, 0 }, /* 窝瓜忧郁菇 */
	{ "PlantGloompult",  -15.094f,   -0.471f,  -66.601f,   -9.454f, 1 }, /* 忧郁菇投手 */
	{ "PlantGoldMelonpult",  -16.924f,   -9.089f,    0.000f,    0.000f, 0 }, /* 黄金西瓜投手 */
	{ "PlantGraveMine",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 墓碑埋雷者 */
	{ "PlantGravebusterG",    0.961f,   -9.996f,    0.000f,    0.000f, 0 }, /* 宝藏吞噬者 */
	{ "PlantHamburger",    1.338f,  -12.234f,    0.000f,    0.000f, 0 }, /* 汉堡射手 */
	{ "PlantHotDog",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 热狗射手 */
	{ "PlantHypnoDoomShroom",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 魅惑毁灭菇 */
	{ "PlantHypnoGarlic",    0.973f,  -20.432f,    0.000f,    0.000f, 0 }, /* 魅惑大蒜 */
	{ "PlantHypnoShroomShooter",   -3.506f,   -4.513f,   22.045f,   12.812f, 1 }, /* Cupid魅惑菇射手 */
	{ "PlantIceCactus",   -3.306f,   -8.750f,    3.850f,  -17.190f, 1 }, /* 寒冰仙人掌 */
	{ "PlantIceCobCannon",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 寒冰加农炮 */
	{ "PlantIceKing",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 寒冰菇王 */
	{ "PlantIceSeaShroom",   -1.204f,   18.049f,   19.011f,   24.234f, 1 }, /* 海冰菇 */
	{ "PlantIceSpearPea",    0.000f,    0.000f,   31.320f,  -14.897f, 1 }, /* 冰锥射手 */
	{ "PlantIceSquash",   -0.825f,   -5.858f,    0.000f,    0.000f, 0 }, /* 冰菇窝瓜 */
	{ "PlantIceSunMine",   -0.949f,    2.373f,    0.000f,    0.000f, 0 }, /* 寒光土豆雷 */
	{ "PlantIceSunShroom",   -0.977f,   -2.443f,    0.000f,    0.000f, 0 }, /* 寒光菇 */
	{ "PlantIceTallnut",    0.663f,  -21.751f,    0.000f,    0.000f, 0 }, /* 高冰果 */
	{ "PlantIcenut",    2.878f,   -6.714f,  -33.343f,   -1.696f, 1 }, /* 冰冻坚果 */
	{ "PlantImitaterW",    1.870f,   -1.169f,    0.000f,    0.000f, 0 }, /* 坚果模仿者 */
	{ "PlantJalaCherryBomb",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 樱桃辣椒 */
	{ "PlantJalaGhost",   -2.225f,   -4.719f,    0.000f,    0.000f, 0 }, /* 魔鬼辣椒 */
	{ "PlantJalaJoker",   -6.209f,   -3.675f,    0.000f,    0.000f, 0 }, /* 黄油Joker */
	{ "PlantJalaNut",   -5.250f,  -11.375f,    0.000f,    0.000f, 0 }, /* 火爆坚果 */
	{ "PlantJalaSunShroom",   -0.922f,   10.598f,    0.000f,    0.000f, 0 }, /* 辣椒阳光菇 */
	{ "PlantJalapult",  -13.174f,   -5.896f,    0.000f,    0.000f, 0 }, /* 川菜投手 */
	{ "PlantKabbageTail",  -12.505f,    0.339f,  -42.517f,  -19.805f, 1 }, /* 玉米卷香蒲 */
	{ "PlantMagicStoneNut",    0.000f,   -1.825f,    0.000f,    0.000f, 0 }, /* 魔法石坚果 */
	{ "PlantMagnetMine",   -1.809f,   -2.261f,    0.000f,    0.000f, 0 }, /* 磁力土豆雷 */
	{ "PlantMagnetShroomIce",   -2.304f,   -2.567f,  -42.335f,  -57.987f, 1 }, /* 寒冰磁力菇 */
	{ "PlantMagnetnut",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 磁力坚果 */
	{ "PlantMariGoldMagnet",    0.000f,   -5.688f,    0.000f,    0.000f, 0 }, /* 金盏吸金磁 */
	{ "PlantMelonnut",    2.410f,   -0.344f,    0.000f,    0.000f, 0 }, /* 西瓜坚果 */
	{ "PlantMelonpultSpike",  -17.889f,  -12.511f,  -47.356f,  -31.617f, 1 }, /* 地刺西瓜投手 */
	{ "PlantMoonGodBean",  -10.765f,  -29.365f,    0.000f,    0.000f, 0 }, /* 月神咖啡豆 */
	{ "PlantNutFlower",    1.430f,   -1.907f,    0.000f,    0.000f, 0 }, /* 坚果向日葵 */
	{ "PlantNutleaf",   -0.479f,   -3.350f,    0.000f,    0.000f, 0 }, /* 坚果保护伞 */
	{ "PlantNutpult",  -16.924f,  -11.394f,    0.000f,    0.000f, 0 }, /* 坚果投手 */
	{ "PlantPeaCannon",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 豌豆大炮 */
	{ "PlantPeaCat",   -6.987f,   -5.753f,  -21.533f,  -38.133f, 1 }, /* 豌豆香蒲 */
	{ "PlantPeaLilyPad",    4.723f,   16.443f,   -7.271f,   -5.013f, 1 }, /* 豌豆睡莲 */
	{ "PlantPeaPot",   -1.886f,   19.800f,   -7.250f,   -4.750f, 1 }, /* 豌豆花盆 */
	{ "PlantPeaWell",   -1.408f,  -17.394f,    0.000f,    0.000f, 0 }, /* 豌豆许愿池 */
	{ "PlantPinata",   -0.470f,   -5.172f,    0.000f,    0.000f, 0 }, /* 消消乐糖果 */
	{ "PlantPlanternSix",   -0.971f,   -6.309f,    0.000f,    0.000f, 0 }, /* 6号路灯花 */
	{ "PlantPotGarlic",    0.486f,   18.472f,    0.000f,    0.000f, 0 }, /* 大蒜花盆 */
	{ "PlantPotSpike",    0.890f,   19.144f,    0.000f,    0.000f, 0 }, /* 地刺花盆 */
	{ "PlantPowShroom",    4.367f,  -12.105f,    0.000f,    0.000f, 0 }, /* 辣椒大炮菇 */
	{ "PlantPuffPot",    0.947f,   18.000f,   -6.351f,  -10.150f, 1 }, /* 小盆菇 */
	{ "PlantPumpkinCannon",   -0.956f,    4.292f,    0.000f,    0.000f, 0 }, /* 南瓜加农炮 */
	{ "PlantPumpkinFire",    1.500f,    1.350f,    0.000f,    0.000f, 0 }, /* 火焰南瓜壳 */
	{ "PlantPumpkinFireIce",    2.027f,    0.458f,    0.000f,    0.000f, 0 }, /* 冰焰南瓜壳 */
	{ "PlantPumpkinSun",    6.661f,   17.405f,   48.520f,    5.256f, 1 }, /* 阳光南瓜掌 */
	{ "PlantReCactus",    0.000f,    0.000f,   30.179f,  -16.522f, 1 }, /* 双发仙人掌 */
	{ "PlantRelife",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 生命重塑者 */
	{ "PlantScaredySunShroom",   -3.163f,    0.452f,   -5.811f,  -20.967f, 1 }, /* 阳光胆小菇 */
	{ "PlantSeaNut",    0.120f,  -16.618f,   49.608f,  -35.282f, 1 }, /* 海坚果 */
	{ "PlantSeaStar",   -1.419f,    5.676f,   30.000f,  -18.000f, 1 }, /* 海洋星 */
	{ "PlantSnowBlover",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 寒冰三叶草 */
	{ "PlantSnowCornpult",   -4.889f,   -3.675f,    0.000f,    0.000f, 0 }, /* 寒冰投射手 */
	{ "PlantSnowPeaCat",   -8.036f,   -6.830f,    0.000f,    0.000f, 0 }, /* 寒冰香蒲 */
	{ "PlantSnowShroom",   -0.500f,  -33.009f,    0.000f,    0.000f, 0 }, /* 雪花寒冰菇 */
	{ "PlantSpikeShroom",    9.376f,   -7.254f,    0.000f,    0.000f, 0 }, /* 雷果子 */
	{ "PlantSpringFumeShroom",    5.953f,    5.953f,    0.000f,    0.000f, 0 }, /* QQ弹弹大喷菇 */
	{ "PlantSquashKing",   -2.365f,   -9.660f,    0.000f,    0.000f, 0 }, /* 窝瓜王 */
	{ "PlantSquidGloomShroom",    1.337f,   -0.891f,    0.000f,    0.000f, 0 }, /* 章鱼忧郁菇 */
	{ "PlantStarleaf",   -0.479f,   -3.350f,    0.000f,    0.000f, 0 }, /* 杨桃保护伞 */
	{ "PlantStressShroom",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 增压大喷菇 */
	{ "PlantSunBean",   -3.281f,  -41.250f,    0.000f,    0.000f, 0 }, /* 阳光豆 */
	{ "PlantSunBomb",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 阳光炸弹 */
	{ "PlantSunCactus",   -3.960f,  -10.020f,   31.425f,   -7.690f, 1 }, /* 骄阳仙人掌 */
	{ "PlantSunMine",   -1.899f,    2.373f,    0.000f,    0.000f, 0 }, /* 阳光土豆雷 */
	{ "PlantSunPad",   -2.109f,   10.231f,    0.000f,    0.000f, 0 }, /* 骄阳睡莲 */
	{ "PlantSunPeashooter",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 骄阳豌豆射手 */
	{ "PlantSunPot",   -0.875f,   16.625f,    0.000f,    0.000f, 0 }, /* 阳光花盆 */
	{ "PlantSunShroom",    1.355f,   -2.710f,    0.000f,    0.000f, 0 }, /* 阳光向日葵 */
	{ "PlantSunflowerPea",    0.000f,    0.000f,   -2.326f,    3.981f, 1 }, /* 豌豆向日葵 */
	{ "PlantSunpult",  -11.902f,   -6.143f,    0.000f,    0.000f, 0 }, /* 阳光菇投手 */
	{ "PlantTabooBean",    2.614f,  -22.559f,    0.000f,    0.000f, 0 }, /* 禁忌咖啡豆 */
	{ "PlantTabooDoomShroom",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 禁忌毁灭菇 */
	{ "PlantThreePeaterG",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 大蒜三线射手 */
	{ "PlantTwinKabbage",   -2.963f,    3.225f,  -20.588f,  -31.490f, 1 }, /* 双重玉米卷香蒲 */
	{ "PlantTwinSunShroom",   -1.382f,   -7.373f,    0.000f,    0.000f, 0 }, /* 双子阳光向日葵 */
	{ "PlantUmbrellaTorch",   -0.476f,   -7.147f,    0.000f,    0.000f, 0 }, /* 火炬保护伞 */
	{ "PlantVIPNut",   -0.461f,   -7.373f,    0.000f,    0.000f, 0 }, /* 至尊VIP坚果 */
	{ "PlantWallnutSquash",    2.385f,   -5.247f,    0.000f,    0.000f, 0 }, /* 窝瓜坚果 */
	{ "PlantWallnutZ",    3.718f,   -3.253f,    0.000f,    0.000f, 0 }, /* 僵尸坚果 */
	{ "PlantWildPea",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 狂野机枪射手 */
	{ "PlantWinterMelonCat",  -11.580f,   -3.945f,    0.000f,    0.000f, 0 }, /* 冰瓜香蒲 */
	{ "PlantWinterMelonShroom",    4.710f,   -4.797f,   -0.051f,  -15.327f, 1 }, /* 冰瓜大喷菇 */
	{ "PlantWinterMelonX",  -17.754f,  -15.864f,    0.000f,    0.000f, 0 }, /* 极寒冰瓜投手 */
	{ "PlantPeaShooterSingle",    0.000f,    0.000f,   29.030f,  -15.890f, 1 }, /* 豌豆射手 */
	{ "PlantSnowwood",    1.958f,   -7.833f,    0.000f,    0.000f, 0 }, /* 冰炬树桩 */
	{ "PlantBlover",   -0.966f,  -10.552f,    0.000f,    0.000f, 0 }, /* 三叶草 */
	{ "PlantCabbageCobX",   -6.932f,   -1.439f,  -31.386f,  -18.214f, 1 }, /* 玉米卷重炮手 */
	{ "PlantCabbagepult",  -13.833f,   -6.356f,  -43.082f,  -26.124f, 1 }, /* 卷心菜投手 */
	{ "PlantCactus",   -4.342f,   -5.037f,   16.806f,  -10.382f, 1 }, /* 仙人掌 */
	{ "PlantCaltrop",   -0.380f,   12.554f,    0.000f,    0.000f, 0 }, /* Caltrop */
	{ "PlantCatTail",   -5.533f,    0.695f,  -23.702f,  -32.055f, 1 }, /* 猫尾草 */
	{ "PlantCherryBomb",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 樱桃炸弹 */
	{ "PlantChomper",   10.734f,   -6.496f,    0.000f,    0.000f, 0 }, /* 大嘴花 */
	{ "PlantCobCannon",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 玉米加农炮 */
	{ "PlantCoffeebean",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 咖啡豆 */
	{ "PlantCornRotater",   -4.690f,   -0.335f,  -29.507f,   -4.717f, 1 }, /* 玉米旋转机 */
	{ "PlantCornpult",   -4.547f,   -2.232f,  -40.200f,  -40.100f, 1 }, /* 玉米投手 */
	{ "PlantDoomShroom",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 毁灭菇 */
	{ "PlantDoomShroomGar",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 红眼毁灭菇 */
	{ "PlantFireSnowPeaG",   -5.090f,  -16.769f,   30.600f,  -14.929f, 1 }, /* 冰火裂荚机枪射手 */
	{ "PlantGarlic",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 大蒜 */
	{ "PlantGatlingPea",    0.000f,    0.000f,   32.340f,  -16.120f, 1 }, /* 机枪射手 */
	{ "PlantGatlingPeaZ",    8.539f,    0.000f,   13.917f,  -22.950f, 1 }, /* GatlingPeaZ */
	{ "PlantGatlingPot",    2.840f,   22.247f,   -7.400f,   -2.000f, 1 }, /* 机枪花盆 */
	{ "PlantGoldMagnet",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 吸金磁 */
	{ "PlantGravebuster",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 墓碑吞噬者 */
	{ "PlantHypnoPatch",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 魅惑菇丛 */
	{ "PlantHypnoShroom",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 魅惑菇 */
	{ "PlantHypnoShroomIce",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 冰炬魅惑菇 */
	{ "PlantIceShroom",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 寒冰菇 */
	{ "PlantJalapeno",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 火爆辣椒 */
	{ "PlantLilyPad",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 睡莲 */
	{ "PlantLmitater",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* Lmitater */
	{ "PlantMagnetsShroom",   -3.563f,   -2.567f,    0.000f,    0.000f, 0 }, /* MagnetsShroom */
	{ "PlantMarigold",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 金盏花 */
	{ "PlantMelonpult",  -16.600f,   -9.993f,  -45.586f,  -33.017f, 1 }, /* 西瓜投手 */
	{ "PlantPeaShooter",    0.000f,    0.000f,   29.860f,  -16.347f, 1 }, /* 双发射手 */
	{ "PlantPlantern",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 路灯花 */
	{ "PlantPopcornpult",   -5.482f,   -3.012f,  -39.685f,  -21.583f, 1 }, /* 爆米花投手 */
	{ "PlantPot",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 花盆 */
	{ "PlantPotatoMine",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 土豆雷 */
	{ "PlantPuffShroom",    0.451f,    4.061f,   11.470f,   11.323f, 1 }, /* 小喷菇 */
	{ "PlantPumpkin",    2.000f,   21.277f,    0.000f,    0.000f, 0 }, /* 南瓜壳 */
	{ "PlantPumpkinFort",    2.050f,   -5.906f,    0.000f,    0.000f, 0 }, /* 南瓜堡垒 */
	{ "PlantScaredyShroom",   -5.532f,    2.305f,   11.988f,    9.289f, 1 }, /* 胆小菇 */
	{ "PlantSeaShroom",    0.447f,   22.194f,   22.811f,   21.569f, 1 }, /* 海蘑菇 */
	{ "PlantSnowPea",    0.000f,    0.000f,   29.840f,  -16.427f, 1 }, /* 寒冰射手 */
	{ "PlantSpikeRock",    0.000f,    8.627f,    0.000f,    0.000f, 0 }, /* 地刺王 */
	{ "PlantSpringFumeShroomIceCold",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 冰冰凉凉大喷菇 */
	{ "PlantSquash",    0.525f,   -2.727f,    0.000f,    0.000f, 0 }, /* 窝瓜 */
	{ "PlantStarfruit",   -0.473f,    7.100f,   30.000f,  -18.000f, 1 }, /* 杨桃 */
	{ "PlantSunFlower",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 向日葵 */
	{ "PlantSunShroomO",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* SunShroomO */
	{ "PlantTallnut",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 高坚果 */
	{ "PlantTallnutPS",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 原始钢刺果 */
	{ "PlantTanglekelp",   -1.286f,   12.679f,    0.000f,    0.000f, 0 }, /* 缠绕海草 */
	{ "PlantThreeCactus",    0.000f,    0.000f,   30.160f,  -16.080f, 1 }, /* 三叶仙人掌 */
	{ "PlantThreePeater",   -3.603f,    0.257f,   21.162f,   27.400f, 1 }, /* 三线射手 */
	{ "PlantTorchwood",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 火炬树桩 */
	{ "PlantTwinSunflower",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 双子向日葵 */
	{ "PlantUmbrellaleaf",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* Umbrellaleaf */
	{ "PlantWallnut",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 坚果墙 */
	{ "PlantWallnutBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* WallnutBowling */
	{ "PlantWinterMelon",  -18.967f,  -13.037f,  -44.794f,  -38.879f, 1 }, /* WinterMelon */
	{ "PlantApple",    0.000f,   -3.061f,    0.000f,    0.000f, 0 }, /* 苹果闹钟 */
	{ "PlantAppleGreen",    0.000f,   -3.061f,    0.000f,    0.000f, 0 }, /* 逆时闹钟 */
	{ "PlantBowlingEasterEgg",   -0.948f,   -0.474f,    0.000f,    0.000f, 0 }, /* BowlingEasterEgg */
	{ "PlantBowlingWallnutShooterBoom",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* BowlingWallnutShooterBoom */
	{ "PlantBowlingWallnutShooterNormal",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* BowlingWallnutShooterNormal */
	{ "PlantBungiSquash",    3.951f,   -9.193f,    0.000f,    0.000f, 0 }, /* 蹦极窝瓜 */
	{ "PlantCabbageCob",   -6.111f,   -0.291f,    0.000f,    0.000f, 0 }, /* 玉米卷迫击炮 */
	{ "PlantCabbagepultInside",  -14.331f,   -4.148f,    0.000f,    0.000f, 0 }, /* 内卷投手 */
	{ "PlantCactusQX",   -3.890f,    1.262f,   14.983f,   -9.864f, 1 }, /* 全息仙人掌 */
	{ "PlantCaltropMelon",   -0.446f,   20.089f,    0.000f,    0.000f, 0 }, /* CaltropMelon */
	{ "PlantCaltropSnow",   -0.267f,    9.333f,    0.000f,    0.000f, 0 }, /* 寒冰地刺 */
	{ "PlantCaltropZ",   -0.451f,   13.988f,    0.000f,    0.000f, 0 }, /* 僵尸地刺 */
	{ "PlantCatGatlingPea",   -2.769f,   -5.538f,    0.000f,    0.000f, 0 }, /* 猫猫星机枪 */
	{ "PlantCatTailTP",   -7.517f,   -7.778f,  -20.352f,  -42.550f, 1 }, /* 传送猫尾草 */
	{ "PlantCatTailZ",   -4.851f,    0.000f,    0.000f,    0.000f, 0 }, /* 僵尸猫尾草 */
	{ "PlantCattailMagic",    0.760f,    3.802f,    0.000f,    0.000f, 0 }, /* 魔法猫尾草 */
	{ "PlantCherryBean",    0.000f,   -4.194f,    0.000f,    0.000f, 0 }, /* 樱桃豆 */
	{ "PlantCherryMine",   -3.696f,    3.234f,    0.000f,    0.000f, 0 }, /* 樱桃土豆雷 */
	{ "PlantChomperBlow",   12.614f,   -8.732f,    0.000f,    0.000f, 0 }, /* 三叶大嘴花 */
	{ "PlantChomperMagic",   -1.503f,   -3.005f,    0.000f,    0.000f, 0 }, /* 魔法大嘴花 */
	{ "PlantChomperPot",   -1.418f,   10.402f,    0.000f,    0.000f, 0 }, /* 大嘴花盆 */
	{ "PlantChomperZ",   13.656f,   -8.779f,    0.000f,    0.000f, 0 }, /* 僵尸大嘴花 */
	{ "PlantCoffeeBlover",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 咖啡三叶草 */
	{ "PlantCoffeeSheild",   -1.898f,  -33.689f,    0.000f,    0.000f, 0 }, /* 护盾咖啡豆 */
	{ "PlantCoffeebeanSale",   -7.853f,  -39.266f,    0.000f,    0.000f, 0 }, /* 促销豆 */
	{ "PlantCornpultGene",   -8.438f,   -7.743f,  -40.789f,  -26.911f, 1 }, /* 基因玉米投手 */
	{ "PlantCubeBox",    1.150f,   -3.833f,    0.000f,    0.000f, 0 }, /* 魔方盒子 */
	{ "PlantDayVase",    0.961f,  -15.373f,    0.000f,    0.000f, 0 }, /* 日月罐子 */
	{ "PlantDiamondseed",    1.220f,    3.253f,  -34.295f,   18.451f, 1 }, /* 钻石种子 */
	{ "PlantDiceBomb",    1.740f,    2.685f,    0.000f,    0.000f, 0 }, /* 科技骰子炸弹 */
	{ "PlantDisguiserBlover",    0.000f,    5.873f,    0.000f,    0.000f, 0 }, /* 伪装的三叶草 */
	{ "PlantDisguiserCherry",    2.711f,    5.873f,    0.000f,    0.000f, 0 }, /* 伪装的樱桃炸弹 */
	{ "PlantDisguiserGatling",    3.904f,    3.416f,    0.000f,    0.000f, 0 }, /* 伪装的机枪射手 */
	{ "PlantDisguiserSunFlower",   -3.416f,    3.416f,    0.000f,    0.000f, 0 }, /* 伪装的向日葵 */
	{ "PlantEMPCherry",    0.806f,    1.462f,    0.000f,    0.000f, 0 }, /* 脉冲小樱桃 */
	{ "PlantEMPlantern",   -1.087f,   -2.785f,    0.000f,    0.000f, 0 }, /* 电磁路灯花 */
	{ "PlantEnergyBean",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 蓄能咖啡豆 */
	{ "PlantFeverBlover",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 狂热三叶草 */
	{ "PlantFirenutBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* FirenutBowling */
	{ "PlantFirework",    2.029f,    3.508f,    0.000f,    0.000f, 0 }, /* 潜艇烟花 */
	{ "PlantFumeSeaShroom",    0.470f,   18.952f,    0.000f,    0.000f, 0 }, /* 大海菇 */
	{ "PlantFumeShroomMagic",    5.086f,   -4.624f,    0.000f,    0.000f, 0 }, /* 魔法大喷菇 */
	{ "PlantGWC",  -12.019f,   -7.212f,    0.000f,    0.000f, 0 }, /* 狗尾草 */
	{ "PlantGarCobCannon",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 僵尸加农炮 */
	{ "PlantGardenSet",   -0.926f,    2.315f,    0.000f,    0.000f, 0 }, /* 花园套装 */
	{ "PlantGarlicBird",   -4.865f,  -20.432f,    0.000f,    0.000f, 0 }, /* 蒜鸟 */
	{ "PlantGarlicBomb",    0.112f,  -28.548f,    0.000f,    0.000f, 0 }, /* 大蒜炸弹 */
	{ "PlantGarlicTallnut",   -0.321f,  -34.505f,    0.000f,    0.000f, 0 }, /* 大蒜高坚果 */
	{ "PlantGarlicWood",    1.473f,  -16.208f,    0.000f,    0.000f, 0 }, /* 大蒜火炬树桩 */
	{ "PlantGatlingCabbage",   -7.658f,   -6.509f,    0.000f,    0.000f, 0 }, /* 机枪卷心菜投手 */
	{ "PlantGhostbuster",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 幽灵吞噬者 */
	{ "PlantGiftMachine",    2.436f,  -15.709f,    0.000f,    0.000f, 0 }, /* 礼盒机 */
	{ "PlantGoldCat",   -4.970f,   -3.727f,  -23.703f,  -34.714f, 1 }, /* 招财猫 */
	{ "PlantGoldHammer",    0.610f,  -15.238f,    0.000f,    0.000f, 0 }, /* 黄金锤子 */
	{ "PlantGoldPea",   -2.575f,   -5.580f,   32.250f,  -18.678f, 1 }, /* 吸金磁射手 */
	{ "PlantGravebomber",   -1.301f,   -4.246f,    0.000f,    0.000f, 0 }, /* 墓碑爆破者 */
	{ "PlantGuardNut",   10.222f,   -7.767f,    0.000f,    0.000f, 0 }, /* 坚果护卫 */
	{ "PlantHWC",   -6.738f,   -6.257f,    0.000f,    0.000f, 0 }, /* 狐尾草 */
	{ "PlantHammerLight",    0.610f,  -15.238f,    0.000f,    0.000f, 0 }, /* 荧光木槌 */
	{ "PlantHurtTallnut",   -0.967f,  -16.931f,    0.000f,    0.000f, 0 }, /* 受伤的高坚果 */
	{ "PlantHypnoBean",    0.230f,  -18.949f,    0.000f,    0.000f, 0 }, /* 魅惑咖啡豆 */
	{ "PlantHypnoBlover",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 魅惑三叶草 */
	{ "PlantHypnoPot",   -1.455f,   21.333f,    0.000f,    0.000f, 0 }, /* 魅惑花盆 */
	{ "PlantHypnoSeed",    0.405f,   17.027f,    0.000f,    0.000f, 0 }, /* HypnoSeed */
	{ "PlantHypnoShroomGhost",   -2.275f,    2.275f,    0.000f,    0.000f, 0 }, /* 鬼影魅惑菇 */
	{ "PlantHypnoShroomLight",   -2.027f,   -0.355f,    0.000f,    0.000f, 0 }, /* 荧光魅惑菇 */
	{ "PlantHypnoShroomSun",   -1.925f,   -0.481f,    0.000f,    0.000f, 0 }, /* 阳光魅惑菇 */
	{ "PlantIceBomb",   -0.908f,   -0.603f,    0.000f,    0.000f, 0 }, /* 寒冰炸弹 */
	{ "PlantIceKelp",   -1.286f,   -1.607f,    0.000f,    0.000f, 0 }, /* 寒冰海草 */
	{ "PlantIceShroomGene",   -0.461f,    1.843f,    0.000f,    0.000f, 0 }, /* 基因寒冰菇 */
	{ "PlantIceStinky",    7.607f,   10.459f,    0.000f,    0.000f, 0 }, /* 水晶蜗牛 */
	{ "PlantIcenutBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* IcenutBowling */
	{ "PlantInsaniKelp",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 怪怪水草 */
	{ "PlantJalaNutBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* JalaNutBowling */
	{ "PlantJalaPurify",   -8.444f,   -6.587f,    0.000f,    0.000f, 0 }, /* 净化辣椒 */
	{ "PlantJalaTorch",   -1.588f,   -9.436f,    0.000f,    0.000f, 0 }, /* 火炬辣椒 */
	{ "PlantJalaVase",   -3.314f,   -6.214f,    0.000f,    0.000f, 0 }, /* 泡椒罐子 */
	{ "PlantJalapenopepe",    0.339f,   -0.698f,    0.000f,    0.000f, 0 }, /* 泡椒炸弹 */
	{ "PlantJewelBomb",    2.288f,    3.972f,    0.000f,    0.000f, 0 }, /* 宝石炸弹 */
	{ "PlantKelpMine",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 缠绕水雷 */
	{ "PlantLampShroom",    2.447f,   -9.895f,    0.000f,    0.000f, 0 }, /* 灵感菇 */
	{ "PlantLightBean",   -0.779f,  -18.801f,    0.000f,    0.000f, 0 }, /* 荧光豆 */
	{ "PlantLilyLeaf",   -0.957f,  -41.130f,    0.000f,    0.000f, 0 }, /* 荷叶伞 */
	{ "PlantLilyPadMagic",   -0.398f,   19.880f,    0.000f,    0.000f, 0 }, /* 魔法睡莲 */
	{ "PlantLilyPot",    0.000f,   16.319f,    0.000f,    0.000f, 0 }, /* 花盆睡莲 */
	{ "PlantLuckyBlover",   -0.600f,  -33.000f,    0.000f,    0.000f, 0 }, /* 幸运四叶草 */
	{ "PlantMagicBean",   -0.920f,  -19.770f,    0.000f,    0.000f, 0 }, /* 魔术咖啡豆 */
	{ "PlantMagicRoot",    0.757f,   13.907f,    0.000f,    0.000f, 0 }, /* 魔法树根 */
	{ "PlantMagnetBomb",    0.199f,   -2.272f,    0.000f,    0.000f, 0 }, /* 磁力樱桃炸弹 */
	{ "PlantMagnetPumpkin",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 磁力南瓜壳 */
	{ "PlantMagnetShroomDM",   -2.510f,   -1.707f,    0.000f,    0.000f, 0 }, /* 毁灭磁力菇 */
	{ "PlantMagnetnutBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* MagnetnutBowling */
	{ "PlantMagnetshroomS",    0.000f,    0.000f,  -42.335f,  -57.987f, 1 }, /* 杨桃磁力菇 */
	{ "PlantMarigoldG",    0.000f,   -3.401f,   -0.906f,  -11.486f, 1 }, /* 财神金盏花 */
	{ "PlantMedicPlantern",   -0.486f,    3.886f,    0.000f,    0.000f, 0 }, /* 治愈路灯花 */
	{ "PlantMedicPot",    0.000f,   20.575f,    0.000f,    0.000f, 0 }, /* 治愈花盆 */
	{ "PlantMelonnutBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* MelonnutBowling */
	{ "PlantMiniPinata",    0.948f,    2.370f,    0.000f,    0.000f, 0 }, /* 迷你软糖 */
	{ "PlantMininut",    5.000f,   19.091f,    0.000f,    0.000f, 0 }, /* Mininut */
	{ "PlantMoneyNut",  -11.576f,    0.965f,    0.000f,    0.000f, 0 }, /* 坚果存钱罐 */
	{ "PlantNutSeed",    0.000f,   16.755f,    0.000f,    0.000f, 0 }, /* 瓜子 */
	{ "PlantPanGoldBean",   -1.022f,  -19.150f,    0.000f,    0.000f, 0 }, /* 淘金豆 */
	{ "PlantPeaShooterMagic",    2.795f,   -1.864f,    0.000f,    0.000f, 0 }, /* 魔法豌豆射手 */
	{ "PlantPeaVase",    0.000f,   -5.320f,    0.000f,    0.000f, 0 }, /* 罐子豌豆射手 */
	{ "PlantPeashooterZ",    6.876f,    3.056f,    0.000f,    0.000f, 0 }, /* 僵尸豌豆射手 */
	{ "PlantPiratePeater",   -4.000f,   -7.000f,    0.000f,    0.000f, 0 }, /* 海盗三线射手 */
	{ "PlantPlanternTanglekelp",   -1.559f,    1.905f,    0.000f,    0.000f, 0 }, /* 缠绕灯草 */
	{ "PlantPlanternTime",   -0.481f,  -10.825f,    0.000f,    0.000f, 0 }, /* 时光路灯花 */
	{ "PlantPorTallnut",    1.451f,  -16.931f,    0.000f,    0.000f, 0 }, /* 传送门高坚果 */
	{ "PlantPotQX",   -0.188f,   12.183f,    0.000f,    0.000f, 0 }, /* 全息投影花盆 */
	{ "PlantPotSale",    0.000f,   22.055f,    0.000f,    0.000f, 0 }, /* 促销花盆 */
	{ "PlantPotVampire",    0.474f,   23.227f,    0.000f,    0.000f, 0 }, /* 吸血花盆 */
	{ "PlantPotatoCobCannon",    1.125f,    2.062f,    0.000f,    0.000f, 0 }, /* 土豆加农炮 */
	{ "PlantPotatoMineQX",   -0.879f,   -2.016f,    0.000f,    0.000f, 0 }, /* 全息土豆雷 */
	{ "PlantPotatoMineR",   -1.899f,    2.373f,    0.000f,    0.000f, 0 }, /* 火爆地雷 */
	{ "PlantPotatoSquash",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 土豆窝瓜雷 */
	{ "PlantPotatoStar",    0.000f,    2.973f,    0.000f,    0.000f, 0 }, /* 土杨桃 */
	{ "PlantPresentBox",    0.000f,   19.515f,    0.000f,    0.000f, 0 }, /* 抽奖盒子 */
	{ "PlantPresentBoxGreen",    0.737f,   21.533f,    0.000f,    0.000f, 0 }, /* 自费盒子 */
	{ "PlantPrimalNut",    2.380f,   -3.331f,    0.000f,    0.000f, 0 }, /* 原始坚果 */
	{ "PlantPuffShroomElf",   -0.500f,    3.716f,    0.000f,    0.000f, 0 }, /* 精灵小喷菇 */
	{ "PlantPumpLantern",    0.000f,    0.479f,    0.000f,    0.000f, 0 }, /* 南瓜灯 */
	{ "PlantPumpSled",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 巨型南瓜雪橇 */
	{ "PlantPumpkinBig",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 巨型南瓜壳 */
	{ "PlantPumpkinNut",    1.500f,   20.000f,    0.000f,    0.000f, 0 }, /* 坚果南瓜壳 */
	{ "PlantPumpkinPea",    1.000f,   18.500f,    0.000f,    0.000f, 0 }, /* 豆荚壳 */
	{ "PlantPumpkinPult",   -7.822f,    7.822f,    0.000f,    0.000f, 0 }, /* 南瓜投手 */
	{ "PlantPumpkinRobot",    1.000f,   20.500f,    0.000f,    0.000f, 0 }, /* 机械防爆南瓜 */
	{ "PlantPumpkinWizard",    1.421f,  -17.056f,    0.000f,    0.000f, 0 }, /* 巫师南瓜 */
	{ "PlantQueenSunFlower",   -0.725f,    5.429f,    0.000f,    0.000f, 0 }, /* 向日葵女王 */
	{ "PlantRichwood",    3.525f,  -11.458f,    0.000f,    0.000f, 0 }, /* 宝藏树桩 */
	{ "PlantRobot",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 植物组合机甲 */
	{ "PlantSWC",   -5.801f,    4.016f,    0.000f,    0.000f, 0 }, /* 鼠尾草 */
	{ "PlantScaredyShroomElf",   -6.623f,    3.532f,    0.000f,    0.000f, 0 }, /* 精灵胆小菇 */
	{ "PlantSeaShroomMagic",   -5.873f,   17.620f,    0.000f,    0.000f, 0 }, /* 魔法海蘑菇 */
	{ "PlantSealeaf",   -1.811f,   18.857f,   22.811f,   21.569f, 1 }, /* 海叶伞 */
	{ "PlantShootingStars",    1.020f,   -2.630f,    0.000f,    0.000f, 0 }, /* 流星 */
	{ "PlantSnowManPea",    1.284f,  -10.700f,    0.000f,    0.000f, 0 }, /* 雪球射手 */
	{ "PlantSpikeChomper",   11.288f,  -16.196f,    0.000f,    0.000f, 0 }, /* 大王钢齿花 */
	{ "PlantSplitPeaCat",   -7.010f,   -4.820f,    0.000f,    0.000f, 0 }, /* 裂荚香蒲 */
	{ "PlantSquashCandy",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 窝瓜跳跳糖 */
	{ "PlantSquashVase",    1.418f,   -3.310f,    0.000f,    0.000f, 0 }, /* 罐子窝瓜 */
	{ "PlantStarCaltrop",   -0.479f,    9.093f,    0.000f,    0.000f, 0 }, /* 地刺杨桃 */
	{ "PlantStarPeater",    6.000f,   -1.500f,    0.000f,    0.000f, 0 }, /* 杨桃三线射手 */
	{ "PlantStarRobot",   -0.478f,    9.565f,   30.000f,  -18.000f, 1 }, /* 机械杨桃 */
	{ "PlantSunFlagbean",    1.281f,  -14.222f,    0.000f,    0.000f, 0 }, /* 旗帜阳光豆 */
	{ "PlantSunFlowerMagic",   -1.401f,   -7.005f,    0.000f,    0.000f, 0 }, /* 魔法向日葵 */
	{ "PlantSunFlowerQX",    2.438f,    4.062f,    0.000f,    0.000f, 0 }, /* 全息向日葵 */
	{ "PlantSunFlowerZ",    2.289f,    0.916f,    0.000f,    0.000f, 0 }, /* 僵尸向日葵 */
	{ "PlantSunGodBean",   -8.316f,  -24.009f,    0.000f,    0.000f, 0 }, /* 太阳神咖啡豆 */
	{ "PlantSunShroomCharge",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 充能阳光菇 */
	{ "PlantSunTransfer",   -0.687f,  -20.547f,    0.000f,    0.000f, 0 }, /* 阳光中转站 */
	{ "PlantTallnutArmed",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 装甲高坚果 */
	{ "PlantTallnutSurf",    0.431f,  -15.081f,    0.000f,    0.000f, 0 }, /* 洋流高坚果 */
	{ "PlantTallnutUmbrella",   -0.139f,  -21.522f,    0.000f,    0.000f, 0 }, /* 叶子高坚果 */
	{ "PlantTanglekelpH",   -1.286f,   12.679f,    0.000f,    0.000f, 0 }, /* 魅惑海草 */
	{ "PlantThreeCornpult",   -4.570f,   -2.742f,    0.000f,    0.000f, 0 }, /* 三线玉米投手 */
	{ "PlantThreeHybirdPeater",    6.500f,    1.000f,    0.000f,    0.000f, 0 }, /* 杂交三线射手 */
	{ "PlantThreePeaterU",    5.000f,   -1.500f,    0.000f,    0.000f, 0 }, /* 浴火三线射手 */
	{ "PlantThreePeaterZ",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* 僵尸三线射手 */
	{ "PlantTorchwoodStar",    0.979f,   -7.833f,    0.000f,    0.000f, 0 }, /* 杨桃树桩 */
	{ "PlantTorchwoodZ",    1.469f,   -7.833f,    0.000f,    0.000f, 0 }, /* 僵尸火炬树桩 */
	{ "PlantUpgradebean",   -2.730f,  -38.680f,    0.000f,    0.000f, 0 }, /* 升值豆 */
	{ "PlantGrowCoffeebean",   -2.730f,  -38.680f,    0.000f,    0.000f, 0 }, /* 成长咖啡豆 */
	{ "PlantVIPNutBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* VIPNutBowling */
	{ "PlantWallnutABC_A",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* WallnutABC_A */
	{ "PlantWallnutABC_B",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* WallnutABC_B */
	{ "PlantWallnutABC_C",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* WallnutABC_C */
	{ "PlantWallnutHole",    2.370f,   -0.474f,    0.000f,    0.000f, 0 }, /* 坑洞坚果 */
	{ "PlantWallnutHoleBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* WallnutHoleBowling */
	{ "PlantWallnutQX",    0.006f,   -5.850f,    0.000f,    0.000f, 0 }, /* 全息激光坚果 */
	{ "PlantWallnutSale",    0.460f,   -1.381f,    0.000f,    0.000f, 0 }, /* 促销坚果 */
	{ "PlantWallnutShooter",    4.347f,    5.312f,    0.000f,    0.000f, 0 }, /* WallnutShooter */
	{ "PlantWallnutSquashBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* WallnutSquashBowling */
	{ "PlantWallnutZBowling",    0.000f,    0.000f,    0.000f,    0.000f, 0 }, /* WallnutZBowling */
	{ "PlantWildMine",   -4.272f,    2.373f,    0.000f,    0.000f, 0 }, /* 狂野土豆雷 */
};

#define PLANT_ANCHOR_COUNT ((int)(sizeof(PLANT_ANCHORS)/sizeof(PLANT_ANCHORS[0])))

static inline const PlantAnchor *plant_anchor_of(const char *name) {
	if (!name) return 0;
	for (int i = 0; i < PLANT_ANCHOR_COUNT; ++i)
		if (!strcmp(PLANT_ANCHORS[i].name, name)) return &PLANT_ANCHORS[i];
	return 0;
}

#endif /* PLANT_ANCHOR_CATALOG_H */
