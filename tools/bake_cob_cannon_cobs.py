#!/usr/bin/env python3
"""把 6 门手动炮的专属炮弹图元烘进 proj_atlas.png（v164）。

背景
----
`battle_plants.c::fire_cannon_shell()` 长期把 `b->ptype` 写死成 8
（`CabbageCob`，52x49 的卷心菜炮弹），所以除豌豆大炮外，玉米炮 / 寒冰炮 /
末日炮 / 土豆炮 / 南瓜炮 / 花瓶炮全都在射同一颗卷心菜。

原作每门炮都有自己的 `Registry/Projectile/Config/CannonCob/<名字>.tres`，
`projectileScene` 指向各自的 `Asset/Config/Projectile/.../<名字>.tscn`，
贴图是同名 PNG（pck 内 `.godot/imported/<名字>.png-*.ctex`）：

    CobCannonCob        162x78   scale 1.0
    IceCobCannonCob     179x85   scale 1.0
    GarCobCannonCob      99x78   scale 1.0
    DoomCobCannonCob     84x78   scale 1.0
    PotatoCobCannonCob   80x59   scale 0.6  -> 48x35
    PumpkinCannonCob     93x59   scale 0.6  -> 56x35
    （PeaCobCannonCob    162x78   scale 1.5，已在 v163 烘进第 7 行 (3,6)）

这些图元都比 64px 格大，但 `TD_PROJECTILES` 的 ax/ay/aw/ah 本来就只是
**图集源矩形**，不要求对齐格。所以开第 8/9 行（y>=448）横排摆放，
彼此不重叠即可；`draw_projectiles()` 按 aw/ah 1:1 绘制（原作世界坐标即
图像素），不做二次缩放。

布局（x, y, w, h）
------------------
    CobCannonCob        (  0, 448, 162, 78)
    IceCobCannonCob     (162, 448, 179, 85)
    GarCobCannonCob     (341, 448,  99, 78)
    DoomCobCannonCob    (  0, 534,  84, 78)
    PotatoCobCannonCob  ( 84, 534,  48, 35)
    PumpkinCannonCob    (132, 534,  56, 35)

图集 512x448 -> 512x640。y>=448 整块每次先清空，重复运行幂等。

用法（仓库根目录）：
    python tools/bake_cob_cannon_cobs.py
    python tools/bake_cob_cannon_cobs.py --out /tmp/proj_atlas.png
"""
import argparse
import io
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

from pck_tool import Pck            # noqa: E402
from ctex_dump import decode_ctex   # noqa: E402
from PIL import Image              # noqa: E402

PCK = os.path.join(ROOT, 'resources', 'hybrid_game',
                   '植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
ATLAS = os.path.join(ROOT, 'native', 'assets', 'game', 'proj_atlas.png')
COLS = 8
CELL = 64
BASE_H = 448                        # 旧图集高度（7 行）
NEW_H = 640                         # 追加 3 行

# name, x, y, scale
ITEMS = [
    ('CobCannonCob',        0, 448, 1.0),
    ('IceCobCannonCob',   162, 448, 1.0),
    ('GarCobCannonCob',   341, 448, 1.0),
    ('DoomCobCannonCob',    0, 534, 1.0),
    ('PotatoCobCannonCob', 84, 534, 0.6),
    ('PumpkinCannonCob',  132, 534, 0.6),
]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=ATLAS)
    args = ap.parse_args()

    p = Pck(PCK)
    src = Image.open(ATLAS).convert('RGBA')
    if src.width != COLS * CELL:
        raise SystemExit('proj_atlas.png 宽度异常 %s' % (src.size,))
    big = Image.new('RGBA', (COLS * CELL, NEW_H), (0, 0, 0, 0))
    big.alpha_composite(src.crop((0, 0, src.width, min(src.height, BASE_H))), (0, 0))
    src = big

    print('=== TD_PROJECTILES 追加行 ===')
    for name, gx, gy, scale in ITEMS:
        hit = [e for e in p.entries
               if ('/' + name + '.png-') in e['path'] and e['path'].endswith('.ctex')]
        if not hit:
            raise SystemExit('pck 内找不到 %s 的 ctex' % name)
        img, _ = decode_ctex(p.read(hit[0]))
        img = img.convert('RGBA')
        # 裁掉画布留白再缩放：Potato / Pumpkin 的 162x78 画布里主体只有
        # 80x59 / 93x59 居中一块，直接缩放整幅会让图元带一大圈空白，
        # 绘制时主体就偏离弹体中心（draw_projectiles 按 aw/ah 居中贴）。
        box = img.getbbox()
        if not box:
            raise SystemExit('%s 是一张全透明图' % name)
        img = img.crop(box)
        if scale != 1.0:
            img = img.resize((max(1, round(img.width * scale)),
                              max(1, round(img.height * scale))), Image.LANCZOS)
        if gx + img.width > src.width or gy + img.height > src.height:
            raise SystemExit('%s 超出图集 %sx%s' % (name, src.width, src.height))
        src.paste((0, 0, 0, 0), (gx, gy, gx + img.width, gy + img.height))
        src.alpha_composite(img, (gx, gy))
        print('\t{ "%s", %d, %d, %d, %d, %d, %d },'
              % (name, gx, gy, img.width, img.height, img.width, img.height))

    src.save(args.out)
    print('saved -> %s (%s)' % (args.out, src.size))


if __name__ == '__main__':
    main()
