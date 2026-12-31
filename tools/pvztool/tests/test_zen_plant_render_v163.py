"""v163 禅境花园复用战斗植物渲染 + 朝向系统。

需求（用户原话）：
  「花园的植物可以复用已经有的植物系统。就是在战斗里面，植物怎么种植，这里就
   怎么种植……所有的植物在禅境花园里都是：花盆+植物本体的待机动画。」
  「成熟的植物就复用种在花盆上的待机动画。」
  「禅境花园里的植物是有朝向的，这个朝向的系统，在普通战斗模式里面也可以加上。」

落地口径：
  * 渲染唯一实现是 `plant_render_draw()`（plant_sprite.c，入参 `PlantRenderPose`）：
    height/bottom/pad/dx 全部取 `plant_world_size_catalog.h`，战场
    `plant_visual_pose()` 查的也是这张表 —— 所以同一株植物在禅境与战场同尺寸。
    v164 起从 7 个位置参数改成结构体：加视觉维度只加字段，不动调用点。
  * 花盆不再画 zen/pot.png，改成画战场那株 `PlantPot` 的 Idle 组；
    植株按战场 `TD_SLOT_MOUNT_LIFT` 抬高（pb_slot_mount_lift），两级同一条链路。
  * 朝向是渲染层能力：facing_left=1 用 4 顶点纹理画做整幅镜像
    （真机与 PC 垫片都能画；负缩放在 PC 垫片上会算成负矩形宽度直接不画）。
  * 战斗侧只加一位 `Plant.facing_left`，默认 0 → 与改动前逐像素相同。
"""
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"
ANIM = SRC / "animation"
SCENES = SRC / "scenes"
BATTLE = SRC / "battle"
ZEN = SRC / "zen"
PC = ROOT / "native" / "pc"


def _text(p):
    return (ROOT / p).read_text(encoding="utf-8", errors="replace")


def _cc():
    return shutil.which("cc") or shutil.which("gcc")


class ZenPlantRenderSourceTest(unittest.TestCase):
    def test_scene_draws_through_world_renderer(self):
        s = _text(SCENES / "scene_zen.c")
        self.assertIn('plant_render_draw(&pose)', s)
        # 旧的自算高度表必须彻底消失，否则等于又分叉出一套渲染
        self.assertNotIn("heights[4] = { 0, 60, 88, 116 }", s)
        self.assertNotIn("float ph = heights[", s)
        # 虚影与实体必须同一条函数（同一个尺寸/朝向/帧）
        self.assertIn("zen_draw_plant_body(p, cx, mouth, GLOVE_GHOST_TINT)", s)
        self.assertIn("zen_draw_plant_body(p, cx, mouth, 0xFFFFFFFFu)", s)

    def test_no_duplicate_strip_or_clock(self):
        """v164 重构锁：条带绘制只留一份（带 tint），待机时钟只算一处。"""
        s = _text(SCENES / "scene_zen.c")
        self.assertNotIn("zen_draw_strip_tint", s,
                         "带 alpha 的条带副本应该合并进 zen_draw_strip(tint)")
        self.assertIn("static double zen_anim_time(void)", s)
        self.assertEqual(s.count("s_elapsed_frames / 60.0"), 1,
                         "待机时钟应只出现在 zen_anim_time 里")

    def test_pot_reuses_battle_pot_entity(self):
        s = _text(SCENES / "scene_zen.c")
        self.assertIn('#define ZEN_POT_ART "PlantPot"', s)
        # 花盆高度来自战场底座表，而不是禅境自己写死一个数
        self.assertIn("pb_slot_mount_lift(pot_type)", s)
        self.assertIn("plant_render_defaults(&pose, ZEN_POT_ART, cx, base, ZS, zen_anim_time());", s)
        # 进场景预取：花盆 + 当前花园所有植株
        self.assertIn("plant_sprite_prefetch(ZEN_POT_ART, 0)", s)

    def test_no_click_flip_anymore(self):
        """v260：朝向永久化 —— 空手点盆栽不许再翻转，提示行也不许再教。

        用户 2026-11-13：「不希望点击能切换朝向，而是让朝向永久化，植物在
        得到的时候就决定了他的朝向，二分之一朝左、二分之一朝右，不能切换。」
        """
        s = _text(SCENES / "scene_zen.c")
        self.assertNotIn("zen_flip", s, "scene_zen.c 里还留着翻转调用")
        self.assertNotIn("空手点盆栽转向", s, "提示行还在教玩家点盆栽转向")


class FacingRenderSourceTest(unittest.TestCase):
    def test_mirror_path_exists(self):
        c = _text(ANIM / "plant_sprite.c")
        self.assertIn("static void draw_page_slice(", c)
        self.assertIn("int facing_left", c)
        # 镜像走顶点绘制，不能靠负缩放（PC 垫片画不出来）
        self.assertIn("vita2d_draw_array_textured(tex, SCE_GXM_PRIMITIVE_TRIANGLE_STRIP", c)
        # 世界刻度绘制必须查尺寸表
        self.assertIn("const PlantVisualSize *vs = plant_visual_size(pose->name);", c)
        self.assertIn("vs->canvas_h * pose->unit", c)

    def test_header_declares_shared_entrypoints(self):
        h = _text(ANIM / "plant_sprite.h")
        for fn in ("plant_sprite_draw_ex_facing", "plant_sprite_draw_split_facing",
                   "plant_render_draw", "PlantRenderPose"):
            self.assertIn(fn, h)
        # v164：7 个位置参数的世界刻度入口已由 pose 结构取代，不许回流
        self.assertNotIn("plant_sprite_draw_world", h)
        self.assertNotIn("plant_sprite_draw_world", _text(ANIM / "plant_sprite.c"))

    def test_battle_plant_has_facing(self):
        h = _text(BATTLE / "battle_internal.h")
        self.assertIsNotNone(
            re.search(r"int facing_left;\s*\n\} Plant;", h),
            "Plant 结构尾部的 facing_left 丢了")
        r = _text(BATTLE / "battle_render.c")
        self.assertIn("int fleft = p->facing_left;", r)
        self.assertIn("plant_sprite_draw_ex_facing(pd->saveName,px,fy,ph", r)


class ZenModelFacingTest(unittest.TestCase):
    """真编译 zen_model.c + native/pc/test_zen_model.c，跑朝向与存档兼容断言。"""

    def test_pc_unittest(self):
        cc = _cc()
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td) / "test_zen_v163"
            subprocess.run(
                [cc, "-std=c11", "-I" + str(SRC),
                 str(ZEN / "zen_model.c"), str(PC / "test_zen_model.c"),
                 "-o", str(exe)],
                check=True, capture_output=True, cwd=str(ROOT))
            res = subprocess.run([str(exe)], capture_output=True, text=True,
                                 cwd=str(ROOT))
            out = res.stdout + res.stderr
            self.assertEqual(res.returncode, 0, out)
            self.assertIn("ALL PASS (0 failures)", out)
            for line in ("facing decided for every potted plant",
                         "facing random at place time (half each)",
                         "facing decided when potted",
                         "facing survives roundtrip",
                         "v1 save still loads",
                         "v1 save maps to facing right"):
                self.assertIn("ok:   " + line, out)


if __name__ == "__main__":
    unittest.main()
