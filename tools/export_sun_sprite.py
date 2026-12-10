#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""export_sun_sprite.py —— 从杂交版原包烤出「阳光」实体贴图（取代旧的 SunBank 裁剪图）。

背景
----
`native/assets/game/sun.png` 以前是 `export_scene_assets.py` 从 **SunBankMobile**
（顶栏阳光计数器的图标）里裁出来再放大到 128px 的。那份图只有 ~33px，
放大后糊、外圈还带木质边框的灰底，而且**不是真正掉在地上的那颗阳光**。

真正的阳光实体是 AdobeAnimate 动画 `Asset/Anime/Effect/Sun/Sun/Sun.res`：
61 帧、60fps、单帧 142x142（锚点 pivot = [71, 142]）。它是**脉动**的
（星芒一涨一缩，不透明面积 5148 → 4042 → 4768，一个循环 61 帧 ≈ 1.017s）。

输出
----
一张横向精灵条 `sun.png`：`frames` 帧 × `cell` 见方。
  - 默认 16 帧 × 128px = 2048x128（两边都对齐到 2 的幂，Vita 上最稳）。
  - 61 帧按等间隔抽样到 16 帧，脉动周期保持不变。
  - 每帧用**统一的裁剪窗**（按 61 帧的并集包围盒定心），所以缩放是
    画面本身的脉动，不会因为逐帧追包围盒而抖动。

原生侧对应
----------
  src/rendering/render.c   [S_SUN] = { "app0:assets/game/sun.png", SUN_FRAMES }
  src/battle/battle_render.c  draw_suns()：按帧号取图 + 按价值缩放

用法
----
  python tools/export_sun_sprite.py                 # 写到 native/assets/game/sun.png
  python tools/export_sun_sprite.py --frames 8      # 帧数更少（条更短）
  python tools/export_sun_sprite.py --preview DIR   # 另外导几张大图预览
"""
import os
import subprocess
import sys
import tempfile

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

DEFAULT_OUT = os.path.join(ROOT, 'native', 'assets', 'game', 'sun.png')
ANIME_CHAR = 'Sun'


def extract_strip(tmpdir):
    """调 anime_extract 把 Sun 动画烤成精灵条，返回 (strip_image, meta, frame_w)。"""
    cmd = [sys.executable, os.path.join(ROOT, 'tools', 'anime_extract.py'),
           'char', ANIME_CHAR, '--out', tmpdir]
    print('[anime] %s' % ' '.join(cmd[1:]))
    subprocess.run(cmd, check=True, cwd=ROOT)
    path = os.path.join(tmpdir, ANIME_CHAR, '%s_Idle.png' % ANIME_CHAR)
    if not os.path.isfile(path):
        raise SystemExit('没找到烤出来的精灵条: %s' % path)
    strip = Image.open(path).convert('RGBA')
    import json
    meta = json.load(open(os.path.join(tmpdir, ANIME_CHAR, 'manifest.json'), encoding='utf-8'))
    clip = meta['clips']['Idle']
    n = int(clip['frames'])
    cell_w = strip.width // n
    cell_h = strip.height
    print('[anime] %d 帧 %dx%d  fps=%s' % (n, cell_w, cell_h, clip['fps']))
    return strip, meta, cell_w, cell_h, n


def union_bbox(strip, cell_w, cell_h, n):
    x0, y0, x1, y1 = cell_w, cell_h, 0, 0
    for i in range(n):
        bb = strip.crop((i * cell_w, 0, (i + 1) * cell_w, cell_h)).getchannel('A').getbbox()
        if not bb:
            continue
        x0 = min(x0, bb[0]); y0 = min(y0, bb[1])
        x1 = max(x1, bb[2]); y1 = max(y1, bb[3])
    return x0, y0, x1, y1


def build(strip, cell_w, cell_h, n, frames, cell):
    """抽样 frames 帧，按统一裁剪窗切成 cell x cell，拼成横条。"""
    x0, y0, x1, y1 = union_bbox(strip, cell_w, cell_h, n)
    cx = (x0 + x1) / 2.0
    cy = (y0 + y1) / 2.0
    print('[crop] 并集包围盒 %dx%d 中心 (%.1f, %.1f)' % (x1 - x0, y1 - y0, cx, cy))

    # 裁剪窗：cell 见方，以并集中心为中心；贴边时向里收，保证不越界。
    left = int(round(cx - cell / 2.0))
    top = int(round(cy - cell / 2.0))
    left = max(0, min(cell_w - cell, left))
    top = max(0, min(cell_h - cell, top))
    print('[crop] 窗口 (%d,%d) %dx%d（不缩放，保留原始像素）' % (left, top, cell, cell))

    out = Image.new('RGBA', (cell * frames, cell), (0, 0, 0, 0))
    for k in range(frames):
        src = int(round(k * n / float(frames))) % n
        tile = strip.crop((src * cell_w + left, top, src * cell_w + left + cell, top + cell))
        out.paste(tile, (k * cell, 0))
    return out, (left, top)


def main():
    import argparse
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=DEFAULT_OUT)
    ap.add_argument('--frames', type=int, default=16)
    ap.add_argument('--cell', type=int, default=128)
    ap.add_argument('--preview', default='')
    a = ap.parse_args()

    with tempfile.TemporaryDirectory() as tmp:
        strip, meta, cw, ch, n = extract_strip(tmp)
        sheet, origin = build(strip, cw, ch, n, a.frames, a.cell)

    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    sheet.save(a.out)
    print('[out] %s  %dx%d  frames=%d' % (a.out, sheet.width, sheet.height, a.frames))

    if a.preview:
        os.makedirs(a.preview, exist_ok=True)
        for k in range(a.frames):
            sheet.crop((k * a.cell, 0, (k + 1) * a.cell, a.cell)).resize(
                (a.cell * 3, a.cell * 3), Image.LANCZOS).save(
                os.path.join(a.preview, 'sun_f%02d.png' % k))
        print('[preview] %d 帧写到 %s' % (a.frames, a.preview))


if __name__ == '__main__':
    main()
