# -*- coding: utf-8 -*-
"""v136：植物血条并入「关闭植物、僵尸血量」这一个作弊选项。

用户 2026-11-08 反馈：植物血量也要和僵尸血量一样默认关掉，并且放在
同一个作弊选项里，名字叫「关闭植物、僵尸血量」。

改动前：植物血条那一趟用 `debug_access_allowed()` 做 guard —— 只要登录的是
管理员就常驻显示；僵尸血条则由 v135 的作弊项控制。两者不同步。

改动后：
  - 共用 g_cheat.showZombieHp 一个字段 / 面板一行；
  - 面板项语义是「关闭」，所以 ON = 血条隐藏（默认），OFF = 调试时画血条；
  - cheat_show_hp_bars()  = 纯共用开关，植物血条用它；
  - cheat_show_zombie_hp() = 共用开关 || 显示僵尸名字（v135 旧习惯，只连带僵尸）；
  - 只改渲染，不动任何血量数值 / 伤害玩法。

C 探针真编译 debug_cheat.c，验证默认状态、同一字段同时控制两边、
「显示僵尸名字」不连带植物血条、非管理员恒关，以及面板 ON/OFF 反义显示。
"""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"
DEBUG_DIR = SRC / "debug"

STUBS = {
    "input.h": r'''#ifndef STUB_INPUT_H
#define STUB_INPUT_H
typedef struct { unsigned int pressed, held; int tap_x, tap_y; } StubInputState;
extern StubInputState inp;
#define SCE_CTRL_SELECT   0x00000001u
#define SCE_CTRL_DOWN     0x00000002u
#define SCE_CTRL_UP       0x00000004u
#define SCE_CTRL_CROSS    0x00000008u
#define SCE_CTRL_TRIANGLE 0x00000010u
#define SCE_CTRL_LTRIGGER 0x00000020u
#endif
''',
    "app.h": r'''#ifndef STUB_APP_H
#define STUB_APP_H
enum { SCENE_MENU = 0, SCENE_PICK = 1, SCENE_BATTLE = 2, SCENE_ZEN = 3 };
typedef struct { int scene; } StubApp;
extern StubApp app;
#endif
''',
    "profile.h": r'''#ifndef STUB_PROFILE_H
#define STUB_PROFILE_H
int profile_is_admin(void);
#endif
''',
    "render.h": r'''#ifndef STUB_RENDER_H
#define STUB_RENDER_H
#define RGBA8(r,g,b,a) ((unsigned int)(((a)&255u)<<24|((r)&255u)<<16|((g)&255u)<<8|((b)&255u)))
void draw_text(float, float, float, unsigned int, const char *);
void draw_text_right(float, float, float, unsigned int, const char *);
void draw_text_center(float, float, float, unsigned int, const char *);
void vita2d_draw_rectangle(float, float, float, float, unsigned int);
#endif
''',
    "ui.h": r'''#ifndef STUB_UI_H
#define STUB_UI_H
void ui_panel(float, float, float, float, unsigned int, unsigned int);
#endif
''',
}

PROBE = r'''#include <stdio.h>
#include <string.h>
#include "debug_cheat.h"
#include "input.h"
#include "app.h"

StubInputState inp;
StubApp app;
static int s_admin = 1;

/* 记录 debug_cheat_draw() 每行右侧的 ON/OFF，用来锁「关闭」语义 */
static char s_right[16][16];
static int s_right_n;

int profile_is_admin(void) { return s_admin; }
void draw_text(float x, float y, float px, unsigned int c, const char *s) {
    (void)x; (void)y; (void)px; (void)c; (void)s;
}
void draw_text_right(float x, float y, float px, unsigned int c, const char *s) {
    (void)x; (void)y; (void)px; (void)c;
    if (s_right_n < 16) {
        snprintf(s_right[s_right_n], sizeof(s_right[0]), "%s", s);
        s_right_n++;
    }
}
void draw_text_center(float x, float y, float px, unsigned int c, const char *s) {
    (void)x; (void)y; (void)px; (void)c; (void)s;
}
void ui_panel(float x, float y, float w, float h, unsigned int a, unsigned int b) {
    (void)x; (void)y; (void)w; (void)h; (void)a; (void)b;
}
void vita2d_draw_rectangle(float x, float y, float w, float h, unsigned int c) {
    (void)x; (void)y; (void)w; (void)h; (void)c;
}

static int check(const char *tag, int ok) {
    printf("%s %d\n", tag, ok ? 1 : 0);
    return ok;
}

int main(void) {
    int ok = 1;
    debug_cheat_init();
    ok &= check("DEFAULT_BOTH_HIDDEN",
                cheat_show_hp_bars() == 0 && cheat_show_zombie_hp() == 0);

    /* 同一字段：按一次开关，植物血条与僵尸血条同时放行 */
    g_cheat.showZombieHp = 1;
    ok &= check("ONE_FIELD_DRIVES_BOTH",
                cheat_show_hp_bars() == 1 && cheat_show_zombie_hp() == 1);

    /* 「显示僵尸名字」只连带僵尸血条，不能把植物血条也放出来 */
    g_cheat.showZombieHp = 0;
    g_cheat.showZombieName = 1;
    ok &= check("ZNAME_ONLY_UNGATES_ZOMBIE",
                cheat_show_hp_bars() == 0 && cheat_show_zombie_hp() == 1);
    g_cheat.showZombieName = 0;

    s_admin = 0;
    ok &= check("NON_ADMIN_OFF",
                cheat_show_hp_bars() == 0 && cheat_show_zombie_hp() == 0);
    debug_cheat_update();
    ok &= check("NON_ADMIN_CLEARS", g_cheat.showZombieHp == 0);

    /* 面板：默认「关闭植物、僵尸血量」显示 ON（= 血条已关闭） */
    s_admin = 1;
    debug_cheat_init();
    app.scene = SCENE_BATTLE;
    inp.held = 0;
    inp.pressed = SCE_CTRL_SELECT;
    debug_cheat_update();
    ok &= check("PANEL_OPENS", g_cheat.visible == 1);
    s_right_n = 0;
    debug_cheat_draw();
    ok &= check("PANEL_ROWS_DRAWN", s_right_n >= 9);
    ok &= check("PANEL_DEFAULT_SHOWS_ON",
                strcmp(s_right[8], "ON") == 0);

    /* 走到第 9 行（index 8 = CH_ROW_ZHP）按 X：切到 OFF = 显示两边血条 */
    for (int i = 0; i < 8; ++i) {
        inp.pressed = SCE_CTRL_DOWN;
        debug_cheat_update();
    }
    inp.pressed = SCE_CTRL_CROSS;
    debug_cheat_update();
    ok &= check("PANEL_TOGGLE_SHOWS_BOTH",
                g_cheat.showZombieHp == 1 && cheat_show_hp_bars() == 1 &&
                cheat_show_zombie_hp() == 1);
    s_right_n = 0;
    debug_cheat_draw();
    ok &= check("PANEL_ON_BECOMES_OFF", strcmp(s_right[8], "OFF") == 0);

    /* 再按一次回到关闭 */
    inp.pressed = SCE_CTRL_CROSS;
    debug_cheat_update();
    ok &= check("PANEL_TOGGLE_BACK",
                g_cheat.showZombieHp == 0 && cheat_show_hp_bars() == 0);

    if (ok) printf("RESULT PASS\n");
    return ok ? 0 : 1;
}
'''


class HpBarsProbeTest(unittest.TestCase):
    def test_shared_switch_and_inverted_panel_label(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            stub = tmp / "stub"
            stub.mkdir()
            for name, body in STUBS.items():
                (stub / name).write_text(body, encoding="utf-8")
            probe = tmp / "probe_hp_bars.c"
            probe.write_text(PROBE, encoding="utf-8")
            out = tmp / "probe_hp_bars"
            cmd = [cc, "-std=c11", "-I" + str(stub),
                   "-I" + str(DEBUG_DIR), str(probe),
                   str(DEBUG_DIR / "debug_cheat.c"), "-o", str(out)]
            compiled = subprocess.run(cmd, capture_output=True, text=True)
            self.assertEqual(compiled.returncode, 0, compiled.stderr)
            res = subprocess.run([str(out)], capture_output=True, text=True)
            text = res.stdout
            self.assertEqual(res.returncode, 0, text + res.stderr)
            self.assertIn("RESULT PASS", text)
            for tag in ("DEFAULT_BOTH_HIDDEN", "ONE_FIELD_DRIVES_BOTH",
                        "ZNAME_ONLY_UNGATES_ZOMBIE", "NON_ADMIN_OFF",
                        "NON_ADMIN_CLEARS", "PANEL_OPENS", "PANEL_ROWS_DRAWN",
                        "PANEL_DEFAULT_SHOWS_ON", "PANEL_TOGGLE_SHOWS_BOTH",
                        "PANEL_ON_BECOMES_OFF", "PANEL_TOGGLE_BACK"):
                self.assertIn(tag + " 1", text, text)


class HpBarsSourceContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cheat_h = (DEBUG_DIR / "debug_cheat.h").read_text(
            encoding="utf-8", errors="replace")
        cls.cheat_c = (DEBUG_DIR / "debug_cheat.c").read_text(
            encoding="utf-8", errors="replace")
        cls.render = (SRC / "battle" / "battle_render.c").read_text(
            encoding="utf-8", errors="replace")

    def test_shared_api(self):
        self.assertIn("int cheat_show_hp_bars(void);", self.cheat_h)
        self.assertIn("int cheat_show_hp_bars(void) {", self.cheat_c)
        self.assertIn("return debug_access_allowed() && g_cheat.showZombieHp;",
                      self.cheat_c)
        self.assertIn("g_cheat.showZombieHp || g_cheat.showZombieName",
                      self.cheat_c)

    def test_single_panel_row_named_as_requested(self):
        self.assertIn('"关闭植物、僵尸血量"', self.cheat_c)
        self.assertNotIn('"显示僵尸血条"', self.cheat_c)
        self.assertEqual(self.cheat_c.count("CH_ROW_ZHP"), 3)
        # 语义是「关闭」：字段 0（血条隐藏）时该行显示 ON
        self.assertIn(": (i == CH_ROW_ZHP) ? !g_cheat.showZombieHp",
                      self.cheat_c)

    def test_plant_hp_bar_is_gated_by_shared_switch(self):
        self.assertIn("if (cheat_show_hp_bars()) for (int r = 0; r < ROWS; r++) {",
                      self.render)
        # 旧的「管理员常驻显示」入口必须消失
        self.assertNotIn("if (debug_access_allowed()) for (int r = 0; r < ROWS; r++) {",
                         self.render)
        # 渲染层不应再有任何「靠管理员权限直连」的调用（块注释里的说明除外）
        live_calls = [ln for ln in self.render.splitlines()
                      if "debug_access_allowed(" in ln
                      and not ln.lstrip().startswith("*")]
        self.assertEqual(live_calls, [], live_calls)
        # 血条本身的画法没动，只是被 gate 收住了
        self.assertIn("if (!p->used || p->hp >= p->max_hp) continue;", self.render)
        self.assertIn("float w = 50.0f * (p->hp / p->max_hp);", self.render)
        self.assertIn("vita2d_draw_rectangle(hx, hy, w, 4, RGBA8(90, 220, 90, 255));",
                      self.render)
        # v135 的僵尸血条 / 选中格子框接入点保持不变
        self.assertIn("if (!cheat_show_zombie_hp()) return;", self.render)
        self.assertIn("if (cheat_show_grid_cursor() || world->shovel) {",
                      self.render)


if __name__ == "__main__":
    unittest.main()
