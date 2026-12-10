#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""补烘「坚果受伤分阶段贴图」：原作 DamagePoint Damage1 / Damage2。

背景
----
维护者 2026-11-14：「目前所有坚果都缺少不同血量的渲染动画 —— 杂交版里坚果
受伤会变模样，提示你这个坚果少血了」。

原作不是换动画，而是**换媒体贴图**。每株坚果在 pck 里有一组
`<Char>/DamagePoint/Config/<Char>DamagePointDamageN.res`：

    damagePointName        = "Damage1"
    damagePersontage       = 0.666          # 血量比例跌破它就切这一阶
    replaceMediaName       = "Wallnut_body.png"
    replaceMediaTexturePath= res://.../WallnutCracked1.png

也就是「同一份 Idle 时间线，把身体那个 media 换一张裂纹图」，几何完全不变。
实测 Wallnut 图集 rect 100x100、WallnutCracked1.png 也是 100x100，是纯贴图替换。

本工具因此只在**烘焙期**把裂纹图塞进 raster_frame 的 media_override，
产出一份与 Idle 页逐像素同画布、同帧数、同 fps 的备用页：

    plants_anim/<Char>/Damage1__partNNN.png
    plants_anim/<Char>/Damage2__partNNN.png

运行时按 hp/max_hp 切页（PLANT_STATE_DAMAGE1 / _DAMAGE2），状态页机制本来
就要求「与 Idle 同画布」，所以缩放 / 底边锚点 / 尺寸表都不用动。

核心门禁（本工具的价值所在）
----------------------------
**回烘 Idle 首帧 vs 现有 Idle__part000.png 逐像素比对**。只有通过才产出该株的
damage 页 —— 几何算错（场景多节点、宽画布、多株合成）时直接跳过并报告，
绝不会把错位的裂纹贴图装进正式资源。

用法（Python 3.12 + Pillow，PCK 走 pvztool.paths.default_pck()）
    python tools/bake_plant_damage_clips.py --out work/plant-damage-v1
    python tools/bake_plant_damage_clips.py --out work/plant-damage-v1 --install
    python tools/bake_plant_damage_clips.py --out work/plant-damage-v1 --only PlantWallnut

与其它工具的关系
----------------
· `tools/gen_plants_anim.py --force` 会整目录重建计划内角色（`rmtree` + 只拷源页），
  受伤页会被一起清掉；跑过 `--force` 之后必须重跑本工具 `--install`。
  不加 `--force` 时它「内容不同就保留正式源」，受伤页安全。
· `tools/check_plants_anim.py` 已把 `plant_damage_catalog.h` 纳入反向校验，
  声明了却没页面会直接让 `native/build.sh` 失败。
"""
import argparse
import json
import math
import sys
from pathlib import Path

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / 'tools') not in sys.path:
    sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import anime_extract as a                # noqa: E402
from pvztool.animation import plant_char_alias                 # noqa: E402
from pvztool.animation.rebake_plant_giants import scene_nodes   # noqa: E402
from pvztool.formats.ctex_dump import decode_ctex               # noqa: E402
from pvztool.paths import default_pck                           # noqa: E402
import media_replace as M                                       # noqa: E402
from plant_table import parse_plants                            # noqa: E402

ASSETS = ROOT / 'native/assets/game/plants_anim'
HEADER = ROOT / 'native/src/animation/plant_damage_catalog.h'
PLANT_TABLE = ROOT / 'native/src/orig/td_plant.h'
CANVAS_SOURCE = ROOT / 'assets-src/plant_canvas_source.json'

# 与 Idle 页逐像素比对的容差（0..255，逐通道平均绝对差）。
# 实测正常重建 ≈ 0.0；烘焙线换过缩放系数时会到 2~4，这里放到 6 仍能挡住
# 「整帧错位 / 换了画布」这类真正的问题。
IDLE_MATCH_TOL = 6.0

# 阶段 -> 运行时状态号（与 plant_sprite.h 的 PLANT_STATE_DAMAGE1/2 对齐）
STATE_OF_STAGE = {1: 8, 2: 9}


def damage_stages(pck, char):
    """读某角色的 Damage1/Damage2 配置；缺贴图或缺阈值的阶段直接丢掉。"""
    out = []
    tag = '/%s/DamagePoint/Config/' % char
    for e in pck.entries:
        p = e['path']
        if '/Anime/Character/Plant/' not in p or tag not in p or not p.endswith('.res'):
            continue
        try:
            d = a.parse_res(pck.read(e))
        except Exception:
            continue
        nm = d.get('damagePointName') or ''
        if nm not in ('Damage1', 'Damage2'):
            continue
        thr = d.get('damagePersontage')
        media = d.get('replaceMediaName')
        tex = d.get('replaceMediaTexturePath')
        if not media or not tex:
            continue
        # 少数角色（WallnutZ / GarlicBird / Pumpkin 族）的 Damage2 没写百分比 ——
        # .res 只序列化与默认值不同的字段，所以 None = 用原版默认值。
        # 主流写法的 Damage1=0.666 / Damage2=0.333 就是那两个默认值，照抄。
        if thr is None:
            thr = 0.666 if nm == 'Damage1' else 0.333
        if not (0.0 < float(thr) < 1.0):
            continue
        out.append({'stage': int(nm[-1]), 'threshold': float(thr),
                    'media': media, 'texture': tex})
    out.sort(key=lambda s: s['stage'])
    return out


def find_res(pck, char):
    """角色自己的 Animate .res（排除 Config/Packet/Scene/Armor）与场景 .scn。"""
    res = scn = None
    for x in pck.entries:
        p = x['path']
        if p.endswith('/%s.res' % char) and '/adobe_animate/' in p \
                and '/Anime/Character/Plant/' in p \
                and not any(k in p for k in ('/Config/', '/Packet/', '/Scene/', '/Armor/')):
            res = x
        if p.endswith('/%s.scn' % char) and '/Anime/Character/Plant/' in p:
            scn = x
    return res, scn


def idle_cell(char, frames):
    """现有 Idle 首片 -> (cell_w, cell_h, part0)。没有就返回 None。"""
    p0 = ASSETS / char / 'Idle__part000.png'
    if not p0.exists():
        return None
    im = Image.open(p0).convert('RGBA')
    per = min(4, frames)
    if im.width % per or frames <= 0:
        return None
    return im.width // per, im.height, im


def recorded_canvases(char):
    """assets-src/plant_canvas_source.json 记录的源画布候选。

    正式 Idle 页并不都是用「本工具现算的 bbox」烘的：一部分用了这里记录的
    fire canvas（窗口要宽到能装下开火动作），一部分用了 idle source_bounds。
    窗口不同不会移动内容，但会让「按现算 bbox 渲染再拉伸到正式 cell」整体
    错位，所以必须把这些记录当候选逐一试，取与正式首帧最吻合的那个。
    """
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
    hist = diff.split()[3].histogram()          # 只看 alpha 差太弱，下面用全通道
    total = 0
    n = 0
    for ch in diff.split():
        h = ch.histogram()
        total += sum(i * c for i, c in enumerate(h))
        n += sum(h)
    return total / max(1, n)


def bake_char(pck, atlas, manifest, char, frames, fps, stages, outdir):
    """产出 <outdir>/plants_anim/<Char>/DamageN__partNNN.png；返回 catalog 行。"""
    res, scn = find_res(pck, char)
    if res is None or scn is None:
        return None, 'no .res/.scn'
    nodes = scene_nodes(pck.read(scn))
    if len(nodes) != 1:
        return None, 'multi-node scene (%d)' % len(nodes)
    props = a.parse_res(pck.read(res))
    clips = a.get_clips(props)
    clip = next((n for n in ('Idle', 'Idle1') if n in clips), None)
    if not clip:
        return None, 'no Idle clip'
    cell = idle_cell(char, frames)
    if cell is None:
        return None, 'no Idle__part000.png'
    cell_w, cell_h, part0 = cell
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = a.detect_fill_media(atlas, rects, pages)
    ld = props['layerDictionary']
    ld = ld.get('__dict__', ld)
    layers = {str(k).strip('"'): int(v) for k, v in ld.items()}
    hidden = {layers[k.split('/', 2)[-1]] for k, v in nodes[0][1].items()
              if k.startswith('Animation/LayerVisible/') and not v
              and k.split('/', 2)[-1] in layers}
    f0, f1 = clips[clip]
    count = f1 - f0 + 1
    if count != frames:
        return None, 'frame count %d != idle catalog %d' % (count, frames)
    boxes = [a.slice_bbox(props, f, rects, pages, skip, drop_layers=hidden)
             for f in range(f0, f1 + 1)]
    boxes = [b for b in boxes if b[0] < 1e17]
    if not boxes:
        return None, 'empty bbox'
    ox = math.floor(min(b[0] for b in boxes)) - 1
    oy = math.floor(min(b[1] for b in boxes)) - 1
    width = math.ceil(max(b[2] for b in boxes)) - ox + 1
    height = math.ceil(max(b[3] for b in boxes)) - oy + 1

    # 候选几何：记录画布优先（精确同尺寸时无需重采样），再退回现算 bbox。
    cands = []
    for c in recorded_canvases(char):
        cands.append(('recorded %dx%d' % (c[2], c[3]), c))
    cands.append(('bbox %dx%d' % (width, height), (ox, oy, width, height)))

    # 门禁：无替换图重建 Idle 首帧，与正式页首帧比对，取最吻合的候选。
    ref = part0.crop((0, 0, cell_w, cell_h))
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

    md = props.get('mediaDictionary')
    md = md.get('__dict__', md)
    media_ids = {}
    for k, v in (md or {}).items():
        media_ids.setdefault(str(k).strip('"'), int(v))

    rows = []
    for st in stages:
        mid = media_ids.get(st['media'])
        if mid is None:
            rows.append({'stage': st['stage'], 'skip': 'media %s not in mediaDictionary' % st['media']})
            continue
        imgs = M.load_override_images(pck, {st['media']: st['texture']}, decode_ctex)
        img = imgs.get(st['media'])
        if img is None:
            rows.append({'stage': st['stage'], 'skip': 'texture decode failed'})
            continue
        target = ROOT / 'native/assets/game/plants_anim' / char
        dstdir = Path(outdir) / 'plants_anim' / char
        dstdir.mkdir(parents=True, exist_ok=True)
        clip_name = 'Damage%d' % st['stage']
        frames_out = []
        for f in range(f0, f1 + 1):
            im = a.raster_frame(props, atlas, f, rects, pages, ox, oy, width, height,
                                skip, drop_layers=hidden, media_override={mid: img})
            if im is None:
                frames_out = []
                break
            if im.size != (cell_w, cell_h):
                im = im.resize((cell_w, cell_h), Image.LANCZOS)
            frames_out.append(im)
        if not frames_out:
            rows.append({'stage': st['stage'], 'skip': 'raster empty'})
            continue
        for first in range(0, len(frames_out), 4):
            strip = a.make_strip(frames_out[first:first + 4])
            strip.save(dstdir / ('%s__part%03d.png' % (clip_name, first // 4)))
        rows.append({'stage': st['stage'], 'threshold': st['threshold'],
                     'path': 'plants_anim/%s/%s.png' % (char, clip_name),
                     'frames': len(frames_out), 'fps': fps,
                     'media': st['media'], 'texture': st['texture'].rsplit('/', 1)[-1],
                     'bytes_on_disk': True, 'target': str(target)})
    return {'char': char, 'plant': None, 'cell': [cell_w, cell_h],
            'source_bounds': [ox, oy, width, height], 'stages': rows,
            'idle_match': round(d, 3)}, None


def emit_header(entries, path):
    lines = ['/* Generated by tools/bake_plant_damage_clips.py -- DO NOT EDIT BY HAND.',
             ' *',
             ' * 坚果受伤分阶段贴图（原作 DamagePoint Damage1/Damage2）。',
             ' * 不是新动画：同一条 Idle 时间线，身体 media 换成裂纹图，',
             ' * 因此与 Idle 页同画布、同帧数、同 fps，缩放与锚点都不用动。',
             ' * 运行时按 hp/max_hp 跌破 threshold 切到 PLANT_STATE_DAMAGE1/2，',
             ' * 见 plant_sprite.c::state_clip_of() 与 battle_render.c::plant_render_state()。',
             ' */',
             '#ifndef PLANT_DAMAGE_CATALOG_H',
             '#define PLANT_DAMAGE_CATALOG_H',
             '',
             '#if PLANT_STATE_ENABLE',
             'typedef struct {',
             '    const char *name;',
             '    float damage1;   /* 0 = 没有这一阶 */',
             '    float damage2;',
             '} PlantDamageThreshold;',
             '',
             'static const PlantDamageThreshold PLANT_DAMAGE_THRESHOLDS[] = {']
    by_plant = {}
    for e in entries:
        for st in e['stages']:
            if 'skip' in st:
                continue
            by_plant.setdefault(e['plant'], {})[st['stage']] = st['threshold']
    for plant in sorted(by_plant):
        th = by_plant[plant]
        lines.append('    {"%s", %.4ff, %.4ff},'
                     % (plant, th.get(1, 0.0), th.get(2, 0.0)))
    lines += ['};',
              '',
              'static const PlantStateClip PLANT_DAMAGE_CLIPS[] = {']
    for e in entries:
        for st in e['stages']:
            if 'skip' in st:
                continue
            lines.append('    {"%s", %d, "%s", %d, %.6ff, 1},'
                         % (e['plant'], STATE_OF_STAGE[st['stage']], st['path'],
                            st['frames'], st['fps']))
    lines += ['};',
              '',
              '#define PLANT_DAMAGE_THRESHOLD_COUNT ((int)(sizeof(PLANT_DAMAGE_THRESHOLDS)/sizeof(PLANT_DAMAGE_THRESHOLDS[0])))',
              '#define PLANT_DAMAGE_CLIP_COUNT ((int)(sizeof(PLANT_DAMAGE_CLIPS)/sizeof(PLANT_DAMAGE_CLIPS[0])))',
              '#else',
              '#define PLANT_DAMAGE_THRESHOLD_COUNT 0',
              '#define PLANT_DAMAGE_CLIP_COUNT 0',
              '#endif',
              '#endif',
              '']
    path.write_text('\n'.join(lines), encoding='utf-8')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--pck', default=str(default_pck()))
    ap.add_argument('--definitions', default=str(PLANT_TABLE))
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--install', action='store_true',
                    help='把产物写进 native/assets 与 native/src/animation/plant_damage_catalog.h')
    ap.add_argument('--only', default='', help='逗号分隔的 PlantXxx')
    args = ap.parse_args()

    only = {s.strip() for s in args.only.split(',') if s.strip()}
    args.out.mkdir(parents=True, exist_ok=True)
    pck = a.Pck(args.pck)
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    manifest = a.GlobalAtlasManifest(
        pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    # 只做「坚果类」（physiqueTypeFlags & 1，与 export_nut_bandage.py 同一判据），
    # 且排除 SURROUND 护盾壳（gridMask 0x80）—— 那类的前后层是两套独立页，
    # 换 body media 会只换掉前壳，观感是错的。
    plants = []
    for row in parse_plants(args.definitions):
        if not row['physiqueTypeFlags'] & 1:
            continue
        if row['gridMask'] & 0x80:
            continue
        plants.append(row)
    print('[damage] 坚果类候选 %d 株' % len(plants))

    entries, skipped = [], {}
    for row in plants:
        plant = row['name']
        if only and plant not in only:
            continue
        char = plant_char_alias.resolve(plant[5:])
        stages = damage_stages(pck, char)
        if not stages:
            skipped[plant] = 'no Damage1/2 config with texture'
            continue
        cell = None
        frames = fps = None
        p0 = ASSETS / char / 'Idle__part000.png'
        if not p0.exists():
            skipped[plant] = 'no baked Idle page'
            continue
        # 帧数与 fps 取自正式 idle 表（生成物），保证与 Idle 页完全同源。
        text = (ROOT / 'native/src/animation/plant_idle_catalog.h').read_text(encoding='utf-8')
        import re
        m = re.search(r'\{"%s", "plants_anim/[^"]+", (\d+), ([0-9.]+)f\}' % plant, text)
        if not m:
            skipped[plant] = 'not in plant_idle_catalog.h'
            continue
        frames, fps = int(m.group(1)), float(m.group(2))
        info, err = bake_char(pck, atlas, manifest, char, frames, fps, stages, args.out)
        if info is None:
            skipped[plant] = err
            continue
        info['plant'] = plant
        entries.append(info)
        ok = [s for s in info['stages'] if 'skip' not in s]
        print('  %-22s %-12s cell=%s idle_diff=%.2f stages=%s'
              % (plant, char, info['cell'], info['idle_match'],
                 ','.join('%d:%s' % (s['stage'], s['texture']) for s in ok)))

    (args.out / 'damage_catalog.json').write_text(
        json.dumps({'done': entries, 'skipped': skipped}, ensure_ascii=False, indent=2),
        encoding='utf-8')
    emit_header(entries, args.out / 'plant_damage_catalog.h')
    print('[damage] ok=%d skip=%d' % (len(entries), len(skipped)))
    for k, v in sorted(skipped.items()):
        print('  skip %-24s %s' % (k, v))

    if args.install:
        for e in entries:
            src = args.out / 'plants_anim' / e['char']
            dst = ASSETS / e['char']
            dst.mkdir(parents=True, exist_ok=True)
            for f in sorted(src.glob('Damage*__part*.png')):
                (dst / f.name).write_bytes(f.read_bytes())
            print('  install %s' % dst)
        HEADER.write_bytes((args.out / 'plant_damage_catalog.h').read_bytes())
        print('  install %s' % HEADER)
    else:
        print('[damage] 未安装（加 --install 写入正式资源）')
    return 0


if __name__ == '__main__':
    sys.exit(main())
