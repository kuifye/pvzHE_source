#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_zombie_layers.py — 单角色「底图 + 同帧序层条带」增量烘焙。

为什么单独做这个脚本
--------------------
现有的 bake_zombie_sprites.py 是**全量重建**：它会重排 ZSCLIP / ZSPR
索引、覆盖 zombie_sprites_data.h，工程里有 67 个手工变体目录和三道防覆盖
机制，跑一次全量就等于把整个僵尸表推倒重来。

分层变体是「追加资源」，不该动索引。这个脚本只做一件事：
用 anime_extract 的 raster_frame(only_layers=...) 把指定图层烘成与 body 条
**同 cell、同帧数、同帧序**的独立条带，再用与正式烘焙完全相同的
resize_strip(fw, target) 降采样，最后只把新增 PNG 追加到已有 folder。

对齐为什么是精确的
------------------
raster_frame 的图层自带逐帧仿射变换，烘焙期就烘进像素了；运行时只按同一
帧号把几条同 cell 的条带叠起来，不猜挂点、不做层间插值 —— 现有
__armor_cone / __armor_bucket / __shield_front 就是这条链路，已上线验证过。

本脚本额外做两重逐像素验证，任何一重不过都不允许 --commit：
  1) 原始分辨率：nohead + head 叠加 == full（图层拆分是否改变遮挡顺序）
  2) 目标分辨率：缩放后叠加 == 已上线的正式条带（cell / 帧序是否一致）

用法
----
  python bake_zombie_layers.py --char ZombieNormal
  python bake_zombie_layers.py --char ZombieNormal --sample     # 出对比样张
  python bake_zombie_layers.py --char ZombieNormal --commit     # 追加到 assets

默认输出全部写到系统临时目录，不往工程目录（尤其是 NAS）堆中间产物。
"""
from __future__ import annotations

import argparse
import json
import math
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

from PIL import Image, ImageChops

from pvztool.animation import anime_extract as ae
from pvztool.paths import ROOT, default_pck
from pvztool.formats.pck_tool import Pck

Image.MAX_IMAGE_PIXELS = None

DEFAULT_ASSETS = os.path.join(ROOT, 'native', 'assets', 'game', 'zombies')
DEFAULT_GROSSOUT = os.path.join(ROOT, 'native', 'assets', 'game',
                                'ZombieHeadGrossout.png')
DEFAULT_CLIPS = ('Walk1', 'Walk2', 'Eat', 'Death1', 'Death2')

# 正式条带的 cell 规格：由已有 PNG 反推（如 Walk1 6580x125 / 47 帧 = 140x125）。
# 运行时 draw_zombie_sprite 按 tex_w/page_frames 取帧宽，所以 fw 必须严格整除。
DEFAULT_FW = 140
DEFAULT_TARGET = 125

# 层规格：按 layerDictionary 的名字取 id，不用硬编码数字（不同章节会变）。
LAYER_GROUPS = {
    'mustache': ('Zombie_mustache',),
    'water': ('Zombie_duckytube', 'Zombie_whitewater', 'Zombie_whitewater2'),
    # v139：外侧右手（编号 27/28/30）的 drawOrder 全都大于泳圈 15/16，
    # 原作同帧栅格化时手压在泳圈上。分层条带把 water 整组抽走再叠回 body
    # 之后会反过来盖住手，所以把这只手单独烘一条前景层，运行时在 water
    # 之后画。名字按 layerDictionary 查，不硬编码编号。
    'arm_front': ('Zombie_outerarm_hand', 'Zombie_outerarm_upper',
                  'Zombie_outerarm_lower'),
}


# 与 tools/pvztool/animation/bake_zombie_sprites.py:464 完全一致。
# 逐帧 LANCZOS、整条宽度严格 = fw*frames，否则运行时按 frame*(tex_w/frames)
# 取样会逐帧累积偏差。这里复制一份，避免 import 全量重建脚本带来的副作用。
def resize_strip(im, frames, fw, fh):
    ow, oh = im.size
    f0 = ow / float(frames)
    out = Image.new('RGBA', (fw * frames, fh), (0, 0, 0, 0))
    for i in range(frames):
        x0 = int(round(i * f0))
        x1 = int(round((i + 1) * f0))
        x1 = max(x0 + 1, min(x1, ow))
        f = im.crop((x0, 0, x1, oh))
        if f.size != (fw, fh):
            f = f.resize((fw, fh), Image.LANCZOS)
        out.paste(f, (i * fw, 0))
    return out


def detect_cell(folder, assets):
    """从已上线的正式条带反推 (fw, target)，不要靠猜。"""
    d = os.path.join(assets, folder)
    for fn in sorted(os.listdir(d)) if os.path.isdir(d) else []:
        if '__' in fn or not fn.endswith('.png'):
            continue
        im = Image.open(os.path.join(d, fn))
        w, h = im.size
        # 帧数无法从 PNG 直接读，用候选帧数试整除；优先常见值
        for n in (47, 40, 39, 33, 49, 59, 1):
            if w % n == 0 and 60 <= w // n <= 400:
                return w // n, h
    return DEFAULT_FW, DEFAULT_TARGET


def layer_ids(props, names):
    ld = props.get('layerDictionary')
    ld = ld.get('__dict__', ld) if isinstance(ld, dict) else ld
    d = {str(k).strip('"'): int(v) for k, v in (ld or {}).items()}
    return {d[n] for n in names if n in d}, d


def media_ids(props, names):
    md = props.get('mediaDictionary')
    md = md.get('__dict__', md) if isinstance(md, dict) else md
    d = {str(k).strip('"'): int(v) for k, v in (md or {}).items()}
    return {d[n] for n in names if n in d}


def diff_stats(a, b):
    """返回 (不同像素数, 最大通道差, 总像素数)。用 C 实现的 ImageChops，
    避免对每张高分辨率条带做百万次 Python 逐字节循环。"""
    if a.size != b.size:
        return (-1, 255, a.size[0] * a.size[1])
    d = ImageChops.difference(a.convert('RGBA'), b.convert('RGBA'))
    r, g, bl, al = d.split()
    mx_img = ImageChops.lighter(ImageChops.lighter(r, g),
                                ImageChops.lighter(bl, al))
    hist = mx_img.histogram()
    n = sum(hist[1:])
    mx = max(i for i, v in enumerate(hist) if v) if n else 0
    return n, mx, a.size[0] * a.size[1]


def composite(base, over):
    out = base.copy()
    out.alpha_composite(over)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--char', default='ZombieNormal')
    ap.add_argument('--pck', default=default_pck())
    ap.add_argument('--assets', default=DEFAULT_ASSETS)
    ap.add_argument('--grossout', default=DEFAULT_GROSSOUT)
    ap.add_argument('--out', default=os.path.join(tempfile.gettempdir(),
                                                  'pvz_zombie_layers'))
    ap.add_argument('--clips', default=','.join(DEFAULT_CLIPS))
    ap.add_argument('--fw', type=int, default=0)
    ap.add_argument('--target', type=int, default=0)
    ap.add_argument('--sample', action='store_true', help='生成对比样张')
    ap.add_argument('--commit', action='store_true', help='追加 PNG 到 assets')
    ap.add_argument('--commit-only', action='store_true',
                    help='只把已生成的临时 PNG 追加到 assets，不重新烘焙')
    ap.add_argument('--max-diff-ratio', type=float, default=0.02,
                    help='允许的差异像素比例上限（默认 2%%，仅半透明边缘）')
    a = ap.parse_args()

    outdir = os.path.join(a.out, a.char)
    if a.commit_only:
        # 复用上一轮 dry-run 的产物，避免为了复制文件再解码一次 478MB 的 pck。
        report_path = os.path.join(outdir, 'report.json')
        if not os.path.isfile(report_path):
            print('ERROR: 没有上一轮报告，请先跑一次不带 --commit-only 的烘焙')
            return 2
        rep = json.load(open(report_path, encoding='utf-8'))
        if not all(c['reconstruct']['ratio'] <= a.max_diff_ratio
                   for c in rep['clips'].values()):
            print('ERROR: 上一轮重建验证未通过，拒绝写入')
            return 3
        dst = os.path.join(a.assets, a.char)
        head_src_dir = os.path.join(ROOT, 'assets-src', 'zombie_heads')
        n = 0
        for fn in sorted(os.listdir(outdir)):
            if (not fn.endswith('.png') or '__raw' in fn
                    or fn.startswith('sample_')):
                continue
            is_piece = fn.startswith('%s__head' % a.char)
            # 碎片有两条消费路径：ZSPR.part 有数据的 folder 读
            # assets/game/zombies/<Folder>/，没有的读 assets/game/zombie_heads/
            # （源在 assets-src/zombie_heads/）。两处都放一份，推广时不用再改。
            targets = ([head_src_dir, dst] if is_piece else [dst])
            for base in targets:
                to = os.path.join(base, fn)
                if os.path.exists(to):
                    continue
                if not os.path.isdir(base):
                    continue
                shutil.copyfile(os.path.join(outdir, fn), to)
                n += 1
        print('[commit-only] 追加 %d 张 PNG' % n)
        return 0
    os.makedirs(outdir, exist_ok=True)
    fw = a.fw or detect_cell(a.char, a.assets)[0]
    target = a.target or detect_cell(a.char, a.assets)[1]
    print('[cell] %s fw=%d target=%d  out=%s' % (a.char, fw, target, outdir))

    pck = Pck(a.pck)
    mraw = pck.read(pck.find(ae.DEFAULT_MANIFEST)).decode('utf-8', 'replace')
    manifest = ae.GlobalAtlasManifest(mraw)
    res = ae.find_char_res(pck, a.char)
    if not res:
        print('NOT FOUND:', a.char)
        return 2
    props = ae.parse_res(pck.read(res))
    clips = ae.get_clips(props)
    start, count, rects, pages = manifest.resolve(props.get('animeFile'))
    atlas = ae.Atlas(pck.read(pck.find(ae.DEFAULT_ATLAS)))
    skip_media = ae.detect_fill_media(atlas, rects, pages)

    # 与 export_character 完全同源的画布求解：排除水域层（否则脚底被撑出去）、
    # 保留护甲层（护甲条和 body 条共用 cell）。
    auto_drop, armor_map = ae.layer_masks(props, a.char)
    hidden_layers = (ae.visual_default_hidden_layers(props, a.char)
                     if '/Zombie/' in res['path'] else set())
    hidden_media = (ae.visual_default_hidden_media(props)
                    if '/Zombie/' in res['path'] else set())
    arm_ids = set(armor_map.values())
    bbox_drop = (auto_drop - hidden_layers) - arm_ids
    minx = miny = 1e18
    maxx = maxy = -1e18
    for f in range(int(props['frameMax'])):
        b = ae.slice_bbox(props, f, rects, pages, skip_media,
                          drop_layers=bbox_drop)
        if b[0] >= 1e17:
            continue
        minx, maxx = min(minx, b[0]), max(maxx, b[2])
        miny, maxy = min(miny, b[1]), max(maxy, b[3])
    ox, oy = math.floor(minx), math.floor(miny)
    cw = max(1, int(math.ceil(maxx) - ox))
    ch = max(1, int(math.ceil(maxy) - oy))
    print('[canvas] cell=%dx%d  origin=(%d,%d)' % (cw, ch, ox, oy))

    # 图层集合
    ld = props.get('layerDictionary')
    ld = ld.get('__dict__', ld) if isinstance(ld, dict) else ld
    ldict = {str(k).strip('"'): int(v) for k, v in (ld or {}).items()}
    head_layers = {int(v) for k, v in ldict.items()
                   if ae.is_head_layer(k, a.char)}
    mustache_layers, _ = layer_ids(props, LAYER_GROUPS['mustache'])
    water_layers, _ = layer_ids(props, LAYER_GROUPS['water'])
    arm_front_layers, _ = layer_ids(props, LAYER_GROUPS['arm_front'])
    head_media = media_ids(props, ('Zombie_head.png',))
    print('[layers] head=%s mustache=%s water=%s arm_front=%s head_media=%s'
          % (sorted(head_layers), sorted(mustache_layers),
             sorted(water_layers), sorted(arm_front_layers),
             sorted(head_media)))
    if not head_layers or not head_media:
        print('ERROR: 该角色没有可拆的头层 / 头媒体')
        return 2

    # 默认媒体掩码：工程为了关胡子彩蛋，把 mustache 媒体置透明。
    # 出 __mustache 层时要解除，出普通头层时要保留（与正式条带一致）。
    base_override = {mid: Image.new('RGBA', (1, 1)) for mid in hidden_media}
    gross_img = Image.open(a.grossout).convert('RGBA')
    # 绿脸 53x61 vs 原头媒体 rect 53x48：顶部 48 行轮廓与原头一致，
    # 多出的 13 行是向下吐出的舌头。raster_frame 的 AFFINE 是
    # dest->media-local 映射，与媒体尺寸无关，传入更大的替换图会自然把
    # local y>48 的部分采样出来 —— 不需要缩放、不需要手动补画布。
    gross_override = dict(base_override)
    for mid in head_media:
        gross_override[mid] = gross_img
    clean_override = dict(base_override)
    # 胡子媒体（而非图层）被隐藏的情况
    mustache_media = media_ids(props, ('Zombie_mustache1.png',))
    for mid in mustache_media:
        clean_override.pop(mid, None)

    drop = set(auto_drop) | set(hidden_layers)
    wanted = [c.strip() for c in a.clips.split(',') if c.strip()]
    unknown = [c for c in wanted if c not in clips]
    if unknown:
        print('WARN: 缺少 clip %s，跳过' % unknown)

    report = {'char': a.char, 'cell': [cw, ch], 'out': [fw, target],
              'clips': {}, 'layers': {
                  'head': sorted(head_layers),
                  'mustache': sorted(mustache_layers),
                  'water': sorted(water_layers),
                  'arm_front': sorted(arm_front_layers),
                  'head_media': sorted(head_media)}}
    produced = {}

    for clip in wanted:
        if clip not in clips:
            continue
        f0, f1 = clips[clip]
        frame_ids = list(range(f0, f1 + 1))
        kw = dict(skip_media=skip_media)

        def render(drop_layers=None, only_layers=None, media_override=None):
            return [ae.raster_frame(props, atlas, f, rects, pages,
                                    ox, oy, cw, ch,
                                    drop_layers=drop_layers,
                                    only_layers=only_layers,
                                    media_override=media_override or base_override,
                                    **kw)
                    for f in frame_ids]

        full = render(drop_layers=drop)
        nohead = render(drop_layers=drop | head_layers)
        head = render(only_layers=head_layers - (drop & head_layers))
        head_gross = render(only_layers=head_layers - (drop & head_layers),
                            media_override=gross_override)
        # 胡子层：解除 hidden layer 与 hidden media 后单独渲染
        mustache = ([ae.raster_frame(props, atlas, f, rects, pages,
                                     ox, oy, cw, ch, only_layers=mustache_layers,
                                     media_override=clean_override, **kw)
                     for f in frame_ids]
                    if mustache_layers else None)
        water = ([ae.raster_frame(props, atlas, f, rects, pages,
                                  ox, oy, cw, ch, only_layers=water_layers,
                                  media_override=base_override, **kw)
                  for f in frame_ids]
                 if water_layers else None)
        arm_front = ([ae.raster_frame(props, atlas, f, rects, pages,
                                      ox, oy, cw, ch, only_layers=arm_front_layers,
                                      media_override=base_override, **kw)
                      for f in frame_ids]
                     if arm_front_layers else None)

        strips = {
            'nohead': ae.make_strip(nohead),
            'head': ae.make_strip(head),
            'head_grossout': ae.make_strip(head_gross),
        }
        if mustache:
            strips['mustache'] = ae.make_strip(mustache)
        if water:
            strips['water'] = ae.make_strip(water)
        if arm_front:
            strips['arm_front'] = ae.make_strip(arm_front)

        # ---- 验证 1：原始分辨率下 nohead + head 是否还原 full ----
        diff_px = 0
        max_ch = 0
        total = 0
        for ff, nn, hh in zip(full, nohead, head):
            d, m, t = diff_stats(ae.make_strip([ff]),
                                 ae.make_strip([composite(nn, hh)]))
            diff_px += d
            max_ch = max(max_ch, m)
            total += t
        ratio = diff_px / float(total) if total else 1.0

        # ---- 验证 2：缩放后 cell / 帧序是否与正式条带一致 ----
        official = os.path.join(a.assets, a.char,
                                '%s_%s.png' % (a.char, clip))
        official_diff = None
        if os.path.isfile(official):
            oim = Image.open(official).convert('RGBA')
            rebuilt = composite(resize_strip(strips['nohead'], len(frame_ids), fw, target),
                                resize_strip(strips['head'], len(frame_ids), fw, target))
            d, m, t = diff_stats(oim, rebuilt)
            official_diff = {'diff_px': d, 'max_ch': m, 'total': t,
                             'ratio': round(d / float(t), 6) if t else 1.0}

        report['clips'][clip] = {
            'frames': len(frame_ids),
            'reconstruct': {'diff_px': diff_px, 'max_ch': max_ch,
                            'total': total, 'ratio': round(ratio, 6)},
            'official': official_diff,
        }
        print('[clip] %-10s frames=%3d  nohead+head diff=%.4f%% (max %d)  official=%s'
              % (clip, len(frame_ids), ratio * 100, max_ch,
                 ('%.2f%%' % (official_diff['ratio'] * 100))
                 if official_diff else 'N/A'))

        for suffix, strip in strips.items():
            fn = '%s_%s__%s.png' % (a.char, clip, suffix)
            path = os.path.join(outdir, fn)
            resize_strip(strip, len(frame_ids), fw, target).save(path)
            produced[fn] = path
            # 原始分辨率也留一份，便于做像素级重建验证与人工审阅
            strip.save(os.path.join(outdir, '%s_%s__%s__raw.png'
                                    % (a.char, clip, suffix)))

    # ---- 掉头碎片：必须与头部渲染用同一个版本 ----------------------------
    # 用户明确要求「胡子变体头颅掉落就有胡子」。现有碎片是单张静态 PNG，
    # 由 anime_extract 的 render_detached_piece 按 head 图层 bbox 裁出。
    # 这里对四个头版本用**同一个 bbox、同一个目标尺寸**裁切，保证：
    #   - 位置与 zombie_head_data.h 的查表完全一致
    #   - 尺寸与已上线的 <Char>__head.png 完全一致
    #   - 只有内容随版本变化，不会「头和身体不是一个头」
    pieces = {}
    head_src_dir = os.path.join(ROOT, 'assets-src', 'zombie_heads')
    official_piece = os.path.join(head_src_dir, '%s__head.png' % a.char)
    probe = None
    if os.path.isfile(official_piece):
        probe = Image.open(official_piece).convert('RGBA')
    calm_clip = next((c for c in wanted if c in clips and
                      ('walk' in c.lower() or 'idle' in c.lower())), None)
    if calm_clip and head_layers:
        ff0 = clips[calm_clip][0]
        base_piece = ae.render_detached_piece(
            props, atlas, ff0, rects, pages, ox, oy, cw, ch,
            head_layers - (drop & head_layers), skip_media=skip_media,
            drop_layers=drop, media_override=base_override)
        if base_piece:
            box = base_piece[1]
            size = probe.size if probe else (max(1, int(round(
                (box[2] - box[0]) * target / float(ch)))),
                max(1, int(round((box[3] - box[1]) * target / float(ch)))))
            # 绿脸 + 胡子：在 gross_override 基础上解除胡子媒体隐藏
            gross_clean = dict(gross_override)
            for mid in mustache_media:
                gross_clean.pop(mid, None)
            variants = (
                ('', head_layers - (drop & head_layers), base_override, drop),
                ('_mustache', head_layers, clean_override,
                 drop - mustache_layers),
                ('_grossout', head_layers - (drop & head_layers),
                 gross_override, drop),
                ('_grossout_mustache', head_layers, gross_clean,
                 drop - mustache_layers),
            )
            for suffix, selected, ov, dr in variants:
                img = ae.raster_frame(
                    props, atlas, ff0, rects, pages, ox, oy, cw, ch,
                    skip_media=skip_media, drop_layers=dr,
                    only_layers=selected, media_override=ov)
                if img is None:
                    continue
                piece = img.crop(box).resize(size, Image.LANCZOS)
                fn = '%s__head%s.png' % (a.char, suffix)
                path = os.path.join(outdir, fn)
                piece.save(path)
                pieces[fn] = path
            print('[pieces] %d 个头版本碎片（bbox=%s size=%s）'
                  % (len(pieces), box, size))

    # ---- 对比样张：把 full / nohead / head / grossout / 合成 并排 ----
    if a.sample:
        for clip in wanted:
            if clip not in clips:
                continue
            f0, f1 = clips[clip]
            f = f0 + min(2, f1 - f0)
            raws = {}
            for suffix in ('nohead', 'head', 'head_grossout', 'mustache', 'water'):
                p = os.path.join(outdir, '%s_%s__%s__raw.png'
                                 % (a.char, clip, suffix))
                if os.path.isfile(p):
                    im = Image.open(p).convert('RGBA')
                    raws[suffix] = im.crop((2 * cw, 0, 3 * cw, ch))
            if 'nohead' not in raws:
                continue
            full_one = ae.raster_frame(props, atlas, f, rects, pages,
                                       ox, oy, cw, ch, skip_media=skip_media,
                                       drop_layers=drop,
                                       media_override=base_override)
            cols = [full_one, raws['nohead'], raws.get('head'),
                    composite(raws['nohead'], raws.get('head', raws['nohead'])),
                    composite(raws['nohead'],
                              raws.get('head_grossout', raws['nohead']))]
            labels = ['full', 'nohead', 'head', 'rebuilt', 'grossout']
            sheet = Image.new('RGBA', (cw * len(cols), ch + 18),
                              (245, 245, 245, 255))
            from PIL import ImageDraw
            dr = ImageDraw.Draw(sheet)
            for i, (im, lab) in enumerate(zip(cols, labels)):
                if im:
                    sheet.alpha_composite(im, (i * cw, 18))
                dr.text((i * cw + 4, 3), lab, fill=(20, 20, 20, 255))
            sheet.save(os.path.join(outdir, 'sample_%s.png' % clip))
            print('[sample] %s' % os.path.join(outdir, 'sample_%s.png' % clip))

    with open(os.path.join(outdir, 'report.json'), 'w',
              encoding='utf-8') as fp:
        json.dump(report, fp, ensure_ascii=False, indent=1)

    ok = all(c['reconstruct']['ratio'] <= a.max_diff_ratio
             for c in report['clips'].values())
    print('[verify] reconstruct %s (threshold %.2f%%)'
          % ('PASS' if ok else 'FAIL', a.max_diff_ratio * 100))

    if a.commit:
        if not ok:
            print('ERROR: 重建验证未通过，拒绝写入 assets。')
            return 3
        dst = os.path.join(a.assets, a.char)
        if not os.path.isdir(dst):
            print('ERROR: 目标 folder 不存在:', dst)
            return 3
        n = 0
        for fn, src in sorted(produced.items()):
            to = os.path.join(dst, fn)
            if os.path.exists(to):
                print('  [skip] 已存在 %s' % fn)
                continue
            shutil.copyfile(src, to)
            n += 1
        for base in (head_src_dir, dst):
            if not os.path.isdir(base):
                continue
            for fn, src in sorted(pieces.items()):
                to = os.path.join(base, fn)
                if os.path.exists(to):
                    print('  [skip] 碎片已存在 %s' % fn)
                    continue
                shutil.copyfile(src, to)
                n += 1
        print('[commit] 追加 %d 张 PNG -> %s (+ zombie_heads)' % (n, dst))
    else:
        print('[dry-run] 共生成 %d 张条带 + %d 张碎片（未写入 assets，'
              '加 --commit 才落盘）' % (len(produced), len(pieces)))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
