/* 宝石迷阵专用规则保留在 gameplay/beghouled.c。
 * 场景沿用普通战斗前院、植物姿势、进度条和暂停菜单。 */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <vita2d.h>

#include "app.h"
#include "almanac_progress.h"
#include "scene.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "gameplay/beghouled.h"
#include "battle_map.h"
#include "battle_render.h"
#include "battle_render_assets.h"
#include "battle_render_background.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"
#include "orig/td_plant.h"
#include "grave_art.h"
#include "grave_art_cells.h"
#include "audio/audio_sfx.h"

static const TowerDefenseLevelConfig s_lawn = {.map = "Frontlawn"};
static const float BGH_CAMERA_X = 90.6f;
static float BX, BY, CW, CH;

#define BTN_Y 14.0f
#define BTN_H 29.0f
#define BTN_HINT_X 747.0f
#define BTN_MENU_X 839.0f
#define BTN_W 84.0f

#define SHOP_X 22.0f
#define SHOP_Y 93.0f
#define SHOP_W 52.0f
#define SHOP_H 70.0f
#define SHOP_GAP 12.0f

#define COL_TEXT      RGBA8(240, 240, 218, 255)
#define COL_DIM       RGBA8(150, 156, 138, 255)
#define COL_GOLD      RGBA8(255, 216, 80, 255)
#define COL_FRAME     RGBA8(255, 226, 90, 255)

static BghState s_bg;
static int s_req_mode;
static unsigned int s_round;
static double s_time;
static int s_cur_x, s_cur_y;
static int s_shop_focus;
static int s_drag, s_drag_sx, s_drag_sy;
static char s_msg[160];
static float s_msg_t;
static int s_win_done;

static int s_menu, s_menu_focus;
static float s_menu_age;
static const char *const s_menu_labels[4] = {"选择关卡", "重新开始", "主菜单", "返回"};
static const char *const s_confirm_labels[4] = {NULL, "确认重开", NULL, "取消"};

static void set_menu(int menu) {
    s_menu = menu;
    s_menu_focus = 3;
    s_menu_age = 0.0f;
    s_drag = 0;
}

void beghouled_request(int mode) {
	s_req_mode = (mode == BGH_MODE_TWIST) ? BGH_MODE_TWIST : BGH_MODE_SWAP;
}

static void set_msg(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(s_msg, sizeof(s_msg), fmt, ap);
	va_end(ap);
	s_msg_t = 2.6f;
}

/* 每次进入 / 重开换一个种子，不必依赖平台时钟。 */
static void bgh_restart(void) {
	uint32_t seed = 0x9E3779B9u ^ (uint32_t)(app.coins & 0xFFFFu) ^
	                (s_round++ * 2654435761u);
	bgh_init(&s_bg, s_req_mode, seed);
    zombie_sprite_reset_history();
	s_cur_x = 0;
	s_cur_y = 0;
	s_shop_focus = 0;
	set_menu(0);
	s_win_done = 0;
	s_msg[0] = '\0';
	s_msg_t = 0.0f;
	set_msg(s_req_mode == BGH_MODE_TWIST
	        ? "点一个 2x2 区域顺时针旋转，凑出三个同类"
	        : "点两格交换（也可拖动），凑出三个同类；目标 75 组");
}

void beghouled_enter(void) {
    BX = S(battle_map_grid_x(&s_lawn) - BGH_CAMERA_X);
    BY = S(battle_map_grid_y(&s_lawn));
    CW = S(battle_map_cell_w(&s_lawn));
    CH = S(battle_map_cell_h(&s_lawn));
    battle_render_background_prepare(&s_lawn);
    battle_render_assets_prewarm_one(BART_PICKER_SUN_PANEL);
    battle_render_assets_prewarm_one(BART_FLAG_METER);
	beghouled_request(s_req_mode);
	bgh_restart();
	s_time = 0.0;
}

/* ------------------------------------------------------------------
 * 输入
 * ------------------------------------------------------------------ */

static int board_hit(int tx, int ty, int *gx, int *gy) {
	float fx = ((float)tx - BX) / CW;
	float fy = ((float)ty - BY) / CH;
	if (fx < 0.0f || fy < 0.0f || fx >= BGH_COLS || fy >= BGH_ROWS) return 0;
	*gx = (int)fx;
	*gy = (int)fy;
	return 1;
}

static void shop_rect(int i, float *x, float *y, float *w, float *h) {
	*x = SHOP_X;
	*y = SHOP_Y + (float)i * (SHOP_H + SHOP_GAP);
	*w = SHOP_W;
	*h = SHOP_H;
}

static int shop_disabled(int item) {
	if (s_bg.score==0 || s_bg.win || s_bg.lost || s_bg.sun < bgh_cost(item)) return 1;
	if (item <= BGH_BUY_TALLNUT) return s_bg.upgrades[item] != 0;
	if (s_bg.phase == BGH_PHASE_SWAP || s_bg.phase == BGH_PHASE_CLEAR ||
	    s_bg.phase == BGH_PHASE_FALL) return 1;
	if (item == BGH_BUY_CRATER) return s_bg.craters <= 0;
	return 0;
}

static void do_buy(int item) {
	if (shop_disabled(item)) {
		audio_sfx_play("Bonk");
		set_msg(s_bg.sun < bgh_cost(item) ? "阳光不够" : "现在不能买这个");
		return;
	}
	if (bgh_buy(&s_bg, item)) {
		audio_sfx_play("CoinPick");
		set_msg(item == BGH_BUY_SHUFFLE ? "洗牌！" :
		        item == BGH_BUY_CRATER ? "弹坑已清除" : "升级完成，场上同类植物已更新");
	}
}

static void board_tap(int x, int y) {
	if (s_bg.win || s_bg.phase != BGH_PHASE_IDLE) return;
	if (s_bg.mode == BGH_MODE_TWIST) {
		int tx = x > BGH_COLS - 2 ? BGH_COLS - 2 : x;
		int ty = y > BGH_ROWS - 2 ? BGH_ROWS - 2 : y;
		if (bgh_try_twist(&s_bg, tx, ty)) {
			audio_sfx_play("ButtonPress");
			set_msg("转！");
		} else {
			audio_sfx_play("Bonk");
			set_msg("这一步凑不出三个同类");
		}
		return;
	}
	if (s_bg.sel_set &&
	    (s_bg.sel_x == x ? (s_bg.sel_y == y - 1 || s_bg.sel_y == y + 1)
	                     : (s_bg.sel_y == y &&
	                        (s_bg.sel_x == x - 1 || s_bg.sel_x == x + 1)))) {
		int sx = s_bg.sel_x, sy = s_bg.sel_y;
		if (bgh_try_swap(&s_bg, sx, sy, x, y)) {
			audio_sfx_play("ButtonPress");
			set_msg("换！");
		} else {
			audio_sfx_play("Bonk");
			set_msg("这一步凑不出三个同类");
		}
		s_drag = 0;
		return;
	}
	s_bg.sel_set = 1;
	s_bg.sel_x = x;
	s_bg.sel_y = y;
}

static void on_win(void) {
	if (s_win_done) return;
	s_win_done = 1;
	app.last_result = 1;
	app_mark_level_completed(app_level()->name);
	app_save_progress();
	audio_sfx_play("FireworkExplosion");
	set_msg("通关！");
}

void beghouled_update(float dt) {
	float x, y, w, h;
	int gx, gy, i, handled = 0, was_sel;

    if (s_bg.win && (inp.pressed & SCE_CTRL_CIRCLE)) { app_goto(SCENE_MODES); return; }
    if (s_menu) {
        s_menu_age += dt;
        if (inp.pressed & (SCE_CTRL_START | SCE_CTRL_CIRCLE)) {
            set_menu(s_menu == 2 ? 1 : 0);
            return;
        }
        int chosen = battle_pause_menu_choice(&s_menu_focus,
                                               s_menu == 2 ? s_confirm_labels : s_menu_labels);
        if (chosen < 0) return;
        audio_sfx_play("ButtonPress");
        if (s_menu == 2) {
            if (chosen == 1) bgh_restart();
            else set_menu(1);
        } else if (chosen == 0) app_goto(SCENE_MODES);
        else if (chosen == 1) set_menu(2);
        else if (chosen == 2) app_goto(SCENE_MENU);
        else set_menu(0);
        return;
    }
    if (!s_bg.win && ((inp.pressed & (SCE_CTRL_START | SCE_CTRL_CIRCLE)) ||
        (inp.tap && ui_hit_rect(inp.tap_x, inp.tap_y, BTN_MENU_X, BTN_Y, BTN_W, BTN_H)))) {
        set_menu(1);
        audio_sfx_play("ButtonPress");
        return;
    }
    s_time += (double)dt;
    if (s_msg_t > 0.0f) s_msg_t -= dt;

	/* 手柄：十字键移动光标，L/R 选商店，□ 购买，✕ 操作棋盘。 */
	if (input_repeat(SCE_CTRL_UP))    { if (s_cur_y > 0) s_cur_y--; }
	if (input_repeat(SCE_CTRL_DOWN))  { if (s_cur_y < BGH_ROWS - 1) s_cur_y++; }
	if (input_repeat(SCE_CTRL_LEFT))  { if (s_cur_x > 0) s_cur_x--; }
	if (input_repeat(SCE_CTRL_RIGHT)) { if (s_cur_x < BGH_COLS - 1) s_cur_x++; }
	if (inp.pressed & SCE_CTRL_LTRIGGER) {
		s_shop_focus = (s_shop_focus + BGH_BUY_COUNT - 1) % BGH_BUY_COUNT;
	}
	if (inp.pressed & SCE_CTRL_RTRIGGER) {
		s_shop_focus = (s_shop_focus + 1) % BGH_BUY_COUNT;
	}
	if (inp.pressed & SCE_CTRL_SQUARE) do_buy(s_shop_focus);
	if (inp.pressed & SCE_CTRL_CROSS) {
		if (s_bg.win) { app_goto(SCENE_MODES); return; }
		board_tap(s_cur_x, s_cur_y);
	}

	if (inp.tap) {
        if (!s_bg.win && ui_hit_rect(inp.tap_x, inp.tap_y, BTN_HINT_X, BTN_Y, BTN_W, BTN_H)) {
			bgh_hint_now(&s_bg);
			audio_sfx_play("ButtonPress");
			handled = 1;
		}
		for (i = 0; i < BGH_BUY_COUNT && !handled; i++) {
			shop_rect(i, &x, &y, &w, &h);
			if (ui_hit_rect(inp.tap_x, inp.tap_y, x, y, w, h)) {
				do_buy(i);
				handled = 1;
			}
		}
		if (!handled && s_bg.win &&
		    ui_hit_rect(inp.tap_x, inp.tap_y, 330.0f, 330.0f, 300.0f, 70.0f)) {
			app_goto(SCENE_MODES);
			return;
		}
		if (!handled && !s_bg.win && board_hit(inp.tap_x, inp.tap_y, &gx, &gy)) {
			was_sel = s_bg.sel_set;
			board_tap(gx, gy);
			s_cur_x = gx;
			s_cur_y = gy;
			if (!was_sel && !s_drag) {
				s_drag = 1;
				s_drag_sx = inp.tap_x;
				s_drag_sy = inp.tap_y;
			} else {
				s_drag = 0;
			}
		}
	}

	/* 拖拽：松手时按主方向做一次相邻交换（与点两下等价）。 */
	if (inp.tap_released && s_drag) {
		int dx = inp.rel_x - s_drag_sx;
		int dy = inp.rel_y - s_drag_sy;
		if (dx < 0) dx = -dx;
		if (dy < 0) dy = -dy;
		if ((dx > 22 || dy > 22) &&
		    board_hit(s_drag_sx, s_drag_sy, &gx, &gy)) {
			int tx = gx, ty = gy;
			if (dx > dy) tx += (inp.rel_x > s_drag_sx) ? 1 : -1;
			else         ty += (inp.rel_y > s_drag_sy) ? 1 : -1;
			if (tx >= 0 && tx < BGH_COLS && ty >= 0 && ty < BGH_ROWS &&
			    bgh_try_swap(&s_bg, gx, gy, tx, ty)) {
				audio_sfx_play("ButtonPress");
				set_msg("换！");
			}
		}
		s_drag = 0;
	}

	bgh_update(&s_bg, dt);
	if (s_bg.ev & BGH_EV_MATCH) {
		audio_sfx_play("CoinPick");
		if (!(s_bg.ev & BGH_EV_WIN))
			set_msg("消除 %d 株，+%d 阳光（%d / %d）",
			        s_bg.ev_gems, s_bg.ev_suns, s_bg.score, BGH_WIN_SCORE);
	}
	if (s_bg.ev & BGH_EV_SHUFFLE) {
		audio_sfx_play("Gift");
		set_msg("没有可消除的组合，自动洗牌");
	}
	if (s_bg.ev & BGH_EV_ZOMBIE) {
		audio_sfx_play("Chomp");
		set_msg("僵尸吃掉一株植物，留下弹坑（可花 200 阳光清除）");
	}
	if (s_bg.ev & BGH_EV_WIN) on_win();
}

/* ------------------------------------------------------------------
 * 绘制
 * ------------------------------------------------------------------ */

static void draw_frame(float x, float y, float w, float h,
                       unsigned int col, int t) {
	vita2d_draw_rectangle(x, y, w, t, col);
	vita2d_draw_rectangle(x, y + h - t, w, t, col);
	vita2d_draw_rectangle(x, y, t, h, col);
	vita2d_draw_rectangle(x + w - t, y, t, h, col);
}

/* 把 pck 抽出的贴图按目标矩形拉伸绘制；取不到图返回 0 让调用方回退到
 * 纯 UI 控件（那是界面控件，不是伪造美术资源）。 */
static int bgh_draw_tex(int id, float x, float y, float w, float h) {
	Sprite *s = spr(id);
	float tw, th;
	if (!s || !s->tex || w <= 0.0f || h <= 0.0f) return 0;
	tw = (float)vita2d_texture_get_width(s->tex);
	th = (float)vita2d_texture_get_height(s->tex);
	if (tw <= 0.0f || th <= 0.0f) return 0;
	vita2d_draw_texture_part_scale(s->tex, x, y, 0.0f, 0.0f, tw, th,
	                               w / tw, h / th);
	return 1;
}

/* 消除闪光：Effect/MagicFlash.res 经已有渲染管线烘出的 13 帧横条。
 * t 取 0..1 的消除相位进度，逐帧播；不再用白色矩形冒充闪光。 */
static int bgh_draw_flash(float x, float y, float size, float t) {
	Sprite *s = spr(S_BGH_FLASH);
	float tw, th, fw;
	int idx;
	if (!s || !s->tex || s->frames <= 0) return 0;
	tw = (float)vita2d_texture_get_width(s->tex);
	th = (float)vita2d_texture_get_height(s->tex);
	if (tw <= 0.0f || th <= 0.0f) return 0;
	fw = tw / (float)s->frames;
	idx = (int)(t * (float)s->frames);
	if (idx < 0) idx = 0;
	if (idx >= s->frames) idx = s->frames - 1;
	vita2d_draw_texture_part_scale(s->tex, x, y, (float)idx * fw, 0.0f,
	                               fw, th, size / fw, size / th);
	return 1;
}

/* 原版 Twist 旋转指示（Challenge.cpp:2372）：
 * Beghouled_Twist_overlay.png 是 177x177 的半透明圆环箭头，原版用
 * Color(255,255,255,128) 绕 2x2 区域中心按 mMainCounter*2PI*0.01 慢转。
 * 这里用 vita2d 的 tint+rotate 一次画完；支点 (cx,cy) 就是图像中心
 * （支点语义见 render.c draw_part_rotated 的反汇编结论，别再自己偏移）。 */
static int bgh_draw_twist_overlay(float cx, float cy, float size) {
	Sprite *s = spr(S_BGH_TWIST_OVERLAY);
	float tw, th, sc, angle;
	if (!s || !s->tex) return 0;
	tw = (float)vita2d_texture_get_width(s->tex);
	th = (float)vita2d_texture_get_height(s->tex);
	if (tw <= 0.0f || th <= 0.0f) return 0;
	sc = size / (tw > th ? tw : th);
	/* 0.01 圈/帧 @60fps = 0.6 圈/秒，负号与原版一致（逆时针）。 */
	angle = (float)(-s_time * 2.0 * 3.14159265358979 * 0.6);
	vita2d_draw_texture_part_tint_scale_rotate(s->tex, cx, cy,
	    0.0f, 0.0f, tw, th, sc, sc, angle, RGBA8(255, 255, 255, 128));
	return 1;
}

/* phase_t 是倒计时（bgh_update 里 -= dt），故进度 = 1 - t/len。 */
static float clear_progress(void) {
	float t;
	if (s_bg.phase != BGH_PHASE_CLEAR || s_bg.phase_len <= 0.0f) return 1.0f;
	t = 1.0f - s_bg.phase_t / s_bg.phase_len;
	if (t < 0.0f) t = 0.0f;
	if (t > 1.0f) t = 1.0f;
	return t;
}

/* 已有素材没取到时的明确占位：只描边 + 文字说明，不伪造美术资源。
 * 这样缺图在实机上一眼能看出来，也方便按需补素材。 */
static void draw_missing_art(float px, float py, const char *what) {
	draw_frame(px + 6.0f, py + 6.0f, CW - 12.0f, CH - 12.0f,
	           RGBA8(220, 90, 80, 255), 2);
	draw_text_center(px + CW * 0.5f, py + CH * 0.30f, 2.0f,
	                 RGBA8(255, 150, 140, 255), "缺素材");
	if (what && what[0])
		draw_text_center(px + CW * 0.5f, py + CH * 0.55f, 1.6f,
		                 COL_DIM, what);
}

/* 强调按钮：pck 原版 ButtonPurple.png（通关面板 / 返回）。 */
static void draw_button_emph(float x, float y, float w, float h,
                             const char *label) {
	if (!bgh_draw_tex(S_BGH_BTN_PURPLE, x, y, w, h))
		ui_panel(x, y, w, h, RGBA8(58, 40, 92, 240), COL_FRAME);
	ui_text_center(x + w * 0.5f, y + (h - 14.0f) * 0.5f, 2.0f,
	               COL_TEXT, label);
}

static void draw_gem_cell(int gx, int gy, float p) {
	const BghCell *c = &s_bg.cell[gx][gy];
	float px = BX + (float)gx * CW;
	float py = BY + (float)gy * CH;
	float ox = 0.0f, oy = 0.0f;
	float cx, bottom;
	int gem;
	const char *name;

	if (s_bg.phase == BGH_PHASE_SWAP) {
		ox = -(float)c->swap_dx * CW * (1.0f - p);
		oy = -(float)c->swap_dy * CH * (1.0f - p);
	} else if (s_bg.phase == BGH_PHASE_FALL) {
		oy = -(float)c->fall_rows * CH * (1.0f - p);
	}

	gem = c->gem;
	if (gem == BGH_CRATER) {
		/* v160：主用原版 PVZ crater.png 的 cel1（Challenge.cpp:2355 明确
		 * DrawImageCel(IMAGE_CRATER, ..., 1, 0) 就是 Beghouled 弹坑）。
		 * 缺图才退回工程已有的 grave_obstacles.png 土堆格，仍是已有素材。 */
		if (!bgh_draw_tex(S_BGH_CRATER, px + 6.0f, py + CH * 0.24f,
		                  CW - 12.0f, CH * 0.62f) &&
		    !grave_art_draw(0, GRAVE_ART_MOUND_CELL,
		                    px + 6.0f, py + CH * 0.30f,
		                    CW - 12.0f, CH * 0.62f, 1.0f))
			draw_missing_art(px, py, "弹坑图");
		return;
	}
	if (gem < 0) {
		/* 消除闪：这一格的宝石刚被清掉，gem 已是空洞，闪仍要画出来。
		 * 用 pck 渲染管线烘出的 MagicFlash 13 帧，而不是白色矩形。 */
		if (c->flash && s_bg.phase == BGH_PHASE_CLEAR &&
		    !bgh_draw_flash(px + 2.0f, py + 2.0f, CW - 4.0f,
		                    clear_progress()))
			draw_missing_art(px, py, "消除闪光");
		return;
	}

    cx = px + CW * 0.5f + ox;
    bottom = py + CH + oy;
    name = bgh_gem_plant(gem, s_bg.upgrades);
    if (!name || !battle_render_field_plant(name, cx, bottom, (float)s_time,
                                            c->fire_t > 0, 0.45f - c->fire_t))
        draw_missing_art(px + ox, py + oy, bgh_gem_label(gem, s_bg.upgrades));
	if (c->flash && s_bg.phase == BGH_PHASE_CLEAR)
		bgh_draw_flash(px + 2.0f, py + 2.0f, CW - 4.0f, clear_progress());
}

static void draw_board_markers(void) {
	/* 选中框 / 手柄光标 */
	if (s_bg.sel_set && s_bg.mode == BGH_MODE_SWAP && !s_bg.win)
		draw_frame(BX + s_bg.sel_x * CW, BY + s_bg.sel_y * CH,
		           CW, CH, COL_FRAME, 3);
	draw_frame(BX + s_cur_x * CW, BY + s_cur_y * CH,
	           CW, CH, RGBA8(220, 220, 220, 160), 2);

	/* v160：原版 Beghouled_Twist_overlay.png 旋转指示，跟着光标 2x2 区域。
	 * 只在 Twist 模式画；原版也是仅这个模式显示（Challenge.cpp:2360）。 */
	if (s_bg.mode == BGH_MODE_TWIST && !s_bg.win) {
		int ox = s_cur_x, oy = s_cur_y;
		if (ox > BGH_COLS - 2) ox = BGH_COLS - 2;
		if (oy > BGH_ROWS - 2) oy = BGH_ROWS - 2;
		bgh_draw_twist_overlay(BX + (float)(ox + 1) * CW,
		                       BY + (float)(oy + 1) * CH,
		                       CW * 2.0f * 0.92f);
	}

	/* 提示：原版 1500cs 无操作后闪一个可行匹配 */
	if (s_bg.hint_on && ((int)(s_time * 6.0) & 1)) {
		if (s_bg.mode == BGH_MODE_TWIST) {
			draw_frame(BX + s_bg.hint_x1 * CW, BY + s_bg.hint_y1 * CH,
			           CW * 2, CH * 2, COL_GOLD, 4);
		} else {
			draw_frame(BX + s_bg.hint_x1 * CW, BY + s_bg.hint_y1 * CH,
			           CW, CH, COL_GOLD, 4);
			draw_frame(BX + s_bg.hint_x2 * CW, BY + s_bg.hint_y2 * CH,
			           CW, CH, COL_GOLD, 4);
		}
	}
	if (s_bg.bad_t > 0.0f) {
		draw_frame(BX + s_bg.bad_x * CW, BY + s_bg.bad_y * CH,
		           CW, CH, RGBA8(230, 80, 70, 255), 4);
	}
}

static void draw_hud(void) {
    char buf[96];
    vita2d_texture *sun = battle_render_assets_get(BART_PICKER_SUN_PANEL);
    if (sun) vita2d_draw_texture_scale(sun, 14.0f, 8.0f,
                                       67.0f / vita2d_texture_get_width(sun),
                                       75.0f / vita2d_texture_get_height(sun));
    snprintf(buf, sizeof(buf), "%d", s_bg.sun);
    draw_text_center(47.0f, 59.0f, 1.9f, RGBA8(49, 29, 15, 255), buf);
    if (!s_bg.win) {
        battle_render_nav_button(BTN_HINT_X, BTN_Y, BTN_W, BTN_H, "提示", 0);
        battle_render_nav_button(BTN_MENU_X, BTN_Y, BTN_W, BTN_H, "菜单", 0);
    }
    if (s_msg_t > 0.0f && s_msg[0])
        draw_text_center(455.0f, 21.0f, 1.65f, COL_TEXT, s_msg);
    snprintf(buf, sizeof(buf), "已消除 %d/%d 组 · 还差 %d 组",
             s_bg.score, BGH_WIN_SCORE, BGH_WIN_SCORE - s_bg.score);
    draw_text_right(951.0f, 483.0f, 1.65f, COL_TEXT, buf);
    battle_render_progress_track(791.0f, 507.0f, 1.0f, (float)s_bg.score / BGH_WIN_SCORE);
}

static void draw_shop(void) {
    static const int cards[BGH_BUY_COUNT] = {
        S_BGH_SHOP_UPGRADE, S_BGH_SHOP_UPGRADE, S_BGH_SHOP_UPGRADE,
        S_BGH_SHOP_SHUFFLE, S_BGH_SHOP_CRATER
    };
    static const char *const upgrades[] = {"PlantPeaShooter", "PlantFumeShroom", "PlantTallnut"};
    for (int i = 0; i < BGH_BUY_COUNT; ++i) {
        float x, y, w, h;
        char price[16];
        int bought = i <= BGH_BUY_TALLNUT && s_bg.upgrades[i];
        shop_rect(i, &x, &y, &w, &h);
        bgh_draw_tex(cards[i], x, y, w, h);
        if (i <= BGH_BUY_TALLNUT)
            draw_original_plant_card_rect(upgrades[i], x + 7.0f, y + 11.0f, 38.0f, 38.0f);
        snprintf(price, sizeof(price), "%d", bgh_cost(i));
        draw_text_center(x + w * 0.48f, y + 52.0f, 1.35f, RGBA8(50, 28, 20, 255),
                         bought ? "已买" : price);
        if (shop_disabled(i))
            vita2d_draw_rectangle(x + 2, y + 2, w - 4, h - 4, RGBA8(0, 0, 0, 75));
        if (!s_bg.win && s_shop_focus == i) draw_frame(x, y, w, h, COL_FRAME, 2);
    }
}

static void draw_win_panel(void) {
	/* pck DailyChallengeBG.png：铆钉深框 + 羊皮纸，原作面板贴图。 */
	if (!bgh_draw_tex(S_BGH_PANEL_PAPER, 270.0f, 180.0f, 420.0f, 220.0f))
		ui_panel(280, 190, 400, 200, RGBA8(30, 44, 26, 246), COL_GOLD);
	ui_text_center(480, 216, 4.0f, COL_GOLD, "宝石迷阵 通关！");
	{
		char buf[96];
		snprintf(buf, sizeof(buf), "完成 %d 次匹配 · 共 %d 步",
		         s_bg.score, s_bg.total_moves);
		ui_text_center(480, 272, 2.2f, COL_TEXT, buf);
	}
	draw_button_emph(330, 330, 300, 70, "返回小游戏 (✕ / ○)");
}

/* Shared original sprite/atlas assets; no generated zombie or projectile shapes. */
static void draw_bgh_combat_row(int row) {
  if (s_bg.mower[row] != 2) {
      float x = s_bg.mower[row] == 1 ? s_bg.mower_x[row] : -0.5f;
      float height = S(58.0f);
      draw_sprite_center(spr(S_MOWER), BX + x * CW, BY + (row + 1) * CH - height, height, 0);
  }
  for(int i=0;i<BGH_ENEMIES;++i){BghEnemy *z=&s_bg.enemy[i];if(!z->used||z->row!=row)continue;
   const char *name=z->kind==1?"ZombieNormalCone":z->kind==2?"ZombieNormalBucket":"ZombieNormal";
   int type = (int)(td_zombie_find(name) - TD_ZOMBIE_DEFS);
   float x = BX + z->x * CW;
   if (!z->dead && x >= 0.0f && x <= SCREEN_W)
       almanac_note_zombie_visible(type, td_zombie_find(name)->name);
   zombie_sprite_set_entity(z,i,z->generation);
   draw_zombie_sprite(type,BX+z->x*CW,BY+(row+1)*CH-110,110,
      z->dead?ZS_DEATH:z->eating?ZS_EAT:ZS_WALK,0,z->anim,z->armor>0,
      z->armor/(z->kind==1?370.0f:1100.0f),0,0,0);
   zombie_sprite_set_entity(NULL,-1,0);
  }
}

static void draw_bgh_shots(void) {
 for(int i=0;i<BGH_SHOTS;++i){BghShot *p=&s_bg.shots[i];if(!p->used)continue;
  int idx=p->kind==1?2:p->kind==2||p->kind==4?4:p->kind==3?6:1;
  const TowerDefenseProjectileRow *art=&TD_PROJECTILES[idx];Sprite *sp=spr(S_PROJ_ATLAS);
  if(sp&&sp->tex){float w=p->kind==3?28:22,h=p->kind==3?28:22;
   vita2d_draw_texture_part_scale(sp->tex,BX+p->x*CW-w/2,BY+p->y*CH-h/2,
      art->ax,art->ay,art->aw,art->ah,w/art->aw,h/art->ah);
  }
 }
}

void beghouled_draw(void) {
	float p = 1.0f;
    battle_render_background_draw_at(&s_lawn, BGH_CAMERA_X);
	if ((s_bg.phase == BGH_PHASE_SWAP || s_bg.phase == BGH_PHASE_FALL) &&
	    s_bg.phase_len > 0.0f) {
		p = 1.0f - s_bg.phase_t / s_bg.phase_len;
		if (p < 0.0f) p = 0.0f;
		if (p > 1.0f) p = 1.0f;
	}
    for (int row = 0; row < BGH_ROWS; ++row) {
        for (int col = 0; col < BGH_COLS; ++col) draw_gem_cell(col, row, p);
        draw_bgh_combat_row(row);
    }
    draw_board_markers();
    draw_bgh_shots();
	draw_hud();
	draw_shop();
    if (s_bg.win) draw_win_panel();
    if (s_menu) {
        battle_pause_menu_draw(s_menu_focus, s_menu_age,
                               s_menu == 2 ? s_confirm_labels : s_menu_labels);
        if (s_menu == 2)
            draw_text_center(480.0f, 120.0f, 2.25f, COL_TEXT, "确定重新开始？");
    } else if (s_bg.lost) {
        draw_text_center(480.0f, 225.0f, 2.6f, COL_TEXT, "僵尸进入了房子");
        draw_text_center(480.0f, 268.0f, 1.8f, COL_TEXT, "打开菜单可重开或退出");
    }
}
