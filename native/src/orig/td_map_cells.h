/* td_map_cells.h —— 地图格位表（tools/gen_map_cells.py 从 pck 生成，勿手改）
 * v133：全量还原原作 cellConfig 的 pos + gridType，按 lv->map 短名精确查表。
 * v161：网格上限提到 27x15，Big 的 11 列 / SuperBig 的 27 列不再被裁掉。
 * PLANTGRIDTYPE 1/2=可种地面、3=水面、4=空中、10=瓦片硬地；
 * 只有空中层(4)的格子 = 弹坑/瓦砾，地面植物一律不可种。
 * layers 位值与 battle_map.h 的 MAP_LAYER_* 一致；pos 为 1-based 闭区间。 */
#ifndef TD_MAP_CELLS_H
#define TD_MAP_CELLS_H

/* 未被任何矩形覆盖的格子默认层位（普通草地）。 */
#define TD_MAP_CELL_DEFAULT_LAYERS 5

typedef struct {
    short x0, y0, x1, y1;   /* 1-based 闭区间 */
    unsigned char layers;   /* MAP_LAYER_* 的或 */
} TDMapCellRect;

typedef struct {
    const char *map;        /* lv->map 短名（含大小写变体别名） */
    short rows;             /* 原作 lineUse 行数 */
    unsigned short line_use;/* 可用行位掩码（1-based 行） */
    short first, count;     /* TD_MAP_CELL_RECTS 下标区间 */
} TDMapCellDef;

static const TDMapCellRect TD_MAP_CELL_RECTS[] = {
    /* Asset/Config/Map/Backyard/Config/BackyardMapBackyard.tres */
    { 1, 1, 9, 6, 5 },
    { 1, 3, 9, 4, 6 },
    /* Asset/Config/Map/Backyard/Config/BackyardMapBackyardFull.tres */
    { 1, 1, 9, 6, 6 },
    /* Asset/Config/Map/Backyard/Config/BackyardMapBackyardNight.tres */
    { 1, 1, 9, 6, 5 },
    { 1, 3, 9, 4, 6 },
    /* Asset/Config/Map/Backyard/Config/BackyardMapBackyardNightFull.tres */
    { 1, 1, 9, 6, 6 },
    /* Asset/Config/Map/Chess/ChessMapChess.tres */
    { 1, 1, 9, 5, 5 },
    { 2, 1, 2, 5, 5 },
    { 4, 1, 4, 5, 5 },
    { 6, 1, 6, 5, 5 },
    { 8, 1, 8, 5, 5 },
    { 1, 2, 9, 2, 5 },
    { 1, 4, 9, 4, 5 },
    { 2, 2, 2, 2, 5 },
    { 4, 2, 4, 2, 5 },
    { 6, 2, 6, 2, 5 },
    { 8, 2, 8, 2, 5 },
    { 2, 4, 2, 4, 5 },
    { 4, 4, 4, 4, 5 },
    { 6, 4, 6, 4, 5 },
    { 8, 4, 8, 4, 5 },
    /* Asset/Config/Map/CreekLawn/Config/CreekLawnMapCreekLawnDay.tres */
    { 1, 1, 9, 5, 5 },
    { 1, 1, 9, 1, 6 },
    { 1, 5, 9, 5, 6 },
    /* Asset/Config/Map/CreekLawn/Config/CreekLawnMapCreekLawnNight.tres */
    { 1, 1, 9, 5, 5 },
    { 1, 1, 9, 1, 6 },
    { 1, 5, 9, 5, 6 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawn.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnAfternoon.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnBig.tres */
    { 1, 1, 11, 7, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnCold.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnColdBig.tres */
    { 1, 1, 11, 7, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnEmpty.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnEmptyBig.tres */
    { 1, 1, 11, 7, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnNight.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnNightBig.tres */
    { 1, 1, 11, 7, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnNightCold.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnNightColdBig.tres */
    { 1, 1, 11, 7, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnNightDeep.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnNightEmpty.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnNightEmptyBig.tres */
    { 1, 1, 11, 7, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnNightThreePart.tres */
    { 1, 1, 3, 5, 12 },
    { 4, 1, 6, 5, 6 },
    { 7, 1, 9, 5, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnSuperBig.tres */
    { 1, 1, 27, 15, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnSuperBigNight.tres */
    { 1, 1, 27, 15, 5 },
    /* Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnThreePart.tres */
    { 1, 1, 3, 5, 12 },
    { 4, 1, 6, 5, 6 },
    { 7, 1, 9, 5, 5 },
    /* Asset/Config/Map/Heaven/HeavenMapHeaven.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Laboratory/Config/LaboratoryMapLaboratory.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Laboratory/Config/LaboratoryMapLaboratoryAlert.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/Laboratory/Config/LaboratoryMapLaboratoryAlertRuins.tres */
    { 1, 1, 9, 5, 5 },
    { 6, 1, 9, 1, 4 },
    { 2, 2, 3, 2, 4 },
    { 1, 4, 3, 5, 4 },
    { 6, 5, 6, 5, 4 },
    { 9, 5, 9, 5, 4 },
    /* Asset/Config/Map/Laboratory/Config/LaboratoryMapLaboratoryRuins.tres */
    { 1, 1, 9, 5, 5 },
    { 6, 1, 9, 1, 4 },
    { 2, 2, 3, 2, 4 },
    { 1, 4, 3, 5, 4 },
    { 6, 5, 6, 5, 4 },
    { 9, 5, 9, 5, 4 },
    /* Asset/Config/Map/MagicGarden/Config/MagicGardenMapMagicGardenDay.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/MagicGarden/Config/MagicGardenMapMagicGardenNight.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/MagicPool/Config/MagicPoolMapMagicPoolDay.tres */
    { 1, 1, 9, 5, 6 },
    /* Asset/Config/Map/MagicPool/Config/MagicPoolMapMagicPoolNight.tres */
    { 1, 1, 9, 5, 6 },
    /* Asset/Config/Map/OutsideBackyard/Config/OutsideFrontlawnMapOutsideBackyard.tres */
    { 1, 1, 9, 1, 6 },
    { 1, 2, 9, 3, 12 },
    { 1, 4, 9, 5, 6 },
    /* Asset/Config/Map/OutsideBackyard/Config/OutsideFrontlawnMapOutsideBackyardNight.tres */
    { 1, 1, 9, 1, 6 },
    { 1, 2, 9, 3, 12 },
    { 1, 4, 9, 5, 6 },
    /* Asset/Config/Map/OutsideFrontlawn/Config/OutsideFrontlawnMapOutsideFrontlawn.tres */
    { 1, 1, 9, 5, 12 },
    /* Asset/Config/Map/OutsideFrontlawn/Config/OutsideFrontlawnMapOutsideFrontlawnNight.tres */
    { 1, 1, 9, 5, 12 },
    /* Asset/Config/Map/Roof/Config/FrontlawnMapRoof.tres */
    { 1, 1, 1, 5, 12 },
    { 2, 1, 2, 5, 12 },
    { 3, 1, 3, 5, 12 },
    { 4, 1, 4, 5, 12 },
    { 5, 1, 5, 5, 12 },
    { 6, 1, 9, 5, 12 },
    /* Asset/Config/Map/Roof/Config/FrontlawnMapRoofNight.tres */
    { 1, 1, 1, 5, 12 },
    { 2, 1, 2, 5, 12 },
    { 3, 1, 3, 5, 12 },
    { 4, 1, 4, 5, 12 },
    { 5, 1, 5, 5, 12 },
    { 6, 1, 9, 5, 12 },
    /* Asset/Config/Map/TreasureIslandBackyard/Config/TreasureIslandBackyardMapTreasureIslandBackyard.tres */
    { 1, 1, 9, 3, 5 },
    { 1, 4, 9, 5, 6 },
    /* Asset/Config/Map/TreasureIslandBackyard/Config/TreasureIslandBackyardMapTreasureIslandBackyardNight.tres */
    { 1, 1, 9, 3, 5 },
    { 1, 4, 9, 5, 6 },
    /* Asset/Config/Map/TreasureIslandFrontLawn/Config/TreasureIslandFrontlawnMapTreasureIslandFrontLawn.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/TreasureIslandFrontLawn/Config/TreasureIslandFrontlawnMapTreasureIslandFrontlawnNight.tres */
    { 1, 1, 9, 5, 5 },
    /* Asset/Config/Map/UndeadVillage/Config/UndeadVillageMapUndeadVillageBroken.tres */
    { 1, 1, 9, 5, 5 },
    { 2, 1, 2, 1, 4 },
    { 3, 2, 3, 2, 4 },
    { 6, 2, 7, 3, 4 },
    { 2, 4, 3, 5, 4 },
    /* Asset/Config/Map/UndeadVillage/Config/UndeadVillageMapUndeadVillageEmpty.tres */
    { 1, 1, 9, 2, 5 },
    { 1, 3, 9, 3, 12 },
    { 1, 4, 9, 5, 5 },
    /* Asset/Config/Map/UndeadVillage/Config/UndeadVillageMapUndeadVillageHalfLawn.tres */
    { 1, 1, 5, 5, 5 },
    { 6, 1, 9, 5, 5 },
    { 1, 3, 5, 3, 12 },
    /* Asset/Config/Map/UndeadVillage/Config/UndeadVillageMapUndeadVillageLawn.tres */
    { 1, 1, 9, 2, 5 },
    { 1, 3, 9, 3, 12 },
    { 1, 4, 9, 5, 5 },
    /* Asset/Config/Map/Valley/Config/ValleyMapValleyDay.tres */
    { 1, 1, 9, 6, 5 },
    { 1, 3, 9, 4, 6 },
    { 1, 6, 9, 6, 5 },
    /* Asset/Config/Map/Valley/Config/ValleyMapValleyNight.tres */
    { 1, 1, 9, 6, 5 },
    { 1, 3, 9, 4, 6 },
    { 1, 6, 9, 6, 5 },
    /* Asset/Config/Map/Vampire/VampireMapVampire.tres */
    { 1, 1, 9, 5, 5 },
    { 2, 1, 2, 5, 5 },
    { 4, 1, 4, 5, 5 },
    { 6, 1, 6, 5, 5 },
    { 8, 1, 8, 5, 5 },
    { 1, 2, 9, 2, 5 },
    { 1, 4, 9, 4, 5 },
    { 2, 2, 2, 2, 5 },
    { 4, 2, 4, 2, 5 },
    { 6, 2, 6, 2, 5 },
    { 8, 2, 8, 2, 5 },
    { 2, 4, 2, 4, 5 },
    { 4, 4, 4, 4, 5 },
    { 6, 4, 6, 4, 5 },
    { 8, 4, 8, 4, 5 },
};

static const TDMapCellDef TD_MAP_CELLS[] = {
    { "Backyard", 6, 0x003F, 0, 2 },
    { "BackyardFull", 6, 0x003F, 2, 1 },
    { "BackyardNight", 6, 0x003F, 3, 2 },
    { "BackyardNightFull", 6, 0x003F, 5, 1 },
    { "Chess", 5, 0x001F, 6, 15 },
    { "CreekLawnDay", 5, 0x001F, 21, 3 },
    { "CreekLawnNight", 5, 0x001F, 24, 3 },
    { "Frontlawn", 5, 0x001F, 27, 1 },
    { "FrontlawnAfternoon", 5, 0x001F, 28, 1 },
    { "FrontlawnBig", 7, 0x007F, 29, 1 },
    { "FrontlawnCold", 5, 0x001F, 30, 1 },
    { "FrontlawnColdBig", 7, 0x007F, 31, 1 },
    { "FrontlawnEmpty", 5, 0x001F, 32, 1 },
    { "FrontlawnEmptyBig", 7, 0x007F, 33, 1 },
    { "FrontlawnNight", 5, 0x001F, 34, 1 },
    { "FrontlawnNightBig", 7, 0x007F, 35, 1 },
    { "FrontlawnNightCold", 5, 0x001F, 36, 1 },
    { "FrontlawnNightColdBig", 7, 0x007F, 37, 1 },
    { "FrontlawnNightDeep", 5, 0x001F, 38, 1 },
    { "FrontlawnNightEmpty", 5, 0x001F, 39, 1 },
    { "FrontlawnNightEmptyBig", 7, 0x007F, 40, 1 },
    { "FrontlawnNightThreePart", 5, 0x001F, 41, 3 },
    { "FrontlawnSuperBig", 15, 0x7FFF, 44, 1 },
    { "FrontlawnSuperBigNight", 15, 0x7FFF, 45, 1 },
    { "FrontlawnThreePart", 5, 0x001F, 46, 3 },
    { "Heaven", 5, 0x001F, 49, 1 },
    { "Laboratory", 5, 0x001F, 50, 1 },
    { "LaboratoryAlert", 5, 0x001F, 51, 1 },
    { "LaboratoryAlertRuins", 5, 0x001F, 52, 6 },
    { "LaboratoryRuins", 5, 0x001F, 58, 6 },
    { "MagicGarden", 5, 0x001F, 64, 1 },
    { "MagicGardenDay", 5, 0x001F, 64, 1 },
    { "MagicGardenNight", 5, 0x001F, 65, 1 },
    { "MagicPool", 5, 0x001F, 66, 1 },
    { "MagicPoolDay", 5, 0x001F, 66, 1 },
    { "MagicPoolNight", 5, 0x001F, 67, 1 },
    { "OutsideBackyard", 5, 0x001F, 68, 3 },
    { "OutsideBackyardNight", 5, 0x001F, 71, 3 },
    { "OutsideFrontlawn", 5, 0x001F, 74, 1 },
    { "OutsideFrontlawnNight", 5, 0x001F, 75, 1 },
    { "Roof", 5, 0x001F, 76, 6 },
    { "RoofNight", 5, 0x001F, 82, 6 },
    { "TreasureIslandBackyard", 5, 0x001F, 88, 2 },
    { "TreasureIslandBackyardNight", 5, 0x001F, 90, 2 },
    { "TreasureIslandFrontLawn", 5, 0x001F, 92, 1 },
    { "TreasureIslandFrontLawnNight", 5, 0x001F, 93, 1 },
    { "TreasureIslandFrontlawnNight", 5, 0x001F, 93, 1 },
    { "UndeadVillageBroken", 5, 0x001F, 94, 5 },
    { "UndeadVillageEmpty", 5, 0x001F, 99, 3 },
    { "UndeadVillageHalfLawn", 5, 0x001F, 102, 3 },
    { "UndeadVillageLawn", 5, 0x001F, 105, 3 },
    { "ValleyDay", 6, 0x003F, 108, 3 },
    { "ValleyNight", 6, 0x003F, 111, 3 },
    { "Vampire", 5, 0x001F, 114, 15 },
};

#define TD_MAP_CELL_COUNT ((int)(sizeof(TD_MAP_CELLS) / sizeof(TD_MAP_CELLS[0])))
#define TD_MAP_CELL_RECT_COUNT ((int)(sizeof(TD_MAP_CELL_RECTS) / sizeof(TD_MAP_CELL_RECTS[0])))
#endif /* TD_MAP_CELLS_H */
