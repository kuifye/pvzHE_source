/* input.c —— 手柄 + 前端触摸板
 *
 * Vita 前端触摸板物理分辨率 1920x1088，屏幕 960x544，正好 2:1，
 * 所以屏幕坐标 = 触摸坐标 / 2（含 SCE_TOUCH 的 0..1919 / 0..1087 区间）。
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <psp2/touch.h>
#include <psp2/ctrl.h>
#include <psp2/motion.h>
#include <psp2/ime_dialog.h>
#include <psp2/common_dialog.h>
#include <psp2/libime.h>
#include <psp2/sysmodule.h>

#include "input.h"

/* ---- v229：PSV 原生系统键盘（SceImeDialog）------------------------------
 * 上一轮把「不弹键盘」理解成「连系统键盘也不弹」，于是答了「PSV 做不到」；
 * 维护者要的其实是「弹 Vita 系统自带键盘」，这完全可行：
 *   - SDK 有完整的 SceImeDialog（ime_dialog.h + SceIme_stub）；
 *   - vita2d 直接提供 vita2d_common_dialog_update()（libvita2d.a 里已有符号），
 *     每帧在 vita2d_end_drawing() 之后调一次，系统键盘就叠在同一块 framebuffer 上；
 *   - SceCommonDialog_stub 本来就在 CMake 链接表里，只差 SceIme_stub 一行。
 * 之前说的「风险」不是做不到，而是两项接入顺序要求：① common dialog 必须由
 * main.c 每帧驱动，不能在 vita2d_start_drawing()/end_drawing() 之间调；
 * ② 键盘弹开期间 sceCtrlPeekBufferPositive 仍会读到手柄按键，必须把本帧输入
 * 清零，否则在系统键盘上按 ✕/○ 会同时触发游戏里的确定/取消。
 *
 * 结果不走逐字符通道（系统键盘是一次性返回整串文本），由 ime_poll() 把
 * UTF-16 过滤成 ASCII 32..126 后交回场景层，与 profile.c::valid_name() 同口径。
 */
#define IME_CAP 32      /* 比 PROFILE_NAME_SIZE(24) 宽裕，且不依赖 profile.h */
static int s_ime_active;     /* dialog 正在运行 */
static int s_ime_aborting;   /* 已请求 Abort，等 service 收尾 */
static int s_ime_ready;      /* 有一份结果待场景层取走 */
static int s_ime_confirmed;
static char s_ime_result[IME_CAP];
static int s_ime_module_loaded;
static SceWChar16 s_ime_title[64];
static SceWChar16 s_ime_initial[IME_CAP];
static SceWChar16 s_ime_buf[IME_CAP];

/* UTF-8 → UTF-16（只处理 BMP；中文标题够用，代理对统一换成 U+FFFD） */
static int utf8_to_wchar(const char *src, SceWChar16 *dst, int cap) {
	const unsigned char *p = (const unsigned char *)(src ? src : "");
	int n = 0;
	while (*p && n + 1 < cap) {
		unsigned int cp;
		if (*p < 0x80) { cp = *p++; }
		else if ((*p & 0xE0) == 0xC0 && p[1]) {
			cp = ((unsigned int)(p[0] & 0x1F) << 6) | (p[1] & 0x3F); p += 2;
		} else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
			cp = ((unsigned int)(p[0] & 0x0F) << 12) |
			     ((unsigned int)(p[1] & 0x3F) << 6) | (p[2] & 0x3F); p += 3;
		} else { ++p; continue; }
		if (cp > 0xFFFF) cp = 0xFFFD;
		dst[n++] = (SceWChar16)cp;
	}
	dst[n] = 0;
	return n;
}

/* UTF-16 → ASCII：非 ASCII 字符直接丢弃（valid_name 只收 32..126） */
static int wchar_to_ascii(char *out, int cap, const SceWChar16 *src) {
	int n = 0;
	if (!out || cap <= 0) return 0;
	for (int i = 0; i < IME_CAP - 1 && src[i] && n + 1 < cap; ++i) {
		unsigned int c = src[i];
		if (c >= 32 && c <= 126) out[n++] = (char)c;
	}
	out[n] = 0;
	return n;
}

int ime_active(void) { return s_ime_active || s_ime_ready; }

int ime_open(const char *title, const char *initial, int cap) {
	if (s_ime_active || cap < 2 || cap > IME_CAP) return 0;
	if (!s_ime_module_loaded) {
		if (sceSysmoduleLoadModule(SCE_SYSMODULE_IME) < 0) return 0;
		s_ime_module_loaded = 1;
	}
	s_ime_ready = 0;
	s_ime_aborting = 0;
	s_ime_confirmed = 0;
	s_ime_result[0] = 0;
	memset(s_ime_title, 0, sizeof(s_ime_title));
	memset(s_ime_initial, 0, sizeof(s_ime_initial));
	memset(s_ime_buf, 0, sizeof(s_ime_buf));
	utf8_to_wchar(title, s_ime_title, (int)(sizeof(s_ime_title) / sizeof(s_ime_title[0])));
	utf8_to_wchar(initial, s_ime_initial, cap);

	SceImeDialogParam p;
	sceImeDialogParamInit(&p);
	p.supportedLanguages = SCE_IME_LANGUAGE_ENGLISH;
	p.languagesForced = SCE_FALSE;          /* 语言交给系统，字符仍由 wchar_to_ascii 收口 */
	p.type = SCE_IME_TYPE_BASIC_LATIN;       /* 拉丁键盘，对齐 valid_name 的 ASCII 集合 */
	p.option = SCE_IME_OPTION_NO_AUTO_CAPITALIZATION | SCE_IME_OPTION_NO_ASSISTANCE;
	p.dialogMode = SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL;
	p.textBoxMode = SCE_IME_DIALOG_TEXTBOX_MODE_DEFAULT;
	p.title = s_ime_title;
	p.maxTextLength = (SceUInt32)(cap - 1);
	p.initialText = s_ime_initial;
	p.inputTextBuffer = s_ime_buf;
	p.enterLabel = SCE_IME_ENTER_LABEL_DEFAULT;
	if (sceImeDialogInit(&p) < 0) return 0;
	s_ime_active = 1;
	return 1;
}

/* 每帧由 input_update() 驱动：dialog 一结束就取结果、Term，不依赖场景层还在不在。
 * 这样即使玩家中途切场景，Abort 也能在后续帧自动收尾，不会留下悬挂 dialog。 */
static void ime_service(void) {
	if (!s_ime_active) return;
	SceCommonDialogStatus st = sceImeDialogGetStatus();
	if (st != SCE_COMMON_DIALOG_STATUS_FINISHED) return;
	SceImeDialogResult r;
	memset(&r, 0, sizeof(r));
	int ok = !s_ime_aborting && sceImeDialogGetResult(&r) >= 0;
	s_ime_confirmed = ok && r.button == SCE_IME_DIALOG_BUTTON_ENTER;
	s_ime_result[0] = 0;
	if (s_ime_confirmed) wchar_to_ascii(s_ime_result, sizeof(s_ime_result), s_ime_buf);
	sceImeDialogTerm();
	s_ime_active = 0;
	s_ime_aborting = 0;
	s_ime_ready = 1;
}

int ime_poll(char *out, int cap) {
	if (!s_ime_ready) return s_ime_active ? 0 : -2;
	s_ime_ready = 0;
	if (out && cap > 0) snprintf(out, cap, "%s", s_ime_confirmed ? s_ime_result : "");
	return s_ime_confirmed ? 1 : -1;
}

void ime_abort(void) {
	s_ime_ready = 0;
	if (!s_ime_active) return;
	s_ime_aborting = 1;
	sceImeDialogAbort();   /* 异步：下一帧 ime_service() 等 FINISHED 后 Term */
}

InputState inp;

static unsigned int s_old_buttons;
static int s_repeat_btn;
static float s_repeat_t;
static float s_last_cycle;
static SceCtrlData s_pad;
static int s_touch_was_down, rear_was_down;
static float s_tx, s_ty;   /* 触摸平滑 */

#define TOUCH_MAX 1919.0f
#define TOUCH_MAX_Y 1087.0f

/* A brief acceleration pulse or a short tilt can collect sunlight.
 * Track the resting acceleration vector so a held tilt does not retrigger. */
#define SHAKE_WINDOW_SEC 0.50f
#define SHAKE_COOLDOWN 0.45f
#define SHAKE_START_RAD_SEC 0.61f
#define SHAKE_SETTLE_RAD_SEC 0.35f
#define SHAKE_HALF_ANGLE_COS 0.9848078f /* cos(10 degrees) */
#define SHAKE_ACCEL_TRIGGER 0.14f
#define SHAKE_ACCEL_REST 0.05f

static struct {
    SceFQuaternion previous;
    SceFQuaternion anchor;
    SceFVector3 accel_baseline;
    float elapsed;
    float cooldown;
    int valid;
    int tracking;
    int wait_for_rest;
} s_shake;

static float shake_orientation_dot(SceFQuaternion a, SceFQuaternion b) {
    return fabsf(a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w);
}

static int shake_update(SceFQuaternion orientation, SceFVector3 accel, float dt) {
    if (s_shake.cooldown > 0.0f) s_shake.cooldown -= dt;
    SceFQuaternion previous = s_shake.previous;
    s_shake.previous = orientation;
    if (!s_shake.valid || dt <= 0.0f || dt > 0.15f) {
        s_shake.accel_baseline = accel;
        s_shake.valid = 1;
        s_shake.tracking = 0;
        return 0;
    }

    SceFVector3 *base = &s_shake.accel_baseline;
    float dx = accel.x - base->x, dy = accel.y - base->y, dz = accel.z - base->z;
    float accel_sq = dx*dx + dy*dy + dz*dz;
    float scale_sq = fmaxf(1.0f, base->x*base->x + base->y*base->y + base->z*base->z);
    float follow = dt / (0.065f + dt);
    base->x += dx * follow;
    base->y += dy * follow;
    base->z += dz * follow;

    float step_dot = shake_orientation_dot(previous, orientation);
    if (s_shake.wait_for_rest) {
        if (step_dot >= cosf(SHAKE_SETTLE_RAD_SEC * dt * 0.5f) &&
            accel_sq <= SHAKE_ACCEL_REST * SHAKE_ACCEL_REST * scale_sq)
            s_shake.wait_for_rest = 0;
        return 0;
    }
    if (s_shake.cooldown > 0.0f) return 0;

    int moved = accel_sq >= SHAKE_ACCEL_TRIGGER * SHAKE_ACCEL_TRIGGER * scale_sq;
    if (!moved) {
        if (!s_shake.tracking && step_dot < cosf(SHAKE_START_RAD_SEC * dt * 0.5f)) {
            s_shake.anchor = previous;
            s_shake.elapsed = 0.0f;
            s_shake.tracking = 1;
        }
        if (s_shake.tracking) {
            s_shake.elapsed += dt;
            moved = s_shake.elapsed <= SHAKE_WINDOW_SEC &&
                shake_orientation_dot(s_shake.anchor, orientation) <= SHAKE_HALF_ANGLE_COS;
            if (s_shake.elapsed >= SHAKE_WINDOW_SEC) s_shake.tracking = 0;
        }
    }
    if (!moved) return 0;
    s_shake.tracking = 0;
    s_shake.wait_for_rest = 1;
    s_shake.cooldown = SHAKE_COOLDOWN;
    return 1;
}

void input_init(void) {
    memset(&s_shake, 0, sizeof(s_shake));
    sceMotionStartSampling();
	memset(&inp, 0, sizeof(inp));
	memset(&s_pad, 0, sizeof(s_pad));
	sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
	sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
	s_old_buttons = 0;
	s_repeat_btn = 0;
	s_repeat_t = 0;
	s_touch_was_down = 0;
	rear_was_down = 0;
	s_tx = s_ty = 0;
	/* v229：热重启/切场景时不留悬挂的系统键盘 */
	ime_abort();
	s_ime_ready = 0;
}

static int s_face_swap;
void input_set_face_swap(int enabled) { s_face_swap = enabled ? 1 : 0; }
static unsigned int face_swap_mask(unsigned int m) {
	unsigned int f = m & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE);
	return (m & ~(SCE_CTRL_CROSS | SCE_CTRL_CIRCLE)) |
	       ((f & SCE_CTRL_CROSS) ? SCE_CTRL_CIRCLE : 0u) |
	       ((f & SCE_CTRL_CIRCLE) ? SCE_CTRL_CROSS : 0u);
}
void input_update(float dt) {
    SceMotionState motion;
    inp.shake = 0;
    if (sceMotionGetState(&motion) >= 0)
        inp.shake = shake_update(motion.deviceQuat, motion.acceleration, dt);
    else
        s_shake.valid = 0;
	/* v229：先推进系统键盘状态机（dialog 结束就取结果），再读手柄。
	 * 放在最前面，保证本帧场景层能立刻拿到 ime_poll() 的结果。 */
	ime_service();
	/* v228：文本输入通道每帧清零，保证场景层读到的是「本帧」语义。
	 * PC 的 pc_input.c 会在事件循环里重新填；Vita 侧 IME 结果走 ime_poll()。 */
	inp.text_len = 0; inp.text[0] = 0;
	inp.key_backspace = inp.key_submit = inp.key_cancel = 0;
	sceCtrlPeekBufferPositive(0, &s_pad, 1);
	inp.held = s_pad.buttons;
	inp.pressed = s_pad.buttons & ~s_old_buttons;
	inp.released = ~s_pad.buttons & s_old_buttons;
	s_old_buttons = s_pad.buttons;
	/* v376：设置「交换 A、B 键」——在输入层统一对调 ✕/○，长按重复与所有
	 * 场景的确认/取消判定（含战斗）都自动跟随，不在各场景重复打补丁。 */
	if (s_face_swap) {
		inp.held = face_swap_mask(inp.held);
		inp.pressed = face_swap_mask(inp.pressed);
		inp.released = face_swap_mask(inp.released);
	}

	/* ---- 长按重复 ---- */
	if (inp.pressed) {
		s_repeat_btn = (int)inp.pressed;
		s_repeat_t = 0;
		s_last_cycle = -1.0f;
	} else if (inp.held && (unsigned int)s_repeat_btn == inp.held) {
		s_repeat_t += dt;
		if (s_repeat_t >= 0.30f) {
			/* 到了延迟就开始每隔 0.09s 重复一次 */
			float cycle = s_repeat_t - 0.30f;
			if (s_last_cycle < 0 || cycle - s_last_cycle >= 0.09f) {
				s_last_cycle = cycle;
				inp.pressed |= inp.held;
			}
		}
	} else if (!inp.held) {
		s_repeat_btn = 0;
		s_repeat_t = 0;
	}

	/* ---- 触摸 ---- */
	inp.tap = 0;
	inp.tap_released = 0;
	SceTouchData td;
	memset(&td, 0, sizeof(td));
	int n = sceTouchPeek(SCE_TOUCH_PORT_FRONT, &td, 1);
	if (n > 0 && td.reportNum > 0) {
		float rx = (float)td.report[0].x;
		float ry = (float)td.report[0].y;
		if (rx < 0) rx = 0;
		if (ry < 0) ry = 0;
		if (rx > TOUCH_MAX) rx = TOUCH_MAX;
		if (ry > TOUCH_MAX_Y) ry = TOUCH_MAX_Y;
		/* 平滑一下，手指抖动不至于点错格 */
		if (!s_touch_was_down) { s_tx = rx; s_ty = ry; }
		else { s_tx = s_tx * 0.5f + rx * 0.5f; s_ty = s_ty * 0.5f + ry * 0.5f; }
		inp.touch_down = 1;
		inp.touch_x = (int)(s_tx * 0.5f);
		inp.touch_y = (int)(s_ty * 0.5f);
		if (!s_touch_was_down) {
			inp.tap = 1;
			inp.tap_x = inp.touch_x;
			inp.tap_y = inp.touch_y;
		}
		s_touch_was_down = 1;
	} else {
		if (s_touch_was_down) {
			inp.tap_released = 1;
			inp.rel_x = inp.touch_x;
			inp.rel_y = inp.touch_y;
		}
		inp.touch_down = 0;
		s_touch_was_down = 0;
	}
	/* v134：把最后的触摸点交给渲染层；松开即失效，影子回到手柄光标格。 */
	SceTouchData rear;
    int rear_down = sceTouchPeek(SCE_TOUCH_PORT_BACK,&rear,1)>0 && rear.reportNum>0;
    inp.rear_tap = rear_down && !rear_was_down;
    rear_was_down = rear_down;
    inp.pointer_x = inp.touch_x;
	inp.pointer_y = inp.touch_y;
	inp.pointer_valid = inp.touch_down;

	/* v229：系统键盘接管期间，把「本帧」输入全部吃掉。
	 * s_old_buttons 上面已经照常更新，所以关闭键盘那一帧不会凭空冒出一批
	 * released / pressed；s_pad 的摇杆也归中，避免 input_axis_* 读到残值。 */
	if (s_ime_active || s_ime_ready) {
		inp.shake = inp.rear_tap = 0;
		inp.pressed = inp.released = inp.held = 0;
		inp.tap = inp.tap_released = inp.touch_down = 0;
		inp.pointer_valid = 0;
		inp.text_len = 0; inp.text[0] = 0;
		inp.key_backspace = inp.key_submit = inp.key_cancel = 0;
		s_pad.lx = s_pad.ly = 128;
		s_repeat_btn = 0;
		s_repeat_t = 0;
	}
}

int input_repeat(unsigned int mask) {
	return (inp.pressed & mask) != 0;
}

float input_axis_x(void) {
	float v = ((float)s_pad.lx - 128.0f) / 128.0f;
	if (fabsf(v) < 0.35f) return 0.0f;
	return v < 0 ? -1.0f : 1.0f;
}

float input_axis_y(void) {
	float v = ((float)s_pad.ly - 128.0f) / 128.0f;
	if (fabsf(v) < 0.35f) return 0.0f;
	return v < 0 ? -1.0f : 1.0f;
}
