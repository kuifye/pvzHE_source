#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V384：把原作 PeaBomb / CaskPea 的独立弹种图元烘进 proj_atlas.png。

此前 td_plant.h 里 PeaBomb / CaskPea 误记为「没有独立 sprite，兜底到 Pea」，
运行时画出来就是普通豌豆，海盗三线射手的两种爆弹在观感上完全分不出来。
pck 0.30.0.Csharp 实际存在：
  Registry/Projectile/Config/Pea/PeaBomb.tres
    -> Asset/Config/Projectile/Pea/Sprite/PeaBomb/ProjectilePeaBomb.tscn
    -> ProjectilePeaBomb.png（30x38，scale 1.0）
  Registry/Projectile/Config/CaskPea/CaskPea.tres
    -> Asset/Config/Projectile/Cask/Sprite/CaskPea/ProjectileCaskPea.tscn
    -> ProjectileCaskPea.png（39x51，Sprite2D scale 0.75 -> 显示 29x38）

产物：
  native/assets/game/ProjectilePeaBomb.png   30x38（留档）
  native/assets/game/ProjectileCaskPea.png   39x51（留档）
  native/assets/game/proj_atlas.png (352,576) PeaBomb 30x38 / (384,576) CaskPea 39x51

用法（仓库根目录，需带 Pillow 的 Python）：
    python3 tools/bake_pirate_projectiles.py
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

from pck_tool import Pck            # noqa: E402
from ctex_dump import decode_ctex   # noqa: E402
from PIL import Image              # noqa: E402

PCK = os.path.join(ROOT, 'resources', 'hybrid_game',
                   '植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
ASSETS = os.path.join(ROOT, 'native', 'assets', 'game')
ATLAS = os.path.join(ASSETS, 'proj_atlas.png')
PLANT_H = os.path.join(ROOT, 'native', 'src', 'orig', 'td_plant.h')

# (pck 图名, 落盘名, 图集 x, y)
ITEMS = [
    ('ProjectilePeaBomb', 'ProjectilePeaBomb.png', 352, 576),
    ('ProjectileCaskPea', 'ProjectileCaskPea.png', 384, 576),
]


def extract(pck, name, out_name):
    hit = [e for e in pck.entries
           if ('/' + name + '.png-') in e['path'] and e['path'].endswith('.ctex')]
    if not hit:
        raise SystemExit('pck 内找不到 %s 的 ctex' % name)
    img = decode_ctex(pck.read(hit[0]))[0].convert('RGBA')
    out = os.path.join(ASSETS, out_name)
    img.save(out)
    print('  %-22s %dx%d -> %s' % (name, img.width, img.height, out_name))
    return img


def registered_rects():
    src = open(PLANT_H, encoding='utf-8', errors='ignore').read()
    src = re.sub(r'/\*.*?\*/', '', src, flags=re.S)
    src = re.sub(r'(?m)^\s*//.*$', '', src)
    m = re.search(r'TD_PROJECTILES\s*\[\]\s*=\s*\{', src)
    if not m:
        raise SystemExit('td_plant.h 里找不到 TD_PROJECTILES')
    i = src.index('{', m.start())
    depth = 0
    for j in range(i, len(src)):
        if src[j] == '{':
            depth += 1
        elif src[j] == '}':
            depth -= 1
            if depth == 0:
                body = src[i + 1:j]
                break
    rows = re.findall(
        r'\{\s*"([^"]*)"\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}',
        body)
    return [(n, int(x), int(y), int(w), int(h))
            for n, x, y, w, h, _ow, _oh in rows
            if n not in ('PeaBomb', 'CaskPea') and int(w) > 0]


def main():
    pck = Pck(PCK)
    imgs = [extract(pck, name, out) for name, out, _x, _y in ITEMS]
    pck.close()

    atlas = Image.open(ATLAS).convert('RGBA')
    rects = registered_rects()
    for img, (name, out, ax, ay) in zip(imgs, ITEMS):
        x2, y2 = ax + img.width, ay + img.height
        if x2 > atlas.width or y2 > atlas.height:
            raise SystemExit('%s 超出 proj_atlas.png (%s)' % (out, atlas.size))
        for n, x, y, w, h in rects:
            if ax < x + w and x2 > x and ay < y + h and y2 > y:
                raise SystemExit('%s 目标格与 %s (%d,%d,%d,%d) 重叠' % (name, n, x, y, w, h))
        # 幂等：清空目标格再贴；V384 之前这里恒透明。
        atlas.paste((0, 0, 0, 0), (ax, ay, x2, y2))
        atlas.alpha_composite(img, (ax, ay))
    atlas.save(ATLAS)
    for img, (name, out, ax, ay) in zip(imgs, ITEMS):
        print('  %-8s -> proj_atlas.png (%d,%d) %dx%d' % (name, ax, ay, img.width, img.height))


if __name__ == '__main__':
    main()
