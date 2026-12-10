/*
 * debug_cheat.c —— 作弊/调试面板实现
 *
 * 独立模块：核心玩法不依赖它，删除本文件 + 清理 [CHEAT] 标记即可整体移除。
 * 详见 debug_cheat.h 顶部的【移除指引】。
 */
#include <stdio.h>
#include <string.h>

#include "debug_cheat.h"
#include "app.h"
#include "profile.h"
#include "input.h"
#include "render.h"
#include "ui.h"
#include "audio/audio_sfx.h"   /* v229：面板按钮反馈音 ButtonPress */

/* Older PC control stubs omit this SDK enum value. */
#ifndef SCE_CTRL_L1
#define SCE_CTRL_L1 0x00000400u
#endif
DebugCheatState g_cheat;

void debug_cheat_init(void) {
    memset(&g_cheat, 0, sizeof(g_cheat));
}

int debug_access_allowed(void) {
#if DEBUG_CHEAT_ENABLED
    return profile_is_admin();
#else
    return 0;
#endif
}

/* ---- 查询接口 ---- */

int cheat_sun_free(void) {
#if DEBUG_CHEAT_ENABLED
	return debug_access_allowed() && g_cheat.infiniteSun;
#else
	return 0;
#endif
}

int cheat_hp_multiplier(void) {
#if DEBUG_CHEAT_ENABLED
	return debug_access_allowed() && g_cheat.godMode ? 10 : 1;
#else
	return 1;
#endif
}

int cheat_no_cd(void) {
#if DEBUG_CHEAT_ENABLED
	return debug_access_allowed() && g_cheat.noCd;
#else
	return 0;
#endif
}

int cheat_show_zombie_name(void) {
#if DEBUG_CHEAT_ENABLED
	return debug_access_allowed() && g_cheat.showZombieName;
#else
	return 0;
#endif
}

int cheat_all_levels(void) {
#if DEBUG_CHEAT_ENABLED
	return debug_access_allowed() && g_cheat.unlockAll;
#else
	return 0;
#endif
}

int cheat_all_plants(void) {
#if DEBUG_CHEAT_ENABLED
    return debug_access_allowed() && g_cheat.unlockPlants;
#else
    return 0;
#endif
}

int cheat_full_slots(void) {
#if DEBUG_CHEAT_ENABLED
    return debug_access_allowed() && g_cheat.fullSlots;
#else
    return 0;
#endif
}

/* ---- v135 调试渲染开关：默认全关 ----------------------------------
 * v136/v-：植物血条并入「打开植物、僵尸血量」这一项（勾选=显示，默认 OFF 不画）。
 * 「显示僵尸名字」打开时仍只连带画出僵尸血条（保持原有调试习惯），
 * 不会顺带把植物血条也放出来。 */
int cheat_show_grid_cursor(void) {
#if DEBUG_CHEAT_ENABLED
    return debug_access_allowed() && g_cheat.showGridCursor;
#else
    return 0;
#endif
}

/* v136/v-：植物 / 僵尸血条共用的纯开关。面板项「打开植物、僵尸血量」ON 即本函数
 * 返回 1（两边血条都画）；默认 OFF（showZombieHp=0）则不画。 */
int cheat_show_hp_bars(void) {
#if DEBUG_CHEAT_ENABLED
    return debug_access_allowed() && g_cheat.showZombieHp;
#else
    return 0;
#endif
}

int cheat_show_zombie_hp(void) {
#if DEBUG_CHEAT_ENABLED
    return debug_access_allowed() && (g_cheat.showZombieHp || g_cheat.showZombieName);
#else
    return 0;
#endif
}

int cheat_show_cannon_ui(void) {
#if DEBUG_CHEAT_ENABLED
    return debug_access_allowed() && g_cheat.showCannonUi;
#else
    return 0;
#endif
}

/* ---- 面板交互 ---- */

#if DEBUG_CHEAT_ENABLED

/* 面板项 */
enum {
	CH_ROW_INF_SUN = 0,
	CH_ROW_GOD,
	CH_ROW_UNLOCK,
	CH_ROW_PLANTS,
    CH_ROW_SLOTS,
	CH_ROW_NOCD,
	CH_ROW_ZNAME,
	CH_ROW_GRID_CURSOR,
	CH_ROW_ZHP,
	CH_ROW_CANNON_UI,
	CH_ROW_COUNT
};

static const char *CH_ROW_LABEL[CH_ROW_COUNT] = {
	"无限阳光",
	"植物血量 x10",
	"关卡全开",
	"植物全开",
    "10卡槽测试",
	"植物无 CD",
	"显示僵尸名字",
	"隐藏草坪选择框",
	"打开植物、僵尸血量",
	"大炮装填 UI"
};

static int s_row;          /* 当前选中的行 */

int debug_cheat_update(void) {
    if (!debug_access_allowed()) { debug_cheat_init(); return 0; }
	/* SELECT 键：显隐切换。
	 * 只有当面板**从关到开**时才吃输入——关掉的那一帧也让场景正常收键，
	 * 免得关面板时那一下按键被吞掉。 */
	int consumed = 0;
    unsigned left_mask=SCE_CTRL_LTRIGGER|SCE_CTRL_L1;
    int select_press=(inp.pressed&SCE_CTRL_SELECT)!=0;
    int gallery=app.scene==SCENE_GALLERY;
    int toggle=gallery ? (g_cheat.visible&&select_press) :
        (select_press && (g_cheat.visible || app.scene!=SCENE_PICK || (inp.held&left_mask)));
    if (toggle) {
		/* v229：SELECT 是「暂停面板」的开合按钮。main.c 的全局 UI 点击音
		 * 只认 tap / CROSS，且整段排除 SCENE_BATTLE，所以战斗里按它一声都没有。 */
		audio_sfx_play_carry("ButtonPress");
		g_cheat.visible = !g_cheat.visible;
		s_row = 0;
		consumed = 1;
	}
	if (!g_cheat.visible) return consumed;

	/* 面板开着：本帧输入全部由面板接管（游戏暂停） */
	consumed = 1;

	if (inp.pressed & SCE_CTRL_DOWN) s_row = (s_row + 1) % CH_ROW_COUNT;
	else if (inp.pressed & SCE_CTRL_UP) s_row = (s_row + CH_ROW_COUNT - 1) % CH_ROW_COUNT;

	if (inp.pressed & (SCE_CTRL_CROSS | SCE_CTRL_TRIANGLE)) {
		/* v229：面板里的 ON/OFF 开关按钮。战斗场景被 main.c 排除，
		 * 这里补一声；非战斗场景与全局音同名同帧，由 ButtonPress 的
		 * 50ms 冷却去重，不会双响。 */
		audio_sfx_play_carry("ButtonPress");
		switch (s_row) {
		case CH_ROW_INF_SUN: g_cheat.infiniteSun = !g_cheat.infiniteSun; break;
		case CH_ROW_GOD:     g_cheat.godMode = !g_cheat.godMode; break;
		case CH_ROW_UNLOCK:  g_cheat.unlockAll = !g_cheat.unlockAll; break;
		case CH_ROW_PLANTS:  g_cheat.unlockPlants = !g_cheat.unlockPlants; break;
		case CH_ROW_SLOTS:   g_cheat.fullSlots = !g_cheat.fullSlots; break;
		case CH_ROW_NOCD:    g_cheat.noCd = !g_cheat.noCd; break;
		case CH_ROW_ZNAME:   g_cheat.showZombieName = !g_cheat.showZombieName; break;
		case CH_ROW_GRID_CURSOR: g_cheat.showGridCursor = !g_cheat.showGridCursor; break;
		case CH_ROW_ZHP:     g_cheat.showZombieHp = !g_cheat.showZombieHp; break;
		case CH_ROW_CANNON_UI: g_cheat.showCannonUi = !g_cheat.showCannonUi; break;
		}
	}
	return 1;
}

void debug_cheat_draw(void) {
	if (!debug_access_allowed() || !g_cheat.visible) return;

	/* 面板本体 */
	float x = 636.0f, y = 110.0f, w = 300.0f;
	float h = 30.0f + 26.0f * (float)CH_ROW_COUNT + 10.0f;
	ui_panel(x, y, w, h, RGBA8(18, 22, 16, 235), RGBA8(120, 150, 90, 255));
	draw_text(x + 10.0f, y + 7.0f, 2.2f, RGBA8(255, 230, 120, 255),
			"调试面板  (SELECT 关闭)");

	for (int i = 0; i < CH_ROW_COUNT; i++) {
		float ry = y + 32.0f + 26.0f * (float)i;
		int on = (i == CH_ROW_INF_SUN) ? g_cheat.infiniteSun
		      : (i == CH_ROW_GOD) ? g_cheat.godMode
		      : (i == CH_ROW_UNLOCK) ? g_cheat.unlockAll
		      : (i == CH_ROW_PLANTS) ? g_cheat.unlockPlants
		      : (i == CH_ROW_SLOTS) ? g_cheat.fullSlots
		      : (i == CH_ROW_NOCD) ? g_cheat.noCd
		      : (i == CH_ROW_ZNAME) ? g_cheat.showZombieName
		      : (i == CH_ROW_GRID_CURSOR) ? g_cheat.showGridCursor
		      : (i == CH_ROW_ZHP) ? g_cheat.showZombieHp
		      : g_cheat.showCannonUi;
		if (i == s_row) {
			vita2d_draw_rectangle(x + 6.0f, ry - 3.0f, w - 12.0f, 24.0f,
					RGBA8(70, 90, 55, 255));
		}
		draw_text(x + 14.0f, ry + 3.0f, 2.0f,
				RGBA8(230, 230, 210, 255), CH_ROW_LABEL[i]);
		draw_text_right(x + w - 14.0f, ry + 3.0f, 2.0f,
				on ? RGBA8(120, 240, 120, 255) : RGBA8(200, 120, 120, 255),
				on ? "ON" : "OFF");
	}
	draw_text(x + 10.0f, y + h - 16.0f, 1.8f, RGBA8(180, 190, 170, 255),
			"上下选择  X 开关  （打开时游戏暂停）");
}

#else /* !DEBUG_CHEAT_ENABLED */

int debug_cheat_update(void) { return 0; }
void debug_cheat_draw(void) {}

#endif
