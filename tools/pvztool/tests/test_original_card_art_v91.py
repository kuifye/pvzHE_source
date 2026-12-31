#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v91 原版卡面 / 战场占位回退的静态契约回归。

复现 `Q:\\pvzHE_psv` 里 v89 的三个真实缺陷，全部只读、不依赖 Pillow：

1. 59 张原版卡面几乎全空（实测 alpha 覆盖率中位数 4.7%，
   59/59 张内容包围盒贴 y=0 且 y1<40）。
2. 53/59 株的 Packet .res 真实参数被提取脚本丢掉，生成脚本一律硬编码
   (21,23)/(0.5,0.5)。
3. 主表 ax/ay/aw/ah 被写进**卡片图集**坐标，战场动画回退时从
   plants_atlas.png 抠出错图。

运行：
    PYTHONPATH=tools python3 -m unittest pvztool.tests.test_original_card_art_v91 -q
"""
import json
import os
import re
import sys
import unittest
import warnings

# 这套测试只读若干小文本文件/一张 PNG，短生命周期句柄由 GC 回收；
# 静态契约检查不关心句柄关闭时机，避免淹没真正的失败输出。
warnings.filterwarnings('ignore', category=ResourceWarning)


def setUpModule():
    # unittest 会重设 warning filters，这里再压一次只读句柄的噪音
    warnings.filterwarnings('ignore', category=ResourceWarning)


ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

from pvztool.image.png_mini import read_png  # noqa: E402

ATLAS = os.path.join(ROOT, 'native/assets/game/pick/plant_cards_original.png')
INDEX = os.path.join(ROOT, 'native/src/scenes/plant_card_art.h')
PLANT_H = os.path.join(ROOT, 'native/src/orig/td_plant.h')
CATEGORIES_H = os.path.join(ROOT, 'native/src/orig/td_packet_categories.h')
PLANT_FULL = os.path.join(ROOT, 'work/plant_full.json')
SCENE_PICK = os.path.join(ROOT, 'native/src/scenes/scene_pick.c')
BATTLE_RENDER = os.path.join(ROOT, 'native/src/battle/battle_render.c')
CFG = os.path.join(ROOT, 'work/original_packet_cfg.json')
ORIGINALS = os.path.join(ROOT, 'work/original_plants.json')
RECTS = os.path.join(ROOT, 'work/original_card_rects.json')
GEN_CARD = os.path.join(ROOT, 'tools/gen_original_card_art.py')
GEN_TABLE = os.path.join(ROOT, 'tools/gen_original_plants.py')
EXTRACT = os.path.join(ROOT, 'tools/extract_original_packet_cfg.py')

BEGIN = '/* ==== v89 原版植物增量开始 ==== */'
END = '/* ==== v89 原版植物增量结束 ==== */'


def originals():
    return json.load(open(ORIGINALS, encoding='utf-8'))


def card_index():
    text = open(INDEX, encoding='utf-8').read()
    return [(n, int(x), int(y)) for n, x, y in
            re.findall(r'\{"(Plant\w+)",\s*(\d+),\s*(\d+)\}', text)]


def v89_block():
    text = open(PLANT_H, encoding='utf-8').read()
    return text[text.index(BEGIN):text.index(END)]


_ATLAS_CACHE = None


def atlas():
    global _ATLAS_CACHE
    if _ATLAS_CACHE is None:
        _ATLAS_CACHE = read_png(ATLAS)
    return _ATLAS_CACHE


def cell_stats(w, h, data, x, y, size=64, thresh=16):
    n, minx, miny, maxx, maxy = 0, size, size, -1, -1
    for row in range(size):
        base = ((y + row) * w + x) * 4
        for col in range(size):
            if data[base + col * 4 + 3] > thresh:
                n += 1
                minx, maxx = min(minx, col), max(maxx, col)
                miny, maxy = min(miny, row), max(maxy, row)
    bbox = (minx, miny, maxx + 1, maxy + 1) if n else (0, 0, 0, 0)
    return n * 100.0 / (size * size), bbox


class TestOriginalCardArtV91(unittest.TestCase):

    def test_01_all_59_cards_present_and_in_bounds(self):
        aw, ah, _ = atlas()
        idx = dict((n, (x, y)) for n, x, y in card_index())
        self.assertEqual(len(idx), 179, '175 张 + v91 补漏 4 张')
        for name in originals():
            self.assertIn(name, idx, '卡面索引缺 %s' % name)
            x, y = idx[name]
            self.assertTrue(0 <= x + 64 <= aw and 0 <= y + 64 <= ah,
                            '%s 卡面越界 (%d,%d)' % (name, x, y))

    def test_02_packet_params_are_real_for_every_plant(self):
        cfg = json.load(open(CFG, encoding='utf-8'))
        for name in originals():
            rec = cfg.get(name)
            self.assertTrue(rec and rec.get('packetAnimeOffset') and rec.get('packetAnimeScale'),
                            '%s 没有逆向出来的 Packet 参数' % name)
        offsets = {tuple(cfg[n]['packetAnimeOffset']) for n in originals()}
        scales = {round(cfg[n]['packetAnimeScale'][0], 3) for n in originals()}
        self.assertGreater(len(offsets), 4, 'offset 仍被硬编码成同一个值')
        self.assertGreater(len(scales), 2, 'scale 仍被硬编码成同一个值')

    def test_03_cards_are_visible_and_not_top_strips(self):
        aw, _h, data = atlas()
        idx = dict((n, (x, y)) for n, x, y in card_index())
        pcts = []
        for name in originals():
            x, y = idx[name]
            pct, box = cell_stats(aw, _h, data, x, y)
            pcts.append(pct)
            self.assertGreater(pct, 2.0, '%s 卡面几乎全空 (%.1f%%)' % (name, pct))
            # v89 的特征：内容只在最顶部一条
            self.assertFalse(box[1] == 0 and box[3] < 40,
                             '%s 仍是「顶部一条」错位卡面 bbox=%s' % (name, box))
        pcts.sort()
        self.assertGreater(pcts[len(pcts) // 2], 20.0,
                           '卡面覆盖率中位数仍偏低 (%.1f%%)' % pcts[len(pcts) // 2])

    def test_04_generator_uses_original_semantics(self):
        src = open(GEN_CARD, encoding='utf-8').read()
        self.assertIn('PREVIEW_W, PREVIEW_H = 44.0, 47.0', src)
        self.assertIn('getbbox()', src, '注册点未归一到角色内容中心')
        self.assertIn('pw % 4 == 0', src, 'Idle 页未按 4 帧精确切帧')
        self.assertIn('--rebuild', src)
        self.assertNotIn('anchor_x = ox * sx', src, 'offset 又被乘了一次 scale')
        self.assertNotIn('anchor_y = oy * sy', src, 'offset 又被乘了一次 scale')

    def test_05_extractor_no_longer_requires_clip(self):
        src = open(EXTRACT, encoding='utf-8').read()
        self.assertNotIn("if 'packetAnimeClip' in props", src)
        self.assertIn("'packetAnimeOffset' not in props and 'packetAnimeScale' not in props", src)
        self.assertIn('plant_char_alias', src, '别名株（Lmitater 等）没接别名表')

    def test_06_table_does_not_pollute_atlas_rect(self):
        src = open(GEN_TABLE, encoding='utf-8').read()
        self.assertIn('ax = ay = aw = ah = 0', src)
        self.assertNotIn('ax, ay, aw, ah = rect', src)
        block = v89_block()
        rows = re.findall(r'\{\s*"(Plant\w+)"([^}]*)\}', block)
        self.assertEqual(len(rows), 59)
        for name, rest in rows:
            vals = [v.strip() for v in rest.split(',')[11:15]]
            self.assertEqual(vals, ['0', '0', '0', '0'],
                             '%s 的 ax/ay/aw/ah 不是 0（会回退抠出错图）: %s' % (name, vals))

    def test_07_card_rects_are_card_atlas_only(self):
        rects = json.load(open(RECTS, encoding='utf-8'))
        idx = dict((n, (x, y)) for n, x, y in card_index())
        self.assertEqual(len(rects), 59)
        for name, r in rects.items():
            self.assertEqual(r[2:4], [64, 64])
            self.assertEqual(tuple(r[:2]), idx[name])

    def test_08_table_still_well_formed(self):
        text = open(PLANT_H, encoding='utf-8').read()
        m = re.search(r'TD_PLANTS\[\] = \{(.*?)\n\};', text, re.S)
        self.assertIsNotNone(m)
        rows = [l for l in m.group(1).split('\n') if l.strip().startswith('{')]
        for row in rows:
            self.assertIn(len(row.split(',')), (35, 36),
                          '列数不对: %s' % row[:60])
        self.assertIn('#define TD_PLANT_COUNT', text)

    def test_09_original_pool_all_have_card_art(self):
        """Original 卡池里在主表的植物，一张卡面都不能少。

        v89 漏了 4 株（豌豆射手 / 大喷菇 / 忧郁菇 / 裂荚射手），
        battle_render.c 的 draw_original_plant_card() 命中不到就留空。
        """
        cat = open(CATEGORIES_H, encoding='utf-8').read()
        pool = set(re.findall(r'^\s*\{"[^"]+",\s*"Original",\s*"(Plant\w+)"',
                              cat, re.M))
        main = set(re.findall(r'\{\s*"(Plant\w+)"\s*,',
                              open(PLANT_H, encoding='utf-8').read()))
        idx = {n for n, _x, _y in card_index()}
        self.assertEqual(len(pool), 71)
        missing = sorted((pool & main) - idx)
        self.assertEqual(missing, [], 'Original 卡池缺卡面: %s' % missing)
        self.assertEqual(len(idx & main & pool), 70)

    def test_10_cost_is_rendered_at_runtime_not_baked_into_atlas(self):
        """费用是 C 里 draw_text 画的字，不能烧进 64x64 卡面 PNG。"""
        pick = open(SCENE_PICK, encoding='utf-8').read()
        battle = open(BATTLE_RENDER, encoding='utf-8').read()
        gen = open(GEN_CARD, encoding='utf-8').read()
        # 选卡网格 + 已选槽位（v92 起灰色选择层还会再画一处，所以只断言 >=2）
        self.assertGreaterEqual(pick.count('snprintf(cost,sizeof(cost),"%d",p->cost)'), 2)
        self.assertIn('draw_text(x+3,y+45,1.2f', pick)
        self.assertIn('draw_text(x+3.0f,54.0f,1.2f', pick)
        # 战斗种子栏
        self.assertIn('sprintf(buf, "%d", sd->cost)', battle)
        self.assertIn('draw_card_cost(', battle)
        # 卡面本身不画任何文字
        for forbidden in ('draw_text', 'ImageDraw', 'ImageFont', 'truetype'):
            self.assertNotIn(forbidden, gen)
        # 卡面绘制区 y+6..y+43，费用文字 y+45 起，两者不重叠
        self.assertIn('y+6.0f,37.0f', pick)
        self.assertIn('y+45,1.2f', pick)

    def test_11_cost_values_match_reverse_engineered_res(self):
        block = v89_block()
        rows = re.findall(r'\{\s*"(Plant\w+)",\s*"([^"]*)",\s*(\d+),', block)
        src = json.load(open(PLANT_FULL, encoding='utf-8'))
        self.assertEqual(len(rows), 59)
        for name, _cn, cost in rows:
            expect = (src.get(name) or {}).get('cost')
            if expect is None:
                continue
            self.assertEqual(int(cost), int(expect),
                             '%s 费用与主表/逆向 .res 不一致' % name)
        # 0 阳光是原作设定（小喷菇 / 海蘑菇），不是漏填
        self.assertEqual({n for n, _c, v in rows if int(v) == 0},
                         {'PlantPuffShroom', 'PlantSeaShroom'})


if __name__ == '__main__':
    unittest.main()
