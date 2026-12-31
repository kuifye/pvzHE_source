/* input.h —— 输入模块：手柄按键 + 前端触摸屏
 * 把 psp2 的输入原语收敛成"本帧按下 / 长按 / 触摸点"，场景层只读结构体。
 */
#ifndef INPUT_H
#define INPUT_H

#include <psp2/ctrl.h>

typedef struct {
	unsigned int pressed;    /* 本帧新按下 */
	unsigned int released;   /* 本帧松开 */
	unsigned int held;       /* 当前按住 */

	int touch_down;          /* 手指在屏上 */
	int touch_x, touch_y;    /* 屏幕坐标（960x544） */

	int tap;                 /* 本帧新按下触摸 */
	int tap_x, tap_y;

	int tap_released;        /* 本帧手指抬起 */
	int rel_x, rel_y;

	/* v134：指针的实时位置。PC 鼠标即使没按下也持续刷新；PSV 没有悬空
	 * 指针，只有手指按在屏上时 valid=1，松开后渲染层回退到手柄光标格。
	 * 渲染层据此画「选中植物的半透明影子」。 */
	int pointer_x, pointer_y;
	int pointer_valid;
    int rear_tap;
    int shake; /* one-frame Vita orientation/acceleration gesture */

	/* v228：物理/系统键盘的「本帧文本」通道。
	 * PC 版 pc_input.c 从 SDL_TEXTINPUT / SDL_KEYDOWN 填；PSV 没有物理键盘，
	 * input.c 每帧把这些字段清空（恒为空），仍走屏幕软键盘。
	 * 由 input_update() 每帧开头清零，场景层按「本帧」语义消费，不会重复。
	 * 只收 ASCII 32..126，与 profile.c::valid_name() 的合法字符集一致。 */
	char  text[32];       /* 本帧敲入的可见字符，'\0' 结尾 */
	int   text_len;       /* 有效字节数 */
	int   key_backspace;  /* 本帧退格 */
	int   key_submit;     /* 本帧回车 = 确定 */
	int   key_cancel;     /* 本帧 Esc = 取消 */
} InputState;

extern InputState inp;

void input_init(void);
void input_update(float dt);
/* v376：交换 A、B 键 —— 在输入层把 SCE_CTRL_CROSS / SCE_CTRL_CIRCLE
 * 的 pressed/released/held 位整体对调，各场景的确认/取消判定无需改动。 */
void input_set_face_swap(int enabled);

/* ---- v229：PSV 原生系统键盘（SceImeDialog）------------------------------
 * 维护者要的是「弹 Vita 系统自带键盘」，不是「不弹任何键盘」。Vita 侧
 * platform/input.c 用 SceImeDialog 实现；PC 侧 pc_input.c 提供恒空桩，
 * 于是同一份 scene_profiles.c 在 PC 上继续走物理键盘 + 自绘软键盘。
 *
 * 生命周期：ime_open() 非阻塞启动 → 每帧 ime_poll() 取结果 → 结束。
 * 返回值： 0 = 键盘还开着；1 = 用户按了确定（out 已填好名字）；
 *         -1 = 用户取消；-2 = 本平台没有 IME / 当前没有会话。
 * 键盘开着期间 input_update() 会把本帧输入全部清零，否则在系统键盘上
 * 按 ✕/○ 会同时触发游戏里的确定/取消。
 * 只回灌 ASCII 32..126，与 profile.c::valid_name() 一致。 */
int  ime_active(void);
int  ime_open(const char *title, const char *initial, int cap);
int  ime_poll(char *out, int cap);
void ime_abort(void);

/* 带 0.30s 延迟 / 0.09s 重复的长按判断 */
int input_repeat(unsigned int mask);
/* 摇杆（-1..1），用于菜单加速滚动 */
float input_axis_x(void);
float input_axis_y(void);

#endif
