#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""preview_baked_variants.py — 用**正式资源**按运行时层序合成预览图。

运行时画植物头变体的顺序是：
    __nohead（身体） -> __planthead（植物头） -> [护甲/胡子/水]
所以一张「游戏里会看到的样子」= 两条 PNG 同帧 alpha 叠加。
本脚本直接读 native/assets/game/zombies，不碰 pck、不栅格化，最接近实机。

产出
  pvz_variants_sheet.png   多角色 × 4 帧总览
  pvz_variants_layers.png  单个变体的分层拆解（身体 / 头 / 叠加）

用法
  python3 tools/preview_baked_variants.py --out C:/Temp/pvz_preview
"""
import argparse
import os
import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont  # noqa: E402
Image.MAX_IMAGE_PIXELS = None

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / 'native/assets/game/zombies'
SPRITES_H = ROOT / 'native/src/animation/zombie_sprites_data.h'
HEAD_ARMOR_H = ROOT / 'native/src/animation/zombie_head_armor.h'

DEFAULT_SET = [
    'ZombieNormalPeaShooter', 'ZombieNormalWallnut', 'ZombieNormalSnowPea',
    'ZombieNormalJalapeno', 'ZombieNormalSquash', 'ZombieNormalChomper',
    'ZombieFootballFumeShroom', 'ZombieFootballGloomShroom',
    'ZombieFootballBlackFumeShroom', 'ZombieImpPuffShroom',
    'ZombieImpGatlingPea', 'ZombieLadderCabbagepult',
]


def frame_counts():
    text = SPRITES_H.read_text(encoding='utf-8')
    out = {}
    for m in re.finditer(r'\{\s*"zombies/([^/"]+)/([^"]+)\.png"\s*,\s*(\d+)', text):
        out.setdefault(m.group(1), {})[m.group(2)] = int(m.group(3))
    return out


def armor_kinds():
    """folder -> 头部护甲种类（helmet/hardhat…），来自生成的查表头。

    v148：橄榄球盔/安全帽是独立层，预览必须叠上它才等于实机。
    """
    out = {}
    if not HEAD_ARMOR_H.is_file():
        return out
    for m in re.finditer(r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\}',
                         HEAD_ARMOR_H.read_text(encoding='utf-8')):
        out[m.group(1)] = m.group(2)
    return out


def armor_strip_for(dirs, v, clip, kind, stage):
    """按运行时规则找护甲条：先 stageN，再退回无后缀（铁门那种）。"""
    if not kind:
        return None
    p = resolve(dirs, '%s/%s_%s__armor_%s_stage%d.png' % (v, v, clip, kind, stage))
    if p is None and stage >= 0:
        p = resolve(dirs, '%s/%s_%s__armor_%s.png' % (v, v, clip, kind))
    return p


def pick_clip(counts, variant):
    table = counts.get(variant) or {}
    for want in ('Walk1', 'Walk', 'Idle1', 'Idle', 'Eat'):
        if (variant + '_' + want) in table:
            return want, table[variant + '_' + want]
    for name, n in sorted(table.items()):
        if name.startswith(variant + '_') and '__' not in name:
            return name[len(variant) + 1:], n
    return None, 0


def load_cells(path, frames):
    im = Image.open(path).convert('RGBA')
    cw = im.width // frames
    return [im.crop((i * cw, 0, (i + 1) * cw, im.height)) for i in range(frames)], (cw, im.height)


def font(size):
    for p in ('C:/Windows/Fonts/msyh.ttc', 'C:/Windows/Fonts/simhei.ttf'):
        if os.path.isfile(p):
            try:
                return ImageFont.truetype(p, size)
            except OSError:
                pass
    return ImageFont.load_default()


def resolve(dirs, rel):
    """按优先级在多个根目录里找同一个相对路径（stage 优先于 assets）。"""
    for d in dirs:
        p = Path(d) / rel
        if p.is_file():
            return p
    return None


def sheet(out, dirs, counts, names, kinds, stage=0,
          frames_per=(0, 8, 16, 24), scale=1.0):
    rows = []
    for v in names:
        clip, n = pick_clip(counts, v)
        if not clip:
            rows.append((v, None, 'no clip'))
            continue
        body_p = resolve(dirs, '%s/%s_%s.png' % (v, v, clip))
        nh_p = resolve(dirs, '%s/%s_%s__nohead.png' % (v, v, clip))
        head_p = resolve(dirs, '%s/%s_%s__planthead.png' % (v, v, clip))
        if body_p is None:
            rows.append((v, None, 'no body'))
            continue
        # 实机画的是 nohead + planthead + 护甲层；三层齐全时按运行时顺序叠，
        # 缺任何一条就退回完整条（老路径兜底）。
        arms = None
        if nh_p is not None and head_p is not None:
            cells, cell = load_cells(nh_p, n)
            heads, _ = load_cells(head_p, n)
            arm_p = armor_strip_for(dirs, v, clip, kinds.get(v), stage)
            if arm_p is not None:
                arms, _ = load_cells(arm_p, n)
        else:
            cells, cell = load_cells(body_p, n)
            heads = None
        rows.append((v, (cells, heads, arms, cell, clip, n), ''))

    valid = [r for r in rows if r[1]]
    if not valid:
        print('[preview] 没有可画的内容')
        return
    cw, ch = valid[0][1][3]
    cw = int(cw * scale)
    ch = int(ch * scale)
    cols = len(frames_per)
    pad, top = 6, 26
    W = cols * (cw + pad) + pad
    H = len(rows) * (ch + top + pad) + pad
    img = Image.new('RGB', (W, H), (236, 238, 243))
    d = ImageDraw.Draw(img)
    f = font(15)
    for ri, (v, data, why) in enumerate(rows):
        y = pad + ri * (ch + top + pad)
        d.text((pad, y + 4), v + (('  <' + why + '>') if why else ''), font=f, fill=(30, 30, 34))
        if not data:
            continue
        cells, heads, arms, cell, clip, n = data
        for ci, fi in enumerate(frames_per):
            if fi >= n:
                continue
            frame = cells[fi].copy()
            if heads and fi < len(heads):
                frame.alpha_composite(heads[fi])
            if arms and fi < len(arms):
                frame.alpha_composite(arms[fi])
            if scale != 1.0:
                frame = frame.resize((cw, ch), Image.LANCZOS)
            x = pad + ci * (cw + pad)
            img.paste(frame, (x, y + top), frame)
    p = Path(out) / 'pvz_variants_sheet.png'
    img.save(p)
    print('[preview] %s  (%dx%d, %d 行)' % (p, W, H, len(rows)))


def layers(out, dirs, counts, variant, kinds, stage=0, frames=(0, 8, 16)):
    clip, n = pick_clip(counts, variant)
    if not clip:
        print('[layers] %s 无 clip' % variant)
        return
    full_p = resolve(dirs, '%s/%s_%s.png' % (variant, variant, clip))
    nh_p = resolve(dirs, '%s/%s_%s__nohead.png' % (variant, variant, clip))
    head_p = resolve(dirs, '%s/%s_%s__planthead.png' % (variant, variant, clip))
    arm_p = armor_strip_for(dirs, variant, clip, kinds.get(variant), stage)
    if full_p is None:
        print('[layers] %s 无 body' % variant)
        return
    cells, cell = load_cells(full_p, n)
    nohead = load_cells(nh_p, n)[0] if nh_p is not None else None
    heads = load_cells(head_p, n)[0] if head_p is not None else None
    arms = load_cells(arm_p, n)[0] if arm_p is not None else None
    cw, ch = cell
    z = 2
    rows = [('① __nohead 身体', 'nohead'),
            ('② __planthead 头', 'head'),
            ('③ __armor_%s 护甲' % (kinds.get(variant) or '-'), 'arm'),
            ('④ 叠加 = 实机', 'all')]
    W = len(frames) * (cw * z + 8) + 8
    H = len(rows) * (ch * z + 30) + 8
    img = Image.new('RGB', (W, H), (236, 238, 243))
    d = ImageDraw.Draw(img)
    f = font(15)
    for fi, frame_i in enumerate(frames):
        if frame_i >= n:
            continue
        b = nohead[frame_i] if nohead else cells[frame_i]
        h = heads[frame_i] if heads and frame_i < len(heads) else None
        a = arms[frame_i] if arms and frame_i < len(arms) else None
        combo = b.copy()
        if h:
            combo.alpha_composite(h)
        if a:
            combo.alpha_composite(a)
        for li, (label, kind) in enumerate(rows):
            im = {'nohead': b, 'head': h, 'arm': a, 'all': combo}[kind]
            x = 8 + fi * (cw * z + 8)
            y = 8 + li * (ch * z + 30)
            d.text((x, y), label if fi == 0 else ('f%d' % frame_i), font=f, fill=(30, 30, 34))
            if im is None:
                d.rectangle([x, y + 22, x + cw * z, y + 22 + ch * z], outline=(200, 90, 90))
                continue
            big = im.resize((cw * z, ch * z), Image.NEAREST)
            img.paste(big, (x, y + 22), big)
    p = Path(out) / 'pvz_variants_layers.png'
    img.save(p)
    print('[layers] %s  (%s / %s)' % (p, variant, clip))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--assets', type=Path, default=ASSETS)
    ap.add_argument('--stage', type=Path, default=None,
                    help='优先读取的重烘暂存目录（覆盖 assets 同名文件）')
    ap.add_argument('--out', default=os.path.join(os.environ.get('TEMP', '/tmp'), 'pvz_preview'))
    ap.add_argument('--only', default='')
    ap.add_argument('--layer-variant', default='ZombieNormalPeaShooter')
    ap.add_argument('--armor-ratio', type=float, default=1.0,
                    help='护甲剩余比例，1.0=完好(stage0) / 0.5=stage1 / 0.2=stage2')
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    counts = frame_counts()
    kinds = armor_kinds()
    stage = (2 if a.armor_ratio <= 0.333 else (1 if a.armor_ratio <= 0.666 else 0))
    names = [x.strip() for x in a.only.split(',') if x.strip()] or DEFAULT_SET
    dirs = ([a.stage] if a.stage else []) + [a.assets]
    names = [v for v in names if any((Path(d) / v).is_dir() for d in dirs)]
    sheet(a.out, dirs, counts, names, kinds, stage)
    layers(a.out, dirs, counts, a.layer_variant, kinds, stage)
    return 0


if __name__ == '__main__':
    sys.exit(main())
