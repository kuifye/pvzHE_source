#!/usr/bin/env python3
"""把原作有独立 PNG、却被移植版借用别弹种图元的 10 种弹药烘焙进 proj_atlas.png。

背景
----
tools/gen_assets_v11.py 只按 work/plant_full.json 的 projectileName 收集弹种，
而玉米/卷心菜/大蒜/磁力系植物的弹种写在 FireComponent 子资源里，于是
v24 手工补进 TD_PROJECTILES 的那几行统统抄了别人的图元坐标：

    Kernal          -> Cabbage  (401,18,30,27)   v115 已修
    JalaCabbage     -> Cabbage                   （原作是红色辣椒卷心菜）
    GarlicP         -> Pea      (20,20,24,24)   （原作是大蒜瓣）
    MagnetDisable   -> Nut      (261,134,54,52) （原作是磁铁图标）

另有一批 FireComponent 弹种被生成脚本的 COMP_ALIAS 直接合并进 Kernal：
    FriedKernel / Popcorn / PopcornX / PumpkinKernal
其中 FriedKernel、Popcorn、PumpkinKernal 在 pck 里都有独立静态 PNG，
PopcornX 没有，仍借 Kernal。

v117：还有三种「同一株植物另一套 FireComponent 的候选弹」被
COMP_ALIAS 归并掉（Jala->JalaCabbage / Garlic->GarlicP /
Magnet->MagnetDisable）。它们在 pck 里同样各有独立 .tres / .tscn / PNG：
    Jala    Registry/Projectile/Config/Jala/Jala.tres      （红辣椒 29x50）
    Garlic  Registry/Projectile/Config/Garlic/Garlic.tres  （大蒜瓣 26x26）
    Magnet  Registry/Projectile/Config/Magnet/Magnet.tres  （红磁铁 49x48）
原版 fireCheckList 里靠 FireComponentProjectileWeight 按权重抽签，
移植版 v117 起在 gameplay/plant_behavior.c 的 PB_SHOT_MIX 还原，
所以这三种弹丸现在真的会被发射出来，贴图也必须独立。
注：Jala.tres 的 projectileScene 默认指向 JalaCabbage 场景，
但 pck 里另有 ProjectileJala.tscn + ProjectileJala.png 为 Jala 弹准备的
专属贴图；这里采用后者，让 10% 的那发在画面上能分辨出来。

原作 registry 里它们本来就是各自独立的 .tres / .tscn，例如
    Registry/Projectile/Config/Kernal/FriedKernel.tres -> ProjectileFriedKernel.tscn
    Registry/Projectile/Config/Cabbage/JalaCabbage.tres -> ProjectileJalaCabbage.tscn

本脚本从 pck 解码这 10 张 PNG，居中 1:1 贴进 proj_atlas.png：
  · 原图集 512x320（5 行）；高度不足时按需扩行（v116 到 512x384，
    v117 到 512x448），渲染层 draw_part_rotated 用绝对像素 UV，
    不依赖固定高度。
  · Kernal 仍占第 5 行第 6 列 (gx=5,gy=4)；玉米系 6 张放第 6 行；
    v117 的三种候选弹放第 7 行 (gy=6)。
  · 每次先清空这 10 个格子再贴，重复运行幂等。

用法（仓库根目录）：
    python tools/bake_projectile_art.py --out <输出路径>
不传 --out 时写回 native/assets/game/proj_atlas.png。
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

# (弹种名, pck 贴图名, 目标格 gx, gy)
TARGETS = [
    ('Kernal',         'ProjectileKernal',         5, 4),
    ('JalaCabbage',    'ProjectileJalaCabbage',    0, 5),
    ('GarlicP',        'ProjectileGarlicP',        1, 5),
    ('MagnetDisable',  'ProjectileMagnetDisable',  2, 5),
    ('FriedKernel',    'ProjectileFriedKernel',    3, 5),
    ('Popcorn',        'ProjectilePopcorn',        4, 5),
    ('PumpkinKernal',  'ProjectilePumpkinKernal',  5, 5),
    # v117：原版按权重抽签的三种候选弹，独立贴图放第 7 行
    ('Jala',           'ProjectileJala',           0, 6),
    ('Garlic',         'ProjectileGarlic',         1, 6),
    ('Magnet',         'ProjectileMagnet',         2, 6),
]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=ATLAS)
    args = ap.parse_args()

    p = Pck(PCK)
    src = Image.open(ATLAS).convert('RGBA')
    need_h = (max(gy for _, _, _, gy in TARGETS) + 1) * CELL
    if src.width != COLS * CELL:
        raise SystemExit('proj_atlas.png 宽度异常 %s' % (src.size,))
    if src.height < need_h:
        big = Image.new('RGBA', (COLS * CELL, need_h), (0, 0, 0, 0))
        big.alpha_composite(src, (0, 0))
        src = big
    print('proj_atlas.png: %s -> %s' % (Image.open(ATLAS).size, src.size))

    out = []
    for name, png, gx, gy in TARGETS:
        hit = [e for e in p.entries
               if ('/' + png + '.png-') in e['path'] and e['path'].endswith('.ctex')]
        if not hit:
            raise SystemExit('pck 内找不到 %s 的 ctex' % png)
        img, _ = decode_ctex(p.read(hit[0]))
        sp = img.convert('RGBA')
        w, h = sp.size
        x0, y0 = gx * CELL, gy * CELL
        # 幂等：清空整格后再贴
        src.paste((0, 0, 0, 0), (x0, y0, x0 + CELL, y0 + CELL))
        px, py = x0 + (CELL - w) // 2, y0 + (CELL - h) // 2
        src.alpha_composite(sp, (px, py))
        out.append((name, px, py, w, h))
        print('  %-18s %-28s %dx%d -> (%d,%d)' % (name, png, w, h, px, py))

    src.save(args.out)
    print('saved -> %s' % args.out)
    print('=== TD_PROJECTILES 对应行 ===')
    for name, px, py, w, h in out:
        print('\t{ "%s", %d, %d, %d, %d, %d, %d },' % (name, px, py, w, h, w, h))


if __name__ == '__main__':
    main()
