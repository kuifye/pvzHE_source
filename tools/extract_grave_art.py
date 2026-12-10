#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v85：用工程自带的 Adobe Animate 烘焙管线导出战场占格障碍的正式帧。

v84 曾误判「战场普通墓碑的位图没随包导出」——其实 .res 里的
Tombstones1..20.png / TombstonesDirt1..20.png 只是 Adobe 的媒体调试名，
真正的像素在 20 层共享图集
.godot/imported/AdobeAnimateVisualTextureArray...s3tc.ctexarray 里，
由 addons/AdobeAnimateEditor/GeneratedAtlas/AdobeAnimateGlobalAtlasManifest.tres
给出 media -> (rect, layer) 映射。所以只要复用
tools/pvztool/animation/anime_extract.py 的解析器，就能把切片烤成 PNG。

输出（两项都入库）：
  assets-src/grave_obstacles.png          2560x256 = 20 列 x 2 行 x 128px
  native/src/rendering/grave_art_cells.h  C 侧格号常量（本脚本生成，勿手改）

格号布局：
  0..19   GraveStoneDefault 的 Idle1..Idle20，原作 20 种随机石碑（自带土堆）
  20..35  orig/td_gravestone.h 的 16 条按序，各自 Animate 角色的 Idle 首帧
  36      破土土垄（主菜单 SelectorScreenGravestone 的土坡裁片）
  37..39  预留

运行： cd <repo> && PYTHONPATH=tools python3 tools/extract_grave_art.py
"""
import os
import sys
import json
import re

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from pvztool.formats.pck_tool import Pck
from pvztool.formats.ctex_dump import decode_ctex
from pvztool.animation.anime_extract import (
    Atlas, GlobalAtlasManifest, find_char_res, export_character,
    DEFAULT_ATLAS, DEFAULT_MANIFEST)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PCK = os.path.join(ROOT, 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
OUT = os.path.join(ROOT, 'assets-src/grave_obstacles.png')
CELLS_H = os.path.join(ROOT, 'native/src/rendering/grave_art_cells.h')
TABLE_H = os.path.join(ROOT, 'native/src/orig/td_gravestone.h')
TMP = os.path.join(ROOT, 'work/grave_anim')

CELL = 128
COLS = 20
ROWS = 2
STONE_VARIANTS = 20
OTHER_BASE = STONE_VARIANTS        # 20
MOUND_CELL = OTHER_BASE + 16       # 36
TOTAL_CELLS = COLS * ROWS          # 40


def table_rows():
    """读数据表 16 条，顺序即格 20..35 的顺序（按 name 升序）。"""
    txt = open(TABLE_H, encoding='utf-8').read()
    found = re.findall(r'\{\s*"([^"]+)"\s*,\s*[\d.]+f\s*,\s*(TD_GRAVE_LOOK_\w+)\s*\}', txt)
    assert len(found) == 16, found
    return found


def ctex(pck, key):
    for e in pck.entries:
        if e['path'].endswith('.ctex') and key in e['path']:
            img, meta = decode_ctex(pck.read(e))
            print('  [ctex] %-40s %dx%d' % (os.path.basename(e['path'])[:40], meta['w'], meta['h']))
            return img.convert('RGBA')
    raise KeyError('ctex not found: ' + key)


def fit(im, box=(120, 114)):
    """按 alpha 去透明边，再等比缩到 box 内。"""
    bb = im.getchannel('A').getbbox()
    if bb:
        im = im.crop(bb)
    w, h = im.size
    s = min(box[0] / float(w), box[1] / float(h))
    return im.resize((max(1, int(w * s)), max(1, int(h * s))), Image.LANCZOS)


def main():
    rows = table_rows()
    pck = Pck(PCK)
    ae = pck.find(DEFAULT_ATLAS)
    me = pck.find(DEFAULT_MANIFEST)
    assert ae and me, 'shared atlas / global manifest missing'
    atlas = Atlas(pck.read(ae))
    manifest = GlobalAtlasManifest(pck.read(me).decode('utf-8', 'replace'))
    print('[atlas] sources=%d media=%d' % (len(manifest.source_keys), len(manifest.media_rects)))

    os.makedirs(TMP, exist_ok=True)
    for name, look in rows:
        e = find_char_res(pck, name)
        assert e, 'no Animate .res for ' + name
        m = export_character(pck, atlas, manifest, e, TMP, False)
        assert m, 'export failed for ' + name

    def mf(char):
        return json.load(open(os.path.join(TMP, char, 'manifest.json'), encoding='utf-8'))

    def frame(char, clip):
        m = mf(char)
        c = m['clips'][clip]
        img = Image.open(os.path.join(TMP, c['strip'])).convert('RGBA')
        return img.crop((0, 0, m['cell_w'], m['cell_h']))

    out = Image.new('RGBA', (CELL * COLS, CELL * ROWS), (0, 0, 0, 0))

    def put(cell, im, pad=4):
        im = fit(im)
        x = (cell % COLS) * CELL + (CELL - im.width) // 2
        y = (cell // COLS) * CELL + CELL - im.height - pad
        out.alpha_composite(im, (x, y))

    # 第一行：普通石碑的 20 种原作外形
    stone = [n for n, _ in rows if n == 'GraveStoneDefault'][0]
    sm = mf(stone)
    idle = sorted([k for k in sm['clips'] if k.startswith('Idle')], key=lambda s: int(s[4:]))
    assert len(idle) == STONE_VARIANTS, idle
    for i, clip in enumerate(idle):
        put(i, frame(stone, clip))

    # 第二行：16 种障碍各自的正式帧（GraveStoneDefault 那格备用，不参与随机）
    for i, (name, look) in enumerate(rows):
        m = mf(name)
        clip = 'Idle' if 'Idle' in m['clips'] else sorted(m['clips'])[0]
        put(OTHER_BASE + i, frame(name, clip))

    # 破口土垄：仍用主菜单原作美术的土坡，横向铺满一格
    soil = ctex(pck, 'SelectorScreenGravestone.png-').crop((0, 420, 420, 560))
    bb = soil.getchannel('A').getbbox()
    if bb:
        soil = soil.crop(bb)
    mound = soil.resize((CELL, 40), Image.LANCZOS)
    out.alpha_composite(mound, ((MOUND_CELL % COLS) * CELL,
                                (MOUND_CELL // COLS) * CELL + CELL - 40))

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    out.save(OUT)
    print('wrote', OUT, out.size, os.path.getsize(OUT), 'bytes')

    idx = {n: i for i, (n, _) in enumerate(rows)}
    hdr = (
        '/* grave_art_cells.h —— 由 tools/extract_grave_art.py 生成，勿手改。\n'
        ' * 图集 assets-src/grave_obstacles.png 的格号布局与 C 侧取图坐标。 */\n'
        '#ifndef GRAVE_ART_CELLS_H\n#define GRAVE_ART_CELLS_H\n\n'
        '#define GRAVE_ART_CELL %d\n'
        '#define GRAVE_ART_COLS %d\n'
        '#define GRAVE_ART_ROWS %d\n'
        '#define GRAVE_ART_STONE_VARIANTS %d\n'
        '#define GRAVE_ART_OTHER_BASE %d\n'
        '#define GRAVE_ART_MOUND_CELL %d\n'
        '#define GRAVE_ART_TOTAL_CELLS %d\n\n'
        '/* variant 无效时按 look 兜底，格号来自 td_gravestone.h 的条序。 */\n'
        '#define GRAVE_ART_FALLBACK_CELL_STONE 0\n'
        '#define GRAVE_ART_FALLBACK_CELL_RUNE %d\n'
        '#define GRAVE_ART_FALLBACK_CELL_CHEST_COIN %d\n'
        '#define GRAVE_ART_FALLBACK_CELL_CHEST_GOLD %d\n\n'
        '#endif\n'
    ) % (CELL, COLS, ROWS, STONE_VARIANTS, OTHER_BASE, MOUND_CELL, TOTAL_CELLS,
         OTHER_BASE + idx['RuneStones'], OTHER_BASE + idx['ChestCoin'],
         OTHER_BASE + idx['ChestCoinGold'])
    with open(CELLS_H, 'w', encoding='utf-8', newline='\n') as f:
        f.write(hdr)
    print('wrote', CELLS_H)


if __name__ == '__main__':
    main()
