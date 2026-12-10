/* battle_map.c —— 地图模块实现
 *
 * 设计要点（对照 battle_map.h 的职责说明）：
 *   1. 地图行为只由本文件 + 一张 MapDef 表决定，渲染/玩法各模块不 parse 关卡名；
 *   2. 分类用「最具体前缀优先」的关键字匹配，能兜住原作的各种地图名变体
 *      （如 FrontlawnNightDeep / FrontlawnThreePart / TreasureIslandBackyard）；
 *   3. 水池机制已接入：水池行由 MapDef.pool_rows 统一定义，渲染与种植限制都来
 *      查 battle_map_pool_rows() / battle_map_row_is_water()；屋顶斜坡等后续接入。
 */
#include <string.h>
#include "battle_map.h"
#include "battle_internal.h"   /* ROWS */
#include "orig/td_map_cells.h"  /* v133：pck 全量 cellConfig（按 lv->map 精确查表） */

/* ---- MapDef 总表：索引即 MapKind，新增地图只改这里（加一行 + 一条分类规则）---- */
static const MapDef MAP_DEFS[MAP_COUNT] = {
    [MAP_DAVE_HIGHLAND_DAY]   = { MAP_DAVE_HIGHLAND_DAY, "戴夫后院·白天", S_BG_DAY, 0, 0, 0, 5, 0 },
    [MAP_DAVE_HIGHLAND_NIGHT] = { MAP_DAVE_HIGHLAND_NIGHT, "戴夫后院·夜晚", S_BG_NIGHT, 0, 0, 0, 5, 0 },
    [MAP_DAVE_HIGHLAND_SNOW]  = { MAP_DAVE_HIGHLAND_SNOW, "戴夫后院·雪夜", S_BG_NIGHT, 0, 0, 0, 5, 0 },
    [MAP_FRONTLAWN]           = { MAP_FRONTLAWN,           "前院·白天",     S_BG_DAY,     0, 0, 0, 5, 0 },
    [MAP_FRONTLAWN_EMPTY]     = { MAP_FRONTLAWN_EMPTY,     "前院·白天裸地", S_BG,        1, 0, 0, 5, 0 },
    [MAP_FRONTLAWN_NIGHT]     = { MAP_FRONTLAWN_NIGHT,     "前院·夜间",     S_BG_NIGHT,   0, 0, 0, 5, 0 },
    [MAP_BACKYARD]            = { MAP_BACKYARD,            "后院·白天",     S_BG_BACKYARD,           0, 1, 0, 5, 0x0C },
    [MAP_BACKYARD_NIGHT]      = { MAP_BACKYARD_NIGHT,      "后院·夜间",     S_BG_BACKYARD_NIGHT,     0, 1, 0, 5, 0x0C },
    [MAP_BACKYARD_FULL]       = { MAP_BACKYARD_FULL,       "后院·白天满水", S_BG_BACKYARD_FULL,      0, 1, 0, 5, 0x1F },
    [MAP_BACKYARD_NIGHT_FULL] = { MAP_BACKYARD_NIGHT_FULL, "后院·夜间满水", S_BG_BACKYARD_NIGHT_FULL, 0, 1, 0, 5, 0x1F },
    [MAP_ROOF]                = { MAP_ROOF,               "屋顶·白天",     S_BG_ROOF,               0, 0, 1, 5, 0 },
    [MAP_ROOF_NIGHT]          = { MAP_ROOF_NIGHT,         "屋顶·夜间",     S_BG_ROOF_NIGHT,         0, 0, 1, 5, 0 },
    [MAP_TREASURE_FRONTLAWN]        = { MAP_TREASURE_FRONTLAWN,        "宝藏岛·前院·白天", S_BG_TREASURE_FL,       0, 0, 0, 5, 0 },
    [MAP_TREASURE_FRONTLAWN_NIGHT]  = { MAP_TREASURE_FRONTLAWN_NIGHT,  "宝藏岛·前院·夜间", S_BG_TREASURE_FL_NIGHT, 0, 0, 0, 5, 0 },
    [MAP_TREASURE_BACKYARD]         = { MAP_TREASURE_BACKYARD,         "宝藏岛·后院·白天", S_BG_TREASURE_BY,       0, 1, 0, 5, 0x18 },
    [MAP_TREASURE_BACKYARD_NIGHT]   = { MAP_TREASURE_BACKYARD_NIGHT,   "宝藏岛·后院·夜间", S_BG_TREASURE_BY_NIGHT, 0, 1, 0, 5, 0x18 },
    [MAP_UNDEAD_LAWN]          = { MAP_UNDEAD_LAWN,          "亡灵村·满草", S_BG_UNDEAD_LAWN,     0, 0, 0, 5, 0 },
    [MAP_UNDEAD_HALFLAWN]      = { MAP_UNDEAD_HALFLAWN,      "亡灵村·半草", S_BG_UNDEAD_HALFLAWN, 0, 0, 0, 5, 0 },
    [MAP_UNDEAD_EMPTY]         = { MAP_UNDEAD_EMPTY,         "亡灵村·裸地", S_BG_UNDEAD_EMPTY,    0, 0, 0, 5, 0 },
    [MAP_UNDEAD_BROKEN]        = { MAP_UNDEAD_BROKEN,        "亡灵村·废墟", S_BG_UNDEAD_BROKEN,   0, 0, 0, 5, 0 },
    [MAP_THREEPART]           = { MAP_THREEPART,           "前院·三段式",     S_BG_THREEPART,          0, 0, 0, 5, 0 },
    [MAP_THREEPART_NIGHT]     = { MAP_THREEPART_NIGHT,     "前院·三段式·夜", S_BG_THREEPART_NIGHT,    0, 0, 0, 5, 0 },
    [MAP_LABORATORY]          = { MAP_LABORATORY,          "实验室",         S_BG_LAB,                0, 0, 0, 5, 0 },
    [MAP_LABORATORY_ALERT]    = { MAP_LABORATORY_ALERT,    "实验室·警戒",     S_BG_LAB_ALERT,          0, 0, 0, 5, 0 },
    [MAP_LABORATORY_RUINS]    = { MAP_LABORATORY_RUINS,    "实验室·废墟",     S_BG_LAB_RUINS,          0, 0, 0, 5, 0 },
    [MAP_LABORATORY_ALERT_RUINS] = { MAP_LABORATORY_ALERT_RUINS, "实验室·警戒废墟", S_BG_LAB_ALERT_RUINS, 0, 0, 0, 5, 0 },
    [MAP_MAGIC_GARDEN]        = { MAP_MAGIC_GARDEN,        "魔法花园·白天",   S_BG_MAGIC_GARDEN,       0, 0, 0, 5, 0 },
    [MAP_MAGIC_GARDEN_NIGHT]  = { MAP_MAGIC_GARDEN_NIGHT,  "魔法花园·夜间",   S_BG_MAGIC_GARDEN_NIGHT, 0, 0, 0, 5, 0 },
    [MAP_MAGIC_POOL]          = { MAP_MAGIC_POOL,          "魔法池·白天",     S_BG_MAGIC_POOL,         0, 1, 0, 5, 0x1F },
    [MAP_MAGIC_POOL_NIGHT]    = { MAP_MAGIC_POOL_NIGHT,    "魔法池·夜间",     S_BG_MAGIC_POOL_NIGHT,   0, 1, 0, 5, 0x1F },
    /* v129 挑战关特殊地图；v131 逆向 Cold 4 张，v132 再补 8 张专属背景
     * （棋盘/吸血鬼/天堂/大草坪/场外/夜间裸地），均由 tools/extract_map_backgrounds.py
     * 从 pck 的 .s3tc.ctex 解码，不再复用最接近的通用图。 */
    [MAP_CHESS]               = { MAP_CHESS,               "棋盘",            S_BG_CHESS,              0, 0, 0, 5, 0 },
    [MAP_VAMPIRE]             = { MAP_VAMPIRE,             "吸血鬼城堡",      S_BG_VAMPIRE,            0, 0, 0, 5, 0 },
    [MAP_HEAVEN]              = { MAP_HEAVEN,              "天堂",            S_BG_HEAVEN,     0, 0, 0, 5, 0 },
    [MAP_FRONTLAWN_COLD]      = { MAP_FRONTLAWN_COLD,      "前院·冰",         S_BG_FRONTLAWN_COLD,              0, 0, 0, 5, 0 },
    [MAP_FRONTLAWN_NIGHT_COLD]= { MAP_FRONTLAWN_NIGHT_COLD,"前院·霜夜",       S_BG_FRONTLAWN_NIGHT_COLD,            0, 0, 0, 5, 0 },
    [MAP_FRONTLAWN_BIG]       = { MAP_FRONTLAWN_BIG,       "前院·大草坪",     S_BG_FRONTLAWN_BIG,              0, 0, 0, 7, 0 },
    [MAP_FRONTLAWN_NIGHT_BIG] = { MAP_FRONTLAWN_NIGHT_BIG, "前院·大草坪·夜",  S_BG_FRONTLAWN_NIGHT_BIG,            0, 0, 0, 7, 0 },
    [MAP_FRONTLAWN_COLD_BIG]  = { MAP_FRONTLAWN_COLD_BIG,  "前院·冰·大草坪",  S_BG_FRONTLAWN_COLD_BIG,              0, 0, 0, 7, 0 },
    [MAP_FRONTLAWN_NIGHT_COLD_BIG]= { MAP_FRONTLAWN_NIGHT_COLD_BIG,"前院·霜夜·大草坪",S_BG_FRONTLAWN_NIGHT_COLD_BIG, 0, 0, 0, 7, 0 },
    /* v198：夜间裸地不再叠 sod。原版 NightEmpty 场景里**一个草皮 Sprite 都没有**
     * （TowerDefenseMapFrontlawnNightEmpty.tscn 只有 FrontlawnNight 背景、
     * 粒子、Stripe、FrontlawnFloor、FrontlawnDoor；对照白天 Empty 场景里的
     * FrontlawnSod1Row/3Row/5Row 三个节点 + .cs 里的 Row1/3/5Create 逻辑），
     * 它的背景本身就是一张暗色泥地 FrontlawnNightEmpty.jpg。
     * 旧值 1 会把白天那张亮绿 sod5 铺满 5 行（2-11~2-15 的 lineMask 都是 0x1F），
     * 于是夜图中间出现一大块白天草坪 —— 用户 2026-11-10 反馈的正是这个。 */
    [MAP_FRONTLAWN_NIGHT_EMPTY]= { MAP_FRONTLAWN_NIGHT_EMPTY,"前院·夜间裸地",  S_BG_FRONTLAWN_NIGHT_EMPTY,            0, 0, 0, 5, 0 },
    [MAP_OUTSIDE_FRONTLAWN]   = { MAP_OUTSIDE_FRONTLAWN,   "场外前院",        S_BG_OUTSIDE_FRONTLAWN,              0, 0, 0, 5, 0 },
    [MAP_OUTSIDE_FRONTLAWN_NIGHT] = { MAP_OUTSIDE_FRONTLAWN_NIGHT, "场外前院·夜", S_BG_OUTSIDE_FRONTLAWN_NIGHT,       0, 0, 0, 5, 0 },
    /* v161：27x15 超大草坪。背景贴图未单独烘焙，先复用同系大草坪贴图
     * （网格/玩法已按 .tres 还原，背景美术属另一项工作）。 */
    [MAP_FRONTLAWN_SUPER_BIG]       = { MAP_FRONTLAWN_SUPER_BIG,       "前院·超大草坪",     S_BG_FRONTLAWN_BIG,       0, 0, 0, 15, 0 },
    [MAP_FRONTLAWN_SUPER_BIG_NIGHT] = { MAP_FRONTLAWN_SUPER_BIG_NIGHT, "前院·超大草坪·夜",  S_BG_FRONTLAWN_NIGHT_BIG, 0, 0, 0, 15, 0 },
};

/* 把关卡 lv->map 字符串归类成 MapKind。
 * 规则：越具体的地图名前缀越先判断（宝藏岛含 Backyard/FrontLawn，必须先于
 * 后院/前院分支；夜间/裸地的细分放在各自大类里）。未知或空串回退到前院白天。 */
/* v132：MapChange 事件设置的运行时地图（最长 63 字节）。 */
static char s_runtime_map[64];

void battle_map_set_runtime_map(const char *map_name) {
    if (!map_name || !*map_name) { s_runtime_map[0] = 0; return; }
    size_t n = strlen(map_name);
    if (n > sizeof(s_runtime_map) - 1) n = sizeof(s_runtime_map) - 1;
    memcpy(s_runtime_map, map_name, n);
    s_runtime_map[n] = 0;
}

void battle_map_clear_runtime_map(void) { s_runtime_map[0] = 0; }

static MapKind classify_map(const TowerDefenseLevelConfig *lv) {
    const char *map = s_runtime_map[0] ? s_runtime_map : (lv ? lv->map : NULL);
    if (!map || !*map) return MAP_FRONTLAWN;   /* 无 Map 字段（如 Ch9/10）默认前院 */

    if (!strcmp(map, "DaveHighlandDay")) return MAP_DAVE_HIGHLAND_DAY;
    if (!strcmp(map, "DaveHighlandNight")) return MAP_DAVE_HIGHLAND_NIGHT;
    if (!strcmp(map, "DaveHighlandSnow")) return MAP_DAVE_HIGHLAND_SNOW;

    /* v129：特殊地图优先判定（名字独立，不与 Frontlawn* 混淆）。 */
    if (strstr(map, "Chess"))   return MAP_CHESS;
    if (strstr(map, "Vampire")) return MAP_VAMPIRE;
    if (strstr(map, "Heaven"))  return MAP_HEAVEN;
    /* v161：SuperBig 名字里也含 "Big"，必须先于下面普通 Big 分支判定，
     * 否则 27x15 会被当成 7 行大草坪。 */
    if (strstr(map, "SuperBig"))
        return strstr(map, "Night") ? MAP_FRONTLAWN_SUPER_BIG_NIGHT : MAP_FRONTLAWN_SUPER_BIG;
    if (strstr(map, "OutsideFrontlawn"))
        return strstr(map, "Night") ? MAP_OUTSIDE_FRONTLAWN_NIGHT : MAP_OUTSIDE_FRONTLAWN;

    if (strstr(map, "TreasureIsland")) {       /* 宝藏岛：含 Backyard/FrontLawn，须最先判 */
        if (strstr(map, "Backyard"))
            return strstr(map, "Night") ? MAP_TREASURE_BACKYARD_NIGHT : MAP_TREASURE_BACKYARD;
        return strstr(map, "Night") ? MAP_TREASURE_FRONTLAWN_NIGHT : MAP_TREASURE_FRONTLAWN;
    }
    if (strstr(map, "Backyard")) {             /* 后院（含水池）：含 Full/Night 细分 */
        if (strstr(map, "Night"))
            return strstr(map, "Full") ? MAP_BACKYARD_NIGHT_FULL : MAP_BACKYARD_NIGHT;
        return strstr(map, "Full") ? MAP_BACKYARD_FULL : MAP_BACKYARD;
    }
    if (strstr(map, "Roof")) {                 /* 屋顶（斜坡） */
        return strstr(map, "Night") ? MAP_ROOF_NIGHT : MAP_ROOF;
    }
    if (strstr(map, "UndeadVillage")) {        /* 亡灵村 */
        if (strstr(map, "Broken"))   return MAP_UNDEAD_BROKEN;
        if (strstr(map, "Empty"))    return MAP_UNDEAD_EMPTY;
        if (strstr(map, "HalfLawn")) return MAP_UNDEAD_HALFLAWN;
        return MAP_UNDEAD_LAWN;
    }
    if (strstr(map, "Laboratory")) {           /* 现代·实验室（Ch9）：Alert/Ruins 细分 */
        int alert = strstr(map, "Alert") != NULL;
        int ruins = strstr(map, "Ruins") != NULL;
        if (alert && ruins) return MAP_LABORATORY_ALERT_RUINS;
        if (alert) return MAP_LABORATORY_ALERT;
        if (ruins) return MAP_LABORATORY_RUINS;
        return MAP_LABORATORY;
    }
    if (strstr(map, "MagicPool")) {            /* 魔法池：整片水面（Ch10） */
        return strstr(map, "Night") ? MAP_MAGIC_POOL_NIGHT : MAP_MAGIC_POOL;
    }
    if (strstr(map, "MagicGarden")) {          /* 魔法花园（Ch10） */
        return strstr(map, "Night") ? MAP_MAGIC_GARDEN_NIGHT : MAP_MAGIC_GARDEN;
    }
    if (strstr(map, "ThreePart")) {            /* 前院三段式（Ch5/Ch6） */
        return strstr(map, "Night") ? MAP_THREEPART_NIGHT : MAP_THREEPART;
    }
    /* 以下为前院系列：Big(11x7) / Cold / Empty / Night
     * 按 .tres 的组合细分，避免霜夜、大草坪一律回退成普通白天前院。
     * v161：列数已由 MAP_GEOM.cols 按 .tres gridNum 还原（Big=11），
     * 不再需要「COLS=9 故只画 7 行」的裁剪说明。 */
    int big   = strstr(map, "Big")   != NULL;
    int cold  = strstr(map, "Cold")  != NULL;
    int night = strstr(map, "Night") != NULL;
    int empty = strstr(map, "Empty") != NULL;
    if (big)
        return cold ? (night ? MAP_FRONTLAWN_NIGHT_COLD_BIG : MAP_FRONTLAWN_COLD_BIG)
                    : (night ? MAP_FRONTLAWN_NIGHT_BIG  : MAP_FRONTLAWN_BIG);
    if (cold)  return night ? MAP_FRONTLAWN_NIGHT_COLD : MAP_FRONTLAWN_COLD;
    if (empty) return night ? MAP_FRONTLAWN_NIGHT_EMPTY : MAP_FRONTLAWN_EMPTY;
    if (night) return MAP_FRONTLAWN_NIGHT;
    return MAP_FRONTLAWN;                      /* Afternoon / 普通 Frontlawn */
}

const MapDef *battle_map_def_for(const TowerDefenseLevelConfig *lv) {
    return &MAP_DEFS[classify_map(lv)];
}

int battle_map_dave_highland(const TowerDefenseLevelConfig *lv) {
    MapKind k = battle_map_def_for(lv)->kind;
    return k == MAP_DAVE_HIGHLAND_DAY ? 1 : k == MAP_DAVE_HIGHLAND_NIGHT ? 2 : k == MAP_DAVE_HIGHLAND_SNOW ? 3 : 0;
}

int battle_map_is_highland_cell(const TowerDefenseLevelConfig *lv, int row, int col) {
    return battle_map_dave_highland(lv) && row >= 0 && row < 3 && col >= 4 && col < 9;
}

int battle_map_background_sprite(const TowerDefenseLevelConfig *lv) {
    return battle_map_def_for(lv)->bg_sprite;
}

int battle_map_uses_sod(const TowerDefenseLevelConfig *lv) {
    return battle_map_def_for(lv)->uses_sod;
}

int battle_map_supported(const TowerDefenseLevelConfig *lv) {
    /* Phase A：所有主线地图都能在通用草坪上载入可玩；地图专属机制（水池/屋顶）
     * 暂未接线，但背景美术已按地图区分。空关卡同样按默认前院处理。 */
    (void)lv;
    return 1;
}

/* ---- 水池机制（Phase B 接入）----
 * 水池行是「地图行为」的一部分，集中由本模块定义与查询；渲染层、种植限制、
 * 僵尸泳道都调用下面两个函数，不在各自代码里硬编码行号或 parse 关卡名。 */

int battle_map_pool_rows(const TowerDefenseLevelConfig *lv) {
    return battle_map_def_for(lv)->pool_rows;
}

/* MAP_GEOM：每类地图的几何参数（行数 + 网格起点 X/Y + 单格宽高）。草地格式随关卡变化：
 * .tres 原值：前院/宝藏岛/亡灵村 5 行 80x98@75；后院 6 行 78x85@60；屋顶 5 行 80x82@70。
 * 下方 ⚠ 各条是按实际背景贴图 + 用户实测偏移逐张校正后的值，与 .tres 不同属正常。
 * 数值取自真实 .tres（Backyard: gridNum(9,6) pos(260,60) size(78,85)；
 * Frontlawn/Treasure/Undead: pos(260,75) 默认 size(80,98)；Roof: pos(260,70) size(80,82)）。
 * ⚠ 2026-11-06：实际背景贴图 bg_backyard(.night).png 的草坪格与 .tres 的 (260,60,78,85)
 *   对不上。按用户实测偏移反解：左上第一格比草坪顶点高 18px、右下第九行第六格高 29px
 *   且偏左 7px（贴图在格子右侧）。故竖直 grid_y 60→78、cell_h 85→87.2（5 行多出 11px
 *   均摊 2.2/行），水平 cell_w 78→78.875（8 列多出 7px 均摊 0.875/列），grid_x 260 不变。
 *   BACKYARD / BACKYARD_NIGHT 改用实测值；FULL（满水，无草坪格可对）暂保持 .tres 原值。
 * ⚠ 2026-11-06：屋顶 bg_roof(.night).png 同样对不上 .tres 的 (260,70,80,82)。用户实测
 *   种植格整体偏上（格子在贴图上方）：左上第一格上偏 45、第 9 列第 5 行上偏 33、
 *   第 6 列第 5 行上偏 43、第 1 行第 5 列上偏 41，且左右不偏移。屋顶是弧形瓦面，
 *   逐点偏差不一致，矩形网格无法完全拟合；按用户结论取整体下移 37，
 *   即 grid_y 70→107，grid_x 260 / cell_w 80 / cell_h 82 全部保持不变。
 *   ROOF / ROOF_NIGHT 同底图，一起改。
 * ⚠ 2026-11-06：第一章前院（bg_frontlawn*.png，白天/裸地/夜间共用同一套几何）用户实测：
 *   第 2 行第 1 格向右上偏 (12,7)、第 4 行第 9 格向左上偏 (17,21)（括号按 x,y 顺序）。
 *   按两端线性反解：竖直 r=1 需 +7、r=3 需 +21 → cell_h +7（98→105），grid_y 75 不变；
 *   水平 c=0 需 -12（格子偏右）、c=8 需 +17（格子偏左）→ grid_x 260→248、
 *   cell_w 80→83.625（8 列共需 +29，均摊 3.625/列）。
 *   为此新增按地图设定的 grid_dx（相对默认 260 的 X 偏移），GRID_X 由常量改为运行时变量，
 *   在 battle_start 里随 CELL_W/CELL_H/GRID_Y 一起赋值（须早于 MOWER_WORLD_X / CAM_X）。
 *   FRONTLAWN / FRONTLAWN_EMPTY / FRONTLAWN_NIGHT 三者一起改。
 * ⚠ 2026-11-06 复盘微调（用户看复核图后定稿）：确认「左上角起点没问题」，但每格整体
 *   偏高、格宽也略宽。起点保持 248/75 不变；格宽收 2px（83.625→81.625，原候选区间
 *   收 1~2px 即 82.625~81.625，用户选定收 2）；格高共减 4px（105→101：先减 3，
 *   看复核图后再减 1）；grid_dx -12 不变。
 * ⚠ 2026-11-06：第 7 章宝藏岛（4 个 kind，bg_treasure_*.png，bg_dx=-205）用户实测：
 *   第 1 行第 1 格向上偏 2、第 5 行第 9 格向左上偏 (9,9)。
 *   反解：grid_y 75→77、cell_h 98→99.75（r=4 比 r=0 多 7，均摊 1.75/行）、
 *   cell_w 80→81.125（c=8 比 c=0 多 9，均摊 1.125/列）；grid_x 不变（列 0 不偏）。
 *   TREASURE_FRONTLAWN / _NIGHT / _BACKYARD / _BACKYARD_NIGHT 一起改。
 * ⚠ 2026-11-06：第 8 章亡灵村（4 个 MAP_UNDEAD_*，bg_dx=0）用户要求整体平移：
 *   格子向左 6、向下 8 → grid_dx=-6（grid_x 260→254）、grid_y 75→83；
 *   未给两端差异，按纯平移处理，cell_w 80 / cell_h 98 均不变。
 * ⚠ 2026-11-06：第 9 章实验室（4 个 MAP_LABORATORY_*）用户实测（括号按 x,y）：
 *   (r4,c0) 偏右 14 / 偏上 12、(r0,c0) 偏下 2 / 偏右 14、(c4,r1) 偏右 7 / 偏上 10。
 *   水平三点线性自洽：grid_x 260→246、cell_w 80→81.75（8 列共 +14，均摊 1.75/列）；
 *   竖直按首尾两点：grid_y 75→73、cell_h 98→101.5（4 行共 +14，均摊 3.5/行）。
 *   ⚠ 中点 (r1) 实测需下移 10，线性模型只给 1.5，约 8 单位残差（疑为「第二行」行号
 *   或贴图透视所致）；首尾与水平均已精确对齐，待实测决定是否折中。
 * ⚠ 2026-11-06：第 10 章魔法花园（MAP_MAGIC_GARDEN / _NIGHT）用户实测：
 *   (r4,c8) 格子偏右 19 / 偏下 8、(r0,c0) 格子偏上 7 / 偏左 3（格子比贴图）。
 *   反解：grid_x 260→263（+3）、cell_w 83→80.25（8 列共 -22，均摊 -2.75/列）；
 *   grid_y 80→87（+7）、cell_h 100→96.25（4 行共 -15，均摊 -3.75/行）。
 *   MAP_MAGIC_POOL（魔法池）是另一套几何，未动。
 * 其余地图（后院 FULL 变体、三段式、魔法池等）沿用各自条目，不受影响。 */
static const MapGeom MAP_GEOM[MAP_COUNT] = {
    /* 按原图草地范围初步对齐，需实机校准。 */
    /* v282：戴夫后院三张共用一套平地网格。维护者实测：
     *   (4,8) 左移 24px、(5,9) 左上 (29,2)、(5,1) 上移 2、(1,1) 不动。
     * 反解（屏幕 → world ÷ 0.9067）：列宽 85 → 81.1（每列 -3.9），
     * 行高 100 → 99.45（每行 -0.55），起点 248/70 不变。
     * 高台那 3×5 是另一套网格，见 battle_geometry.h 的 DAVE_HIGHLAND_*。 */
    [MAP_DAVE_HIGHLAND_DAY]   = { 5, 70, 81.1f, 99.45f, 0, -12 },
    [MAP_DAVE_HIGHLAND_NIGHT] = { 5, 70, 81.1f, 99.45f, 0, -12 },
    [MAP_DAVE_HIGHLAND_SNOW]  = { 5, 70, 81.1f, 99.45f, 0, -12 },
    /* v129/v161：Big 用 .tres 的 gridBeginPos(240,60) / gridSize(69,76)、
     * gridNum(11,7)；第 7 个字段 cols=11 还原右侧 2 列。
     * SuperBig 用 .tres 的 gridBeginPos(244,76) / gridSize(69,74)、
     * gridNum(27,15)，grid_dx = 244-260 = -16。
     * 其余特殊地图沿用前院实测几何；未写 cols 的条目自动为 0 = 默认 9。
     * 指定初始化与顺序无关。 */
    [MAP_FRONTLAWN_BIG]       = { 7, 60, 69, 76, 0, -20, 11 },
    [MAP_FRONTLAWN_NIGHT_BIG] = { 7, 60, 69, 76, 0, -20, 11 },
    [MAP_FRONTLAWN_COLD_BIG]  = { 7, 60, 69, 76, 0, -20, 11 },
    [MAP_FRONTLAWN_NIGHT_COLD_BIG] = { 7, 60, 69, 76, 0, -20, 11 },
    [MAP_FRONTLAWN_SUPER_BIG]       = { 15, 76, 69, 74, 0, -16, 27 },
    [MAP_FRONTLAWN_SUPER_BIG_NIGHT] = { 15, 76, 69, 74, 0, -16, 27 },
    [MAP_CHESS]               = { 5, 75, 81.625f, 101, 0, -12 },
    [MAP_VAMPIRE]             = { 5, 75, 81.625f, 101, 0, -12 },
    [MAP_HEAVEN]              = { 5, 75, 81.625f, 101, 0, -12 },
    [MAP_FRONTLAWN_COLD]      = { 5, 75, 81.625f, 101, 0, -12 },
    [MAP_FRONTLAWN_NIGHT_COLD]= { 5, 75, 81.625f, 101, 0, -12 },
    [MAP_FRONTLAWN_NIGHT_EMPTY]= { 5, 75, 81.625f, 101, 0, -12 },
    [MAP_OUTSIDE_FRONTLAWN]   = { 5, 75, 81.625f, 101, 0, -12 },
    [MAP_OUTSIDE_FRONTLAWN_NIGHT] = { 5, 75, 81.625f, 101, 0, -12 },
    [MAP_FRONTLAWN]           = { 5, 75, 81.625f, 101.0f, 0, -12.0f },
    [MAP_FRONTLAWN_EMPTY]     = { 5, 75, 81.625f, 101.0f, 0, -12.0f },
    [MAP_FRONTLAWN_NIGHT]     = { 5, 75, 81.625f, 101.0f, 0, -12.0f },
    [MAP_BACKYARD]            = { 6, 78.0f, 78.875f, 87.2f },
    [MAP_BACKYARD_NIGHT]      = { 6, 78.0f, 78.875f, 87.2f },
    [MAP_BACKYARD_FULL]       = { 6, 60.0f + 25.0f / WORLD_SCALE, 78, 85 },
    [MAP_BACKYARD_NIGHT_FULL] = { 6, 60.0f + 25.0f / WORLD_SCALE, 78, 85 },
    [MAP_ROOF]                = { 5, 107, 80, 82 },
    [MAP_ROOF_NIGHT]          = { 5, 107, 80, 82 },
    [MAP_TREASURE_FRONTLAWN]        = { 5, 77.0f, 81.125f, 99.75f, -205.0f },
    [MAP_TREASURE_FRONTLAWN_NIGHT]  = { 5, 77.0f, 81.125f, 99.75f, -205.0f },
    [MAP_TREASURE_BACKYARD]         = { 5, 77.0f, 81.125f, 99.75f, -205.0f },
    [MAP_TREASURE_BACKYARD_NIGHT]   = { 5, 77.0f, 81.125f, 99.75f, -205.0f },
    [MAP_UNDEAD_LAWN]          = { 5, 83, 80, 98, 0, -6.0f },
    [MAP_UNDEAD_HALFLAWN]      = { 5, 83, 80, 98, 0, -6.0f },
    [MAP_UNDEAD_EMPTY]         = { 5, 83, 80, 98, 0, -6.0f },
    [MAP_UNDEAD_BROKEN]        = { 5, 83, 80, 98, 0, -6.0f },
    [MAP_THREEPART]                = { 5, 75, 80, 98 },
    [MAP_THREEPART_NIGHT]          = { 5, 75, 80, 98 },
    [MAP_LABORATORY]               = { 5, 73, 81.75f, 101.5f, 0, -14.0f },
    [MAP_LABORATORY_ALERT]         = { 5, 73, 81.75f, 101.5f, 0, -14.0f },
    [MAP_LABORATORY_RUINS]         = { 5, 73, 81.75f, 101.5f, 0, -14.0f },
    [MAP_LABORATORY_ALERT_RUINS]   = { 5, 73, 81.75f, 101.5f, 0, -14.0f },
    [MAP_MAGIC_GARDEN]             = { 5, 87, 80.25f, 96.25f, 0, 3.0f },
    [MAP_MAGIC_GARDEN_NIGHT]       = { 5, 87, 80.25f, 96.25f, 0, 3.0f },
    [MAP_MAGIC_POOL]               = { 5, 80, 78, 100 },
    [MAP_MAGIC_POOL_NIGHT]         = { 5, 80, 78, 100 },};

float battle_map_bg_offset_x(const TowerDefenseLevelConfig *lv) {
    return MAP_GEOM[battle_map_def_for(lv)->kind].bg_dx;
}

/* ---- 选卡开场镜头右移（见 battle_map.h 注释）----
 * 背景贴图的世界起点就是 bg_dx 本身（draw_background 里画在 W2SX(bg_dx)，
 * 普通地图 bg_dx=0 → 贴图左缘在 world 0；宝藏岛 bg_dx=-205）。
 * 贴图 1 像素 = 1 world 单位（绘制时乘 WORLD_SCALE 换算到屏幕），
 * 所以素材右线 = bg_dx + 贴图宽，普通地图 1400、宝藏岛 -205+1600=1395。
 * ⚠ 别把 GRID_X 加进去：贴图不是从网格起点开始铺的，加了会多摇一整段。 */
static float battle_map_bg_right_edge(const TowerDefenseLevelConfig *lv) {
    int highland = battle_map_dave_highland(lv);
    if (highland) return battle_map_bg_offset_x(lv) + (highland == 3 ? 1779.31f : 1792.97f);
    Sprite *bg = spr(battle_map_background_sprite(lv));
    float w = (bg && bg->tex) ? (float)bg->w : 1400.0f;
    return battle_map_bg_offset_x(lv) + w;
}

float battle_map_entry_camera_offset(const TowerDefenseLevelConfig *lv) {
    /* CAM_X 是「屏幕左缘对应的 world x」（见 W2SX 宏），
     * 屏幕宽（world）= SCREEN_W / WORLD_SCALE。
     * 默认机位公式与 battle_start 一致：把网格中心摆到屏幕中央。 */
    float view_w = (float)SCREEN_W / WORLD_SCALE;
    float cam_default = battle_map_grid_x(lv) + (float)COLS * battle_map_cell_w(lv) * 0.5f - view_w * 0.5f;
    /* 素材右线贴屏幕右缘：CAM_X = 右线 - 屏幕宽。 */
    float cam_full = battle_map_bg_right_edge(lv) - view_w;
    float off = cam_full - cam_default;
    return off > 0.0f ? off : 0.0f;
}

float battle_map_entry_preview_anchor(const TowerDefenseLevelConfig *lv) {
    /* 预览僵尸最右站位：素材右线内侧 120（镜头摇到底时正好落在画面右侧），
     * 其余按列往左排。素材意外偏窄时退回旧锚点（网格右线 + 60）。 */
    float a = battle_map_bg_right_edge(lv) - 120.0f;
    float old = battle_map_grid_x(lv) + (float)COLS * battle_map_cell_w(lv) + 60.0f;
    return a > old ? a : old;
}

int battle_map_row_count(const TowerDefenseLevelConfig *lv) {
    return MAP_GEOM[battle_map_def_for(lv)->kind].rows;
}

int battle_map_col_count(const TowerDefenseLevelConfig *lv) {
    /* v161：0 = 未单独配置，按普通地图 .tres gridNum.x = 9。
     * classify_map 已考虑 MapChange 的运行时地图，故切图后列数也会跟着变。 */
    int c = MAP_GEOM[battle_map_def_for(lv)->kind].cols;
    return c > 0 ? c : DEFAULT_COLS;
}

float battle_map_grid_x(const TowerDefenseLevelConfig *lv) {
    return 260.0f + MAP_GEOM[battle_map_def_for(lv)->kind].grid_dx;
}

float battle_map_grid_y(const TowerDefenseLevelConfig *lv) {
    return MAP_GEOM[battle_map_def_for(lv)->kind].grid_y;
}

float battle_map_cell_w(const TowerDefenseLevelConfig *lv) {
    return MAP_GEOM[battle_map_def_for(lv)->kind].cell_w;
}

float battle_map_cell_h(const TowerDefenseLevelConfig *lv) {
    return MAP_GEOM[battle_map_def_for(lv)->kind].cell_h;
}

MowerType battle_map_mower_type(const TowerDefenseLevelConfig *lv, int row) {
    const MapDef *d = battle_map_def_for(lv);
    if (row < 0 || row >= battle_map_row_count(lv)) return MOWER_NONE; /* 越界：无推车 */
    /* v277：屋顶行有自己的推车型态（屋顶清洁车）。是否真的生成由 battle.c 按
     * 商店「屋顶清理器」购买状态决定 —— 没买就没有车，僵尸走到最左即失败。 */
    if (d->is_roof) return MOWER_ROOF;
    /* 推车停在最左侧（第 0 列），所以「它站在水上还是地上」看第 0 列那格。
     * 不能按整行判断：三段式地图只有中段是水，整行会被误判成水池。 */
    return battle_map_cell_is_water(lv, row, 0) ? MOWER_POOL : MOWER_LAND;
}

int battle_map_row_is_water(const TowerDefenseLevelConfig *lv, int row) {
    /* 保留这个「整行只要有水就算水行」的粗略判定给需要的调用方；
     * 但种植与渲染都应以 battle_map_cell_is_water(lv,row,col) 为准。 */
    if (row < 0 || row >= battle_map_row_count(lv)) return 0;
    for (int c = 0; c < COLS; c++)
        if (battle_map_cell_is_water(lv, row, c)) return 1;
    return 0;
}


int battle_map_is_roof(const TowerDefenseLevelConfig *lv) {
    return battle_map_def_for(lv)->is_roof;
}

/* 屋顶斜坡逐列向下偏移（world 单位，正 = 屏幕上向下）。
 *
 * 原作依据 RoofMapRoof.tres（TowerDefenseMapConfig.cellConfig）：
 *   列1(1-based) groundHeightCurve = -100 → -80
 *   列2 -80→-60，列3 -60→-40，列4 -40→-20，列5 -20→0，列6..9 无曲线=平坦0
 * 即每列抬高 20、格中心高度 -90+20c，col>=5 平坦。Godot 负 y = 屏幕上移，
 * 换成「向下偏移」= -(曲线值) = 90 - 20c（下限 0）。
 * 实测 bg_roof.png(1400x600) 屋顶上沿：col0≈196px → col5≈85px 后平坦，
 * 左低右高，与曲线一致。 */
float battle_map_ground_dy_col(const TowerDefenseLevelConfig *lv, int col) {
    const MapDef *d = battle_map_def_for(lv);
    if (!d->is_roof) return 0.0f;
    if (col < 0) col = 0;
    float dy = 90.0f - 20.0f * (float)col;
    return dy > 0.0f ? dy : 0.0f;
}
/* ---- 格子层位表：照抄原作每张地图 .tres 的 cellConfig ----
 * 字段含义见 battle_map.h 的 MAP_LAYER_* 说明。pos 是 1-based 闭区间
 * Vector4i(x0, y0, x1, y1)，与 .tres 完全一致，便于逐条对照核验。
 * 匹配按表顺序进行，**后写的覆盖先写的**（与原作 cellConfig 数组语义一致）。
 * 只登记「偏离默认 GROUND|AIR」的矩形：纯草皮/纯裸土/纯硬地都是可种地面，
 * 层位与默认相同，写进表里也不会改变结果，故省略以免噪音。
 */
typedef struct {
    MapKind kind;
    int x0, y0, x1, y1;   /* 1-based 闭区间（原作 cellConfig.pos） */
    unsigned layers;      /* 该矩形内格子的层位（MAP_LAYER_*） */
} MapCellRect;

static const MapCellRect MAP_CELLS[] = {
    /* v129：场外前院整片 gridType=[10,4]（瓦片硬地），要先放花盆才能种。
     * Chess / Vampire 的 ElementFlags 只是格子视觉标记，不改 gridType，
     * 所以不在这里限制种植（原作 CanPacketPlant 只看 gridType）。 */
    { MAP_OUTSIDE_FRONTLAWN,       1, 1, 9, 5, MAP_LAYER_BRICK | MAP_LAYER_AIR },
    { MAP_OUTSIDE_FRONTLAWN_NIGHT, 1, 1, 9, 5, MAP_LAYER_BRICK | MAP_LAYER_AIR },
    /* 后院：水池 = 第 3~4 行（6 行制，对应 .tres pos=(1,3,9,4) gridType=[3,4]） */
    { MAP_BACKYARD,            1, 3, 9, 4, MAP_LAYER_WATER | MAP_LAYER_AIR },
    { MAP_BACKYARD_NIGHT,      1, 3, 9, 4, MAP_LAYER_WATER | MAP_LAYER_AIR },
    /* 后院满水 / 魔法池：整片上水（pos=(1,1,9,6) / (1,1,9,5)） */
    { MAP_BACKYARD_FULL,       1, 1, 9, 6, MAP_LAYER_WATER | MAP_LAYER_AIR },
    { MAP_BACKYARD_NIGHT_FULL, 1, 1, 9, 6, MAP_LAYER_WATER | MAP_LAYER_AIR },
    { MAP_MAGIC_POOL,          1, 1, 9, 5, MAP_LAYER_WATER | MAP_LAYER_AIR },
    { MAP_MAGIC_POOL_NIGHT,    1, 1, 9, 5, MAP_LAYER_WATER | MAP_LAYER_AIR },
    /* 宝藏岛后院：水池 = 底部 2 行（pos=(1,4,9,5)） */
    { MAP_TREASURE_BACKYARD,       1, 4, 9, 5, MAP_LAYER_WATER | MAP_LAYER_AIR },
    { MAP_TREASURE_BACKYARD_NIGHT, 1, 4, 9, 5, MAP_LAYER_WATER | MAP_LAYER_AIR },
    /* 三段式：中段 3 列是水（pos=(4,1,6,5) gridType=[3,4]）；
     * 左段 3 列是瓦屋顶（pos=(1,1,3,5) gridType=[10,4]）= BRICK，
     * 与屋顶关同规则，要先放花盆才能种普通植物；右段 3 列无 gridType = 默认草地。 */
    { MAP_THREEPART,           4, 1, 6, 5, MAP_LAYER_WATER | MAP_LAYER_AIR },
    { MAP_THREEPART_NIGHT,     4, 1, 6, 5, MAP_LAYER_WATER | MAP_LAYER_AIR },
    { MAP_THREEPART,           1, 1, 3, 5, MAP_LAYER_BRICK | MAP_LAYER_AIR },
    { MAP_THREEPART_NIGHT,     1, 1, 3, 5, MAP_LAYER_BRICK | MAP_LAYER_AIR },
    /* 实验室废墟 / 亡灵村废墟：这些格子 gridType=[4]（只剩空中层）
     * = 弹坑/瓦砾，地面植物不可种。逐个照抄 .tres 的 pos。 */
    { MAP_LABORATORY_RUINS,          6, 1, 9, 1, MAP_LAYER_AIR },
    { MAP_LABORATORY_RUINS,          2, 2, 3, 2, MAP_LAYER_AIR },
    { MAP_LABORATORY_RUINS,          1, 4, 3, 5, MAP_LAYER_AIR },
    { MAP_LABORATORY_RUINS,          6, 5, 6, 5, MAP_LAYER_AIR },
    { MAP_LABORATORY_RUINS,          9, 5, 9, 5, MAP_LAYER_AIR },
    { MAP_LABORATORY_ALERT_RUINS,    6, 1, 9, 1, MAP_LAYER_AIR },
    { MAP_LABORATORY_ALERT_RUINS,    2, 2, 3, 2, MAP_LAYER_AIR },
    { MAP_LABORATORY_ALERT_RUINS,    1, 4, 3, 5, MAP_LAYER_AIR },
    { MAP_LABORATORY_ALERT_RUINS,    6, 5, 6, 5, MAP_LAYER_AIR },
    { MAP_LABORATORY_ALERT_RUINS,    9, 5, 9, 5, MAP_LAYER_AIR },
    { MAP_UNDEAD_BROKEN,             2, 1, 2, 1, MAP_LAYER_AIR },
    { MAP_UNDEAD_BROKEN,             3, 2, 3, 2, MAP_LAYER_AIR },
    { MAP_UNDEAD_BROKEN,             6, 2, 7, 3, MAP_LAYER_AIR },
    { MAP_UNDEAD_BROKEN,             2, 4, 3, 5, MAP_LAYER_AIR },
};

/* ---- v133：pck 全量格位表（优先于手写 MapKind 表）--------------------
 * tools/gen_map_cells.py 把 51 张地图的 cellConfig 原样编成 TD_MAP_CELLS。
 * 手写 MAP_CELLS 只覆盖 9 类且按 MapKind 分类，无法区分「同一类里的不同地图」
 * （例如亡灵村 4 张的瓦片行各不相同、场外后院被误归成普通后院）。
 * 命中这张表就直接返回，未命中才回退手写表，保证旧行为不回归。
 * rect 顺序即 .tres 的 cellConfig 顺序：后写覆盖先写。 */
static int map_cells_from_pck(const char *map, int row, int col, int *out) {
    if (!map || !*map) return 0;
    int x = col + 1, y = row + 1;
    for (int i = 0; i < TD_MAP_CELL_COUNT; i++) {
        const TDMapCellDef *d = &TD_MAP_CELLS[i];
        if (strcmp(d->map, map)) continue;
        /* 原作 lineUse 没开的行 = 没这一行，层位给 0（完全不可种）。
         * 移植侧 MAP_GEOM 偶尔比 .tres 多一行（如宝藏岛后院），
         * 否则那一行会被当成默认草地，白白多出 9 个可种格。 */
        if (y > d->rows) { *out = 0; return 1; }
        unsigned layers = TD_MAP_CELL_DEFAULT_LAYERS;
        for (int k = 0; k < d->count; k++) {
            const TDMapCellRect *r = &TD_MAP_CELL_RECTS[d->first + k];
            if (x >= r->x0 && x <= r->x1 && y >= r->y0 && y <= r->y1)
                layers = r->layers;
        }
        *out = (int)layers;
        return 1;
    }
    return 0;
}

int battle_map_cell_layers(const TowerDefenseLevelConfig *lv, int row, int col) {
    if (row < 0 || row >= battle_map_row_count(lv)) return 0;
    /* v161：按地图自己的 gridNum.x 判列，不能拿全局 g.cols —— MapChange
     * 事件可能把地图换成不同尺寸的 .tres。 */
    if (col < 0 || col >= battle_map_col_count(lv)) return 0;
    /* MapChange 波次事件会覆盖运行时地图，格位必须跟着一起切。 */
    const char *map = s_runtime_map[0] ? s_runtime_map : (lv ? lv->map : NULL);
    int exact;
    if (map_cells_from_pck(map, row, col, &exact)) return exact;
    MapKind kind = battle_map_def_for(lv)->kind;
    /* 默认：草地 + 空中。屋顶类地图的格子是「瓦片 + 空中」（.tres gridType=[10,4]），
     * 不能直接种，必须先放花盆。 */
    unsigned layers = (battle_map_def_for(lv)->is_roof ? MAP_LAYER_BRICK
                                                       : MAP_LAYER_GROUND)
                      | MAP_LAYER_AIR;
    int x = col + 1, y = row + 1;                          /* 表里是 1-based */
    for (unsigned i = 0; i < sizeof(MAP_CELLS) / sizeof(MAP_CELLS[0]); i++) {
        const MapCellRect *r = &MAP_CELLS[i];
        if (r->kind != kind) continue;
        if (x >= r->x0 && x <= r->x1 && y >= r->y0 && y <= r->y1)
            layers = r->layers;                               /* 后写覆盖先写 */
    }
    return (int)layers;
}

int battle_map_cell_is_water(const TowerDefenseLevelConfig *lv, int row, int col) {
    return (battle_map_cell_layers(lv, row, col) & MAP_LAYER_WATER) != 0;
}

int battle_map_cell_plant_locked(const TowerDefenseLevelConfig *lv, int row, int col) {
    MapKind map = battle_map_def_for(lv)->kind;
    if (map < MAP_TREASURE_FRONTLAWN || map > MAP_TREASURE_BACKYARD_NIGHT) return 0;
    return (row == 0 && col >= 0 && col < 3) || (row == 4 && col >= 3 && col <= 4);
}

int battle_map_cell_is_blocked(const TowerDefenseLevelConfig *lv, int row, int col) {
    unsigned layers = (unsigned)battle_map_cell_layers(lv, row, col);
    return !(layers & (MAP_LAYER_GROUND | MAP_LAYER_WATER | MAP_LAYER_BRICK));
}

int battle_map_cell_needs_pot(const TowerDefenseLevelConfig *lv, int row, int col) {
    return (battle_map_cell_layers(lv, row, col) & MAP_LAYER_BRICK) != 0;
}

unsigned battle_map_cell_condition(const TowerDefenseLevelConfig *lv, int row, int col) {
    unsigned layers = (unsigned)battle_map_cell_layers(lv, row, col);
    if (layers & MAP_LAYER_WATER) return MAP_COND_NONE | MAP_COND_WATER;
    if (layers & MAP_LAYER_BRICK) return MAP_COND_NONE | MAP_COND_ROOF;
    if (layers & MAP_LAYER_GROUND) return MAP_COND_NONE | MAP_COND_GRASS;
    return 0;   /* 只剩空中层：废墟坑/弹坑，只能种漂浮植物 */
}


/* ---- v129：特殊地图规则（数值来自 Asset/Config/Map/Rules/*.tres）----
 * Chess.tres   : 11 种跳跃系僵尸 timeScaleMultiplier = 2.0
 * Vampire.tres : attackDpsLifestealRatio = 1.0；ZombieVampire hp x1.5 / 体型 x1.2；
 *                VampireMapVampire.tres 还有 isNight=true / useSunFall=false
 * Heaven.tres  : preventsSleep=true；金卡 cooldownMultiplier=0.5
 * 这些规则原作由 TowerDefenseMapRuleConfig 在运行时挂到角色/卡上，
 * 这里收敛成按 MapKind 查表，避免各模块各自 parse 关卡名。 */
static const char *const CHESS_FAST_ZOMBIES[] = {
    "ZombiePolevaulter", "ZombiePolestriker", "ZombiePogo", "ZombieChess",
    "ZombieChessHypnoShroomGhost", "ZombiePogoDancer", "ZombiePogoJackson",
    "ZombiePogoball", "ZombieRaker", "ZombieRakerWallnut", "ZombieKangaroo"
};

int battle_map_is_night(const TowerDefenseLevelConfig *lv) {
    MapKind k = battle_map_def_for(lv)->kind;
    /* The final wave of 3-10 changes the runtime map to day. The level's
     * original Night name must not override that transition. */
    if (k == MAP_DAVE_HIGHLAND_DAY) return 0;
    /* VampireMapVampire.tres 的 isNight=true，但地图名不含 Night，
     * 必须靠 MapDef 补上；夜间系细分也在这里显式列出。 */
    if (k == MAP_VAMPIRE || k == MAP_DAVE_HIGHLAND_NIGHT || k == MAP_DAVE_HIGHLAND_SNOW) return 1;
    if (k == MAP_FRONTLAWN_NIGHT_COLD || k == MAP_FRONTLAWN_NIGHT_BIG ||
        k == MAP_FRONTLAWN_NIGHT_EMPTY || k == MAP_OUTSIDE_FRONTLAWN_NIGHT) return 1;
    /* 其余地图沿用关卡名里的 Night：主线昼夜行为与 v127 完全一致，
     * 避免把实验室警戒 / 宝藏岛等地图误判成夜间。 */
    const char *map = lv ? lv->map : 0;
    return map && strstr(map, "Night") != 0;
}

int battle_map_sun_fall(const TowerDefenseLevelConfig *lv) {
    return !battle_map_is_night(lv); /* Night maps have no falling sky sun. */
}

int battle_map_prevents_sleep(const TowerDefenseLevelConfig *lv) {
    return battle_map_def_for(lv)->kind == MAP_HEAVEN;
}

float battle_map_cd_multiplier(const TowerDefenseLevelConfig *lv, int packet_is_gold) {
    /* Heaven 的 packetRules 只有一条 PacketRule_gold（packetType=GOLD=1），
     * 白卡与其它类型不受影响；此前按整张地图 x0.5 是过宽的口径。 */
    if (packet_is_gold && battle_map_def_for(lv)->kind == MAP_HEAVEN) return 0.5f;
    return 1.0f;
}

int battle_map_ignores_cost_growth(const TowerDefenseLevelConfig *lv, int packet_is_gold) {
    return packet_is_gold && battle_map_def_for(lv)->kind == MAP_HEAVEN;
}

float battle_map_character_hp_scale(const TowerDefenseLevelConfig *lv,
                                    const char *zombie_name) {
    /* v166 原版 Zombie.cpp:807-811：小僵尸大麻烦本体 + 头盔 + 盾 +
     * 气球血全部 /=4（= mScaleZombie^2）。工程池模型 hp 已含护甲，
     * spawn_zombie() 会拿这个倍率把本体与 armor_hp 一起缩。 */
    if (level_is_little_zombie(lv)) return LITTLE_ZOMBIE_HP_SCALE;
    if (zombie_name && battle_map_def_for(lv)->kind == MAP_VAMPIRE &&
        !strcmp(zombie_name, "ZombieVampire")) return 1.5f;
    return 1.0f;
}

float battle_map_character_visual_scale(const TowerDefenseLevelConfig *lv,
                                        const char *zombie_name) {
    /* 小僵尸大麻烦：整关僵尸渲染缩小（纯视觉，脚底仍贴地）。
     * v166：改用统一 helper，与位移 / 掉落碎片 / 开场预览同源。 */
    if (level_is_little_zombie(lv)) return little_zombie_scale(lv);
    if (zombie_name && battle_map_def_for(lv)->kind == MAP_VAMPIRE &&
        !strcmp(zombie_name, "ZombieVampire")) return 1.2f;
    return 1.0f;
}

float battle_map_attack_dps_lifesteal(const TowerDefenseLevelConfig *lv) {
    return battle_map_def_for(lv)->kind == MAP_VAMPIRE ? 1.0f : 0.0f;
}

float battle_map_character_time_scale(const TowerDefenseLevelConfig *lv,
                                      const char *zombie_name) {
    if (!zombie_name || battle_map_def_for(lv)->kind != MAP_CHESS) return 1.0f;
    for (unsigned i = 0; i < sizeof(CHESS_FAST_ZOMBIES)/sizeof(CHESS_FAST_ZOMBIES[0]); i++)
        if (!strcmp(CHESS_FAST_ZOMBIES[i], zombie_name)) return 2.0f;
    return 1.0f;
}
