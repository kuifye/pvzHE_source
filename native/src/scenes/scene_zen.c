#include "asset_path.h"
/* scene_zen.c —— 禅境花园场景（唯一 Vita 侧入口）
 *
 * 逻辑全部在 zen/zen_model.c（纯 C，可在 PC 单测）；本文件只做：
 *   背景 + 盆栽渲染（pot/sprout 条带、杂交版植物动画） + 原版工具条 + 触摸交互。
 *
 * 界面坐标来自 PC 原版 Board::GetZenButtonRect / Board::DrawZenButtons
 * （PVZ-XPLAT-main/src/Lawn/Board.cpp:1350 / :6985，800x600）：
 *   8 个 ShovelBank 槽，横坐标 = 序号 * 70，y = 0；图标相对槽的偏移逐条照抄；
 *   Next Garden 按钮 x = 566（60x60）。ZS/ZX 负责 800x600 -> 960x544 换算。
 *
 * 交互：点顶部工具（或出售）再点盆栽生效；Next / L1 / R1 切换温室-蘑菇园-水族馆；
 *       △ 换工具  ✕ 种调试株  □ 卖第一株  ○ 保存返回；左下角进入商店或主菜单。
 * v161 手套（第 6 个槽）：进移栽模式后按住一株拖动，目标格画半透明虚影，
 *       松手落位。目标格必须为空（原版 MovePlant 的断言语义）。
 * v265（用户 2026-11-13 口径，取代 v261 的「拿在手上」模型）：
 *   · **轻点一株什么也不做**，只有按住拖动才算数；
 *   · 手套**不能跨园**（原版 MovePlant 只认本园的格表）；
 *   · 跨园搬运走第 8 个槽的独轮车：手套把植物拖到车图标上装车 -> 切园 ->
 *     按住车图标把植物拖到空格放下（原版 GardenType::GARDEN_WHEELBARROW）；
 *   · 工具图标可以从工具栏**拖出来**：按住图标拖到盆栽上松手 = 直接对那株
 *     用这个工具（等价于「点工具再点盆栽」，少点一下）；
 *   · 工具槽的黄色选中框画在图标**下面**（v265 前框在最后画，会压住图标边角）。
 * v266（用户 2026-11-13）：温室里长过幼苗期的水生植物改用**水盆**渲染
 *   （原版 Pot.reanim 的 anim_waterplants 层），见 zen_draw_water_pot。
 * 存档在 app_init() 载入（主菜单水壶气泡要用），进入本场景不重置 zen 状态。
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <vita2d.h>
#include "app.h"
#include "debug_cheat.h"
#include "scene.h"
#include "input.h"
#include "ui.h"
#include "render.h"
#include "zen_garden.h"
#include "png_sprite_cache.h"
#include "texture_retire.h"
#include "plant_sprite.h"
#include "plant_behavior.h"        /* v163：复用 TD_SLOT_MOUNT_LIFT 的底座高度 */
#include "battle_shadow.h"         /* v254：复用战场那套脚底阴影（贴图/锚点/偏移） */
#include "shop_rules.h"
#include "orig/td_plant.h"
#include "rendering/coin_art.h"   /* v122：掉币用原版真素材（与战斗同一套） */
#include "rendering/coin_hud.h"   /* v122：飞向钱袋的终点/淡出时长 */
#include "audio/audio_sfx.h"      /* v122：CoinFall / CoinPick / Diamond */
#include "wisdom_dialogue_generated.h"

#define ZS (544.0f/600.0f)                       /* 800x600 原始坐标 -> PSV 960x544 */
#define ZX ((960.0f-800.0f*ZS)*0.5f)

/* ---- 原版工具条（800x600 坐标） ---- */
#define BTN_COUNT    8
#define SLOT_STEP   70.0f
#define SLOT_W      70.0f
#define SLOT_H      72.0f                        /* ShovelBank.png 高 */
#define NEXT_X     566.0f                        /* aButtonRect.mX 564 + DrawImage +2 */
#define NEXT_W      60.0f
#define SELL_TOOL   (-2)                         /* 第 7 个按钮：出售模式 */
#define GLOVE_TOOL  (-3)                         /* 第 6 个按钮：手套移栽模式 */
/* v161：手套拖动的落点虚影，与战场「种植预览」同一个 tint
 * （battle_render.c 的 PLANT_PREVIEW_TINT，白色 alpha 155），
 * 这样拿起-拖动-放下的手感和战场种植物一致。 */
#define GLOVE_GHOST_TINT RGBA8(255, 255, 255, 155)
/* v163：禅境的花盆直接复用战场那株 PlantPot（TD_SLOT_POT 的底座植物）。
 * 定义在宏区而不是渲染辅助那里，因为 zen_enter 的预取也要用它。 */
#define ZEN_POT_ART "PlantPot"
/* 右上状态/返回区（屏幕绝对坐标，不属于原版布局） */
#define STATUS_X   760.0f
#define STATUS_Y     8.0f
#define STATUS_W   190.0f
#define STATUS_H    54.0f

/* ---- v185：条带全部按原版 reanim 重烘（tools/export_zen_reanim_v2.py） ----
 * 帧数 = SetFramesForLayer 的窗口，不是整条 reanim 的长度：
 *   浇水 17（普通壶 anim_water 0..16）+ 17（金壶 anim_water_area 17..33）
 *   施肥 31 / 杀虫 26 / 留声机 37
 *   幼苗 10（出土）+ 8（开花）+ 21（带花待机）+ 21（无花待机）
 * 旧版把浇水整条 34 帧当一条动画（播到一半变金壶）、幼苗待机少一帧、
 * 而且没有无花版本；帧画布也没有旋转，壶/喇叭/施肥袋的零件是散的。 */
#define FR_WATERINGCAN      17
#define FR_WATERINGCAN_AREA 17
#define FR_FERTILIZER       31
#define FR_BUGSPRAY         26
#define FR_PHONOGRAPH       37
#define FR_SPROUT_GROW      10
#define FR_SPROUT_FLOWER     8
#define FR_SPROUT_IDLE      21
#define FR_SPROUT_IDLE_NF   21

/* 一条工具动画的烘焙参数。
 *   dx/dy  原版 MouseDownWithFeedingTool 里 AddReanimation 的落点（相对植物格左上角）
 *   ox/oy  reanim 原点 (0,0) 在帧画布内的像素位置（zen_v2/spec.json 的 origin）
 * 绘制时把 (0,0) 对到「格左上角 + (dx,dy)」，画布左上角再退回 (ox,oy)。 */
typedef struct {
    const char *path;
    int frames;
    float rate;      /* 原版 mAnimRate ≈ 每秒帧数（留声机 fps30 但 rate=20） */
    int dx, dy;
    int ox, oy;
} ZenToolArt;
static const ZenToolArt s_tool_art[ZEN_TOOL_COUNT] = {
    { "zen_v2/wateringcan.png",  FR_WATERINGCAN, 20.0f, 32,  0,  8, 71 },
    { "zen_v2/fertilizer.png",   FR_FERTILIZER,  20.0f,  0,  0,  0, 46 },
    { "zen_v2/bugspray.png",     FR_BUGSPRAY,    30.0f, 54,  0, 57,  8 },
    { "zen_v2/phonograph.png",   FR_PHONOGRAPH,  20.0f, 20, 34,  0,  4 },
    { NULL, 0, 0.0f, 0, 0, 0, 0 },
};
/* 原版 reanim 17..33：金水壶的 area 动画，已烘焙至 zen_v2。 */
static const ZenToolArt s_gold_water_art = {
    "zen_v2/wateringcan_area.png", FR_WATERINGCAN_AREA, 8.0f, 32, 0, 8, 71
};

/* 盆栽的落地与土面高度。
 * POT_SINK：整株盆栽再往下沉 15 屏幕像素，盆底才真正坐进草席（实测原锚点偏高）。
 * POT_MOUTH：战斗底座表查不到时，盆口距 base 的兜底高度（旧口径 34 设计像素）。
 * v185 起花盆和成株都走战场的 plant_render_draw（同一张尺寸表），幼苗按
 * reanim 的扎根线（SPR_FOOT）对到土面，所以这里只剩这两个常量。 */
#define POT_SINK       (15.0f)
#define POT_MOUTH      (34.0f * ZS)

/* v254：用户 2026-11-13「把禅境花园的植物和花盆都整体上移 21 个像素」，
 * v255 又「花盆再上移 4px」-> 合计 25。
 * 单位是**屏幕像素**（960x544 上量出来的），所以直接减在 *ZS 之后，
 * 不参与 800x600 -> 960x544 的换算。
 *
 * 只作用在「格子的落脚线」上：zen_cell_pos() 的 bottom 和 zen_cell_origin()
 * 的 top 各减一次，于是花盆、成株、幼苗、工具动画、手套虚影、需求气泡、
 * 掉币的落点全部跟着同一根基线走 —— 它们本来就都从这两个函数取坐标，
 * 不需要逐个改。命中盒（zen_hit_grid 的 80x85）留在原版坐标里不动，
 * 点击手感与原版一致。 */
#define ZEN_LAYOUT_LIFT 25.0f

/* ---------- v266 水盆（原版 Pot.reanim 的 anim_waterplants 层） ----------
 * 用户 2026-11-13：「水生植物二阶段后，如果还在温室里，他会被养在水盆里」。
 * 原版 ZenGarden.cpp::PlacePottedPlant 里主花园的盆永远是同一个 SEED_FLOWERPOT，
 * 只是按 Plant::IsAquatic(aSeedType) 把盆的动画层从 anim_zengarden 换成
 * anim_waterplants —— 陶盆换成盛水的陶盆，盆里植物的高度不变。
 * 蘑菇园 / 水族馆在原版里 needPot=false，压根没有盆，所以水盆只在温室出现。
 *
 * 素材 zen_v2/pot_water.png 由 tools/zen_reanim_lib 从原版 Pot.reanim 第
 * 26..38 帧（anim_waterplants 的 SetFramesForLayer 窗口）烘出：13 帧 / 4 页，
 * 画布 92x73 是这 13 帧的**紧包围盒**，且所有帧共用同一条底边（reanim y=73）。
 * 于是对齐规则和战场那套花盆完全一致 —— 底边坐在盆的落脚线 base、水平居中于 cx，
 * 换盆时不会看到跳动。 */
#define ZEN_WATER_POT_ART    "zen_v2/pot_water.png"
#define ZEN_WATER_POT_W      92.0f
#define ZEN_WATER_POT_H      73.0f
#define ZEN_WATER_POT_FRAMES 13

/* 这一盆该不该用水盆：**温室**里、已经长过幼苗期的水生植物。
 * 幼苗（ZEN_AGE_SPROUT）仍然是普通陶盆 —— 用户口径「幼苗阶段无所谓」。 */
static int zen_pot_is_water(const ZenPotted *p) {
    if (!p) return 0;
    if (p->garden != ZEN_GARDEN_MAIN) return 0;
    if (p->age < ZEN_AGE_SMALL) return 0;
    return zen_is_aquatic(p->seed);
}

/* 进场景 / 换园时把水盆那 4 页排进解码队列（有水生株才排，省页缓存）。 */
static void zen_water_pot_prefetch(void) {
    if (zen.garden != ZEN_GARDEN_MAIN) return;
    int need = 0;
    for (int i = 0; i < zen.count; i++)
        if (zen_pot_is_water(&zen.plants[i])) { need = 1; break; }
    if (!need) return;
    for (int f = 0; f < ZEN_WATER_POT_FRAMES; f += 4)
        png_sprite_page_request_ex(ZEN_WATER_POT_ART, ZEN_WATER_POT_FRAMES, f, 0);
}

/* v254：需求气泡相对植株的偏移（屏幕像素）。
 * 气泡贴图 50x50，指示尾巴在**左下角**。默认那档是「画在植株上方」，按 cx
 * 居中（bx = cx - 25*ZS）时尾巴尖落在花盆中轴左边，看着像在跟旁边那盆说话；
 * 右移 48 后尾巴尖正好压在植株本体上，气泡主体让到右上方。
 * 用户随后又要求「气泡下移 25px」（v255），于是再叠 ZEN_BUBBLE_DY。
 * 注意只作用于**默认档**：第一行（贴近顶部工具条）本来就改画在盆外侧
 * （bx = cx + 30*ZS、by = top + 8*ZS），那档不动，否则气泡会滑到右边
 * 相邻那盆的头顶 / 压住盆口。 */
#define ZEN_BUBBLE_DX   48.0f
#define ZEN_BUBBLE_DY   25.0f

/* 8 个按钮的图标路径与相对槽左上角的原版偏移 */
static const char *s_btn_icon[BTN_COUNT] = {
    "app0:assets/game/zen/icons/WateringCan.png",
    "app0:assets/game/zen/icons/Fertilizer.png",
    "app0:assets/game/zen/icons/bug_spray.png",
    "app0:assets/game/zen/icons/Phonograph.png",
    "app0:assets/game/zen/icons/chocolate.png",
    "app0:assets/game/zen/icons/Zen_GardenGlove.png",
    "app0:assets/game/zen/icons/Zen_MoneySign.png",
    "app0:assets/game/zen/icons/Zen_WheelBarrow.png" };
static const float s_btn_dx[BTN_COUNT] = { -2, -6,  0,  2,  6, -6, -5, -7 };
static const float s_btn_dy[BTN_COUNT] = { -6, -7, -1,  2,  4, -4, -4, -3 };

static const char *s_garden_name[4] = { "温室", "蘑菇园", "独轮车", "水族馆" };
/* 原版可切换的只有 3 个花园；WHEELBARROW(2) 是搬运状态，没有背景/网格表 */
/* -1 是智慧树视图，不写入旧有 garden 枚举或盆栽存档。 */
static const int s_garden_cycle[4] = {
    ZEN_GARDEN_MAIN, ZEN_GARDEN_MUSHROOM, ZEN_GARDEN_AQUARIUM, -1 };

static vita2d_texture *s_bg[4], *s_btn[BTN_COUNT], *s_slot, *s_next, *s_gold_can, *s_gold_reticle;
static int s_zen_ui_loaded;
static unsigned char s_bg_tried[4];
static vita2d_texture *s_bubble, *s_waterdrop, *s_need_icons, *s_shadow;
static int s_tool, s_elapsed_frames, s_seed_cursor, s_msg_tick;
static int s_anim_tool, s_anim_index, s_anim_frame;   /* 工具使用动画（进行中） */
static float s_anim_time;
static int s_anim_gold_water;
static vita2d_texture *s_navigation_button;
static vita2d_font *s_navigation_font;
static float s_gold_x=480.0f, s_gold_y=300.0f, s_gold_anim_x, s_gold_anim_y;
#define GOLD_WATER_RADIUS (90.0f * ZS)
static int s_tree_view, s_tree_image_stage;
static vita2d_texture *s_tree_image;
static vita2d_texture *s_tree_bubble;
static int s_tree_bubble_tried;
static float s_tree_action_time, s_tree_talk_time, s_tree_idle_time;
static int s_tree_action, s_tree_talk_id;
static const unsigned char s_tree_frames[51] = {
    8,11,7,7,7,6,10,7,7,7,7,9,6,6,7,7,7,9,7,7,7,6,9,7,7,7,
    7,7,7,7,7,6,8,7,7,9,4,4,4,4,4,9,4,4,8,4,4,4,3,10,9
};
static int s_water_reward_pending, s_water_reward_x, s_water_reward_y;
static int s_care_pending = -1;
static int s_grid_focus;
static vita2d_texture *s_grid_box, *s_grid_arrow;
#define CART_TOOL (-4)
/* v161 手套移栽：正在拖动的那株（-1 = 没在拖）、是否处于拖动中、
 * 以及当前手指所在的目标格。拖动刷格、抬起落位。
 * v265：轻点不再「拿起」—— 只有手指移到**别的格子**才把 s_glove_plant 填上。 */
static int s_glove_plant = -1;
static int s_glove_dragging;
static int s_glove_hover_gx = -1, s_glove_hover_gy = -1, s_glove_hover_ok;
/* v265：按下但还没拖起来的那一株（手指没离开原格就松手 = 什么也不做）。 */
static int s_glove_press_plant = -1;
static int s_glove_press_gx = -1, s_glove_press_gy = -1;   /* 按下时所在格 */
static int s_glove_press_x, s_glove_press_y;               /* 按下时的屏幕点 */
/* v265 工具图标拖出：按住的槽、是否已拖离工具栏、按下点（10px 阈值）。 */
static int s_tool_drag_slot = -1;
static int s_tool_drag_active;
static int s_tool_drag_px, s_tool_drag_py;
/* v265 独轮车：按住车上的植物往园子里拖（原版 CURSOR_TYPE_PLANT_FROM_WHEEL_BARROW）。 */
static int s_cart_drag;
static void glove_drop(void);   /* 定义在 zen_apply_at 之前；zen_switch_garden 先用 */
/* v195：花园是否已从戴夫商店买断，定义在 zen_cycle_index 下面。 */
static int zen_garden_unlocked(int garden);
static int s_demo_seeded;
void zen_profile_changed(int has_saved_garden) { s_demo_seeded=has_saved_garden; }
static char s_msg[128];

/* ---- v185 幼苗：原版 ZenGarden_sprout.reanim 的四个图层 --------------------
 * 原版 DrawPottedPlant：SPROUT 阶段一律画 SEED_SPROUT，只有
 * mSeedType == SEED_MARIGOLD 才走「带花」变化（VARIATION_NORMAL），其它植物
 * 用 VARIATION_SPROUT_NO_FLOWER。
 *   PlacePottedPlant 里再按 seed 调 SetFramesForLayer：
 *     金盏菊 -> "anim_idle"（18..38），其余 -> "anim_idle_noflower"（39..59）
 * 所以幼苗本来就有两版：**带花瓣的那株必然是金盏菊**，没花瓣的可能长成任何植物
 * —— 花瓣就是把结局提前告诉玩家。
 *
 * 出土/开花是一次性图层，长度都是 12fps 下的固定帧数；待机是循环。
 * 每株一根播放时钟（秒），种下时清零，之后一直走待机。
 * 注意：卖花会搬移 zen.plants 数组，下标会错位 —— 时钟是纯演出状态，
 * 错位最多让某株重播一次出土，不影响存档与玩法。 */
#define SPR_GROW_SEC   (FR_SPROUT_GROW   / 12.0f)
#define SPR_FLOWER_SEC (FR_SPROUT_FLOWER / 12.0f)
#define SPR_FOOT       71.0f     /* 帧画布顶到「扎根线」的高度（reanim 里苗根 y=71） */
static float s_sprout_t[ZEN_MAX_PLANTS];
/* 原版 PlantFertilized 会给植株一个 mStateCountdown = 100 的生长反馈
 * （期间 SetPlantAnimSpeed 加速 + FOLEY_PLANTGROW）。这里用一根 0.5 秒的
 * 「弹一下」代替：只放大不改帧，避免烘焙页跳帧。 */
static float s_grow_pop[ZEN_MAX_PLANTS];

static int zen_is_marigold(int seed) {
    if (seed < 0 || seed >= TD_PLANT_COUNT) return 0;
    const char *n = TD_PLANTS[seed].saveName;
    return n && strstr(n, "Marigold") != NULL;   /* PlantMarigold / PlantMarigoldG */
}

/* 种下（或换了一株）时从出土开始播 */
static void zen_sprout_restart(int i) {
    if (i >= 0 && i < ZEN_MAX_PLANTS) s_sprout_t[i] = 0.0f;
}

/* 卖花会让 zen.plants 前移一格（原版的数组搬移）。两根演出数组跟着搬，
 * 否则下标错位：卖掉第 2 株后，原第 3 株会重播一次出土。 */
static void zen_shift_fx(int removed) {
    if (removed < 0 || removed >= ZEN_MAX_PLANTS - 1) return;
    int n = ZEN_MAX_PLANTS - removed - 1;
    memmove(&s_sprout_t[removed], &s_sprout_t[removed + 1], sizeof(float) * (size_t)n);
    memmove(&s_grow_pop[removed], &s_grow_pop[removed + 1], sizeof(float) * (size_t)n);
    s_sprout_t[ZEN_MAX_PLANTS - 1] = 1e9f;    /* 新末尾当作「已在待机」 */
    s_grow_pop[ZEN_MAX_PLANTS - 1] = 0.0f;
}

/* ---- v122 实体掉币 ----
 * zen_model 的浇水/施肥/满足需求/生产不再直接加钱，而是把「掉什么币、掉在哪
 * 一格」压进队列（zen_take_coin）；这里把队列变成场上的真币：
 *   状态 0 = 落在草坪上待拾取；1 = 被点中，1 秒 cubic ease-out 飞向钱袋
 *   (CoinHUD 的 554,524)；2 = 到达入账后原地淡出 0.25 秒。
 * 数值只在到达那一刻写进 zen.earned_coins（app_coin_balance() 会把它算进
 * 钱袋余额，所以数字是「飞进袋子才跳」）。 */
#define ZEN_COIN_MAX 12
#define ZEN_COIN_LIFE 90.0f        /* 场上停留上限，防止堆一屏 */
typedef struct {
    int used, kind, value, state;
    float x, y, vy, life, t, x0, y0;
} ZenCoinDraw;
static ZenCoinDraw s_coins[ZEN_COIN_MAX];
/* 蜗牛使用原版 Stinky 动画；位置为场景坐标，状态时间存进 zen.dat。 */
static float s_snail_x, s_snail_y, s_snail_anim;
enum { SNAIL_SLEEP, SNAIL_WAKE, SNAIL_WALK, SNAIL_TURN, SNAIL_SLEEP_IN };
static int s_snail_state, s_snail_right;
static float s_snail_goal_x, s_snail_goal_y, s_snail_retarget;
static unsigned int s_coin_rng = 0x9E3779B9u;
/* v125：禅境点击拾取事件计数，app.c 用它取「本帧点了钱」脉冲。 */
static unsigned int s_coin_pick_events;

static void zen_cell_pos(int gx, int gy, float *cx, float *bottom);

static float zen_coin_rand(float a, float b) {
    s_coin_rng = s_coin_rng * 1664525u + 1013904223u;
    return a + (b - a) * (float)((s_coin_rng >> 16) & 0x7FFF) / 32767.0f;
}

static int zen_coin_art_kind(int kind) {
    if (kind == ZEN_COIN_KIND_GOLD) return COIN_ART_GOLD;
    if (kind == ZEN_COIN_KIND_DIAMOND) return COIN_ART_DIAMOND;
    return COIN_ART_SILVER;
}

static void zen_coin_spawn(int kind, int value, int gx, int gy) {
    float cx, bottom;
    zen_cell_pos(gx, gy, &cx, &bottom);
    if (cx <= 0.0f) { cx = 480.0f; bottom = 420.0f; }
    for (int i = 0; i < ZEN_COIN_MAX; i++) {
        ZenCoinDraw *c = &s_coins[i];
        if (c->used) continue;
        c->used = 1; c->kind = kind; c->value = value; c->state = 0;
        c->x = cx + zen_coin_rand(-14.0f, 14.0f);
        c->y = bottom - 18.0f;
        c->vy = -95.0f;
        c->life = ZEN_COIN_LIFE;
        c->t = 0.0f;
        audio_sfx_play("CoinFall");
        return;
    }
    /* 池满：直接入账，不吞钱。 */
    zen.earned_coins += value;
}

/* 把 zen_model 排队的掉币都变成实体。 */
/* v125：暴露拾取事件计数给 app.c（余额口径不变，仍走 zen.earned_coins）。 */
unsigned int zen_coin_pick_events(void) { return s_coin_pick_events; }

static void zen_coin_drain_queue(void) {
    int kind, value, gx, gy;
    while (zen_take_coin(&kind, &value, &gx, &gy))
        zen_coin_spawn(kind, value, gx, gy);
}

static void zen_coin_fly(ZenCoinDraw *c) {
    c->state = 1;
    c->t = 0.0f;
    c->x0 = c->x;
    c->y0 = c->y;
    s_coin_pick_events++;   /* v125：点击那一帧就通知钱袋 */
    audio_sfx_play(c->kind == ZEN_COIN_KIND_DIAMOND ? "Diamond" : "CoinPick");
}

static int zen_snail_present(void) {
    return zen.garden == ZEN_GARDEN_MAIN && app_shop_orig_owned_key("StinkySnail") > 0;
}

static void zen_snail_update(float dt) {
    if (!zen_snail_present()) return;
    int64_t now = zen_now();
    int awake = now < zen.snail_wake_until || now < zen.snail_chocolate_until;
    int chocolate = now < zen.snail_chocolate_until;
    float anim_rate = chocolate ? 12.0f : 6.0f;
    s_snail_anim += dt;
    if (s_snail_state == SNAIL_SLEEP) {
        if (awake) { s_snail_state = SNAIL_WAKE; s_snail_anim = 0; }
        return;
    }
    if (s_snail_state == SNAIL_WAKE) {
        if (s_snail_anim >= 15.0f / 6.0f) {
            s_snail_state = SNAIL_WALK; s_snail_anim = 0; s_snail_retarget = 0;
        }
        return;
    }
    if (s_snail_state == SNAIL_SLEEP_IN) {
        if (awake) { s_snail_state = SNAIL_WAKE; s_snail_anim = 0; }
        else if (s_snail_anim >= 19.0f / 6.0f) { s_snail_state = SNAIL_SLEEP; s_snail_anim = 0; }
        return;
    }
    if (s_snail_state == SNAIL_TURN) {
        if (s_snail_anim >= 8.0f / anim_rate) {
            s_snail_right = !s_snail_right; s_snail_state = SNAIL_WALK; s_snail_anim = 0;
        }
        return;
    }
    if (!awake && s_snail_y >= 461.0f * ZS) {
        if (s_snail_right) { s_snail_state = SNAIL_TURN; s_snail_anim = 0; }
        else { s_snail_state = SNAIL_SLEEP_IN; s_snail_anim = 0; }
        return;
    }
    int nearest = -1; float best = 1e30f;
    for (int i = 0; i < ZEN_COIN_MAX; ++i) {
        ZenCoinDraw *coin = &s_coins[i];
        if (!coin->used || coin->state != 0) continue;
        float dx = coin->x - s_snail_x, dy = coin->y - s_snail_y;
        float dist2 = dx * dx + dy * dy;
        if (dist2 < best) { best = dist2; nearest = i; }
    }
    if (!awake) { s_snail_goal_x = s_snail_x; s_snail_goal_y = 471.0f * ZS; }
    else if (nearest >= 0) {
        s_snail_goal_x = s_coins[nearest].x; s_snail_goal_y = s_coins[nearest].y;
    } else if ((s_snail_retarget -= dt) <= 0) {
        /* 原版无金币时在花盆周围游走。 */
        int k = zen.count > 0 ? (int)(zen_coin_rand(0, (float)zen.count)) % zen.count : -1;
        if (k >= 0 && zen.plants[k].garden == ZEN_GARDEN_MAIN) {
            zen_cell_pos(zen.plants[k].x, zen.plants[k].y, &s_snail_goal_x, &s_snail_goal_y);
        } else {
            s_snail_goal_x = zen_coin_rand(180.0f, 780.0f);
            s_snail_goal_y = zen_coin_rand(300.0f, 461.0f * ZS);
        }
        s_snail_retarget = 4.0f;
    }
    float dx = s_snail_goal_x - s_snail_x, dy = s_snail_goal_y - s_snail_y;
    if ((dx > 5.0f && !s_snail_right) || (dx < -5.0f && s_snail_right)) {
        s_snail_state = SNAIL_TURN; s_snail_anim = 0; return;
    }
    if (s_tool == ZEN_TOOL_CHOCOLATE && !chocolate) return;
    float dist = sqrtf(dx * dx + dy * dy);
    float speed = chocolate ? 85.0f : 42.0f;
    if (dist <= 18.0f || dist <= speed * dt) {
        if (awake && nearest >= 0) zen_coin_fly(&s_coins[nearest]);
        else s_snail_retarget = 0;
    } else {
        s_snail_x += dx / dist * speed * dt;
        s_snail_y += dy / dist * speed * dt;
    }
}

static int zen_snail_tap(int x, int y) {
    if (!zen_snail_present() || fabsf(x - s_snail_x) > 45.0f ||
        fabsf(y - s_snail_y) > 35.0f) return 0;
    int64_t now = zen_now();
    if (s_tool == ZEN_TOOL_CHOCOLATE) {
        if (app.chocolate <= 0 || now < zen.snail_chocolate_until) {
            audio_sfx_play("ShovelDeny"); return 1;
        }
        --app.chocolate;
        zen.snail_chocolate_until = now + 3600;
        app_save_progress();
    }
    zen.snail_wake_until = now + 180;
    zen.dirty = 1;
    zen_save();
    audio_sfx_play("Prize");
    return 1;
}

static void zen_coin_update(float dt) {
    for (int i = 0; i < ZEN_COIN_MAX; i++) {
        ZenCoinDraw *c = &s_coins[i];
        if (!c->used) continue;
        if (c->state == 2) {                       /* 到达后淡出 0.25s */
            c->t += dt / COIN_HUD_FADE_SEC;
            if (c->t >= 1.0f) c->used = 0;
            continue;
        }
        if (c->state == 1) {                       /* 飞向钱袋 1 秒 */
            c->t += dt / COIN_HUD_FLY_SEC;
            if (c->t > 1.0f) c->t = 1.0f;
            float u = 1.0f - c->t;
            float ease = 1.0f - u * u * u;
            c->x = c->x0 + (COIN_HUD_TARGET_X - c->x0) * ease;
            c->y = c->y0 + (COIN_HUD_TARGET_Y - c->y0) * ease;
            /* v125：入账与「钱飞进钱袋」同帧。cubic ease-out 在 t≈0.75
             * 币就贴到钱袋上了，旧实现死等 t=1，看着钱进去了、数字却
             * 还要再等 0.2~0.3 秒。改成进入钱袋命中区即入账并吸附终点。 */
            float adx = COIN_HUD_TARGET_X - c->x;
            float ady = COIN_HUD_TARGET_Y - c->y;
            if (c->t >= 1.0f ||
                adx * adx + ady * ady <= COIN_HUD_ARRIVE_R * COIN_HUD_ARRIVE_R) {
                c->x = COIN_HUD_TARGET_X;
                c->y = COIN_HUD_TARGET_Y;
                zen.earned_coins += c->value;
                c->state = 2;
                c->t = 0.0f;
            }
            continue;
        }
        /* 状态 0：落地前受重力，落到当前花园最低那盆的盆底平面后停住 */
        c->vy += 420.0f * dt;
        c->y += c->vy * dt;
        float floor_y = 430.0f;
        for (int k = 0; k < zen.count; k++) {
            ZenPotted *p = &zen.plants[k];
            if (p->garden != zen.garden) continue;
            float pcx, pbot;
            zen_cell_pos(p->x, p->y, &pcx, &pbot);
            if (pcx > 0.0f && (pbot + POT_SINK - 6.0f) > floor_y) floor_y = pbot + POT_SINK - 6.0f;
        }
        if (c->y >= floor_y) { c->y = floor_y; c->vy = 0.0f; }
        c->life -= dt;
        if (c->life <= 0.0f) c->used = 0;
    }
}

static int zen_coin_tap(int sx, int sy) {
    for (int i = 0; i < ZEN_COIN_MAX; i++) {
        ZenCoinDraw *c = &s_coins[i];
        if (!c->used || c->state != 0) continue;
        float dx = c->x - (float)sx, dy = c->y - (float)sy;
        if (dx * dx + dy * dy <= 30.0f * 30.0f) { zen_coin_fly(c); return 1; }
    }
    return 0;
}

static void zen_coin_draw(void) {
    for (int i = 0; i < ZEN_COIN_MAX; i++) {
        ZenCoinDraw *c = &s_coins[i];
        if (!c->used) continue;
        float alpha = (c->state == 2) ? (1.0f - c->t) : 1.0f;
        if (alpha < 0.0f) alpha = 0.0f;
        int art = zen_coin_art_kind(c->kind);
        if (!coin_art_draw(art, c->x, c->y, ZS, alpha, coin_art_time()))
            vita2d_draw_fill_circle(c->x, c->y, 8.0f * alpha + 1.0f,
                                    art == COIN_ART_DIAMOND ? RGBA8(120, 200, 255, (int)(255 * alpha))
                                                            : RGBA8(250, 210, 60, (int)(255 * alpha)));
    }
}

/* 离开场景时把还没点的币直接结算，避免玩家白丢钱。 */
static void zen_coin_settle_all(void) {
    zen_settle_pending();
    for (int i = 0; i < ZEN_COIN_MAX; i++) {
        ZenCoinDraw *c = &s_coins[i];
        if (!c->used) continue;
        if (c->state != 2) zen.earned_coins += c->value;
        c->used = 0;
    }
}

static void zen_load_assets(void) {
    if(s_zen_ui_loaded)return;
    s_zen_ui_loaded=1;
    /* The currently displayed garden background is loaded after zen_update
     * by zen_prepare_draw_resources(), not all three on entry. */
    for (int i = 0; i < BTN_COUNT; i++)
        s_btn[i] = asset_load_png((char *)s_btn_icon[i]);
    s_grid_box = asset_load_png("app0:assets/game/pick/GridFocus.png");
    s_grid_arrow = asset_load_png("app0:assets/game/pick/GridArrow.png");
    s_gold_can = asset_load_png("app0:assets/game/zen/icons/WateringCanGold.png");
    s_gold_reticle = asset_load_png("app0:assets/game/zen_v2/Zen_GoldToolReticle.png");
    s_navigation_button = asset_load_png("app0:assets/game/zen/icons/navigation_button.png");
    /* Shared global font; do not free it from the Zen scene. */
    s_navigation_font = pvz_font_fzjz();
    s_slot       = asset_load_png("app0:assets/game/zen/icons/ShovelBank.png");
    s_next       = asset_load_png("app0:assets/game/zen/icons/Zen_NextGarden.png");
    s_bubble     = asset_load_png("app0:assets/game/zen/icons/plantspeechbubble.png");
    s_waterdrop  = asset_load_png("app0:assets/game/zen/icons/waterdrop.png");
    s_need_icons = asset_load_png("app0:assets/game/zen/icons/zen_need_icons.png");
    /* v254：战场的脚底阴影贴图（S_CHAR_SHADOW，86x36 软边黑椭圆，alpha 峰值 128）。
     * 禅境不在战斗场景里，拿不到 spr(S_CHAR_SHADOW) 那张精灵表，直接按同一条
     * app0 路径加载；绘制参数全部复用 battle_shadow.h 的几何。 */
    s_shadow     = asset_load_png("app0:assets/game/char_shadow.png");
}

static void zen_seed_demo(void) {
    /* 调试用：没有存档时每个花园种一株发芽株（普通/蘑菇/水生各一）。 */
    int plain = -1, shroom = -1, aquatic = -1;
    for (int i = 0; i < TD_PLANT_COUNT; i++) {
        if (plain < 0 && !zen_is_nocturnal(i) && !zen_is_aquatic(i)) plain = i;
        if (shroom < 0 && zen_is_nocturnal(i)) shroom = i;
        if (aquatic < 0 && zen_is_aquatic(i)) aquatic = i;
    }
    if (plain >= 0) zen_sprout_restart(zen_place(plain, ZEN_GARDEN_MAIN));
    if (shroom >= 0) zen_sprout_restart(zen_place(shroom, ZEN_GARDEN_MUSHROOM));
    if (aquatic >= 0) zen_sprout_restart(zen_place(aquatic, ZEN_GARDEN_AQUARIUM));
    snprintf(s_msg, sizeof(s_msg), "调试存档为空：已种 3 株发芽株（温室/蘑菇园/水族馆）");
}

void zen_enter(void) {
    zen_load_assets();
    /* 存档已在 app_init() 载入；此处绝不能调 zen_init()，否则清空盆栽/金币 */
    if (zen.garden != ZEN_GARDEN_MAIN && zen.garden != ZEN_GARDEN_MUSHROOM &&
        zen.garden != ZEN_GARDEN_AQUARIUM) zen.garden = ZEN_GARDEN_MAIN;  /* 场景只显示可进入的园区 */
    /* v195：蘑菇园 / 水族园要在戴夫商店买过才进得去，切换用户或园区权限后检查当前入口。 */
    if (zen.garden != ZEN_GARDEN_MAIN && !zen_garden_unlocked(zen.garden)) zen.garden = ZEN_GARDEN_MAIN;
    zen_refresh_needs();
    /* v185：进场景时，存档里已有的幼苗直接进待机（不重播出土）；
     * 本次新种的（zen_seed_demo）随后由 zen_sprout_restart 清零重播。 */
    for (int i = 0; i < ZEN_MAX_PLANTS; i++) s_sprout_t[i] = 1e9f;
    if (debug_access_allowed() && zen.count == 0 && !s_demo_seeded) {
        zen_seed_demo(); zen_save(); s_demo_seeded = 1;
    }
    /* v163：花盆和植株都用植物页（异步解码），进场景先把当前花园的页排进队列，
     * 免得第一帧是空盆、隔几帧才「长出来」。v185 起幼苗和工具条带也要预热。 */
    plant_sprite_prefetch(ZEN_POT_ART, 0);
    zen_water_pot_prefetch();            /* v266：水盆 4 页 */
    for (int i = 0; i < zen.count; i++)
        if (zen.plants[i].garden == zen.garden)
            plant_sprite_prefetch(TD_PLANTS[zen.plants[i].seed].saveName, 0);
    png_sprite_page_request_ex("zen_v2/sprout_idle.png", FR_SPROUT_IDLE, 0, 0);
    png_sprite_page_request_ex("zen_v2/sprout_idle_noflower.png", FR_SPROUT_IDLE_NF, 0, 0);
    for (int t = 0; t < ZEN_TOOL_COUNT; t++)
        if (s_tool_art[t].path)
            png_sprite_page_request_ex(s_tool_art[t].path, s_tool_art[t].frames, 0, 0);
    png_sprite_page_request_ex(s_gold_water_art.path, s_gold_water_art.frames, 0, 0);
    s_tool = -1; s_elapsed_frames = 0; s_msg_tick = 0;
    s_anim_tool = -1; s_anim_index = -1; s_anim_frame = 0; s_anim_time = 0.0f;
    s_water_reward_pending = 0;
    s_care_pending = -1;
    s_grid_focus = 0;
    s_anim_gold_water = 0;
    s_tree_view = 0;
    s_glove_plant = -1; s_glove_dragging = 0;          /* v161 */
    s_glove_hover_gx = s_glove_hover_gy = -1; s_glove_hover_ok = 0;
    s_glove_press_plant = -1; s_glove_press_gx = s_glove_press_gy = -1;  /* v265 */
    s_glove_press_x = s_glove_press_y = 0;                               /* v265 */
    s_tool_drag_slot = -1; s_tool_drag_active = 0;                       /* v265 */
    s_cart_drag = 0;                                                     /* v265 */
    s_seed_cursor = 0;
    s_msg[0] = 0;
    memset(s_coins, 0, sizeof(s_coins));   /* v122：进场清空上一轮的掉币 */
    s_snail_x = 480.0f; s_snail_y = 440.0f; s_snail_anim = 0.0f;
    s_snail_state = (zen_now() < zen.snail_wake_until || zen_now() < zen.snail_chocolate_until) ? SNAIL_WALK : SNAIL_SLEEP;
    s_snail_right = 0; s_snail_retarget = 0;
    png_sprite_page_request_ex("zen_v2/stinky_crawl.png", 16, 0, 0);
    png_sprite_page_request_ex("zen_v2/stinky_out.png", 15, 0, 0);
    png_sprite_page_request_ex("zen_v2/stinky_in.png", 19, 0, 0);
    png_sprite_page_request_ex("zen_v2/stinky_turn.png", 8, 0, 0);
    png_sprite_page_request_ex("zen_v2/stinky_idle.png", 13, 0, 0);
    png_sprite_page_request_ex("zen_v2/stinky_sleep_z.png", 17, 0, 0);
}

/* 找一株可演示的发芽/待浇水植物给 ✕ 与卖花用 */
static int zen_demo_seed(void) {
    for (int k = 0; k < TD_PLANT_COUNT; k++) {
        int i = (s_seed_cursor + k) % TD_PLANT_COUNT;
        if (!zen_is_aquatic(i) || zen.garden == ZEN_GARDEN_AQUARIUM) {
            s_seed_cursor = (i + 1) % TD_PLANT_COUNT;   /* 每次换一株，方便调试各种植物 */
            return i;
        }
    }
    return 0;
}

static int zen_cycle_index(int garden) {
    for (int i = 0; i < 4; i++) if (s_garden_cycle[i] == garden) return i;
    return 0;
}

/* v195：蘑菇园 / 水族园是原版戴夫商店的买断货（Store_MushroomGardenIcon）。
 * v196：没买过就等于不存在 —— 不出现在切换顺序里，也不画切换按钮，
 *       玩家看不到任何「未解锁」的字样。温室永远开放。 */
static int zen_garden_unlocked(int garden) {
    if (garden == -1) return app_shop_orig_owned_key("TreeOfWisdom") > 0;
    if (garden == ZEN_GARDEN_MUSHROOM) return app_shop_orig_owned_key("MushroomGarden") > 0;
    if (garden == ZEN_GARDEN_AQUARIUM) return app_shop_orig_owned_key("AquariumGarden") > 0;
    return 1;
}

/* 当前可去的园子数量：只有温室时说明还没买任何园子。 */
static int zen_garden_count(void) {
    int n = 0;
    for (int i = 0; i < 4; i++) if (zen_garden_unlocked(s_garden_cycle[i])) n++;
    return n;
}

static void zen_switch_garden(int dir) {
    /* v196：只有温室可去时，连切换这件事都不存在（不弹任何提示）。 */
    if (zen_garden_count() <= 1) return;
    int k = zen_cycle_index(s_tree_view ? -1 : zen.garden);
    for (int step = 0; step < 4; step++) {
        k = (k + dir + 4) % 4;
        if (zen_garden_unlocked(s_garden_cycle[k])) break;
    }
    if (s_tree_view && s_garden_cycle[k] == -1) return;
    if (!s_tree_view && s_garden_cycle[k] == zen.garden) return;
    if (s_garden_cycle[k] == -1) {
        s_tree_view = 1; s_tool = -1; s_anim_tool = -1;
        s_tree_action = 0; s_tree_action_time = 0; s_tree_talk_time = 0;
        s_tree_idle_time = 8.0f;
        png_sprite_page_request_ex("zen_v2/wisdom_treefood.png", 31, 0, 0);
        glove_drop();
        return;
    }
    s_tree_view = 0;
    zen.garden = s_garden_cycle[k];
    /* v197：换园子立刻把新园子的植物页和花盆页排进队列 —— 否则头几帧
     * 花盆和植株都还在解码，看起来像空盆。 */
    plant_sprite_prefetch(ZEN_POT_ART, 0);
    zen_water_pot_prefetch();            /* v266：水盆 4 页 */
    for (int i = 0; i < zen.count; i++)
        if (zen.plants[i].garden == zen.garden)
            plant_sprite_prefetch(TD_PLANTS[zen.plants[i].seed].saveName, 0);
    zen_refresh_needs();
    s_anim_tool = -1;
    /* v265：手套只在本园生效，切园一律放手（跨园必须走独轮车 —— 用户口径
     * 「手套不能跨越园区」）。v261 的「手上拿着植物跟着切园」已删除。 */
    glove_drop();
    s_tool = -1;
    s_cart_drag = 0;
    s_tool_drag_slot = -1;
    s_tool_drag_active = 0;
    snprintf(s_msg, sizeof(s_msg), "进入 %s", s_garden_name[zen.garden]);
    s_msg_tick = 90;
}

/* ---------- v161 手套移栽 ----------
 * 对应原版禅境花园的 CursorType::CURSOR_TYPE_PLANT_FROM_GLOVE：
 *   点手套进模式 -> 按在一株上拿起（mGlovePlantID）-> 拖动 -> 放到空格（MovePlant）。
 * 移植版的触摸层给了 tap（按下）/ touch_x,y（按住位置）/ tap_released（抬起），
 * 正好对上「按下拿起、拖动刷格、松手落位」。 */
static void glove_drop(void) {
    s_glove_plant = -1;
    s_glove_dragging = 0;
    s_glove_hover_ok = 0;
    s_glove_press_plant = -1;    /* v265：按下还没拖起来的那株也一起清掉 */
}

/* 屏幕坐标 -> 原版 800x600 格坐标；不在任何格子内返回 0 */
static int glove_grid_at(int sx, int sy, int *gx, int *gy) {
    int qx = (int)((sx - ZX) / ZS), qy = (int)(sy / ZS);
    return zen_hit_grid(qx, qy, gx, gy);
}

/* v265：命中了第几个工具槽？-1 = 不在工具栏上。手套落位用它判断「装车」。 */
static int zen_toolbar_available(int slot);
static float zen_toolbar_x(int slot) {
    int visible=0;
    for(int i=0;i<slot;++i) if(zen_toolbar_available(i)) ++visible;
    return ZX + visible*SLOT_STEP*ZS;
}

static int zen_hit_slot(int sx, int sy) {
    for (int i = 0; i < BTN_COUNT; i++) {
        if(!zen_toolbar_available(i)) continue;
        float bx = zen_toolbar_x(i);
        if (ui_hit_rect(sx, sy, bx, 0, SLOT_W * ZS, SLOT_H * ZS)) return i;
    }
    return -1;
}

/* v265 按下：**只记录**，不动任何状态。手指移到别的格子才算真的拖起来
 * （见 glove_start_drag）—— 用户口径「轻点一株没用，拖放才行」。 */
static int glove_press_at(int sx, int sy) {
    int gx, gy;
    if (!glove_grid_at(sx, sy, &gx, &gy)) return 0;
    int idx = zen_find_at(gx, gy);
    if (idx < 0) return 0;                 /* 点空格：当没点 */
    s_glove_press_plant = idx;
    s_glove_press_gx = gx;
    s_glove_press_gy = gy;
    s_glove_press_x = sx;
    s_glove_press_y = sy;
    return 1;
}

/* v265：手指离开按下那一格 -> 正式拿起。轻点（一直没换格）走不到这里。
 * 判据两条，任一成立即算拖动：
 *   ① 指尖落到了**另一个合法的格子**；
 *   ② 指尖已经离开格表（比如直接被拖到顶部工具栏 / 手推车上），
 *      且相对按下点位移超过 18px —— 一帧跨过好几格时采样可能全落在格表外，
 *      只按 ① 判会漏掉「一口气拖到手推车上」这个动作。
 * 仍在原格里小幅移动（<18px）不算拖动，避免手指一抖就「拿起」。 */
static void glove_start_drag(int tx, int ty) {
    if (s_glove_press_plant < 0 || s_glove_plant >= 0) return;
    int gx, gy;
    int over = glove_grid_at(tx, ty, &gx, &gy);
    if (over && gx == s_glove_press_gx && gy == s_glove_press_gy) return;
    if (!over) {
        int dx = tx - s_glove_press_x, dy = ty - s_glove_press_y;
        if (dx * dx + dy * dy < 324) return;      /* 18px */
    }
    s_glove_plant = s_glove_press_plant;
    s_glove_press_plant = -1;
    s_glove_dragging = 1;
    s_glove_hover_gx = over ? gx : -1;
    s_glove_hover_gy = over ? gy : -1;
    s_glove_hover_ok = 0;                  /* 目标格每帧重算，见 zen_update */
    audio_sfx_play("PacketPick");          /* 原版拿起播 SOUND_TAP */
    int gate = zen_grow_gate(&zen.plants[s_glove_plant]);
    if (gate)
        snprintf(s_msg, sizeof(s_msg), "%s：拖到空格松手，或拖到手推车上装车（要去%s）",
                 TD_PLANTS[zen.plants[s_glove_plant].seed].cnName, s_garden_name[gate]);
    else
        snprintf(s_msg, sizeof(s_msg), "%s：拖到空格松手",
                 TD_PLANTS[zen.plants[s_glove_plant].seed].cnName);
    s_msg_tick = 150;
}

/* v265 抬起：拖到哪就放到哪。
 *   松手在独轮车图标上 = 装车（原版 MouseDownWithEmptyWheelBarrow）；
 *   松手在空格   = 本园落位（zen_move 只看当前园的格表，所以**跨不了园**）；
 *   松手在别处 / 格被占 / 水族馆拒收 = 当作没动，植物留在原处。
 * 手套模式保留，可以接着搬下一株。 */
static void glove_release_at(int sx, int sy) {
    if (s_glove_plant < 0) { s_glove_dragging = 0; return; }
    int idx = s_glove_plant;
    s_glove_dragging = 0;
    s_glove_hover_ok = 0;
    ZenPotted *p = &zen.plants[idx];
    const char *name = TD_PLANTS[p->seed].cnName;
    /* 装车：原版要求手套光标 + 独轮车按钮 + 车上没有别的株。 */
    if (zen_hit_slot(sx, sy) == 7) {
        if (!app_shop_orig_owned_key("WheelBarrow")) {
            snprintf(s_msg, sizeof(s_msg), "还没有手推车（戴夫商店）");
        } else if (zen_wheelbarrow_slot() >= 0) {
            snprintf(s_msg, sizeof(s_msg), "手推车上已经有一株了：先把它放下");
            audio_sfx_play("ShovelDeny");
        } else if (zen_wheelbarrow_load(idx)) {
            plant_sprite_prefetch(TD_PLANTS[p->seed].saveName, 0);
            snprintf(s_msg, sizeof(s_msg), "%s 已装上手推车：切园后按住车图标拖到空格", name);
            audio_sfx_play("Plant");
        } else {
            snprintf(s_msg, sizeof(s_msg), "%s 装不上手推车", name);
            audio_sfx_play("ShovelDeny");
        }
        s_msg_tick = 180;
        glove_drop();
        return;
    }
    int gx, gy;
    if (!glove_grid_at(sx, sy, &gx, &gy) || (gx == p->x && gy == p->y)) {
        snprintf(s_msg, sizeof(s_msg), "%s 放回原处", name);
        s_msg_tick = 120;
        glove_drop();
        return;
    }
    if (zen_find_at(gx, gy) >= 0) {            /* 原作不允许叠放 */
        snprintf(s_msg, sizeof(s_msg), "那一格已经有植物了");
        s_msg_tick = 150;
        audio_sfx_play("ShovelDeny");
        glove_drop();
        return;
    }
    if (zen.garden == ZEN_GARDEN_AQUARIUM && !zen_is_aquatic(p->seed)) {
        snprintf(s_msg, sizeof(s_msg), "水族馆只能放水生植物");
        s_msg_tick = 150;
        audio_sfx_play("ShovelDeny");
        glove_drop();
        return;
    }
    if (zen_move(idx, gx, gy)) {               /* 只在本园；跨园用独轮车 */
        int gate = zen_grow_gate(&zen.plants[idx]);
        if (gate)
            snprintf(s_msg, sizeof(s_msg), "%s 已搬到新位置（要继续长得搬去%s）",
                     name, s_garden_name[gate]);
        else
            snprintf(s_msg, sizeof(s_msg), "%s 已搬到新位置", name);
        s_msg_tick = 150;
        audio_sfx_play("Plant");               /* 原版落位播 FOLEY_DROP */
        zen_refresh_needs();
    } else {
        snprintf(s_msg, sizeof(s_msg), "%s 移不过去", name);
        s_msg_tick = 120;
        audio_sfx_play("ShovelDeny");
    }
    glove_drop();
}

static int zen_tool_available(int tool) {
    if (tool == ZEN_TOOL_FERTILIZER) return app_shop_orig_owned_key("Fertilizer") > 0;
    if (tool == ZEN_TOOL_BUGSPRAY) return app_shop_orig_owned_key("BugSpray") > 0;
    if (tool == ZEN_TOOL_PHONOGRAPH) return app_shop_orig_owned_key("Phonograph") > 0;
    if (tool == ZEN_TOOL_CHOCOLATE) return app.chocolate > 0;
    if (tool == GLOVE_TOOL) return app_shop_orig_owned_key("GardeningGlove") > 0;
    return 1;
}
static int zen_toolbar_available(int slot) {
    if (slot == ZEN_TOOL_FERTILIZER) return (app.shop_features & SHOP_EVER_FERTILIZER) || zen_tool_available(slot);
    if (slot == ZEN_TOOL_BUGSPRAY) return (app.shop_features & SHOP_EVER_BUGSPRAY) || zen_tool_available(slot);
    if (slot >= 0 && slot < ZEN_TOOL_COUNT) return zen_tool_available(slot);
    if (slot == 5) return zen_tool_available(GLOVE_TOOL);
    if (slot == 7) return app_shop_orig_owned_key("WheelBarrow") > 0;
    return 1; /* water and sell do not require a shop purchase */
}
static void zen_consume_shop_tool(const char *key) {
    int idx=shop_orig_key_index(key);
    if (idx>=0 && idx<APP_SHOP_ORIG_MAX && app.shop_orig_owned[idx]>0) {
        if (!strcmp(key,"Fertilizer")) app.shop_features |= SHOP_EVER_FERTILIZER;
        if (!strcmp(key,"BugSpray")) app.shop_features |= SHOP_EVER_BUGSPRAY;
        --app.shop_orig_owned[idx]; app_save_progress();
    }
}

static void zen_apply_at(int plant_index) {
    if (plant_index < 0) return;
    if (s_glove_plant >= 0) glove_drop();   /* v161：卖花会搬移数组，先把手上那株放回 */
    if (s_tool == SELL_TOOL) {
        const char *name = TD_PLANTS[zen.plants[plant_index].seed].cnName;
        int price = zen_sell(plant_index);
        zen_shift_fx(plant_index);
        snprintf(s_msg, sizeof(s_msg), "卖出 %s：+%d 金币", name, price);
        s_msg_tick = 180;
        zen_refresh_needs();
        return;
    }
    /* v260：空手点盆栽不再有任何反应。原先这里会把植物掰向另一边
     * （v163 的验证交互），用户 2026-11-13 要求朝向永久化（进盆即定、
     * 不能切换），所以整段删掉；空手点当没点。 */
    if (s_tool < 0) return;
    if (!zen_tool_available(s_tool)) return;
    if ((s_tool == ZEN_TOOL_BUGSPRAY && zen_get_need(&zen.plants[plant_index]) == ZEN_NEED_BUGSPRAY) ||
        (s_tool == ZEN_TOOL_PHONOGRAPH && zen_get_need(&zen.plants[plant_index]) == ZEN_NEED_PHONOGRAPH)) {
        s_care_pending = plant_index;
        s_anim_tool = s_tool;
        s_anim_index = plant_index;
        s_anim_frame = 0;
        s_anim_time = 0.0f;
        audio_sfx_play("Prize");
        return;
    }
    if (s_tool == ZEN_TOOL_FERTILIZER) {
        if (zen_get_need(&zen.plants[plant_index]) != ZEN_NEED_FERTILIZER) {
            /* v261：温室里的蘑菇/水生到二阶段就长不动了，别让玩家以为是施肥没点中。 */
            int gate = zen_grow_gate(&zen.plants[plant_index]);
            if (gate) {
                snprintf(s_msg, sizeof(s_msg), "%s 要搬到%s才会继续长",
                         TD_PLANTS[zen.plants[plant_index].seed].cnName, s_garden_name[gate]);
                s_msg_tick = 150;
            }
            return;
        }
        s_care_pending = plant_index;
        s_anim_tool = s_tool; s_anim_index = plant_index; s_anim_frame = 0; s_anim_time = 0.0f;
        audio_sfx_play("PlantfoodApply");
        return;
    }
    if (s_tool == ZEN_TOOL_CHOCOLATE && app.chocolate <= 0) {
        /* v201：巧克力从"无限工具"改成消耗道具（原版 ZenGarden 里浇水/施肥/
         * 杀虫/留声机是无限制工具，唯独巧克力是有限道具）。获取途径：
         * 战斗里僵尸死亡小概率掉落，见 gameplay/loot_table.c。 */
        snprintf(s_msg, sizeof(s_msg), "没有巧克力了（战斗掉落可获得）");
        s_msg_tick = 150;
        audio_sfx_play("ShovelDeny");
        return;
    }
    if ((s_tool == ZEN_TOOL_WATER ? zen_apply_water_deferred(plant_index)
                                 : zen_apply_tool(plant_index, s_tool))) {
        if (s_tool == ZEN_TOOL_WATER) {
            s_anim_gold_water = app_shop_orig_owned_key("GoldWateringCan") > 0;
            s_water_reward_pending = 1;
            s_water_reward_x = zen.plants[plant_index].x;
            s_water_reward_y = zen.plants[plant_index].y;
        }
        /* v201：巧克力用掉一个少一个（只有 zen_apply_tool 成功才扣，
         * 点在不缺光照的植物上不会白白消耗库存）。 */
        if (s_tool == ZEN_TOOL_BUGSPRAY) zen_consume_shop_tool("BugSpray");
        if (s_tool == ZEN_TOOL_CHOCOLATE && app.chocolate > 0) {
            app.chocolate--;
            app_save_progress();
        }
        /* 巧克力没有条带动画；其余工具播放一次使用动画 */
        if (s_tool >= 0 && s_tool < ZEN_TOOL_COUNT && s_tool_art[s_tool].path) {
            s_anim_tool = s_tool; s_anim_index = plant_index;
            s_anim_frame = 0; s_anim_time = 0.0f;
        }
        if (plant_index >= 0 && plant_index < ZEN_MAX_PLANTS && s_tool == ZEN_TOOL_FERTILIZER)
            s_grow_pop[plant_index] = 1.0f;          /* 升级时弹一下 */
        /* 原版各工具的 Foley：浇水 FOLEY_WATERING / 施肥 FOLEY_PLANTGROW /
         * 满足需求与巧克力 FOLEY_PRIZE。音效表里对应 PlantWater / PlantfoodApply / Prize。 */
        if (s_tool == ZEN_TOOL_WATER)            audio_sfx_play("PlantWater");
        else if (s_tool == ZEN_TOOL_FERTILIZER)  audio_sfx_play("PlantfoodApply");
        else                                     audio_sfx_play("Prize");
        zen_refresh_needs();
        ZenPotted *p = &zen.plants[plant_index];
        /* v201：巧克力顺手报一下剩余数量，玩家不用猜库存。 */
        if (s_tool == ZEN_TOOL_CHOCOLATE)
            snprintf(s_msg, sizeof(s_msg), "巧克力用于 %s（剩 %d 个）",
                     TD_PLANTS[p->seed].cnName, app.chocolate);
        else
            snprintf(s_msg, sizeof(s_msg), "%s 用于 %s（%s）",
                     s_tool < 4 ? "工具" : "巧克力", TD_PLANTS[p->seed].cnName,
                     p->age == ZEN_AGE_FULL ? "成株" : p->age == ZEN_AGE_MEDIUM ? "中株" :
                     p->age == ZEN_AGE_SMALL ? "小株" : "发芽");
        s_msg_tick = 180;
    } else {
        snprintf(s_msg, sizeof(s_msg), "该植物现在不需要这个工具");
        s_msg_tick = 120;
    }
}

/* v265 独轮车放下（原版 MouseDownWithFullWheelBarrow）：按住车图标拖到空格松手。
 * 水族馆只收水生；目标格必须空着；放不下就留在车上。跨园搬运就靠这一步。 */
static void cart_release_at(int sx, int sy) {
    s_cart_drag = 0;
    int idx = zen_wheelbarrow_slot();
    if (idx < 0) return;
    ZenPotted *p = &zen.plants[idx];
    const char *name = TD_PLANTS[p->seed].cnName;
    int gx, gy;
    if (!glove_grid_at(sx, sy, &gx, &gy) || zen_find_at(gx, gy) >= 0) {
        snprintf(s_msg, sizeof(s_msg), "%s 还在手推车里：拖到空格放下", name);
        s_msg_tick = 150;
        return;
    }
    if (zen.garden == ZEN_GARDEN_AQUARIUM && !zen_is_aquatic(p->seed)) {
        snprintf(s_msg, sizeof(s_msg), "水族馆只能放水生植物（%s 留在车上）", name);
        s_msg_tick = 150;
        audio_sfx_play("ShovelDeny");
        return;
    }
    if (zen_move_to(idx, zen.garden, gx, gy)) {
        int gate = zen_grow_gate(&zen.plants[idx]);
        if (gate)
            snprintf(s_msg, sizeof(s_msg), "%s 已放入%s（要继续长得搬去%s）",
                     name, s_garden_name[zen.garden], s_garden_name[gate]);
        else
            snprintf(s_msg, sizeof(s_msg), "%s 已放入%s", name, s_garden_name[zen.garden]);
        s_msg_tick = 180;
        audio_sfx_play("Plant");
        zen_refresh_needs();
    } else {
        snprintf(s_msg, sizeof(s_msg), "%s 放不下（还在车上）", name);
        s_msg_tick = 150;
        audio_sfx_play("ShovelDeny");
    }
}

/* v265 工具图标拖到盆栽上松手 = 直接对那株用这个工具（用户口径：
 * 「本来施肥要先点肥料再点植物，现在可以直接拖肥料给植物」）。
 * 只有喂食类工具（水壶/化肥/杀虫/留声机/巧克力）有动作；手套 / 出售 /
 * 独轮车的图标拖出来只是跟手，落在盆上不做任何事。 */
/* Gold can targets a circle around the cursor, including empty ground. */
static int zen_gold_selected(void) {
    return s_tool == ZEN_TOOL_WATER && app_shop_orig_owned_key("GoldWateringCan") > 0;
}
static int zen_gold_contains(int i, float x, float y) {
    float px,py;
    if (zen.plants[i].garden != zen.garden) return 0;
    zen_cell_pos(zen.plants[i].x,zen.plants[i].y,&px,&py);
    float dx=px-x,dy=py-y;
    return dx*dx+dy*dy <= GOLD_WATER_RADIUS*GOLD_WATER_RADIUS;
}
static void zen_gold_apply(float x,float y) {
    if (s_anim_tool >= 0) return;
    s_gold_x=x; s_gold_y=y;
    int first=-1;
    for(int i=0;i<zen.count;++i)
        if(zen_gold_contains(i,x,y) && zen_get_need(&zen.plants[i]) == ZEN_NEED_WATER)
            if(first<0)first=i;
    s_water_reward_pending=0;
    s_anim_tool=ZEN_TOOL_WATER; s_anim_index=first; s_anim_gold_water=1;
    s_anim_time=0.0f; s_anim_frame=0; s_gold_anim_x=x; s_gold_anim_y=y;
    audio_sfx_play("PlantWater"); zen_refresh_needs(); zen_save();
}

static void tool_drag_release(int sx, int sy) {
    if (s_tool < 0 || s_tool >= ZEN_TOOL_COUNT) return;
    if(s_tool==ZEN_TOOL_CHOCOLATE && zen_snail_tap(sx,sy)) return;
    if(zen_gold_selected()) { zen_gold_apply(sx,sy); return; }
    int gx, gy;
    if (!glove_grid_at(sx, sy, &gx, &gy)) return;
    int idx = zen_find_at(gx, gy);
    if (idx < 0) return;
    zen_apply_at(idx);
}

static void zen_leave_to(int scene) {
    zen_save();
    zen_coin_settle_all();                       /* v122：场上没点的币也结算，不丢钱 */
    app.coins += zen.earned_coins;
    zen.earned_coins = 0;
    app_save_progress();                         /* 金币结算要落盘，否则退出后丢失 */
    app_goto(scene);
}
static void zen_leave(void) { zen_leave_to(SCENE_MENU); }

/* 树食商品与原版商店共用库存；每次喂食长一英尺。 */
static void zen_tree_feed(void) {
    if (s_tree_action) return;
    int idx = shop_orig_key_index("TreeFood");
    if (idx < 0 || idx >= APP_SHOP_ORIG_MAX || app.shop_orig_owned[idx] <= 0) {
        snprintf(s_msg, sizeof(s_msg), "没有树食，请先去戴夫商店购买");
        s_msg_tick = 150; audio_sfx_play("ShovelDeny"); return;
    }
    if (zen.tree_height >= 1000000) return;
    ++zen.tree_height;
    if (!zen_save()) { --zen.tree_height; return; }
    --app.shop_orig_owned[idx]; app_save_progress();
    s_tree_action = 1; s_tree_action_time = 0; s_tree_talk_time = 0;
    audio_sfx_play("PlantfoodApply");
}

static int zen_controller_cell(const ZenGrid *grid, int count, int dx, int dy) {
    if (s_grid_focus >= count) s_grid_focus = 0;
    const ZenGrid *current = &grid[s_grid_focus];
    int best = s_grid_focus, best_score = 10000;
    for (int i = 0; i < count; ++i) {
        int x = grid[i].px - current->px, y = grid[i].py - current->py;
        int ahead = dx*x + dy*y, sideways = dx*y + dy*x;
        if (ahead <= 0) continue;
        if (sideways < 0) sideways = -sideways;
        int score = ahead + 4*sideways;
        if (score < best_score) { best_score = score; best = i; }
    }
    return best;
}

static void zen_controller_update(void) {
    const int tools[] = {ZEN_TOOL_WATER, ZEN_TOOL_FERTILIZER, ZEN_TOOL_BUGSPRAY,
        ZEN_TOOL_PHONOGRAPH, ZEN_TOOL_CHOCOLATE, GLOVE_TOOL, SELL_TOOL, CART_TOOL};
    int turn = !!input_repeat(SCE_CTRL_RTRIGGER) - !!input_repeat(SCE_CTRL_LTRIGGER);
    if (turn) {
        int slot = turn > 0 ? BTN_COUNT-1 : 0;
        for (int i = 0; i < BTN_COUNT; ++i) if (s_tool == tools[i]) slot = i;
        for (int i = 0; i < BTN_COUNT; ++i) {
            slot = (slot + turn + BTN_COUNT) % BTN_COUNT;
            if (!zen_toolbar_available(slot) ||
                (slot < ZEN_TOOL_COUNT && !zen_tool_available(slot))) continue;
            glove_drop();
            s_tool = tools[slot];
            audio_sfx_play("ButtonPress");
            break;
        }
    }
    int count;
    const ZenGrid *grid = zen_grid_table(&count);
    if (!count) return;
    int dx = !!input_repeat(SCE_CTRL_RIGHT) - !!input_repeat(SCE_CTRL_LEFT);
    int dy = !!input_repeat(SCE_CTRL_DOWN) - !!input_repeat(SCE_CTRL_UP);
    s_grid_focus = zen_controller_cell(grid, count, dx, dx ? 0 : dy);
    const ZenGrid *cell = &grid[s_grid_focus];
    int x = (int)(ZX + (cell->px + 40)*ZS), y = (int)((cell->py+42)*ZS);
    float water_x, water_y;
    zen_cell_pos(cell->gx,cell->gy,&water_x,&water_y);
    if (zen_gold_selected() && (dx || dy || turn)) { s_gold_x=water_x; s_gold_y=water_y; }
    if (!(inp.pressed & SCE_CTRL_CROSS)) return;
    int plant = zen_find_at(cell->gx, cell->gy);
    if (s_tool == GLOVE_TOOL) {
        if (s_glove_plant >= 0) glove_release_at(x,y);
        else s_glove_plant = plant;
    } else if (s_tool == CART_TOOL) cart_release_at(x,y);
    else if (zen_gold_selected()) zen_gold_apply(water_x,water_y);
    else zen_apply_at(plant);
}

void zen_update(float dt) {
    if(s_anim_tool < 0 && inp.tap && ui_hit_rect(inp.tap_x,inp.tap_y,714,492,110,40)) {
        if(app_shop_unlocked()) { audio_sfx_play("ButtonPress"); zen_leave_to(SCENE_SHOP); }
        return;
    }
    if(s_anim_tool < 0 && inp.tap && ui_hit_rect(inp.tap_x,inp.tap_y,834,492,110,40)) {
        audio_sfx_play("ButtonPress"); zen_leave(); return;
    }
    if (s_tree_view) {
        if (s_tree_talk_time > 0) {
            s_tree_talk_time -= dt;
            if (s_tree_talk_time <= 0 && s_tree_talk_id == 500) {
                int limit = zen.tree_height < 3 ? 3 : zen.tree_height > 49 ? 49 : zen.tree_height;
                s_tree_talk_id = 2 + (int)zen_coin_rand(0, (float)(limit - 1));
                s_tree_talk_time = 6.0f;
            }
        }
        if (s_tree_action) {
            s_tree_action_time += dt;
            if (s_tree_action == 1 && s_tree_action_time >= 31.0f / 20.0f) {
                s_tree_action = 2; s_tree_action_time = 0;
                audio_sfx_play("Grow");
            } else if (s_tree_action == 2) {
                int stage = zen.tree_height > 51 ? 51 : zen.tree_height;
                if (stage < 1) stage = 1;
                if (s_tree_action_time >= s_tree_frames[stage - 1] / 8.0f) {
                    s_tree_action = 0; s_tree_action_time = 0;
                    s_tree_talk_id = zen.tree_height == 100 ? 800 : zen.tree_height == 500 ? 900 :
                                     zen.tree_height == 1000 ? 1000 : zen.tree_height > 1000 ? 1100 :
                                     zen.tree_height > 50 ? 49 : zen.tree_height <= 2 ? 1 : zen.tree_height - 1;
                    s_tree_talk_time = 10.0f; s_tree_idle_time = 10.0f;
                }
            }
        } else if (s_tree_talk_time <= 0 && (s_tree_idle_time -= dt) <= 0) {
            int choice = (int)zen_coin_rand(0, 3);
            if (zen.tree_height <= 1) s_tree_talk_id = 600;
            else if (choice == 0 && zen.tree_height >= 5) s_tree_talk_id = 500;
            else if (choice == 1) s_tree_talk_id = 101 + (int)zen_coin_rand(0, 10);
            else s_tree_talk_id = (zen.tree_height < 12 ? 201 : zen.tree_height < 50 ? 301 : 401)
                                 + (int)zen_coin_rand(0, 4);
            s_tree_talk_time = 4.0f; s_tree_idle_time = zen_coin_rand(7, 10);
        }
        if (s_msg_tick > 0) --s_msg_tick;
        if (input_repeat(SCE_CTRL_LTRIGGER)) { zen_switch_garden(-1); return; }
        if (input_repeat(SCE_CTRL_RTRIGGER)) { zen_switch_garden(1); return; }
        if (inp.pressed & SCE_CTRL_CIRCLE) { zen_leave(); return; }
        if (inp.tap && ui_hit_rect(inp.tap_x, inp.tap_y, ZX + NEXT_X * ZS, 0,
                                   NEXT_W * ZS, NEXT_W * ZS)) { zen_switch_garden(1); return; }
        if ((inp.pressed & SCE_CTRL_CROSS) ||
            (inp.tap && ui_hit_rect(inp.tap_x, inp.tap_y, 320, 110, 320, 360))) zen_tree_feed();
        return;
    }
    /* 原版 ZenGardenUpdate()（ZenGarden.cpp:1740-1776）每帧先 UpdatePlantNeeds()
     * 再逐株 PottedPlantUpdate()。移植版以前只在「启动 / 进入场景 / 切花园 /
     * 卖花 / 用工具 / 调试快进」这 6 个事件点调 zen_refresh_needs()，于是
     * FULL 植物喂满水、虫剂或留声机需求还没满足就跨天时，should_refresh_need()
     * 会让 zen_get_need() 在 :185 直接返回 NONE，而 times_fed 仍是满的 ——
     * 没需求气泡、不发光、不产币、任何工具都被拒，只能退出重进才解锁。
     * 这里补齐每帧刷新，与原版对齐；顺序必须是「先刷新再产币」，否则刚跨天
     * 那一帧还会多吐一枚币。zen_refresh_needs() 已做成幂等，每帧调用无副作用。 */
    zen_refresh_needs();
    zen_tick();                                   /* 原版 60Hz launchCounter 递减 */
    zen_coin_drain_queue();                       /* v122：模型排队的掉币 -> 场内实体币 */
    zen_coin_update(dt);
    zen_snail_update(dt);
    ++s_elapsed_frames;                           /* 盆栽/花盆循环动画时钟 */
    /* v185：幼苗的出土/开花/待机时钟。只推进当前花园的 SPROUT，
     * 其它花园的回来时接着播，不会因为切走而卡在出土帧。 */
    for (int i = 0; i < zen.count && i < ZEN_MAX_PLANTS; i++) {
        ZenPotted *p = &zen.plants[i];
        if (p->garden != zen.garden || p->age != ZEN_AGE_SPROUT) continue;
        /* 1e9 = zen_enter 给的「跳过出土」标记，落到待机起点后正常走时钟。
         * 不能把时钟钉死在上限：待机层要靠这根时钟循环，钉死就不摆了。 */
        if (s_sprout_t[i] > 1e6f) s_sprout_t[i] = SPR_GROW_SEC + SPR_FLOWER_SEC;
        s_sprout_t[i] += dt;
    }
    if (s_anim_tool >= 0 && s_anim_tool < ZEN_TOOL_COUNT) {
        const ZenToolArt *a = s_anim_tool == ZEN_TOOL_WATER && s_anim_gold_water
                            ? &s_gold_water_art : &s_tool_art[s_anim_tool];
        s_anim_time += dt;
        s_anim_frame = (int)(s_anim_time * a->rate);
        if (a->frames <= 0 || s_anim_frame >= a->frames) {
            if (s_anim_tool == ZEN_TOOL_WATER && s_water_reward_pending) {
                if (!zen_push_coin(ZEN_COIN_KIND_SILVER, ZEN_COIN_SILVER,
                                   s_water_reward_x, s_water_reward_y))
                    zen.earned_coins += ZEN_COIN_SILVER;
                s_water_reward_pending = 0;
            }
            if (s_anim_tool == ZEN_TOOL_WATER && s_anim_gold_water) {
                for (int i=0; i<zen.count; ++i)
                    if (zen_gold_contains(i,s_gold_anim_x,s_gold_anim_y))
                        zen_apply_tool(i,ZEN_TOOL_WATER);
                zen_refresh_needs();
                zen_save();
            }
            if (s_care_pending >= 0) {
                int idx=s_care_pending;
                if (zen_apply_tool(idx, s_anim_tool)) {
                    if (s_anim_tool == ZEN_TOOL_FERTILIZER) {
                        zen_consume_shop_tool("Fertilizer");
                        if (idx < ZEN_MAX_PLANTS) s_grow_pop[idx]=1.0f;
                    } else if (s_anim_tool == ZEN_TOOL_BUGSPRAY) zen_consume_shop_tool("BugSpray");
                    zen_refresh_needs(); zen_save();
                }
                s_care_pending=-1;
            }
            s_anim_tool = -1; s_anim_frame = 0; s_anim_time = 0.0f;
        }
    }
    /* 浇水动画期间保持目标和待发金币稳定，避免切园/卖花/退出吞掉奖励。 */
    if (s_anim_tool >= 0) return;
    if (s_tool >= 0 && s_tool < ZEN_TOOL_COUNT && !zen_tool_available(s_tool)) s_tool = -1;
    if (s_tool == GLOVE_TOOL && !zen_tool_available(GLOVE_TOOL)) { s_tool = -1; glove_drop(); }
    for (int i = 0; i < ZEN_MAX_PLANTS; i++)
        if (s_grow_pop[i] > 0.0f) { s_grow_pop[i] -= dt / 0.5f; if (s_grow_pop[i] < 0.0f) s_grow_pop[i] = 0.0f; }
    if (s_msg_tick > 0) --s_msg_tick;
    if (inp.pressed & SCE_CTRL_SQUARE) { zen_switch_garden(-1); s_grid_focus=0; return; }
    if (inp.pressed & SCE_CTRL_TRIANGLE) { zen_switch_garden(1); s_grid_focus=0; return; }
    zen_controller_update();
    if (s_anim_tool >= 0) return;
    /* v265 拖放推进：三条拖拽共用一条「按住 -> 抬起」通道。
     *   ① 手套：手指移到**别的格子**才算拿起（轻点不做事）
     *   ② 工具图标：拖离工具栏 10px 后图标跟着手指走
     *   ③ 独轮车：按住车上的植物往园子里拖
     * 抬起必须在点击分支之前结算，否则 tap_released 会被忽略掉。 */
    if (inp.pointer_valid) { s_gold_x=inp.pointer_x; s_gold_y=inp.pointer_y; }
    if (inp.touch_down) {
        s_gold_x=inp.touch_x; s_gold_y=inp.touch_y;
        if (s_tool_drag_slot >= 0 && !s_tool_drag_active) {
            int ddx = inp.touch_x - s_tool_drag_px, ddy = inp.touch_y - s_tool_drag_py;
            if (ddx * ddx + ddy * ddy >= 100) s_tool_drag_active = 1;   /* 10px */
        }
        if (s_glove_press_plant >= 0) glove_start_drag(inp.touch_x, inp.touch_y);
        if (s_glove_dragging && s_glove_plant >= 0) {
            int gx, gy;
            if (glove_grid_at(inp.touch_x, inp.touch_y, &gx, &gy)) {
                s_glove_hover_gx = gx;
                s_glove_hover_gy = gy;
                /* 虚影是「这里可以放」的肯定提示：被占的格子不画 */
                s_glove_hover_ok = (zen_find_at(gx, gy) < 0);
            } else {
                s_glove_hover_ok = 0;
            }
        }
    }
    if (inp.tap_released) {
        if (s_cart_drag)            cart_release_at(inp.rel_x, inp.rel_y);
        else if (s_glove_plant >= 0) glove_release_at(inp.rel_x, inp.rel_y);
        else if (s_tool_drag_active) tool_drag_release(inp.rel_x, inp.rel_y);
        if(s_tool_drag_active && s_tool>=0 && s_tool<ZEN_TOOL_COUNT) s_tool=-1;
        s_tool_drag_slot = -1;
        s_tool_drag_active = 0;
        s_glove_press_plant = -1;
    }
    if (inp.pressed & SCE_CTRL_CIRCLE) { zen_leave(); return; }
    if (inp.tap) {
        /* 顶部工具条：8 个槽（前 5 个工具 / 手套 / 出售 / 独轮车） */
        for (int i = 0; i < BTN_COUNT; i++) {
            if(!zen_toolbar_available(i)) continue;
            float sx = zen_toolbar_x(i);
            if (ui_hit_rect(inp.tap_x, inp.tap_y, sx, 0, SLOT_W * ZS, SLOT_H * ZS)) {
                if (!zen_toolbar_available(i)) return;
                if (i < ZEN_TOOL_COUNT) {
                    if (!zen_tool_available(i)) return;
                    s_tool = i;
                    glove_drop();          /* v161：换普通工具 = 手上那株放回原处 */
                } else if (i == 5) {
                    /* v195：园艺手套也是戴夫商店的货，没买过只提示。 */
                    if (!zen_tool_available(GLOVE_TOOL)) return;
                    /* v265：手套只有「按住拖动」一种动作，轻点植物什么也不做。 */
                    if (s_tool == GLOVE_TOOL) {
                        s_tool = -1;
                        snprintf(s_msg, sizeof(s_msg), "收起手套");
                        s_msg_tick = 90;
                    } else {
                        s_tool = GLOVE_TOOL;
                        snprintf(s_msg, sizeof(s_msg), "手套：按住植物拖到空格松手（只在本园）");
                        s_msg_tick = 180;
                    }
                    glove_drop();
                } else if (i == 6) {
                    s_tool = SELL_TOOL;
                    glove_drop();
                } else {
                    /* v265 独轮车（原版 GardenType::GARDEN_WHEELBARROW）：
                     * 手套把植物拖到图标上装车 -> 切园 -> 按住图标把植物拖到空格。 */
                    int cart = zen_wheelbarrow_slot();
                    if (cart < 0) {
                        snprintf(s_msg, sizeof(s_msg), "手推车是空的：用手套把植物拖到车上");
                        s_msg_tick = 180;
                    } else {
                        s_cart_drag = 1;
                        snprintf(s_msg, sizeof(s_msg), "手推车：%s —— 拖到空格松手放下",
                                 TD_PLANTS[zen.plants[cart].seed].cnName);
                        s_msg_tick = 180;
                    }
                    s_tool = -1;
                    glove_drop();
                }
                /* v265：记下按下的槽 —— 手指拖离工具栏就把图标拖出来
                 * （见 zen_update 的拖放推进 / zen_draw_drag_ghost）。独轮车槽
                 * 不走这条：它拖出来的是车上那株植物（s_cart_drag）。 */
                if (i != 7) {
                    s_tool_drag_slot = i;
                    s_tool_drag_active = 0;
                    s_tool_drag_px = inp.tap_x;
                    s_tool_drag_py = inp.tap_y;
                }
                return;
            }
        }
        /* Next Garden 按钮 */
        if (zen_garden_count() > 1 &&
            ui_hit_rect(inp.tap_x, inp.tap_y, ZX + NEXT_X * ZS, 0, NEXT_W * ZS, NEXT_W * ZS)) {
            zen_switch_garden(1); return;
        }
        /* 右上状态区 = 保存并返回 */
        /* 盆栽格子 */
        /* v122：先判有没有点到地上的币 —— 币在盆前面，优先级高于格子 */
        if (zen_coin_tap(inp.tap_x, inp.tap_y)) return;
        if (zen_snail_tap(inp.tap_x, inp.tap_y)) return;
        if (s_tool == GLOVE_TOOL) {
            /* v265：按下只登记，拖动与落位都在上面的通道里结算。
             * 轻点一株 = 什么都不发生（用户口径「轻点一株没用」）。 */
            glove_press_at(inp.tap_x, inp.tap_y);
            return;
        }
        if(zen_gold_selected()) { zen_gold_apply(inp.tap_x,inp.tap_y); return; }
        int scale_x = (int)((inp.tap_x - ZX) / ZS), scale_y = (int)(inp.tap_y / ZS);
        int gx, gy;
        if (zen_hit_grid(scale_x, scale_y, &gx, &gy))
            zen_apply_at(zen_find_at(gx, gy));
    }
}

/* 盆栽中心/底边（屏幕坐标），由网格表 80x85 命中盒推得。
 * v254/v255：底边统一减 ZEN_LAYOUT_LIFT —— 见常量区的说明，整排盆栽上移 25px。 */
static void zen_cell_pos(int gx, int gy, float *cx, float *bottom) {
    int count; const ZenGrid *t = zen_grid_table(&count);
    for (int i = 0; i < count; i++)
        if (t[i].gx == gx && t[i].gy == gy) {
            *cx = ZX + (t[i].px + 40) * ZS;
            *bottom = (t[i].py + 85) * ZS - ZEN_LAYOUT_LIFT;
            return;
        }
    *cx = 0; *bottom = 0;
}

/* v185：植物格左上角（屏幕坐标）。原版 reanim 的原点就落在这里
 * （Plant::mX/mY = GridToPixelX/Y，即格子左上角），工具动画的 AddReanimation
 * 偏移、幼苗的苗根坐标都以它为基准。
 * v254：top 减 ZEN_LAYOUT_LIFT，和 zen_cell_pos 的 bottom 用同一条位移，
 * 幼苗 / 工具条带 / 花盆兜底才会跟盆一起上移（否则各偏 21px）。 */
static int zen_cell_origin(int gx, int gy, float *left, float *top) {
    int count; const ZenGrid *t = zen_grid_table(&count);
    for (int i = 0; i < count; i++)
        if (t[i].gx == gx && t[i].gy == gy) {
            *left = ZX + t[i].px * ZS;
            *top  = t[i].py * ZS - ZEN_LAYOUT_LIFT;
            return 1;
        }
    *left = 0; *top = 0;
    return 0;
}

/* 禅境自己的待机时钟：60fps 帧计数换秒（快进 / 暂停自动跟随）。
 * 原先花盆和植株各自算一遍这份换算，现在只有这一处。 */
static double zen_anim_time(void) { return (double)s_elapsed_frames / 60.0; }

/* 按原版坐标系画一帧 reanim 条带。
 *   origin_x/origin_y = reanim (0,0) 在屏幕上的位置
 *   ox/oy             = reanim (0,0) 在帧画布内的像素位置
 * 画布左上角 = origin − (ox,oy)·scale；1 美术像素 = 1 屏幕像素 · ZS。
 * 这条「原点对原点」的做法替代了旧的「按底边对齐 + 猜高度」，
 * 盆栽、幼苗、工具于是共用同一套原版坐标，不会各偏各的。 */
static void zen_draw_strip_at(const char *rel, int frames, int frame,
                              float origin_x, float origin_y,
                              float ox, float oy, float scale, unsigned int tint) {
    if (!rel || frames <= 0) return;
    if (frame < 0) frame = 0;
    if (frame >= frames) frame = frames - 1;
    int local, page_frames;
    vita2d_texture *tex = png_sprite_page(rel, frames, frame, &local, &page_frames);
    if (!tex) return;
    int w = vita2d_texture_get_width(tex) / page_frames;
    int h = vita2d_texture_get_height(tex);
    vita2d_draw_texture_tint_part_scale(tex,
        origin_x - ox * scale, origin_y - oy * scale,
        (float)(local * w), 0.0f, (float)w, (float)h, scale, scale, tint);
}

/* 幼苗：按每株的播放时钟选图层与帧。
 * 出土(0..9) -> 金盏菊再放开花(10..17) -> 待机循环（带花 / 无花）。
 * 扎根线（reanim y=71）对到盆土 surface（mouth），x 用格左上角对齐，
 * 于是苗是「从土里长出来」而不是浮在盆口。 */
static void zen_draw_sprout(int idx, const ZenPotted *p, float left, float mouth,
                            unsigned int tint) {
    int marigold = zen_is_marigold(p->seed);
    float t = (idx >= 0 && idx < ZEN_MAX_PLANTS) ? s_sprout_t[idx]
                                                      : SPR_GROW_SEC + SPR_FLOWER_SEC;
    const char *rel;
    int frames, frame;
    if (t < SPR_GROW_SEC) {
        rel = "zen_v2/sprout_grow.png"; frames = FR_SPROUT_GROW;
        frame = (int)(t * 12.0f);
    } else if (marigold && t < SPR_GROW_SEC + SPR_FLOWER_SEC) {
        rel = "zen_v2/sprout_flower.png"; frames = FR_SPROUT_FLOWER;
        frame = (int)((t - SPR_GROW_SEC) * 12.0f);
    } else if (marigold) {
        rel = "zen_v2/sprout_idle.png"; frames = FR_SPROUT_IDLE;
        frame = (int)fmod((t - SPR_GROW_SEC - SPR_FLOWER_SEC) * 12.0f, (double)frames);
    } else {
        rel = "zen_v2/sprout_idle_noflower.png"; frames = FR_SPROUT_IDLE_NF;
        frame = (int)fmod((t - SPR_GROW_SEC) * 12.0f, (double)frames);
    }
    zen_draw_strip_at(rel, frames, frame, left, mouth - SPR_FOOT * ZS, 0.0f, 0.0f, ZS, tint);
}

/* v185：旧的「按高度缩放到某条底边」的条带绘制已删除。工具和幼苗都改走
 * zen_draw_strip_at()，用原版 reanim 的原点对位，不再靠猜高度。
 * 花盆和成株本来就走战场那套 plant_render_draw()，只有幼苗需要专门的条带。 */

/* ---------- v163 植物渲染：直接复用战斗那一套 ----------
 * 以前禅境自己算高度（{0,60,88,116} 三档），等于给所有植物套了同一个身材：
 * 向日葵和大坚果一样大，和战场里的样子对不上。现在两级共用
 * plant_render_draw()，高度/底边补偿全部来自 plant_world_size_catalog.h
 * —— 战场 plant_visual_pose() 查的也是这张表，所以同一株植物在禅境和战场
 * 占地完全一致，只是禅境没有僵尸、没有玩法状态。
 *
 * 花盆同样是植物：战场把花盆当 TD_SLOT_POT 的植物画（PlantPot 的 Idle 组），
 * 种在上面的植物按 TD_SLOT_MOUNT_LIFT 抬高。禅境照抄这条链路，
 * 于是「盆 + 盆里的植物」在两边是同一份渲染，不再各写一套贴图。 */
/* 成长比例：满株 = 战场同尺寸；小/中株按旧口径 60:88:116 归一化后缩放，
 * 保留「一天天长大」的观感，但不改满株的绝对大小。 */
static const float s_age_scale[4] = { 0.0f, 0.52f, 0.76f, 1.0f };

/* 花盆挂载高度：直接查战场那张底座表（TD_SLOT_MOUNT_LIFT_DEFAULT），
 * 不再在禅境里另写一个 34。表里查不到时才退回旧值兜底。 */
static float zen_pot_lift(void) {
    static int pot_type = -2;
    if (pot_type == -2) {
        pot_type = 0;
        for (int i = 0; i < TD_PLANT_COUNT; i++)
            if (TD_PLANTS[i].saveName && !strcmp(TD_PLANTS[i].saveName, ZEN_POT_ART)) {
                pot_type = i + 1;   /* pb_slot_mount_lift 用 1 基下标 */
                break;
            }
    }
    float lift = pot_type > 0 ? pb_slot_mount_lift(pot_type) : 0.0f;
    if (lift <= 0.0f) lift = POT_MOUTH / ZS;   /* 兜底：旧口径 34 设计像素 */
    return lift * ZS;
}

static float zen_cell_mouth(float base) { return base - zen_pot_lift(); }

/* ---------- v254 脚底阴影 ----------
 * 用户 2026-11-13：「复用植物大战僵尸在具体关卡里面的投影效果，给植物加上投影」。
 * 战场那套（battle_render.c 的 draw_char_shadow / draw_plant_shadows）没有在
 * 这里重写一遍，几何全部取自 battle_shadow.h：
 *   · 贴图 S_CHAR_SHADOW（86x36，alpha 峰值 128 的软边黑椭圆）
 *   · 椭圆**中心**压在脚线上（char_shadow_center_y，GROUND_SINK 0.55），
 *     不是把底边顶在脚线上 —— 后者会整张浮在物件后面
 *   · 尺寸按 ZS 换算，和植物 / 花盆同一套世界单位
 * 只有一处不同：禅境一格是「盆 + 盆里的植物」一个整体，影子只画一圈，
 * 落在**盆底**（base，即坐进草席的落脚线）。花盆才是真正接触草席的东西；
 * 按株再画一圈会和盆底那圈糊成一团。尺寸固定 1.0：盆是标准件，同格的盆口
 * 一样宽，影子不该随株高变大变小（战场的逐株 aScale 留给那里的植物）。 */
static void zen_draw_shadow(float cx, float ground) {
    if (!s_shadow) return;
    float hs = CHAR_SHADOW_TEX_H * ZS;
    float w  = CHAR_SHADOW_TEX_W  * ZS;
    float cy = char_shadow_center_y(ground, hs);
    vita2d_draw_texture_scale(s_shadow, cx - w * 0.5f, cy - hs * 0.5f, ZS, ZS);
}

/* v266：水盆。画布是紧包围盒、底边就是盆底，所以和战场花盆一样按
 * 「底边贴在 base、水平居中」贴；oy 取整张画布高度即把底边对到 base。
 * v267：加 tint —— 手套落点虚影要把盆一起画成半透明（见 zen_draw_glove_ghost）。 */
static void zen_draw_water_pot(float cx, float base, unsigned int tint) {
    png_sprite_page_request_ex(ZEN_WATER_POT_ART, ZEN_WATER_POT_FRAMES, 0, 0);
    zen_draw_strip_at(ZEN_WATER_POT_ART, ZEN_WATER_POT_FRAMES,
                      (s_elapsed_frames / 5) % ZEN_WATER_POT_FRAMES,
                      cx - ZEN_WATER_POT_W * 0.5f * ZS, base,
                      0.0f, ZEN_WATER_POT_H, ZS, tint);
}

/* 花盆：走植物待机页（PlantPot/Idle），与战场同一个花盆 —— 用户口径是
 * 「禅境的盆栽 = 战场那套花盆 + 植物」，不再单独维护一份盆的贴图。
 * 只有这张页压根不存在时才退回 zen_v2/pot_zengarden（Pot.reanim 的
 * anim_zengarden 层，13 帧），仍然按原版坐标贴地。
 *
 * v267：位置改成**显式传格子原点**（left/top）。原先内部用 p->x/p->y 反查，
 * 手套虚影在**别的格子**画盆时会退回到被搬那株的老格子 —— 页被淘汰的那一帧
 * 就会看到虚影的盆闪回原位。 */
static void zen_draw_pot_at(float cx, float base, float left, float top,
                            int is_water, unsigned int tint) {
    /* v266：温室里的水生植物（幼苗之后）养在水盆里，不走战场那套陶盆。 */
    if (is_water) { zen_draw_water_pot(cx, base, tint); return; }
    /* v197：战场那套花盆页是异步解码的。页还没到时 plant_render_draw 返回 1
     * 但**一个像素都不画**（不是失败），旧代码的「>=0 就 return」于是永远走不到
     * 兜底 —— 切到蘑菇园 / 水族馆时这张页被页缓存淘汰，整片盆栽就「没有花盆」。
     * 现在先问一句页状态：就绪才走战场盆，没就绪就排队并用 zen_v2 的原版盆顶上。 */
    static const char *pot_page = "plants_anim/Pot/Idle.png";
    if (png_sprite_page_state(pot_page, 13, 0) == PNG_PAGE_RESIDENT) {
        PlantRenderPose pose;
        plant_render_defaults(&pose, ZEN_POT_ART, cx, base, ZS, zen_anim_time());
        pose.tint = tint;                       /* v267：虚影走半透明 */
        if (plant_render_draw(&pose) >= 0) return;
    } else {
        png_sprite_page_request_ex(pot_page, 13, 0, 0);   /* 下一帧就能换上战场盆 */
    }
    /* 兜底：原版 Pot.reanim 的 anim_zengarden 层。素材只有 4 帧，
     * 老代码写的是 13 帧，请求 part004..012 全是 ENOENT —— 这条一直是死的。 */
    png_sprite_page_request_ex("zen_v2/pot_zengarden.png", 4, 0, 0);
    zen_draw_strip_at("zen_v2/pot_zengarden.png", 4, (s_elapsed_frames / 5) % 4,
                      left, top, 8.0f, 2.0f, ZS, tint);
}

/* 植株本体：待机动画 + 朝向，直接复用战场那套 plant_render_draw（同一张
 * 尺寸表、同一套朝向镜像、同一份烘好的待机页）。SPROUT 阶段没有植物页，
 * 走 zen_draw_sprout() 的两版幼苗。 */
static void zen_draw_plant_body(int idx, const ZenPotted *p, float cx, float bottom,
                                unsigned int tint) {
    float k = s_age_scale[p->age];
    /* 施肥升级后 0.5 秒的「弹一下」（原版 mStateCountdown 的生长反馈） */
    if (idx >= 0 && idx < ZEN_MAX_PLANTS && s_grow_pop[idx] > 0.0f) {
        float u = 1.0f - s_grow_pop[idx];
        k *= 1.0f + 0.10f * (float)sin(3.14159265 * u);
    }
    const char *name = TD_PLANTS[p->seed].saveName;
    if (k > 0.0f) {
        PlantRenderPose pose;
        plant_render_defaults(&pose, name, cx, bottom, ZS * k, zen_anim_time());
        pose.facing_left = p->facing_left;
        pose.tint = tint;
        if (plant_render_draw(&pose)) return;
    }
    /* 该植物没有烘好的页：退回无花幼苗，至少不是空白。 */
    zen_draw_strip_at("zen_v2/sprout_idle_noflower.png", FR_SPROUT_IDLE_NF,
                      (s_elapsed_frames / 5) % FR_SPROUT_IDLE_NF,
                      cx - 40.0f * ZS, bottom - SPR_FOOT * ZS, 0.0f, 0.0f, ZS, tint);
}

/* v161：手套落点虚影。复用战场「种植预览」的同一条链路：
 * plant_sprite_draw_ex_tint + 待机第 0 帧 + alpha 155，位置取目标格同一套
 * anchor（盆底 + POT_SINK、土面 = 盆口 - POT_MOUTH），所以松手落位时
 * 不会出现虚影与实体错开一截的跳动。
 *
 * v267：用户 2026-11-13「虚影里把下面的花盆（或水盆）也一起加上」。
 * 之前只画植株，搬到空格里虚影就像「一株悬空的植物」。现在先按目标格画一遍
 * **半透明的盆**（zen_draw_pot_at 同一个函数，走 zen_pot_is_water 自动选
 * 陶盆 / 水盆），再叠植株 —— 顺序和实体完全一致，松手落位时逐像素重合。
 * 盆底同样落在 base，所以虚影的盆和实体盆是同一个位置、同一个动画帧。
 * 目标格的 left/top 用 zen_cell_origin 现算，不能拿被搬那株的 p->x/p->y
 * （那是它**原来**的格子，盆页被淘汰走兜底时虚影会闪回原位）。 */
static void zen_draw_glove_ghost(void) {
    if (s_glove_plant < 0 || s_glove_plant >= zen.count || !s_glove_hover_ok) return;
    ZenPotted *p = &zen.plants[s_glove_plant];
    float cx, bottom, left, top;
    zen_cell_pos(s_glove_hover_gx, s_glove_hover_gy, &cx, &bottom);
    if (cx <= 0.0f) return;
    zen_cell_origin(s_glove_hover_gx, s_glove_hover_gy, &left, &top);
    float base  = bottom + POT_SINK;
    float mouth = zen_cell_mouth(base);
    /* v267：盆先行（陶盆 / 水盆由这株自己决定，和实体同一个判断） */
    zen_draw_pot_at(cx, base, left, top, zen_pot_is_water(p), GLOVE_GHOST_TINT);
    if (p->age == ZEN_AGE_SPROUT) {
        /* 虚影用第 0 帧（扎根线仍是 71），和实体同一套坐标 */
        zen_draw_strip_at("zen_v2/sprout_idle_noflower.png", FR_SPROUT_IDLE_NF, 0,
                          left, mouth - SPR_FOOT * ZS, 0.0f, 0.0f, ZS, GLOVE_GHOST_TINT);
        return;
    }
    /* v163：虚影和实体走同一个 zen_draw_plant_body —— 同一个尺寸表、
     * 同一个朝向、同一帧，松手落位时逐像素重合。 */
    zen_draw_plant_body(s_glove_plant, p, cx, mouth, GLOVE_GHOST_TINT);
}

static void zen_draw_bubble(float cx, float top, int need) {
    if (need == ZEN_NEED_NONE || !s_bubble) return;
    float by = top - 58 * ZS;
    float bx = cx - 25 * ZS;
    /* 第一行盆栽的气泡原本会钻进顶部工具条，改画在植株右侧下方 */
    /* 第一行：气泡移到盆外侧，否则 45px 的泡泡会盖住半个盆口和幼苗 */
    if (by < SLOT_H * ZS) { by = top + 8 * ZS; bx = cx + 30 * ZS; }
    /* v254 / v255：默认那档（植株正上方）右移 48、下移 25，让左下角的尾巴尖
     * 指回植株。水 / 化肥 / 虫剂 / 留声机共用这一个气泡，位移只加一次。 */
    else { bx += ZEN_BUBBLE_DX; by += ZEN_BUBBLE_DY; }
    vita2d_draw_texture_scale(s_bubble, bx, by, ZS, ZS);
    if (need == ZEN_NEED_WATER && s_waterdrop)
        vita2d_draw_texture_scale(s_waterdrop, bx + 17 * ZS, by + 6 * ZS, ZS, ZS);
    else if (s_need_icons) {
        int sub = need - ZEN_NEED_FERTILIZER;    /* 0 化肥 1 虫剂 2 留声机（90x30 三段） */
        vita2d_draw_texture_part_scale(s_need_icons, bx + 10 * ZS, by + 6 * ZS,
                                       (float)(sub * 30), 0.0f, 30.0f, 30.0f, ZS, ZS);
    }
}

static void zen_draw_toolbar(void) {
    for (int i = 0; i < BTN_COUNT; i++) {
        if(!zen_toolbar_available(i)) continue;
        float sx = zen_toolbar_x(i);
        if(s_slot)
            vita2d_draw_texture_scale(s_slot,sx,0,ZS,ZS);
        /* v265：黄色选中框改到图标**之前**画（用户口径：框的渲染图层要低于
         * 工具）。以前框在最后画，会把水壶嘴 / 化肥袋的边角压掉。 */
        int selected = (i < ZEN_TOOL_COUNT && s_tool == i) ||
                       (i == 5 && s_tool == GLOVE_TOOL) || (i == 6 && s_tool == SELL_TOOL) || (i == 7 && s_tool == CART_TOOL);
        if (selected && zen_toolbar_available(i)) {
            /* 只描金边，不用半透明填充盖住工具图标（vita2d 混合状态不确定） */
            unsigned int c = RGBA8(255, 214, 92, 255);
            float w = SLOT_W * ZS, h = SLOT_H * ZS;
            vita2d_draw_rectangle(sx, 0, w, 3, c);
            vita2d_draw_rectangle(sx, h - 3, w, 3, c);
            vita2d_draw_rectangle(sx, 0, 3, h, c);
            vita2d_draw_rectangle(sx + w - 3, 0, 3, h, c);
        }
        vita2d_texture *icon = (i == ZEN_TOOL_WATER && s_gold_can &&
                                app_shop_orig_owned_key("GoldWateringCan") > 0)
                               ? s_gold_can : s_btn[i];
        if (icon && !(s_tool_drag_active && s_tool_drag_slot==i))
            vita2d_draw_texture_scale(icon,
                sx + s_btn_dx[i]*ZS, s_btn_dy[i] * ZS, ZS, ZS);
        if ((i == ZEN_TOOL_FERTILIZER || i == ZEN_TOOL_BUGSPRAY) && zen_toolbar_available(i)) {
            int count=app_shop_orig_owned_key(i == ZEN_TOOL_FERTILIZER ? "Fertilizer" : "BugSpray");
            char label[16]; snprintf(label,sizeof(label),"%d",count);
            draw_text_right(sx + 64.0f * ZS, 51.0f * ZS, 1.7f,
                            RGBA8(255,246,201,255),label);
        }
    }
    /* v196：只剩温室时不画切换按钮，未购买的花园完全不可见。 */
    if (s_next && zen_garden_count() > 1)
        vita2d_draw_texture_scale(s_next, ZX + NEXT_X * ZS, 0, ZS, ZS);
}

/* v265：独轮车里的植物 —— 缩小版画在车轮图标上（原图标是个空车）。
 * 页没就绪时 plant_render_draw 自己返回，不塞占位图，免得槽里出现色块。 */
static void zen_draw_cart_mini(void) {
    int idx = zen_wheelbarrow_slot();
    if (idx < 0) return;
    ZenPotted *p = &zen.plants[idx];
    float sx = zen_toolbar_x(7);
    PlantRenderPose pose;
    plant_render_defaults(&pose, TD_PLANTS[p->seed].saveName,
                          sx + SLOT_W * ZS * 0.5f, 62.0f * ZS, ZS * 0.5f, zen_anim_time());
    pose.facing_left = p->facing_left;
    plant_render_draw(&pose);
}

/* v265：拖出来的东西跟着手指走 —— 工具图标 / 独轮车上的那株植物。
 * 工具图标对任何槽都跟手（用户口径：拖出来不一定有用），但只有喂食类工具
 * 落在盆栽上才有动作（见 tool_drag_release）。 */
static void zen_draw_drag_ghost(void) {
    if (!inp.touch_down) return;
    if (s_cart_drag) {
        int idx = zen_wheelbarrow_slot();
        if (idx < 0) return;
        ZenPotted *p = &zen.plants[idx];
        PlantRenderPose pose;
        plant_render_defaults(&pose, TD_PLANTS[p->seed].saveName,
                              (float)inp.touch_x, (float)inp.touch_y + 44.0f * ZS,
                              ZS * 0.85f, zen_anim_time());
        pose.facing_left = p->facing_left;
        plant_render_draw(&pose);
        return;
    }
    if (s_tool_drag_slot < 0 || !s_tool_drag_active) return;
    int i = s_tool_drag_slot;
    vita2d_texture *icon = (i == ZEN_TOOL_WATER && s_gold_can &&
                            app_shop_orig_owned_key("GoldWateringCan") > 0)
                           ? s_gold_can : s_btn[i];
    if (icon) {
        float w = (float)vita2d_texture_get_width(icon) * ZS;
        float h = (float)vita2d_texture_get_height(icon) * ZS;
        vita2d_draw_texture_scale(icon, inp.touch_x - w * 0.5f, inp.touch_y - h * 0.5f, ZS, ZS);
    }

}

static const char *zen_tree_dialogue(int id) {
    for (unsigned i = 0; i < sizeof(wisdom_dialogue) / sizeof(wisdom_dialogue[0]); ++i)
        if (wisdom_dialogue[i].id == id) return wisdom_dialogue[i].text;
    return "";
}

static void zen_tree_draw_text(const char *s, float x, float y, float width) {
    char line[256]; int n = 0, row = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p && row < 7) {
        int len = *p < 128 ? 1 : *p < 224 ? 2 : *p < 240 ? 3 : 4;
        if (n + len >= (int)sizeof(line)) break;
        memcpy(line + n, p, len); n += len; line[n] = 0; p += len;
        if (text_width(line, 1.3f) > width) {
            n -= len; line[n] = 0;
            draw_text(x, y + row++ * 17, 1.3f, RGBA8(25,25,25,255), line);
            memcpy(line, p - len, len); n = len;
        }
    }
    if (n && row < 7) { line[n] = 0; draw_text(x, y + row * 17, 1.3f, RGBA8(25,25,25,255), line); }
}

static void zen_draw_navigation(void) {
    const char *labels[2]={"商店","主菜单"};
    for(int i=0;i<2;++i) {
        float x=714.0f+i*120.0f;
        int enabled=i || app_shop_unlocked();
        unsigned int color=enabled?RGBA8(255,232,140,255):RGBA8(155,155,155,255);
        if(s_navigation_button)
            vita2d_draw_texture_scale(s_navigation_button,x,492,
                110.0f/vita2d_texture_get_width(s_navigation_button),40.0f/vita2d_texture_get_height(s_navigation_button));
        if(s_navigation_font) {
            unsigned int size=20;
            float tx=x+55.0f-vita2d_font_text_width(s_navigation_font,size,labels[i])*0.5f;
            vita2d_font_draw_text(s_navigation_font,(int)tx+1,520,RGBA8(35,35,45,255),size,labels[i]);
            vita2d_font_draw_text(s_navigation_font,(int)tx,519,color,size,labels[i]);
        } else ui_text_center(x+55,503,2.0f,color,labels[i]);
    }
}

/* Resolve Wisdom Tree frame/page changes after zen_update, before GPU drawing.
 * Retire the previous texture safely rather than freeing it during draw. */
static void zen_tree_release_image(void) {
    if(!s_tree_image)return;
    vita2d_texture *old=s_tree_image;
    s_tree_image=NULL;
    unsigned long long bytes=(unsigned long long)vita2d_texture_get_width(old)*
        vita2d_texture_get_height(old)*4u;
    if(!texture_retire(old,bytes)) {
        vita2d_wait_rendering_done();
        vita2d_free_texture(old);
    }
}
void zen_prepare_draw_resources(void) {
    /* Keep only the visible garden background. The Tree view uses its own
     * pages, so all garden backgrounds can be released while visiting it. */
    int target=s_tree_view?-1:zen.garden;
    int retiring=0;
    for(int i=0;i<4;i++)if(s_bg[i] && i!=target)retiring=1;
    if(retiring)vita2d_wait_rendering_done();
    for(int i=0;i<4;i++)if(s_bg[i] && i!=target){
        vita2d_free_texture(s_bg[i]);s_bg[i]=NULL;
        s_bg_tried[i]=0; /* allow re-entering the garden after a switch */
    }
    if(target>=0&&target<4&&!s_bg_tried[target]){
        s_bg_tried[target]=1;
        static const char *const paths[4]={
         "app0:assets/game/zen/bg/greenhouse.png",
         "app0:assets/game/zen/bg/mushroom_garden.png",
         NULL,
         "app0:assets/game/zen/bg/aquarium.png"
        };
        if(paths[target])s_bg[target]=asset_load_png(paths[target]);
    }
    if(!s_tree_view) {
        if(s_tree_image){zen_tree_release_image();s_tree_image_stage=0;}
        return;
    }
    int h=zen.tree_height-(s_tree_action==1?1:0);
    int stage=h<1?1:h>50?50:h;
    if(s_tree_action==2&&zen.tree_height>50)stage=51;
    int frame=s_tree_action==2?(int)(s_tree_action_time*8.0f):
        s_tree_frames[stage-1]-1;
    if(frame>=s_tree_frames[stage-1])frame=s_tree_frames[stage-1]-1;
    if(frame<0)frame=0;
    int page=frame/2, image_key=stage*100+page;
    if(s_tree_image_stage!=image_key) {
        zen_tree_release_image();
        char path[128];
        snprintf(path,sizeof(path),
          "app0:assets/game/mode_ui/wisdom_grow%02d__part%03d.png",stage,page);
        s_tree_image=asset_load_png(path);
        s_tree_image_stage=image_key; /* negative cache on missing art */
    }
    if(s_tree_talk_time>0&&!s_tree_bubble_tried) {
        s_tree_bubble_tried=1;
        s_tree_bubble=asset_load_png("app0:assets/game/mode_ui/wisdom_speechbubble.png");
    }
}
/* Called on real scene exit, after zen_leave_to() has saved and settled
 * gameplay state. No changes to plants, coins, garden index, snail or tools. */
void zen_texture_stats(AssetMenuTextureStats *out) {
 if(!out)return;
 memset(out,0,sizeof(*out));
 for(int i=0;i<4;i++)asset_texture_stats_add(out,s_bg[i]);
 for(int i=0;i<BTN_COUNT;i++)asset_texture_stats_add(out,s_btn[i]);
 const vita2d_texture *owned[]={
  s_slot,s_next,s_gold_can,s_gold_reticle,s_bubble,s_waterdrop,
  s_need_icons,s_shadow,s_navigation_button,s_grid_box,s_grid_arrow,s_tree_bubble,s_tree_image
 };
 for(unsigned i=0;i<sizeof(owned)/sizeof(owned[0]);i++)
  asset_texture_stats_add(out,owned[i]);
}
void zen_release_art(void) {
 if(!s_zen_ui_loaded&&!s_tree_image&&!s_tree_bubble)return;
 vita2d_wait_rendering_done();
 for(int i=0;i<4;i++)if(s_bg[i]){vita2d_free_texture(s_bg[i]);s_bg[i]=NULL;}
 for(int i=0;i<BTN_COUNT;i++)if(s_btn[i]){
  vita2d_free_texture(s_btn[i]);s_btn[i]=NULL;
 }
 vita2d_texture **owned[]={
  &s_slot,&s_next,&s_gold_can,&s_gold_reticle,&s_bubble,&s_waterdrop,
  &s_need_icons,&s_shadow,&s_navigation_button, &s_grid_box, &s_grid_arrow,&s_tree_bubble,&s_tree_image
 };
 for(unsigned i=0;i<sizeof(owned)/sizeof(owned[0]);i++)if(*owned[i]){
  vita2d_free_texture(*owned[i]);*owned[i]=NULL;
 }
 /* The global pvz_font_fzjz() singleton stays alive. */
 s_navigation_font=NULL;
 s_zen_ui_loaded=0;s_tree_bubble_tried=0;s_tree_image_stage=0;
 memset(s_bg_tried,0,sizeof(s_bg_tried));
}
void zen_draw(void) {
    if (s_tree_view) {
        int h = zen.tree_height - (s_tree_action == 1 ? 1 : 0);
        int stage = h < 1 ? 1 : h > 50 ? 50 : h;
        if (s_tree_action == 2 && zen.tree_height > 50) stage = 51;
        int frame = s_tree_action == 2 ? (int)(s_tree_action_time * 8.0f) : s_tree_frames[stage - 1] - 1;
        if (frame >= s_tree_frames[stage - 1]) frame = s_tree_frames[stage - 1] - 1;
        /* Prepared after update; draw never allocates/frees the page texture. */
        if (s_tree_image) vita2d_draw_texture_tint_part_scale(s_tree_image, 0, 0,
                    (frame % 2) * 800.0f, 0, 800, 600, 1.2f, 544.0f/600.0f, 0xFFFFFFFFu);
        if (s_tree_action == 1) {
            png_sprite_cache_begin_draw();
            zen_draw_strip_at("zen_v2/wisdom_treefood.png", 31, (int)(s_tree_action_time * 20.0f),
                              340.0f * 1.2f, 300.0f * ZS, 5.0f, 43.0f, ZS, 0xFFFFFFFFu);
            png_sprite_cache_end_draw();
        }
        if (s_tree_talk_time > 0) {
            /* Bubble is prepared in zen_prepare_draw_resources(). */
            float bx = (h < 7 ? 400.0f : h < 12 ? 395.0f : 390.0f) * 1.2f;
            float by = (h < 7 ? 152.0f : h < 12 ? 60.0f : 52.0f) * ZS;
            if (s_tree_bubble) vita2d_draw_texture_scale(s_tree_bubble, bx, by, ZS, ZS);
            zen_tree_draw_text(zen_tree_dialogue(s_tree_talk_id), bx + 22, by + 14, 195);
        }
        if (s_next) vita2d_draw_texture_scale(s_next, ZX + NEXT_X * ZS, 0, ZS, ZS);
        zen_draw_navigation();
        char label[100]; int idx = shop_orig_key_index("TreeFood");
        int food = idx >= 0 && idx < APP_SHOP_ORIG_MAX ? app.shop_orig_owned[idx] : 0;
        snprintf(label, sizeof(label), "智慧树 %d 英尺  树食 %d", zen.tree_height, food);
        draw_text_center(480, 22, 2.0f, RGBA8(255,255,255,255), label);
        if (s_msg_tick > 0) draw_text_center(480, 455, 1.5f, RGBA8(255,235,170,255), s_msg);
        return;
    }
    /* v182：三张背景换成 960x544 的 16:9 高清扩展版，从 (0,0) 原尺寸铺满屏幕，
     * 消掉 800x600 居中绘制留下的左右黑边。新图中间 4:3 区域在屏幕上的位置
     * 与旧背景完全重合，所以盆栽、按钮、点击命中用的 ZX/ZS 坐标一律保持不变。
     * 贴图必须是 960x544；若换回旧图，这里要同步改回 (ZX, 0, ZS, ZS)。 */
    if (s_bg[zen.garden]) vita2d_draw_texture_scale(s_bg[zen.garden], 0.0f, 0.0f, 1.0f, 1.0f);
    int cell_count;
    const ZenGrid *cells = zen_grid_table(&cell_count);
    if (cell_count > 0) {
        const ZenGrid *cell = &cells[s_grid_focus < cell_count ? s_grid_focus : 0];
        float x,y;
        zen_cell_origin(cell->gx,cell->gy,&x,&y);
        if (s_grid_box) vita2d_draw_texture_scale(s_grid_box,x,y,80*ZS/94,85*ZS/110);
        if (s_grid_arrow) vita2d_draw_texture(s_grid_arrow,x+40*ZS-12.5f,
            y-15+3*sinf(s_elapsed_frames/15.0f));
    }

    png_sprite_cache_begin_draw();
    for (int i = 0; i < zen.count; i++) {
        ZenPotted *p = &zen.plants[i];
        if (p->garden != zen.garden) continue;
        if (i == s_glove_plant) continue;   /* v161：手套拿在手上，原格留空 */
        float cx, bottom; zen_cell_pos(p->x, p->y, &cx, &bottom);
        float left, top; zen_cell_origin(p->x, p->y, &left, &top);
        float base = bottom + POT_SINK;        /* 下沉后盆底基准，坐进草席 */
        float mouth = zen_cell_mouth(base);    /* 土面：与战场「种在花盆上」同高 */
        /* v254：投影先落在地面层，再叠花盆和植株（和战场 draw_plant_shadows
         * 「整趟地面层画在植物之前」同一个顺序）。 */
        zen_draw_shadow(cx, base);
        /* 花盆所有阶段都画：刚种下（SPROUT）也是「盆里一株小芽」 */
        zen_draw_pot_at(cx, base, left, top, zen_pot_is_water(p), 0xFFFFFFFFu);
        if (p->age == ZEN_AGE_SPROUT)
            zen_draw_sprout(i, p, left, mouth, 0xFFFFFFFFu);
        else
            zen_draw_plant_body(i, p, cx, mouth, 0xFFFFFFFFu);
        if(zen_gold_selected() && zen_gold_contains(i,s_gold_x,s_gold_y)) {
            vita2d_set_blend_mode_add(1);
            if(p->age==ZEN_AGE_SPROUT) zen_draw_sprout(i,p,left,mouth,RGBA8(100,100,100,180));
            else zen_draw_plant_body(i,p,cx,mouth,RGBA8(100,100,100,180));
            vita2d_set_blend_mode_add(0);
        }
        zen_draw_bubble(cx, base - 70 * ZS, zen_get_need(p));
    }
    if (zen_snail_present()) {
        const char *art = "zen_v2/stinky_crawl.png"; int count = 16;
        float rate = zen_now() < zen.snail_chocolate_until ? 12.0f : 6.0f;
        if (s_snail_state == SNAIL_SLEEP || s_snail_state == SNAIL_WAKE) {
            art = "zen_v2/stinky_out.png"; count = 15; rate = 6.0f;
        } else if (s_snail_state == SNAIL_SLEEP_IN) {
            art = "zen_v2/stinky_in.png"; count = 19; rate = 6.0f;
        } else if (s_snail_state == SNAIL_TURN) {
            art = "zen_v2/stinky_turn.png"; count = 8;
        } else if (s_tool == ZEN_TOOL_CHOCOLATE && zen_now() >= zen.snail_chocolate_until) {
            art = "zen_v2/stinky_idle.png"; count = 13;
        }
        int frame = s_snail_state == SNAIL_SLEEP ? 0 : (int)(s_snail_anim * rate);
        if (s_snail_state == SNAIL_WALK) frame %= count;
        if (frame >= count) frame = count - 1;
        int local, pages;
        vita2d_texture *tex = png_sprite_page(art, count, frame, &local, &pages);
        if (tex && pages > 0) {
            float w = (float)vita2d_texture_get_width(tex) / pages;
            float h = (float)vita2d_texture_get_height(tex);
            float scale = ZS * 0.8f;
            /* 原图朝左；转向条带自身为左转右，右转左用镜像。 */
            int mirror = s_snail_right;
            vita2d_draw_texture_tint_part_scale(tex,
                s_snail_x + (mirror ? w * scale * 0.5f : -w * scale * 0.5f),
                s_snail_y - h * scale * 0.5f, local * w, 0, w, h,
                mirror ? -scale : scale, scale, 0xFFFFFFFFu);
        }
          if (s_snail_state == SNAIL_SLEEP && s_tool != ZEN_TOOL_CHOCOLATE) {
              /* 原版 Z 动画附着在蜗牛壳上，选择巧克力时隐藏。 */
              float scale = ZS * 0.8f;
              zen_draw_strip_at("zen_v2/stinky_sleep_z.png", 17,
                                (int)(s_snail_anim * 3.0f) % 17,
                                s_snail_x + 16.1f * scale,
                                s_snail_y + 16.8f * scale,
                                7.0f, 38.0f, scale, 0xFFFFFFFFu);
          }
    }
    if(zen_gold_selected() && s_gold_reticle) {
        float w=vita2d_texture_get_width(s_gold_reticle);
        float h=vita2d_texture_get_height(s_gold_reticle);
        vita2d_draw_texture_scale(s_gold_reticle,
            s_gold_x-GOLD_WATER_RADIUS,s_gold_y-GOLD_WATER_RADIUS,
            2.0f*GOLD_WATER_RADIUS/w,2.0f*GOLD_WATER_RADIUS/h);
    }
    zen_draw_glove_ghost();   /* v161：手套落点虚影（盆栽之上、工具动画之下） */
    /* 工具使用动画：按原版落点叠在目标盆栽上，播完自动消失。
     * 浇水壶 +32、施肥袋 +0、杀虫剂 +54、留声机 (+20,+34)，都是相对格左上角。 */
    if (s_anim_tool >= 0 && s_anim_tool < ZEN_TOOL_COUNT &&
        s_tool_art[s_anim_tool].path &&
        ((s_anim_tool==ZEN_TOOL_WATER && s_anim_gold_water) ||
         (s_anim_index>=0 && s_anim_index<zen.count))) {
        const ZenToolArt *a = s_anim_tool == ZEN_TOOL_WATER && s_anim_gold_water
                            ? &s_gold_water_art : &s_tool_art[s_anim_tool];
        float left=0, top=0;
        if(s_anim_index>=0 && s_anim_index<zen.count) {
            ZenPotted *p=&zen.plants[s_anim_index];
            zen_cell_origin(p->x,p->y,&left,&top);
        }
        if(s_anim_tool==ZEN_TOOL_WATER && s_anim_gold_water) {
            left=s_gold_anim_x-a->dx*ZS;
            top=s_gold_anim_y-a->dy*ZS-POT_SINK;
        }
        /* +POT_SINK：整株盆栽为了坐进草席被下移了 15px，工具是同一条链上的
         * 叠加演出，必须跟着沉，否则浇水壶会比盆高 15px。 */
        zen_draw_strip_at(a->path, a->frames, s_anim_frame,
                          left + a->dx * ZS, top + a->dy * ZS + POT_SINK,
                          (float)a->ox, (float)a->oy, ZS, 0xFFFFFFFFu);
    }
    png_sprite_cache_end_draw();

    zen_coin_draw();     /* v122：掉币画在盆栽之上、工具条之下 */

    zen_draw_toolbar();
    /* v265：独轮车里的植物、拖出来的图标 —— 都画在工具栏之上（最上层）。 */
    png_sprite_cache_begin_draw();
    zen_draw_cart_mini();
    zen_draw_drag_ghost();
    png_sprite_cache_end_draw();

    zen_draw_navigation();
    if (s_msg_tick > 0)
        ui_text_center(480,470,1.8f,RGBA8(255,226,115,255),s_msg);
}
