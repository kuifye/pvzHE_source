/* battle_map.h —— 地图模块（高内聚、低耦合）
 *
 * 职责：把「某一关用哪张背景、要不要叠草坪、是不是水池/屋顶」这类「地图行为」
 *       集中到一张数据表（MapDef）里，渲染/玩法各模块只查表，不各自 parse
 *       关卡名。这样新增地图只改本模块的数据与少量判定，不必动渲染或玩法代码。
 *
 * 与周边模块的边界：
 *   - render.h      只负责「按精灵 id 加载/绘制贴图」，不知道地图语义；
 *   - battle_render 只调用 battle_map_background_sprite() / battle_map_uses_sod()
 *                   拿结果去画，不判断地图名；
 *   - 玩法层（水池/屋顶斜坡）：水池行由本模块的 pool_rows 字段统一定义，
 *     渲染与种植限制都来查 battle_map_pool_rows()，改动集中、不扩散；
 *     屋顶斜坡等机制后续阶段再在本模块接入。
 */
#ifndef BATTLE_MAP_H
#define BATTLE_MAP_H

#include "orig/td_level.h"   /* TowerDefenseLevelConfig */
#include "render.h"           /* S_BG_* 精灵 id */

/* 地图类型：每种关卡背景对应一类「地图行为」。 */
typedef enum {
    MAP_FRONTLAWN = 0,            /* 前院·白天（含 Afternoon / ThreePart 等变体） */
    MAP_FRONTLAWN_EMPTY,          /* 前院·白天裸地（需叠 sod） */
    MAP_FRONTLAWN_NIGHT,          /* 前院·夜间（含 Deep / Empty / ThreePart 等变体） */
    MAP_BACKYARD,                 /* 后院·白天（含水池） */
    MAP_BACKYARD_NIGHT,           /* 后院·夜间 */
    MAP_BACKYARD_FULL,            /* 后院·白天满水 */
    MAP_BACKYARD_NIGHT_FULL,      /* 后院·夜间满水 */
    MAP_ROOF,                     /* 屋顶·白天（斜坡） */
    MAP_ROOF_NIGHT,               /* 屋顶·夜间 */
    MAP_TREASURE_FRONTLAWN,       /* 宝藏岛·前院·白天 */
    MAP_TREASURE_FRONTLAWN_NIGHT, /* 宝藏岛·前院·夜间 */
    MAP_TREASURE_BACKYARD,        /* 宝藏岛·后院（含水池） */
    MAP_TREASURE_BACKYARD_NIGHT,  /* 宝藏岛·后院·夜间 */
    MAP_UNDEAD_LAWN,              /* 亡灵村·满草 */
    MAP_UNDEAD_HALFLAWN,          /* 亡灵村·半草 */
    MAP_UNDEAD_EMPTY,             /* 亡灵村·裸地 */
    MAP_UNDEAD_BROKEN,            /* 亡灵村·废墟 */
    MAP_THREEPART,                /* 前院·三段式（左瓦屋顶/中水/右草地） */
    MAP_THREEPART_NIGHT,          /* 前院·三段式·夜间 */
    MAP_LABORATORY,               /* 现代·实验室 */
    MAP_LABORATORY_ALERT,         /* 现代·实验室·警戒 */
    MAP_LABORATORY_RUINS,         /* 现代·实验室·废墟 */
    MAP_LABORATORY_ALERT_RUINS,   /* 现代·实验室·警戒废墟 */
    MAP_MAGIC_GARDEN,             /* 魔法花园·白天 */
    MAP_MAGIC_GARDEN_NIGHT,       /* 魔法花园·夜间 */
    MAP_MAGIC_POOL,               /* 魔法池·白天（整片水面） */
    MAP_MAGIC_POOL_NIGHT,         /* 魔法池·夜间 */
    /* v129：挑战关独有的特殊地图（规则取自 pck 的 Asset/Config/Map/*.tres，
     * 背景贴图未烘焙，按最接近的已实现背景复用；机制按 .tres 原值接线）。 */
    MAP_CHESS,                    /* 棋盘：跳跃系僵尸 timeScale x2 */
    MAP_VAMPIRE,                  /* 吸血鬼：夜间 / 不掉天空阳光 / 吸血僵尸强化 */
    MAP_HEAVEN,                   /* 天堂：蘑菇不睡 / 金卡冷却 x0.5 */
    MAP_FRONTLAWN_COLD,           /* 前院·冰 */
    MAP_FRONTLAWN_NIGHT_COLD,     /* 前院·霜夜 */
    MAP_FRONTLAWN_BIG,            /* 前院·大草坪（7 行） */
    MAP_FRONTLAWN_NIGHT_BIG,
    MAP_FRONTLAWN_COLD_BIG,
    MAP_FRONTLAWN_NIGHT_COLD_BIG, /* 前院·霜夜·大草坪（7 行） */
    MAP_FRONTLAWN_NIGHT_EMPTY,    /* 夜间裸地（原版不叠 sod，纯泥地；见 battle_map.c 表项注释） */
    MAP_OUTSIDE_FRONTLAWN,        /* 场外前院：全瓦片，需花盆 */
    MAP_OUTSIDE_FRONTLAWN_NIGHT,
    /* v161：原作 SuperBig 是 27x15（gridBeginPos 244,76 / gridSize 69,74），
     * 此前 classify_map 只判 "Big"，把它当 7 行大草坪处理。 */
    MAP_FRONTLAWN_SUPER_BIG,
    MAP_FRONTLAWN_SUPER_BIG_NIGHT,
    MAP_DAVE_HIGHLAND_DAY,
    MAP_DAVE_HIGHLAND_NIGHT,
    MAP_DAVE_HIGHLAND_SNOW,
    MAP_COUNT
} MapKind;

/* 单类地图的静态定义：把「地图长什么样、怎么玩」集中成一张表。 */
typedef struct {
    MapKind kind;          /* 自指，便于调试与查表校验 */
    const char *label;     /* 调试标签（中文） */
    int bg_sprite;         /* 背景精灵 id（S_BG_*），渲染层直接拿去 spr() */
    int uses_sod;          /* 是否需要在草坪层之上叠加 sod 草坪带。
                            只有**白天**裸地前院为 1；夜间裸地（FrontlawnNightEmpty）
                            原版场景里没有任何 sod 节点，为 0。 */
    /* —— 机制字段：水池行由 pool_rows 统一定义；屋顶斜坡等后续阶段再接入 —— */
    int has_pool;          /* 是否有水池（后院）：影响泳道、荷叶、漂流规则 */
    int is_roof;           /* 是否屋顶：影响斜坡命中、投手需求 */
    int lanes;             /* 默认可用车道数（5=全开；实际仍由关卡 lineMask 覆盖） */
    int pool_rows;         /* 水池行掩码（0-indexed 位）：哪些行是水面。
                            0 = 无水池。后院=中心 2 行(0x0C)，满水=全开(0x1F)，
                            宝藏岛后院=底部 2 行(0x18)。由地图模块统一定义。 */
} MapDef;

/* 依据关卡配置解析出地图类型（按 lv->map 名归类，最具体前缀优先）。 */
const MapDef *battle_map_def_for(const TowerDefenseLevelConfig *lv);

/* 背景精灵 id：渲染层直接拿去 spr()。找不到时回退 S_BG_DAY。 */
int battle_map_background_sprite(const TowerDefenseLevelConfig *lv);
/* 0=其他地图，1=白天，2=夜晚，3=雪夜。 */
int battle_map_dave_highland(const TowerDefenseLevelConfig *lv);
/* 行列均为 0-based；高台为第 1~3 行、第 5~9 列。 */
int battle_map_is_highland_cell(const TowerDefenseLevelConfig *lv, int row, int col);

/* 该关卡是否需要叠加 sod 草坪带（裸地前院为 1，其余自带草地为 0）。 */
int battle_map_uses_sod(const TowerDefenseLevelConfig *lv);

/* 关卡是否在本移植支持的范围内（地图模块统一判定）。
 * 当前所有主线地图都能在通用草坪上载入可玩；Ch9/10 无 Map 字段按默认前院处理。 */
int battle_map_supported(const TowerDefenseLevelConfig *lv);

/* ---- 选卡开场的镜头右移（pick 场景调用）----
 * 原作选卡前镜头会从默认机位右移，把地图素材右端拉进画面，预览僵尸站在右端。
 * 移植早期用固定 180 近似值，摇不到素材右线，素材右侧一截始终在画面外。
 * 下面两个函数配套使用：偏移量按「背景贴图右线贴屏幕右边缘」算，
 * 预览僵尸锚点贴在背景右线内侧，保证镜头摇到底时僵尸仍在画面里。 */

/* 让背景素材右线到达屏幕右边缘所需的镜头偏移（相对战斗默认机位，world 单位）。
 * 素材比网格还窄时返回 0。 */
float battle_map_entry_camera_offset(const TowerDefenseLevelConfig *lv);

/* 预览僵尸的站位锚点（world x）：背景素材右线往左一点。 */
float battle_map_entry_preview_anchor(const TowerDefenseLevelConfig *lv);

/* 水池行掩码（0-indexed 位）：返回哪些行是水面。0 = 本关无水池。
 * 渲染层与玩法层（种植限制、僵尸泳道）都来这里查，不各自 parse 关卡名。 */
int battle_map_pool_rows(const TowerDefenseLevelConfig *lv);

/* 第 row 行是否为水池行（row 越界返回 0）。 */
int battle_map_row_is_water(const TowerDefenseLevelConfig *lv, int row);

/* ---- 格子层位（原作 TowerDefenseCellConfig.gridType 的移植）----
 * 原作把「这一格允许哪些种植层」写成 gridType 数组，取值：
 *   1=SOIL 裸土 / 2=GROUND 草地(默认) / 3=WATER 水面 / 4=AIR 空中 / 10=硬地·瓦片
 * 一张地图用 cellConfig 的 pos(1-based 闭区间矩形) 覆盖对应格，后写的覆盖先写的。
 * 本移植把它折成位掩码，只关心「能不能种」这件事：
 *   GROUND = 草地/裸土/硬地（1/2/10）——地面植物可种
 *   WATER  = 水面（3）——只能水生植物与莲叶
 *   AIR    = 空中（4）——漂浮植物
 * 默认（无覆盖）= GROUND|AIR（普通草地）。
 * 只剩 AIR 的格子（废墟坑/弹坑）= 不可种任何地面植物。 */
#define MAP_LAYER_GROUND  (1 << 0)
#define MAP_LAYER_WATER   (1 << 1)
#define MAP_LAYER_AIR     (1 << 2)
/* BRICK = 屋顶瓦片 / 硬地（原作 gridType 10）。能走人，但**不能直接种**：
 * 原作屋顶关要先放花盆，杂交版关卡数据也把整片屋顶写成 gridType=[10,4]，
 * 并在 PreSpawn 里预置 3 列花盆（Chapter5/Level5_1 等 20 关）。
 * 三段式地图左段 3 列同样是瓦片（FrontlawnMapFrontlawnThreePart.tres
 * pos=(1,1,3,5) gridType=[10,4]）。 */
#define MAP_LAYER_BRICK   (1 << 3)

/* ---- 种植条件（与参考工程 ResourcePlantCondition 的 6 个标志同值）----
 * 依据 PVZ-Godot-Dream 的 PlantCell.curr_condition / ResourcePlantCondition：
 *   草地格 = 无|草地(3)；水池格 = 无|水(9)；屋顶瓦片格 = 无|屋顶(33)；
 *   格子放了花盆后整格变「花盆(4)」；放了莲叶后水(8)换成莲叶(16)。
 * 植物侧给出「我能接受哪些地形」的掩码，两边按位与即可，不再逐种写 if。 */
#define MAP_COND_NONE     1u
#define MAP_COND_GRASS    2u
#define MAP_COND_POT      4u
#define MAP_COND_WATER    8u
#define MAP_COND_LILYPAD  16u
#define MAP_COND_ROOF     32u

/* 第 (row,col) 格允许的种植层位（MAP_LAYER_* 的或）。越界返回 0。 */
int battle_map_cell_layers(const TowerDefenseLevelConfig *lv, int row, int col);

/* 第 (row,col) 格是否为水面。渲染水池与种植限制都以它为准。 */
int battle_map_cell_is_water(const TowerDefenseLevelConfig *lv, int row, int col);

/* 第 (row,col) 格的种植条件（MAP_COND_* 的或）。越界或「只剩空中层」的
 * 废墟坑/弹坑返回 0——除漂浮植物外一律不可种。
 * 玩家能不能种 = 植物条件掩码(pb_plant_condition) & 本函数返回值。 */
unsigned battle_map_cell_condition(const TowerDefenseLevelConfig *lv, int row, int col);

/* v133：该格是否「完全不能种地面植物」——只剩空中层（弹坑 / 瓦砾）。
 * 瓦片硬地不算（放花盆后可以种），水面也不算（水生 / 莲叶可以种）。 */
int battle_map_cell_is_blocked(const TowerDefenseLevelConfig *lv, int row, int col);
int battle_map_cell_plant_locked(const TowerDefenseLevelConfig *lv, int row, int col);

/* v133：该格是否是瓦片硬地（必须先放花盆）。 */
int battle_map_cell_needs_pot(const TowerDefenseLevelConfig *lv, int row, int col);
/* 推车类型：按行区分。陆地行=前院小推车，水池行=泳池推车，屋顶行=屋顶清洁车，
 * 越界=无。泳池推车在原作是独立模块（TowerDefenseMowerPoolCleaner），和陆地推车
 * 分开生成/渲染；触发与右扫清行的玩法逻辑两者一致（见 battle_world_update_mowers）。
 *
 * v277：屋顶清洁车（RoofCleaner）是**商店道具**。这里只声明「屋顶行的推车形态」，
 * 到底生成不生成由 battle.c 开局按 app_shop_orig_owned_key("RoofCleaner") 决定 ——
 * 原作没买就没有车，僵尸走到最左直接吃脑子。 */
typedef enum { MOWER_NONE = 0, MOWER_LAND, MOWER_POOL, MOWER_ROOF } MowerType;

/* 每类地图的几何参数：行数 + 网格起点 X/Y + 单格宽高。草地格式随关卡变化
 * （前院 5 行 80x98@75；后院 6 行 78x85@60；屋顶 5 行 80x82@70…），
 * 集中成查表，渲染/玩法只查表，不各自硬编码。 */
typedef struct {
    int rows;            /* 实际行数（前院 5 / 后院 6 / Big 7 / SuperBig 15） */
    float grid_y;        /* 网格起点 Y（.tres gridBeginPos.y） */
    float cell_w, cell_h;/* 单格宽高（.tres gridSize） */
    float bg_dx;         /* 背景整体水平偏移（.tres mapOffset.x），无则 0 */
    float grid_dx;       /* 网格起点 X 相对默认 260 的偏移（默认 0；前院实测 -12） */
    int cols;            /* v161：实际列数（0 = 默认 9；Big 11 / SuperBig 27）。
                          * 放在末尾，旧条目只给前 6 个字段时自动为 0。 */
} MapGeom;

/* 本图实际行数/列数（按 .tres gridNum），草地格式随关卡变化。 */
int battle_map_row_count(const TowerDefenseLevelConfig *lv);
int battle_map_col_count(const TowerDefenseLevelConfig *lv);
float battle_map_grid_x(const TowerDefenseLevelConfig *lv);
float battle_map_grid_y(const TowerDefenseLevelConfig *lv);
float battle_map_cell_w(const TowerDefenseLevelConfig *lv);
float battle_map_cell_h(const TowerDefenseLevelConfig *lv);

/* 背景整体水平偏移（world 单位，.tres mapOffset.x）。
 * 宝藏岛前院/后院 = -205：背景图要比网格左移 205 才对齐。 */
float battle_map_bg_offset_x(const TowerDefenseLevelConfig *lv);

/* 第 row 行的推车类型（越界返回 MOWER_NONE；屋顶返回 MOWER_ROOF，实际生成看购买）。 */
MowerType battle_map_mower_type(const TowerDefenseLevelConfig *lv, int row);

/* 屋顶斜坡：第 col 列（0-based）地面相对平坦基准的向下偏移（world 单位）；
 * 非屋顶恒 0。数值来自原作 RoofMapRoof.tres 的 groundHeightCurve。 */
float battle_map_ground_dy_col(const TowerDefenseLevelConfig *lv, int col);

/* 1 = 屋顶类地图（有斜坡、直线弹会被屋顶挡住）。 */
int battle_map_is_roof(const TowerDefenseLevelConfig *lv);

/* ---- v129：特殊地图规则（数值来自 Asset/Config/Map/Rules/*.tres）----
 * Chess.tres             : 11 种跳跃系僵尸 timeScaleMultiplier=2.0（非 BOSS）。
 * Vampire.tres           : attackDpsLifestealRatio=1.0；
 *                         ZombieVampire hp x1.5 / 体型 x1.2。
 * VampireMapVampire.tres : isNight=true / useSunFall=false。
 * Heaven.tres            : preventsSleep=true；
 *   PacketRule_gold(packetType=1=GOLD) cooldownMultiplier=0.5 /
 *   ignoreDynamicCostGrowth=true。移植侧 GOLD 卡 = Seed.gold>0，
 *   由太阳神咖啡豆 PlantSunGodBean 把全部卡转成金卡。 */
/* 是否夜间。除 Vampire 外沿用关卡名里的 Night，主线既有行为不变。 */
int battle_map_is_night(const TowerDefenseLevelConfig *lv);
/* 是否掉天空阳光：所有夜间地图均关闭，白天按关卡 sunManager.open。 */
int battle_map_sun_fall(const TowerDefenseLevelConfig *lv);
/* 蘑菇是否不入睡（Heaven 的 preventsSleep=true）。 */
int battle_map_prevents_sleep(const TowerDefenseLevelConfig *lv);
/* 卡牌冷却倍率：仅 Heaven 的 GOLD 卡 x0.5，其余一律 1.0。 */
float battle_map_cd_multiplier(const TowerDefenseLevelConfig *lv, int packet_is_gold);
/* 金卡是否忽略动态费用修正（Heaven 的 ignoreDynamicCostGrowth）。 */
int battle_map_ignores_cost_growth(const TowerDefenseLevelConfig *lv, int packet_is_gold);
/* 棋盘地图里跳跃系僵尸的 timeScaleMultiplier=2.0，其余 1.0。 */
float battle_map_character_time_scale(const TowerDefenseLevelConfig *lv, const char *zombie_name);
/* v166 小僵尸大麻烦：血量 /4（= scale^2）、渲染 0.5x；
 * Vampire：ZombieVampire hitpointScaleMultiplier / visualScaleMultiplier。 */
float battle_map_character_hp_scale(const TowerDefenseLevelConfig *lv, const char *zombie_name);
float battle_map_character_visual_scale(const TowerDefenseLevelConfig *lv, const char *zombie_name);
/* Vampire：attackDpsLifestealRatio（啃食 DPS 结算后按伤害回血）。 */
float battle_map_attack_dps_lifesteal(const TowerDefenseLevelConfig *lv);

/* ---- v132：MapChange 波次事件 ------------------------------------------
 * 战斗中换地图时设置这个名字；之后所有地图查询（分类 / 背景 / 几何 /
 * 昼夜 / 特殊规则）都以它为准，直到 clear 或下一局 wave_events_reset()。
 * 关卡表是只读静态数据，不能直接改 lv->map，故在模块内保存覆盖值。 */
void battle_map_set_runtime_map(const char *map_name);
void battle_map_clear_runtime_map(void);

#endif
