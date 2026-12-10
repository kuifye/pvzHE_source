#include "asset_path.h"
#include "texture_memory.h"
/* scene_boot.c —— v224 启动三段式过场
 *
 * 用户 2026-11-12 规格：点开游戏后
 *   ① 授权页渐入渐出显示 1 秒；
 *   ② 宝开 LOGO 渐入渐出显示 1 秒；
 *   ③ 标题画面常驻，点一下（触摸或 ×）才进主界面。
 *
 * 这是 app 层的「独占过场」，不占 SCENE_* 枚举：app_update / app_draw 在
 * boot_active() 期间整段短路，场景逻辑一帧都不跑，也不会提前响应菜单输入。
 * 三张图统一 960x544（PSV 逻辑分辨率），1:1 铺满；渐入渐出用黑色遮罩的
 * alpha 实现 —— 两张过场图本身就是黑底，视觉上与「贴图整体淡入」等价，
 * 且不依赖 vita2d 的 tint alpha 语义（vita2d_draw_rectangle 两端都支持
 * RGBA8 的 alpha 混合）。
 */
#include <vita2d.h>

#include "scene.h"
#include "input.h"

#define BOOT_SCREEN_W   960.0f
#define BOOT_SCREEN_H   544.0f
#define BOOT_FADE_IN    0.25f
#define BOOT_HOLD       0.50f
#define BOOT_FADE_OUT   0.25f
/* 0.25 + 0.50 + 0.25 = 1.00 秒，两段各占一秒 */
#define BOOT_SLIDE_SEC  (BOOT_FADE_IN + BOOT_HOLD + BOOT_FADE_OUT)
/* 标题画面出现后的防误触窗口：避免上一段末尾残留的按键把它瞬间点掉 */
#define BOOT_TITLE_GUARD 0.20f
#define BOOT_TITLE_FADE  0.25f

enum { BOOT_LICENSE = 0, BOOT_LOGO, BOOT_TITLE, BOOT_DONE };

static int s_phase = BOOT_LICENSE;
static float s_t;
static vita2d_texture *s_tex[3];

static const char *const BOOT_PNG[3] = {
	"app0:assets/game/boot/license.png",
	"app0:assets/game/boot/popcap_logo.png",
	"app0:assets/game/boot/title_screen.png",
};

void boot_init(void) {
	s_phase = BOOT_LICENSE;
	s_t = 0.0f;
	for (int i = 0; i < 3; ++i) {
		s_tex[i] = asset_load_png(BOOT_PNG[i]);
        texture_ledger_observe(s_tex[i],TEX_LEDGER_BOOT);
    }
}

/* Called only after the title is finished, before normal scene drawing.
 * The caller has already waited for previously submitted GPU work. */
void boot_release_art(void) {
    if(s_phase!=BOOT_DONE)return;
    for(unsigned i=0;i<3;i++)if(s_tex[i]){
        vita2d_free_texture(s_tex[i]);s_tex[i]=NULL;
    }
}

int boot_active(void) {
	return s_phase != BOOT_DONE;
}

int boot_title_ready(void) { return s_phase == BOOT_TITLE; }
void boot_loading_finished(void) { if (s_phase == BOOT_TITLE) s_t = BOOT_TITLE_FADE; }

/* 一秒一屏的亮度曲线：淡入 0.25s → 全亮 0.50s → 淡出 0.25s。
 * 两端都收敛到 0，所以两张过场图之间是「黑 → 黑」的连续衔接。 */
static float boot_slide_alpha(float t) {
	if (t <= 0.0f) return 0.0f;
	if (t < BOOT_FADE_IN) return t / BOOT_FADE_IN;
	if (t < BOOT_FADE_IN + BOOT_HOLD) return 1.0f;
	if (t < BOOT_SLIDE_SEC) return (BOOT_SLIDE_SEC - t) / BOOT_FADE_OUT;
	return 0.0f;
}

void boot_update(float dt) {
	if (s_phase == BOOT_DONE) return;
	s_t += dt;
	if (s_phase == BOOT_LICENSE || s_phase == BOOT_LOGO) {
		if (s_t >= BOOT_SLIDE_SEC) {
			++s_phase;
			s_t = 0.0f;
		}
		return;
	}
	/* 标题画面：常驻，只等一次点击 / ×。防护窗口内不接受输入。 */
	if (s_t >= BOOT_TITLE_GUARD &&
	    (inp.tap || (inp.pressed & SCE_CTRL_CROSS)))
		s_phase = BOOT_DONE;
}

void boot_draw(void) {
	if (s_phase == BOOT_DONE) return;
	vita2d_texture *tex = s_tex[s_phase];
	if (tex)
		vita2d_draw_texture_scale(tex, 0.0f, 0.0f, 1.0f, 1.0f);
	else
		vita2d_draw_rectangle(0.0f, 0.0f, BOOT_SCREEN_W, BOOT_SCREEN_H,
		                      RGBA8(0, 0, 0, 255));
	if (s_phase == BOOT_TITLE) boot_loading_overlay(1.0f, 1);
	float a;
	if (s_phase == BOOT_TITLE) {
		/* 标题画面也短暂淡入，从上一屏的黑场里浮出来 */
		a = s_t / BOOT_TITLE_FADE;
		if (a > 1.0f) a = 1.0f;
	} else {
		a = boot_slide_alpha(s_t);
	}
	if (a < 0.0f) a = 0.0f;
	if (a < 1.0f) {
		int shade = (int)(255.0f * (1.0f - a) + 0.5f);
		if (shade > 255) shade = 255;
		if (shade > 0)
			vita2d_draw_rectangle(0.0f, 0.0f, BOOT_SCREEN_W, BOOT_SCREEN_H,
			                      RGBA8(0, 0, 0, shade));
	}
}
