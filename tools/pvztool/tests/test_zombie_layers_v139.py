# -*- coding: utf-8 -*-
"""v139 四条组件规则的源码 / 资源契约回归。

1) 泳圈僵尸：外侧右手 27/28/30 必须以 arm_front 层画在 water 之后；
2) 摇旗 + 铁门：不再产 / 不再补拿铁门的左手；
3) 旗帜：ZombieFlagpole overlay 必须先于 body 绘制；
4) 铁桶破损：正式 stage 资源存在且逐像素有差异，总览补齐该列。

权威层次见 docs/僵尸组件渲染层次.md（由 export_zombie_layer_order.py 生成）。
"""
import json
import os
import re
import sys
import unittest

from PIL import Image, ImageChops

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
ASSETS = os.path.join(ROOT, 'native/assets/game/zombies/ZombieNormal')
CLIPS = {'Walk1': 47, 'Walk2': 47, 'Eat': 40, 'Death1': 39, 'Death2': 33}
FW = 140


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8') as f:
        return f.read()


class TestWaterHandContract(unittest.TestCase):
    def test_arm_front_layer_group(self):
        py = read('tools/bake_zombie_layers.py')
        self.assertIn("'arm_front':", py)
        for n in ('Zombie_outerarm_hand', 'Zombie_outerarm_upper',
                  'Zombie_outerarm_lower'):
            self.assertIn("'%s'" % n, py)
        self.assertIn("strips['arm_front']", py)

    def test_runtime_draws_arm_front_after_water(self):
        c = read('native/src/animation/zombie_sprite.c')
        i = c.find('if (visual & ZVIS_WATER) {')
        self.assertGreaterEqual(i, 0, 'draw_zombie_layered 缺少 arm_front 分支')
        seg = c[i:i + 1600]
        self.assertIn('"arm_front"', seg)
        self.assertIn('chosen', seg, '必须与原子层页用同一 resident 帧')
        self.assertIn('if (ft && fc > 0)', seg,
                      '可选层缺失时必须自然跳过，不能让整只僵尸消失')

    def test_package_whitelist_pages_arm_front(self):
        py = read('native/package_data.py')
        catalog = read('native/src/animation/zombie_sprites_data.h')
        frames = {n: int(c) for n, c in re.findall(
            r'\{\s*"(zombies/[^\"]+\.png)",\s*(\d+),', catalog)}
        m = re.search(r"base = re\.sub\(\s*((?:r'[^']*'\s*)+),\s*''", py, re.S)
        self.assertIsNotNone(m, 'package_data.py base 正则结构变了')
        pattern = ''.join(re.findall(r"r'([^']*)'", m.group(1)))
        pat = re.compile(pattern)
        for clip, n in CLIPS.items():
            rel = 'zombies/ZombieNormal/ZombieNormal_%s__arm_front.png' % clip
            base = pat.sub('', rel)
            self.assertIn(base, frames, (rel, base))
            self.assertEqual(frames[base], n)


class TestFlagContracts(unittest.TestCase):
    def test_flag_overlay_is_background(self):
        ae = read('tools/pvztool/animation/anime_extract.py')
        # 主条带 + __noarm 破损旗，两处都要「先旗帜后身体」。
        self.assertEqual(ae.count('merged = oimg.copy()'), 2)
        self.assertEqual(ae.count('merged.alpha_composite'), 2)
        self.assertNotIn('img.alpha_composite(oimg)', ae)
        self.assertNotIn('vimg.alpha_composite(oimg)', ae)

    def test_flag_composite_front_layers(self):
        # v139 的「组合时不补前景手」已在 v140 被替换成完整组合规则：
        # 摇旗铁门仍补右手 26，只是关掉左臂 5/25。
        ae = read('tools/pvztool/animation/anime_extract.py')
        self.assertIn('FRONT_LAYER_RULES', ae)
        self.assertIn("'ZombieFlagScreendoor': ('Zombie_outerarm_screendoor',)", ae)
        self.assertIn("'ZombieNormalScreendoor': ('Zombie_innerarm_screendoor_hand',", ae)
        p = read('tools/preview_zombie_layers.py')
        self.assertIn("kw['flag'] = True", p)
        self.assertIn("layer['front_right'] if flag else layer['front']", p)
        self.assertNotIn('if not flag:', p)

    def test_flag_preview_order(self):
        p = read('tools/preview_zombie_layers.py')
        self.assertIn('body_flag = over(pole,', p)
        self.assertIn('body_flag_gross = over(pole,', p)


class TestBucketStages(unittest.TestCase):
    def test_stage_assets_exist_and_differ(self):
        base = Image.open(
            os.path.join(ASSETS, 'ZombieNormal_Walk1__armor_bucket.png')
        ).convert('RGBA').crop((2 * FW, 0, 3 * FW, 125))
        for s in ('stage0', 'stage1', 'stage2'):
            p = os.path.join(ASSETS,
                             'ZombieNormal_Walk1__armor_bucket_%s.png' % s)
            self.assertTrue(os.path.isfile(p), p)
            im = Image.open(p).convert('RGBA').crop((2 * FW, 0, 3 * FW, 125))
            # 转 RGB 再取 bbox：RGBA 差异图的 alpha 恒为 0 时
            # getbbox() 会误判成「无差异」。
            diff = ImageChops.difference(base, im).convert('RGB')
            box = diff.getbbox()
            self.assertIsNotNone(box, s)

    def test_visual_stage_applies_to_bucket(self):
        h = read('native/src/animation/zombie_armor_visual.h')
        self.assertIn('0.333f', h)
        self.assertIn('0.666f', h)
        c = read('native/src/animation/zombie_sprite.c')
        self.assertIn('!strcmp(ZSPR[type].armor, "bucket")', c)


class TestPreviewAndAuthoritativeTable(unittest.TestCase):
    def test_preview_has_bucket_broken_columns(self):
        p = read('tools/preview_zombie_layers.py')
        self.assertIn("'铁桶 破损'", p)
        self.assertIn("'摇旗 铁桶破损'", p)
        self.assertIn('__armor_%s_stage2', p)

    def test_authoritative_table_records_v139(self):
        with open(os.path.join(ROOT, 'docs/僵尸组件渲染层次.json'),
                  encoding='utf-8') as f:
            d = json.load(f)
        order = '\n'.join(d['compose_order'])
        self.assertIn('arm_front', order)
        self.assertIn('ZombieFlagpole', order)
        self.assertIn('arm_outer_front', d['component_groups'])
        md = read('docs/僵尸组件渲染层次.md')
        for key in ('6.1 泳圈僵尸', '6.2 摇旗 + 铁门',
                    '6.3 旗帜层次', '6.4 铁桶破损表现'):
            self.assertIn(key, md, key)


if __name__ == '__main__':
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    unittest.main(verbosity=2)
