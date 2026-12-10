/* zen_garden.h —— 禅境花园独立模块（对外唯一入口）
 *
 * 规则来源：原版 PvZ PVZ-XPLAT-main/src/Lawn/ZenGarden.cpp（2484 行）逐函数转写，
 * 详见 docs-开发日志/禅境花园-移植审计-2026-11-05.md。杂交版本体没有这套玩法。
 *
 * 独立性约定（方便调试与整体移除）：
 *   - zen_model.c 不依赖 vita2d / psp2 / battle，可在 PC 上编译跑单测（pc/test_zen_model.c）。
 *   - 存档独立 zen.dat，不碰 progress.dat。
 *   - 场景壳 scene_zen.c 是唯一 Vita 侧入口；主菜单只加一个按钮 + app.h 一个枚举。
 *   - 金币奖励记在 zen_earned_coins，离开场景时由场景壳结算进 app.coins。
 */
#ifndef ZEN_GARDEN_H
#define ZEN_GARDEN_H

#include <stdint.h>
#include <stddef.h>

#define ZEN_MAX_PLANTS 32          /* 温室 8x4 满位（原版 MAX_POTTED_PLANTS） */
#define ZEN_GRID_W 8
#define ZEN_GRID_H 4

enum { ZEN_GARDEN_MAIN = 0, ZEN_GARDEN_MUSHROOM = 1, ZEN_GARDEN_WHEELBARROW = 2, ZEN_GARDEN_AQUARIUM = 3 };
enum { ZEN_AGE_SPROUT = 0, ZEN_AGE_SMALL = 1, ZEN_AGE_MEDIUM = 2, ZEN_AGE_FULL = 3 };
enum { ZEN_NEED_NONE = 0, ZEN_NEED_WATER = 1, ZEN_NEED_FERTILIZER = 2, ZEN_NEED_BUGSPRAY = 3, ZEN_NEED_PHONOGRAPH = 4 };
enum { ZEN_TOOL_WATER = 0, ZEN_TOOL_FERTILIZER = 1, ZEN_TOOL_BUGSPRAY = 2, ZEN_TOOL_PHONOGRAPH = 3, ZEN_TOOL_CHOCOLATE = 4, ZEN_TOOL_COUNT };

/* 视觉状态（原版 UpdatePlantEffectState 的判定结果，渲染层据此选贴图/气泡） */
enum { ZEN_VIS_DRY = 0, ZEN_VIS_WATERED = 1, ZEN_VIS_NEEDY = 2, ZEN_VIS_HAPPY = 3, ZEN_VIS_SLEEPING = 4 };

/* 金币面值（原版 PvZ：银 25 / 金 50 / 钻 100） */
#define ZEN_COIN_SILVER  25
#define ZEN_COIN_GOLD    50
#define ZEN_COIN_DIAMOND 100

/* v122：掉币种类（只影响外观与音效，面值仍由 ZEN_COIN_* 决定）。 */
enum { ZEN_COIN_KIND_SILVER = 0, ZEN_COIN_KIND_GOLD = 1, ZEN_COIN_KIND_DIAMOND = 2 };
#define ZEN_COIN_QUEUE 16          /* 未取走的掉币队列长度（满了退回直接入账） */

typedef struct {
    int seed;                     /* TD_PLANTS 下标（0 起） */
    int garden;                   /* ZEN_GARDEN_* */
    int x, y;                     /* 格坐标 */
    int64_t last_watered, last_fulfilled, last_fertilized, last_chocolate;
    int age;                      /* ZEN_AGE_* */
    int need;                     /* ZEN_NEED_* */
    int times_fed, feedings_per_grow;
    int launch_counter;           /* 生产倒计时（tick） */
    /* v163 朝向：0 = 朝右，1 = 朝左。
     * 烘焙页只有朝右一套，朝左由渲染层整幅镜像，不占额外素材。
     * v260：进盆那一刻由 zen_place() 随机定死（1/2 朝左、1/2 朝右），
     * 此后永不改变 —— 用户 2026-11-13 口径：不再允许点一下掰过来。
     * 朝向保存在当前用户的花园记录里。 */
    int facing_left;
} ZenPotted;

typedef struct {
    int garden;                   /* 当前花园 */
    ZenPotted plants[ZEN_MAX_PLANTS];
    int count;
    int64_t time_offset;          /* 调试：时间快进（秒） */
    int earned_coins;             /* 本会话累计金币，离开场景时结算 */
    int dirty;                    /* 有未保存改动 */
    int tree_height;              /* 智慧树已成长次数 */
    int64_t snail_wake_until, snail_chocolate_until;
} ZenState;

extern ZenState zen;

void zen_init(void);
void zen_set_time_source(int64_t (*fn)(void));   /* PC 测试注入假时钟；Vita 侧不调用 */
void zen_set_save_path(const char *path);        /* PC 测试改存档路径；默认 ux0:data/PVZH/zen.dat */
int  zen_save(void);
int zen_save_with_progress(const char *path,uint32_t magic,const void *progress,size_t bytes);
int  zen_load(void);              /* 1 = 读到合法存档 */
int64_t zen_now(void);
void zen_add_time_offset(int64_t seconds);   /* 调试时间快进 */

int  zen_place(int seed, int garden);        /* 返回盆栽下标，-1 = 满 */
/* v196：该花园还有没有空格（戴夫商店据此判断盆栽金盏花是否售罄）。 */
int  zen_has_room(int garden);
int  zen_remove(int i);                      /* 1 = 成功 */
/* v161 手套移栽：把第 i 株搬到本花园的另一个空格（原版 ZenGarden::MovePlant）。
 * 目标格必须为空 —— 原作 MovePlant 开头就断言 TOPPLANT_ANY == nullptr，
 * 所以不换位、不叠盆。1 = 成功；同格 / 越界 / 目标格有植物 / 不是当前花园 -> 0。 */
int  zen_move(int i, int gx, int gy);

/* ---- v265 独轮车（原版 GardenType::GARDEN_WHEELBARROW）------------------
 * 手套只能在同一个园子里搬（用户 2026-11-13 口径「手套不能跨越园区」），
 * 跨园必须走独轮车，流程照原版 ZenGarden.cpp：
 *   手套把植物拖到车图标上（zen_wheelbarrow_load）-> 切到目标园子 ->
 *   按住车图标把植物拖到空格（zen_move_to 落位）。
 * 原版一次只装一株（GetPottedPlantInWheelbarrow 返回第一株），这里照抄。
 * 车上的株 garden = ZEN_GARDEN_WHEELBARROW、x/y 无意义（原版置 0），
 * 不参与需求 / 生产 / 掉落（那些都按 p->garden == zen.garden 过滤）。
 * 存进 zen.dat 的 garden 字段仍是 0..3，当前格式保持此枚举约定。 */
int  zen_wheelbarrow_slot(void);   /* 车上的盆栽下标，-1 = 空车 */
int  zen_wheelbarrow_load(int i);  /* 把第 i 株装上车；1 = 成功，0 = 车上有株 / 无效 */

/* ---- v261 跨园搬运 ----------------------------------------------------
 * 原版 ZenGarden::MovePlant 只能在同一个园子里挪（手套拖放）。杂交版把战斗
 * 掉落的盆栽**一律塞进温室**（用户 2026-11-13 口径），而蘑菇要住蘑菇园、
 * 水生植物要住水族馆才会继续长 —— 所以补一条「放到指定园子」的落位接口。
 * 约束与 zen_place() 对齐：水族馆只收水生；目标格必须在那个园子的格表里
 * 且为空；独轮车没有格表，不收。年龄 / 需求 / 喂养计数 / 生产倒计时 /
 * 朝向全部沿用，只改归属园与坐标（原版 MovePlant 的语义）。
 * v265：这条现在只给**独轮车**用 —— 手套落位改回 zen_move()，只在本园。 */
int  zen_move_to(int i, int garden, int gx, int gy);
/* v261：按「指定园子」找格内盆栽 —— zen_find_at() 只看当前镜头所在园，
 * 跨园落位必须先在那个园子里找空格。 */
int  zen_find_at_in(int garden, int gx, int gy);
/* v261：这一株在它现在待的园子里还能不能继续长大。
 * 返回 0 = 能长；非 0 = 已封顶，返回值是「应该搬去的园子」
 * （ZEN_GARDEN_MUSHROOM / ZEN_GARDEN_AQUARIUM），供提示文案使用。
 * 规则（用户 2026-11-13）：蘑菇不住蘑菇园、水生植物不在水族馆 —— 幼苗期
 * 不受限，一旦长到二阶段（ZEN_AGE_SMALL）就停苗，直到搬进对应园子。 */
int  zen_grow_gate(const ZenPotted *p);
/* v260：zen_flip() 已删除 —— 朝向在 zen_place() 定死，不再提供任何
 * 翻转入口（用户口径：不能切换朝向）。 */
int  zen_find_at(int grid_x, int grid_y);    /* 当前花园格内盆栽，-1 = 空 */
int  zen_plants_need_water(void);            /* 主菜单气泡用 */
int  zen_count_needing_fertilizer(void);

int  zen_get_need(const ZenPotted *p);       /* 原版 GetPlantsNeed 逐行转写 */
void zen_refresh_needs(void);                /* 原版 UpdatePlantNeeds */
void zen_tick(void);                         /* 原版 PottedPlantUpdate 的生产部分 */

int  zen_apply_tool(int i, int tool);        /* 1 = 生效（工具与需求匹配） */
/* 更新浇水状态，但由场景在动画完成后发放银币。 */
int  zen_apply_water_deferred(int i);
int  zen_effect_state(int i);                /* ZEN_VIS_*，渲染层选贴图 */
int  zen_sell(int i);                        /* 返回售价并移除 */
int  zen_sell_price(const ZenPotted *p);

int  zen_is_nocturnal(int seed);
int  zen_is_aquatic(int seed);

/* ---- v122 实体掉币 ----------------------------------------------------
 * 原版 ZenGarden 的浇水/施肥/满足需求/生产都会在盆栽位置掉一枚硬币，玩家点
 * 一下才进钱包。移植版以前直接 `zen.earned_coins += ...`，钱凭空涨。
 * 现在 zen_model 只把「该掉什么币、掉在哪一格」压进队列，由场景壳
 * (scene_zen.c) 生成实体币；玩家点到后飞到钱袋，到达才真正记入
 * zen.earned_coins（钱袋 HUD 的余额同时跳增）。
 * 队列满（16 条）时退回直接入账，保证钱不会凭空消失。
 *
 *   zen_push_coin  压一条（kind = ZEN_COIN_KIND_*），1 = 入队
 *   zen_take_coin  取一条，1 = 取到（场景壳每帧 drain）
 *   zen_pending_coin_value  队列里还没被取走的面值总和（供单测/调试）
 *   zen_settle_pending      把队列里剩下的钱直接结算进 earned_coins
 */
int  zen_push_coin(int kind, int value, int gx, int gy);
int  zen_take_coin(int *kind, int *value, int *gx, int *gy);
int  zen_pending_coin_value(void);
void zen_settle_pending(void);

/* v125：场景壳的点击拾取事件计数（单调递增），供 app.c 取脉冲亮钱袋。 */
unsigned int zen_coin_pick_events(void);

/* 网格（原版三张 SpecialGridPlacement 表，800x600 原始坐标） */
typedef struct { int px, py, gx, gy; } ZenGrid;
const ZenGrid *zen_grid_table(int *count);   /* 按 zen.garden 选表 */
int zen_hit_grid(int px, int py, int *gx, int *gy);  /* 原版 80x85 命中盒 */

#endif
