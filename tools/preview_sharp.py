#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""preview_sharp.py — 「重烘前后」对比样张（旧包 vs 现资源）。

旧的一侧从 `vpk/PVZH` 里已经切好的 4 帧页取第 0 帧（那是重烘前出的包），
新的一侧读 `native/assets`，两侧都用**各自的 ZSPR 行**按运行时几何摆放：

    scale = world_h * (544/600) / ref_h

所以图上左右两只的显示大小是相等的 —— 差别只有清晰度（和重烘顺带修掉的对位）。

用法：
  py -3.12 tools/preview_sharp.py --old-header work/backup-sharp-XXXX/zombie_sprites_data.h
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
from pvztool.paths import ROOT as R2  # noqa: E402

OUT = Path('C:/Users/58330/AppData/Local/Temp/pvz_preview_sharp')
ASSETS = ROOT / 'native/assets/game/zombies'
PACK = ROOT / 'vpk/PVZH/assets/game/zombies'
DATA_H = ROOT / 'native/src/animation/zombie_sprites_data.h'
WORLD_SCALE = 544.0 / 600.0

PAIRS = [
    ('ZombieFootballImpBlack', 'Walk'),
    ('ZombieFootballBlack', 'Walk'),
    ('ZombieSnorkleTanglekelp', 'Walk'),
    ('ZombieDiggerGatlingPea', 'Walk'),
    ('ZombieCatWinterMelonCat', 'Walk'),
    ('ZombieBungiSP', 'Idle'),
]


def row_of(header, folder):
    text = Path(header).read_text(encoding='utf-8')
    m = re.search(r'\{ "%s", ([\d.]+), ([\d.]+), ([\d.]+), ([\d.]+), ([\d.]+), ([\d.]+),'
                  % folder, text)
    if not m:
        return None
    return {'cw': float(m.group(1)), 'ch': float(m.group(2)), 'world_h': float(m.group(3)),
            'ref_h': float(m.group(4)), 'foot_y': float(m.group(5)), 'ref_cx': float(m.group(6))}


def frames_of(header, folder, clip):
    text = Path(header).read_text(encoding='utf-8')
    m = re.search(r'\{\s*"zombies/%s/%s_%s\.png"\s*,\s*(\d+),' % (folder, folder, clip), text)
    return int(m.group(1)) if m else 0


def old_cell(folder, clip, frames):
    p = PACK / folder / ('%s_%s__part000.png' % (folder, clip))
    if not p.is_file():
        return None
    im = Image.open(p).convert('RGBA')
    n = min(4, max(1, frames))
    w = im.width // n
    return im.crop((0, 0, w, im.height))


def new_cell(folder, clip, frames):
    p = ASSETS / folder / ('%s_%s.png' % (folder, clip))
    if not p.is_file():
        return None
    im = Image.open(p).convert('RGBA')
    w = im.width // max(1, frames)
    return im.crop((0, 0, w, im.height))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--old-header', required=True)
    ap.add_argument('--zoom', type=float, default=2.0)
    ap.add_argument('--only', default='',
                    help='folder:clip,... 覆盖内置对比清单（例如 Z仇:Walk,...）')
    ap.add_argument('--out', default='sharp_before_after.png')
    a = ap.parse_args()
    pairs = PAIRS
    if a.only:
        pairs = []
        for spec in a.only.split(','):
            spec = spec.strip()
            if not spec:
                continue
            folder, _, clip = spec.partition(':')
            pairs.append((folder, clip or 'Walk'))
    OUT.mkdir(parents=True, exist_ok=True)
    Z = a.zoom
    cols = 2
    rows = (len(pairs) + cols - 1) // cols
    CW, CH = int(560 * Z), int(300 * Z)
    sheet = Image.new('RGB', (CW * cols, (CH + 22) * rows), (246, 246, 244))
    d = ImageDraw.Draw(sheet)
    for i, (folder, clip) in enumerate(pairs):
        ox, oy = (i % cols) * CW, (i // cols) * (CH + 22)
        newr = row_of(DATA_H, folder)
        oldr = row_of(a.old_header, folder)
        frames = frames_of(DATA_H, folder, clip)
        old_im = old_cell(folder, clip, frames)
        new_im = new_cell(folder, clip, frames)
        panel = Image.new('RGB', (CW, CH), (120, 168, 92))
        pd = ImageDraw.Draw(panel)
        ground = CH - 30
        pd.line([(0, ground), (CW, ground)], fill=(70, 110, 60))
        for im, r, cx, tag in ((old_im, oldr, CW * 0.27, 'OLD'),
                               (new_im, newr, CW * 0.73, 'NEW')):
            if not im or not r:
                continue
            sc = (r['world_h'] * WORLD_SCALE / r['ref_h']) * Z * 1.15
            w = max(1, int(round(im.width * sc)))
            h = max(1, int(round(im.height * sc)))
            pic = im.resize((w, h), Image.LANCZOS)
            x = cx - r['ref_cx'] * sc
            y = ground - r['foot_y'] * sc
            panel.paste(pic, (int(round(x)), int(round(y))), pic)
            pd.text((cx - 14, 6), tag, fill=(255, 255, 255))
        sheet.paste(panel, (ox, oy + 22))
        d.text((ox + 6, oy + 6), '%s   %.2fx -> %.2fx'
               % (folder.replace('Zombie', ''), (oldr['world_h'] * WORLD_SCALE / oldr['ref_h'])
                  if oldr else 0,
                  (newr['world_h'] * WORLD_SCALE / newr['ref_h']) if newr else 0),
               fill=(10, 10, 10))
    p = OUT / a.out
    sheet.save(p)
    print(p, sheet.size)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
