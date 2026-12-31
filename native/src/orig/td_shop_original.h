/* 原版 PvZ 戴夫商店 4 页货架。
 *
 * 数据来源（逐条照抄，勿凭记忆改）：
 *   货架布局  PVZ-XPLAT-main/src/Lawn/Widget/StoreScreen.cpp:25  gStoreItemSpots[4][8]
 *   售价     同文件 :865  StoreScreen::GetItemCost
 *   售罄规则 同文件 :190  StoreScreen::IsItemSoldOut
 *              （Fertilizer / BugSpray 各上限 15，TreeFood 上限 10，其余买过即售罄）
 *   卡槽升级 同文件 :895  PACKET_UPGRADE 四档 75 / 500 / 2000 / 8000
 *
 * 与杂交版货架（td_shop_config.h，13 页）互不相干：
 *   原版 4 页排在杂交版 13 页之后，由 scene_shop.c 的 orig_first 分段。
 *
 * 紫卡（升级植物）的定位：本移植版把 9 张紫卡从关卡奖励表里摘出来，
 * 只能在这里用金币购买 —— 见 app.c 的 PLANT_SHOP_ONLY[] 与 app_plant_unlocked()。
 *
 * v236：第 2 页第 5 格的「模仿者」(变身茄子, PlantLmitater, 3000 金币)
 * 就在这 9 张里；没买下就不能带进选卡卡组，判定口是 app_imitater_owned()，
 * 见 app.c / scene_pick.c / battle.c。商品名、售价、存档 key 逐条照抄原作，
 * 不要在别处再开第二个购买入口，否则会出现「付了钱还是锁着」。
 */
#ifndef TD_SHOP_ORIGINAL_H
#define TD_SHOP_ORIGINAL_H

#define SHOP_ORIG_PAGES     4
#define SHOP_ORIG_PER_PAGE  8

/* 商品类别 */
enum {
    SHOP_ORIG_SLOT  = 0,   /* 卡槽升级：沿用现有 7->10 阶梯，不看本表 cost */
    SHOP_ORIG_TOOL  = 1,   /* 工具/消耗品：只记持有数量 */
    SHOP_ORIG_PLANT = 2,   /* 紫卡植物：买断后进卡池 */
    SHOP_ORIG_ZEN   = 3,   /* 禅境花园：花园/工具的持有记录 */
    /* v384（用户）：原版卡槽 —— 选卡界面普通卡槽右侧的独立一条，只收
     * 狭义原版植物；商店最多卖两份（0->1 格->2 格）。 */
    SHOP_ORIG_ORIGSLOT = 4,
    /* v389（用户）：底座卡槽 —— 原版卡槽右侧再一条，只收底座类植物
     * （花盆 / 莲叶 / 盛水陶盆家族，见 plant_sources.c 的 plant_is_base）。
     * 戴夫商店 3000 金币买断一份，开 1 格。 */
    SHOP_ORIG_BASESLOT = 5
};

/* orig_icons.png 的格子下标（6 列 × 3 行，每格 48×48）。
 * 植物类不走这张图集，直接用 plant_cards_original.png 的卡面。 */
enum {
    SHOP_ICON_PACKET_SLOT = 0,
    SHOP_ICON_POOL_CLEANER,
    SHOP_ICON_RAKE,
    SHOP_ICON_ROOF_CLEANER,
    SHOP_ICON_FIRST_AID,
    SHOP_ICON_MARIGOLD,
    SHOP_ICON_GOLD_WATERINGCAN,
    SHOP_ICON_FERTILIZER,
    SHOP_ICON_BUG_SPRAY,
    SHOP_ICON_PHONOGRAPH,
    SHOP_ICON_GARDEN_GLOVE,
    SHOP_ICON_MUSHROOM_GARDEN,
    SHOP_ICON_AQUARIUM_GARDEN,
    SHOP_ICON_WHEELBARROW,
    SHOP_ICON_SNAIL,
    SHOP_ICON_TREE_OF_WISDOM,
    SHOP_ICON_TREE_FOOD,
    SHOP_ICON_COUNT
};

typedef struct {
    int page;              /* 0..3：原版第 1..4 页 */
    int slot;              /* 0..7：货架格 */
    int kind;              /* SHOP_ORIG_* */
    const char *key;       /* 存档唯一 ID（不要改名，会丢存档） */
    const char *name;      /* 中文名，商店里显示 */
    const char *plant;     /* kind==PLANT 时的植物表名，否则 "" */
    int cost;              /* 原版金币价 */
    int max_owned;         /* 可购买次数上限（原版售罄条件） */
    int per_buy;           /* 每次购买增加的数量 */
    int icon;              /* SHOP_ICON_*；kind==PLANT 时填 -1 */
} ShopOrigItem;

static const ShopOrigItem SHOP_ORIG_ITEMS[] = {
    /* --- 第 1 页：卡槽 / 清理器 / 耙子 / 四张紫卡 --- */
    {0,0,SHOP_ORIG_SLOT ,"PacketUpgrade"   ,"卡槽升级"    ,""                  ,  75, 4,1,SHOP_ICON_PACKET_SLOT},
    {0,1,SHOP_ORIG_TOOL ,"PoolCleaner"     ,"池塘清理器"  ,""                  , 100, 1,1,SHOP_ICON_POOL_CLEANER},
    {0,2,SHOP_ORIG_TOOL ,"Rake"            ,"草耙（三个）", ""                  ,  50, 3,3,SHOP_ICON_RAKE},
    {0,3,SHOP_ORIG_TOOL ,"RoofCleaner"     ,"屋顶清理器"  ,""                  , 300, 1,1,SHOP_ICON_ROOF_CLEANER},
    {0,4,SHOP_ORIG_PLANT,"GatlingPea"      ,"机枪豌豆"    ,"PlantGatlingPea"   , 500, 1,1,-1},
    {0,5,SHOP_ORIG_PLANT,"TwinSunflower"   ,"双子向日葵"  ,"PlantTwinSunflower", 500, 1,1,-1},
    {0,6,SHOP_ORIG_PLANT,"GloomShroom"     ,"忧郁菇"      ,"PlantGloomShroom"  , 750, 1,1,-1},
    {0,7,SHOP_ORIG_PLANT,"CatTail"         ,"香蒲"        ,"PlantCatTail"      ,1000, 1,1,-1},
    /* --- 第 2 页：五张紫卡 + 坚果包扎 --- */
    {1,0,SHOP_ORIG_PLANT,"SpikeRock"       ,"地刺王"      ,"PlantSpikeRock"    , 750, 1,1,-1},
    {1,1,SHOP_ORIG_PLANT,"GoldMagnet"      ,"吸金磁"      ,"PlantGoldMagnet"   , 300, 1,1,-1},
    {1,2,SHOP_ORIG_PLANT,"WinterMelon"     ,"冰西瓜"      ,"PlantWinterMelon"  ,1000, 1,1,-1},
    {1,3,SHOP_ORIG_PLANT,"CobCannon"       ,"玉米加农炮"  ,"PlantCobCannon"    ,2000, 1,1,-1},
    {1,4,SHOP_ORIG_PLANT,"Imitater"        ,"模仿者"      ,"PlantLmitater"     ,3000, 1,1,-1},
    {1,5,SHOP_ORIG_TOOL ,"FirstAid"        ,"坚果包扎"    ,""                  , 200, 1,1,SHOP_ICON_FIRST_AID},
    /* v384（用户）：原版卡槽，售价走 app_shop_orig_cost_now 的阶梯（1000/2000）。 */
    {1,6,SHOP_ORIG_ORIGSLOT,"OrigSlot"     ,"原版卡槽"    ,""                  ,1000, 2,1,SHOP_ICON_PACKET_SLOT},
    /* v389（用户）：底座卡槽，3000 金币买断一份（max=1），开 1 格。 */
    {1,7,SHOP_ORIG_BASESLOT,"BaseSlot"     ,"底座卡槽"    ,""                  ,3000, 1,1,SHOP_ICON_PACKET_SLOT},
    /* --- 第 3 页：禅境花园上半 --- */
    {2,0,SHOP_ORIG_ZEN  ,"PottedMarigold1" ,"盆栽金盏花"  ,""                  , 250, 1,1,SHOP_ICON_MARIGOLD},
    {2,1,SHOP_ORIG_ZEN  ,"PottedMarigold2" ,"盆栽金盏花"  ,""                  , 250, 1,1,SHOP_ICON_MARIGOLD},
    {2,2,SHOP_ORIG_ZEN  ,"PottedMarigold3" ,"盆栽金盏花"  ,""                  , 250, 1,1,SHOP_ICON_MARIGOLD},
    {2,3,SHOP_ORIG_ZEN  ,"GoldWateringCan" ,"金水壶"      ,""                  ,1000, 1,1,SHOP_ICON_GOLD_WATERINGCAN},
    {2,4,SHOP_ORIG_ZEN  ,"Fertilizer"      ,"肥料"        ,""                  ,  75,15,5,SHOP_ICON_FERTILIZER},
    {2,5,SHOP_ORIG_ZEN  ,"BugSpray"        ,"杀虫剂"      ,""                  , 100,15,5,SHOP_ICON_BUG_SPRAY},
    {2,6,SHOP_ORIG_ZEN  ,"Phonograph"      ,"留声机"      ,""                  ,1500, 1,1,SHOP_ICON_PHONOGRAPH},
    {2,7,SHOP_ORIG_ZEN  ,"GardeningGlove"  ,"园艺手套"    ,""                  , 100, 1,1,SHOP_ICON_GARDEN_GLOVE},
    /* --- 第 4 页：禅境花园下半 --- */
    {3,0,SHOP_ORIG_ZEN  ,"MushroomGarden"  ,"蘑菇园"      ,""                  ,3000, 1,1,SHOP_ICON_MUSHROOM_GARDEN},
    {3,1,SHOP_ORIG_ZEN  ,"AquariumGarden"  ,"水族园"      ,""                  ,3000, 1,1,SHOP_ICON_AQUARIUM_GARDEN},
    {3,2,SHOP_ORIG_ZEN  ,"WheelBarrow"     ,"手推车"      ,""                  ,  20, 1,1,SHOP_ICON_WHEELBARROW},
    {3,3,SHOP_ORIG_ZEN  ,"StinkySnail"     ,"蜗牛"        ,""                  , 300, 1,1,SHOP_ICON_SNAIL},
    {3,4,SHOP_ORIG_ZEN  ,"TreeOfWisdom"    ,"智慧树"      ,""                  ,1000, 1,1,SHOP_ICON_TREE_OF_WISDOM},
    {3,5,SHOP_ORIG_ZEN  ,"TreeFood"        ,"树食"        ,""                  , 250,10,1,SHOP_ICON_TREE_FOOD},
};

#define SHOP_ORIG_COUNT ((int)(sizeof(SHOP_ORIG_ITEMS)/sizeof(SHOP_ORIG_ITEMS[0])))

/* 归档数组长度（app.h 的 shop_orig_owned[] 用它；留 8 条余量给后续加货）。 */
#define SHOP_ORIG_SLOTS (SHOP_ORIG_COUNT + 8)

#endif
