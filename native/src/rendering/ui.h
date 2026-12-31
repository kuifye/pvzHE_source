/* ui.h —— 通用界面元件（只做绘制 + 点击判定，不含业务逻辑） */
#ifndef UI_H
#define UI_H

#include <vita2d.h>

void ui_panel(float x, float y, float w, float h,
		unsigned int fill, unsigned int border);
void ui_text_center(float cx, float y, float px, unsigned int color, const char *s);

/* 画一个按钮；focused 时高亮；disabled 时变灰。
 * 返回 1 = 本帧被确认（焦点 + CROSS，或触摸点在该矩形内）。 */
int ui_button(float x, float y, float w, float h, const char *label,
		float px, int focused, int disabled);

/* 背景（深色渐变感的纯色 + 顶部装饰条） */
void ui_header(const char *title, const char *hint);

/* 触摸是否落在矩形内 */
void ui_info_box(float x, float y, float w, float h, float right,
                 const char *title, const char *description);

int ui_hit_rect(int tx, int ty, float x, float y, float w, float h);

/* v378：触摸点中即确认 —— 列表 / 卡片 / 按钮的触摸路径统一用它。
 * 手柄仍是先移动焦点、再按 CROSS；触摸不经过「先选中、再确认」，
 * 命中矩形的同一下直接执行动作，避免用户必须点第二次。 */
int ui_tap_hit(float x, float y, float w, float h);

#endif
