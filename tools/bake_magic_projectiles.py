#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_magic_projectiles.py —— v301：补烘两枚第 10 章魔法弹的**原作**图元

背景
----
维护者 2026-11-15：「把魔法植物没做的机制都接入一下。」这一批里有两株
会发射新的弹种，而 TD_PROJECTILES[] 里根本没有它们的条目：

  · 魔法睡莲（PlantLilyPadMagic）5 秒一发 `MagicShock`
      Registry/Projectile/Config/Magic/MagicShock.tres
      -> Asset/Config/Projectile/Magic/Sprite/MagicShock/MagicShock.tscn
      -> Adobe Animate 动画 .res（pck 里没有同名静态 PNG，必须按帧栅格化）
      弹数据：baseDamage 50、hitBody、isMagic，
              hitTargetEventList = MagicCellImpact{ blowBack = 0.1 }
  · 巫师南瓜（PlantPumpkinWizard）20 秒三连投 `PumpkinWizard`
      Registry/Projectile/Config/Magic/PumpkinWizard.tres
      -> Asset/Config/Projectile/Magic/Sprite/PumpkinWizard/PumpkinWizard.png
      静态 PNG（弹数据 baseDamage 0、scale 0.6，变形事件在 hitTargetEventList）

做法与 tools/bake_star_projectiles.py 完全一致：动画按帧栅格化取「不透明
像素最多」的一帧，静态 PNG 走 ctex 解码，两者都按 alpha 包围盒裁切后贴进
proj_atlas.png 的空闲格（只写空白像素，不覆盖已有弹种）。

用法（工程根目录，需 Pillow）：
    python tools/bake_magic_projectiles.py [--dry-run]

跑完把打印出来的两行填回 native/src/orig/td_plant.h 的 TD_PROJECTILES 表尾。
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
# 栅格化暂存画布（原点在中心，够装下法阵/魔法球）
CANVAS = (-80, -80, 160, 160)

SHOCK_RES = 'Asset/Config/Projectile/Magic/Sprite/MagicShock/MagicShock.res'
SHOCK_CLIP = 'Idle'
WIZARD_PNG = 'Asset/Config/Projectile/Magic/Sprite/PumpkinWizard/PumpkinWizard.png'

# ---- v307：魔法海蘑菇 / 荧光魅惑菇的三枚弹 --------------------------------
#   MagicBubbleShot  Registry/Projectile/Config/Magic/MagicBubbleShot.tres
#                    baseDamage 40 / hitBody / isMagic / MagicCellImpact（默认参数）
#                    图：SeaShroomMG_bullet1.png（海蘑菇魔法弹 1）
#   MagicBubbleSeal  同上，baseDamage 80 + MagicCellImpact{ seal = true }
#                    图：SeaShroomMG_bullet2.png（海蘑菇魔法弹 2，封印泡泡）
#   MagicFlashBall   Registry/Projectile/Config/MagicFlashBall/MagicFlashBall.tres
#                    baseDamage 0 / Bomb / rangeSize(1.5,1.5)
#                    -> 命中给 3x3 内敌方挂 BuffDizziness{time=5.0}
#                    图：Adobe Animate 动画（25 帧，clip 只有 Idle）
BUBBLE_SHOT_PNG = 'Asset/Config/Projectile/Magic/Sprite/MagicBubbleShot/SeaShroomMG_bullet1.png'
BUBBLE_SEAL_PNG = 'Asset/Config/Projectile/Magic/Sprite/MagicBubbleSeal/SeaShroomMG_bullet2.png'
FLASH_RES = 'Asset/Config/Projectile/MagicFlashBall/Sprite/MagicFlashBall/MagicFlashBall.res'
FLASH_CLIP = 'Idle'


def _load_res(pck, rel):
    for e in pck.entries:
        if e['path'].endswith(rel):
            return e
    raise SystemExit('pck 里找不到 ' + rel)


def raster_anim(pck, atlas, manifest, rel, clip, tag):
    """按帧栅格化 Adobe Animate 动画，取不透明像素最多的一帧。"""
    entry = _load_res(pck, rel)
    props = A.parse_res(pck.read(entry))
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = A.detect_fill_media(atlas, rects, pages)
    clips = A.get_clips(props)
    f0, f1 = clips.get(clip) or (0, int(props['frameMax']) - 1)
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
        raise SystemExit('%s 动画全部帧为空' % tag)
    frame, img, bb = best
    out = img.crop(bb)
    print('%-12s %s 选用第 %d 帧（%d 帧 clip），内容 %dx%d'
          % (tag, clip, frame, f1 - f0 + 1, out.width, out.height))
    return out


def decode_static(pck, rel, tag):
    """pck 内静态 PNG：解 ctex 后按 alpha 包围盒裁切。"""
    import re
    imp = _load_res(pck, rel + '.import')
    txt = pck.read(imp).decode('utf-8', 'replace')
    m = re.search(r'path="res://([^"]+)"', txt)
    if not m:
        raise SystemExit(rel + ' 的 .import 里没有 ctex 路径')
    ctex = pck.find(m.group(1))
    if not ctex:
        raise SystemExit('pck 里找不到 ' + m.group(1))
    img, _meta = decode_ctex(pck.read(ctex))
    img = img.convert('RGBA')
    bb = img.getchannel('A').point(lambda v: 255 if v > 8 else 0).getbbox()
    if bb:
        img = img.crop(bb)
    print('%-12s 静态 PNG  %dx%d' % (tag, img.width, img.height))
    return img


def find_free_spot(pj, w, h):
    """找一个能完整放下 w x h（外扩 2px 安全边）的透明位置。"""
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
    ap.add_argument('--v301', action='store_true',
                    help='连 v301 的 MagicShock / PumpkinWizard 一起重烘'
                         '（这两枚已经写进图集，默认跳过，否则会重复放一份）')
    args = ap.parse_args()

    pck = Pck(PCK)
    atlas = A.Atlas(pck.read(pck.find(A.DEFAULT_ATLAS)))
    manifest = A.GlobalAtlasManifest(
        pck.read(pck.find(A.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    todo = []
    if args.v301:
        todo.append(('MagicShock',
                     raster_anim(pck, atlas, manifest, SHOCK_RES, SHOCK_CLIP, 'MagicShock')))
        todo.append(('PumpkinWizard', decode_static(pck, WIZARD_PNG, 'PumpkinWizard')))
    todo.append(('MagicBubbleShot', decode_static(pck, BUBBLE_SHOT_PNG, 'MagicBubbleShot')))
    todo.append(('MagicBubbleSeal', decode_static(pck, BUBBLE_SEAL_PNG, 'MagicBubbleSeal')))
    todo.append(('MagicFlashBall',
                 raster_anim(pck, atlas, manifest, FLASH_RES, FLASH_CLIP, 'MagicFlashBall')))

    pj = Image.open(ATLAS).convert('RGBA')
    before = pj.size
    rects = []
    for name, img in todo:
        pj, rect = place(pj, img)
        rects.append((name, rect))
    print('proj_atlas  %dx%d -> %dx%d' % (before[0], before[1], pj.width, pj.height))
    print()
    print('把下面几行追加到 native/src/orig/td_plant.h 的 TD_PROJECTILES 表尾：')
    for name, rect in rects:
        print('  { "%s", %d, %d, %d, %d, %d, %d },'
              % (name, rect[0], rect[1], rect[2], rect[3], rect[2], rect[3]))
    if args.dry_run:
        print('\n--dry-run：未写盘')
        return
    pj.save(ATLAS)
    print('\n已写 %s' % ATLAS)


if __name__ == '__main__':
    main()
