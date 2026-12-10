#!/usr/bin/env python3
"""把豌豆大炮的专属炮弹 PeaCobCannonCob 烘焙进 proj_atlas.png。

背景
----
`battle_plants.c::fire_cannon_shell()` 以前把 `b->ptype` 写死成 8
（`CabbageCob`），所以豌豆大炮射出来的是卷心菜炮弹。原作
`Registry/Projectile/Config/CannonCob/PeaCobCannonCob.tres` 的
`projectileScene` 指向 `Asset/Config/Projectile/PeaCobCannon/
PeaCobCannonCob/PeaCobCannonCob.tscn`，贴图是同名 PNG：

    .godot/imported/PeaCobCannonCob.png-*.ctex

这张 PNG 的画布是 162x78（和 CobCannonCob / PotatoCobCannonCob /
PumpkinCannonCob 共用同一套画布：玉米炮的炮弹走满幅，其余几种只占中间
一块），alpha 包围盒是 (112,13)-(162,63)，即真正的大豌豆只有 50x50。
和 CocCannonCob 那种 162x78 的整根玉米不同，直接整幅贴进 64px 格子会
被裁掉一半，所以这里按包围盒裁切后再居中贴入。

目标格：第 7 行 (gy=6) 的空闲格 (gx=3)。前 3 格已被 v117 的
Jala / Garlic / Magnet 占用，gx=3..7 仍空着。

用法（仓库根目录）：
    python tools/bake_pea_cannon_cob.py
不传 --out 时写回 native/assets/game/proj_atlas.png；重复运行幂等
（先清空整格再贴）。
"""
import argparse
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
CELL = 64
COLS = 8

NAME = 'PeaCobCannonCob'
GX, GY = 3, 6


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=ATLAS)
    args = ap.parse_args()

    p = Pck(PCK)
    src = Image.open(ATLAS).convert('RGBA')
    if src.width != COLS * CELL:
        raise SystemExit('proj_atlas.png 宽度异常 %s' % (src.size,))
    need_h = (GY + 1) * CELL
    if src.height < need_h:
        big = Image.new('RGBA', (COLS * CELL, need_h), (0, 0, 0, 0))
        big.alpha_composite(src, (0, 0))
        src = big

    hit = [e for e in p.entries
           if ('/' + NAME + '.png-') in e['path'] and e['path'].endswith('.ctex')]
    if not hit:
        raise SystemExit('pck 内找不到 %s 的 ctex' % NAME)
    img, _ = decode_ctex(p.read(hit[0]))
    img = img.convert('RGBA')
    box = img.getbbox()
    if not box:
        raise SystemExit('%s 是一张全透明图' % NAME)
    sp = img.crop(box)
    w, h = sp.size
    print('%s: canvas=%s bbox=%s -> %dx%d' % (NAME, img.size, box, w, h))
    if w > CELL or h > CELL:
        raise SystemExit('裁切后 %dx%d 超出 %dpx 格子' % (w, h, CELL))

    x0, y0 = GX * CELL, GY * CELL
    # 幂等：清空整格后再贴
    src.paste((0, 0, 0, 0), (x0, y0, x0 + CELL, y0 + CELL))
    px, py = x0 + (CELL - w) // 2, y0 + (CELL - h) // 2
    src.alpha_composite(sp, (px, py))

    src.save(args.out)
    print('saved -> %s (%s)' % (args.out, src.size))
    print('=== TD_PROJECTILES 追加行 ===')
    print('\t{ "%s", %d, %d, %d, %d, %d, %d },' % (NAME, px, py, w, h, w, h))


if __name__ == '__main__':
    main()
