/* Generated from original TowerDefensePacketInit.json and mainline rewards. */
typedef struct { const char *level, *plant; } PlantUnlockReward;
static const char *const PLANT_UNLOCK_INITIAL[] = {
    /* v226：豌豆向日葵必须留在初始 —— 1-5 铲子教程要挖掉的 3 株之一，
     * 且全表没有第二条获取途径，摘掉会永久不可得。
     * v233：原作豌豆射手 PlantPeaShooterSingle 从初始池移除（维护者决定暂不解锁，
     * 待想好更合理的获取方式再放进来；原版植物统一先锁，不影响已奖励的杂交植物）。 */
    "PlantSunflowerPea",
    /* v267：盛水陶盆已按 2026-11-14 维护者要求从初始池拿开，先保持锁定；
     * 以后要放回时在这里加一行，或给它单独登记关卡 / 商店奖励。 */
};
static const PlantUnlockReward PLANT_UNLOCK_REWARDS[] = {
    /* ==== v236：清理「永不发放」的重复条目（2026-11-12） ====
     * app_level_reward_plant() 对同一关只返回数组里**第一个**匹配项，
     * 原来 297 条里有 118 条排在后面，永远不会成为奖励画面上的那一条，
     * 只是被 app_plant_unlocked() 当成「有登记」而悄悄放进了卡池。
     * 现在整表收敛成「每关恰好一条」= 179 条，奖励画面与解锁口径一致。
     * v246 追加：第二章重排后有 5 关刻意留了第二条（只为保住被挤掉植物
     * 的解锁登记，不进奖励画面），见下方 v246 注释，别照 179 这个数硬校验。
     *
     * 副作用（维护者已确认接受）：45 株植物失去唯一获取途径，真正变为锁定 ——
     * 36 株原版植物（向日葵 / 坚果墙 / 樱桃炸弹 / 寒冰射手 等，v89 段那批）
     * 加 9 个保龄球与杂交变体（火炬坚果保龄球、冰冻坚果保龄球、火爆坚果保龄球、
     * 磁力坚果保龄球、西瓜坚果保龄球、窝瓜坚果保龄球、坚果保龄球、
     * 地刺西瓜投手、机枪花盆）。完整名单见本文件 v235 及以前的 git 版本。
     * 方向与 v233「原版植物统一先锁，待想好更合理的获取方式再放进来」一致。
     *
     * 以后要重新放出这些植物，请**新增**一条并放在该关第一位；
     * 别再往同一关追加第二条 —— 那只会重新变成死条目。 */
    {"Level10_1", "PlantPeaShooterMagic"},
    {"Level10_10", "PlantTallnutSurf"},
    {"Level10_12", "PlantIceKelp"},
    {"Level10_13", "PlantChomperMagic"},
    {"Level10_16", "PlantSeaShroomMagic"},
    {"Level10_17", "PlantMagicRoot"},
    {"Level10_18", "PlantLilyPadMagic"},
    {"Level10_19", "PlantFumeShroomMagic"},
    {"Level10_2", "PlantSunFlowerMagic"},
    {"Level10_3", "PlantGuardNut"},
    {"Level10_4", "PlantMagicStoneNut"},    /* 9-14 魔法石坚果（Display 9-14 = Level10_4，由旧 Level10_20 移来） */
    {"Level10_6", "PlantScaredyShroomElf"}, /* 9-16 精灵胆小菇（Display 9-16 = Level10_6，由旧 Level10_15 移来） */
    {"Level10_5", "PlantPuffShroomElf"},
    {"Level10_7", "PlantPumpkinWizard"},    /* 9-17 巫师南瓜（主奖励，由死条目 Level10_19 移来） */
    {"Level10_7", "PlantPotVampire"},       /* 9-17 吸血花盆（次要奖励，与主奖励同关一起发） */
    {"Level10_8", "PlantWildMine"},
    /* ==== v226 第一章奖励重排（用户 2026-11-12 口径） ====
     * 1-1 阳光炸弹 / 1-2 阳光地雷 / 1-3 火炬坚果 / 1-4 铲子(道具) /
     * 1-5 阳光向日葵 / 1-6 双发仙人掌 / 1-7 三叶大嘴花 / 1-8 磁力坚果 /
     * （v233：原 1-1 阳光向日葵 / 1-5 阳光地雷 对调 —— 先拿阳光地雷，再拿阳光向日葵）
     * v237（用户 2026-11-12）：1-1 与 1-2 再对调 —— 1-1 改发阳光炸弹、1-2 改发阳光土豆雷。
     * v238（用户 2026-11-12）：删掉原 1-11 / 1-12 两关，原 1-13/14/15 前移成
     * 新 1-11/1-12/1-13；1-10 改发黄油地刺（= 玉米地刺 PlantCorntrop）。
     * 被删两关的奖励随关卡下线：原 1-10 的磁力玉米投手、原 1-11 的骄阳豌豆
     * 射手不再有获取途径（图鉴仍可见）。关卡名是内容库稳定 ID，前移靠
     * td_level_order.h 的顺序表，这里的键一律不跟着编号改。
     * 新口径：1-9 无 / 1-10 玉米地刺(黄油地刺) /
     * 1-11 魅惑大蒜 / 1-12 僵尸便条(道具) / 1-13 阳光胆小菇。
     * "@SHOVEL" / "@NOTE1" 不是植物：它们由 app_level_reward_plant 原样返回，
     * scene_award.c 见到 '@' 前缀就改画道具页，App 层用 app_shovel_unlocked()
     * 判断铲子是否已到手。新增道具都走这个前缀，别往 TD_PLANTS 里塞。 */
    {"Level1_5", "PlantSunShroom"},
    {"Level1_10", "PlantCorntrop"},
    {"Level1_13", "PlantHypnoGarlic"},
    {"Level1_14", "@NOTE1"},
    {"Level1_15", "PlantScaredySunShroom"},
    {"Level1_2", "PlantSunMine"},
    {"Level1_3", "PlantFirenut"},
    {"Level1_4", "@SHOVEL"},
    {"Level1_1", "PlantSunBomb"},
    {"Level1_6", "PlantReCactus"},
    {"Level1_7", "PlantChomperBlow"},
    {"Level1_8", "PlantMagnetnut"},
    /* ==== v246（用户 2026-11-12）第二章 / 3-2 奖励重排 ==================
     * 用户口径：2-3 小喷菇丛(新) / 2-4 增压大喷菇 / 2-5 冰瓜大喷菇(300) /
     * 2-6 红眼菇 / 2-7 雪花寒冰菇 / 2-8 禁忌毁灭菇(200 的昂贵版本) /
     * 2-10 寒冰磁力菇(100 的冰版本) / 2-11 冰炬魅惑菇 / 2-12 QQ弹弹大喷菇 /
     * 2-13 冰菇窝瓜(用户称「冰冻倭瓜」) / 2-14 寒光菇 / 2-15 小盆菇；
     * 冰冻坚果从 2-3 **移动**到 3-2。
     *
     * v236 定的「每关恰好一条」在这里有例外：app_level_reward_plant() 只取
 * 第一条（奖励画面），但 app_plant_unlocked() 会遍历**全表**。被本轮
 * 挤掉、且全表只剩这一条的 4 株（火爆阳光菇 / 冰火裂荚射手 / 忧郁投手 /
 * 磁力土豆雷）若直接删行会永久不可得，故保留为同关第二条 —— 它们不会
 * 出现在奖励画面，但通关后照常进卡池。3-2 的寒冰火炬树桩同理。
 * （磁力土豆雷 已于 v292 移往 3-2（Dave3_02），不再保留在 2-8 次卡；
 *  寒冰火炬树桩 实为 冰炬树桩 PlantSnowwood，于 v291 移 6-18、v292 移 5-4。）
     * 而冰冻坚果 / 雪花寒冰菇 / 冰瓜大喷菇 / 红眼菇 / 禁忌毁灭菇都被用户
     * **指定到了别的关卡**（新位置已有第一条），原位置不保留，避免提前解锁。
     *
     * 2-10 特殊：原毁灭菇那条在下面 v89 段（第 202 行附近），本段新增的
     * 寒冰磁力菇排在它前面即成为奖励画面那一条，毁灭菇条目原样不动。
     * 2-11 的冰炬魅惑菇同时是商店第 12 页 Packet 商品，app_plant_unlocked()
     * 的商店优先分支已由 v246 开了关卡奖励的口子（见 app.c）。
     * 2-14 寒光菇原本就是它，保持不变。 */
    {"Level2_1", "PlantGraveMine"},
    /* v291：2-2 奖励改为阳光魅惑菇（价格 175，自带「帮收阳光 + 阳光孢子魅惑」机制）。 */
    {"Level2_2", "PlantHypnoShroomSun"},
    {"Level2_10", "PlantMagnetShroomIce"},
    {"Level2_11", "PlantSpringFumeShroom"},
    {"Level2_11", "PlantHypnoShroomIce"},
    {"Level2_13", "PlantCornpultM"},
    {"Level2_14", "PlantLampShroom"},        /* 灵感菇（由 8-18 移来） */
    {"Level2_3", "PlantPuffShroomCluster"},
    {"Level2_3", "PlantPuffShroom"},
    {"Level2_4", "PlantStressShroom"},
    {"Level2_4", "PlantPuffPot"},           /* v380（用户）：2-4 给 0 元小盆菇 */
    {"Level2_5", "PlantWinterMelonShroom"},
    {"Level2_6", "PlantGargantuarShroom"},
    {"Level2_7", "PlantIceSquash"},         /* 冰菇窝瓜（由 5-13 移来） */
    {"Level2_7", "PlantTabooDoomShroom"},
    /* 第四、五章缩编后的植物奖励，关卡使用稳定 ID。 */
    {"Level3_1", "PlantPeaCat"},
    {"Level3_1", "PlantCatTailTP"},
    {"Level3_3", "PlantCatTailZ"},
    {"Level3_3", "PlantCattailMagic"},
    {"Level3_9", "PlantMelonpultSpike"},
    {"Level3_10", "PlantCactusBlover"},
    {"Level3_10", "PlantSeaNut"},
    {"Level3_11", "PlantSquidGloomShroom"},
    {"Level3_11", "PlantTanglekelpH"},
    {"Level3_12", "PlantPeaWell"},
    {"Level3_12", "PlantSeaStar"},
    {"Level3_14", "PlantCherryPea"},
    {"Level3_14", "PlantSplitPeaCat"},
    {"Level3_15", "PlantDoomTanglekelp"},
    {"Level4_1", "PlantIceSeaShroom"},
    {"Level4_1", "PlantFumeSeaShroom"},
    {"Level4_3", "PlantWallnutHole"},
    {"Level4_3", "PlantCatPumpkin"},
    {"Level4_4", "PlantSnowwood"},
    {"Level4_4", "PlantSnowBlover"},
    {"Level4_10", "PlantPeaPot"},
    {"Level4_10", "PlantPumpkinSun"},
    {"Level4_11", "PlantPlanternTanglekelp"},
    {"Level4_12", "PlantFeverStar"},
    {"Level4_12", "PlantKabbageTail"},
    {"Level4_13", "PlantJalaNut"},
    {"Level4_15", "PlantPlanternSix"},
    {"Level4_15", "PlantWaterPot"},
    {"Level5_1", "PlantCoffeeleaf"},
    {"Level5_12", "PlantJalaTorch"},
    {"Level5_13", "PlantThreePeaterG"},
    {"Level5_2", "PlantCabbageCob"},
    {"Level5_5", "PlantGarlicChomper"},
    {"Level5_5", "PlantGarlicJalapeno"},   /* v329（用户 2026-11-26）：同关追加第二奖励 大蒜辣椒。主奖励仍是首条大蒜大嘴花 */
    {"Level5_6", "PlantNutleaf"},
    {"Level5_7", "PlantPotatoCobCannon"},
    {"Level5_8", "PlantPotSpike"},
    {"Level5_3", "PlantJalaCherryBomb"},    /* 7-3  樱桃辣椒 */
    {"Level5_4", "PlantMedicPot"},          /* 7-4  治愈花盆 */
    {"Level5_10", "PlantTallnutUmbrella"},  /* 7-10 叶子高坚果 */
    {"Level5_11", "PlantPotatoStar"},       /* 7-11 土杨桃 */
    {"Level5_14", "PlantJewelBomb"},        /* 7-14 宝石炸弹 */
    {"Level5_15", "PlantGrowCoffeebean"},          /* 7-15 成长咖啡豆（v380 替换阳光豆） */
    {"Level6_1", "PlantPotGarlic"},
    {"Level6_9", "PlantMariGoldMagnet"},   /* v379：原 7-25 Level6_10 下线，奖励移到 7-24 */
    {"Level6_11", "PlantChomperPot"},
    {"Level6_12", "PlantWallnutSquash"},
    {"Level6_13", "PlantGloomSquash"},
    {"Level6_15", "PlantTabooBean"},
    {"Level6_3", "PlantPumpkinCannon"},
    {"Level6_5", "PlantStarleaf"},
    {"Level6_7", "PlantSquashKing"},
    {"Level6_8", "PlantDoomShroomF"},
    {"Level6_2", "PlantPowShroom"},         /* 7-17 辣椒大炮菇（由 6-19 移来） */
    {"Level6_4", "PlantPrimalNut"},         /* 7-19 原始坚果 */
    {"Level6_6", "PlantPuffPot"},           /* 7-21 小盆菇 */
    {"Level6_14", "PlantPumpkinBig"},       /* 7-29 巨型南瓜壳 */
    {"Level7_1", "PlantPiratePeater"},
    {"Level7_2", "PlantStarPeater"},        /* 8-2  杨桃三线射手 */
    {"Level7_4", "PlantTallnutArmed"},      /* 8-4  装甲高坚果 */
    {"Level7_10", "PlantCherryPea"},
    {"Level7_13", "PlantFeverBlover"},
    {"Level7_14", "PlantNutFlower"},
    {"Level7_15", "PlantNutpult"},
    {"Level7_16", "PlantSquidGloomShroom"},
    {"Level7_17", "PlantStressShroom"},
    {"Level7_18", "PlantBYWZ"},
    {"Level7_19", "PlantCoffeebeanSale"},
    {"Level7_20", "PlantUpgradebean"},
    {"Level7_3", "PlantRichwood"},
    {"Level7_5", "PlantImitaterW"},
    {"Level7_8", "PlantPumpkinPea"},
    {"Level8_1", "PlantPeashooterZ"},
    {"Level8_11", "PlantChomperZ"},
    {"Level8_12", "PlantThreePeaterZ"},
    {"Level8_13", "PlantTorchwoodZ"},
    {"Level8_14", "PlantCaltropZ"},
    {"Level8_15", "PlantHypnoBean"},
    {"Level8_16", "PlantHypnoBlover"},
    {"Level8_17", "PlantCatTailZ"},
    {"Level8_19", "PlantGarlicBird"},
    {"Level8_2", "PlantSunFlowerZ"},
    {"Level8_20", "PlantCoffeeBlover"},
    {"Level8_3", "PlantBungiSquash"},     /* 8-10 蹦极窝瓜（由死条目 Level8_10 移来；荧光木槌退居挑战预置卡组） */
    {"Level8_4", "PlantTorchwoodStar"},     /* 8-11 杨桃树桩（Display 8-11 = Level8_4） */
    {"Level8_5", "PlantMagnetshroomS"},     /* 8-12 杨桃磁力菇（Display 8-12 = Level8_5） */
    {"Level8_6", "PlantGhostbuster"},
    {"Level8_7", "PlantWallnutZ"},
    {"Level8_8", "PlantSunFlagbean"},
    {"Level9_1", "PlantSunFlowerQX"},
    {"Level9_10", "PlantStarRobot"},
    {"Level9_11", "PlantSunShroomCharge"},
    {"Level9_13", "PlantCornpultGene"},
    {"Level9_15", "PlantEnergyBean"},
    {"Level9_17", "PlantMagicBean"},
    {"Level9_18", "PlantMagnetShroomDM"},
    {"Level9_19", "PlantMagnetPumpkin"},
    {"Level9_2", "PlantWallnutQX"},
    {"Level9_20", "PlantEMPlantern"},
    {"Level9_3", "PlantPotQX"},             /* 9-3  全息投影花盆（替换原 阳光中转站 PlantSunTransfer） */
    {"Level9_5", "PlantEMPCherry"},
    {"Level9_6", "PlantCactusQX"},
    {"Level9_7", "PlantPlanternTime"},
    {"Level9_8", "PlantPumpkinRobot"},      /* 9-8  机械防爆南瓜（由 9-12 前移） */
    {"Level9_4", "PlantPotatoMineQX"},       /* 9-4  全息土豆雷（回收 v292 孤儿；罐子窝瓜因此失去获取途径） */


/* ==== v286：第 6 章（迷雾后院 · Dave6_xx）奖励 ====
 * 第 6 章的关卡名是 Dave6_01..Dave6_25（不是 Level6_xx），此前整章没有一条
 * 对得上的登记，所以 25 关全部只发金币。这里按维护者给的清单补齐 6-1..6-15。
 * 请注意章内位次与关卡号的对应关系：6-1..6-5 是 Dave6_21..Dave6_25，
 * 6-6..6-15 是 Dave6_01..Dave6_10（见 app.c::order_prepare 的章节重排）。
 * v288（维护者 2026-11-14）：6-16..6-25 补齐，对应 Dave6_11..Dave6_20。
 * v290（维护者 2026-11-14）：全表去重，同一株植物只在**玩家进度最早**的
 *   那一关发一次。这批冰系植物在前面章节已经发过，按去重口径第六章的
 *   登记被删掉，于是 6-16/6-18/6-20/6-21/6-22 变回只发金币：
 *     寒冰三叶草 4-6 首见 → 删 Dave6_11
 *     寒光菇     2-14 首见 → 删 Dave6_13
 *     雪花寒冰菇 2-7 首见 → 删 Dave6_15
 *     寒冰磁力菇 2-10 首见 → 删 Dave6_16（4-2 的重复也一并删）
 *     冰菇窝瓜   4-13 首见 → 删 Dave6_17
 *   反向的两条：极寒冰瓜投手在第六章 6-25 才是首见（旧位置在第 7 章），
 *   所以保留 Dave6_20、删第 7 章的 Level6_14；寒冰仙人掌按维护者
 *   「从 3-4 移到第六章」的指令落到 6-19，因此删 5-15（Level5_15）。
 *   仍在第六章的：6-17 冰冻坚果、6-19 寒冰仙人掌、6-23 寒冰炸弹、
     *   6-24 治愈路灯花、6-25 极寒冰瓜投手（寒冰炸弹/治愈路灯花全表只此一条）。 */
/* ==== v291（维护者 2026-11-14）：重填第六章空槽 ====
 * 6-16 火焰南瓜壳（由 4-13 静默移来）/ 6-18 寒光菇（2-14 移来）+ 冰炬树桩（4-2 静默移来）/
 * 6-19 辣椒大炮菇（静默解锁，寒冰仙人掌保留为奖励画面卡）/ 6-20 寒冰地刺（7-14 移来）/
 * 6-21 荧光魅惑菇（9-6 移来）/ 6-22 雪花寒冰菇（2-7 移来）。
 * 同时 4-13/4-2/5-5 各自的静默解锁（火焰南瓜壳/冰炬树桩/WallnutABC_A）按用户要求下线，
 * 2-7 改发冰菇窝瓜、2-14 改发灵感菇。各关详见上面行内注释。 */
/* ==== v292（维护者 2026-11-14）：第六章两关收紧 + 4/5/7/8/9 章补空槽 ====
 * 显示编号→关卡名（order_prepare 实算，非简单按名猜）：
 *   8-2=Level7_2 / 8-4=Level7_4 / 8-11=Level8_4 / 8-12=Level8_5；
 *   9-3=Level9_3 / 9-4=Level9_4 / 9-14=Level10_4 / 9-16=Level10_6。
 *   （第九章实跑只有 Level9_1..10 + Level10_1..10，不存在 Level9_11..20，
 *     故 9-14/9-16 落在 Level10_4/10_6；Level7_11/12/9_14/9_16 不在主线显示章，是死条目。）
 * 6-18 冰炬树桩 → 5-4（Level4_4）；6-18 仅留寒光菇。
 * 6-19 辣椒大炮菇 → 7-17（Level6_2）；6-19 仅留寒冰仙人掌。
 * 5-10 移除静默解锁的阳光花盆（PlantSunPot），仅留豌豆花盆（PlantPeaPot）。
 * 2-8 移除次卡磁力土豆雷（PlantMagnetMine），其移往 3-2（Dave3_02，见 app.c）。
 * 4/5/7/8/9 章补空槽：5-2 大海菇 / 5-4 冰炬树桩 / 5-13 火爆坚果 /
 *   7-3 樱桃辣椒 / 7-4 治愈花盆 / 7-10 叶子高坚果 / 7-11 土杨桃 / 7-14 宝石炸弹 /
 *   7-15 阳光豆 / 7-17 辣椒大炮菇 / 7-19 原始坚果 / 7-21 小盆菇 / 7-29 巨型南瓜壳 /
 *   8-2 杨桃三线射手 / 8-4 装甲高坚果 / 8-11 杨桃树桩 / 8-12 杨桃磁力菇 /
 *   9-3 全息投影花盆（替换 阳光中转站）/ 9-4 全息土豆雷（回收 v292 孤儿）/
 *   9-14 魔法石坚果（由 旧 Level10_20 移来）/ 9-16 精灵胆小菇（由 旧 Level10_15 移来）。
 * 注意：当前仍无获取途径（无关卡奖励、不在商店）的植物——需维护者确认是否另行安置：
 *   - PlantSunTransfer（阳光中转站）：v292 被 9-3 全息投影花盆 替换，用户有意下线；
 *   - PlantPanGoldBean（淘金豆）：原在已废弃的 Level7_12（不在主线显示章）；
 *   - PlantSquashVase（罐子窝瓜）：本批被 全息土豆雷 从 9-4 换下；
 *   - PlantDiceBomb（科技骰子炸弹）：本批被 机械防爆南瓜 从 9-8 换下（原 Level9_12 死条目已删）；
 *   - PlantHammerLight（荧光木槌）：从 8-10 换下，但仍在挑战关预置卡组（CH_L084/086/124）可获取，非硬孤儿。 */
    /* Current 14-stage order lives in td_level_order.h.
     * v317（2026-12-12，用户要求）：雪雾段 9 关压到 3 关，
     * Dave6_12/13/15/16/17/18 下线；被删关的奖励按「跟着承接关走」并入保留的三关，
     * 每关 3~4 张（奖励页一页一张，会连翻，用户已确认接受）：
     *   6-12（Dave6_11）：火焰南瓜壳 / 冰坚果 / 辣椒小喷菇 / 冰阳光菇
     *   6-13（Dave6_14）：寒冰仙人掌 / 雪花地刺 / 荧光魅惑菇
     *   6-14（Dave6_20）：极寒冰瓜投手 / 雪花寒冰菇 / 寒冰炸弹 / 治愈路灯花
     * 辣椒小喷菇全表只此一条来源（v316 原本登在 Dave6_12），必须跟着前移，
     * 否则删关后直接绝迹。被删关的旧通关记录由下面 LEGACY 表继续认。 */
    {"Dave6_01", "PlantNutFlower"},
    {"Dave6_02", "PlantSeaShroomMagic"},
    {"Dave6_02", "PlantStarCaltrop"},
    {"Dave6_04", "PlantThreeCornpult"},
    {"Dave6_05", "PlantThreeHybirdPeater"},
    {"Dave6_06", "PlantUmbrellaTorch"},
    {"Dave6_07", "PlantEMPlantern"},
    {"Dave6_08", "PlantJalaJoker"},
    {"Dave6_08", "PlantPotatoMineR"},
    {"Dave6_10", "PlantJalapult"},
    {"Dave6_11", "PlantPumpkinFire"},
    {"Dave6_11", "PlantIcenut"},
    {"Dave6_11", "PlantJalaPuffShroom"},
    {"Dave6_11", "PlantIceSunShroom"},
    {"Dave6_14", "PlantIceCactus"},
    {"Dave6_14", "PlantCaltropSnow"},
    {"Dave6_14", "PlantHypnoShroomLight"},
    {"Dave6_20", "PlantSunPot"},
    {"Dave6_20", "PlantWinterMelonX"},
    {"Dave6_20", "PlantSnowShroom"},
    {"Dave6_20", "PlantIceBomb"},
    {"Dave6_20", "PlantMedicPlantern"},
    {"Dave6_21", "PlantMelonnut"},
    {"Dave6_22", "PlantPumpLantern"},
    {"Dave6_22", "PlantFireSnowPea"},
    {"Dave6_24", "PlantFumeShroomC"},
    {"Dave6_24", "PlantJalaGhost"},

/* ==== v89 原版植物增量开始 ==== */
/* 原版植物按原作解锁关卡发放（Packet .res 的 levelSaveKey）。
 * 本段已冻结：现为手工维护的正式源码，禁止重跑生成器覆盖。
 * v221：原版数据里 unlock_type=="shop" 的那批（神隐菇/冰魅惑菇/南瓜堡垒/
 *   冰火裂荚机枪射手/GatlingPeaZ/三叶仙人掌/爆米花投手/玉米旋转机/
 *   玉米卷重炮手/冰冰凉凉大喷菇/原始钢刺果/魅惑菇丛/红眼毁灭菇 等）
 *   在杂交版里是**金币商店第 9-12 页的 Packet 货架**商品，不是关卡奖励。
 *   共 15 条已从这里摘除，改由商店购买（见 shop_rules.c::shop_buy_packet
 *   与 app.c::app_plant_unlocked）。别照着原始 levelSaveKey 补回来。
 * v236：本段 44 条里 43 条与前面章节/hybrid 奖励重复（同关第二条，永不发放），
 *   已按「每关只留第一条」删除，只剩 Level2_10 的毁灭菇。别照着原表补回来。 */
/* ==== v89 原版植物增量结束 ==== */

/* ==== gen_all_plants 全量增量开始 ==== */
/* 全量植物按原作解锁来源发放（levelSaveKey）。
 * 本段已冻结：现为手工维护的正式源码，禁止重跑生成器覆盖。
 * v236：删掉 75 条与前面重复的死条目，剩 18 条。 */
	{ "Challenge_Level12_3", "PlantThreePeaterU" },
	{ "Challenge_Level13_3", "PlantCatGatlingPea" },
	{ "Challenge_Level15_3", "PlantSpikeChomper" },
	{ "Challenge_Level18_3", "PlantGarCobCannon" },
	{ "Challenge_Level1_3", "PlantQueenSunFlower" },
	/* v380（用户）：VIPNutBowling 隐藏，移出 9-3 奖励表（植物行保留）。 */
	{ "Challenge_Level_Diamond10_6", "PlantCoffeeSheild" },
	{ "Challenge_Level_Diamond12_6", "PlantHypnoShroomGhost" },
	{ "Challenge_Level_Diamond13_6", "PlantIceShroomGene" },
	{ "Challenge_Level_Diamond14_6", "PlantCubeBox" },
	{ "Challenge_Level_Diamond4_6", "PlantSunGodBean" },
	{ "HybridPark_Level1_1", "PlantHypnoPot" },
	{ "HybridPark_Level1_2", "PlantSealeaf" },
	{ "HybridPark_Level1_3", "PlantGarlicWood" },
	{ "Survival_Level_Entertainment1_3", "PlantPresentBox" },
	{ "Survival_Level_Entertainment2_3", "PlantLuckyBlover" },
	{ "Survival_Level_Entertainment5_3", "PlantBowlingEasterEgg" },
	{ "Survival_Level_Entertainment8_3", "PlantPresentBoxGreen" },
/* ==== gen_all_plants 全量增量结束 ==== */

/* ==== v200 原作每章第 9 关的「实验记录纸条」开始 ====
 * 原作 LevelN_9.json 的 Reward 是 Collectable / ChapterNPaper（不是植物卡），
 * 10 张按实验记录编号 021→099 推进剧情，顺序不能乱，见 orig/td_story_notes.h。
 * '@' 前缀让 scene_award.c 走道具页；@PAPERn 专指实验记录，
 * 与 1-14 的 @NOTE1（原版 PVZ 黑纸白字便条）是两套东西，别混。
 * 只在首次通关发放：app_level_reward_plant() 开头就挡掉已通关关卡。 */
	{ "Level1_9",  "@PAPER1" },
	{ "Level2_9",  "@PAPER2" },
	{ "Level3_9",  "@PAPER3" },
	{ "Level4_10", "@PAPER4" },
	{ "Level5_9",  "@PAPER5" },
	{ "Level6_9",  "@PAPER6" },
	{ "Level6_15", "@PAPER7" },
	{ "Level8_11", "@PAPER8" },
	{ "Level9_9",  "@PAPER9" },
	{ "Level10_9", "@PAPER10" },
/* ==== v200 原作每章第 9 关的「实验记录纸条」结束 ==== */
};

/* 已经通过旧关获得的奖励继续认原通关记录。 */
static const PlantUnlockReward PLANT_UNLOCK_LEGACY_REWARDS[] = {
    {"OldMagicRootReward", "PlantMagicRoot"},
    {"OldMagicFumeReward", "PlantFumeShroomMagic"},
    {"Dave6_23", "PlantFireSnowPea"},
    {"Dave6_25", "PlantJalaGhost"},
    {"Dave6_03", "PlantStarCaltrop"},
    {"Dave6_09", "PlantPotatoMineR"},
    {"Dave6_19", "PlantMedicPlantern"},
    /* v317：雪雾段缩编下线 6 关，旧存档在这 6 关拿过的仍继续认。 */
    {"Dave6_12", "PlantIcenut"},
    {"Dave6_12", "PlantJalaPuffShroom"},
    {"Dave6_13", "PlantIceSunShroom"},
    {"Dave6_15", "PlantCaltropSnow"},
    {"Dave6_16", "PlantHypnoShroomLight"},
    {"Dave6_17", "PlantSnowShroom"},
    {"Dave6_18", "PlantIceBomb"},
    {"Dave6_18", "PlantMedicPlantern"},
    {"Level2_12", "PlantSpringFumeShroom"},
    {"Level2_8", "PlantTabooDoomShroom"},
    {"Level3_13", "PlantSeaStar"},
    {"Level3_2", "PlantCatTailTP"},
    {"Level3_4", "PlantCattailMagic"},
    {"Level3_5", "PlantMelonpultSpike"},
    {"Level3_6", "PlantTanglekelpH"},
    {"Level3_7", "PlantSeaNut"},
    {"Level3_8", "PlantSplitPeaCat"},
    {"Level4_14", "PlantWaterPot"},
    {"Level4_5", "PlantCatPumpkin"},
    {"Level4_6", "PlantSnowBlover"},
    {"Level4_7", "PlantPumpkinSun"},
    {"Level4_8", "PlantKabbageTail"},
    {"Level4_2", "PlantFumeSeaShroom"},
    {"Level4_9", "@PAPER4"},
    {"Level7_9", "@PAPER7"},
    {"Level8_9", "@PAPER8"},
};
