#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""check_v146.py — 「植物头独立成部件」+ 密度补齐落地的静态回归（只读）。

覆盖：
  1. 密度：22 个「部分高清」目录已按要求升级，运行时放大倍率归 1.0（±3%）；
     仍被放大的行只剩没有高清候选的那批（记录上限，防止悄悄回退）。
  2. 植物头名单：zombie_head_data.h 的 ZOMBIE_PLANT_HEADS 与 td_packet 配方
     一致（51 条），旧启发式的漏项（Firenut/Icenut/CobCannon…）必须在表内。
  3. 合成侧：compose_plant_zombies 会写 __nohead / __planthead 两条层并记进
     manifest；_save_layer_strip() 输出条宽 = cell_w × 帧数。
  4. 落盘侧：bake_plant_head_layers 默认拒绝直接写正式资源，且按 body 的 cell
     几何缩放（帧宽整除）。
  5. 运行时：draw_zombie_layered 的层序是 身体 -> 植物头 -> … -> 护甲；
     植物头变体即使没有 ZVIS_* flag 也会走分层路径；zombie_sprite.h 暴露
     独立画头的 API。

用法：py -3.12 tools/check_v146.py
"""
from __future__ import annotations

import json
import os
import re
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from pvztool.paths import ROOT  # noqa: E402

import variant_map  # noqa: E402

Image.MAX_IMAGE_PIXELS = None
PASS = FAIL = 0

HDR = ROOT / 'native/src/animation/zombie_sprites_data.h'
HEAD_H = ROOT / 'native/src/animation/zombie_head_data.h'
SPRITE_C = ROOT / 'native/src/animation/zombie_sprite.c'
SPRITE_H = ROOT / 'native/src/animation/zombie_sprite.h'
WORLD_SCALE = 544.0 / 600.0


def ok(cond, msg):
    global PASS, FAIL
    if cond:
        PASS += 1
        print('  [ok] ' + msg)
    else:
        FAIL += 1
        print('  [!!] ' + msg)


def zspr_rows():
    txt = HDR.read_text(encoding='utf-8')
    rows = {}
    for m in re.finditer(
            r'\{\s*"(Zombie[^"]+)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),',
            txt):
        rows.setdefault(m.group(1), tuple(float(x) for x in m.groups()[1:]))
    return rows


def test_density():
    print('[1] 密度补齐')
    rows = zspr_rows()
    up = {n: r[2] * WORLD_SCALE / r[3] for n, r in rows.items() if r[3] > 0}
    for name, want in (('ZombieAxe', 0.999), ('ZombieDigger', 0.999),
                       ('ZombieFootballGargantuar', 0.999), ('ZombieNormal', 1.002)):
        ok(name in up and abs(up[name] - want) < 0.03,
           '%s 运行时应 1.0，实测 %.3f' % (name, up.get(name, -1)))
    bad = [n for n, s in up.items() if s > 1.05]
    ok(len(bad) <= 72, '仍被放大的行 %d 个（上限 72，v145 前是 89）' % len(bad))
    ok(all(up[n] < 2.4 or n.startswith(('ZombieBoss', 'ZombieImp'))
           for n in bad),
       '残留放大集中在 Boss/小鬼等无高清候选的家族')


def test_plant_list():
    print('[2] 植物头名单')
    txt = HEAD_H.read_text(encoding='utf-8')
    listed = set(re.findall(r'^\s*"([^"]+)",$',
                            txt.split('ZOMBIE_PLANT_HEADS')[1], re.M))
    recipes = variant_map.load_packet_json(
        ROOT / 'native/src/orig/td_packet.h.json') or {}
    want = {n for n, r in recipes.items()
            if r.get('kind') == 'plant' and r.get('base') != 'ZombieGargantuar'}
    ok(len(listed) == 51, '名单 %d 条' % len(listed))
    ok(want <= listed, '配方里的可拆植物头全部在表内（缺 %s）'
       % sorted(want - listed)[:5])
    for n in ('ZombieNormalFirenut', 'ZombieNormalIcenut', 'ZombieNormalCobCannon',
              'ZombieNormalJalapeno', 'ZombieFootballFumeShroom'):
        ok(n in listed, '旧启发式漏项已在表内: %s' % n)
    ok('ZombieGargantuarWallnutZ' not in listed,
       '巨人变体（头在身体图层里）不误标')


def test_compose():
    print('[3] 合成侧产出层')
    src = (ROOT / 'tools/compose_plant_zombies.py').read_text(encoding='utf-8')
    ok('__planthead' in src and '__nohead' in src, '会写 __nohead / __planthead')
    ok("'plant_head_strips'" in src and "'nohead_strips'" in src,
       'manifest 记 plant_head_strips / nohead_strips')
    ok('cell.paste(h' in src, '头层用与合成条相同的 (ox, oy) 落位')

    sys.path.insert(0, str(ROOT / 'tools'))
    import compose_plant_zombies as cp
    a = Image.new('RGBA', (40, 30), (0, 0, 0, 0))
    b = Image.new('RGBA', (40, 30), (255, 0, 0, 255))
    import tempfile
    with tempfile.TemporaryDirectory() as td:
        p = cp._save_layer_strip(td, 'V', 'Walk', '__planthead', [a, b], 40, 30)
        with Image.open(os.path.join(td, 'V_Walk__planthead.png')) as im:
            size = im.size
        ok(size == (80, 30),
           '_save_layer_strip 条宽 = cell_w×帧数（实测 %dx%d）' % size)
        ok(p == 'V/V_Walk__planthead.png', '返回相对路径用于 manifest')


def test_bake_guard():
    print('[4] 落盘侧')
    src = (ROOT / 'tools/bake_plant_head_layers.py').read_text(encoding='utf-8')
    ok('--write' in src and 'not a.write' in src, '默认拒绝直接覆盖正式资源')
    ok('resize_strip' in src, '沿用烘焙同一套 resize_strip（逐帧缩放）')
    ok("a.assets / variant" in src, '用现有 body 条的 cell 当几何基准')


def test_runtime():
    print('[5] 运行时层序')
    c = SPRITE_C.read_text(encoding='utf-8')
    h = SPRITE_H.read_text(encoding='utf-8')
    ok('zombie_head_is_plant' in c.split('draw_zombie_layered')[0],
       'has_layers 认得植物头变体')
    seg = c.split('int draw_zombie_layered')[1].split('int draw_zombie_sprite')[0]
    i_nohead = seg.find('"nohead"')
    i_plant = seg.find('"planthead"')
    i_armor = seg.find('zs_armor_path')
    ok(0 <= i_nohead < i_plant < i_armor,
       '层序：nohead(%d) < planthead(%d) < armor(%d)' % (i_nohead, i_plant, i_armor))
    ok('(visual || plant)' in c, '没有 ZVIS_* flag 的植物头变体也走分层')
    ok('int draw_zombie_plant_head(' in h and 'int draw_zombie_plant_head(' in c,
       '独立画头 API 已在 .h/.c 中')
    ok('ZVIS_WATER' in seg and seg.find('ZVIS_WATER') > i_plant,
       '泳圈层仍排在植物头之后')


def main():
    for fn in (test_density, test_plant_list, test_compose,
               test_bake_guard, test_runtime):
        fn()
    print()
    print('PASS %d  FAIL %d' % (PASS, FAIL))
    return 0 if FAIL == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
