#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v97 侧栏槽位对齐 + 模仿者灰层去饱和（纯度归零，亮度不变）回归。

背景：v92 的灰层是「整屏压暗 + 每张卡盖半透明灰」，两处都不对——
用户要的是把待模仿的植物卡的**纯度**拉到最低，界面其余部分（背景、
木框面板、右侧栏、顶部卡槽条）保持原色；底部三个按钮也不该出现。

侧栏那半是另一件事：右侧栏贴图 PacketBankCardSort 本身画了 6 个凹槽，
v92 按 125+k*69 硬排文字、模仿者又写死 y=449，逐格累积误差，最下面
一格比凹槽中心低了 11px、还偏右 6px。
"""
import os
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8') as f:
        return f.read()


def body_of(src, head, tail):
    start = src.index(head)
    return src[start:src.index(tail, start)]


class PickSlotsV97(unittest.TestCase):
    """A 侧栏 6 个凹槽的对齐。"""

    def test_six_slot_centers_declared(self):
        src = read('native/src/scenes/scene_pick.c')
        line = body_of(src, 'static const float SORT_SLOT_CY[6]', ';')
        nums = [float(x.strip().rstrip('f'))
                for x in line.split('{')[1].split('}')[0].split(',')]
        self.assertEqual(len(nums), 6)
        self.assertEqual(nums, sorted(nums))
        # 相邻间距应当接近（贴图是等距凹槽，实测 66~70）
        gaps = [b - a for a, b in zip(nums, nums[1:])]
        self.assertTrue(all(60 <= g <= 75 for g in gaps), gaps)

    def test_labels_use_slot_center(self):
        """标签不能再写 125+k*69，必须挂在凹槽中心上。"""
        src = read('native/src/scenes/scene_pick.c')
        self.assertNotIn('draw_text_center(584,125+k*69', src)
        self.assertIn('SORT_SLOT_CY[k]-8.5f+slide', src)

    def test_imitater_face_center_matches_last_slot(self):
        """卡面（不是卡框）中心压在最后一个凹槽中心上。

        用户量的是卡面：v92 卡面 y=455、高 37 → 中心 473.5，比凹槽中心
        462.1 低了 11.4px，正是他报的「下移 11 像素」。
        """
        src = read('native/src/scenes/scene_pick.c')
        self.assertIn('by=cy-18.5f-6.0f', src)          # 卡面中心 = cy
        self.assertIn('bx=SORT_SLOT_CX-CW*0.5f', src)   # 卡框水平居中于凹槽
        # 卡面 37 宽在 41 宽卡框里内缩 2，水平也算居中
        self.assertIn('bx+2.0f,by+6.0f+slide,37.0f', src)

    def test_no_hardcoded_imitater_position(self):
        src = read('native/src/scenes/scene_pick.c')
        for stale in ('569.5f,449.0f', '571.5f,455.0f', '572.5f,494.0f'):
            self.assertNotIn(stale, src)


class GrayLayerV97(unittest.TestCase):
    """B 灰层：只手植物卡去饱和。"""

    def test_gray_assets_exist(self):
        import struct
        for name in ('PacketNormal.png', 'plant_cards_original.png'):
            path = os.path.join(ROOT, 'native/assets/game/pick_gray', name)
            self.assertTrue(os.path.exists(path), path)
            orig = os.path.join(ROOT, 'native/assets/game/pick', name)
            self.assertEqual(dim(path), dim(orig), name)

    def test_runtime_filter_is_hsl_not_bt601(self):
        """v135：正确性判据改为运行时滤镜本身。

        磁盘上的 pick_gray/ 是历史产物，和当前 pick/ 卡面早已不同步
        （抽样能测出 163 vs 154），这正是弃用「预烘焙副本」的原因：
        源图一更新，灰图就悄悄过期。现在源图只有一份，滤数学也只有一份。
        """
        c = read('native/src/rendering/sprite_desaturate.c')
        self.assertIn('(hi + lo) >> 1', c)          # HSL 的 L=(max+min)/2
        self.assertIn('p[3] alpha', c)              # alpha 原样
        for coef in ('299', '587', '114'):          # 不得退回 BT.601 亮度加权
            self.assertNotIn(coef, c)
        render = read('native/src/rendering/render.c')
        pick = read('native/src/scenes/scene_pick.c')
        self.assertIn('sprite_desaturate_texture(*tex', render)
        self.assertIn('sprite_desaturate_texture(gray_card', pick)

    def test_render_has_gray_card_api(self):
        h = read('native/src/rendering/render.h')
        self.assertIn('int draw_original_plant_card_gray(', h)
        self.assertIn('int draw_original_plant_card_rect_gray(', h)
        c = read('native/src/rendering/render.c')
        # v135：灰图集由原图集 + 运行时滤镜生成，不再读 pick_gray/
        self.assertNotIn('app0:assets/game/pick_gray/', c)
        self.assertIn('sprite_desaturate_texture(*tex', c)

    def test_gray_card_texture_loaded(self):
        src = read('native/src/scenes/scene_pick.c')
        self.assertNotIn('app0:assets/game/pick_gray/', src)
        self.assertIn('sprite_desaturate_texture(gray_card', src)
        self.assertIn('static vita2d_texture *gray_card;', src)

    def test_top_slot_imitater_uses_gray_assets(self):
        """顶部卡槽里的模仿卡也用去饱和贴图，不再压一层半透明矩形。"""
        src = read('native/src/scenes/scene_pick.c')
        # v99 给这个分支加了「正在飞过来的卡先留空」的短路条件，这里按新签名取体
        body = body_of(src, 'if(i<app.picked_count && !fly_covers(app.picked[i])) {',
                       '    }\n    /* 灰层里不出现')
        self.assertIn('PICK_IS_IMITATER(raw)', body)
        self.assertIn('texture(gray_card,x,14,slot_w,50)', body)
        self.assertIn('draw_card_art_gray(p,x+1.5f,19.0f,35.0f)', body)

    def test_packaging_drops_baked_gray_dir(self):
        """v135：灰卡运行时生成，预烘焙目录不再进包。"""
        py = read('native/package_data.py')
        self.assertNotIn("'PVZH/assets/game/pick_gray'", py)
        cmake = read('native/CMakeLists.txt')
        self.assertNotIn('FILE assets/game/pick_gray/', cmake)


def dim(path):
    from pvztool.image.png_mini import read_png
    w, h, _ = read_png(path)
    return (w, h)


class BakeToolV93(unittest.TestCase):
    """C 烘焙脚本本身的去饱和实现。"""

    def test_desaturate_math(self):
        sys.path.insert(0, os.path.join(ROOT, 'tools'))
        import bake_pick_gray as bake

        class Fake(object):
            def __init__(self, px):
                self.width = len(px)
                self.height = 1
                self.data = bytearray()
                for p in px:
                    self.data.extend(p)

        # 纯色：L=(max+min)/2
        im = Fake([(255, 0, 0, 255), (0, 255, 0, 255), (10, 10, 10, 255),
                   (200, 100, 50, 128)])
        out = bake.desaturate(im)
        self.assertEqual(tuple(out[0:3]), (127, 127, 127))   # 红 (255+0)/2
        self.assertEqual(tuple(out[4:7]), (127, 127, 127))   # 绿
        self.assertEqual(tuple(out[8:11]), (10, 10, 10))     # 本来就是灰
        self.assertEqual(tuple(out[12:15]), (125, 125, 125))  # (200+50)/2
        self.assertEqual(out[15], 128)                       # alpha 原样


if __name__ == '__main__':
    unittest.main(verbosity=2)
