/* ui.c —— 通用界面元件
 * 约定：所有坐标是屏幕像素（960x544）。
 */
#include <string.h>
#include <math.h>
#include <vita2d.h>

#include "ui.h"
#include "render.h"
#include "input.h"
#include "audio_sfx.h"

#define COL_PANEL       RGBA8(34, 46, 30, 235)
#define COL_PANEL_EDGE  RGBA8(120, 150, 90, 255)
#define COL_FOCUS       RGBA8(255, 226, 90, 255)
#define COL_FOCUS_FILL  RGBA8(86, 112, 58, 245)
#define COL_DISABLED    RGBA8(54, 58, 50, 230)
#define COL_TEXT        RGBA8(240, 240, 218, 255)
#define COL_TEXT_DIM    RGBA8(140, 145, 130, 255)

void ui_panel(float x, float y, float w, float h,
		unsigned int fill, unsigned int border) {
	vita2d_draw_rectangle(x, y, w, h, fill);
	/* 2px 边框 */
	vita2d_draw_rectangle(x, y, w, 2, border);
	vita2d_draw_rectangle(x, y + h - 2, w, 2, border);
	vita2d_draw_rectangle(x, y, 2, h, border);
	vita2d_draw_rectangle(x + w - 2, y, 2, h, border);
}

void ui_text_center(float cx, float y, float px, unsigned int color, const char *s) {
	draw_text_center(cx, y, px, color, s);
}

int ui_hit_rect(int tx, int ty, float x, float y, float w, float h) {
	return (tx >= x && tx < x + w && ty >= y && ty < y + h);
}

int ui_tap_hit(float x, float y, float w, float h) {
	return inp.tap && ui_hit_rect(inp.tap_x, inp.tap_y, x, y, w, h);
}

int ui_button(float x, float y, float w, float h, const char *label,
		float px, int focused, int disabled) {
	unsigned int fill = disabled ? COL_DISABLED : (focused ? COL_FOCUS_FILL : COL_PANEL);
	unsigned int edge = disabled ? COL_TEXT_DIM : (focused ? COL_FOCUS : COL_PANEL_EDGE);
	unsigned int text = disabled ? COL_TEXT_DIM : COL_TEXT;

	ui_panel(x, y, w, h, fill, edge);
	ui_text_center(x + w * 0.5f, y + (h - px * 7.0f) * 0.5f, px, text, label);

	if (disabled) return 0;
	if (focused && (inp.pressed & SCE_CTRL_CROSS)) {
		audio_sfx_play("ButtonPress");
		return 1;
	}
	if (inp.tap && ui_hit_rect(inp.tap_x, inp.tap_y, x, y, w, h)) {
		audio_sfx_play("ButtonPress");
		return 1;
	}
	return 0;
}

void ui_header(const char *title, const char *hint) {
	vita2d_draw_rectangle(0, 0, 960, 52, RGBA8(26, 34, 22, 240));
	vita2d_draw_rectangle(0, 50, 960, 2, RGBA8(120, 150, 90, 255));
	draw_text(22, 14, 4.0f, COL_TEXT, title);
	if (hint && hint[0]) draw_text_right(938, 18, 2.0f, COL_TEXT_DIM, hint);
}

void ui_info_box(float anchor_x, float anchor_y, float anchor_w, float anchor_h,
                 float right, const char *title, const char *desc) {
    if (!desc || !*desc) desc = "暂无描述";
    const float w = 290.0f, body_scale = 1.55f;
    char lines[6][192] = {{0}};
    int row = 0, bytes = 0;
    while (*desc && row < 6) {
        unsigned char ch = (unsigned char)*desc;
        int len = ch < 0x80 ? 1 : ch < 0xe0 ? 2 : ch < 0xf0 ? 3 : 4;
        if (ch == '\n' || bytes + len >= (int)sizeof(lines[0])) {
            ++row;
            bytes = 0;
            if (ch == '\n') ++desc;
            continue;
        }
        memcpy(lines[row] + bytes, desc, (size_t)len);
        lines[row][bytes + len] = 0;
        if (bytes && text_width(lines[row], body_scale) > w - 28.0f) {
            lines[row][bytes] = 0;
            ++row;
            bytes = 0;
            continue;
        }
        bytes += len;
        desc += len;
    }
    int count = row < 6 ? row + (bytes > 0) : 6;
    float h = 43.0f + count * 17.0f;
    float x = fmaxf(14.0f, fminf(right - w, anchor_x + (anchor_w - w) * 0.5f));
    float y = anchor_y + anchor_h + 5.0f;
    if (y + h > 488.0f) y = anchor_y - h - 5.0f;
    if (y < 10.0f) y = 10.0f;
    vita2d_draw_rectangle(x, y, w, h, RGBA8(73, 56, 28, 255));
    vita2d_draw_rectangle(x + 2, y + 2, w - 4, h - 4, RGBA8(250, 233, 188, 255));
    draw_text(x + 14, y + 9, 1.9f, RGBA8(62, 42, 22, 255), title);
    vita2d_draw_rectangle(x + 14, y + 31, w - 28, 1, RGBA8(192, 157, 94, 255));
    for (int i = 0; i < count; ++i)
        draw_text(x + 14, y + 37 + i * 17.0f, body_scale, RGBA8(65, 52, 34, 255), lines[i]);
}
