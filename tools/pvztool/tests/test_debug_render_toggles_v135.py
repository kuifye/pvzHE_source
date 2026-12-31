# -*- coding: utf-8 -*-
"""v135：原作没有的调试渲染 UI 收进作弊面板，默认全关。

用户 2026-11-08 反馈：
  - 半透明影子不要因无效落点变红（原作没有这种可种性染色）
  - 黄色选中格子框 / 僵尸血条 / 大炮装填 CD 与就绪提示 -> 作弊开关，默认关
  - 大炮装填计时玩法保持原作 35s/30s，永久生效（用户确认「只关渲染 UI」）

C 探针真编译 debug_cheat.c：验证三个开关默认关闭、非管理员恒关、
面板里三行各自能 toggle 对应字段；源码契约锁渲染层接入点与玩法未改。
v136：第 2 行改叫「关闭植物、僵尸血量」，并同时管植物血条；
本文件只同步受影响的断言，新增行为的回归见 test_hp_bars_v136.py。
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

int profile_is_admin(void) { return s_admin; }
void draw_text(float x, float y, float px, unsigned int c, const char *s) {
    (void)x; (void)y; (void)px; (void)c; (void)s;
}
void draw_text_right(float x, float y, float px, unsigned int c, const char *s) {
    (void)x; (void)y; (void)px; (void)c; (void)s;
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
    ok &= check("DEFAULT_OFF",
                cheat_show_grid_cursor() == 0 &&
                cheat_show_zombie_hp() == 0 &&
                cheat_show_cannon_ui() == 0);

    g_cheat.showGridCursor = 1;
    g_cheat.showZombieHp = 1;
    g_cheat.showCannonUi = 1;
    ok &= check("FIELDS_ENABLE",
                cheat_show_grid_cursor() == 1 &&
                cheat_show_zombie_hp() == 1 &&
                cheat_show_cannon_ui() == 1);

    s_admin = 0;
    ok &= check("NON_ADMIN_OFF",
                cheat_show_grid_cursor() == 0 &&
                cheat_show_zombie_hp() == 0 &&
                cheat_show_cannon_ui() == 0);
    debug_cheat_update();
    ok &= check("NON_ADMIN_CLEARS",
                g_cheat.showGridCursor == 0 && g_cheat.showZombieHp == 0 &&
                g_cheat.showCannonUi == 0);

    /* 面板：SELECT 打开，逐行按 X，确认三行各自能 toggle 对应字段 */
    s_admin = 1;
    debug_cheat_init();
    app.scene = SCENE_BATTLE;
    inp.held = 0;
    inp.pressed = SCE_CTRL_SELECT;
    debug_cheat_update();
    ok &= check("PANEL_OPENS", g_cheat.visible == 1);

    int hit_grid = 0, hit_hp = 0, hit_cannon = 0;
    for (int i = 0; i < 24; ++i) {
        inp.pressed = SCE_CTRL_DOWN;
        debug_cheat_update();
        inp.pressed = SCE_CTRL_CROSS;
        debug_cheat_update();
        hit_grid |= (g_cheat.showGridCursor != 0);
        hit_hp |= (g_cheat.showZombieHp != 0);
        hit_cannon |= (g_cheat.showCannonUi != 0);
        inp.pressed = SCE_CTRL_CROSS;
        debug_cheat_update();
    }
    ok &= check("PANEL_TOGGLE_GRID", hit_grid);
    ok &= check("PANEL_TOGGLE_ZHP", hit_hp);
    ok &= check("PANEL_TOGGLE_CANNON", hit_cannon);

    /* 面板绘制路径（含新增三行的 on 判定）不应崩溃 */
    debug_cheat_draw();
    ok &= check("PANEL_DRAW_OK", 1);

    if (ok) printf("RESULT PASS\n");
    return ok ? 0 : 1;
}
'''


class DebugCheatToggleProbeTest(unittest.TestCase):
    def test_three_toggles_default_off_and_panel_wiring(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            stub = tmp / "stub"
            stub.mkdir()
            for name, body in STUBS.items():
                (stub / name).write_text(body, encoding="utf-8")
            probe = tmp / "probe_debug_toggles.c"
            probe.write_text(PROBE, encoding="utf-8")
            out = tmp / "probe_debug_toggles"
            cmd = [cc, "-std=c11", "-I" + str(stub),
                   "-I" + str(DEBUG_DIR), str(probe),
                   str(DEBUG_DIR / "debug_cheat.c"), "-o", str(out)]
            compiled = subprocess.run(cmd, capture_output=True, text=True)
            self.assertEqual(compiled.returncode, 0, compiled.stderr)
            res = subprocess.run([str(out)], capture_output=True, text=True)
            text = res.stdout
            self.assertEqual(res.returncode, 0, text + res.stderr)
            self.assertIn("RESULT PASS", text)
            for tag in ("DEFAULT_OFF", "FIELDS_ENABLE", "NON_ADMIN_OFF",
                        "NON_ADMIN_CLEARS", "PANEL_OPENS",
                        "PANEL_TOGGLE_GRID", "PANEL_TOGGLE_ZHP",
                        "PANEL_TOGGLE_CANNON", "PANEL_DRAW_OK"):
                self.assertIn(tag + " 1", text, text)


class DebugRenderSourceContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cheat_h = (DEBUG_DIR / "debug_cheat.h").read_text(
            encoding="utf-8", errors="replace")
        cls.cheat_c = (DEBUG_DIR / "debug_cheat.c").read_text(
            encoding="utf-8", errors="replace")
        cls.render = (SRC / "battle" / "battle_render.c").read_text(
            encoding="utf-8", errors="replace")
        cls.plants_h = (SRC / "battle" / "battle_plants.h").read_text(
            encoding="utf-8", errors="replace")
        cls.behavior = (SRC / "gameplay" / "plant_behavior.c").read_text(
            encoding="utf-8", errors="replace")

    def test_cheat_state_and_api(self):
        for field in ("int showGridCursor;", "int showZombieHp;",
                      "int showCannonUi;"):
            self.assertIn(field, self.cheat_h)
        for api in ("int cheat_show_grid_cursor(void);",
                    "int cheat_show_zombie_hp(void);",
                    "int cheat_show_cannon_ui(void);"):
            self.assertIn(api, self.cheat_h)
            self.assertIn(api.replace(";", " {"), self.cheat_c)
        self.assertIn("g_cheat.showZombieHp || g_cheat.showZombieName",
                      self.cheat_c)

    def test_panel_rows(self):
        for row in ("CH_ROW_GRID_CURSOR", "CH_ROW_ZHP", "CH_ROW_CANNON_UI"):
            self.assertIn(row, self.cheat_c)
        for label in ("显示选中格子框", "关闭植物、僵尸血量", "大炮装填 UI"):
            self.assertIn('"' + label + '"', self.cheat_c)
        for case in ("case CH_ROW_GRID_CURSOR:", "case CH_ROW_ZHP:",
                     "case CH_ROW_CANNON_UI:"):
            self.assertIn(case, self.cheat_c)
        # 每个新行在 ON/OFF 显示里都有自己的取值分支
        self.assertIn(": (i == CH_ROW_GRID_CURSOR) ? g_cheat.showGridCursor",
                      self.cheat_c)
        self.assertIn(": (i == CH_ROW_ZHP) ? !g_cheat.showZombieHp",
                      self.cheat_c)
        self.assertIn(": g_cheat.showCannonUi;", self.cheat_c)

    def test_render_is_gated_by_cheat_switches(self):
        self.assertIn("if (cheat_show_cannon_ui() && world->state == ST_PLAY) {",
                      self.render)
        self.assertIn("if (cheat_show_cannon_ui() && world->state == ST_PLAY && "
                      "world->cannon_armed)", self.render)
        self.assertIn("if (!cheat_show_zombie_hp()) return;", self.render)
        self.assertIn("if (cheat_show_grid_cursor() || world->shovel) {",
                      self.render)
        self.assertNotIn("} else if (debug_access_allowed()) {", self.render)
        self.assertNotIn("if (!debug_access_allowed()) return;", self.render)

    def test_no_red_invalid_landing_tint(self):
        for red in ("RGBA8(255, 120, 110, 110)", "RGBA8(255, 90, 70, 95)",
                    "RGBA8(255, 120, 110, 70)"):
            self.assertNotIn(red, self.render)
        self.assertNotIn("int blocked = 1;", self.render)
        # v134 的白色半透明影子仍在（不能被这次改动弄丢）
        self.assertIn("RGBA8(255, 255, 255, 155)", self.render)
        self.assertIn("plant_card_draw_type_tint(pt, x, y, size, size, tint)",
                      self.render)

    def test_cannon_reload_gameplay_untouched(self):
        # 用户明确选「只关渲染 UI」：装填计时玩法保持原作 35s/30s 永久生效
        self.assertIn("return p->act_timer >= pb_cannon_reload(p->type);",
                      self.plants_h)
        self.assertIn("return pb_is_pea_cannon(type) ? 30.0f : 35.0f;",
                      self.behavior)


if __name__ == "__main__":
    unittest.main()
