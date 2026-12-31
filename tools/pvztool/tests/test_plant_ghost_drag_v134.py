# -*- coding: utf-8 -*-
"""v134：选中保持 + 半透明种植影子 + 拖放种植 回归。

用户 2026-11-07 反馈：选中植物后点到格子外会被取消；并要求选中时指针附近
出现半透明植物影子、以及「点卡→点草坪」之外还能拖放种植。

C 探针真编译 battle_input.c / battle_actions.c / battle_world.c，跑完整的
「按下→按住→抬起」帧序列；源码契约部分锁渲染层与输入层的接入点。
"""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"
PC = ROOT.parent / "pvzpsv-pc" / "src"


class PlantGhostDragProbeTest(unittest.TestCase):
    def test_focus_and_drag_semantics(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            out = Path(td) / "ghost_drag_probe"
            includes = [
                ROOT / "tools" / "host_probe" / "stub",
                SRC, SRC / "battle", SRC / "gameplay",
                SRC / "animation", SRC / "rendering", SRC / "audio",
            ]
            cmd = [cc, "-std=c11", "-ffunction-sections", "-fdata-sections"]
            cmd += ["-I" + str(p) for p in includes]
            cmd += [
                str(ROOT / "tools" / "host_probe" / "plant_ghost_drag_probe.c"),
                str(SRC / "battle" / "battle_actions.c"),
                str(SRC / "battle" / "battle_world.c"),
                str(SRC / "battle" / "battle_input.c"),
                "-Wl,--gc-sections", "-lm", "-o", str(out),
            ]
            subprocess.run(cmd, check=True, capture_output=True)
            res = subprocess.run([str(out)], capture_output=True, text=True)
            text = res.stdout
            self.assertEqual(res.returncode, 0, text + res.stderr)
            self.assertIn("RESULT PASS", text)
            for tag in (
                "FOCUS_OFFGRID_PRESS", "FOCUS_OFFGRID_RELEASE",
                "FOCUS_CANNOT_PLANT", "CLICK_CLICK_PLANT",
                "DRAG_FROM_CARD", "DRAG_FIELD_NO_EARLY_PLANT",
                "DRAG_FROM_FIELD", "DRAG_RELEASE_OFFGRID",
                "CROSS_KEEP_FOCUS", "POINTER_PASSTHROUGH",
            ):
                self.assertIn(tag + " 1", text, text)


class PlantGhostSourceContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.inp_c = (SRC / "battle" / "battle_input.c").read_text(
            encoding="utf-8", errors="replace")
        cls.inp_h = (SRC / "battle" / "battle_input.h").read_text(
            encoding="utf-8", errors="replace")
        cls.internal = (SRC / "battle" / "battle_internal.h").read_text(
            encoding="utf-8", errors="replace")
        cls.render = (SRC / "battle" / "battle_render.c").read_text(
            encoding="utf-8", errors="replace")
        cls.battle = (SRC / "battle" / "battle.c").read_text(
            encoding="utf-8", errors="replace")
        cls.card_c = (SRC / "rendering" / "plant_card.c").read_text(
            encoding="utf-8", errors="replace")
        cls.card_h = (SRC / "rendering" / "plant_card.h").read_text(
            encoding="utf-8", errors="replace")
        cls.input_h = (SRC / "platform" / "input.h").read_text(
            encoding="utf-8", errors="replace")
        cls.input_c = (SRC / "platform" / "input.c").read_text(
            encoding="utf-8", errors="replace")
        cls.pc_input = (ROOT.parent / "pvzpsv-pc" / "src" / "pc_input.c").read_text(
            encoding="utf-8", errors="replace")

    def test_invalid_tap_never_clears_focus(self):
        # 触摸路径里不再有「种不下就 clear_focus」的分支
        self.assertNotIn("} else {\n\t\t\t\t\t\tbattle_actions_clear_focus(world);",
                         self.inp_c)
        self.assertIn("world->drag_mode = 3;", self.inp_c)
        self.assertIn("} else if (mode == 3) {", self.inp_c)
        # 只有明确的取消键 / 种下成功才会交出焦点
        self.assertIn("battle_actions_plant(&actions, r, c)", self.inp_c)
        self.assertIn("if (world->cannon_armed) battle_actions_cancel_cannon(&actions);",
                      self.inp_c)

    def test_pointer_reaches_renderer(self):
        self.assertIn("int pointer_x, pointer_y;       /* v134", self.inp_h)
        self.assertIn("int  pointer_x, pointer_y, pointer_valid;", self.internal)
        self.assertIn(".pointer_x=inp.pointer_x,.pointer_y=inp.pointer_y,", self.battle)
        self.assertIn("world->pointer_valid = frame->pointer_valid;", self.inp_c)
        self.assertIn("int pointer_valid;", self.input_h)
        self.assertIn("inp.pointer_valid = inp.touch_down;", self.input_c)
        self.assertIn("inp.pointer_valid = 1;", self.pc_input)
        self.assertIn("inp.rel_x = (int)gx; inp.rel_y = (int)gy;", self.pc_input)

    def test_ghost_is_drawn_and_tinted(self):
        self.assertIn("draw_plant_ghost(world);", self.render)
        self.assertIn("static void draw_plant_ghost(const Game *w)", self.render)
        self.assertIn("plant_card_draw_type_tint(pt, x, y, size, size, tint)",
                      self.render)
        self.assertIn("grid_cell_at_screen(w, w->pointer_x, w->pointer_y, &r, &c)",
                      self.render)
        self.assertIn("RGBA8(255, 255, 255, 155)", self.render)
        self.assertIn("plant_card_draw_type_tint", self.card_h)
        self.assertIn("vita2d_draw_texture_tint_part_scale(s_atlas", self.card_c)

    def test_ghost_draw_order(self):
        # 影子压在光标框之上、UI 之下，不会被顶栏盖住也不会盖住 HUD
        self.assertIn("draw_cursor(world);\n    draw_plant_ghost(world);", self.render)
        self.assertIn("draw_plant_ghost(world);   /* v134 半透明种植影子 */\n"
                      "    draw_ui(world, level);", self.render)


if __name__ == "__main__":
    unittest.main()
