/* zen_model.c —— 禅境花园纯逻辑层
 *
 * 逐函数转写自原版 PvZ：PVZ-XPLAT-main/src/Lawn/ZenGarden.cpp
 * （GetPlantsNeed / PlantWatered / PlantFertilized / PlantFulfillNeed /
 *   RefreshPlantNeeds / PlantUpdateProduction / GetPlantSellPrice / 三张网格表）。
 * 本文件不依赖 vita2d / psp2 / battle，可在 PC 上编译跑单测（pc/test_zen_model.c）。
 *
 * 与原版的两处刻意偏差（都有注释标记）：
 *   1) 「今天」的判定：原版用 localtime 的 tm_yday；这里用 UTC 日界（t/86400），
 *      避免 Vita libc localtime 的不确定性。语义等价（跨天判定）。
 *   2) 金币生成实体（v122）：原版在盆栽位置掉硬币、玩家点一下才进钱包；
 *      本文件只把「该掉什么币 / 掉在哪格」压进 zen_garden.h 的掉币队列，
 *      实体与拾取由 scene_zen.c 负责。以前是直接 zen.earned_coins += ，
 *      钱凭空涨、场上什么都没有。
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#include "zen_garden.h"
#include "orig/td_plant.h"

ZenState zen;

/* ---------- v122 掉币队列（见 zen_garden.h 的说明） ----------
 * 逻辑层不能直接画币（本文件不依赖 vita2d），所以「该掉币」只入队，
 * 由场景壳取走生成实体币。队列满时退回直接入账，不吞钱。 */
typedef struct { int kind, value, gx, gy; } ZenCoinDrop;
static ZenCoinDrop s_drops[ZEN_COIN_QUEUE];
static int s_drop_head, s_drop_count;

static int zen_coin_value(int kind) {
    if (kind == ZEN_COIN_KIND_GOLD) return ZEN_COIN_GOLD;
    if (kind == ZEN_COIN_KIND_DIAMOND) return ZEN_COIN_DIAMOND;
    return ZEN_COIN_SILVER;
}

int zen_push_coin(int kind, int value, int gx, int gy) {
    if (value <= 0) return 0;
    if (s_drop_count >= ZEN_COIN_QUEUE) return 0;
    int i = (s_drop_head + s_drop_count) % ZEN_COIN_QUEUE;
    s_drops[i].kind = kind;
    s_drops[i].value = value;
    s_drops[i].gx = gx;
    s_drops[i].gy = gy;
    ++s_drop_count;
    return 1;
}

int zen_take_coin(int *kind, int *value, int *gx, int *gy) {
    if (s_drop_count <= 0) return 0;
    ZenCoinDrop d = s_drops[s_drop_head];
    s_drop_head = (s_drop_head + 1) % ZEN_COIN_QUEUE;
    --s_drop_count;
    if (kind) *kind = d.kind;
    if (value) *value = d.value;
    if (gx) *gx = d.gx;
    if (gy) *gy = d.gy;
    return 1;
}

int zen_pending_coin_value(void) {
    int sum = 0;
    for (int i = 0; i < s_drop_count; i++)
        sum += s_drops[(s_drop_head + i) % ZEN_COIN_QUEUE].value;
    return sum;
}

void zen_settle_pending(void) {
    while (s_drop_count > 0) {
        zen.earned_coins += s_drops[s_drop_head].value;
        s_drop_head = (s_drop_head + 1) % ZEN_COIN_QUEUE;
        --s_drop_count;
    }
}

/* 按「种类 × 数量」掉币；队列满就当场入账。 */
static void zen_drop_coins(int kind, int count, int gx, int gy) {
    for (int i = 0; i < count; i++) {
        int v = zen_coin_value(kind);
        if (!zen_push_coin(kind, v, gx, gy)) zen.earned_coins += v;
    }
}

/* ---------- 时间 ---------- */
static int64_t (*s_time_fn)(void);

void zen_set_time_source(int64_t (*fn)(void)) { s_time_fn = fn; }

int64_t zen_now(void) {
    int64_t base = s_time_fn ? s_time_fn() : (int64_t)time(NULL);
    return base + zen.time_offset;
}

void zen_add_time_offset(int64_t seconds) { zen.time_offset += seconds; zen.dirty = 1; }

/* ---------- 植物分类（杂交版没有原版 IsNocturnal/IsAquatic 表，按现有数据推导） ---------- */
int zen_is_nocturnal(int seed) {
    if (seed < 0 || seed >= TD_PLANT_COUNT) return 0;
    /* 原版夜间植物 = 蘑菇家族；杂交版植物名含 Shroom 即夜间。 */
    return strstr(TD_PLANTS[seed].saveName, "Shroom") != NULL;
}

int zen_is_aquatic(int seed) {
    if (seed < 0 || seed >= TD_PLANT_COUNT) return 0;
    /* plantGridType 位掩码：bit N = 类型 N，3 = WATER（tools/plant_attrs.py 枚举）。 */
    return (TD_PLANTS[seed].gridMask & (1 << 3)) != 0;
}

/* ---------- 网格表（原版 ZenGarden.cpp 0x69DE50 / 0x69E050 / 0x69E0D0，800x600 原始坐标） ---------- */
/* v183：温室 32 格按新的 16:9 背景里竹盆的实际位置重新对齐。
 * 用户在 960x544 屏幕像素下量出三个角的偏移（种植方格相对贴图）：
 *   (0,0) 偏左上 (6,30) / (7,3) 偏右上 (11,22) / (0,3) 偏左上 (9,16)
 * 三点精确解出仿射（屏幕px，方向为需要施加的修正量）：
 *   dx = 6 - 20/7*gx + gy , dy = 30 + 6/7*gx - 14/3*gy
 * 再乘 600/544 换算到本表的 800x600 逻辑坐标并取整。
 * 另一个采样点 (3,0) 量的是 (-1.5,+30)，仿射解为 (-2.57,+32.57)，
 * 残差 1~2.6 屏幕像素，在目测误差内，故三个角足以确定整表变换。
 * gx/gy 编号与 80x85 命中盒尺寸均未改；蘑菇园、水族馆两表未动。 */
static const ZenGrid s_greenhouse[] = {
    {  80, 106, 0, 0 }, { 158, 105, 1, 0 }, { 239, 103, 2, 0 }, { 318, 109, 3, 0 },
    { 400, 108, 4, 0 }, { 475, 105, 5, 0 }, { 554, 109, 6, 0 }, { 633, 112, 7, 0 },
    {  75, 196, 0, 1 }, { 155, 194, 1, 1 }, { 233, 200, 2, 1 }, { 312, 206, 3, 1 },
    { 411, 205, 4, 1 }, { 489, 203, 5, 1 }, { 567, 198, 6, 1 }, { 646, 203, 7, 1 },
    {  50, 291, 0, 2 }, { 136, 290, 1, 2 }, { 222, 285, 2, 2 }, { 309, 292, 3, 2 },
    { 412, 294, 4, 2 }, { 497, 289, 5, 2 }, { 584, 293, 6, 2 }, { 671, 298, 7, 2 },
    {  47, 389, 0, 3 }, { 131, 388, 1, 3 }, { 215, 388, 2, 3 }, { 302, 389, 3, 3 },
    { 422, 396, 4, 3 }, { 506, 390, 5, 3 }, { 593, 388, 6, 3 }, { 679, 392, 7, 3 },
};
static const ZenGrid s_mushroom[] = {
    { 110, 441, 0, 0 }, { 237, 360, 1, 0 }, { 298, 458, 2, 0 }, { 355, 296, 3, 0 },
    { 387, 203, 4, 0 }, { 460, 385, 5, 0 }, { 486, 478, 6, 0 }, { 552, 283, 7, 0 },
};
static const ZenGrid s_aquarium[] = {
    { 113, 185, 0, 0 }, { 306, 120, 1, 0 }, { 356, 270, 2, 0 }, { 622, 120, 3, 0 },
    { 669, 270, 4, 0 }, { 122, 355, 5, 0 }, { 365, 458, 6, 0 }, { 504, 417, 7, 0 },
};

/* v181：按「指定花园」取网格表。公开版 zen_grid_table() 取的是当前镜头所在
 * 花园，只适用于命中判定 / 渲染 / 移栽这些「就在眼前这一园」的场景；
 * zen_place(seed, garden) 要给别的花园种花，必须按参数 garden 选表。 */
static const ZenGrid *zen_grid_for(int garden, int *count) {
    switch (garden) {
    case ZEN_GARDEN_MUSHROOM:  *count = (int)(sizeof(s_mushroom)/sizeof(s_mushroom[0]));  return s_mushroom;
    case ZEN_GARDEN_AQUARIUM:  *count = (int)(sizeof(s_aquarium)/sizeof(s_aquarium[0]));  return s_aquarium;
    default:                   *count = (int)(sizeof(s_greenhouse)/sizeof(s_greenhouse[0])); return s_greenhouse;
    }
}

const ZenGrid *zen_grid_table(int *count) {
    return zen_grid_for(zen.garden, count);
}

/* 原版 PixelToGridX/Y：命中盒 80x85（ZenGarden.cpp） */
int zen_hit_grid(int px, int py, int *gx, int *gy) {
    int count; const ZenGrid *t = zen_grid_table(&count);
    for (int i = 0; i < count; i++) {
        if (px >= t[i].px && px <= t[i].px + 80 && py >= t[i].py && py <= t[i].py + 85) {
            if (gx) *gx = t[i].gx;
            if (gy) *gy = t[i].gy;
            return 1;
        }
    }
    return 0;
}

/* ---------- 状态 ---------- */
void zen_init(void) {
    memset(&zen, 0, sizeof(zen));
    zen.garden = ZEN_GARDEN_MAIN;
    s_drop_head = s_drop_count = 0;
}

static ZenPotted *zen_slot(int i) {
    if (i < 0 || i >= zen.count) return NULL;
    return &zen.plants[i];
}

/* v261：按指定园子查找 —— 跨园落位要先在那个园子里找空格，不能只看镜头所在园。 */
int zen_find_at_in(int garden, int grid_x, int grid_y) {
    for (int i = 0; i < zen.count; i++) {
        ZenPotted *p = &zen.plants[i];
        if (p->garden == garden && p->x == grid_x && p->y == grid_y) return i;
    }
    return -1;
}

int zen_find_at(int grid_x, int grid_y) {
    return zen_find_at_in(zen.garden, grid_x, grid_y);
}

/* v196：温室还有没有空格 —— 戴夫商店的盆栽金盏花靠它判售罄
 * （原版 StoreScreen::IsItemSoldOut 里的 mZenGarden->IsZenGardenFull）。
 * 搜索逻辑与 zen_place 一致，只是不落盆。 */
int zen_has_room(int garden) {
    if (zen.count >= ZEN_MAX_PLANTS) return 0;
    int count; const ZenGrid *t = zen_grid_for(garden, &count);
    for (int k = 0; k < count; k++) {
        int taken = 0;
        for (int i = 0; i < zen.count; i++)
            if (zen.plants[i].garden == garden && zen.plants[i].x == t[k].gx && zen.plants[i].y == t[k].gy) { taken = 1; break; }
        if (!taken) return 1;
    }
    return 0;
}

/* v260 朝向永久化：朝向在「进盆那一刻」就定死（用户 2026-11-13 口径：
 * 一半朝左、一半朝右，此后永远不能再改）。原先空手点盆栽可以来回掰
 * （v163 的验证交互），那套 UI 已从 scene_zen.c 删除，模型层也不再提供
 * 翻转入口 —— 朝向写进存档之后就是只读字段。
 *
 * 为什么不直接用 zen_now() % 2：种子是「秒」，同一秒里连买两盆金盏花、
 * 或一次拾到两个礼盒时，两株会拿到同一个朝向。这里把
 * 「时刻 ^ 品种 ^ 落盆序号」混一遍 32 位雪崩再取最低位；纯整数运算、
 * 不调 libc 随机数，pc/test_zen_model.c 能稳定复现。 */
static unsigned zen_face_hash(int seed) {
    static unsigned s_face_seq;
    unsigned x = (unsigned)zen_now();
    x ^= (unsigned)seed * 0x9E3779B1u;
    x ^= (++s_face_seq) * 0x85EBCA6Bu;
    x ^= x >> 16; x *= 0x7FEB352Du;
    x ^= x >> 15; x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

int zen_place(int seed, int garden) {
    if (zen.count >= ZEN_MAX_PLANTS) return -1;
    if (garden == ZEN_GARDEN_AQUARIUM && !zen_is_aquatic(seed)) return -1;  /* 原版 [ZEN_ONLY_AQUATIC_PLANTS] */
    ZenPotted *p = &zen.plants[zen.count];
    memset(p, 0, sizeof(*p));
    p->seed = seed;
    p->garden = garden;
    p->age = ZEN_AGE_SPROUT;
    p->need = ZEN_NEED_NONE;
    p->feedings_per_grow = 3 + (int)(zen_now() % 3);   /* 原版 RandRangeInt(3,5) */
    p->launch_counter = 3000;
    p->facing_left = (int)(zen_face_hash(seed) & 1u);   /* v260：进盆即定朝向 */
    /* 原版 AddPottedPlant：FindOpenZenGardenSpot 随机空格。
     * v181：必须按**参数 garden** 取表（以前误用 zen_grid_table()，即当前镜头
     * 所在花园的表）。scene_zen.c::zen_seed_demo() 在温室里连种三园各一株，
     * 后两株因此拿到温室的 (gx,gy!=0) 坐标；切到蘑菇园/水族馆时
     * zen_cell_pos() 在自己那张 8 格表里查不到，返回 (0,0)，盆栽被画到屏幕
     * 左上角且点不到 —— 表现就是「切过去看不到植物」。 */
    int count; const ZenGrid *t = zen_grid_for(garden, &count);
    int start = (int)(zen_now() % count);
    int placed = -1;
    for (int k = 0; k < count; k++) {
        const ZenGrid *g = &t[(start + k) % count];
        int taken = 0;
        for (int i = 0; i < zen.count; i++)
            if (zen.plants[i].garden == garden && zen.plants[i].x == g->gx && zen.plants[i].y == g->gy) { taken = 1; break; }
        if (!taken) { placed = (start + k) % count; break; }
    }
    if (placed < 0) return -1;
    p->x = t[placed].gx; p->y = t[placed].gy;
    zen.count++;
    zen.dirty = 1;
    return zen.count - 1;
}

int zen_remove(int i) {
    ZenPotted *p = zen_slot(i);
    if (!p) return 0;
    int tail = zen.count - 1 - i;
    if (tail > 0) memmove(p, p + 1, (size_t)tail * sizeof(ZenPotted));  /* 原版卖花时的数组搬移 */
    zen.count--;
    zen.dirty = 1;
    return 1;
}

/* v161 ---------- 手套移栽（原版 ZenGarden::MovePlant）+ v261 跨园落位 ----------
 * 原作 MovePlant 第一行就是
 *   TOD_ASSERT(GetTopPlantAt(gx, gy, TOPPLANT_ANY) == nullptr);
 * 也就是**目标格必须是空格**：不交换、不叠盆。这里照抄这个约束，把
 * 同格 / 越界 / 目标格已被占都判为失败，盆栽留在原处。
 * 移动只改归属园与格坐标，年龄、需求、喂养计数、生产倒计时、朝向全部沿用。
 *
 * v261 多出来的 garden 参数：杂交版战斗掉落的盆栽一律进温室（用户口径），
 * 蘑菇/水生只有住在蘑菇园/水族馆才会继续长（见 zen_grow_gate），所以必须
 * 允许把温室里的株搬到别的园子。约束与 zen_place 对齐：
 *   - 水族馆只收水生（原版 [ZEN_ONLY_AQUATIC_PLANTS]）；
 *   - 独轮车没有格表（zen_grid_for 的 default 会退回温室表），直接拒绝；
 *   - 目标格必须在**目标园**的格表里，且在该园里是空的。 */
int zen_move_to(int i, int garden, int gx, int gy) {
    ZenPotted *p = zen_slot(i);
    if (!p) return 0;
    if (garden != ZEN_GARDEN_MAIN && garden != ZEN_GARDEN_MUSHROOM &&
        garden != ZEN_GARDEN_AQUARIUM) return 0;     /* 独轮车/未知园子不收盆栽 */
    if (p->garden == garden && p->x == gx && p->y == gy) return 0;
    if (garden == ZEN_GARDEN_AQUARIUM && !zen_is_aquatic(p->seed)) return 0;
    if (zen_find_at_in(garden, gx, gy) >= 0) return 0;   /* 目标格已有植物 */
    int count; const ZenGrid *t = zen_grid_for(garden, &count);
    int valid = 0;
    for (int k = 0; k < count; k++)
        if (t[k].gx == gx && t[k].gy == gy) { valid = 1; break; }
    if (!valid) return 0;                            /* 不是那张花园的格子 */
    p->garden = garden;
    p->x = gx; p->y = gy;
    zen.dirty = 1;
    return 1;
}

/* 手套落位入口：只在当前镜头所在的园子里搬。
 * v265：显式拒绝「源不在本园」—— 手套不能跨园（用户口径），跨园走独轮车。
 * 这样即使场景层哪天又出现「拿着植物切了园」的状态，也搬不过去。 */
int zen_move(int i, int gx, int gy) {
    ZenPotted *p = zen_slot(i);
    if (!p || p->garden != zen.garden) return 0;
    return zen_move_to(i, zen.garden, gx, gy);
}

/* ---------- v265 独轮车（原版 GardenType::GARDEN_WHEELBARROW）----------
 * 原版 ZenGarden.cpp：
 *   MouseDownWithEmptyWheelBarrow：手套指着的一株拖到车按钮上 ->
 *       mWhichZenGarden = GARDEN_WHEELBARROW、mX/mY 置 0；
 *   MouseDownWithFullWheelBarrow：从车按钮上拿起（CURSOR_TYPE_PLANT_FROM_
 *       WHEEL_BARROW），点本园的空格 -> mWhichZenGarden = mGardenType。
 * 也就是说独轮车是「唯一允许跨园的容器」，一次只装一株
 * （GetPottedPlantInWheelbarrow() == nullptr 才允许装车）。
 * 车上的株没有格坐标，zen_get_need()/zen_tick() 都按 p->garden == zen.garden
 * 过滤，于是它在车上既不冒需求气泡、也不产币 —— 与原版一致。 */
int zen_wheelbarrow_slot(void) {
    for (int i = 0; i < zen.count; i++)
        if (zen.plants[i].garden == ZEN_GARDEN_WHEELBARROW) return i;
    return -1;
}

int zen_wheelbarrow_load(int i) {
    ZenPotted *p = zen_slot(i);
    if (!p) return 0;
    if (p->garden == ZEN_GARDEN_WHEELBARROW) return 0;
    if (zen_wheelbarrow_slot() >= 0) return 0;      /* 原版一次只装一株 */
    p->garden = ZEN_GARDEN_WHEELBARROW;
    p->x = 0; p->y = 0;
    zen.dirty = 1;
    return 1;
}

/* ---------- 需求状态机（原版 GetPlantsNeed 逐行转写） ---------- */
/* 偏差①：「今天」用 UTC 日界（t/86400）比较，见文件头说明。 */

static int was_need_fulfilled_today(const ZenPotted *p, int64_t now) {
    if (now - p->last_fulfilled < 3600) return 1;
    return now / 86400 <= p->last_fulfilled / 86400;
}
static int was_fertilized_last_hour(const ZenPotted *p, int64_t now) { return now - p->last_fertilized < 3600; }
static int should_refresh_need(const ZenPotted *p, int64_t now) {
    if (now - p->last_watered < 3600) return 0;
    return now / 86400 > p->last_watered / 86400;
}
static int high_on_chocolate(const ZenPotted *p, int64_t now) { return now - p->last_chocolate < 300; }

/* v261：生长闸门（用户 2026-11-13 口径）
 * 战斗掉落的盆栽一律进温室，但蘑菇要住蘑菇园、水生植物要住水族馆 ——
 * 幼苗期（SPROUT）在哪儿都能长，一旦长到二阶段（SMALL）就停苗：不催水、
 * 不催肥、气泡也不再冒，必须搬到对应园子才会继续长。
 * 以前这条是 zen_get_need() 里「夜行+主园」「水生+非水族馆」两段分支的副作用，
 * 隐式、且任何一处改动都可能失守；现在提到最前面当显式规则，
 * plant_fertilized() 里再加一道兜底。
 * 海蘑菇这种「既夜行又水生」的株：蘑菇园和水族馆都算到位（提示按水生给）。 */
int zen_grow_gate(const ZenPotted *p) {
    if (!p) return 0;
    if (p->age < ZEN_AGE_SMALL) return 0;            /* 幼苗期不受限 */
    if (p->age >= ZEN_AGE_FULL) return 0;            /* 成株已经到顶 */
    int aquatic = zen_is_aquatic(p->seed);
    if (zen_is_nocturnal(p->seed)) {
        if (p->garden == ZEN_GARDEN_MUSHROOM) return 0;
        if (aquatic && p->garden == ZEN_GARDEN_AQUARIUM) return 0;
        return aquatic ? ZEN_GARDEN_AQUARIUM : ZEN_GARDEN_MUSHROOM;
    }
    if (aquatic && p->garden != ZEN_GARDEN_AQUARIUM) return ZEN_GARDEN_AQUARIUM;
    return 0;
}

int zen_get_need(const ZenPotted *cp) {
    ZenPotted *p = zen_slot((int)(cp - zen.plants));
    if (!p) return ZEN_NEED_NONE;
    int64_t now = zen_now();
    /* v261：闸门优先 —— 温室里的蘑菇/水生到二阶段就停苗，什么都不缺。 */
    if (zen_grow_gate(p)) return ZEN_NEED_NONE;
    if (p->age != ZEN_AGE_SPROUT && zen_is_nocturnal(p->seed) && p->garden == ZEN_GARDEN_MAIN)
        return ZEN_NEED_NONE;                       /* 夜间植物在主园不喝水 */
    if (p->garden == ZEN_GARDEN_WHEELBARROW)
        return ZEN_NEED_NONE;                       /* 独轮车里的植物无需求 */
    int too_long = now - p->last_watered > 15;
    int too_short = now - p->last_watered < 3;
    if (was_fertilized_last_hour(p, now) || was_need_fulfilled_today(p, now))
        return ZEN_NEED_NONE;
    /* v197：水族馆的植物泡在水里，浇水值恒满 —— 幼苗和成长阶段跳过「浇水」，
     * 直接等施肥；成株仍走下面的水生分支（要杀虫剂 / 留声机）。
     * 放在「刚施过肥一小时内不催」之后，免得施肥后立刻又冒出肥料气泡。 */
    if (p->garden == ZEN_GARDEN_AQUARIUM && p->age != ZEN_AGE_FULL)
        return ZEN_NEED_FERTILIZER;
    if (zen_is_aquatic(p->seed) && p->age != ZEN_AGE_SPROUT) {
        if (p->age == ZEN_AGE_FULL) {
            if (should_refresh_need(p, now)) return ZEN_NEED_NONE;
            return p->need;
        }
        if (p->garden != ZEN_GARDEN_AQUARIUM) return ZEN_NEED_NONE;
        return ZEN_NEED_FERTILIZER;
    }
    if (!too_long) return ZEN_NEED_NONE;
    if (p->times_fed < p->feedings_per_grow) return ZEN_NEED_WATER;
    if (too_short) return ZEN_NEED_NONE;
    if (p->age != ZEN_AGE_FULL) return ZEN_NEED_FERTILIZER;
    if (should_refresh_need(p, now)) return ZEN_NEED_NONE;
    if (p->need != ZEN_NEED_NONE) return p->need;
    return ZEN_NEED_WATER;
}

void zen_refresh_needs(void) {
    int64_t now = zen_now();
    for (int i = 0; i < zen.count; i++) {
        ZenPotted *p = &zen.plants[i];
        if (p->age != ZEN_AGE_FULL || !should_refresh_need(p, now)) continue;
        /* v117：本函数现在由 scene_zen.c::zen_update() 每帧调用（对齐原版
         * ZenGardenUpdate():1766 的 UpdatePlantNeeds）。非水生分支按原版不改
         * last_watered，靠「浇水会更新 last_watered 让 should_refresh_need 转假」
         * 退出，所以在玩家浇第一口水之前会被反复调用 —— 必须幂等，否则每帧
         * 都把 zen.dirty 置 1，也白做一遍赋值。 */
        if (zen_is_aquatic(p->seed)) {
            int need = ZEN_NEED_BUGSPRAY + (int)(now % 2);   /* 原版 RandRangeInt(BUGSPRAY, PHONOGRAPH) */
            if (p->last_watered == now && p->need == need) continue;
            p->last_watered = now;
            p->need = need;
        } else {
            if (p->times_fed == 0 && p->need == ZEN_NEED_NONE) continue;
            p->times_fed = 0;
            p->need = ZEN_NEED_NONE;
        }
        zen.dirty = 1;
    }
}

/* ---------- 工具效果（原版 PlantWatered / PlantFertilized / PlantFulfillNeed） ---------- */
static void set_launch_counter(ZenPotted *p, int64_t now) {
    int minutes = (int)((now - p->last_fulfilled) / 60);
    if (high_on_chocolate(p, now)) minutes = 0;
    if (minutes < 5) minutes = 5;
    if (minutes > 30) minutes = 30;
    int counter_max = 3000 + (minutes - 5) * (15000 - 3000) / (30 - 5);  /* 原版 CURVE_LINEAR 3000..15000 */
    p->launch_counter = 1800 + (int)(zen_now() % (unsigned)(counter_max - 1800 + 1));
}

static void plant_watered(ZenPotted *p, int drop_now) {
    int64_t now = zen_now();
    p->times_fed++;
    p->last_watered = now - (int)(now % 9);          /* 原版 RandRangeInt(0,8) 回拨 */
    if (p->age == ZEN_AGE_FULL && p->need == ZEN_NEED_NONE)
        p->need = ZEN_NEED_BUGSPRAY + (int)(now % 2);
    if (drop_now) zen_drop_coins(ZEN_COIN_KIND_SILVER, 1, p->x, p->y);
    zen.dirty = 1;
}

static void plant_fertilized(ZenPotted *p) {
    int64_t now = zen_now();
    /* v261 兜底：zen_get_need() 已经把封顶的株判成「无需求」，正常路径到不了
     * 这里；万一以后有人绕过 need 直接施肥，也不许在温室把蘑菇/水生顶过二阶段。
     * 拦下时不动 last_fertilized，免得搬到对应园子后还被「一小时冷却」挡一轮。 */
    if (p->age < ZEN_AGE_FULL && zen_grow_gate(p)) {
        p->need = ZEN_NEED_NONE;
        p->times_fed = 0;
        zen.dirty = 1;
        return;
    }
    p->last_fertilized = now;
    if (p->age < ZEN_AGE_FULL) p->age++;
    p->need = ZEN_NEED_NONE;
    p->times_fed = 0;
    if (p->garden == ZEN_GARDEN_AQUARIUM) {
        /* v197：水族馆施肥一次固定 3 个金币（用户口径），不走年龄阶梯。 */
        zen_drop_coins(ZEN_COIN_KIND_GOLD, 3, p->x, p->y);
    } else switch (p->age) {                                /* 原版升级掉币：小1金/中2金/全2钻 */
    case ZEN_AGE_SMALL:  zen_drop_coins(ZEN_COIN_KIND_GOLD, 1, p->x, p->y); break;
    case ZEN_AGE_MEDIUM: zen_drop_coins(ZEN_COIN_KIND_GOLD, 2, p->x, p->y); break;
    case ZEN_AGE_FULL:   zen_drop_coins(ZEN_COIN_KIND_DIAMOND, 2, p->x, p->y); break;
    default: break;
    }
    zen.dirty = 1;
}

static void plant_fulfill_need(ZenPotted *p) {
    p->last_fulfilled = zen_now();
    p->need = ZEN_NEED_NONE;
    p->times_fed = 0;
    zen_drop_coins(ZEN_COIN_KIND_GOLD, 1, p->x, p->y);
    if (zen_is_nocturnal(p->seed) || zen_is_aquatic(p->seed))
        zen_drop_coins(ZEN_COIN_KIND_GOLD, 2, p->x, p->y);   /* 原版夜间/水生额外 2 金 */
    zen.dirty = 1;
}

int zen_apply_water_deferred(int i) {
    ZenPotted *p = zen_slot(i);
    if (!p || zen_get_need(p) != ZEN_NEED_WATER) return 0;
    plant_watered(p, 0);
    return 1;
}

int zen_apply_tool(int i, int tool) {
    ZenPotted *p = zen_slot(i);
    if (!p) return 0;
    int need = zen_get_need(p);
    if (tool == ZEN_TOOL_CHOCOLATE) {
        if (p->age != ZEN_AGE_FULL || !was_need_fulfilled_today(p, zen_now()) || high_on_chocolate(p, zen_now()))
            return 0;                                /* 原版 PlantCanHaveChocolate */
        p->last_chocolate = zen_now();
        p->launch_counter = 60;
        zen.dirty = 1;
        return 1;
    }
    if (need == ZEN_NEED_WATER && tool == ZEN_TOOL_WATER)       { plant_watered(p, 1); return 1; }
    if (need == ZEN_NEED_FERTILIZER && tool == ZEN_TOOL_FERTILIZER) { plant_fertilized(p); return 1; }
    if ((need == ZEN_NEED_BUGSPRAY && tool == ZEN_TOOL_BUGSPRAY) ||
        (need == ZEN_NEED_PHONOGRAPH && tool == ZEN_TOOL_PHONOGRAPH)) { plant_fulfill_need(p); return 1; }
    return 0;
}

/* ---------- 生产（原版 PlantUpdateProduction：launchCounter 按 60Hz tick） ---------- */
void zen_tick(void) {
    int64_t now = zen_now();
    for (int i = 0; i < zen.count; i++) {
        ZenPotted *p = &zen.plants[i];
        if (p->garden != zen.garden) continue;
        if (p->age != ZEN_AGE_FULL || !was_need_fulfilled_today(p, now)) continue;
        p->launch_counter--;
        if (high_on_chocolate(p, now)) p->launch_counter--;   /* 巧克力双倍速度 */
        if (p->launch_counter <= 0) {
            set_launch_counter(p, now);
            int hit = (int)(zen_now() % 1000);
            int minutes = (int)((now - p->last_fulfilled) / 60);
            if (minutes < 5) minutes = 5;
            if (minutes > 30) minutes = 30;
            hit += (minutes - 5) * 80 / (30 - 5);             /* 原版 CURVE_LINEAR 0..80 */
            zen_drop_coins((hit < 100) ? ZEN_COIN_KIND_GOLD : ZEN_COIN_KIND_SILVER,
                           1, p->x, p->y);
            zen.dirty = 1;
        }
    }
}

/* ---------- 视觉状态（原版 UpdatePlantEffectState 的判定结果，供渲染层选贴图） ---------- */
int zen_effect_state(int i) {
    ZenPotted *p = zen_slot(i);
    if (!p) return ZEN_VIS_DRY;
    int64_t now = zen_now();
    int need = zen_get_need(p);
    if (need == ZEN_NEED_WATER) return ZEN_VIS_DRY;
    if (need == ZEN_NEED_NONE) {
        if (was_need_fulfilled_today(p, now)) return ZEN_VIS_HAPPY;
        if (zen_is_nocturnal(p->seed) && p->garden == ZEN_GARDEN_MAIN) return ZEN_VIS_SLEEPING;
        return ZEN_VIS_WATERED;
    }
    return ZEN_VIS_NEEDY;
}

/* ---------- 卖花（原版 GetPlantSellPrice） ---------- */
int zen_sell_price(const ZenPotted *cp) {
    ZenPotted *p = zen_slot((int)(cp - zen.plants));
    if (!p) return 0;
    switch (p->age) {
    case ZEN_AGE_SPROUT:  return 150;
    case ZEN_AGE_SMALL:   return 300;
    case ZEN_AGE_MEDIUM:  return 500;
    default: break;
    }
    if (zen_is_nocturnal(p->seed) || zen_is_aquatic(p->seed)) return 1000;
    return 800;
}

int zen_sell(int i) {
    ZenPotted *p = zen_slot(i);
    if (!p) return 0;
    int price = zen_sell_price(p);
    zen_remove(i);
    zen.earned_coins += price;
    return price;
}

/* ---------- 查询 ---------- */
int zen_plants_need_water(void) {
    for (int i = 0; i < zen.count; i++)
        if (zen_get_need(&zen.plants[i]) == ZEN_NEED_WATER) return 1;
    return 0;
}
int zen_count_needing_fertilizer(void) {
    int n = 0;
    for (int i = 0; i < zen.count; i++)
        if (zen_get_need(&zen.plants[i]) == ZEN_NEED_FERTILIZER) n++;
    return n;
}

/* Current garden schema; old layouts and coordinate migrations are unsupported. */
#include "../save_record.h"
static const char *s_save_path="";
void zen_set_save_path(const char *path){s_save_path=path?path:"";}
typedef struct {
 int garden,count,tree_height;
 int64_t snail_wake_until,snail_chocolate_until;
 ZenPotted plants[ZEN_MAX_PLANTS];
} ZenRecord;
#define ZEN_RECORD_MAGIC 0x314e455au
static int zen_record_snapshot(ZenRecord *out){
 if(zen.count<0 || zen.count>ZEN_MAX_PLANTS)return 0;
 memset(out,0,sizeof(*out));out->garden=zen.garden;out->count=zen.count;out->tree_height=zen.tree_height;
 out->snail_wake_until=zen.snail_wake_until;out->snail_chocolate_until=zen.snail_chocolate_until;
 memcpy(out->plants,zen.plants,(size_t)zen.count*sizeof(out->plants[0]));
 return 1;
}
int zen_save(void){
 ZenRecord s;if(!zen_record_snapshot(&s)||!save_record_write(s_save_path,ZEN_RECORD_MAGIC,&s,sizeof(s)))return 0;
 zen.dirty=0;return 1;
}
int zen_save_with_progress(const char *path,uint32_t magic,const void *progress,size_t bytes){
 ZenRecord s;if(!zen_record_snapshot(&s))return 0;
 if(!save_record_write_pair(path,magic,progress,bytes,s_save_path,ZEN_RECORD_MAGIC,&s,sizeof(s)))return 0;
 zen.dirty=0;return 1;
}
int zen_load(void){
 ZenRecord s;if(!save_record_read(s_save_path,ZEN_RECORD_MAGIC,&s,sizeof(s)))return 0;
 if(s.garden<0 || s.garden>3 || s.count<0 || s.count>ZEN_MAX_PLANTS || s.tree_height<0 || s.tree_height>1000000 || s.snail_wake_until<0 || s.snail_chocolate_until<0)return 0;
 for(int i=0;i<s.count;i++){
  const ZenPotted *p=&s.plants[i];
  if(p->seed<0 || p->seed>=TD_PLANT_COUNT || p->age<0 || p->age>ZEN_AGE_FULL || p->garden<0 || p->garden>3 || (p->facing_left!=0 && p->facing_left!=1))return 0;
  if(p->garden!=ZEN_GARDEN_WHEELBARROW){
   int n,found=0;const ZenGrid *grid=zen_grid_for(p->garden,&n);
   for(int j=0;j<n;j++)if(grid[j].gx==p->x && grid[j].gy==p->y){found=1;break;}
   if(!found)return 0;
  }
 }
 zen.garden=s.garden;zen.count=s.count;zen.tree_height=s.tree_height;
 zen.snail_wake_until=s.snail_wake_until;zen.snail_chocolate_until=s.snail_chocolate_until;
 memcpy(zen.plants,s.plants,sizeof(s.plants));zen.dirty=0;return 1;
}
