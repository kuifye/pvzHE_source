/* v296（2026-11-15）：白天关卡卡池补齐唤醒卡。
 *   · CONVEYOR_PACKETS_19 补 豌豆睡莲 + 盛水陶盆（Level8_10 是纯陆地，
 *     陶盆先造水面、莲叶才能落地，豌豆香蒲才有合格底座可替换）。
 *   · 凡白天关卡卡池里出现 SLEEP_PLANTS 名单植物、却没发 PlantCoffeebean
 *     的，一律补一张；卡池条目数与下方 CONVEYOR_LEVELS 的 count 同步。
 * 只增条目 / 调 count，不动权重口径与昼夜判定。 */
/* Generated from original mainline conveyor data; do not edit. */
static const RainPacketConfig CONVEYOR_PACKETS_0[] = {{"PlantReCactus",10,5,2,-1,0},{"PlantCactusBlover",10,-1,0,1,0.10000000000000001},{"PlantMagnetnut",10,-1,0,5,0.5},{"PlantPeaShooterSingle",10,5,3,-1,0},{"PlantCherryBomb",10,-1,0,1,0.10000000000000001},{"PlantWallnut",10,-1,0,5,0.5},{"PlantPeaShooter",10,5,2,-1,0}};
static const RainPacketConfig CONVEYOR_PACKETS_1[] = {{"PlantFirenutBowling",50,-1,0,-1,0},{"PlantIcenutBowling",30,-1,0,-1,0},{"PlantMagnetnutBowling",20,-1,0,-1,0}};
static const RainPacketConfig CONVEYOR_PACKETS_2[] = {{"PlantSunFlowerMagic",32,2,2.5,5,0.10000000000000001},{"PlantPeaShooterMagic",35,3,3,9,0.10000000000000001},{"PlantSquash",20,1,3,3,0.10000000000000001},{"PlantPeaShooterSingle",30,3,3,9,0.10000000000000001},{"PlantCoffeebean",10,-1,0,-1,0}
};
static const ConveyorWaveEvent CONVEYOR_EVENTS_2[] = {{1,{"PlantTorchwood",30,3,2.5,5,0.10000000000000001}},{1,{"PlantGuardNut",35,3,2.5,5,0.10000000000000001}},{2,{"PlantPuffShroomElf",40,3,3,9,0.10000000000000001}},{2,{"PlantCherryBomb",15,1,2.5,3,0.10000000000000001}}};
static const RainPacketConfig CONVEYOR_PACKETS_3[] = {{"PlantScaredyShroom",30,5,2,-1,0},{"PlantMagnetMine",10,1,2,-1,0},{"PlantIcenut",10,-1,0,5,0.5},{"PlantWinterMelonShroom",15,5,3,-1,0},{"PlantHypnoShroom",5,1,2,-1,0},{"PlantGargantuarShroom",5,1,2,-1,0},{"PlantSnowShroom",5,1,2,-1,0},{"PlantGraveMine",10,-1,0,1,0.10000000000000001},{"PlantMagnetnut",10,-1,0,5,0.5}};
static const RainPacketConfig CONVEYOR_PACKETS_4[] = {{"PlantPuffPot",25,5,2,-1,0},{"PlantGloompult",20,5,2,-1,0},{"PlantCatPot",10,5,2,-1,0},{"PlantWinterMelonShroom",10,5,3,-1,0},{"PlantMagnetMine",5,1,2,-1,0},{"PlantIcenut",15,5,2,-1,0},{"PlantSnowShroom",5,1,2,-1,0},{"PlantGraveMine",5,1,2,-1,0},{"PlantTabooDoomShroom",5,1,3,-1,0}};
static const RainPacketConfig CONVEYOR_PACKETS_5[] = {{"PlantPeaCat",15,4,3,-1,0},{"PlantPeaLilyPad",20,6,2,-1,0},{"PlantSnowwood",5,2,3,-1,0},{"PlantSeaNut",5,2,2,-1,0},{"PlantMelonpultSpike",10,6,2,-1,0},{"PlantJalaNut",15,2,2,-1,0},{"PlantTanglekelpH",5,1,2,-1,0},{"PlantJalaCherryBomb",5,1,2,-1,0},{"PlantMelonpult",20,-1,0,6,0.5}};
static const RainPacketConfig CONVEYOR_PACKETS_6[] = {{"PlantSunPad",10,6,3,-1,0},{"PlantPeaLilyPad",10,10,3,-1,0},{"PlantSunPad",10,6,2,-1,0},{"PlantPumpkinFire",10,6,2,-1,0},{"PlantChomperBlow",10,6,2,-1,0},{"PlantTanglekelpH",5,1,2,-1,0},{"PlantDoomTanglekelp",5,1,2,-1,0},{"PlantPeaWell",30,-1,0,6,0.10000000000000001},{"PlantMelonpult",30,-1,0,6,0.10000000000000001}};
static const char *const CONVEYOR_PRIORITY_6[] = {"PlantPeaLilyPad","PlantPeaLilyPad","PlantPeaLilyPad","PlantPeaLilyPad","PlantMelonpult","PlantMelonpult"};
static const RainPacketConfig CONVEYOR_PACKETS_7[] = {{"PlantKabbageTail",10,4,2,-1,0},{"PlantCatTail",10,2,2,-1,0},{"PlantWallnutABC_A",10,4,2,-1,0},{"PlantPeaLilyPad",20,6,5,-1,0},{"PlantSnowBlover",5,-1,0,1,0.20000000000000001},{"PlantCactusBlover",5,-1,0,1,0.20000000000000001},{"PlantPeaCat",5,2,3,-1,0},{"PlantTabooDoomShroom",5,-1,0,1,0.20000000000000001},{"PlantWinterMelonShroom",10,6,5,-1,0}};
static const RainPacketConfig CONVEYOR_PACKETS_8[] = {{"PlantCatPumpkin",10,4,2,-1,0},{"PlantPlanternTanglekelp",10,2,2,-1,0},{"PlantCatTail",10,4,2,-1,0},{"PlantPeaLilyPad",50,-1,0,12,0.10000000000000001},{"PlantPlanternTanglekelp",5,-1,0,1,0.20000000000000001},{"PlantSnowBlover",5,-1,0,1,0.20000000000000001},{"PlantTanglekelpH",5,-1,0,1,0.20000000000000001},{"PlantSnowShroom",5,-1,0,1,0.20000000000000001},{"PlantIceSquash",5,-1,0,1,0.20000000000000001},{"PlantWallnutABC_A",10,4,2,-1,0},{"PlantSeaStar",10,6,5,-1,0}};
static const char *const CONVEYOR_PRIORITY_8[] = {"PlantPeaLilyPad","PlantPeaLilyPad","PlantPeaLilyPad","PlantPeaLilyPad","PlantPeaLilyPad","PlantPeaLilyPad"};
static const RainPacketConfig CONVEYOR_PACKETS_9[] = {{"PlantCornpultM",10,6,2,-1,0},{"PlantPeaShooterSingle",20,6,2,-1,0},{"PlantGloompult",10,6,2,-1,0},{"PlantPeaLilyPad",20,6,3,-1,0},{"PlantGargantuarShroom",5,1,3,-1,0},{"PlantChomperBlow",5,5,2,-1,0},{"PlantTanglekelpH",5,1,3,-1,0},{"PlantCherryBomb",5,1,3,-1,0},{"PlantSnowShroom",5,1,3,-1,0},{"PlantMagnetnut",10,4,2,-1,0},{"PlantSeaNut",5,2,4,-1,0}};
static const RainPacketConfig CONVEYOR_PACKETS_10[] = {{"PlantPot",15,1,5,-1,0},{"PlantCoffeeleaf",10,2,4,-1,0},{"PlantCornpult",10,5,2,-1,0},{"PlantCabbageCob",10,5,2,-1,0},{"PlantMelonpult",10,5,2,-1,0},{"PlantMelonnut",10,5,2,-1,0},{"PlantPotatoCobCannon",5,5,2,-1,0},{"PlantNutleaf",5,5,2,-1,0},{"PlantPotSpike",5,5,2,-1,0},{"PlantJalaCherryBomb",5,1,2,-1,0},{"PlantCactusBlover",5,1,2,-1,0},{"PlantCactus",10,5,2,-1,0},{"PlantCherryBomb",5,1,2,-1,0}};
static const RainPacketConfig CONVEYOR_PACKETS_11[] = {{"PlantPeaPot",15,6,3,-1,0},{"PlantPeaLilyPad",15,6,3,-1,0},{"PlantIceCactus",15,5,4,-1,0},{"PlantReCactus",15,5,2,-1,0},{"PlantMelonnut",10,5,2,-1,0},{"PlantPumpkinSun",10,5,2,-1,0},{"PlantCaltropSnow",10,5,2,-1,0},{"PlantJalaCherryBomb",5,1,2,-1,0},{"PlantMagnetMine",5,1,2,-1,0},{"PlantJalaCherryBomb",5,1,2,-1,0},{"PlantCactusBlover",5,1,2,-1,0},{"PlantJalaTorch",5,1,2,-1,0}};
static const char *const CONVEYOR_PRIORITY_11[] = {"PlantPeaPot","PlantPeaPot","PlantPeaPot","PlantPeaLilyPad","PlantPeaLilyPad","PlantPeaLilyPad"};
static const RainPacketConfig CONVEYOR_PACKETS_12[] = {{"PlantPot",20,1,5,-1,0},{"PlantChomper",20,5,2,-1,0},{"PlantPumpkin",10,5,2,-1,0},{"PlantGarlicChomper",20,5,2,-1,0},{"PlantPumpkinFire",5,5,2,-1,0},{"PlantPumpkinSun",5,5,2,-1,0},{"PlantCatPot",5,5,2,-1,0},{"PlantIceSquash",5,1,3,-1,0},{"PlantChomperBlow",20,5,2,-1,0},{"PlantCoffeebean",10,-1,0,-1,0}
};
static const RainPacketConfig CONVEYOR_PACKETS_13[] = {{"PlantPot",40,5,1.5,20,0.10000000000000001},{"PlantPotGarlic",10,-1,0,5,0.10000000000000001},{"PlantCatPot",3,1,3,5,0.10000000000000001},{"PlantSpringFumeShroom",3,-1,0,4,0.10000000000000001},{"PlantSquashKing",3,-1,0,3,0.10000000000000001},{"PlantPumpkinCannon",3,-1,0,1,0.10000000000000001},{"PlantStarleaf",5,-1,0,3,0.10000000000000001},{"PlantJalapult",3,-1,0,5,0.10000000000000001},{"PlantMelonpult",7,1,3,-1,0},{"PlantCabbagepult",10,1,3,-1,0},{"PlantCabbageCob",3,-1,0,3,0.10000000000000001},{"PlantDoomShroomF",5,-1,0,2,0.10000000000000001},{"PlantJalapeno",9,1,5,-1,0},{"PlantIceShroom",7,1,5,-1,0},{"PlantIceSquash",5,-1,0,2,0.10000000000000001}};
static const char *const CONVEYOR_PRIORITY_13[] = {"PlantCabbagepult","PlantCabbagepult","PlantJalapeno","PlantIceShroom","PlantMelonpult"};
static const RainPacketConfig CONVEYOR_PACKETS_14[] = {{"PlantTabooBean",10,-1,0,-1,0},{"PlantPeaLilyPad",10,-1,0,-1,0},{"PlantPeaPot",10,-1,0,-1,0},{"PlantChomperPot",5,-1,0,-1,0},{"PlantCatPot",5,-1,0,-1,0},{"PlantSunPad",5,-1,0,-1,0},{"PlantMelonpult",10,-1,0,-1,0},{"PlantReCactus",10,-1,0,-1,0},{"PlantWinterMelonX",5,-1,0,-1,0},{"PlantGloomSquash",5,-1,0,-1,0},{"PlantGloompult",5,-1,0,-1,0},{"PlantIceCactus",5,-1,0,-1,0},{"PlantWallnutSquash",5,-1,0,-1,0},{"PlantSquashKing",5,-1,0,-1,0},{"PlantSnowBlover",5,-1,0,-1,0}};
static const char *const CONVEYOR_PRIORITY_14[] = {"PlantPeaPot","PlantPeaLilyPad"};
static const RainPacketConfig CONVEYOR_PACKETS_15[] = {{"PlantThreePeater",20,-1,0,-1,0},{"PlantPiratePeater",20,-1,0,10,0.10000000000000001},{"PlantPumpkinPea",15,3,3,-1,0},{"PlantUmbrellaTorch",15,1,3,5,0.10000000000000001},{"PlantImitaterW",10,3,3,-1,0},{"PlantCherryPea",10,-1,0,-1,0},{"PlantRichwood",10,1,3,5,0.10000000000000001}};
static const RainPacketConfig CONVEYOR_PACKETS_16[] = {{"PlantSunPad",35,4,2.5,9,0.10000000000000001},{"PlantNutpult",20,3,3,5,0.10000000000000001},{"PlantMariGoldMagnet",25,3,3,5,0.10000000000000001},{"PlantFeverBlover",15,1,3,3,0.10000000000000001},{"PlantPanGoldBean",15,1,3,3,0.10000000000000001}};
static const ConveyorWaveEvent CONVEYOR_EVENTS_16[] = {{1,{"PlantFireSnowPea",25,3,3,5,0.10000000000000001}},{1,{"PlantPiratePeater",25,3,3,5,0.10000000000000001}},{1,{"PlantFeverStar",25,3,3,5,0.10000000000000001}},{2,{"PlantJalaTorch",15,1,2.5,3,0.10000000000000001}},{2,{"PlantRichwood",25,3,2.5,5,0.10000000000000001}},{2,{"PlantUmbrellaTorch",20,3,2.5,5,0.10000000000000001}}};
static const RainPacketConfig CONVEYOR_PACKETS_17[] = {{"PlantPresentBox",20,-1,0,5,0.10000000000000001},{"PlantBYWZ",40,1,3,-1,0},{"PlantUpgradebean",35,1,3,-1,0}};
static const char *const CONVEYOR_PRIORITY_17[] = {"PlantPresentBox","PlantPresentBox","PlantCherryBomb","PlantPeaLilyPad","PlantPeaLilyPad","PlantSunShroom"};
static const ConveyorWaveEvent CONVEYOR_EVENTS_17[] = {{1,{"PlantPresentBox",15,1,30,5,0.10000000000000001}},{1,{"PlantLilyPad",8,-1,0,-1,0}},{2,{"PlantPresentBox",15,1,3,5,0.10000000000000001}}};
static const RainPacketConfig CONVEYOR_PACKETS_18[] = {{"PlantCatFlower",20,10,5,15,0.20000000000000001},{"PlantImitaterW",20,-1,0,-1,0},{"PlantMariGoldMagnet",20,-1,0,-1,0},{"PlantGravebusterG",20,-1,0,-1,0},{"PlantHammerLight",10,-1,0,-1,0},{"PlantPinata",5,-1,0,-1,0},{"PlantMarigoldG",5,5,4,-1,0.10000000000000001}};
static const char *const CONVEYOR_PRIORITY_18[] = {"PlantCatFlower","PlantCatFlower","PlantMarigoldG"};
static const RainPacketConfig CONVEYOR_PACKETS_19[] = {{"PlantPotSpike",30,5,3,12,0.10000000000000001},{"PlantPeaCat",25,3,3,9,0.10000000000000001},{"PlantPeashooterZ",20,3,3,9,0.10000000000000001},{"PlantWallnutZ",20,3,2,5,0.10000000000000001},{"PlantTorchwood",15,3,2.5,5,0.10000000000000001},{"PlantHammerLight",15,1,3,3,0.10000000000000001},{"PlantBungiSquash",15,1,3,3,0.10000000000000001},{"PlantPumpLantern",25,1,3,2,0.10000000000000001},{"PlantPeaLilyPad",25,3,3,9,0.10000000000000001},{"PlantWaterPot",20,3,3,9,0.10000000000000001}
};
static const char *const CONVEYOR_PRIORITY_19[] = {"PlantPeashooterZ","PlantTorchwood","PlantPeaCat"};
static const RainPacketConfig CONVEYOR_PACKETS_20[] = {{"PlantPot",45,15,3,-1,0},{"PlantPeashooterZ",20,5,3,-1,0},{"PlantTorchwoodZ",15,-1,0,5,0.20000000000000001},{"PlantThreePeaterZ",15,-1,0,-1,0},{"PlantWallnutZ",10,-1,0,5,0.20000000000000001},{"PlantCaltropZ",10,-1,0,5,0.20000000000000001},{"PlantHypnoBean",10,-1,0,-1,0},{"PlantGargantuarShroom",5,-1,0,-1,0},{"PlantCoffeebean",10,-1,0,-1,0}
};
static const RainPacketConfig CONVEYOR_PACKETS_21[] = {{"PlantPot",50,9,2.5,15,0.10000000000000001},{"PlantCatPot",30,3,1.5,9,0.10000000000000001},{"PlantPeashooterZ",20,-1,0,4,0.10000000000000001},{"PlantThreePeaterZ",25,3,3,5,0.10000000000000001},{"PlantTabooDoomShroom",10,1,2,2,0.10000000000000001},{"PlantHammerLight",30,2,3,3,0.10000000000000001},{"PlantHypnoBlover",15,1,1.5,2,0.10000000000000001},{"PlantPlanternSix",30,2,2.5,4,0.10000000000000001},{"PlantCoffeebean",10,-1,0,-1,0}
};
static const ConveyorWaveEvent CONVEYOR_EVENTS_21[] = {{1,{"PlantWallnutZ",25,2,2,4,0.10000000000000001}},{1,{"PlantCatTailZ",25,3,3,5,0.10000000000000001}},{2,{"PlantTorchwoodZ",20,3,2.5,5,0.10000000000000001}},{2,{"PlantChomperZ",15,2,2,4,0.10000000000000001}},{2,{"PlantCoffeeBlover",15,1,3,3,0.10000000000000001}}};
static const RainPacketConfig CONVEYOR_PACKETS_22[] = {{"PlantHammerLight",20,1,3,3,0.10000000000000001},{"PlantPeashooterZ",30,3,3,9,0.10000000000000001},{"PlantGravebuster",50,1,3,5,0.10000000000000001},{"PlantPot",20,1,4,4,0.10000000000000001}};
static const RainPacketConfig CONVEYOR_PACKETS_23[] = {{"PlantStarRobot",20,5,1.5,8,0.20000000000000001},{"PlantNutpult",15,5,1.5,10,0.5},{"PlantCatPot",25,2,3,10,0.10000000000000001},{"PlantPumpkinPult",15,10,1.5,20,0.20000000000000001},{"PlantWallnutQX",10,2,2,5,0.10000000000000001},{"PlantEMPCherry",10,-1,0,1,0.10000000000000001},{"PlantPot",30,10,3,15,0.20000000000000001},{"PlantPuffPot",20,-1,0,5,0.10000000000000001},{"PlantCoffeebean",10,-1,0,-1,0}
};
static const char *const CONVEYOR_PRIORITY_23[] = {"PlantNutpult","PlantWallnutQX","PlantPumpkinPult"};
static const ConveyorWaveEvent CONVEYOR_EVENTS_23[] = {{1,{"PlantJalaCherryBomb",20,1,4,3,0.10000000000000001}},{1,{"PlantSnowShroom",10,1,4,3,0.10000000000000001}},{1,{"PlantCoffeeBlover",10,1,4,1,0.10000000000000001}},{1,{"PlantIceShroom",10,1,4,3,0.10000000000000001}},{1,{"PlantCoffeeleaf",10,3,4,8,0.10000000000000001}}};
static const RainPacketConfig CONVEYOR_PACKETS_24[] = {{"PlantCatPot",50,10,2,20,0.5},{"PlantPuffPot",45,10,4,31,0.5},{"PlantPumpkinRobot",50,1,1.5,10,0.10000000000000001},{"PlantMagnetPumpkin",50,1,1.5,7,0.10000000000000001},{"PlantMagnetShroomDM",50,1,2,3,0.10000000000000001},{"PlantCatTailTP",40,2,3,5,0.10000000000000001},{"PlantEnergyBean",20,-1,0,8,0.10000000000000001},{"PlantCherryBean",35,-1,0,5,0.10000000000000001},{"PlantMagnetBomb",20,1,1.5,1,0},{"PlantCatPumpkin",20,-1,0,10,0.10000000000000001},{"PlantWallnutQX",20,2,2,5,0.10000000000000001},{"PlantShootingStars",50,1,2,2,0.10000000000000001},{"PlantStarRobot",35,5,2,8,0},{"PlantSnowShroom",30,1,4,2,0.29999999999999999},{"PlantEMPlantern",20,-1,0,3,0},{"PlantWinterMelonCat",40,1,2,2,0.10000000000000001},{"PlantCoffeebean",10,-1,0,-1,0}
};
static const char *const CONVEYOR_PRIORITY_24[] = {"PlantCatPot","PlantCatPumpkin","PlantPuffPot","PlantShootingStars","PlantStarRobot","PlantSnowShroom","PlantEMPlantern"};
static const RainPacketConfig CONVEYOR_PACKETS_25[] = {{"PlantCatPot",15,-1,0,-1,0},{"PlantCherryPea",10,-1,0,3,0.10000000000000001},{"PlantCornpultM",24,-1,0,6,0.5},{"PlantSpikeChomper",18,-1,0,-1,0},{"PlantPotSpike",18,-1,0,-1,0},{"PlantSnowCornpult",24,-1,0,6,0.5}};
static const char *const CONVEYOR_PRIORITY_25[] = {"PlantCatPot","PlantCatPot"};
static const ConveyorWaveEvent CONVEYOR_EVENTS_25[] = {{1,{"PlantPotSpike",1,8,24,-1,0}}};
static const ConveyorLevelConfig CONVEYOR_LEVELS[] = {
    {"Level1_10","Default",4,2,0.5,10,CONVEYOR_PACKETS_0,7,0,0,0,0},
    {"Level1_5","Default",2,2,0.5,10,CONVEYOR_PACKETS_1,3,0,0,0,0},
    {"Level10_5","Default",4,2,0.5,10,CONVEYOR_PACKETS_2,5,0,0,CONVEYOR_EVENTS_2,4},
    {"Level2_10","Default",4,2,0.5,10,CONVEYOR_PACKETS_3,9,0,0,0,0},
    {"Level2_15","Default",4,2,0.5,10,CONVEYOR_PACKETS_4,9,0,0,0,0},
    {"Level3_10","Default",4,2,0.5,10,CONVEYOR_PACKETS_5,9,0,0,0,0},
    {"Level3_15","Default",4,2,0.5,10,CONVEYOR_PACKETS_6,9,CONVEYOR_PRIORITY_6,6,0,0},
    {"Level4_10","Default",4,2,0.5,10,CONVEYOR_PACKETS_7,9,0,0,0,0},
    {"Level4_15","Default",4,2,0.5,10,CONVEYOR_PACKETS_8,11,CONVEYOR_PRIORITY_8,6,0,0},
    {"Level4_5","Default",4,2,0.5,10,CONVEYOR_PACKETS_9,11,0,0,0,0},
    {"Level5_10","Default",3,4,0.5,10,CONVEYOR_PACKETS_10,13,0,0,0,0},
    {"Level5_15","Default",3,4,0.5,10,CONVEYOR_PACKETS_11,12,CONVEYOR_PRIORITY_11,6,0,0},
    {"Level5_5","Default",3,4,0.5,10,CONVEYOR_PACKETS_12,10,0,0,0,0},
    {"Level6_10","Default",4,4,0.25,10,CONVEYOR_PACKETS_13,15,CONVEYOR_PRIORITY_13,5,0,0},
    {"Level6_15","Default",3,6,0.5,10,CONVEYOR_PACKETS_14,15,CONVEYOR_PRIORITY_14,2,0,0},
    {"Level7_10","Default",5,3,0.25,10,CONVEYOR_PACKETS_15,7,0,0,0,0},
    {"Level7_15","Default",4,2,0.5,10,CONVEYOR_PACKETS_16,5,0,0,CONVEYOR_EVENTS_16,6},
    {"Level7_20","Sun",4,5,0.5,10,CONVEYOR_PACKETS_17,3,CONVEYOR_PRIORITY_17,6,CONVEYOR_EVENTS_17,3},
    {"Level7_5","Sun",6,4,0.25,10,CONVEYOR_PACKETS_18,7,CONVEYOR_PRIORITY_18,3,0,0},
    {"Level8_10","Default",4,2,0.5,10,CONVEYOR_PACKETS_19,10,CONVEYOR_PRIORITY_19,3,0,0},
    {"Level8_15","Default",4,4,0.25,10,CONVEYOR_PACKETS_20,9,0,0,0,0},
    {"Level8_20","Default",4,4,0.25,10,CONVEYOR_PACKETS_21,9,0,0,CONVEYOR_EVENTS_21,5},
    {"Level8_5","Default",4,2,0.5,10,CONVEYOR_PACKETS_22,4,0,0,0,0},
    {"Level9_10","Default",4.5,4,0.20000000000000001,10,CONVEYOR_PACKETS_23,9,CONVEYOR_PRIORITY_23,3,CONVEYOR_EVENTS_23,5},
    {"Level9_20","Default",5.5,4,0.20000000000000001,10,CONVEYOR_PACKETS_24,17,CONVEYOR_PRIORITY_24,7,0,0},
    {"Level9_5","Default",7,1,0.10000000000000001,10,CONVEYOR_PACKETS_25,6,CONVEYOR_PRIORITY_25,2,CONVEYOR_EVENTS_25,1},
};
