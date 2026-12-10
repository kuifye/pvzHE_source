#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
把杂交版的 AdobeAnimate 动画数据还原成 PNG 帧条。

数据来源（全部在 pck 内）：
  *.res  (script_class=AdobeAnimateData)
     frameRate / frameMax / frameOffsets / frameCounts
     sliceMediaIds / sliceDrawOrders / sliceTransforms / sliceAlpha
     mediaRects / mediaDictionary / clips
  纹理：AdobeAnimateVisualTextureArray (s3tc.ctexarray, 2048x2048 x 20 层)

每个 slice 就是一张四边形贴片：mediaRects[id] 给出图集上的矩形，
sliceTransforms[i*6:i*6+6] 给出 2D 仿射 (a,b,c,d,tx,ty)：
    x' = a*x + c*y + tx
    y' = b*x + d*y + ty
按 sliceDrawOrders 从小到大叠加，即还原原件画面。
"""
import os
import sys
import json
import math

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import godot_res4
from ctex_dump import decode_array
from PIL import Image

ATLAS_CACHE = {}


def load_atlas(path, layers_needed=None):
    """返回 dict{layer: PIL.Image}"""
    raw = open(path, 'rb').read()
    return raw


def decode_layer(raw, layer):
    if layer in ATLAS_CACHE:
        return ATLAS_CACHE[layer]
    img, meta = decode_array(raw, layer)
    img = img.convert('RGBA')
    ATLAS_CACHE[layer] = img
    return img


def transform_point(t, x, y):
    a, b, c, d, tx, ty = t
    return (a * x + c * y + tx, b * x + d * y + ty)


def compose_frame(props, atlas_raw, frame_idx, layer=0):
    offs = props['frameOffsets']
    cnts = props['frameCounts']
    if frame_idx >= len(offs):
        return None
    start = int(offs[frame_idx])
    count = int(cnts[frame_idx])
    media = props['sliceMediaIds']
    order = props['sliceDrawOrders']
    trans = props['sliceTransforms']
    alpha = props['sliceAlpha']
    rects = props['mediaRects']

    items = []
    for k in range(count):
        i = start + k
        mid = int(media[i])
        if mid < 0 or mid >= len(rects):
            continue
        rect = rects[mid]
        t = trans[i * 6:i * 6 + 6]
        if len(t) < 6:
            continue
        items.append((int(order[i]), k, mid, rect, t, alpha[i] if i < len(alpha) else 1.0))
    if not items:
        return None
    items.sort(key=lambda x: (x[0], x[1]))

    # 先算所有贴片变换后的包围盒
    minx = miny = 1e9
    maxx = maxy = -1e9
    for _, _, mid, rect, t, _ in items:
        x, y, w, h = rect
        for (px, py) in ((x, y), (x + w, y), (x, y + h), (x + w, y + h)):
            qx, qy = transform_point(t, px, py)
            minx = min(minx, qx); maxx = max(maxx, qx)
            miny = min(miny, qy); maxy = max(maxy, qy)
    W = int(math.ceil(maxx - minx))
    H = int(math.ceil(maxy - miny))
    if W <= 0 or H <= 0:
        return None

    atlas = decode_layer(atlas_raw, layer)
    canvas = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    for _, _, mid, rect, t, al in items:
        x, y, w, h = rect
        w = int(round(w)); h = int(round(h))
        if w <= 0 or h <= 0:
            continue
        src = atlas.crop((int(round(x)), int(round(y)),
                          int(round(x)) + w, int(round(y)) + h))
        # 变换后的四角
        corners = [transform_point(t, x, y), transform_point(t, x + w, y),
                   transform_point(t, x, y + h), transform_point(t, x + w, y + h)]
        # 以左上角为原点做仿射，再平移到画布
        ca, cb, cc, cd = t[0], t[1], t[2], t[3]
        dest = (ca, cb, cc, cd,
                t[4] - minx, t[5] - miny)
        # PIL 的 AFFINE 需要逆变换
        det = ca * cd - cb * cc
        if abs(det) < 1e-9:
            continue
        ia = cd / det
        ib = -cb / det
        ic = -cc / det
        id_ = ca / det
        itx = -(ia * dest[4] + ic * dest[5])
        ity = -(ib * dest[4] + id_ * dest[5])
        piece = src.transform((W, H), Image.AFFINE,
                              (ia, ic, itx, ib, id_, ity),
                              resample=Image.BILINEAR)
        if al < 1.0:
            r, g, b, aa = piece.split()
            aa = aa.point(lambda v: int(v * al))
            piece = Image.merge('RGBA', (r, g, b, aa))
        canvas.alpha_composite(piece)
    return canvas


def trim(img, thr=8):
    a = img.getchannel('A')
    bbox = a.point(lambda v: 255 if v > thr else 0).getbbox()
    return img.crop(bbox) if bbox else img


def export_strip(props, atlas_raw, clip_name, out_path, nframes=None,
                 target_h=150, layer=0):
    clips = props.get('clips', {}).get('__dict__', {})
    key = json.dumps(clip_name)
    if key not in clips:
        return None
    rng = clips[key]
    f0, f1 = int(rng[0]), int(rng[1])
    if nframes:
        f1 = min(f1, f0 + nframes - 1)
    frames = []
    for f in range(f0, f1 + 1):
        im = compose_frame(props, atlas_raw, f, layer)
        if im is None:
            continue
        frames.append(trim(im))
    if not frames:
        return None
    # 统一画布尺寸（保留各帧相对大小，不逐帧缩放）
    W = max(f.width for f in frames)
    H = max(f.height for f in frames)
    scale = target_h / H
    tw = max(1, int(round(W * scale)))
    th = target_h
    strip = Image.new('RGBA', (tw * len(frames), th), (0, 0, 0, 0))
    for i, f in enumerate(frames):
        # 底部对齐、水平居中
        fw = max(1, int(round(f.width * scale)))
        fh = max(1, int(round(f.height * scale)))
        fi = f.resize((fw, fh), Image.LANCZOS)
        strip.paste(fi, (i * tw + (tw - fw) // 2, th - fh), fi)
    strip.save(out_path)
    return strip.size, len(frames), clip_name


def main():
    if len(sys.argv) < 2:
        print('usage: compose_anime.py <file.res> <clip> <out.png> [nframes]')
        return 1
    res_path, clip, out = sys.argv[1], sys.argv[2], sys.argv[3]
    n = int(sys.argv[4]) if len(sys.argv) > 4 else None
    props = json.load(open(res_path, encoding='utf-8')) if res_path.endswith('.json') else None
    if props is None:
        pr = godot_res4.Parser(open(res_path, 'rb').read())
        pr.open()
        _, props = pr.read_main()
    atlas = open(os.environ.get('ANIME_ATLAS', 'work/atlas.raw'), 'rb').read()
    r = export_strip(props, atlas, clip, out, n)
    print('ok', r)
    return 0


if __name__ == '__main__':
    sys.exit(main())
