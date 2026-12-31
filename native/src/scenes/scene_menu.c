#include "asset_path.h"
/* 主菜单：背景、菜单元素的位置和素材参考
 * PVZ-XPLAT GameSelector.cpp 的 TrackButton 和 SelectorScreen 动画第 12 帧。
 *
 * 背景 wide_background_960x544.png 是 960x544 满屏图，1:1 绘制在 (0,0)，
 * 不能再乘 SCALE（否则会被压成 870x493 并整体偏移）。它的中间 725px 区域
 * 与旧 800x600 构图逐像素对齐，因此按钮仍用 MENU_X + 原坐标 * SCALE，
 * 命中区也不变。
 * 木牌与禅境花园水壶位于宽背景新增的延展区，用屏幕绝对坐标绘制，不走 MENU_X 换算。
 * v281：冒险按钮顶部黑条补主线进度（章号 / 关号两个数字），见 ADV_PROG_*。
 * v281b：进度数字字体改用 pvz_font_fzjz()（商店「禅境花园」按钮同款）。 */
#include <vita2d.h>
#include <stdio.h>  /* snprintf：奖章成就台提示文案（并行实例 v224 新增） */
#include "app.h"
#include "profile.h"
#include "debug_cheat.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "zen_garden.h"
#include "png_sprite_cache.h"
#include "battle/battle_map.h"
#include "battle/battle_entry_preview.h"
#include "battle/battle_render_background.h"
#include "battle/battle_render_assets.h"
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include "texture_memory.h"
#include "animation_data_path.h"  /* v201 奖章 ux0 数据包优先 / app0 回退 */
#include "audio/audio.h"
#include "audio/audio_sfx.h"
#include <stddef.h> /* v224 NULL：二维焦点导航 */
#include <math.h>   /* v224 fabsf：二维焦点导航 */

#define SCALE (544.0f/600.0f)
#define MENU_X ((960.0f-800.0f*SCALE)*0.5f)
#define SX SCALE
#define SY SCALE
/* v259：点「开始冒险」时伸出的僵尸手，已拆成「手」与「泥土」两层独立页
 * （tools/pvztool/menu_hand_export_layers.py 重新烘焙；两层各 25 帧 232x320，
 *  共用同一个裁剪框，叠起来与旧合成页逐像素一致）。缩放因此可以各给各的：
 *   · HAND_SCALE      v258 的 1.20 × 再大 15% = 1.38
 *   · HAND_DIRT_SCALE 泥土不跟着放大，反而在原尺寸上缩 10% = 0.90
 * 帧内手臂根部固定在 y≈305，是「从下往上长」；两层都用「中心 x / 底边 y
 * 与原 1.0 倍框重合」的锚点，根才不会离开草丛或被顶出 544 高的屏幕。 */
#define HAND_SCALE       1.38f
#define HAND_DIRT_SCALE  0.90f
/* v260：只把「手」层整体左移 42 像素，泥土层保持 v259 的位置与 0.90 倍
 * 缩放完全不动。单位是 960x544 屏幕像素（不是 800x600 参考坐标），直接
 * 加在 menu_draw_hand_layer() 算好的目标 x 上，故不需要乘 SCALE。 */
#define HAND_BODY_SHIFT_X 42.0f
/* v261：泥土层（zen_v2/selector_hand_dirt.png —— 僵尸手扒土时翻出来的那堆土）
 * 再单独往左上挪 21 / 5 屏幕像素。单位口径与 HAND_BODY_SHIFT_X 相同：
 * 960x544 屏幕像素，直接加在 menu_draw_hand_layer() 算好的目标 x / y 上，
 * 不乘 SCALE。调用时取负号 = 左移 / 上移。 */
#define HAND_DIRT_SHIFT_X 21.0f
#define HAND_DIRT_SHIFT_Y  5.0f
/* 前景草叶只在下面两块重绘，用来压住手根而不碰到任何 UI。
 * 禅境水壶 191x163 按 WIDE_SX/SY 画在 (274,365)，其 alpha bbox
 * (0,0,166,146) 落到屏幕约 (274,365)-(423,497)。故：
 *   A 左带 x 0..274   y 410..544 —— 水壶左边界以左
 *   B 下带 x 274..414 y 498..544 —— 水壶下边界以下
 * 图鉴书 / 商店 / 三个模式石牌都在 x>=417，草叶内容只到 x=414，不冲突；
 * 成就台本来就被原位置的 s_front 压着，重绘不会改变它的观感。 */
#define FRONT_STRIP_A_X 0.0f
#define FRONT_STRIP_A_Y 410.0f
#define FRONT_STRIP_A_W 274.0f
#define FRONT_STRIP_A_H 134.0f
#define FRONT_STRIP_B_X 274.0f
#define FRONT_STRIP_B_Y 498.0f
#define FRONT_STRIP_B_W 140.0f
#define FRONT_STRIP_B_H 46.0f
#define ADVENTURE_X (MENU_X+405.0f*SX)
#define ADVENTURE_Y (65.0f*SY)
#define ADVENTURE_W (329.0f*SX)
#define ADVENTURE_H (125.0f*SY)
/* v281：主菜单「开始冒险」按钮顶部黑条上的主线进度。
 * 原版 GameSelector.cpp:651-685 在按钮上画 aStage(大关) / aSub(小关) 两个
 * 独立数字，中间连字符印在按钮素材里（classic_adventure.png 顶部黑条那个
 * 白色小横杠），所以这里只补左右两个数字，绝不画 '-'。
 * 坐标是 960x544 屏幕像素的「文字中心」，直接给 draw，不乘 SCALE / MENU_X；
 * 两者相差 (24,2)，正对应原版 +486/47 与 +509/50 的 +23/+3。
 * 编号口径与 scene_select.c::label() 完全一致：app.max_unlocked 是主线顺序
 * 表下标，章号取 app_chapter_no()，关号取章内位置 + 1。 */
#define ADV_PROG_STAGE_CX 629.0f
#define ADV_PROG_STAGE_CY 89.0f
#define ADV_PROG_SUB_CX   653.0f
#define ADV_PROG_SUB_CY   91.0f
#define ADV_PROG_FONT_SIZE 14u
#define ADV_PROG_MAX_W 17.0f   /* 两位数时自动缩字号，别压到连字符和黑条右沿 */
#define ADV_PROG_COLOR RGBA8(255,255,255,255)
#define DEBUG_X 840.0f
#define DEBUG_Y 8.0f
#define DEBUG_W 112.0f
#define DEBUG_H 32.0f
/* 退出按钮的命中区来自 BG_Right (71,41) + (644,469)，图片另偏移 (5,5)。 */
#define QUIT_X (MENU_X+715.0f*SX)
#define QUIT_Y (510.0f*SY)
#define QUIT_W (57.0f*SX)
#define QUIT_H (37.0f*SY)
/* 三个模式按钮：贴图坐标来自原版构图，但贴图自带透明留白、纵向互相交叠，
 * 所以点击命中区单独用不重叠的等分按钮框（原版 GameSelector 的按钮带）。 */
/* 命中区从原版 y=190 起（冒险按钮命中区底边），避免点模式按钮上半截被冒险吞掉 */
#define MODE_HIT_X (MENU_X+405.0f*SX)
#define MODE_HIT_W (325.0f*SX)
#define MODE_HIT_H (76.0f*SY)
#define MODE_HIT_Y0 (190.0f*SY)
#define MODE_HIT_Y1 (268.0f*SY)
#define MODE_HIT_Y2 (346.0f*SY)
static const float MODE_TEX_X[3] = { 406.0f, 410.0f, 413.0f };
static const float MODE_TEX_Y[3] = { 173.1f, 257.5f, 328.0f };
static const float MODE_TEX_W[3] = { 313.0f, 286.0f, 266.0f };
static const float MODE_TEX_H[3] = { 133.0f, 122.0f, 123.0f };
/* 宽屏新增 UI 使用屏幕坐标；素材按原比例缩放。 */
#define WIDE_SX (960.0f/1066.0f)
#define WIDE_SY (544.0f/600.0f)
#define WS_X 42.3f
#define WS_Y 0.0f
#define SIGN2_X WS_X
#define SIGN2_Y 119.0f
#define SIGN2_W (291.0f*WIDE_SX)
#define SIGN2_H (68.0f*WIDE_SY)
#define SIGN3_X WS_X
#define SIGN3_Y 175.0f
#define SIGN3_W (279.0f*WIDE_SX)
#define SIGN3_H (83.0f*WIDE_SY)
#define ALMANAC_X 417.0f
#define ALMANAC_Y 390.0f
#define ALMANAC_W 90.0f
#define ALMANAC_H 90.0f
#define ALMANAC_SCALE (90.0f/99.0f)
#define ZEN_X 274.0f
#define ZEN_Y 365.0f
#define ZEN_W 172.0f
#define ZEN_H 147.8f
#define BUBBLE_X (ZEN_X + 92.2f)
#define BUBBLE_Y (ZEN_Y + 29.3f)
#define DROP_X (ZEN_X + 107.1f)
#define DROP_Y (ZEN_Y + 36.4f)
/* 挑战石：主菜单最右侧的隐藏入口（对应杂交版主菜单右下角那块石头）。
 * 素材 85x123 是原生尺寸，1:1 绘制；图片最下缘距屏幕下沿 93px，右边贴齐 960。
 * 只有这一张图、没有高光素材，所以它只处理点击，不参与 ↑↓ 焦点循环。 */
#define CHALLENGE_DELAY 0.2f
#define CHALLENGE_POP_SEC 0.68f
#define CHALLENGE_W 85.0f
#define CHALLENGE_H 123.0f
#define CHALLENGE_X (960.0f - CHALLENGE_W)
#define CHALLENGE_Y (544.0f - 93.0f - CHALLENGE_H)
/* v201 银 / 金向日葵奖杯：坐在成就台顶部的花托上。
 * 成就台 139x165 画在 (135,369)，花托中心在原图 x≈68。
 * 素材是原作 Sunflower_trophy 的银 / 金两半（148x259 / 149x263，自带花盆与
 * 方形底座），原版 PVZ 是「金替换银」——同一位置只显示最高级那一座，不并排。
 *
 * 奖杯缩放累计调整（每次都是「相对当前倍率」相乘，单位 960x544 屏幕像素）：
 *   v201 基准        0.57              底边 424  (PEDE_Y+55)
 *   第一次 ×1.58  →  0.9006            底边 446  (PEDE_Y+77，下移 22)
 *   第二次 ×1.10  →  0.99066           底边 490  (PEDE_Y+121，再下移 44)
 *   第三次 只下移 →  0.99066           底边 502  (PEDE_Y+133，再下移 12)
 * 金银两层共用这一组常量，绘制时只换纹理，所以两者同步变大/下移。
 * 注意：奖杯上半（顶 y≈241 < 268）与左右边缘（约 129 / 277，
 * 超出 150..262）落在 MEDAL_HIT_* 成就台点击区之外，点花盘不会命中。
 * 右缘 277 略越过禅境水壶左界 274，但水壶在奖章之后绘制，自然压住那
 * 2.8px；底边 502 已进入前景草叶 y>=410 区间，该 x 段有 975/13616 个
 * 不透明像素（7.2%），草叶会压住方形底座下缘一带，属预期的前后关系
 * （嫌遮挡过多可把 MEDAL_BOTTOM 调回 PEDE_Y+121）。 */
#define PEDE_X 135.0f
#define PEDE_Y 369.0f
#define MEDAL_SCALE 0.99066f
#define MEDAL_CX (PEDE_X+68.0f)
#define MEDAL_BOTTOM (PEDE_Y+133.0f)
/* 点击成就台看进度：只覆盖石台与奖章，不碰禅境水壶(274,365)与图鉴(417,390)。 */
#define MEDAL_HIT_X 150.0f
#define MEDAL_HIT_Y 268.0f
#define MEDAL_HIT_W 112.0f
#define MEDAL_HIT_H 245.0f
static int s_focus, s_loaded;
static float s_notice_t;
static float s_adventure_start_time;
static int s_adventure_starting;
/* The hand reaches its held pose at 25/30 ~= 0.83s. Start heavier loads at
 * 0.95s and amortize at most ONE synchronous asset per update thereafter.
 * These assets are owned by their existing battle/render registries, not MENU. */
#define ADV_PREWARM_COUNT     16u
static unsigned s_adventure_prewarm_step;

static int s_adventure_target_index;
extern void pvz_log_adventure_prewarm(unsigned step,unsigned long long elapsed_us,
                                     int target_index,int map_sprite);
extern void pvz_log_adventure_prewarm_skip(unsigned step,
                                          unsigned cdram_free,unsigned user_free);
static const char *s_notice;
static char s_notice_buf[160];
static int medal_holding, medal_pinned, medal_hold_x, medal_hold_y;
static float medal_hold_time;
static vita2d_texture *s_sunflower[2]; /* v201 0=银 1=金 */
static vita2d_texture *s_background, *s_adventure[2], *s_modes[3], *s_modes_hi[3];
static vita2d_texture *s_options, *s_help, *s_quit[2], *s_store;
static vita2d_texture *s_pedestal_press;
static vita2d_texture *s_pedestal, *s_woodsign, *s_sign2[2], *s_sign3[2], *s_almanac[2], *s_zen[2], *s_bubble, *s_drop;
/* 前景灌木丛：960x544 满屏原图，左下角贴屏幕左下角，压在成就底座之上。 */
static vita2d_texture *s_front;
static vita2d_texture *s_challenge;
static float s_challenge_age;
static int s_menu_entered;

static float menu_challenge_x(void) {
    float t = (s_challenge_age - CHALLENGE_DELAY) / CHALLENGE_POP_SEC;
    if (t <= 0.0f) return 960.0f;
    if (t >= 1.0f) return CHALLENGE_X;
    /* Keep the right edge outside the viewport throughout the slide. */
    float progress = t * t * (3.0f - 2.0f * t);
    return CHALLENGE_X + CHALLENGE_W * (1.0f - progress);
}
/* v245：商店按钮的焦点高光不再叠 zenshopbutton_highlight.png（那是另一张
 * 钥匙图，缩放后和底图对不齐），改成「同一张底图再画一遍 + 加法混合」——
 * 与 battle_render.c 的铲子高光 / 受击闪亮同一套口径，天然逐像素对齐。
 * 加法混合会把透明像素的 RGB 也加上去，classic_store.png 的全透明像素
 * 已清零（普通 alpha 混合下无视觉变化），所以空白处不会发光。 */
#define STORE_GLOW_PERIOD 1.6f   /* 一次呼吸的秒数 */
#define STORE_GLOW_MIN    44.0f  /* 0.17x：最暗时也看得出是选中态 */
#define STORE_GLOW_MAX    92.0f  /* 0.36x：米色标签不会过曝，仍弱于铲子 128/255 */
static float s_store_glow_t;
/* 选项 / 帮助的绿色高亮版（原版 SelectorScreen_*2.png）、以及只把
 * 「挑战」两字染绿的石头。三者都与底图同尺寸，选中时同坐标换图。 */
static vita2d_texture *s_options_hi, *s_help_hi, *s_challenge_hi;
static vita2d_font *s_name_font;
enum { ITEM_ADVENTURE, ITEM_MINIGAMES, ITEM_PUZZLE, ITEM_SURVIVAL,
       ITEM_ZEN, ITEM_ALMANAC, ITEM_PROFILE, ITEM_SIGN2, ITEM_SIGN3, ITEM_STORE, ITEM_DEBUG, ITEM_QUIT,
       ITEM_CHALLENGE, ITEM_OPTIONS, ITEM_HELP, ITEM_ACHIEVEMENTS, ITEM_COUNT };

/* ---- v224 二维焦点导航 -------------------------------------------------
 * 旧实现把 ITEM_* 枚举当线性列表用 ↑↓ 循环：左右键完全没接，挑战石与
 * 选项/帮助永远选不到，且「生存 → 禅境 → 图鉴 → 玩家档案」这类跳法与屏幕
 * 位置毫无关系。现在按每个按钮的**命中矩形中心**做方向导航：
 *   · 上下左右各自找该方向「方向带」内加权距离最近的一项：主轴投影至少
 *     16px，且横向偏移不超过主轴投影的 1.5 倍；
 *   · 横向偏移乘 3 倍惩罚，保证同列 / 同行优先；
 *   · 走到屏幕边缘时绕回对侧，每一项都能从任意方向到达；
 *   · 无焦点（s_focus < 0）时把起点放在屏幕外，第一次按键自然落到该
 *     方向最靠边的一项 —— 不会「一进菜单就锁死在冒险按钮上」。
 * 命中矩形与 menu_update 的点击判定逐项同源，触屏与手柄看到同一套按钮。 */
typedef struct { int item; float x, y, w, h; } MenuNavRect;
static const MenuNavRect S_NAV[] = {
    { ITEM_ACHIEVEMENTS, MEDAL_HIT_X, MEDAL_HIT_Y, MEDAL_HIT_W, MEDAL_HIT_H },
    { ITEM_PROFILE,    42.0f,             58.0f,      262.0f,     61.0f },
    { ITEM_SIGN2,      SIGN2_X,           SIGN2_Y,    SIGN2_W,    SIGN2_H },
    { ITEM_SIGN3,      SIGN3_X,           SIGN3_Y,    SIGN3_W,    SIGN3_H },
    { ITEM_ADVENTURE,  ADVENTURE_X,       ADVENTURE_Y,ADVENTURE_W,ADVENTURE_H },
    { ITEM_MINIGAMES,  MODE_HIT_X,        MODE_HIT_Y0,MODE_HIT_W, MODE_HIT_H },
    { ITEM_PUZZLE,     MODE_HIT_X,        MODE_HIT_Y1,MODE_HIT_W, MODE_HIT_H },
    { ITEM_SURVIVAL,   MODE_HIT_X,        MODE_HIT_Y2,MODE_HIT_W, MODE_HIT_H },
    { ITEM_ZEN,        ZEN_X,             ZEN_Y,      ZEN_W,      ZEN_H },
    { ITEM_ALMANAC,    ALMANAC_X,         ALMANAC_Y,  ALMANAC_W,  ALMANAC_H },
    { ITEM_STORE,      MENU_X+405.0f*SX,  482.0f*SY, 130.0f*SX,  89.0f*SY },
    { ITEM_OPTIONS,    MENU_X+565.0f*SX,  490.0f*SY, 81.0f*SX,   31.0f*SY },
    { ITEM_HELP,       MENU_X+647.0f*SX,  529.0f*SY, 48.0f*SX,   22.0f*SY },
    { ITEM_QUIT,       QUIT_X,            QUIT_Y,     QUIT_W,     QUIT_H },
    { ITEM_DEBUG,      DEBUG_X,           DEBUG_Y,    DEBUG_W,    DEBUG_H },
    { ITEM_CHALLENGE,  CHALLENGE_X,       CHALLENGE_Y,CHALLENGE_W,CHALLENGE_H },
};
#define NAV_COUNT ((int)(sizeof(S_NAV)/sizeof(S_NAV[0])))
static int s_prev_ax, s_prev_ay;   /* 摇杆边沿：只在「回中→偏转」那一帧走一步 */

static int menu_nav_enabled(int item) {
    if(item==ITEM_CHALLENGE) return s_challenge_age>=CHALLENGE_DELAY;
    if(item==ITEM_STORE) return app_shop_unlocked();
    if(item==ITEM_DEBUG) return debug_access_allowed();
    return 1;
}
static const MenuNavRect *menu_nav_rect(int item) {
    for(int i=0;i<NAV_COUNT;i++) if(S_NAV[i].item==item) return &S_NAV[i];
    return NULL;
}
/* 只有商店走「加法混合高光」；选项 / 帮助 / 挑战石各有专属高亮贴图，
 * 在 menu_draw() 里按 s_focus 直接换底图。 */
static int menu_nav_need_hi(int item) {
    return item==ITEM_STORE;
}
static void menu_nav_move(int dx,int dy) {
    float ox,oy;
    if(s_focus<0) {
        /* 无焦点：光标从屏幕外该方向进入，落在最靠边的一行 / 一列。
         * 并列时用「离屏幕中心线的距离」裁决，避免落到角落；这样 ↓ 与 ↑
         * 会分别落到最上 / 最下，而不会挤到中间同一项上。 */
        int edge_best=-1;
        float edge_score=1.0e30f;
        for(int i=0;i<NAV_COUNT;i++) {
            int it=S_NAV[i].item;
            if(!menu_nav_enabled(it)) continue;
            float cx=S_NAV[i].x+S_NAV[i].w*0.5f, cy=S_NAV[i].y+S_NAV[i].h*0.5f;
            float edge = dx>0 ? cx : dx<0 ? (960.0f-cx) : dy>0 ? cy : (544.0f-cy);
            float score = edge + (dx ? fabsf(cy-272.0f) : fabsf(cx-480.0f))*0.5f;
            if(score<edge_score) { edge_score=score; edge_best=it; }
        }
        if(edge_best>=0) s_focus=edge_best;
        return;
    }
    {
        const MenuNavRect *r=menu_nav_rect(s_focus);
        if(!r) return;
        ox=r->x+r->w*0.5f; oy=r->y+r->h*0.5f;
    }
    int best=-1;
    float best_score=1.0e30f;
    for(int i=0;i<NAV_COUNT;i++) {
        int it=S_NAV[i].item;
        if(!menu_nav_enabled(it) || it==s_focus) continue;
        float cx=S_NAV[i].x+S_NAV[i].w*0.5f, cy=S_NAV[i].y+S_NAV[i].h*0.5f;
        float ddx=cx-ox, ddy=cy-oy;
        float main  = dx ? ddx*(float)dx : ddy*(float)dy;
        float cross = dx ? fabsf(ddy) : fabsf(ddx);
        if(main<16.0f) continue;              /* 不在该方向的正前方 */
        /* 方向带：冒险按钮与三块模式石牌的水平中心只差 1.8px，若只判
         * 半平面，按 ← 会被正下方的小游戏牌抢走。要求主轴投影占优，
         * 既排除「几乎正上 / 正下」的误判，也排除斜对角的远项。 */
        if(cross>main*1.5f) continue;
        float score=main+cross*3.0f;
        if(score<best_score) { best_score=score; best=it; }
    }
    if(best<0) {
        /* 边缘环绕：绕到该方向的对侧边界，优先保持同一行 / 同一列，
         * 对侧边界距离只作次级权重，免得从顶部绕回时跳到屏幕另一角。 */
        for(int i=0;i<NAV_COUNT;i++) {
            int it=S_NAV[i].item;
            if(!menu_nav_enabled(it) || it==s_focus) continue;
            float cx=S_NAV[i].x+S_NAV[i].w*0.5f, cy=S_NAV[i].y+S_NAV[i].h*0.5f;
            float edge,cross;
            if(dx>0)      { edge=cx;        cross=fabsf(cy-oy); }
            else if(dx<0) { edge=960.0f-cx; cross=fabsf(cy-oy); }
            else if(dy>0) { edge=cy;        cross=fabsf(cx-ox); }
            else          { edge=544.0f-cy; cross=fabsf(cx-ox); }
            float score=edge*0.5f+cross*3.0f;
            if(score<best_score) { best_score=score; best=it; }
        }
    }
    if(best>=0) s_focus=best;
}
/* 商店专用：把按钮底图自己再画一遍、加法混合，做成轻微呼吸高光。
 * 落点与缩放跟 draw_original(s_store,405,482) 完全相同（r->x/y、SX/SY），
 * 所以高光永远贴着钥匙本体，不存在对齐问题。 */
static void menu_draw_focus_highlight(void) {
    if(s_focus<0 || !menu_nav_enabled(s_focus) || !menu_nav_need_hi(s_focus)) return;
    const MenuNavRect *r=menu_nav_rect(s_focus);
    if(!r || !s_store) return;
    float ph=s_store_glow_t/STORE_GLOW_PERIOD;
    ph-=floorf(ph);
    /* 1-cos：最暗->最亮->最暗，两端斜率为 0，视觉上没有硬切换 */
    float k=0.5f-0.5f*cosf(ph*6.28318531f);
    unsigned int v=(unsigned int)(STORE_GLOW_MIN+(STORE_GLOW_MAX-STORE_GLOW_MIN)*k+0.5f);
    if(v>255u) v=255u;
    vita2d_set_blend_mode_add(1);
    vita2d_draw_texture_tint_scale(s_store,r->x,r->y,
                                   r->w/130.0f,r->h/89.0f,RGBA8(v,v,v,255));
    vita2d_set_blend_mode_add(0);
}

static int adventure_target_index(void) {
    int count=app_level_count();
    int index=app.max_unlocked;
    if(index<0)index=0;
    if(count<=0)return -1;
    if(index>=count)index=count-1;
    return index;
}
/* Preload the known, fixed pieces of the next pick/battle screen. Do NOT
 * attempt dynamic seed or zombie animation pages here: the player has not
 * selected a deck, and those pages share a bounded LRU cache with the hand. */
static void menu_adventure_prewarm_one(unsigned step) {
    const TowerDefenseLevelConfig *level=
        s_adventure_target_index>=0?app_level_at(s_adventure_target_index):NULL;
    int background=-1;
    uint64_t started=sceKernelGetProcessTimeWide();
    switch(step) {
    case 0:
        if(level) {
            background=battle_map_background_sprite(level);
            render_prewarm_background(background);
        }
        break;
    case 1:
        if(level)battle_render_background_prepare(level);
        break;
    case 2: render_plant_card_prewarm_one(0);break;
    case 3: (void)original_seed_bank_texture();break;
    case 4: battle_render_assets_prewarm_one(BART_PACKET_FRAME);break;
    case 5: battle_render_assets_prewarm_one(BART_CARD_SLOT);break;
    case 6: battle_render_assets_prewarm_one(BART_SUN_BAR);break;
    case 7: battle_render_assets_prewarm_one(BART_FLAG_METER);break;
    case 8: battle_render_assets_prewarm_one(BART_FLAG_METER_PARTS);break;
    case 9: battle_render_assets_prewarm_one(BART_FLAG_METER_LEVEL);break;
    case 10: battle_render_assets_prewarm_one(BART_SHOVEL);break;
    case 11: battle_render_assets_prewarm_one(BART_CANNON_MARK);break;
    case 12: battle_render_assets_prewarm_one(BART_CANNON_SHADOW);break;
    case 13: render_plant_card_prewarm_one(1);break;
    case 14: render_plant_card_prewarm_one(2);break;
    case 15: battle_render_assets_prewarm_one(BART_INSPIRATION);break;
    default: return;
    }
    pvz_log_adventure_prewarm(step,
        (unsigned long long)(sceKernelGetProcessTimeWide()-started),
        s_adventure_target_index,background);
}

int menu_prewarm_adventure(void) {
    if (s_adventure_target_index < 0 || s_adventure_prewarm_step > ADV_PREWARM_COUNT ||
        !texture_memory_can_preload(4ULL * 1024 * 1024, NULL)) return 0;
    /* 预览页放在第一步入队，而不是最后一步：后面 16 步预热 + 玩家在主菜单
     * 停留的每一帧都会由 prepare 预算推进它们，排到最后等于白预热。 */
    if (s_adventure_prewarm_step == 0)
        battle_request_entry_pages(app_level_at(s_adventure_target_index));
    if (s_adventure_prewarm_step < ADV_PREWARM_COUNT)
        menu_adventure_prewarm_one(s_adventure_prewarm_step);
    ++s_adventure_prewarm_step;
    return 1;
}

static vita2d_texture *menu_medal(void) {
    return app_gold_sunflower() ? s_sunflower[1] :
           app_silver_sunflower() ? s_sunflower[0] : NULL;
}

void menu_enter(void) {
    medal_holding = medal_pinned = 0;
    if (s_menu_entered)
        s_challenge_age = CHALLENGE_DELAY + CHALLENGE_POP_SEC;
    s_menu_entered = 1;
    /* v224：进主菜单不预设焦点，玩家第一次按方向键才出现选中框 */
    s_focus=-1;
    s_prev_ax=(int)input_axis_x(); s_prev_ay=(int)input_axis_y();
    s_notice_t=0.0f;
    s_adventure_starting=0; s_adventure_start_time=0.0f;
    s_adventure_prewarm_step=0;
    s_adventure_target_index=adventure_target_index();
    for(int frame=0; frame<25; frame+=4) {
        png_sprite_page_request_ex("zen_v2/selector_hand_body.png",25,frame,0);
        png_sprite_page_request_ex("zen_v2/selector_hand_dirt.png",25,frame,0);
    }
    if(!s_loaded) {
        s_loaded=1;
        s_name_font=asset_load_font("app0:assets/comicbd.ttf");
        s_background=asset_load_png_menu("app0:assets/game/menu/wide_background_960x544.png");
        s_front=asset_load_png_menu("app0:assets/game/menu/main_front_960x544.png");
        s_challenge=asset_load_png_menu("app0:assets/game/menu/challenge_rock.png");
        s_adventure[0]=asset_load_png_menu("app0:assets/game/menu/classic_adventure.png");
        s_adventure[1]=asset_load_png_menu("app0:assets/game/menu/classic_adventure_highlight.png");
        s_modes[0]=asset_load_png_menu("app0:assets/game/menu/mode_minigames.png");
        s_modes[1]=asset_load_png_menu("app0:assets/game/menu/mode_puzzle.png");
        s_modes[2]=asset_load_png_menu("app0:assets/game/menu/mode_survival.png");
        /* 三块石牌的高光图（用户绘制）。已由 tools/gen_menu_highlight.py 规整到
         * 与底图同尺寸、同外框，所以能和底图共用同一组绘制坐标。 */
        s_modes_hi[0]=asset_load_png_menu("app0:assets/game/menu/mode_minigames_highlight.png");
        s_modes_hi[1]=asset_load_png_menu("app0:assets/game/menu/mode_puzzle_highlight.png");
        s_modes_hi[2]=asset_load_png_menu("app0:assets/game/menu/mode_survival_highlight.png");
        s_options=asset_load_png_menu("app0:assets/game/menu/options.png");
        s_help=asset_load_png_menu("app0:assets/game/menu/help.png");
        s_store=asset_load_png_menu("app0:assets/game/menu/classic_store.png");
        s_options_hi=asset_load_png_menu("app0:assets/game/menu/options_highlight.png");
        s_help_hi=asset_load_png_menu("app0:assets/game/menu/help_highlight.png");
        s_challenge_hi=asset_load_png_menu("app0:assets/game/menu/challenge_rock_highlight.png");
        s_quit[0]=asset_load_png_menu("app0:assets/game/menu/quit_0.png");
        s_quit[1]=asset_load_png_menu("app0:assets/game/menu/quit_1.png");
        s_pedestal=asset_load_png_menu("app0:assets/game/menu/achievements_pedestal.png");
        s_pedestal_press=asset_load_png_menu("app0:assets/game/achievements/Achievements_pedestal_press.png");
        /* v201：两张向日葵奖章同时进 ux0 数据包和主 VPK 的 app0，
         * 先查数据包再回退内嵌，只覆盖其中一处也能显示。 */
        {
            static const char *const rel[2]={
                "assets/game/menu/silver_sunflower.png",
                "assets/game/menu/gold_sunflower.png"};
            char path[256];
            for(int i=0;i<2;i++)
                if(animation_data_path(path,sizeof(path),rel[i]))
                    s_sunflower[i]=asset_load_png_menu(path);
        }
        s_woodsign=asset_load_png_menu("app0:assets/game/menu/woodsign.png");
        s_sign2[0]=asset_load_png_menu("app0:assets/game/menu/woodsign2.png");
        s_sign2[1]=asset_load_png_menu("app0:assets/game/menu/woodsign2_press.png");
        s_sign3[0]=asset_load_png_menu("app0:assets/game/menu/woodsign3.png");
        s_sign3[1]=asset_load_png_menu("app0:assets/game/menu/woodsign3_press.png");
        s_almanac[0]=asset_load_png_menu("app0:assets/game/menu/almanac.png");
        s_almanac[1]=asset_load_png_menu("app0:assets/game/menu/almanac_highlight.png");
        s_zen[0]=asset_load_png_menu("app0:assets/game/menu/zen_garden.png");
        s_zen[1]=asset_load_png_menu("app0:assets/game/menu/zen_garden_highlight.png");
        s_bubble=asset_load_png_menu("app0:assets/game/menu/plantspeechbubble.png");
        s_drop=asset_load_png_menu("app0:assets/game/menu/waterdrop.png");
    }
}
/* Release every menu-exclusive texture when leaving MENU. Menu state and
 * profile data survive; only GPU assets and the private name font are freed.
 * A single fence covers the last submitted menu frame. Re-entering MENU
 * reloads via menu_enter(), and the USER quota is refunded per texture. */
void menu_leave(void) {
 if(!s_loaded)return;
 vita2d_wait_rendering_done();
 asset_free_png_menu(&s_background);
 asset_free_png_menu(&s_front);
 asset_free_png_menu(&s_challenge);
 for(int i=0;i<2;i++) {
  asset_free_png_menu(&s_sunflower[i]);
  asset_free_png_menu(&s_adventure[i]);
  asset_free_png_menu(&s_quit[i]);
  asset_free_png_menu(&s_sign2[i]);
  asset_free_png_menu(&s_sign3[i]);
  asset_free_png_menu(&s_almanac[i]);
  asset_free_png_menu(&s_zen[i]);
 }
 for(int i=0;i<3;i++) {
  asset_free_png_menu(&s_modes[i]);
  asset_free_png_menu(&s_modes_hi[i]);
 }
 asset_free_png_menu(&s_options);
 asset_free_png_menu(&s_help);
 asset_free_png_menu(&s_store);
 asset_free_png_menu(&s_options_hi);
 asset_free_png_menu(&s_help_hi);
 asset_free_png_menu(&s_challenge_hi);
 asset_free_png_menu(&s_pedestal);
 asset_free_png_menu(&s_pedestal_press);
 asset_free_png_menu(&s_woodsign);
 asset_free_png_menu(&s_bubble);
 asset_free_png_menu(&s_drop);
 if(s_name_font){vita2d_free_font(s_name_font);s_name_font=NULL;}
 s_loaded=0;
 s_adventure_starting=0;
 s_notice_t=0.0f;
 s_notice=NULL;
}
/* 模式石牌的焦点表现就是「换一张提亮图」，没有额外的描边/填充层：
 * 冒险、图鉴、禅境都是这个机制，四个入口保持一套观感。
 * 底图与高光图同尺寸同外框（见 tools/gen_menu_highlight.py），所以
 * MODE_TEX_X / MODE_TEX_Y 同时是两者的落点。 */

static void menu_activate(int item) {
    if (!menu_nav_enabled(item)) return;
    /* v225：主菜单 13 个按钮的统一反馈音（维护者 2026-11-12「主菜单按钮
     * 点了没有按钮声音，都接入一下」）。放在函数入口而不是各分支里：
     *   · 触摸命中和 × 焦点确认都经过这里，连「尚未开放 / 档案读取失败」
     *     这类只弹提示的按钮也有一声反馈；
     *   · 点菜单空白处不会误响（全局 UI 音已排除 SCENE_MENU）。
     * 必须用 carry：下面绝大多数分支会 app_goto() → audio_sfx_stop_all()，
     * 普通音效在同一帧入队后立即被清空，听起来就是「按钮没声音」。
     * 放在最开头也保证它排在 app_goto 之前入队。 */
    audio_sfx_play_carry("ButtonPress");
    if(item==ITEM_ADVENTURE) {
        if(s_adventure_starting)return; /* Tap/CROSS in the same intro must not reset it. */
        s_focus=ITEM_ADVENTURE;
        s_adventure_starting=1; s_adventure_start_time=0.0f;
        s_adventure_target_index=adventure_target_index();
        for(int frame=0; frame<25; frame+=4) {
            png_sprite_page_request_ex("zen_v2/selector_hand_body.png",25,frame,0);
            png_sprite_page_request_ex("zen_v2/selector_hand_dirt.png",25,frame,0);
        }
        /* 接下来 4.5s 手部动画里 menu_can_prewarm() 恒为假（s_adventure_starting
         * 让主菜单预热整段停摆），而动画结束就直接 app_goto(SCENE_PICK) 画草坪
         * 僵尸预览。所以点冒险的这一刻就要把预览页入队：主循环的
         * png_sprite_cache_prepare_budget() 不看 menu_can_prewarm，这 4.5s 里
         * 每帧 ~5ms 的解码窗口正好把它们解完。 */
        battle_request_entry_pages(app_level_at(s_adventure_target_index));
        audio_bgm_stop_now();
        audio_bgm_play("SelectorZombieHand",0);
        audio_sfx_play("DirtRise");
    }
    /* 原版菜单第二项 minigames：进入模拟 ChallengeScreen 的模式选择 UI，
     * 默认「全部」小游戏平铺 5x4=20 格/页；挑战页是同界面第 4 页签，
     * 也可按 □ 一步直达，不需要额外按钮破坏原版布局。 */
    else if(item==ITEM_MINIGAMES) { modes_request_tab(0); app_goto(SCENE_MODES); }
    else if(item==ITEM_PUZZLE)    { modes_request_tab(1); app_goto(SCENE_MODES); }
    else if(item==ITEM_SURVIVAL)  { modes_request_tab(2); app_goto(SCENE_MODES); }
    /* 挑战：杂交版的挑战页，UI 复用模式选择（mode_ui），关卡取 MODE_TABS[3] 的挑战关卡表。 */
    else if(item==ITEM_CHALLENGE) { modes_request_tab(3); app_goto(SCENE_MODES); }
    else if(item==ITEM_ACHIEVEMENTS) app_goto(SCENE_ACHIEVEMENTS);
    else if(item==ITEM_ZEN) app_goto(SCENE_ZEN);
    else if(item==ITEM_ALMANAC) app_goto(SCENE_ALMANAC);
    else if(item==ITEM_SIGN2 || item==ITEM_PROFILE) { if(profile_ready()) app_goto(SCENE_PROFILES); else { s_notice="玩家档案读取失败"; s_notice_t=2.0f; } }
    else if(item==ITEM_SIGN3) { s_notice="僵尸形象制作尚未开放"; s_notice_t=2.0f; }
    else if(item==ITEM_STORE) {
        if(app_shop_unlocked()) app_goto(SCENE_SHOP);
    }
    else if(item==ITEM_OPTIONS) app_goto(SCENE_OPTIONS);
    else if(item==ITEM_HELP) app_goto(SCENE_HELP);
    else if(item==ITEM_DEBUG && debug_access_allowed()) app_goto(SCENE_GALLERY);
    else if(item==ITEM_QUIT) app_goto(SCENE_COUNT);
}
int menu_can_prewarm(void) {
    return !s_adventure_starting && s_challenge_age >= CHALLENGE_DELAY + CHALLENGE_POP_SEC;
}
int menu_adventure_hand_held(void) {
    /* The hand's animation clamps to frame 24 at 30fps. Only use the
     * existing still portion, never extend the transition. */
    return s_adventure_starting && s_adventure_start_time >= 24.0f / 30.0f;
}

void menu_update(float dt) {
    if (s_challenge_age < CHALLENGE_DELAY + CHALLENGE_POP_SEC) {
        float previous = s_challenge_age;
        /* A slow frame should not skip a large part of the slide. */
        s_challenge_age += dt < 1.0f / 30.0f ? dt : 1.0f / 30.0f;
        if (previous < CHALLENGE_DELAY && s_challenge_age >= CHALLENGE_DELAY)
            audio_sfx_play("ButtonPress");
    }
    s_store_glow_t+=dt;
    if(s_adventure_starting) {
        s_adventure_start_time+=dt;
        if(s_adventure_start_time>=4.5f) {
            s_adventure_starting=0;
            app.level_index=s_adventure_target_index>=0?
                s_adventure_target_index:adventure_target_index();
            app.picked_count=0;
            app_goto(SCENE_PICK);
        }
        return;
    }
    if(s_notice_t>0.0f) s_notice_t-=dt;

    /* v224：十字键 + 摇杆统一走二维方向导航。一帧只走一步，避免同时按
     * 两个方向时连跳；摇杆只在「从未偏转拨到偏转」的那一帧触发一次。 */
    int ax=(int)input_axis_x(), ay=(int)input_axis_y();
    int mx=0,my=0;
    if     (input_repeat(SCE_CTRL_UP))    my=-1;
    else if(input_repeat(SCE_CTRL_DOWN))  my= 1;
    else if(input_repeat(SCE_CTRL_LEFT))  mx=-1;
    else if(input_repeat(SCE_CTRL_RIGHT)) mx= 1;
    else {
        if(ax && ax!=s_prev_ax) mx=ax;
        else if(ay && ay!=s_prev_ay) my=ay;
    }
    s_prev_ax=ax; s_prev_ay=ay;
    if (inp.tap || inp.pressed) medal_pinned = 0;
    if (medal_holding) {
        if (inp.touch_down) {
            int dx = inp.touch_x - medal_hold_x, dy = inp.touch_y - medal_hold_y;
            if (dx*dx + dy*dy <= 144 && medal_hold_time >= 0.0f) medal_hold_time += dt;
            else medal_hold_time = -1.0f;
            return;
        }
        medal_holding = 0;
        if (inp.tap_released && medal_hold_time >= 0.45f) medal_pinned = 1;
        else if (inp.tap_released && medal_hold_time >= 0.0f) menu_activate(ITEM_ACHIEVEMENTS);
        return;
    }
    /* 无焦点时 × 不触发任何按钮（用户要求「不要一开始就锁定目标」） */
    if(inp.pressed&SCE_CTRL_CROSS) { if(s_focus>=0) { menu_activate(s_focus); return; } }
    if(inp.tap) {
        vita2d_texture *medal = menu_medal();
        if (medal) {
            float w = vita2d_texture_get_width(medal) * MEDAL_SCALE;
            float h = vita2d_texture_get_height(medal) * MEDAL_SCALE;
            if (ui_hit_rect(inp.tap_x,inp.tap_y,MEDAL_CX-w*0.5f,MEDAL_BOTTOM-h,w,h)) {
                medal_holding = 1;
                medal_hold_time = 0.0f;
                medal_hold_x = inp.tap_x;
                medal_hold_y = inp.tap_y;
                return;
            }
        }
        if(ui_hit_rect(inp.tap_x,inp.tap_y,MEDAL_HIT_X,MEDAL_HIT_Y,MEDAL_HIT_W,MEDAL_HIT_H)) {
            menu_activate(ITEM_ACHIEVEMENTS); return;
        }
        /* 命中矩形与 S_NAV[] 同源；命中后先同步焦点，触屏与键盘看到
         * 的始终是同一个选中项。 */
        int hit=-1;
        if(ui_hit_rect(inp.tap_x,inp.tap_y,42.0f,58.0f,262.0f,61.0f)) hit=ITEM_PROFILE;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,SIGN3_X,SIGN3_Y,SIGN3_W,SIGN3_H)) hit=ITEM_SIGN3;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,SIGN2_X,SIGN2_Y,SIGN2_W,SIGN2_H)) hit=ITEM_SIGN2;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,ALMANAC_X,ALMANAC_Y,ALMANAC_W,ALMANAC_H)) hit=ITEM_ALMANAC;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,ZEN_X,ZEN_Y,ZEN_W,ZEN_H)) hit=ITEM_ZEN;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,ADVENTURE_X,ADVENTURE_Y,ADVENTURE_W,ADVENTURE_H)) hit=ITEM_ADVENTURE;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,MODE_HIT_X,MODE_HIT_Y0,MODE_HIT_W,MODE_HIT_H)) hit=ITEM_MINIGAMES;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,MODE_HIT_X,MODE_HIT_Y1,MODE_HIT_W,MODE_HIT_H)) hit=ITEM_PUZZLE;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,MODE_HIT_X,MODE_HIT_Y2,MODE_HIT_W,MODE_HIT_H)) hit=ITEM_SURVIVAL;
        else if(menu_nav_enabled(ITEM_CHALLENGE) && ui_hit_rect(inp.tap_x,inp.tap_y,menu_challenge_x(),CHALLENGE_Y,CHALLENGE_W,CHALLENGE_H)) hit=ITEM_CHALLENGE;
        else if(menu_nav_enabled(ITEM_STORE) && ui_hit_rect(inp.tap_x,inp.tap_y,MENU_X+405.0f*SX,482.0f*SY,130.0f*SX,89.0f*SY)) hit=ITEM_STORE;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,MENU_X+565.0f*SX,490.0f*SY,81.0f*SX,31.0f*SY)) hit=ITEM_OPTIONS;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,MENU_X+647.0f*SX,529.0f*SY,48.0f*SX,22.0f*SY)) hit=ITEM_HELP;
        else if(debug_access_allowed() && ui_hit_rect(inp.tap_x,inp.tap_y,DEBUG_X,DEBUG_Y,DEBUG_W,DEBUG_H)) hit=ITEM_DEBUG;
        else if(ui_hit_rect(inp.tap_x,inp.tap_y,QUIT_X,QUIT_Y,QUIT_W,QUIT_H)) hit=ITEM_QUIT;
        if(hit>=0) { s_focus=hit; menu_activate(hit); }
    }
    /* v376：方向导航挪到触摸之后 —— 摇杆漂移 / 方向键变化的那一帧不再
     * 抢先 return 把同帧 tap 吞掉。手柄逻辑不变：仍要选中 -> × 确认。 */
    if(mx||my) { menu_nav_move(mx,my); return; }
}
/* 使用参考动画轨道的原坐标及原始图片尺寸。 */
static void draw_original(vita2d_texture *tex,float x,float y) {
    if(tex) vita2d_draw_texture_scale(tex,MENU_X+x*SX,y*SY,SX,SY);
}
/* v281b：一个数字位。(cx,cy) 是文字中心，baseline 偏移照抄
 * scene_shop.c::draw_fzjz_center_outline 的 0.35*size 口径。
 * 字体必须是戴夫商店「禅境花园」按钮（pvz_nav_button.h）同款：
 * pvz_font_fzjz() = pvz_fzjz.ttf 全局单例。**别换回 s_name_font
 * (comicbd.ttf)**，那是主菜单玩家名牌字体，不是按钮字体。
 * 字号仍按黑条高度取 14（按钮那个是 20），颜色仍按原版取白，
 * 只统一字体族；缺字体时退回通用 draw_text。 */
static void menu_draw_progress_digit(float cx,float cy,int v){
    char b[8];
    vita2d_font *font=pvz_font_fzjz();
    snprintf(b,sizeof(b),"%d",v);
    if(font){
        unsigned size=ADV_PROG_FONT_SIZE;
        while(size>10u && (float)vita2d_font_text_width(font,size,b)>ADV_PROG_MAX_W) size--;
        float tw=(float)vita2d_font_text_width(font,size,b);
        int bx=(int)(cx-tw*0.5f+0.5f),by=(int)(cy+(float)size*0.35f+0.5f);
        /* 黑条本就是深色，1px 黑描边只为压住数字边缘锯齿；白色主体照原版。 */
        static const int off[4][2]={{-1,0},{1,0},{0,-1},{0,1}};
        for(int i=0;i<4;i++)
            vita2d_font_draw_text(font,bx+off[i][0],by+off[i][1],RGBA8(0,0,0,255),size,b);
        vita2d_font_draw_text(font,bx,by,ADV_PROG_COLOR,size,b);
    } else {
        draw_text_center(cx,cy-9.0f,2.0f,ADV_PROG_COLOR,b);
    }
}
/* 最新进度 = app.max_unlocked（点「开始冒险」进的也是这一关）。章号 / 关号
 * 与 scene_select.c::label() 同源，删关插关后自动跟着走。 */
static void menu_draw_adventure_progress(void){
    int idx=app.max_unlocked,ci=0,i,f,len;
    if(idx<0) idx=0;
    if(idx>=app_level_count()) idx=app_level_count()-1;
    for(i=0;i<app_chapter_count();i++){
        f=app_chapter_first(i); len=app_chapter_len(i);
        if(idx>=f && idx<f+len){ ci=i; break; }
    }
    menu_draw_progress_digit(ADV_PROG_STAGE_CX,ADV_PROG_STAGE_CY,app_chapter_no(ci));
    menu_draw_progress_digit(ADV_PROG_SUB_CX,ADV_PROG_SUB_CY,idx-app_chapter_first(ci)+1);
}
/* v259：画一层手帧（手层 / 泥土层共用）。mul 是相对原 1.0 倍的缩放，
 * 锚点始终是「中心 x、底边 y 不变」，所以两层无论放大缩小，根部都留在
 * 同一个草丛位置。v260 增加 dx（屏幕像素横向偏移）：只有手层传
 * -HAND_BODY_SHIFT_X，泥土层传 0，于是两层可以独立挪位。
 * v261 再增加 dy（同口径的纵向偏移），泥土层用它往上抬 5 像素。
 * 调用方负责包住 png_sprite_cache_begin/end_draw。 */
static void menu_draw_hand_layer(const char *rel,int frame,float mul,float dx,float dy) {
    int local=0,pages=0;
    vita2d_texture *tex=png_sprite_page(rel,25,frame,&local,&pages);
    if(!tex || pages<=0) return;
    float w=(float)vita2d_texture_get_width(tex)/pages;
    float h=(float)vita2d_texture_get_height(tex);
    float sx=SX*mul, sy=SY*mul;
    float x=MENU_X+185.0f*SX-(w*sx-w*SX)*0.5f+dx;
    float y=276.0f*SY-(h*sy-h*SY)+dy;
    vita2d_draw_texture_part_scale(tex,x,y,local*w,0,w,h,sx,sy);
}
void menu_draw(void) {
    /* 宽背景已是 960x544 满屏，1:1 直接铺；MENU_X/SCALE 只用于按钮与命中区 */
    if(s_background)
        vita2d_draw_texture_scale(s_background,0,0,1.0f,1.0f);
    /* 左上角木牌：纯装饰，不参与焦点 */
    if(s_woodsign) vita2d_draw_texture_scale(s_woodsign,WS_X,WS_Y,WIDE_SX,WIDE_SY);
    {
        const char *player=profile_name(profile_active());
        unsigned int color=(s_focus==ITEM_PROFILE || (inp.touch_down && ui_hit_rect(inp.touch_x,inp.touch_y,42.0f,58.0f,262.0f,61.0f))) ?
            RGBA8(104,229,50,255) : RGBA8(255,246,201,255);
        /* 命名牌上的玩家名：基准字号 17 缩 10% → 15.3（上限仍按牌宽 245 自适应） */
        if(s_name_font) {
            float size=15.3f;
            while(size>7.2f && vita2d_font_text_width(s_name_font,size,player)>245)size-=1.0f;
            vita2d_font_draw_text(s_name_font,179-vita2d_font_text_width(s_name_font,size,player)/2,103,color,size,player);
        } else draw_text_center(179.0f,90.5f,11.7f/7.0f,color,player);
    }
    if(s_sign2[s_focus==ITEM_SIGN2 && s_sign2[1] ? 1 : 0])
        vita2d_draw_texture_scale(s_sign2[s_focus==ITEM_SIGN2 && s_sign2[1] ? 1 : 0],SIGN2_X,SIGN2_Y,WIDE_SX,WIDE_SY);
    if(s_sign3[s_focus==ITEM_SIGN3 && s_sign3[1] ? 1 : 0])
        vita2d_draw_texture_scale(s_sign3[s_focus==ITEM_SIGN3 && s_sign3[1] ? 1 : 0],SIGN3_X,SIGN3_Y,WIDE_SX,WIDE_SY);
    vita2d_texture *pedestal=s_focus==ITEM_ACHIEVEMENTS && s_pedestal_press ? s_pedestal_press:s_pedestal;
    if(pedestal) vita2d_draw_texture(pedestal,PEDE_X,PEDE_Y);
    /* v201：银=主线最后一关通关；金=银 + 全模式通关，金替换银（同一位置）。
     * 画在前景灌木之前：灌木只压石台下缘，奖章坐在台顶不会被遮。 */
    {
        vita2d_texture *m = menu_medal();
        if(m) {
            float w=(float)vita2d_texture_get_width(m)*MEDAL_SCALE;
            float h=(float)vita2d_texture_get_height(m)*MEDAL_SCALE;
            vita2d_draw_texture_scale(m,MEDAL_CX-w*0.5f,MEDAL_BOTTOM-h,
                                      MEDAL_SCALE,MEDAL_SCALE);
        }
    }
    /* 前景灌木丛：原图已是 960x544，贴 (0,0) 即左下角对齐屏幕左下角；
       内容只占左下角一块，用来压住成就底座下缘。
       v259：手不在这里画 —— 它在 menu_draw 末尾盖住所有 UI，最后由
       FRONT_STRIP_* 两条带子把这层草叶压到手根上。 */
    if(s_front) vita2d_draw_texture(s_front,0.0f,0.0f);
    /* 禅境花园水壶入口：可聚焦，确认后进入 SCENE_ZEN */
    if(s_zen[0]) vita2d_draw_texture_scale(s_zen[0],ZEN_X,ZEN_Y,WIDE_SX,WIDE_SY);
    if(s_focus==ITEM_ZEN && s_zen[1])
        vita2d_draw_texture_scale(s_zen[1],ZEN_X,ZEN_Y,WIDE_SX,WIDE_SY);
    /* 气泡/水滴：原版 GameSelector.cpp:690 由 PlantsNeedWater() 驱动。
       禅境存档已在 app_init() 载入，这里直接查 zen_plants_need_water()。 */
    if(zen_plants_need_water()) {
        if(s_bubble) vita2d_draw_texture_scale(s_bubble,BUBBLE_X,BUBBLE_Y,WIDE_SX,WIDE_SY);
        if(s_drop) vita2d_draw_texture_scale(s_drop,DROP_X,DROP_Y,WIDE_SX,WIDE_SY);
    }
    /* 三个模式入口：焦点时直接换成高光石牌，非焦点用底图。
     * 三块牌按 ITEM_MINIGAMES..ITEM_SURVIVAL 的顺序与 MODE_TEX_* 一一对应。 */
    for(int i=0;i<3;i++) {
        int on = (s_focus == ITEM_MINIGAMES + i);
        draw_original(on && s_modes_hi[i] ? s_modes_hi[i] : s_modes[i],
                      MODE_TEX_X[i], MODE_TEX_Y[i]);
    }
    /* 高亮是叠加层，不能把它当成独立按钮图像。 */
    if(s_adventure_starting && s_adventure[0]) {
        unsigned int tint=((int)(s_adventure_start_time*10.0f)%2==0) ?
            RGBA8(80,80,80,255) : RGBA8(255,255,255,255);
        vita2d_draw_texture_tint_scale(s_adventure[0],ADVENTURE_X,ADVENTURE_Y,SX,SY,tint);
    } else {
        draw_original(s_adventure[0],405.0f,65.0f);
        if(s_focus==ITEM_ADVENTURE) draw_original(s_adventure[1],405.0f,65.0f);
    }
    /* v281：进度数字压在按钮（含焦点高亮图）之上，免得被高亮图盖掉。 */
    menu_draw_adventure_progress();
    /* 原版三个花瓶：选项和帮助暂未实现，退出接入现有退出流程。 */
    if(menu_nav_enabled(ITEM_STORE)) draw_original(s_store,405.0f,482.0f);
    /* 与底图完全相同的 draw_original 坐标换图，不能拿命中矩形坐标画，
     * 否则高亮字会偏 5px 左右（退出按钮的 Quit1/Quit2 也是这个口径）。 */
    draw_original(s_focus==ITEM_OPTIONS && s_options_hi ? s_options_hi : s_options,
                 565.0f,490.0f);
    draw_original(s_focus==ITEM_HELP   && s_help_hi    ? s_help_hi    : s_help,
                 647.0f,529.0f);
    draw_original(s_quit[s_focus==ITEM_QUIT && s_quit[1] ? 1 : 0],720.0f,515.0f);
    if(s_almanac[s_focus==ITEM_ALMANAC && s_almanac[1] ? 1 : 0])
        vita2d_draw_texture_scale(s_almanac[s_focus==ITEM_ALMANAC && s_almanac[1] ? 1 : 0],ALMANAC_X,ALMANAC_Y,ALMANAC_SCALE,ALMANAC_SCALE);
    if(s_challenge && s_challenge_age>=CHALLENGE_DELAY)
        vita2d_draw_texture(s_focus==ITEM_CHALLENGE && s_challenge_hi ?
                           s_challenge_hi : s_challenge,
                           menu_challenge_x(),CHALLENGE_Y);
    /* v259：手画在全部 UI 之后 —— 商店、图鉴书、禅境水壶都在它下面。
     * 只有前景草叶的两条带子随后压住手根（见 FRONT_STRIP_* 说明），
     * 那两条带子刻意避开水壶矩形，所以不会顺手把 UI 也盖掉。 */
    if(s_adventure_starting) {
        int frame=(int)(s_adventure_start_time*30.0f);
        if(frame>24) frame=24;
        png_sprite_cache_begin_draw();
        /* 泥土原本是叠在手之上的 rock 轨道，顺序必须保持：先手后泥土。
         * v260：只把手层左移 42 屏幕像素。
         * v261：泥土层单独往左上挪 21 / 5 屏幕像素，缩放仍 0.90 不变。 */
        menu_draw_hand_layer("zen_v2/selector_hand_body.png",frame,HAND_SCALE,-HAND_BODY_SHIFT_X,0.0f);
        menu_draw_hand_layer("zen_v2/selector_hand_dirt.png",frame,HAND_DIRT_SCALE,-HAND_DIRT_SHIFT_X,-HAND_DIRT_SHIFT_Y);
        png_sprite_cache_end_draw();
        if(s_front) {
            vita2d_draw_texture_part_scale(s_front,
                FRONT_STRIP_A_X,FRONT_STRIP_A_Y,
                FRONT_STRIP_A_X,FRONT_STRIP_A_Y,
                FRONT_STRIP_A_W,FRONT_STRIP_A_H,1.0f,1.0f);
            vita2d_draw_texture_part_scale(s_front,
                FRONT_STRIP_B_X,FRONT_STRIP_B_Y,
                FRONT_STRIP_B_X,FRONT_STRIP_B_Y,
                FRONT_STRIP_B_W,FRONT_STRIP_B_H,1.0f,1.0f);
        }
    }
    if(debug_access_allowed()) {
    ui_panel(DEBUG_X,DEBUG_Y,DEBUG_W,DEBUG_H,
        s_focus==ITEM_DEBUG ? RGBA8(100,110,77,235) : RGBA8(51,57,50,220),
        s_focus==ITEM_DEBUG ? RGBA8(255,226,115,255) : RGBA8(155,157,140,255));
    ui_text_center(DEBUG_X+DEBUG_W*0.5f,DEBUG_Y+7.0f,2.0f,RGBA8(248,240,210,255),"僵尸展示");
    }
    /* 商店的焦点高亮 PNG 画在最上层，免得被前景灌木 / 调试面板盖掉。 */
    menu_draw_focus_highlight();
    if (app.scene == SCENE_MENU && (medal_pinned || (medal_holding && medal_hold_time >= 0.45f))) {
        int gold = app_gold_sunflower();
        char desc[240];
        if (gold)
            snprintf(desc, sizeof(desc), "墓碑吞噬者帮你从埃德加的坟墓里找到了这盏奖杯，他现在属于你！\n你已经通关了%d回。",
                     app.adventure_clear_count);
        else
            snprintf(desc, sizeof(desc), "你已经通关%d回。", app.adventure_clear_count);
        ui_info_box(MEDAL_CX-35, MEDAL_BOTTOM-95, 70, 95, 946,
                    gold ? "金色向日葵" : "银色向日葵", desc);
    }
    if(s_notice_t>0.0f) {
        ui_panel(320,230,320,64,RGBA8(24,32,22,245),RGBA8(255,226,90,255));
        ui_text_center(480,249,2.4f,RGBA8(255,240,200,255),s_notice);
    }
}
