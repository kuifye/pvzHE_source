#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""test_zombie_layers_v137.py — v137 僵尸分层渲染的源码 / 资源契约回归。

只做只读检查，不烘焙、不编译、不写盘。覆盖三件事：
  A 分层素材：普通僵尸的 5 个 clip × 5 层条带 + 4 个头碎片齐全，
    且 cell 宽严格等于 140 × 帧数（否则运行时按 frame*(tex_w/frames)
    取样会逐帧累积偏移）。
  B C 侧契约：默认 flags=0 必须落回整帧路径；绿脸不再叠画第二个头；
    掉头碎片按抛出瞬间的版本快照选图。
  C 打包契约：分层后缀必须能被 package_data.py 认出来切成 4 帧一页，
    否则运行时找 <stem>__nohead__partNNN.png 永远 miss。
"""
import os
import re
import sys
import unittest

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
ASSETS = os.path.join(ROOT, 'native/assets/game/zombies/ZombieNormal')
HEADS = os.path.join(ROOT, 'assets-src/zombie_heads')


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8') as f:
        return f.read()


def png_size(path):
    with open(path, 'rb') as f:
        d = f.read(33)
    if d[:8] != b'\x89PNG\r\n\x1a\n':
        raise AssertionError('not a PNG: %s' % path)
    return int.from_bytes(d[16:20], 'big'), int.from_bytes(d[20:24], 'big')


CLIPS = {'Walk1': 47, 'Walk2': 47, 'Eat': 40, 'Death1': 39, 'Death2': 33}
LAYERS = ('nohead', 'head', 'head_grossout', 'mustache', 'water')
CELL_W, CELL_H = 140, 125


class TestLayerAssets(unittest.TestCase):
    def test_every_clip_has_every_layer(self):
        missing = []
        for clip, frames in CLIPS.items():
            for layer in LAYERS:
                name = 'ZombieNormal_%s__%s.png' % (clip, layer)
                path = os.path.join(ASSETS, name)
                if not os.path.isfile(path):
                    missing.append(name)
                    continue
                w, h = png_size(path)
                self.assertEqual(h, CELL_H, (name, 'cell height', h))
                self.assertEqual(w, CELL_W * frames,
                                 (name, 'width must be cell_w * frames', w))
        self.assertEqual(missing, [], '缺少分层条带: %s' % missing)

    def test_head_piece_variants(self):
        for suffix in ('', '_grossout', '_mustache', '_grossout_mustache'):
            name = 'ZombieNormal__head%s.png' % suffix
            self.assertTrue(os.path.isfile(os.path.join(HEADS, name)), name)
            self.assertEqual(png_size(os.path.join(HEADS, name)), (34, 34), name)
            # ZSPR.part 有数据的 folder 读 zombies/<Folder>/ 这条路径
            self.assertTrue(os.path.isfile(os.path.join(ASSETS, name)), name)

    def test_official_head_piece_unchanged(self):
        """重生成的普通碎片必须与已上线资源完全一致（同一 bbox / 尺寸）。"""
        from PIL import Image, ImageChops
        a = Image.open(os.path.join(ASSETS, 'ZombieNormal__head.png')).convert('RGBA')
        b = Image.open(os.path.join(HEADS, 'ZombieNormal__head.png')).convert('RGBA')
        self.assertIsNone(ImageChops.difference(a, b).getbbox())


class TestSourceContract(unittest.TestCase):
    def test_default_path_is_legacy(self):
        c = read('native/src/animation/zombie_sprite.c')
        self.assertIn('static int draw_zombie_legacy(', c)
        self.assertIn('int draw_zombie_sprite(', c)
        # 只有显式置位 + 该 folder 有分层素材时才走层绘制
        self.assertIn('visual && zombie_sprite_has_layers(type)', c)
        self.assertIn('return draw_zombie_legacy(', c)

    def test_layer_pages_are_atomic(self):
        """层页必须一起预热、找共同 resident 帧，否则部件会逐个冒出来。"""
        c = read('native/src/animation/zombie_sprite.c')
        self.assertIn('png_sprite_page_cached(pg[i].path', c)
        self.assertIn('if (chosen < 0) return 0;', c)

    def test_grossout_no_longer_draws_second_head(self):
        r = read('native/src/battle/battle_render.c')
        self.assertNotIn('draw_sprite_center(gross', r)
        self.assertIn('ZVIS_GROSSOUT', r)
        self.assertIn('zombie_sprite_set_visual(0)', r)

    def test_part_visual_is_snapshotted(self):
        h = read('native/src/battle/battle_internal.h')
        self.assertIn('prt_visual[2]', h)
        z = read('native/src/battle/battle_zombies.c')
        self.assertIn('z->prt_visual[which] =', z)
        r = read('native/src/battle/battle_render.c')
        self.assertIn('draw_zombie_part_ex(', r)
        self.assertIn('z->prt_visual[k]', r)

    def test_gallery_can_preview_variants(self):
        g = read('native/src/scenes/scene_gallery.c')
        for bit in ('ZVIS_GROSSOUT', 'ZVIS_MUSTACHE', 'ZVIS_WATER'):
            self.assertIn(bit, g)
        self.assertIn('zombie_sprite_set_visual(visual_flags[visual_mode])', g)


class TestPackagingContract(unittest.TestCase):
    def test_layer_suffixes_are_paged(self):
        py = read('native/package_data.py')
        catalog = read('native/src/animation/zombie_sprites_data.h')
        frames = {n: int(c) for n, c in re.findall(
            r'\{\s*"(zombies/[^\"]+\.png)",\s*(\d+),', catalog)}
        # 直接把 package_data.py 里那条（多行拼接的）正则取出来编译，
        # 用它验证每个分层文件名都能映射回 catalog 中的 body clip。
        m = re.search(r"base = re\.sub\(\s*((?:r'[^']*'\s*)+),\s*''", py, re.S)
        self.assertIsNotNone(m, 'package_data.py base 正则结构变了')
        pattern = ''.join(re.findall(r"r'([^']*)'", m.group(1)))
        self.assertIn('nohead', pattern)
        self.assertIn('mustache', pattern)
        self.assertIn('water', pattern)
        pat = re.compile(pattern)
        for clip, n in CLIPS.items():
            for layer in LAYERS:
                rel = 'zombies/ZombieNormal/ZombieNormal_%s__%s.png' % (clip, layer)
                base = pat.sub('', rel)
                self.assertIn(base, frames, (rel, base))
                self.assertEqual(frames[base], n)

    def test_head_pieces_are_not_paged(self):
        """碎片是单帧图，去掉后缀后不该落到任何 clip 条目上。"""
        catalog = read('native/src/animation/zombie_sprites_data.h')
        frames = {n for n in re.findall(r'\{\s*"(zombies/[^\"]+\.png)",', catalog)}
        self.assertNotIn('zombies/ZombieNormal/ZombieNormal.png', frames)


if __name__ == '__main__':
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    unittest.main(verbosity=2)
