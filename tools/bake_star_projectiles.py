#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_star_projectiles.py —— 补烘「狂热星 / 土杨桃」两枚弹丸的**原作**图元

背景（维护者 2026-11-10 报）
--------------------------
「狂热星、地雷星的子弹贴图不是他们自己的子弹，而用了普通杨桃的子弹。」

根因在 tools/gen_assets_v11.py 的 PROJ_ALIAS：
    'FeverStar': 'Star'          <- 狂热星弹种没有同名静态 PNG，被兜底成杨桃
以及 v24 手工补行时把 PotatoStar 的图元坐标抄成了 Star 的：
    { "PotatoStar", 209, 209, 30, 30, 30, 30 }
两者在 proj_atlas.png 里指的都是 (209,209) 那格 —— 也就是 ProjectileStar.png
（普通杨桃的星形弹）。表现就是狂热星、土杨桃射出来的都是普通杨桃的子弹。

原作两枚弹都有**自己的**美术，且都不是静态 PNG 一条路径：

  · FeverStar（狂热星）  Registry/Projectile/Config/Star/FeverStar.tres
      -> Asset/Config/Projectile/Star/FeverStar/FeverStar.tscn
      -> Adobe Animate 动画 .res，25 帧 / 12fps，媒体表是
         FirePea_flame1..3 + FirePea_spark + **Projectile_FeverStar.png**
         （即：星形弹体 + 火豌豆的火焰拖尾），静态图元在 pck 里不存在，
         必须按帧栅格化。这里取不透明像素最多的那一帧（火焰最完整）。
  · PotatoStar（土杨桃） Registry/Projectile/Config/Star/PotatoStar.tres
      -> Asset/Config/Projectile/Star/PotatoStar/ProjectilePotatoStar.png
         静态 PNG（38x38），直接解 ctex。

两个图元都按原生像素 1:1 贴进 proj_atlas.png 的空闲 64x64 格（不缩放，
运行时 draw_projectiles() 按 ow/oh 1:1 绘制），然后打印新的
ax/ay/aw/ah —— 把这两行填回 native/src/orig/td_plant.h 的
TD_PROJECTILES（FeverStar 第 13 项、PotatoStar 第 51 项）即可。

用法（仓库根目录，需 Pillow）：
    python tools/bake_star_projectiles.py [--dry-run]
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import anime_extract as A                     # noqa: E402
from pck_tool import Pck                      # noqa: E402
from ctex_dump import decode_ctex             # noqa: E402
from PIL import Image                         # noqa: E402

PCK = os.path.join(ROOT, 'resources', 'hybrid_game',
                   '植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
ATLAS = os.path.join(ROOT, 'native', 'assets', 'game', 'proj_atlas.png')

CELL = 64
# 栅格化暂存画布（原点在中心，够装下 60x60 的星形弹 + 火焰）
CANVAS = (-80, -80, 160, 160)

# (弹种名, 来源类型, 来源标识)
FEVER_RES = 'Asset/Config/Projectile/Star/FeverStar/FeverStar.res'
FEVER_CLIP = 'Idle'
POTATO_PNG = 'Asset/Config/Projectile/Star/PotatoStar/ProjectilePotatoStar.png'


def _load_res(pck, rel):
    for e in pck.entries:
        if e['path'].endswith(rel):
            return e
    raise SystemExit('pck 里找不到 ' + rel)


def raster_feverstar(pck, atlas, manifest):
    """狂热星：按帧栅格化 Adobe Animate 动画，取不透明像素最多的一帧。"""
    entry = _load_res(pck, FEVER_RES)
    props = A.parse_res(pck.read(entry))
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = A.detect_fill_media(atlas, rects, pages)
    clips = A.get_clips(props)
    f0, f1 = clips.get(FEVER_CLIP) or (0, int(props['frameMax']) - 1)
    ox, oy, cw, ch = CANVAS
    best = None
    best_area = -1
    for i in range(f0, f1 + 1):
        img = A.raster_frame(props, atlas, i, rects, pages, ox, oy, cw, ch, skip)
        bb = img.getbbox()
        if not bb:
            continue
        area = (bb[2] - bb[0]) * (bb[3] - bb[1])
        if area > best_area:
            best_area = area
            best = (i, img, bb)
    if not best:
        raise SystemExit('狂热星动画全部帧为空')
    frame, img, bb = best
    out = img.crop(bb)
    print('FeverStar  %s 选用第 %d 帧（%d 帧 clip），内容 %dx%d'
          % (FEVER_CLIP, frame, f1 - f0 + 1, out.width, out.height))
    return out


def decode_potatostar(pck):
    """土杨桃：pck 内静态 PNG（38x38），解 ctex 后按 alpha 包围盒裁切。"""
    imp = _load_res(pck, POTATO_PNG + '.import')
    txt = pck.read(imp).decode('utf-8', 'replace')
    import re
    m = re.search(r'path="res://([^"]+)"', txt)
    if not m:
        raise SystemExit('ProjectilePotatoStar.png.import 里没有 ctex 路径')
    ctex = pck.find(m.group(1))
    if not ctex:
        raise SystemExit('pck 里找不到 ' + m.group(1))
    img, _meta = decode_ctex(pck.read(ctex))
    img = img.convert('RGBA')
    bb = img.getchannel('A').point(lambda v: 255 if v > 8 else 0).getbbox()
    if bb:
        img = img.crop(bb)
    print('PotatoStar 静态 PNG  %dx%d' % (img.width, img.height))
    return img


def find_free_spot(pj, w, h):
    """找一个能完整放下 w x h（外扩 2px 安全边）的透明位置。

    只判「整格透明」不够：狂热星的图元 71x39 比 64x64 格还宽，会压到左右
    邻格。这里直接按**实际贴图矩形**判空，扫不到就向下扩一行。
    """
    cols = pj.width // CELL
    rows = pj.height // CELL
    alpha = pj.getchannel('A')
    for r in range(rows):
        for c in range(cols):
            cx, cy = c * CELL, r * CELL
            px = cx + (CELL - w) // 2
            py = cy + (CELL - h) // 2
            if px < 0 or py < 0 or px + w > pj.width:
                continue
            box = (max(0, px - 2), max(0, py - 2),
                   min(pj.width, px + w + 2), min(pj.height, py + h + 2))
            if alpha.crop(box).getbbox() is None:
                return px, py, pj
    grown = Image.new('RGBA', (pj.width, pj.height + CELL), (0, 0, 0, 0))
    grown.alpha_composite(pj, (0, 0))
    print('图集已满，向下扩一行 -> %dx%d' % (grown.width, grown.height))
    return (CELL - w) // 2, pj.height + (CELL - h) // 2, grown


def place(pj, img):
    px, py, pj = find_free_spot(pj, img.width, img.height)
    pj.alpha_composite(img, (px, py))
    return pj, (px, py, img.width, img.height)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dry-run', action='store_true', help='只算不写')
    args = ap.parse_args()

    pck = Pck(PCK)
    atlas = A.Atlas(pck.read(pck.find(A.DEFAULT_ATLAS)))
    manifest = A.GlobalAtlasManifest(
        pck.read(pck.find(A.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    fever = raster_feverstar(pck, atlas, manifest)
    potato = decode_potatostar(pck)

    pj = Image.open(ATLAS).convert('RGBA')
    before = pj.size
    pj, rect_f = place(pj, fever)
    pj, rect_p = place(pj, potato)
    print('proj_atlas  %dx%d -> %dx%d' % (before[0], before[1], pj.width, pj.height))
    print()
    print('把下面两行填回 native/src/orig/td_plant.h 的 TD_PROJECTILES：')
    for name, rect in (('FeverStar', rect_f), ('PotatoStar', rect_p)):
        print('  { "%s", %d, %d, %d, %d, %d, %d },'
              % (name, rect[0], rect[1], rect[2], rect[3], rect[2], rect[3]))
    if args.dry_run:
        print('\n--dry-run：未写盘')
        return
    pj.save(ATLAS)
    print('\n已写 %s' % ATLAS)


if __name__ == '__main__':
    main()
