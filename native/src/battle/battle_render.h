#ifndef BATTLE_RENDER_H
#define BATTLE_RENDER_H
#include "battle_internal.h"
#include "orig/td_level.h"

/* T02: Called after app_update(), before vita2d_start_drawing(). */
void battle_render_prepare_resources(const TowerDefenseLevelConfig *level);
void battle_render_reset_history(void);
void battle_render_armor_fly_row(const Game *world, int row);

void battle_render_progress_track(float x, float y, float scale, float progress);
int battle_render_field_plant(const char *name, float x, float ground_y,
                              float time, int attacking, float attack_time);
void battle_render_nav_button(float x, float y, float w, float h, const char *label, int focused);
void battle_pause_menu_release_art(void);
void battle_pause_menu_draw(int focus, float age, const char *const labels[4]);
int battle_pause_menu_choice(int *focus, const char *const labels[4]);

/* Shared button geometry: drawing and hit testing must agree. */
#define SHOVEL_BTN_X 293
#define SHOVEL_BTN_Y 5
#define SHOVEL_BTN_W 103
#define SHOVEL_BTN_H 39

/* Ordinary cards form a left column; conveyor cards retain their moving belt.
 * Drawing and touch use these same rectangles, including for 16 slots.
 *
 * ⚠️ 普通模式左侧选卡栏：保持原始「横置长方形」尺寸（104 宽 × 高度封顶 50），
 *    不要改成 44x62 竖卡 —— 44x62 容器只用于传送带 / 掉落卡（见下方各自常量）。
 *    用户 2026-11-09 反馈：此前误把普通选卡也设成 44x62 竖卡，已还原。 */
#define CARD_X0 4.0f
#define CARD_Y 4.0f
#define CARD_W 104.0f
#define CARD_H 50.0f   /* 普通左侧选卡：高度封顶（原值），≤8 张种子约 50 高，呈横置长方形 */
#define CARD_GAP 2.0f
/* 传送带卡盒：44x62（用户 2026-11-09 统一容器，仅作用于传送带关）。 */
#define CARD_CONVEYOR_W 44.0f
#define CARD_CONVEYOR_H 62.0f

/* ---- v115 传送带边界（用户 2026-11-06 反馈）------------------------------
 * 铲子按钮在 x=293..396（SHOVEL_BTN_X/W）。旧版带子从 x=140 起排队，
 * 卡片一路滑到最左边、甚至压过铲子。现在整条带子钉在 x=405 右侧：
 * （旧版 405/910 已由 2026-11-09 改为 406/869，见下方新定义。）
 *
 * v2026-11-09（用户反馈）：原本按 max_count 在 [406, 869] 均分（10 张时步进约 51px），
 * 第 10 张右沿 913 越过底图右缘 875 落在黑底上，看起来像「只有 9 张」。
 * 现改为**紧挨排布**：步进 = 卡宽 44 + 1px 间隙 = 45，从左沿 406 起排，
 * 10 张占据 [406, 855] 全部落在底图 [399, 875] 内，间距仅 1px。
 * 新卡左沿为右侧揭出线减卡宽（825），出生时整卡即在带内，再滑到各自落位。
 * 步进 > 卡宽，相邻卡不再重叠，命中判定无需从右往左，见 battle_input.c。 */
#define CONVEYOR_BELT_LEFT  406.0f          /* 399 + 7（传送带底图内偏移，即卡容器左起点） */
#define CONVEYOR_BELT_RIGHT 869.0f          /* 卡片容器右边界，不是新卡左沿 */
#define CONVEYOR_BELT_REVEAL_X 869.0f       /* 裁剪右界；正常出生卡应完整位于其左侧 */
#define CONVEYOR_BELT_Y     7.0f            /* 底图顶 + 7 */
/* 底图绘制：左距 399、顶贴屏幕最上沿(y=0)，按 ConveyorBelt.png 原生分辨率 1:1 绘制（不拉伸）。 */
#define CONVEYOR_BELT_DRAW_X 399.0f
#define CONVEYOR_BELT_DRAW_W 476.0f         /* ConveyorBelt.png 原生宽，仅作文档参考，绘制已改 1:1 */

static inline float conveyor_belt_spawn_x(void) {
    return CONVEYOR_BELT_REVEAL_X - CARD_CONVEYOR_W;
}

/* 传送带卡紧挨排布：步进 = 卡宽 + 1px 间隙（与 max_count 无关，10 张必能全落在底图内）。 */
#define CONVEYOR_BELT_GAP   1.0f
static inline float conveyor_belt_step(int max_count) {
    (void)max_count;
    return CARD_CONVEYOR_W + CONVEYOR_BELT_GAP;
}
static inline float conveyor_belt_target(int index, int max_count) {
    (void)max_count;
    if (index < 1) index = 1;
    return CONVEYOR_BELT_LEFT + (float)(index - 1) * (CARD_CONVEYOR_W + CONVEYOR_BELT_GAP);
}

/* ---- v115 掉在草坪上的临时卡（卡片雨 / 备用物资）------------------------
 * 旧卡是 40x40 的一块米色底 + 立绘；现在补上原作卡框并整体放大 50%。
 * 命中半径同步放大 50%（52 -> 78 世界单位），绘制与拾取共用这两个常量。 */
/* v???：掉落卡（植物雨/备用物资）卡盒 = 卡框 PacketNormal 原生 100x140，1:1 绘制。 */
#define PACKET_CARD_W          44.0f
#define PACKET_CARD_H          62.0f
#define PACKET_CARD_HIT_RADIUS S(45.0f)    /* 覆盖 44x62 卡牌半对角 */

static inline float battle_card_width(const Game *world) {
    if(world->conveyor_active) return CARD_CONVEYOR_W;
    return CARD_W;
}
static inline float battle_card_height(const Game *world) {
    if(world->conveyor_active) return CARD_CONVEYOR_H;
    int count=world->seed_count>0?world->seed_count:1;
    float height=(512.0f-(float)(count-1)*CARD_GAP)/(float)count;
    return height<CARD_H?height:CARD_H;
}
static inline float battle_card_x(const Game *world,int index) {
    return world->conveyor_active ? world->seeds[index].belt_x : CARD_X0;
}
static inline float battle_card_y(const Game *world,int index) {
    return world->conveyor_active ? CONVEYOR_BELT_Y : CARD_Y+(float)(index-1)*(battle_card_height(world)+CARD_GAP);
}
static inline int battle_card_hit(const Game *world,int index,float x,float y) {
    float left=battle_card_x(world,index), top=battle_card_y(world,index);
    return x>=left && x<left+battle_card_width(world) && y>=top && y<top+battle_card_height(world);
}

/* Draws the current scene without changing battle state. */
void battle_render_draw(const Game *world, const TowerDefenseLevelConfig *level);

/* ---- v313：压扁残影（被车碾 / 被巨人砸）--------------------------------
 * 维护者 2026-11-15：「不能是立绘，应该改成当前帧动画。直接被压扁就行，
 * 也不要加颜色遮罩」。
 *
 * 三个入口的分工：
 *   battle_squash_capture()  只读 —— 把「这一刻正在画的那一帧」抓成快照。
 *                            调用方必须在 plant_destroy() **之前**调。
 *   battle_squash_submit()   把快照推进视觉池（age 归零，0.9s 淡出后回收）。
 *   battle_squash_push_plant() = 上面两步，给「手里就有 Plant*」的碾压路径用。
 *
 * 为什么快照必须由渲染层来抓：待机 / 状态页 / 一次性动作三条时钟、以及
 * 脚底锚点（屋顶坡度、底座抬高、成长缩放）都只有 battle_render.c 知道；
 * 逻辑层只拿得到 Plant 指针，抓完就丢。
 * 绘制在 draw_squashes()：同一帧、同一锚点，纵向压扁、横向不变，
 * 不加任何颜色遮罩（只有透明度淡出）。 */
void battle_squash_capture(const Game *world, const Plant *p, PlantSquashSnap *out);
void battle_squash_submit(Game *w, int type, int row, const PlantSquashSnap *snap);
void battle_squash_push_plant(Game *w, const Plant *p);

/* ---- v141 战斗内 HUD 钩子（钱袋）-----------------------------------------
 * 钱袋 HUD 以前画在 app_draw() 的最后，等于盖在整场战斗之上；胜利时
 * draw_overlays() 那层全屏白遮罩就盖不住它 —— 白光照满屏，钱袋还浮在
 * 最上面（用户 2026-11-08 反馈）。
 * 钱袋是「战斗内 UI」，层次应低于结算遮罩：battle_render_draw() 会在
 * draw_overlays() 之前回调这个钩子，遮罩自然把它一起盖住。
 * 只在战斗场景生效；禅境 / 商店仍由 app_draw() 直接画。 */
typedef void (*BattleRenderHudHook)(void);
void battle_render_set_hud_hook(BattleRenderHudHook hook);
int battle_entry_preview_hit(int x, int y);
void battle_render_entry(const Game *world, const TowerDefenseLevelConfig *level, float camera_offset, int preview_zombies, float preview_time);
#endif
