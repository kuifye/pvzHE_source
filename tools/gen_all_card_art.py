#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""为「全部未入主表植物」（175 株）合成选卡卡面。

复用 gen_original_card_art.py 的 compose / first_frame 逆向逻辑，但：
  * 数据源换成 work/_todo_plants.json（175 株）+ work/all_packet_cfg.json
  * Idle 首帧从正式源 native/assets/game/plants_anim 取；保龄球变体 /
    WallnutABC 子变体等纯逻辑植物，用共享素材的首帧兜底（见 FRAME_ALIAS）
  * 卡面追加进 plant_cards_original.png 图集 + plant_card_art.h 索引

用法：
    py tools/gen_all_card_art.py --dry-run
    py tools/gen_all_card_art.py
"""
import argparse
import json
import os
import re
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

try:
    from PIL import Image
    BACKEND = 'Pillow'
except ImportError:
    from pvztool.image.png_mini import Image
    BACKEND = 'png_mini'

CARD_ATLAS = os.path.join(ROOT, 'native/assets/game/pick/plant_cards_original.png')
CARD_INDEX = os.path.join(ROOT, 'native/src/scenes/plant_card_art.h')
ANIM_DIR = os.path.join(ROOT, 'native/assets/game/plants_anim')
PKT_CFG = os.path.join(ROOT, 'work', 'all_packet_cfg.json')
TODO = os.path.join(ROOT, 'work', '_todo_plants.json')
BACKUP = os.path.join(ROOT, 'work', 'backup-plant-cards-before-allplants.png')

CELL = 64
COLS = 16
PREVIEW_W, PREVIEW_H = 44.0, 47.0
FALLBACK_OFFSET = (21.0, 23.0)
FALLBACK_SCALE = (0.5, 0.5)

# 纯逻辑植物（无自身动画）用共享素材的 Idle 首帧
FRAME_ALIAS = {
    'BowlingWallnutShooterBoom': 'WallnutShooter',
    'BowlingWallnutShooterNormal': 'WallnutShooter',
    'FirenutBowling': 'Firenut',
    'IcenutBowling': 'Icenut',
    'JalaNutBowling': 'JalaNut',
    'MagnetnutBowling': 'Magnetnut',
    'MelonnutBowling': 'Melonnut',
    'VIPNutBowling': 'VIPNut',
    'WallnutHoleBowling': 'WallnutHole',
    'WallnutSquashBowling': 'WallnutSquash',
    'WallnutZBowling': 'WallnutZ',
    'TallnutArmed': 'Tallnut',
    'ThreePeaterZ': 'ThreePeater',
    'WallnutABC_A': 'Wallnut',
    'WallnutABC_B': 'Wallnut',
    'WallnutABC_C': 'Wallnut',
}


def load_cards():
    text = open(CARD_INDEX, encoding='utf-8').read()
    return [(n, int(x), int(y)) for n, x, y in
            re.findall(r'\{"(Plant\w+)",\s*(\d+),\s*(\d+)\}', text)]


def first_frame(character):
    """从 Idle 精灵条第一页裁出第 0 帧（4 帧/页约定）。"""
    d = os.path.join(ANIM_DIR, character)
    if not os.path.isdir(d):
        return None
    pages = sorted(x for x in os.listdir(d) if x.startswith('Idle__part'))
    if not pages:
        return None
    im = Image.open(os.path.join(d, pages[0])).convert('RGBA')
    h, pw = im.height, im.width
    # 4 帧一页；单帧株只有 1 页
    if len(pages) > 1 and pw % 4 == 0:
        w = pw // 4
    else:
        w = pw
    w = min(max(1, w), pw)
    if h <= 0:
        return None
    return im.crop((0, 0, w, h))


def compose(frame, offset, scale):
    k = CELL / PREVIEW_H
    pad_x = (CELL - PREVIEW_W * k) * 0.5
    ox, oy = float(offset[0]), float(offset[1])
    sx, sy = float(scale[0]), float(scale[1])
    kx, ky = sx * k, sy * k
    tw = max(1, int(round(frame.width * kx)))
    th = max(1, int(round(frame.height * ky)))
    small = frame.resize((tw, th), Image.LANCZOS)
    card = Image.new('RGBA', (CELL, CELL), (0, 0, 0, 0))
    box = frame.getbbox()
    if box:
        cx, cy = (box[0] + box[2]) * 0.5, (box[1] + box[3]) * 0.5
    else:
        cx, cy = frame.width * 0.5, frame.height * 0.5
    px = int(round(ox * k + pad_x - cx * kx))
    py = int(round(oy * k - cy * ky))
    l, t = max(0, -px), max(0, -py)
    r, b = min(tw, CELL - px), min(th, CELL - py)
    if r > l and b > t:
        card.alpha_composite(small.crop((l, t, r, b)), (px + l, py + t))
    return card


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()

    todo = json.load(open(TODO, encoding='utf-8'))
    pkt = json.load(open(PKT_CFG, encoding='utf-8'))
    existing = load_cards()
    have = {n for n, _, _ in existing}
    targets = [n for n in todo if n not in have]
    print('待合成卡面 %d 株（图集现有 %d 张）' % (len(targets), len(existing)))

    atlas = Image.open(CARD_ATLAS).convert('RGBA')
    n_new = len(targets)
    last_idx = len(existing) + n_new - 1
    need_h = max(atlas.height, (last_idx // COLS + 1) * CELL)
    if need_h > atlas.height:
        grown = Image.new('RGBA', (atlas.width, need_h), (0, 0, 0, 0))
        grown.alpha_composite(atlas)
        atlas = grown
        print('图集扩容 -> %s' % (atlas.size,))

    added, skipped = [], []
    fallback = []
    for name in targets:
        cfg = pkt.get(name) or {}
        offset = cfg.get('packetAnimeOffset') or FALLBACK_OFFSET
        scale = cfg.get('packetAnimeScale') or FALLBACK_SCALE
        if not cfg.get('packetAnimeOffset'):
            fallback.append(name)
        key = name[5:]
        frame = first_frame(key)
        if frame is None and key in FRAME_ALIAS:
            frame = first_frame(FRAME_ALIAS[key])
        if frame is None:
            skipped.append((name, '无 Idle 首帧'))
            continue
        card = compose(frame, offset, scale)
        idx = len(existing) + len(added)
        tx, ty = (idx % COLS) * CELL, (idx // COLS) * CELL
        atlas.paste(Image.new('RGBA', (CELL, CELL), (0, 0, 0, 0)), (tx, ty))
        atlas.alpha_composite(card, (tx, ty))
        added.append((name, tx, ty))

    print('生成 %d 张，跳过 %d 株' % (len(added), len(skipped)))
    for n, why in skipped:
        print('  跳过 %-26s %s' % (n, why))
    if fallback:
        print('  用兜底参数: %d 株' % len(fallback))

    if args.dry_run:
        for n, x, y in added[:10]:
            print('  ', n, x, y)
        return

    if not os.path.isfile(BACKUP):
        shutil.copy2(CARD_ATLAS, BACKUP)
        print('旧图集已备份 ->', BACKUP)

    atlas.save(CARD_ATLAS)
    print('卡片图集 -> %s %s' % (CARD_ATLAS, atlas.size))

    final = list(existing)
    known = {n: i for i, (n, _x, _y) in enumerate(existing)}
    for n, x, y in added:
        if n in known:
            final[known[n]] = (n, x, y)
        else:
            final.append((n, x, y))
    raw = open(CARD_INDEX, 'rb').read()
    nl = '\r\n' if b'\r\n' in raw else '\n'
    lines = ['/* Generated by pvztool.animation.export_plant_cards; original PCK card images. */',
             'typedef struct { const char *name; int x, y; } PlantCardArt;',
             'static const PlantCardArt PLANT_CARD_ART[] = {']
    for n, x, y in final:
        lines.append('    {"%s", %d, %d},' % (n, x, y))
    lines.append('};')
    open(CARD_INDEX, 'w', encoding='utf-8', newline='').write(nl.join(lines) + nl)
    print('卡片索引 -> %s（%d 条）' % (CARD_INDEX, len(final)))


if __name__ == '__main__':
    main()
