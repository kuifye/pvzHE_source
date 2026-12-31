#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""植物尺寸对比图：左「旧 S(70) 一刀切」| 右「v74 原生尺寸」。

合成算法与引擎完全一致（plant_sprite_draw）：
  scale  = height / page_h        height 旧 = 70，新 = canvas_h
  bottom = cell_bottom + pad
  centre = cell_cx + dx
"""
import argparse
import glob
import os
import re

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CAT = os.path.join(ROOT, 'native/src/animation/plant_world_size_catalog.h')
ANIM = os.path.join(ROOT, 'native/assets/game/plants_anim')

CELL_W, CELL_H = 80.0, 98.0
SCALE = 1.7           # 世界单位 -> 预览像素
OLD_H = 70.0

DEFAULT = ['PlantHamburger', 'PlantSunFlower', 'PlantMelonpult', 'PlantTallnut',
           'PlantCactus', 'PlantGloomShroom', 'PlantPeashooter', 'PlantWallnut',
           'PlantCoffeeleaf', 'PlantIcenut']


def load_catalog():
    src = open(CAT, encoding='utf-8').read()
    rows = re.findall(
        r'\{\s*"([^"]+)",\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f\s*\}', src)
    return {n: tuple(float(x) for x in v) for n, *v in [(r[0], r[1], r[2], r[3], r[4]) for r in rows]}


def page_of(name):
    key = name[5:] if name.startswith('Plant') else name
    cand = sorted(glob.glob(os.path.join(ANIM, key, 'Idle__part000.png')))
    return cand[0] if cand else None


def compose(canvas, page, cx, bottom, height, pad, dx):
    im = Image.open(page).convert('RGBA')
    s = height / float(im.size[1])
    w, h = max(1, int(round(im.size[0] * s))), max(1, int(round(im.size[1] * s)))
    im = im.resize((w, h), Image.LANCZOS)
    left = int(round(cx + dx * SCALE - w * 0.5))
    top = int(round(bottom + pad * SCALE - h))
    canvas.alpha_composite(im, (max(0, left), max(0, top)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(ROOT, 'work/preview_plant_size.png'))
    ap.add_argument('--plants', nargs='*')
    args = ap.parse_args()

    cat = load_catalog()
    names = [n for n in (args.plants or DEFAULT) if n in cat and page_of(n)]

    cw, chh = int(CELL_W * SCALE), int(CELL_H * SCALE)
    gap, hdr = 8, 46
    panel_w = 24 + 2 * cw + gap + 16

    W = len(names) * panel_w + 12
    H = hdr + chh + 46
    out = Image.new('RGBA', (W, H), (26, 32, 28, 255))
    dr = ImageDraw.Draw(out)
    dr.text((12, 8), 'LEFT = old fixed 70u (all plants flattened to one height)', fill=(228, 160, 140, 255))
    dr.text((12, 22), 'RIGHT = v74 native size (1 art px = 1 world unit)', fill=(150, 220, 140, 255))

    for i, name in enumerate(names):
        world_h, canvas_h, pad, dx = cat[name]
        x0 = 12 + i * panel_w
        y0 = hdr
        for k in (0, 1):
            gx = x0 + k * (cw + gap)
            dr.rectangle([gx, y0, gx + cw, y0 + chh], fill=(44, 54, 46, 255), outline=(72, 86, 74, 255))
            dr.line([gx, y0 + chh, gx + cw, y0 + chh], fill=(120, 215, 110, 255), width=2)

        page = page_of(name)
        compose(out, page, x0 + cw * 0.5, y0 + chh, OLD_H, 0.0, 0.0)
        compose(out, page, x0 + cw + gap + cw * 0.5, y0 + chh, canvas_h, pad, dx)

        label = name[5:] if name.startswith('Plant') else name
        dr.text((x0 + 2, y0 + chh + 12), label[:14], fill=(226, 232, 212, 255))
        dr.text((x0 + 2, y0 + chh + 25), '70u', fill=(200, 150, 130, 255))
        dr.text((x0 + cw + gap + 2, y0 + chh + 25), '%.0fu' % world_h, fill=(150, 220, 140, 255))

    os.makedirs(os.path.dirname(args.out), exist_ok=True)
    out.convert('RGB').save(args.out)
    print('->', args.out, out.size)
    for n in names:
        w, c, p, d = cat[n]
        print('%-26s world_h=%6.1f  canvas_h=%6.1f  pad=%5.1f  dx=%5.1f' % (n, w, c, p, d))


if __name__ == '__main__':
    main()
