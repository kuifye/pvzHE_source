/* 自动生成，勿手改 —— tools/gen_plant_world_size.py
 *
 * 每株植物的原生渲染尺寸（世界单位）。
 *   world_h : 可视内容高度（世界单位），图集回退/血条定位用
 *   canvas_h: 画布高度（世界单位）= 页面像素 x invk，绘制时按这个高度缩放
 *             （大画布角色烘焙时整体缩过 128，invk 就是还原系数）
 *   pad     : 画布底部空白（世界单位）—— 内容底边贴到格底时要往下补的量
 *   dx      : 内容水平中心相对画布中心的偏移（世界单位，已取反）
 *
 * 口径：1 美术像素 = 1 世界单位（与僵尸 ART2WORLD=1.0 同源，世界 1400x600）。
 * 来源：native/assets/game/plants_anim 的真实页面像素 + work/gen-fire|gen-idle 的源画布。
 *
 * v123 多节点 12 株：values 由 tools/gen_plant_world_size.py 对正式页实算，不是手估。
 *
 * v123 手工覆盖（维护者 2026-11-07 03:1x 定案，A+B 类 16 株）：
 *   三叶草家族 5 株按页面真实高度还原画布（Blover 90->119 / CactusBlover 105->325 /
 *   CoffeeBlover 90->325 / SnowBlover 130->440 / GravebusterG 104->145），
 *   另 11 株锚点/偏移微调。**重生成本表时必须保留这 16 行**；
 *   PlantStressShroom 保留旧值（它没有 Idle 页，生成器只能落默认 70）。
 *
 * v123 重烘还原（维护者 2026-11-07 03:4x 定案，4 株南瓜壳家族）：
 *   PumpSled / PumpkinBig / PumpkinPea / PumpkinPult 早期被 128px 上限压过
 *   （196x79 / 187x84 / 140x66 / 165x135 的源画布被压成 128 宽的页），
 *   已用 bake_plant_multinode.py --target-scale 1.0 重烘成 1 美术像素 = 1 像素，
 *   所以这里的值是 tools/gen_plant_world_size.py 对新页面的实算结果（invk=1.0），
 *   canvas_h 就是页高、dx 按新的单帧宽（196/187/140/165）重算。
 *   横向占位随之变宽，属有意改动；**再跑生成器时这 4 行必须一致**。
 */
#ifndef PLANT_WORLD_SIZE_CATALOG_H
#define PLANT_WORLD_SIZE_CATALOG_H

typedef struct {
	const char *name;
	float world_h;   /* 可视高度（世界单位） */
	float canvas_h;  /* 整张画布的高度（世界单位）= 绘制时的 height 参数 */
	float pad;       /* 画布底部空白（世界单位） */
	float dx;        /* 内容水平中心修正（世界单位） */
} PlantWorldSize;

static const PlantWorldSize PLANT_WORLD_SIZES[] = {
	{ "PlantBYWZ",   81.00f,  112.00f,  15.00f,   0.50f }, /* 备用物资 */
	{ "PlantButterGloomShroom",   82.00f,  113.00f,  26.00f,   0.50f }, /* 黄油忧郁菇 */
	{ "PlantCactusBlover",   92.00f,  325.00f,   95.00f,   18.00f }, /* 仙人三叶草 */
	{ "PlantCardless",  115.01f,  209.00f,  46.44f,   6.08f }, /* 全息卡牌投影 */
	{ "PlantCatFlower",   85.00f,  103.00f,   2.00f,  -8.00f }, /* 小猫向日葵 */
	{ "PlantCatPot",   70.00f,   90.00f,   3.00f,  -8.50f }, /* 猫砂盆 */
	{ "PlantCatPumpkin",     84.70f,   99.00f,    0.00f,  -9.90f }, /* 猫窝 */
	{ "PlantCherryPea",     80.65f,  137.00f,   22.10f,  -3.87f }, /* 豌豆炸弹 */
	{ "PlantCoffeeleaf",   69.00f,  125.00f,  54.00f,  -0.00f }, /* 咖啡伞 */
	{ "PlantCornpultM",   92.00f,  128.00f,   0.00f,  -7.50f }, /* 磁力玉米投手 */
	{ "PlantCorntrop",   33.00f,   48.00f,   4.00f,  -0.00f }, /* 玉米地刺 */
	{ "PlantDoomCobCannon",  106.95f,  301.00f,   1.10f, -13.23f }, /* 毁灭加农炮 */
	{ "PlantDoomShroomF",   97.00f,  121.00f,   0.00f,  -0.00f }, /* 烈焰毁灭菇 */
	{ "PlantDoomTanglekelp",   68.00f,  83.00f,   15.00f,   28.00f }, /* 毁灭海草 */
	{ "PlantPotatoSquash",   61.00f,  98.00f,   2.00f,   -0.00f }, /* 土豆窝瓜 */
	{ "PlantBungiSquash",   98.00f,  113.00f,   0.00f,   -5.50f }, /* 蹦极窝瓜 */
	{ "PlantSquashCandy",   78.00f,  87.00f,   0.00f,   -3.00f }, /* 窝瓜糖 */
	{ "PlantFeverStar",   74.00f,   82.00f,   2.00f,  -0.50f }, /* 狂热星 */
	{ "PlantFireSnowPea",   113.00f,  113.00f,    0.00f,  -0.55f }, /* 冰火裂荚射手 */
	{ "PlantFireTallnut",  142.90f,  144.00f,   0.00f,  -0.55f }, /* 冰炬高坚果 */
	{ "PlantFirenut",  103.00f,  109.00f,   3.00f,  -1.00f }, /* 火炬坚果 */
	{ "PlantFumeShroom",   86.00f,   88.00f,   0.00f,   6.50f }, /* 大喷菇 */
	{ "PlantFumeShroomC",   91.81f,   94.00f,   0.00f,  -0.00f }, /* 樱桃大喷菇 */
	{ "PlantGargantuarShroom",   82.00f,   86.00f,   2.00f,  -1.00f }, /* 红眼菇 */
	{ "PlantGarlicChomper",  165.09f,  175.00f,   2.20f,   6.60f }, /* 大蒜大嘴花 */
	{ "PlantGarlicJalapeno",  127.00f,  147.00f,   2.00f,  -0.50f }, /* 大蒜辣椒 */
	{ "PlantGatlingCat",   84.79f,   98.00f,   0.00f,  -5.51f }, /* 机枪香蒲 */
	{ "PlantGloomShroom",   80.00f,   88.00f,   3.00f,   0.50f }, /* 忧郁菇 */
	{ "PlantSplitPea",     75.00f,   75.00f,    0.00f,  -4.41f }, /* 裂荚射手 */
	{ "PlantGloomSquash",   99.12f,  250.00f,  87.00f,  -1.65f }, /* 窝瓜忧郁菇 */
	{ "PlantGloompult",   84.88f,  140.00f,   5.51f,  -1.10f }, /* 忧郁菇投手 */
	{ "PlantGoldMelonpult",  105.67f,  153.00f,  13.21f,  -5.50f }, /* 黄金西瓜投手 */
	{ "PlantGraveMine",   74.00f,  75.00f,   0.00f,   -0.00f }, /* 墓碑埋雷者 */
	{ "PlantGravebusterG",   94.00f,  145.00f,   51.00f,   -6.00f }, /* 宝藏吞噬者 */
	{ "PlantHamburger",  132.09f,  153.00f,   0.00f,  -0.55f }, /* 汉堡射手 */
	{ "PlantHotDog",   84.60f,   89.00f,   0.00f,  -0.00f }, /* 热狗射手 */
	{ "PlantHypnoDoomShroom",   78.00f,   98.00f,   0.00f,  -0.00f }, /* 魅惑毁灭菇 */
	{ "PlantHypnoGarlic",  108.00f,  111.00f,   2.00f,   0.50f }, /* 魅惑大蒜 */
	{ "PlantHypnoShroomShooter",  130.18f,  171.00f,  31.99f,   1.10f }, /* Cupid魅惑菇射手 */
	{ "PlantIceCactus",  121.24f,  205.00f,   2.20f,  -4.41f }, /* 寒冰仙人掌 */
	{ "PlantIceCobCannon",  106.97f,  322.00f,   1.10f,  -9.92f }, /* 寒冰加农炮 */
	{ "PlantIceKing",   88.00f,   91.00f,   3.00f,   1.00f }, /* 寒冰菇王 */
	{ "PlantIceSeaShroom",   65.00f,   81.00f,   1.00f,   2.00f }, /* 海冰菇 */
	{ "PlantIceSpearPea",   87.00f,   95.00f,   0.00f,   2.00f }, /* 冰锥射手 */
	{ "PlantIceSquash",     96.16f,  105.00f,    0.00f,  -1.11f }, /* 冰菇窝瓜 */
	{ "PlantIceSunMine",   75.00f,   79.00f,   3.00f,  -0.00f }, /* 寒光土豆雷 */
	{ "PlantIceSunShroom",   85.00f,   87.00f,   1.00f,   0.50f }, /* 寒光菇 */
	{ "PlantIceTallnut",  152.43f,  169.00f,   0.00f,   2.76f }, /* 高冰果 */
	{ "PlantIcenut",   94.00f,   98.00f,   3.00f,   2.00f }, /* 冰冻坚果 */
	{ "PlantImitaterW",   111.29f,  119.00f,    0.00f,  -0.00f }, /* 坚果模仿者 */
	{ "PlantJalaCherryBomb",   71.00f,  106.00f,  23.00f,   2.00f }, /* 樱桃辣椒 */
	{ "PlantJalaGhost",     96.35f,  134.00f,    2.21f,  -6.09f }, /* 魔鬼辣椒 */
	{ "PlantJalaJoker",   102.46f,  195.00f,   39.66f,  30.85f }, /* 黄油Joker */
	{ "PlantJalaNut",   98.00f,  112.00f,   7.00f,   1.50f }, /* 火爆坚果 */
	{ "PlantJalaSunShroom",   47.00f,   51.00f,   2.00f,  -0.00f }, /* 辣椒阳光菇 */
	{ "PlantJalapult",   89.00f,  119.00f,  14.00f,   2.50f }, /* 川菜投手 */
	{ "PlantKabbageTail",   76.00f,   90.00f,   0.00f,  -4.00f }, /* 玉米卷香蒲 */
	{ "PlantMagicStoneNut",   94.00f,  103.00f,   7.00f,   1.50f }, /* 魔法石坚果 */
	{ "PlantMagnetMine",   85.00f,   94.00f,   3.00f,  -0.50f }, /* 磁力土豆雷 */
	{ "PlantMagnetShroomIce",   70.00f,  83.00f,   3.00f,   9.50f }, /* 寒冰磁力菇 */
	{ "PlantMagnetnut",   108.00f,  118.00f,   0.00f,   9.00f }, /* 磁力坚果 */
	{ "PlantMariGoldMagnet",   91.00f,  104.00f,   2.00f,   5.00f }, /* 金盏吸金磁 */
	{ "PlantMelonnut",   73.00f,  106.00f,  20.00f,   1.00f }, /* 西瓜坚果 */
	{ "PlantMelonpultSpike",  108.28f,  158.00f,  17.68f,  -4.42f }, /* 地刺西瓜投手 */
	{ "PlantMoonGodBean",   96.74f,  155.00f,  29.68f,   2.75f }, /* 月神咖啡豆 */
	{ "PlantNutFlower",   82.00f,   86.00f,   2.00f,   1.50f }, /* 坚果向日葵 */
	{ "PlantNutleaf",   67.00f,   70.00f,   1.00f,  -1.00f }, /* 坚果保护伞 */
	{ "PlantNutpult",  105.81f,  151.00f,  12.12f,  -3.86f }, /* 坚果投手 */
	{ "PlantPeaCannon",  123.39f,  325.00f,   6.61f,  -7.71f }, /* 豌豆大炮 */
	{ "PlantPeaCat",   88.00f,   95.00f,   0.00f,  -8.50f }, /* 豌豆香蒲 */
	{ "PlantPeaLilyPad",   56.00f,   83.00f,  16.00f,   1.50f }, /* 豌豆睡莲 */
	{ "PlantPeaPot",   66.00f,   70.00f,   2.00f,  -0.00f }, /* 豌豆花盆 */
	{ "PlantPeaWell",  168.99f,  222.00f,  53.01f,  -1.66f }, /* 豌豆许愿池 */
	{ "PlantPinata",   63.00f,   67.00f,   2.00f,   1.50f }, /* 消消乐糖果 */
	{ "PlantPlanternSix",   99.00f,  102.00f,   1.00f,   1.00f }, /* 6号路灯花 */
	{ "PlantPotGarlic",   70.00f,   72.00f,   1.00f,  -0.00f }, /* 大蒜花盆 */
	{ "PlantPotSpike",   65.00f,   73.00f,   1.00f,   0.50f }, /* 地刺花盆 */
	{ "PlantPowShroom",   99.00f,  104.00f,   0.00f,   6.00f }, /* 辣椒大炮菇 */
	{ "PlantPuffPot",   72.00f,   76.00f,   1.00f,   0.50f }, /* 小盆菇 */
	{ "PlantPumpkinCannon",   78.20f,  239.00f,   4.41f,  -6.06f }, /* 南瓜加农炮 */
	{ "PlantPumpkinFire",   107.00f,  107.00f,    0.00f,  -0.00f }, /* 火焰南瓜壳 */
	{ "PlantPumpkinFireIce",     98.90f,  100.00f,    1.10f,  -0.55f }, /* 冰焰南瓜壳 */
	{ "PlantPumpkinSun",     79.00f,   79.00f,    0.00f,  -1.65f }, /* 阳光南瓜掌 */
	{ "PlantReCactus",   89.00f,   97.00f,   0.00f,  -0.00f }, /* 双发仙人掌 */
	{ "PlantRelife",   84.00f,   84.00f,   0.00f,  -0.00f }, /* 生命重塑者 */
	{ "PlantScaredySunShroom",   75.00f,   83.00f,   1.00f,   2.00f }, /* 阳光胆小菇 */
	{ "PlantSeaNut",  149.70f,  153.00f,   3.30f,   9.36f }, /* 海坚果 */
	{ "PlantSeaStar",   70.00f,   74.00f,   2.00f,  -2.50f }, /* 海洋星 */
	{ "PlantSnowBlover",   89.00f,  440.00f,   146.00f,   25.00f }, /* 寒冰三叶草 */
	{ "PlantSnowCornpult",   82.00f,  128.00f,   0.00f,  -8.00f }, /* 寒冰投射手 */
	{ "PlantSnowPeaCat",   90.00f,   95.00f,   0.00f,  -9.00f }, /* 寒冰香蒲 */
	{ "PlantSnowShroom",  142.00f,  142.00f,   0.00f,  -0.00f }, /* 雪花寒冰菇 */
	{ "PlantSpikeShroom",   94.73f,   98.00f,   0.00f,   3.81f }, /* 雷果子 */
	{ "PlantSpringFumeShroom",   87.00f,   95.00f,   7.00f,  -0.00f }, /* QQ弹弹大喷菇 */
	{ "PlantSquashKing",   116.68f,  153.00f,   25.32f,   1.10f }, /* 窝瓜王 */
	{ "PlantSquidGloomShroom",   90.00f,  101.00f,   6.00f,   0.50f }, /* 章鱼忧郁菇 */
	{ "PlantStarleaf",   67.00f,   70.00f,   1.00f,  -1.00f }, /* 杨桃保护伞 */
	{ "PlantStressShroom",   96.46f,  102.00f,   0.00f,   1.66f }, /* 增压大喷菇 */
	{ "PlantSunBean",   60.00f,   64.00f,   2.00f,   0.50f }, /* 阳光豆 */
	{ "PlantSunBomb",   85.00f,   89.00f,   4.00f,  -3.00f }, /* 阳光炸弹 */
	{ "PlantSunCactus",  124.83f,  211.00f,   2.21f,  -3.31f }, /* 骄阳仙人掌 */
	{ "PlantSunMine",   75.00f,   79.00f,   3.00f,  -0.50f }, /* 阳光土豆雷 */
	{ "PlantSunPad",   81.00f,   96.00f,  14.00f,  -0.00f }, /* 骄阳睡莲 */
	{ "PlantSunPeashooter",   90.00f,   94.00f,   0.00f,   2.00f }, /* 骄阳豌豆射手 */
	{ "PlantSunPot",   70.00f,   80.00f,   5.00f,   2.50f }, /* 阳光花盆 */
	{ "PlantSunShroom",   84.00f,   93.00f,   2.00f,  -2.50f }, /* 阳光向日葵 */
	{ "PlantSunflowerPea",   99.00f,  106.00f,   0.00f,  -0.00f }, /* 豌豆向日葵 */
	{ "PlantSunpult",   86.00f,  112.00f,   6.00f,  -4.00f }, /* 阳光菇投手 */
	{ "PlantTabooBean",   76.95f,  144.00f,  67.05f,   1.10f }, /* 禁忌咖啡豆 */
	{ "PlantTabooDoomShroom",   85.00f,  143.00f,   0.00f,   1.50f }, /* 禁忌毁灭菇 */
	{ "PlantThreePeaterG",   80.00f,   81.00f,   0.00f,  -1.00f }, /* 大蒜三线射手 */
	{ "PlantTwinKabbage",   92.71f,  105.00f,   0.00f,  -0.00f }, /* 双重玉米卷香蒲 */
	{ "PlantTwinSunShroom",   94.00f,  102.00f,   2.00f,  -1.50f }, /* 双子阳光向日葵 */
	{ "PlantUmbrellaTorch",   81.00f,   85.00f,   2.00f,  -1.00f }, /* 火炬保护伞 */
	{ "PlantVIPNut",   94.00f,  102.00f,   5.00f,  -0.50f }, /* 至尊VIP坚果 */
	{ "PlantWallnutSquash",   83.00f,   87.00f,   3.00f,  -0.00f }, /* 窝瓜坚果 */
	{ "PlantWallnutZ",   79.00f,   85.00f,   5.00f,  -1.50f }, /* 僵尸坚果 */
	{ "PlantWildPea",  107.00f,  109.00f,   0.00f,   3.00f }, /* 狂野机枪射手 */
	{ "PlantWinterMelonCat",   91.00f,   99.00f,   0.00f,  -7.00f }, /* 冰瓜香蒲 */
	{ "PlantWinterMelonShroom",   86.00f,   88.00f,   0.00f,   6.50f }, /* 冰瓜大喷菇 */
	{ "PlantWinterMelonX",  116.89f,  161.00f,  23.16f,  -6.07f }, /* 极寒冰瓜投手 */
	{ "PlantPeaShooterSingle",   71.00f,   73.00f,   0.00f,  -0.50f }, /* 豌豆射手 */
	{ "PlantSnowwood",   94.00f,   96.00f,   1.00f,  -0.00f }, /* 冰炬树桩 */
	{ "PlantBlover",   90.00f,  119.00f,   18.00f,   9.50f }, /* 三叶草 */
	{ "PlantCoffeeBlover",   90.00f,  325.00f,   95.00f,   18.50f }, /* 咖啡三叶草 */
	{ "PlantCabbageCobX",   82.00f,  128.00f,   6.00f, -10.50f }, /* 玉米卷重炮手 */
	{ "PlantCabbagepult",   83.00f,  111.00f,   4.00f,  -2.50f }, /* 卷心菜投手 */
	{ "PlantCactus",   90.56f,  161.00f,   3.77f,  12.58f }, /* 仙人掌 */
	{ "PlantCaltrop",   35.00f,   46.00f,   2.00f,   0.50f }, /* Caltrop */
	{ "PlantCatTail",   76.00f,   93.00f,   0.00f,  -9.50f }, /* 猫尾草 */
	{ "PlantCherryBomb",   65.00f,   88.00f,  11.00f,   0.50f }, /* 樱桃炸弹 */
	{ "PlantChomper",  105.35f,  145.00f,   2.27f,  14.73f }, /* 大嘴花 */
	{ "PlantCobCannon",   102.74f,  306.00f,   1.10f,   -13.26f }, /* 玉米加农炮 */
	{ "PlantCoffeebean",   63.00f,  126.00f,  63.00f,  -0.00f }, /* 咖啡豆 */
	{ "PlantCornRotater",   67.00f,  100.00f,   3.00f,  -7.00f }, /* 玉米旋转机 */
	{ "PlantCornpult",   80.00f,  128.00f,   2.00f,  -1.50f }, /* 玉米投手 */
	{ "PlantDoomShroom",   78.00f,   98.00f,   0.00f,  -0.00f }, /* 毁灭菇 */
	{ "PlantDoomShroomGar",   80.00f,  105.00f,   0.00f,  -1.00f }, /* 红眼毁灭菇 */
	{ "PlantFireSnowPeaG",    112.00f,  112.00f,    0.00f,  -4.39f }, /* 冰火裂荚机枪射手 */
	{ "PlantGarlic",  100.00f,  101.00f,   0.00f,  -0.00f }, /* 大蒜 */
	{ "PlantGatlingPea",   77.00f,   81.00f,   0.00f,   5.00f }, /* 机枪射手 */
	{ "PlantGatlingPeaZ",   76.00f,   89.00f,   2.00f,   1.00f }, /* GatlingPeaZ */
	{ "PlantGatlingPot",   71.00f,   75.00f,   2.00f,   2.50f }, /* 机枪花盆 */
	{ "PlantGoldMagnet",   73.00f,   86.00f,   0.00f,  -0.50f }, /* 吸金磁 */
	{ "PlantGravebuster",   72.00f,  75.00f,   0.00f,   -0.00f }, /* 墓碑吞噬者 */
	{ "PlantHypnoPatch",   74.00f,   74.00f,   0.00f,   1.00f }, /* 魅惑菇丛 */
	{ "PlantHypnoShroom",   73.00f,   73.00f,   0.00f,  -0.00f }, /* 魅惑菇 */
	{ "PlantHypnoShroomIce",   96.00f,   98.00f,   0.00f,  -1.00f }, /* 冰炬魅惑菇 */
	{ "PlantIceShroom",   71.00f,   71.00f,   0.00f,  -0.00f }, /* 寒冰菇 */
	{ "PlantJalapeno",   74.00f,   89.00f,   2.00f,   1.00f }, /* 火爆辣椒 */
	{ "PlantLilyPad",   55.00f,   75.00f,  12.00f,  -0.00f }, /* 睡莲 */
	{ "PlantLmitater",   72.00f,   73.00f,   1.00f,  -0.00f }, /* Lmitater */
	{ "PlantMagnetsShroom",   70.00f,  83.00f,   3.00f,   11.00f }, /* MagnetsShroom */
	{ "PlantMarigold",   75.00f,   75.00f,   0.00f,  -0.00f }, /* 金盏花 */
	{ "PlantMelonpult",  103.12f,  150.00f,  12.89f,  -5.27f }, /* 西瓜投手 */
	{ "PlantPeaShooter",   67.00f,   69.00f,   0.00f,   2.00f }, /* 双发射手 */
	{ "PlantPlantern",   83.00f,   83.00f,   0.00f,  -0.00f }, /* 路灯花 */
	{ "PlantPopcornpult",   81.00f,  128.00f,   1.00f,  -6.50f }, /* 爆米花投手 */
	{ "PlantPot",   63.00f,   63.00f,   0.00f,  -0.00f }, /* 花盆 */
	{ "PlantPotatoMine",   71.00f,   72.00f,   0.00f,   1.00f }, /* 土豆雷 */
	{ "PlantPuffShroom",   37.00f,   41.00f,   2.00f,  -0.50f }, /* 小喷菇 */
	{ "PlantPumpkin",     71.00f,   71.00f,    0.00f,  -0.00f }, /* 南瓜壳 */
	{ "PlantPumpkinFort",   121.00f,  121.00f,    0.00f,  -0.55f }, /* 南瓜堡垒 */
	{ "PlantScaredyShroom",   71.00f,   77.00f,   1.00f,   7.00f }, /* 胆小菇 */
	{ "PlantSeaShroom",   59.00f,   66.00f,   1.00f,   1.00f }, /* 海蘑菇 */
	{ "PlantSnowPea",   69.00f,   69.00f,   0.00f,   1.00f }, /* 寒冰射手 */
	{ "PlantSpikeRock",   44.00f,   51.00f,   2.00f,  -0.00f }, /* 地刺王 */
	{ "PlantSpringFumeShroomIceCold",   86.00f,   86.00f,   0.00f,  -0.00f }, /* 冰冰凉凉大喷菇 */
	{ "PlantSquash",     89.71f,  103.00f,    0.00f,  -1.11f }, /* 窝瓜 */
	{ "PlantStarfruit",   71.00f,   75.00f,   2.00f,  -0.00f }, /* 杨桃 */
	{ "PlantSunFlower",   71.00f,   71.00f,   0.00f,  -0.50f }, /* 向日葵 */
	{ "PlantSunShroomO",   38.00f,   38.00f,   0.00f,  -0.00f }, /* SunShroomO */
	{ "PlantTallnut",  112.00f,  112.00f,   0.00f,  -0.00f }, /* 高坚果 */
	{ "PlantTallnutPS",  118.00f,  121.00f,   0.00f,  -0.50f }, /* 原始钢刺果 */
	{ "PlantTanglekelp",   65.00f,  83.00f,   18.00f,   28.00f }, /* 缠绕海草 */
	{ "PlantThreeCactus",   92.00f,   92.00f,   0.00f,  -0.00f }, /* 三叶仙人掌 */
	{ "PlantThreePeater",   80.51f,   80.51f,   0.00f,   0.00f }, /* 三线射手 */
	{ "PlantThreePeaterZ",   79.00f,   79.00f,   0.00f,   0.00f }, /* 僵尸三线射手 */
	{ "PlantTorchwood",   86.00f,   87.00f,   0.00f,  -0.00f }, /* 火炬树桩 */
	{ "PlantTwinSunflower",   82.00f,   82.00f,   0.00f,  -0.00f }, /* 双子向日葵 */
	{ "PlantUmbrellaleaf",   63.00f,   63.00f,   0.00f,  -1.00f }, /* Umbrellaleaf */
	{ "PlantWallnut",   70.00f,   70.00f,   0.00f,  -0.50f }, /* 坚果墙 */
	{ "PlantWallnutBowling",   70.00f,   70.00f,   0.00f,  -0.50f }, /* WallnutBowling */
	{ "PlantWinterMelon",  110.50f,  153.00f,  14.57f,  -3.64f }, /* WinterMelon */
	/* 向日葵女王：本表是 183 株时代的产物（TD_PLANTS 现在 354 行），她没有
	 * 尺寸行时会退回 PLANT_WORLD_H_DEFAULT(70)/canvas_h 70，把 128 高的页面
	 * 压到 70 —— 即便登记了 idle 也会画得很小。数值由
	 * tools/gen_plant_world_size.py 按真实页面算（cell 102x128、内容
	 * y=20..113、invk=1.0，来源 baked-page(no-scale-info)），逐值抄自
	 * 该生成器的 --out 输出，不是手估。 */
	{ "PlantQueenSunFlower",   93.00f,  128.00f,  15.00f,   1.00f }, /* 向日葵女王 */
	/* ---- v123 批量补齐：数值全部来自 tools/gen_plant_world_size.py 的
	 * work/plant_world_size_candidate_354.h（真实页面像素 + pad/dx），
	 * 不是手估。已有 184 行的值一律未改。---- */
	{ "PlantApple",   88.00f,  115.00f,  12.00f,  -8.50f }, /* 苹果闹钟 */
	{ "PlantAppleGreen",   88.00f,  115.00f,  12.00f,   3.50f }, /* 逆时闹钟 */
	{ "PlantBowlingEasterEgg",   73.00f,   77.00f,   3.00f,   3.00f }, /* BowlingEasterEgg */
	{ "PlantCactusQX",  111.16f,  197.00f,  18.71f,   9.35f }, /* 全息仙人掌 */
	{ "PlantCatTailTP",   95.05f,  105.00f,   0.00f, -12.71f }, /* 传送猫尾草 */
	{ "PlantCherryBean",   71.00f,  128.00f,  57.00f,  -0.00f }, /* 樱桃豆 */
	{ "PlantCherryMine",   73.00f,   79.00f,   3.00f,  -0.00f }, /* 樱桃土豆雷 */
	{ "PlantCoffeeSheild",   93.00f,   98.00f,   2.00f,   1.50f }, /* 护盾咖啡豆 */
	{ "PlantCoffeebeanSale",   85.00f,   92.00f,   2.00f,  -1.50f }, /* 促销豆 */
	{ "PlantCornpultGene",  105.08f,  146.00f,   0.00f,  -8.30f }, /* 基因玉米投手 */
	{ "PlantCubeBox",   92.00f,  120.00f,  26.00f,   2.50f }, /* 魔方盒子 */
	{ "PlantDayVase",   98.00f,  102.00f,   2.00f,  -0.00f }, /* 日月罐子 */
	{ "PlantDiceBomb",   76.00f,   81.00f,   3.00f,   0.50f }, /* 科技骰子炸弹 */
	{ "PlantDisguiserBlover",   75.00f,   83.00f,   1.00f,  -1.00f }, /* 伪装的三叶草 */
	{ "PlantDisguiserCherry",   75.00f,   83.00f,   1.00f,  -4.00f }, /* 伪装的樱桃炸弹 */
	{ "PlantDisguiserGatling",   81.00f,   83.00f,   1.00f,  -4.00f }, /* 伪装的机枪射手 */
	{ "PlantDisguiserSunFlower",   81.00f,   83.00f,   1.00f,  -0.50f }, /* 伪装的向日葵 */
	{ "PlantEMPCherry",   72.00f,   84.00f,   7.00f,  -0.50f }, /* 脉冲小樱桃 */
	{ "PlantEMPlantern",  100.00f,  127.00f,  17.00f,   0.50f }, /* 电磁路灯花 */
	{ "PlantEnergyBean",   63.00f,   87.00f,  11.00f,  -4.50f }, /* 蓄能咖啡豆 */
	{ "PlantFeverBlover",   96.00f,  325.00f,  95.00f,  19.00f }, /* 狂热三叶草 */
	{ "PlantFirework",   97.00f,   99.00f,   1.00f,  -1.00f }, /* 潜艇烟花 */
	{ "PlantGardenSet",   75.00f,   81.00f,   4.00f,   0.50f }, /* 花园套装 */
	{ "PlantGarlicBird",  108.00f,  111.00f,   2.00f,  -0.00f }, /* 蒜鸟 */
	{ "PlantGarlicBomb",  121.00f,  125.00f,   3.00f,  -0.00f }, /* 大蒜炸弹 */
	{ "PlantGarlicTallnut",  127.00f,  128.00f,   0.00f,  -0.00f }, /* 大蒜高坚果 */
	{ "PlantGarlicWood",  111.00f,  113.00f,   1.00f,  -0.00f }, /* 大蒜火炬树桩 */
	{ "PlantGhostbuster",   95.00f,  167.00f,  37.00f,   1.00f }, /* 幽灵吞噬者 */
	{ "PlantGiftMachine",  122.00f,  128.00f,   6.00f,   1.50f }, /* 礼盒机 */
	{ "PlantGoldHammer",   72.00f,  128.00f,  28.00f,   1.50f }, /* 黄金锤子 */
	{ "PlantGravebomber",   72.00f,   75.00f,   0.00f,  -0.00f }, /* 墓碑爆破者 */
	{ "PlantGuardNut",   93.85f,  106.00f,   8.83f,  15.46f }, /* 坚果护卫 */
	{ "PlantHammerLight",   72.00f,  128.00f,  28.00f,   1.00f }, /* 荧光木槌 */
	{ "PlantHurtTallnut",  119.00f,  123.00f,   2.00f,   0.50f }, /* 受伤的高坚果 */
	{ "PlantHypnoBean",   64.00f,  128.00f,  64.00f,  -0.00f }, /* 魅惑咖啡豆 */
	{ "PlantHypnoBlover",   89.00f,  440.00f, 146.00f,  25.00f }, /* 魅惑三叶草 */
	{ "PlantHypnoPot",   64.00f,   66.00f,   1.00f,  -0.00f }, /* 魅惑花盆 */
	{ "PlantHypnoSeed",   30.00f,   37.00f,   4.00f,  -0.00f }, /* HypnoSeed */
	{ "PlantHypnoShroomGhost",  101.00f,  111.00f,   6.00f,  -0.00f }, /* 鬼影魅惑菇 */
	{ "PlantHypnoShroomLight",   82.89f,   84.00f,   0.00f,   0.55f }, /* 荧光魅惑菇 */
	{ "PlantHypnoShroomSun",   77.00f,   80.00f,   2.00f,   0.50f }, /* 阳光魅惑菇 */
	{ "PlantIceBomb",   65.00f,   70.00f,   2.00f,   1.50f }, /* 寒冰炸弹 */
	{ "PlantIceKelp",   65.00f,   83.00f,  18.00f,  28.00f }, /* 寒冰海草 */
	{ "PlantIceShroomGene",   82.00f,   89.00f,   6.00f,   0.50f }, /* 基因寒冰菇 */
	{ "PlantIceStinky",   58.00f,   61.00f,   1.00f,  -0.00f }, /* 水晶蜗牛 */
	{ "PlantInsaniKelp",   84.00f,  102.00f,  18.00f,  28.50f }, /* 怪怪水草 */
	{ "PlantJalaPurify",   92.00f,   95.00f,   2.00f,  -1.00f }, /* 净化辣椒 */
	{ "PlantJalaTorch",   98.00f,  102.00f,   2.00f,  -0.50f }, /* 火炬辣椒 */
	{ "PlantJalaVase",   87.00f,  105.00f,   9.00f,   3.50f }, /* 泡椒罐子 */
	{ "PlantJalapenopepe",   81.00f,   85.00f,   2.00f,  -0.00f }, /* 泡椒炸弹 */
	{ "PlantJewelBomb",   84.00f,   87.00f,   2.00f,  -1.00f }, /* 宝石炸弹 */
	{ "PlantKelpMine",   70.00f,   85.00f,  15.00f,  25.50f }, /* 缠绕水雷 */
	{ "PlantLampShroom",  112.00f,  116.00f,   2.00f,   0.50f }, /* 灵感菇 */
	{ "PlantLightBean",   95.00f,  128.00f,  22.00f,  -2.00f }, /* 荧光豆 */
	{ "PlantLilyLeaf",   66.00f,   69.00f,   1.00f,  -0.50f }, /* 荷叶伞 */
	{ "PlantLilyPadMagic",   66.00f,   83.00f,   9.00f,   0.50f }, /* 魔法睡莲 */
	{ "PlantLilyPot",   63.00f,   83.00f,  16.00f,  -0.00f }, /* 花盆睡莲 */
	{ "PlantLuckyBlover",  120.00f,  127.00f,   3.00f,  -0.00f }, /* 幸运四叶草 */
	{ "PlantMagicBean",   80.00f,  128.00f,  38.00f,  -2.00f }, /* 魔术咖啡豆 */
	{ "PlantMagicRoot",   53.00f,   61.00f,   7.00f,  -0.00f }, /* 魔法树根 */
	{ "PlantMagnetBomb",   67.00f,   71.00f,   3.00f,   0.50f }, /* 磁力樱桃炸弹 */
	{ "PlantMagnetPumpkin",   63.00f,   63.00f,   0.00f,  -0.00f }, /* 磁力南瓜壳 */
	{ "PlantMagnetShroomDM",   76.94f,  133.00f,  27.48f,  14.84f }, /* 毁灭磁力菇 */
	{ "PlantMagnetshroomS",   70.00f,   83.00f,   3.00f,  11.00f }, /* 杨桃磁力菇 */
	{ "PlantMarigoldG",  103.00f,  106.00f,   2.00f,   0.50f }, /* 财神金盏花 */
	{ "PlantMedicPlantern",  102.00f,  105.00f,   1.00f,  -0.00f }, /* 治愈路灯花 */
	{ "PlantMedicPot",   89.00f,   93.00f,   1.00f,  -0.00f }, /* 治愈花盆 */
	{ "PlantMiniPinata",   73.00f,   77.00f,   2.00f,   0.50f }, /* 迷你软糖 */
	{ "PlantMininut",   30.00f,   33.00f,   1.00f,  -0.50f }, /* Mininut */
	{ "PlantMoneyNut",   82.00f,   85.00f,   2.00f,  -0.50f }, /* 坚果存钱罐 */
	{ "PlantNutSeed",   45.00f,   47.00f,   1.00f,  -0.00f }, /* 瓜子 */
	{ "PlantPanGoldBean",   71.00f,  128.00f,  57.00f,  -0.00f }, /* 淘金豆 */
	{ "PlantPlanternTanglekelp",   84.00f,   88.00f,   4.00f,  28.50f }, /* 缠绕灯草 */
	{ "PlantPlanternTime",  124.00f,  128.00f,   1.00f,  -0.00f }, /* 时光路灯花 */
	{ "PlantPorTallnut",  119.00f,  123.00f,   2.00f,  -1.00f }, /* 传送门高坚果 */
	{ "PlantPotQX",   50.00f,   75.00f,   3.00f,   4.50f }, /* 全息投影花盆 */
	{ "PlantPotSale",   70.00f,   73.00f,   2.00f,  -0.50f }, /* 促销花盆 */
	{ "PlantPotVampire",   73.00f,   77.00f,   2.00f,  -0.50f }, /* 吸血花盆 */
	{ "PlantPotatoMineQX",   88.00f,  105.00f,  16.00f,   5.00f }, /* 全息土豆雷 */
	{ "PlantPotatoMineR",   75.00f,   79.00f,   3.00f,  -0.50f }, /* 火爆地雷 */
	{ "PlantPresentBox",   92.00f,   99.00f,   3.00f,   3.00f }, /* 抽奖盒子 */
	{ "PlantPresentBoxGreen",  110.00f,  115.00f,   2.00f,   3.00f }, /* 自费盒子 */
	{ "PlantPrimalNut",   79.00f,   83.00f,   3.00f,  -0.50f }, /* 原始坚果 */
	{ "PlantPuffShroomElf",   43.00f,   43.00f,   0.00f,  -0.00f }, /* 精灵小喷菇 */
	{ "PlantPumpLantern",   91.00f,   95.00f,   2.00f,  -0.50f }, /* 南瓜灯 */
	{ "PlantRichwood",  104.00f,  118.00f,   1.00f,   1.50f }, /* 宝藏树桩 */
	{ "PlantRobot",  114.00f,  116.00f,   2.00f,  -0.00f }, /* 植物组合机甲 */
	{ "PlantShootingStars",   61.00f,   98.00f,  22.00f,  10.50f }, /* 流星 */
	{ "PlantSquashVase",   87.00f,   92.00f,   2.00f,   1.00f }, /* 罐子窝瓜 */
	{ "PlantSunFlagbean",   60.00f,  128.00f,  48.00f,   8.00f }, /* 旗帜阳光豆 */
	{ "PlantSunFlowerMagic",   99.00f,  106.00f,   6.00f,   1.00f }, /* 魔法向日葵 */
	{ "PlantSunFlowerQX",   78.00f,   96.00f,  16.00f,   1.50f }, /* 全息向日葵 */
	{ "PlantSunFlowerZ",   76.00f,   83.00f,   2.00f,  -0.50f }, /* 僵尸向日葵 */
	{ "PlantSunGodBean",   79.00f,  128.00f,  25.00f,   2.50f }, /* 太阳神咖啡豆 */
	{ "PlantSunShroomCharge",   47.00f,   82.00f,  16.00f,  -0.00f }, /* 充能阳光菇 */
	{ "PlantSunTransfer",  142.00f,  197.00f,  40.00f,   5.50f }, /* 阳光中转站 */
	{ "PlantTallnutUmbrella",  128.00f,  128.00f,   0.00f,  -2.00f }, /* 叶子高坚果 */
	{ "PlantTanglekelpH",   65.00f,   83.00f,  18.00f,  28.00f }, /* 魅惑海草 */
	{ "PlantTorchwoodStar",   94.00f,   96.00f,   1.00f,  -0.00f }, /* 杨桃树桩 */
	{ "PlantTorchwoodZ",   94.00f,   96.00f,   1.00f,  -0.00f }, /* 僵尸火炬树桩 */
	{ "PlantUpgradebean",   81.00f,   89.00f,   2.00f,  -2.00f }, /* 升值豆 */
	{ "PlantGrowCoffeebean",   81.00f,   89.00f,   2.00f,  -2.00f }, /* 成长咖啡豆 */
	{ "PlantWallnutHole",   73.00f,   77.00f,   3.00f,  -0.00f }, /* 坑洞坚果 */
	{ "PlantWallnutQX",   98.00f,  115.00f,  17.00f,   4.50f }, /* 全息激光坚果 */
	{ "PlantWallnutSale",   81.00f,   88.00f,   2.00f,   0.50f }, /* 促销坚果 */
	{ "PlantWallnutShooter",   85.00f,   88.00f,   2.00f,   0.50f }, /* WallnutShooter */
	{ "PlantWildMine",   75.00f,   79.00f,   3.00f,   0.50f }, /* 狂野土豆雷 */
	{ "PlantCatGatlingPea",   108.00f,  117.00f,   0.00f,   5.00f }, /* 猫猫星机枪 */
	{ "PlantPeaShooterMagic",   82.00f,  88.00f,   0.00f,   2.50f }, /* 魔法豌豆射手 */
	{ "PlantPiratePeater",   92.00f,  92.00f,   0.00f,   0.50f }, /* 海盗三线射手 */
	{ "PlantStarPeater",   81.00f,  81.00f,   0.00f,   0.50f }, /* 杨桃三线射手 */
	{ "PlantThreeHybirdPeater",   76.00f,  76.00f,   0.00f,   0.50f }, /* 杂交三线射手 */
	{ "PlantThreePeaterU",   81.00f,  81.00f,   0.00f,   0.50f }, /* 浴火三线射手 */
	{ "PlantPumpSled",   79.00f,   79.00f,   0.00f,   -0.00f }, /* 巨型南瓜雪橇 */
	{ "PlantPumpkinBig",   84.00f,   84.00f,   0.00f,   -0.00f }, /* 巨型南瓜壳 */
	{ "PlantPumpkinNut",   66.00f,  66.00f,   0.00f,   -0.00f }, /* 坚果南瓜壳 */
	{ "PlantPumpkinPea",   66.00f,   66.00f,   0.00f,   -0.00f }, /* 豆荚壳 */
	{ "PlantPumpkinPult",   88.00f,  135.00f,   0.00f,   -5.50f }, /* 南瓜投手 */
	{ "PlantPumpkinRobot",   66.00f,  66.00f,   0.00f,   1.00f }, /* 机械防爆南瓜 */
    /* ---- v123 第四批：C 类 36 株（页面 1:1 后由生成器实算） ---- */
	{ "PlantCabbageCob",   71.00f,  122.00f,   3.00f,  -3.00f }, /* 玉米卷迫击炮 */
	{ "PlantCabbagepultInside",   89.00f,  118.00f,   3.00f,  -0.50f }, /* 内卷投手 */
	{ "PlantCaltropMelon",   25.00f,   28.00f,   1.00f,  -0.00f }, /* CaltropMelon */
	{ "PlantCaltropSnow",   37.00f,   82.00f,  21.00f,  -3.00f }, /* 寒冰地刺 */
	{ "PlantCaltropZ",   37.00f,   41.00f,   2.00f,  -0.00f }, /* 僵尸地刺 */
	{ "PlantCatTailZ",   76.00f,   94.00f,   1.00f, -11.00f }, /* 僵尸猫尾草 */
	{ "PlantCattailMagic",   78.00f,  106.00f,   2.00f, -11.50f }, /* 魔法猫尾草 */
	{ "PlantChomperBlow",  100.00f,  108.00f,   5.00f,  -2.00f }, /* 三叶大嘴花 */
	{ "PlantChomperMagic",  112.00f,  116.00f,   1.00f,  -0.50f }, /* 魔法大嘴花 */
	{ "PlantChomperPot",   88.00f,   92.00f,   1.00f,  -0.00f }, /* 大嘴花盆 */
	{ "PlantChomperZ",  100.00f,  108.00f,   5.00f,   0.50f }, /* 僵尸大嘴花 */
	{ "PlantDiamondseed",   74.00f,   91.00f,   9.00f,  -5.50f }, /* 钻石种子 */
	{ "PlantFumeSeaShroom",   63.00f,   67.00f,   1.00f,   6.00f }, /* 大海菇 */
	{ "PlantFumeShroomMagic",   86.00f,   93.00f,   2.00f,   6.50f }, /* 魔法大喷菇 */
	{ "PlantGWC",   99.00f,  104.00f,   2.00f, -13.00f }, /* 狗尾草 */
	{ "PlantGarCobCannon",  113.00f,  313.00f,   5.00f, -11.00f }, /* 僵尸加农炮 */
	{ "PlantGatlingCabbage",   83.00f,  111.00f,   4.00f,   2.50f }, /* 机枪卷心菜投手 */
	{ "PlantGoldCat",   79.00f,   99.00f,   7.00f, -11.00f }, /* 招财猫 */
	{ "PlantGoldPea",   97.00f,  113.00f,   8.00f,  -1.00f }, /* 吸金磁射手 */
	{ "PlantHWC",  103.00f,  107.00f,   2.00f,  -0.00f }, /* 狐尾草 */
	{ "PlantPeaVase",   86.00f,   97.00f,   2.00f,   1.50f }, /* 罐子豌豆射手 */
	{ "PlantPeashooterZ",   68.00f,   89.00f,   2.00f,  -0.50f }, /* 僵尸豌豆射手 */
	{ "PlantPotatoCobCannon",   81.00f,  239.00f,  13.00f, -16.00f }, /* 土豆加农炮 */
	{ "PlantPotatoStar",   79.00f,   93.00f,  11.00f,  -0.00f }, /* 土杨桃 */
	{ "PlantPumpkinWizard",  116.00f,  124.00f,   6.00f,  -2.50f }, /* 巫师南瓜 */
	{ "PlantSWC",   83.00f,   93.00f,   3.00f,  -7.00f }, /* 鼠尾草 */
	{ "PlantScaredyShroomElf",   68.00f,   77.00f,   1.00f,   7.50f }, /* 精灵胆小菇 */
	{ "PlantSeaShroomMagic",   75.00f,   83.00f,   1.00f,  -2.00f }, /* 魔法海蘑菇 */
	{ "PlantSealeaf",   67.00f,   74.00f,   1.00f,   1.00f }, /* 海叶伞 */
	{ "PlantSnowManPea",  107.00f,  125.00f,   2.00f,  -2.50f }, /* 雪球射手 */
	{ "PlantSpikeChomper",  115.00f,  122.00f,   5.00f,  -1.00f }, /* 大王钢齿花 */
	{ "PlantSplitPeaCat",   87.00f,   97.00f,   1.00f,  -5.50f }, /* 裂荚香蒲 */
	{ "PlantStarCaltrop",   67.00f,   70.00f,   2.00f,   0.50f }, /* 地刺杨桃 */
	{ "PlantStarRobot",   66.00f,   69.00f,   2.00f,   0.50f }, /* 机械杨桃 */
	{ "PlantTallnutSurf",  119.00f,  142.00f,   2.00f,   9.50f }, /* 洋流高坚果 */
	{ "PlantThreeCornpult",   81.00f,  142.00f,  14.00f,  -2.00f }, /* 三线玉米投手 */
};

#define PLANT_WORLD_SIZE_COUNT ((int)(sizeof(PLANT_WORLD_SIZES)/sizeof(PLANT_WORLD_SIZES[0])))
#define PLANT_WORLD_H_DEFAULT 70.0f

#endif /* PLANT_WORLD_SIZE_CATALOG_H */
