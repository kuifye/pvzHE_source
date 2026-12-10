/* 自动生成，勿手改 —— tools/gen_plant_muzzle.py
 *
 * 每株植物的弹丸出膛点（相对格子中心 / 植物根，世界单位）。
 * *** 这是中间产物，C 侧请不要 include 本表 ***
 * C 侧实际查 gen_plant_anchor.py 合成的 plant_anchor_catalog.h。
 * 数据来源：pck 战斗场景 .scn 里 firePosMarkerPaths 指向的 Marker2D，
 * 经跟随图层 Idle 首帧 stage 仿射变换：stage = layer_pose * marker_local。
 * 两种父子链的坐标系不同，不能一刀切加 sprite.offset：
 *   followSlotId（AdobeAnimateSlot）：slot.Transform 含 offset，
 *     muzzle_rel = stage + sprite.offset；
 *   followParentSpriteLayerId / 纯父链（Head、杨桃族）：
 *     child_transform 已抵消 parent visual offset，muzzle_rel = stage。
 * 逐株实际加了多少见 work/plant_muzzle_report.json 的 offset_applied /
 * coord_frame；画布 stage 原值见 muzzle_stage（供诊断图画点）。
 * 坐标约定：x 向右为正，y 向下为正；
 * 1 美术像素 = 1 世界单位，无需缩放或符号翻转。
 */
#ifndef PLANT_MUZZLE_CATALOG_H
#define PLANT_MUZZLE_CATALOG_H

typedef struct {
	const char *name;
	float muzzle_x;  /* 出膛点相对格子中心的 x（世界单位，+ 朝右） */
	float muzzle_y;  /* 出膛点相对格子中心的 y（世界单位，+ 朝下） */
} PlantMuzzle;

static const PlantMuzzle PLANT_MUZZLES[] = {
	{ "PlantCabbageCobX",   -31.386f,   -18.214f }, /* CabbageCobX */
	{ "PlantCabbagepult",   -43.082f,   -26.124f }, /* Cabbagepult */
	{ "PlantCactus",    16.806f,   -10.382f }, /* Cactus */
	{ "PlantCactusQX",    14.983f,    -9.864f }, /* CactusQX */
	{ "PlantCatFlower",   -19.972f,   -16.456f }, /* CatFlower */
	{ "PlantCatPot",    -7.000f,   -10.000f }, /* CatPot */
	{ "PlantCatPumpkin",   -55.191f,    11.646f }, /* CatPumpkin */
	{ "PlantCatTail",   -23.702f,   -32.055f }, /* CatTail */
	{ "PlantCatTailTP",   -20.352f,   -42.550f }, /* CatTailTP */
	{ "PlantCornRotater",   -29.507f,    -4.717f }, /* CornRotater */
	{ "PlantCornpult",   -40.200f,   -40.100f }, /* Cornpult */
	{ "PlantCornpultGene",   -40.789f,   -26.911f }, /* CornpultGene */
	{ "PlantCornpultM",   -41.308f,   -20.247f }, /* CornpultM */
	{ "PlantDiamondseed",   -34.295f,    18.451f }, /* Diamondseed */
	{ "PlantFireSnowPea",    30.600f,   -15.929f }, /* FireSnowPea */
	{ "PlantFireSnowPeaG",    30.600f,   -14.929f }, /* FireSnowPeaG */
	{ "PlantGatlingCat",   -26.341f,   -26.134f }, /* GatlingCat */
	{ "PlantGatlingPea",    32.340f,   -16.120f }, /* GatlingPea */
	{ "PlantGatlingPeaZ",    13.917f,   -22.950f }, /* GatlingPeaZ */
	{ "PlantGatlingPot",    -7.400f,    -2.000f }, /* GatlingPot */
	{ "PlantGloompult",   -66.601f,    -9.454f }, /* Gloompult */
	{ "PlantGoldCat",   -23.703f,   -34.714f }, /* GoldCat */
	{ "PlantGoldPea",    32.250f,   -18.678f }, /* GoldPea */
	{ "PlantHypnoShroomShooter",    22.045f,    12.812f }, /* HypnoShroomShooter */
	{ "PlantIceCactus",     3.850f,   -17.190f }, /* IceCactus */
	{ "PlantIceSeaShroom",    19.011f,    24.234f }, /* IceSeaShroom */
	{ "PlantIceSpearPea",    31.320f,   -14.897f }, /* IceSpearPea */
	{ "PlantIcenut",   -33.343f,    -1.696f }, /* Icenut */
	{ "PlantKabbageTail",   -42.517f,   -19.805f }, /* KabbageTail */
	{ "PlantMagnetShroomIce",   -42.335f,   -57.987f }, /* MagnetShroomIce */
	{ "PlantMagnetshroomS",   -42.335f,   -57.987f }, /* MagnetshroomS */
	{ "PlantMarigoldG",    -0.906f,   -11.486f }, /* MarigoldG */
	{ "PlantMelonpult",   -45.586f,   -33.017f }, /* Melonpult */
	{ "PlantMelonpultSpike",   -47.356f,   -31.617f }, /* MelonpultSpike */
	{ "PlantPeaCat",   -21.533f,   -38.133f }, /* PeaCat */
	{ "PlantPeaLilyPad",    -7.271f,    -5.013f }, /* PeaLilyPad */
	{ "PlantPeaPot",    -7.250f,    -4.750f }, /* PeaPot */
	{ "PlantPeaShooter",    29.860f,   -16.347f }, /* PeaShooter */
	{ "PlantPeaShooterSingle",    29.030f,   -15.890f }, /* PeaShooterSingle */
	{ "PlantPopcornpult",   -39.685f,   -21.583f }, /* Popcornpult */
	{ "PlantPuffPot",    -6.351f,   -10.150f }, /* PuffPot */
	{ "PlantPuffShroom",    11.470f,    11.323f }, /* PuffShroom */
	{ "PlantPumpkinSun",    48.520f,     5.256f }, /* PumpkinSun */
	{ "PlantReCactus",    30.179f,   -16.522f }, /* ReCactus */
	{ "PlantScaredyShroom",    11.988f,     9.289f }, /* ScaredyShroom */
	{ "PlantScaredySunShroom",    -5.811f,   -20.967f }, /* ScaredySunShroom */
	{ "PlantSeaNut",    49.608f,   -35.282f }, /* SeaNut */
	{ "PlantSeaShroom",    22.811f,    21.569f }, /* SeaShroom */
	{ "PlantSeaStar",    30.000f,   -18.000f }, /* SeaStar */
	{ "PlantSealeaf",    22.811f,    21.569f }, /* Sealeaf */
	{ "PlantSnowPea",    29.840f,   -16.427f }, /* SnowPea */
	{ "PlantSplitPea",    30.504f,   -15.600f }, /* SplitPea */
	{ "PlantStarRobot",    30.000f,   -18.000f }, /* StarRobot */
	{ "PlantStarfruit",    30.000f,   -18.000f }, /* Starfruit */
	{ "PlantSunCactus",    31.425f,    -7.690f }, /* SunCactus */
	{ "PlantSunflowerPea",    -2.326f,     3.981f }, /* SunflowerPea */
	{ "PlantThreeCactus",    30.160f,   -16.080f }, /* ThreeCactus */
	{ "PlantThreePeater",    21.162f,    27.400f }, /* ThreePeater */
	{ "PlantTwinKabbage",   -20.588f,   -31.490f }, /* TwinKabbage */
	{ "PlantWinterMelon",   -44.794f,   -38.879f }, /* WinterMelon */
	{ "PlantWinterMelonShroom",    -0.051f,   -15.327f }, /* WinterMelonShroom */
};

#define PLANT_MUZZLE_COUNT ((int)(sizeof(PLANT_MUZZLES)/sizeof(PLANT_MUZZLES[0])))

#endif /* PLANT_MUZZLE_CATALOG_H */
