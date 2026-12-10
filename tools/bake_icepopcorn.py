#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V315：导出原作 IcePopcorn 弹种图元并烘进 proj_atlas.png。

来源（pck 0.30.0.Csharp，Godot .ctex）：
  .godot/imported/ProjectileIcePopcorn.png-*.ctex   35x38
  Asset/Config/Projectile/Popcorn/Sprite/IcePopcorn/ProjectileIcePopcorn.png

产物：
  native/assets/game/ProjectileIcePopcorn.png   35x38（留档，不单独进包）
  native/assets/game/proj_atlas.png 的 (312,576) 格

为什么需要它：TowerDefensePlantPopcornpult.cs::PrepareProjectileData 在本格
有冰焰南瓜壳（PlantPumpkinFireIce）时把 "Popcorn" 换成 "IcePopcorn"，
且 IcePopcorn.tres 的 hitCharacterEventList 是 AddBuff(IceSpeedDown)、
useRange(1.5,1.5)/hitPesontage=0.5 与普通爆米花相同。v314 移植版因为
弹种表里没这一项，只给弹体挂了 b->frozen、贴图仍是普通爆米花；v315 补成
真弹种，图元、自转、冰减速、范围伤全部走原作同款。

(312,576) 是图集底部空白区：V310 的 Chest 占 (256,576)-(306,621)，
V296 的 SunSpore 占 (208,576)-(253,619)，右侧 (312,576)-(347,614) 与
全部已登记弹种矩形都不相交，且像素全透明。脚本每次先清空目标矩形再贴，
重复运行幂等；不触碰任何已有弹种图元。

用法（仓库根目录，需带 Pillow 的 Python）：
    py -3 tools/bake_icepopcorn.py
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
ATLAS_X, ATLAS_Y = 312, 576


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
    """td_plant.h 里 TD_PROJECTILES 的全部已登记矩形（排除 IcePopcorn 自己）。"""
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
            if n != 'IcePopcorn' and int(w) > 0]


def main():
    pck = Pck(PCK)
    ice = extract(pck, 'ProjectileIcePopcorn', 'ProjectileIcePopcorn.png')
    pck.close()

    atlas = Image.open(ATLAS).convert('RGBA')
    X2, Y2 = ATLAS_X + ice.width, ATLAS_Y + ice.height
    if X2 > atlas.width or Y2 > atlas.height:
        raise SystemExit('proj_atlas.png 尺寸不足：%s' % (atlas.size,))
    for n, x, y, w, h in registered_rects():
        if ATLAS_X < x + w and X2 > x and ATLAS_Y < y + h and Y2 > y:
            raise SystemExit('目标格与已登记弹种 %s (%d,%d,%d,%d) 重叠' % (n, x, y, w, h))
    # 幂等：先清这一格再贴；该格在 V315 之前恒为全透明。
    atlas.paste((0, 0, 0, 0), (ATLAS_X, ATLAS_Y, X2, Y2))
    atlas.alpha_composite(ice, (ATLAS_X, ATLAS_Y))
    atlas.save(ATLAS)
    print('  IcePopcorn -> proj_atlas.png (%d,%d)，表尾追加：' % (ATLAS_X, ATLAS_Y))
    print('    { "IcePopcorn", %d, %d, %d, %d, %d, %d },' %
          (ATLAS_X, ATLAS_Y, ice.width, ice.height, ice.width, ice.height))


if __name__ == '__main__':
    main()
