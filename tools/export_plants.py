#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
导出真实杂交版植物的官方美术 -> native/assets/game/plant_*.png

素材是 pck 里的 Award*/Custom0 官方立绘（带绿色卡片边框与浅蓝放射背景）。
这里做三件事把它变成可上草坪的精灵：
  1. 去掉卡片外框（向内裁 9%）；
  2. 用「饱和度 + 暗度」分离前景，取最大连通块并填洞（背景是高亮度低饱和的放射纹）；
  3. 边缘 1px 羽化，缩放到统一高度。

阵容与数值来自 GeneralPlant 卡池 + work/plant_full.json（.res 覆盖值 + C# 字段默认值）。
"""
import os
import re
import sys
import json

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
from ctex_dump import decode_ctex
from PIL import Image, ImageFilter, ImageChops

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT = 'native/assets/game'

ROSTER = [
    ('PlantSunflowerPea', 'plant_sunflowerpea'),
    ('PlantReCactus', 'plant_recactus'),
    ('PlantSunShroom', 'plant_sunshroom'),
    ('PlantIcenut', 'plant_icenut'),
    ('PlantFirenut', 'plant_firenut'),
    ('PlantMagnetnut', 'plant_magnetnut'),
    ('PlantCatFlower', 'plant_catflower'),
    ('PlantSeaNut', 'plant_seanut'),
]


def find_art(rows, plant_name):
    key = plant_name[5:] if plant_name.startswith('Plant') else plant_name
    cands = []
    for r in rows:
        path = r['path']
        if not path.endswith('.ctex'):
            continue
        base = os.path.basename(path).split('.png-')[0].split('.jpg-')[0]
        if base in ('Award%sCustom0' % key, '%sCustom0' % key):
            cands.append(r)
    cands.sort(key=lambda r: -r['size'])
    return cands[0] if cands else None


def _label_largest(mask, w, h):
    """纯 Python 连通域：返回最大连通块（4 邻域）"""
    seen = bytearray(w * h)
    best = None
    best_n = 0
    px = mask.load()
    for y0 in range(h):
        for x0 in range(w):
            i0 = y0 * w + x0
            if seen[i0] or px[x0, y0] == 0:
                continue
            stack = [(x0, y0)]
            seen[i0] = 1
            comp = []
            while stack:
                x, y = stack.pop()
                comp.append((x, y))
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and 0 <= ny < h:
                        j = ny * w + nx
                        if not seen[j] and px[nx, ny]:
                            seen[j] = 1
                            stack.append((nx, ny))
            if len(comp) > best_n:
                best_n = len(comp)
                best = comp
    out = Image.new('L', (w, h), 0)
    op = out.load()
    for x, y in (best or []):
        op[x, y] = 255
    return out


def _fill_holes(mask, w, h):
    """从边界泛洪，未被淹到的内部空洞补上"""
    inv = mask.point(lambda v: 0 if v else 255)
    seen = bytearray(w * h)
    px = inv.load()
    stack = []
    for x in range(w):
        for y in (0, h - 1):
            if px[x, y] and not seen[y * w + x]:
                seen[y * w + x] = 1
                stack.append((x, y))
    for y in range(h):
        for x in (0, w - 1):
            if px[x, y] and not seen[y * w + x]:
                seen[y * w + x] = 1
                stack.append((x, y))
    while stack:
        x, y = stack.pop()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < w and 0 <= ny < h:
                j = ny * w + nx
                if px[nx, ny] and not seen[j]:
                    seen[j] = 1
                    stack.append((nx, ny))
    out = mask.copy()
    p = out.load()
    for y in range(h):
        for x in range(w):
            if p[x, y] == 0 and not seen[y * w + x]:
                p[x, y] = 255
    return out


def _label_keep_big(mask, w, h, ratio=0.18):
    """连通域标记，保留面积 >= 最大块 ratio 的所有块（去掉零星背景碎片）"""
    seen = bytearray(w * h)
    comps = []
    px = mask.load()
    for y0 in range(h):
        for x0 in range(w):
            i0 = y0 * w + x0
            if seen[i0] or px[x0, y0] == 0:
                continue
            stack = [(x0, y0)]
            seen[i0] = 1
            comp = []
            while stack:
                x, y = stack.pop()
                comp.append((x, y))
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and 0 <= ny < h:
                        j = ny * w + nx
                        if not seen[j] and px[nx, ny]:
                            seen[j] = 1
                            stack.append((nx, ny))
            comps.append(comp)
    if not comps:
        return mask
    mx = max(len(c) for c in comps)
    out = Image.new('L', (w, h), 0)
    op = out.load()
    for c in comps:
        if len(c) >= mx * ratio:
            for x, y in c:
                op[x, y] = 255
    return out


def cutout(img):
    """去掉卡片背景，返回 RGBA"""
    img = img.convert('RGBA')
    w, h = img.size
    inset = int(min(w, h) * 0.17)
    img = img.crop((inset, inset, w - inset, h - inset))
    w, h = img.size
    rgb = img.convert('RGB')
    r, g, b = rgb.split()
    mx = ImageChops.lighter(ImageChops.lighter(r, g), b)
    mn = ImageChops.darker(ImageChops.darker(r, g), b)
    sat = ImageChops.subtract(mx, mn)
    lum = rgb.convert('L')
    fg_sat = sat.point(lambda v: 255 if v > 58 else 0)
    fg_dark = lum.point(lambda v: 255 if v < 165 else 0)
    fg = ImageChops.lighter(fg_sat, fg_dark)
    fg = fg.filter(ImageFilter.MedianFilter(3))
    big = _label_largest(fg, w, h)
    big = _fill_holes(big, w, h)
    big = _label_keep_big(big, w, h, 0.06)
    big = big.filter(ImageFilter.MedianFilter(3))
    big = _fill_holes(big, w, h)
    alpha = big.filter(ImageFilter.GaussianBlur(0.6))
    out = img.copy()
    out.putalpha(alpha)
    bb = alpha.point(lambda v: 255 if v > 24 else 0).getbbox()
    return out.crop(bb) if bb else out


def main():
    rows = json.load(open('work/pck_index.json', encoding='utf-8'))
    data = json.load(open('work/plant_full.json', encoding='utf-8'))
    p = Pck(PCK)
    os.makedirs(OUT, exist_ok=True)
    made = []
    for name, out_name in ROSTER:
        e = find_art(rows, name)
        if not e:
            print('!! %-24s 无立绘' % name)
            continue
        img, meta = decode_ctex(p.read(e))
        sp = cutout(img)
        H = 150
        W = max(1, int(sp.width * H / sp.height))
        sp = sp.resize((W, H), Image.LANCZOS)
        sp.save(os.path.join(OUT, out_name + '.png'))
        d = data.get(name, {})
        print('%-22s -> %-24s %dx%d cost=%-4s cd=%-5s hp=%s' % (
            name, out_name + '.png', W, H, d.get('cost'),
            d.get('packetCooldown'), d.get('hitpoints')))
        made.append((name, out_name, sp))
    p.close()

    if made:
        cw, ch = 160, 200
        sheet = Image.new('RGB', (cw * len(made), ch), (86, 132, 62))
        for i, (name, out_name, sp) in enumerate(made):
            sheet.paste(sp, (i * cw + (cw - sp.width) // 2, ch - 20 - sp.height), sp)
        sheet.save('work/art_sample/roster_sheet.png')
        print('联系表 -> work/art_sample/roster_sheet.png')


if __name__ == '__main__':
    main()
