"""玉米加农炮（占两格）点击取格 + 落点 3x3 格窗口。

用户 2026-11-06 反馈两件事：
  1. 「只有点这个植物的后半格他才会开火，点前半格不会开火」；
  2. 「炸弹落地之后爆炸范围可能有问题」。

1 的取格逻辑本身是对称的（探针证明左右两半、以及真实种植路径都能选中），
真正对不上的地方在**贴图比逻辑足迹大**：逐帧量过烘焙页，CobCannon 的 Idle
帧是 185x277、可视内容 157x93，IceCobCannon 帧 195x292、内容 172x97；
而两格足迹只有 2*S(80)=145px 宽、一格只有 S(98)=89px 高。所以炮身左右各
比足迹宽 6~20px、顶部高出 4~8px，且内容在帧里偏右 → 点炮身边缘时
grid_cell_at_screen() 算出来是邻格（探针印出 col=6，即扩展格的右邻），
按格精确取本体必然扑空。cannon_at() 因此加了「炮身矩形」兜底。

2 的根因是横向用了像素半径（±1*CELL_W = 2 格宽），原作是**格窗口**
（CreateExplode 的 (1.5,1.5) 截断成 (1,1) 当半径 → 3x3 格）。

本测试编译 tools/host_probe/cannon_probe.c + 真实的 battle_actions.c /
battle_world.c / battle_input.c 跑一遍。
"""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"


class CannonTwoCellTest(unittest.TestCase):
    def test_tap_both_halves_and_row_above(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            out = Path(td) / "cannon_probe"
            includes = [
                ROOT / "tools" / "host_probe" / "stub",
                SRC, SRC / "battle", SRC / "gameplay",
                SRC / "animation", SRC / "rendering", SRC / "audio",
            ]
            cmd = [cc, "-std=c11", "-ffunction-sections", "-fdata-sections"]
            cmd += ["-I" + str(p) for p in includes]
            cmd += [
                str(ROOT / "tools" / "host_probe" / "cannon_probe.c"),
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
            # 两格都必须是 span=2，否则扩展格不存在
            self.assertIn("SPAN PlantCobCannon=2 PlantIceCobCannon=2", text)
            # 左右两半都能选中
            self.assertIn("TAP_EXT ret=1", text)
            self.assertIn("AFTER_PLANT tap_owner=1 tap_ext=1", text)
            # 炮身边缘：落格偏到邻格（col=ext+1）也要认得；超出余量 / 邻格有植物则不许抢
            self.assertIn("EDGE_CELL right -> (row=2 col=6)", text)
            self.assertIn("EDGE_BACK  ret=1", text)
            self.assertIn("EDGE_FRONT ret=1", text)
            self.assertIn("FAR_BACK   ret=0", text)
            self.assertIn("NO_STEAL_WHEN_OCCUPIED ret=0", text)
            # 垂直：顶部溢出 6 世界单位认，离 20 就不认
            self.assertIn("TOP_IN  ret=1", text)
            self.assertIn("TOP_OUT ret=0", text)
            # 落点窗口是 3x3 格
            self.assertIn("WINDOW inside=9 (expect 9) outside=0", text)


class CannonExplosionWindowTest(unittest.TestCase):
    """爆炸范围必须按格窗口结算，不能退回像素半径。"""

    def test_projectile_aoe_uses_grid_window(self):
        src = (SRC / "battle" / "battle_projectiles.c").read_text(
            encoding="utf-8", errors="replace"
        )
        # v279：判定仍走「格窗口 + 半径（格数）」，只是窗口目标从
        # zombie_grid_col(z->x) 换成 battle_zombie_in_grid_window() ——
        # 载具（冰车等）按包围盒铺开占用格，普通僵尸仍是锚点单列。
        self.assertIn("battle_zombie_in_grid_window(trow, tcol, b->aoe, b->aoe, z)", src)
        self.assertIn('#include "battle_zombies.h"', src)
        self.assertNotIn("fabsf(z->x - b->x) > rx", src)

    def test_window_helper_matches_original_radius_semantics(self):
        geo = (SRC / "battle" / "battle_geometry.h").read_text(
            encoding="utf-8", errors="replace"
        )
        self.assertIn("grid_window_contains", geo)
        # range 是半径：dr/dc 都在 [-range, range] 内才算命中
        self.assertIn("dr >= -range && dr <= range", geo)
        self.assertIn("dc >= -range && dc <= range", geo)


if __name__ == "__main__":
    unittest.main()
