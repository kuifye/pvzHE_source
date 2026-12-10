#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""补烘「保护伞挡下东西时的 Block 动画」。

背景
----
维护者 2026-11-15：「咖啡伞动画接上了吗？」审计发现移植版所有伞只有 Idle，
`Block` 剪辑从来没烘过 —— 而 pck 里七株伞**全都有** `Block`（咖啡伞/坚果保护伞/
杨桃保护伞/伞叶/叶子高坚果/火炬保护伞 13 帧、海叶伞 13 帧）：

    Coffeeleaf / Nutleaf / Starleaf / Umbrellaleaf / UmbrellaTorch  Block = [15,27]
    TallnutUmbrella                                               Block = [17,29]
    Sealeaf                                                       Block = [89,101]

原作 `TowerDefensePlantCoffeeleaf.cs:67` 在 BlockComponent.OnBlock 里
`SetAnimation("Block", loop:false, 0.1)`，播完在 AnimeCompleted 里复位 —— 就是
「伞被砸了一下、抖一下」的一次性动作，没有玩法事件、没有贴图替换。

本工具把它烘成与 Idle 页**完全同画布**的动作页：

    plants_anim/<Char>/Block__partNNN.png

运行时走 `PLANT_VISUAL_BLOCK`（一次性动作），由 battle 侧在蹦极落地 / 抛射弹
落地 / BOSS 导弹被挡下时挂到那一株伞上。

核心门禁
--------
回烘 Idle 首帧 vs 现有 `Idle__part000.png` 逐像素比对（同 v284 的受伤页）。
只有通过才产出该株的 Block 页 —— 几何算错时直接跳过并报告，不会把错位贴图
装进正式资源。画布候选**只取 Idle 自己的 bbox / 记录画布**，不并入 Block 的
bbox：动作页一旦比 Idle 页宽，切页瞬间整株会平移缩放。

用法（Python 3.12 + Pillow，在编译机上跑）
    python3 tools/bake_plant_umbrella_block.py --out work/plant-block-v1
    python3 tools/bake_plant_umbrella_block.py --out work/plant-block-v1 --install
"""
import argparse
import json
import math
import re
import sys
from pathlib import Path

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / 'tools') not in sys.path:
    sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import anime_extract as a                # noqa: E402
from pvztool.animation import plant_char_alias                 # noqa: E402
from pvztool.animation.rebake_plant_giants import scene_nodes   # noqa: E402
from pvztool.paths import default_pck                           # noqa: E402
from plant_table import parse_plants                            # noqa: E402

ASSETS = ROOT / 'native/assets/game/plants_anim'
HEADER = ROOT / 'native/src/animation/plant_block_catalog.h'
GEOM_HEADER = ROOT / 'native/src/animation/plant_block_geom.h'
IDLE_CATALOG = ROOT / 'native/src/animation/plant_idle_catalog.h'
PLANT_TABLE = ROOT / 'native/src/orig/td_plant.h'
CANVAS_SOURCE = ROOT / 'assets-src/plant_canvas_source.json'

IDLE_MATCH_TOL = 6.0
CLIP = 'Block'

# 与 battle_umbrella.h::battle_umbrella_name() 对应。
# v305 做维护者点名的咖啡伞（PlantCoffeeleaf）；v306 增加杨桃保护伞
# （PlantStarleaf，「还有一个杨桃保护伞」）。
# 其余五株同样有 Block 剪辑、同一套烘法，但每株的宽画布页约 7 MB 纹理，
# 七株一起上会吃掉 50 MB 显存 —— 等维护者确认观感后按需逐个加进来。
UMBRELLA_PLANTS = ('PlantCoffeeleaf', 'PlantStarleaf')


def recorded_canvases(char):
    out = []
    if not CANVAS_SOURCE.exists():
        return out
    try:
        data = json.loads(CANVAS_SOURCE.read_text(encoding='utf-8'))
    except Exception:
        return out
    for sec, w_key in (('fire', 'canvas'), ('idle', 'source_bounds')):
        for e in data.get(sec, []) or []:
            who = e.get('character') or e.get('name')
            box = e.get(w_key)
            if who != char or not box or len(box) != 4:
                continue
            out.append(tuple(int(round(v)) for v in box))
    return out


def mean_abs_diff(a_img, b_img):
    if a_img.size != b_img.size:
        return 255.0
    diff = ImageChops.difference(a_img.convert('RGBA'), b_img.convert('RGBA'))
    total = 0
    n = 0
    for ch in diff.split():
        h = ch.histogram()
        total += sum(i * c for i, c in enumerate(h))
        n += sum(h)
    return total / max(1, n)


def bake_char(pck, atlas, manifest, char, idle_frames, fps, outdir):
    res = scn = None
    for x in pck.entries:
        p = x['path']
        if p.endswith('/%s.res' % char) and '/adobe_animate/' in p \
                and '/Anime/Character/Plant/' in p \
                and not any(k in p for k in ('/Config/', '/Packet/', '/Scene/', '/Armor/')):
            res = x
        if p.endswith('/%s.scn' % char) and '/Anime/Character/Plant/' in p:
            scn = x
    if res is None or scn is None:
        return None, 'no .res/.scn'
    nodes = scene_nodes(pck.read(scn))
    if len(nodes) != 1:
        return None, 'multi-node scene (%d)' % len(nodes)

    props = a.parse_res(pck.read(res))
    clips = a.get_clips(props)
    if CLIP not in clips or 'Idle' not in clips:
        return None, 'no Block/Idle clip'
    b0, b1 = clips[CLIP]
    block_frames = b1 - b0 + 1

    p0 = ASSETS / char / 'Idle__part000.png'
    if not p0.exists():
        return None, 'no Idle__part000.png'
    im0 = Image.open(p0).convert('RGBA')
    per = min(4, idle_frames)
    if idle_frames <= 0 or im0.width % per:
        return None, 'bad Idle page width'
    cell_w, cell_h = im0.width // per, im0.height
    ref = im0.crop((0, 0, cell_w, cell_h))

    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = a.detect_fill_media(atlas, rects, pages)
    ld = props['layerDictionary']
    ld = ld.get('__dict__', ld)
    layers = {str(k).strip('"'): int(v) for k, v in ld.items()}
    hidden = {layers[k.split('/', 2)[-1]] for k, v in nodes[0][1].items()
              if k.startswith('Animation/LayerVisible/') and not v
              and k.split('/', 2)[-1] in layers}

    # 画布候选只用 Idle 自己的几何 —— 动作页必须与待机页同画布。
    f0, f1 = clips['Idle']
    if f1 - f0 + 1 != idle_frames:
        return None, 'idle frame count %d != %d' % (f1 - f0 + 1, idle_frames)
    boxes = [a.slice_bbox(props, f, rects, pages, skip, drop_layers=hidden)
             for f in range(f0, f1 + 1)]
    boxes = [b for b in boxes if b[0] < 1e17]
    if not boxes:
        return None, 'empty bbox'
    ox0 = math.floor(min(b[0] for b in boxes)) - 1
    oy0 = math.floor(min(b[1] for b in boxes)) - 1
    w0 = math.ceil(max(b[2] for b in boxes)) - ox0 + 1
    h0 = math.ceil(max(b[3] for b in boxes)) - oy0 + 1

    cands = [('recorded %dx%d' % (c[2], c[3]), c) for c in recorded_canvases(char)]
    cands.append(('bbox %dx%d' % (w0, h0), (ox0, oy0, w0, h0)))

    best = None
    for label, (cx, cy, cw_, ch_) in cands:
        probe = a.raster_frame(props, atlas, f0, rects, pages, cx, cy, cw_, ch_,
                               skip, drop_layers=hidden)
        if probe is None:
            continue
        if probe.size != (cell_w, cell_h):
            probe = probe.resize((cell_w, cell_h), Image.LANCZOS)
        d = mean_abs_diff(ref, probe)
        if best is None or d < best[0]:
            best = (d, label, (cx, cy, cw_, ch_))
    if best is None:
        return None, 'raster failed'
    d, geom_label, (ox, oy, width, height) = best
    if d > IDLE_MATCH_TOL:
        return None, 'idle mismatch %.2f (%s, cell %dx%d)' % (d, geom_label, cell_w, cell_h)

    # v305 关键：伞的 Block 是「伞盖张开」—— 咖啡伞 Block 帧的舞台包围盒
    # 320x309，是 Idle 画布（99x125）的三倍多。硬塞进 Idle 画布只会渲出
    # 一片被裁切的巨叶特写（v305 第一版就是这个坑）。
    # 解法（与三叶大嘴花宽画布页同一套）：画布取「Idle 画布 ∪ Block 包围盒」，
    # 并记录 Idle 画布在其中的偏移，运行时由 plant_sprite.c 用 Idle 画布高
    # 做缩放基准并补偏移 —— 第一帧与待机完全重合，后续帧张开溢出到相邻格，
    # 正是「伞撑开挡下」的原作观感。
    bb = [a.slice_bbox(props, f, rects, pages, skip, drop_layers=hidden)
          for f in range(b0, b1 + 1)]
    bb = [b for b in bb if b[0] < 1e17]
    if not bb:
        return None, 'empty Block bbox'
    ux = math.floor(min(ox, min(b[0] for b in bb)))
    uy = math.floor(min(oy, min(b[1] for b in bb)))
    uw = math.ceil(max(ox + width, max(b[2] for b in bb))) - ux
    uh = math.ceil(max(oy + height, max(b[3] for b in bb))) - uy
    idle_l, idle_t = ox - ux, oy - uy
    ox, oy, width, height = ux, uy, uw, uh

    frames_out = []
    for f in range(b0, b1 + 1):
        im = a.raster_frame(props, atlas, f, rects, pages, ox, oy, width, height,
                            skip, drop_layers=hidden)
        if im is None:
            return None, 'raster empty at frame %d' % f
        frames_out.append(im)

    dstdir = Path(outdir) / 'plants_anim' / char
    dstdir.mkdir(parents=True, exist_ok=True)
    for first in range(0, len(frames_out), 4):
        strip = a.make_strip(frames_out[first:first + 4])
        strip.save(dstdir / ('%s__part%03d.png' % (CLIP, first // 4)))

    return {'char': char, 'cell': [width, height],
            'idle_cell': [cell_w, cell_h],
            'idle_off': [idle_l, idle_t],
            'source_bounds': [ox, oy, width, height],
            'frames': len(frames_out), 'fps': fps,
            'path': 'plants_anim/%s/%s.png' % (char, CLIP),
            'idle_match': round(d, 3), 'parts': (len(frames_out) + 3) // 4}, None


def emit_header(entries, path, geom_path):
    lines = ['/* Generated by tools/bake_plant_umbrella_block.py -- DO NOT EDIT BY HAND.',
             ' *',
             ' * 保护伞的 Block 一次性动作（原作 BlockComponent.OnBlock ->',
             ' * SetAnimation("Block", loop=false)）。伞盖在剪辑里从 1 倍撑到约 3 倍，',
             ' * 所以要宽画布：页 = Idle 画布 ∪ Block 包围盒。',
             ' * 这里只有 profiles[] 的条目；几何在 plant_block_geom.h。',
             ' */',
             '#ifndef PLANT_BLOCK_CATALOG_H',
             '#define PLANT_BLOCK_CATALOG_H',
             '',
             '/* 追加进 plant_visual_action.c 的 profiles[]。 */']
    for e in entries:
        lines.append('    {"%s", "%s", PLANT_VISUAL_BLOCK, %d, 0, %.6ff},'
                     % (e['plant'], e['path'], e['frames'], e['fps']))
    lines += ['',
              '#endif',
              '']
    path.write_text('\n'.join(lines), encoding='utf-8')

    g = ['/* Generated by tools/bake_plant_umbrella_block.py -- DO NOT EDIT BY HAND.',
         ' *',
         ' * Block 动作页的宽画布几何：idle_l / idle_t = Idle 画布在本页内的左上偏移。',
         ' * plant_sprite.c 用 idle_h 做缩放基准、按偏移补 draw_cx / draw_top，',
         ' * 使 Block 第一帧与待机页逐像素重合，后续帧撑开溢出到相邻格。',
         ' */',
         '#ifndef PLANT_BLOCK_GEOM_H',
         '#define PLANT_BLOCK_GEOM_H',
         '',
         'typedef struct {',
         '    const char *name;',
         '    int w, h;                 /* 本页每帧尺寸 */',
         '    int idle_l, idle_t;       /* Idle 画布左上角在本页内的偏移 */',
         '    int idle_w, idle_h;       /* Idle 页每帧尺寸 */',
         '} PlantBlockGeom;',
         '',
         'static const PlantBlockGeom PLANT_BLOCK_GEOMS[] = {']
    for e in entries:
        g.append('    {"%s", %d, %d, %d, %d, %d, %d},'
                 % (e['plant'], e['cell'][0], e['cell'][1],
                    e['idle_off'][0], e['idle_off'][1],
                    e['idle_cell'][0], e['idle_cell'][1]))
    g += ['};',
          '',
          '#endif',
          '']
    geom_path.write_text('\n'.join(g), encoding='utf-8')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pck', default=str(default_pck()))
    ap.add_argument('--definitions', default=str(PLANT_TABLE))
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--install', action='store_true',
                    help='写进 native/assets 与 native/src/animation/plant_block_catalog.h')
    ap.add_argument('--only', default='', help='逗号分隔的 PlantXxx')
    args = ap.parse_args()

    only = {s.strip() for s in args.only.split(',') if s.strip()}
    args.out.mkdir(parents=True, exist_ok=True)
    pck = a.Pck(args.pck)
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(
        pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    idle_text = IDLE_CATALOG.read_text(encoding='utf-8')
    rows = {r['name']: r for r in parse_plants(args.definitions)}

    entries, skipped = [], {}
    for plant in UMBRELLA_PLANTS:
        if only and plant not in only:
            continue
        if plant not in rows:
            skipped[plant] = 'not in td_plant.h'
            continue
        char = plant_char_alias.resolve(plant[5:])
        m = re.search(r'\{"%s", "plants_anim/[^"]+", (\d+), ([0-9.]+)f\}' % plant, idle_text)
        if not m:
            skipped[plant] = 'not in plant_idle_catalog.h'
            continue
        idle_frames, fps = int(m.group(1)), float(m.group(2))
        info, err = bake_char(pck, atlas, manifest, char, idle_frames, fps, args.out)
        if info is None:
            skipped[plant] = err
            continue
        info['plant'] = plant
        entries.append(info)
        print('  %-24s %-18s cell=%s frames=%d parts=%d idle_diff=%.2f'
              % (plant, char, info['cell'], info['frames'], info['parts'], info['idle_match']))

    (args.out / 'block_catalog.json').write_text(
        json.dumps({'done': entries, 'skipped': skipped}, ensure_ascii=False, indent=2),
        encoding='utf-8')
    emit_header(entries, args.out / 'plant_block_catalog.h', args.out / 'plant_block_geom.h')
    print('[block] ok=%d skip=%d' % (len(entries), len(skipped)))
    for k, v in sorted(skipped.items()):
        print('  skip %-24s %s' % (k, v))

    if args.install:
        for e in entries:
            src = args.out / 'plants_anim' / e['char']
            dst = ASSETS / e['char']
            dst.mkdir(parents=True, exist_ok=True)
            for f in sorted(src.glob('%s__part*.png' % CLIP)):
                (dst / f.name).write_bytes(f.read_bytes())
            print('  install %s' % dst)
        HEADER.write_bytes((args.out / 'plant_block_catalog.h').read_bytes())
        print('  install %s' % HEADER)
        GEOM_HEADER.write_bytes((args.out / 'plant_block_geom.h').read_bytes())
        print('  install %s' % GEOM_HEADER)
    else:
        print('[block] 未安装（加 --install 写入正式资源）')
    return 0


if __name__ == '__main__':
    sys.exit(main())
