# -*- coding: utf-8 -*-
"""v280：泳池推车 / 屋顶推车的贴图缩到原来的一半多一点。

维护者原话（2026-11-14，四轮）：
  ① 「把泳池推车和屋顶推车的贴图大小缩小110%」
  ② 「我其实意思是 *0.45 左右，就是原本的大小是缩小后的大小的二点一倍左右」
  ③ 「屋顶推车可以大33%」
  ④ 「屋顶车再大10%」

口径：CLEANER_ART_SCALE = 0.45（0.45 → 原图/缩小后 = 1/0.45 = 2.22 倍；
0.476 才是严格 2.10 倍，两者都在「左右」范围内，取维护者给的 0.45）。
屋顶车走独立的 ROOF_CLEANER_SCALE = 0.45 × 1.33 × 1.10 = 0.6584，
倍率按口语逐次叠乘（1.33 是③、1.10 是④），池车仍只有 0.45。

改动点只有 battle_render.c::draw_mowers()：
  · CLEANER_ART_SCALE 0.45f + ROOF_CLEANER_SCALE (= 0.45 * 1.33 * 1.10)；
  · 泳池分支 h = S(POOL_CLEANER_H * CLEANER_ART_SCALE)；
  · 屋顶分支 h = S(ROOF_CLEANER_H * ROOF_CLEANER_SCALE)；
  · 陆地割草机 S(58.0f) 一行不动（用户只说这两台）；
  · 底边锚点不动（泳池贴 cell_bottom，屋顶再叠 roof_dy_x 的坡高），
    缩的是车体本身，不会离地 / 顶穿格子；
  · draw_sprite_center 内部 scale = h / 图高，宽度等比跟随，
    所以只乘高度就等价于整图等比缩放。

本测试纯静态锁 + 按同一套数学复算，不依赖 C 编译器（真编译走编译机）。
"""
import re
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
RENDER_C = ROOT / 'native/src/battle/battle_render.c'
MOWER_PNG = ROOT / 'native/assets/game/mower.png'
POOL_PNG = ROOT / 'native/assets/game/pool_cleaner.png'
ROOF_PNG = ROOT / 'native/assets/game/roof_cleaner.png'

RENDER = RENDER_C.read_text(encoding='utf-8')
WORLD_SCALE = 544.0 / 600.0


def png_size(p):
    """不依赖 Pillow：直接读 PNG IHDR 的宽高。"""
    data = p.read_bytes()[:26]
    assert data[:8] == b'\x89PNG\r\n\x1a\n', '%s 不是 PNG' % p.name
    w, h = struct.unpack('>II', data[16:24])
    return float(w), float(h)


def block(src, start, end='\n}\n'):
    i = src.index(start)
    return src[i:src.index(end, i)]


def macro(src, name):
    m = re.search(r'#define\s+%s\s+([0-9.]+)f?' % name, src)
    return float(m.group(1)) if m else None


def roof_multipliers():
    """ROOF_CLEANER_SCALE 定义里那串倍率（1.33、1.10……），按顺序取出来。"""
    m = re.search(r'#define\s+ROOF_CLEANER_SCALE\s+\(([^)]*)\)', RENDER)
    if not m:
        return []
    return [float(x) for x in re.findall(r'([0-9.]+)f', m.group(1))]


def roof_scale():
    base = macro(RENDER, 'CLEANER_ART_SCALE')
    if base is None:
        return None
    v = base
    for x in roof_multipliers():
        v *= x
    if not roof_multipliers():
        return None
    return v


POOL_SCALE = macro(RENDER, 'CLEANER_ART_SCALE')
ROOF_SCALE = roof_scale()


DRAW = block(RENDER, 'static void draw_mowers(const Game *world) {')
POOL_BRANCH = DRAW[DRAW.index('MOWER_POOL'):DRAW.index('MOWER_ROOF')]
ROOF_BRANCH = DRAW[DRAW.index('MOWER_ROOF'):DRAW.index('draw_sprite_center')]


class TestScaleConstantV280(unittest.TestCase):
    """0.45 这个系数本身：存在、唯一、是「缩一半多」。"""

    def test_scale_macro_exists(self):
        self.assertIsNotNone(macro(RENDER, 'CLEANER_ART_SCALE'),
                             'CLEANER_ART_SCALE 必须定义')

    def test_scale_is_0_45(self):
        self.assertAlmostEqual(macro(RENDER, 'CLEANER_ART_SCALE'), 0.45, places=4)

    def test_scale_means_about_2_1x(self):
        """维护者口径：原图是缩小后的 2.1 倍左右 → 系数落在 0.44~0.48。"""
        v = macro(RENDER, 'CLEANER_ART_SCALE')
        self.assertGreaterEqual(v, 0.44)
        self.assertLessEqual(v, 0.48)
        self.assertAlmostEqual(1.0 / v, 2.22, delta=0.05)

    def test_base_heights_untouched(self):
        """基准高度沿用 v278 反推值，别顺手改基准。"""
        self.assertAlmostEqual(macro(RENDER, 'POOL_CLEANER_H'), 122.4, places=2)
        self.assertAlmostEqual(macro(RENDER, 'ROOF_CLEANER_H'), 52.9, places=2)

    def test_roof_multipliers_are_1_33_then_1_10(self):
        """屋顶倍率按口语逐次叠乘：1.33（+33%）再 1.10（+10%）。"""
        mult = roof_multipliers()
        self.assertEqual(len(mult), 2, '应正好两级倍率：1.33 与 1.10')
        self.assertAlmostEqual(mult[0], 1.33, places=4)
        self.assertAlmostEqual(mult[1], 1.10, places=4)
        self.assertAlmostEqual(mult[0] * mult[1], 1.463, places=4)

    def test_roof_scale_value(self):
        """0.45 × 1.33 × 1.10 = 0.6584。"""
        self.assertAlmostEqual(ROOF_SCALE, 0.6584, places=3)
        self.assertAlmostEqual(ROOF_SCALE / POOL_SCALE, 1.463, places=3)

    def test_pool_branch_uses_base_scale(self):
        """池车不许被屋顶的倍率带跑。"""
        self.assertNotIn('POOL_CLEANER_H * ROOF_CLEANER_SCALE', DRAW)

    def test_scale_used_exactly_twice(self):
        """两台推车各乘一次自己的系数；多一处/少一处都说明误用了。"""
        uses = re.findall(r'\*\s*(?:CLEANER_ART_SCALE|ROOF_CLEANER_SCALE)\)', DRAW)
        self.assertEqual(len(uses), 2, 'draw_mowers() 里应正好两处乘缩放系数')


class TestBranchWiringV280(unittest.TestCase):
    """两个分支各自真的乘上了，且底边锚点没有跟着缩。"""

    def test_pool_branch_scaled(self):
        self.assertIn('h  = S(POOL_CLEANER_H * CLEANER_ART_SCALE);', POOL_BRANCH)

    def test_roof_branch_scaled(self):
        self.assertIn('h  = S(ROOF_CLEANER_H * ROOF_CLEANER_SCALE);', ROOF_BRANCH)

    def test_pool_bottom_anchor_kept(self):
        self.assertIn('gy = cell_bottom(r) - h;', POOL_BRANCH,
                      '泳池车底边仍贴行地面（不能改成按格中心）')

    def test_roof_bottom_anchor_kept(self):
        self.assertIn('gy = cell_bottom(r) + S(roof_dy_x(world, world->mower_x[r])) - h;',
                      ROOF_BRANCH, '屋顶车底边仍贴 roof_dy_x 给的斜坡地面')

    def test_land_mower_untouched(self):
        """陆地割草机不在需求范围内，高度与锚点都不许动。"""
        self.assertIn('float h  = S(58.0f);', DRAW)
        self.assertIn('float gy = cell_bottom(r) - h;', DRAW)
        self.assertNotIn('S(58.0f * CLEANER_ART_SCALE)', DRAW)

    def test_draw_keeps_aspect(self):
        """宽度靠 draw_sprite_center 的 scale=h/图高 等比跟随。"""
        self.assertIn('draw_sprite_center(spr(spr_id), world->mower_x[r], gy, h, 0);', DRAW)

    def test_single_draw_call(self):
        """每行只画一次推车，别为了缩放另开一条绘制路径。"""
        self.assertEqual(DRAW.count('draw_sprite_center('), 1)


class TestRenderedSizeV280(unittest.TestCase):
    """按真实 PNG 尺寸复算屏幕像素，确认缩到约 1/2.22 且还看得见。"""

    @classmethod
    def setUpClass(cls):
        cls.mw, cls.mh = png_size(MOWER_PNG)
        cls.pw, cls.ph = png_size(POOL_PNG)
        cls.rw, cls.rh = png_size(ROOF_PNG)
        cls.k = macro(RENDER, 'CLEANER_ART_SCALE')
        cls.kr = roof_scale()

    def px_height(self, base_h, scale=1.0):
        return base_h * WORLD_SCALE * scale

    def test_assets_match_v278_baseline(self):
        """基准高度是按这三张图的构图反推的，素材换了必须重算。"""
        self.assertEqual((self.mw, self.mh), (78.0, 64.0))
        self.assertEqual((self.pw, self.ph), (300.0, 418.0))
        self.assertEqual((self.rw, self.rh), (320.0, 240.0))

    def test_pool_shrinks_to_0_45(self):
        before = self.px_height(macro(RENDER, 'POOL_CLEANER_H'))
        after = self.px_height(macro(RENDER, 'POOL_CLEANER_H'), self.k)
        self.assertAlmostEqual(after / before, 0.45, places=6)
        self.assertAlmostEqual(before / after, 2.22, delta=0.01)

    def test_roof_shrinks_to_0_6584(self):
        """屋顶车 = 0.45 × 1.33 × 1.10 = 0.6584，比池车大 46.3%。"""
        before = self.px_height(macro(RENDER, 'ROOF_CLEANER_H'))
        after = self.px_height(macro(RENDER, 'ROOF_CLEANER_H'), self.kr)
        self.assertAlmostEqual(after / before, 0.6584, places=3)
        self.assertAlmostEqual(before / after, 1.519, delta=0.01)

    def test_pool_drawn_size(self):
        """整图 418 高里车体只占下面 198（47.4%），这是 v278 的构图口径。"""
        h = self.px_height(macro(RENDER, 'POOL_CLEANER_H'), self.k)
        w = h * self.pw / self.ph
        self.assertAlmostEqual(h, 49.94, delta=0.2)
        self.assertAlmostEqual(w, 35.85, delta=0.2)
        body_h = h * 198.0 / 418.0
        body_w = w * 242.0 / 300.0
        self.assertAlmostEqual(body_h, 23.66, delta=0.2)
        self.assertAlmostEqual(body_w, 28.92, delta=0.2)

    def test_roof_drawn_size(self):
        h = self.px_height(macro(RENDER, 'ROOF_CLEANER_H'), self.kr)
        w = h * self.rw / self.rh
        self.assertAlmostEqual(h, 31.58, delta=0.2)
        self.assertAlmostEqual(w, 42.10, delta=0.2)

    def test_cleaners_smaller_than_land_mower(self):
        """维护者的心理基准：两台清洁车原来和割草机同宽（64.1），现在明显小一圈；
        屋顶车比池车车体大一档（+33% 之后再 +10% = ×1.463）。"""
        mower_w = self.px_height(58.0) * self.mw / self.mh
        pool_h = self.px_height(macro(RENDER, 'POOL_CLEANER_H'), self.k)
        roof_h = self.px_height(macro(RENDER, 'ROOF_CLEANER_H'), self.kr)
        pool_body_w = pool_h * self.pw / self.ph * 242.0 / 300.0
        roof_w = roof_h * self.rw / self.rh
        self.assertAlmostEqual(mower_w, 64.09, delta=0.2)
        self.assertAlmostEqual(mower_w / pool_body_w, 2.22, delta=0.05)
        self.assertAlmostEqual(mower_w / roof_w, 1.52, delta=0.03)
        self.assertGreater(roof_w, pool_body_w, '屋顶车应比池车车体宽（×1.463 的观感）')
        self.assertAlmostEqual(roof_w / pool_body_w, 1.46, delta=0.03)

    def test_still_visible(self):
        """再小也得是屏幕上能看懂的一台车（屋顶车 31.6px、池车 49.9px 高）。"""
        self.assertGreater(self.px_height(macro(RENDER, 'ROOF_CLEANER_H'), self.kr), 15.0)
        self.assertGreater(self.px_height(macro(RENDER, 'POOL_CLEANER_H'), self.k), 15.0)

    def test_fits_inside_cell(self):
        """缩完必须小于一格（CELL_W 80 x CELL_H 100 世界单位），不会跨格。"""
        for name, w, h, sc in (('POOL_CLEANER_H', self.pw, self.ph, self.k),
                               ('ROOF_CLEANER_H', self.rw, self.rh, self.kr)):
            hh = self.px_height(macro(RENDER, name), sc)
            ww = hh * w / h
            self.assertLess(ww, 80.0 * WORLD_SCALE, '%s 比一格还宽' % name)
            self.assertLess(hh, 100.0 * WORLD_SCALE, '%s 比一格还高' % name)


if __name__ == '__main__':
    unittest.main(verbosity=2)
