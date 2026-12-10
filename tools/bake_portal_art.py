#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_portal_art.py —— 从原作 pck 烘焙「保护传送门」三种门形的动画帧条。

【素材来源，全部为逆向所得，本脚本不绘制任何图形】
  · 像素：res://.godot/imported/AdobeAnimateVisualTextureArray...s3tc.ctexarray
          的 GSTL 第 14 层（2048x2048 DXT5），按全局 manifest 的 MediaRects 裁切。
  · 帧结构：.godot/exported/adobe_animate/Asset/Anime/Effect/Portal/
            {Circle,Square,Rhombus}/Portal*.res 里的 frameOffsets / frameCounts /
            sliceMediaIds / sliceDrawOrders / sliceTransforms / sliceAlpha / clips。
  · 场景参数：Asset/Anime/Effect/Portal/*/*.tscn 的 offset / LayerVisible。

为什么不用现成的 pvztool.animation.anime_extract：本机没有 Pillow / numpy，
也无法联网安装。这里用纯标准库（struct / zlib / math）复刻同一套 DXT5 解码 +
仿射采样 + 4 帧分页 PNG 输出，产物格式与 plants_anim/*/Idle__partNNN.png 完全一致，
可直接交给 native/src/animation/png_sprite_cache.c 的 png_sprite_page() 加载。

用法：python3 tools/bake_portal_art.py
产物：
  native/assets/game/portal/<Shape>/<Clip>__partNNN.png
  native/src/animation/portal_art_catalog.h
  work/portal_art_report.json
"""
import io
import json
import math
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

from pvztool.formats.pck_tool import Pck                      # noqa: E402
from pvztool.formats import godot_res4                       # noqa: E402
from pvztool.formats.ctex_dump import _bc3_block              # noqa: E402
from pvztool.formats.parse_manifest import (                  # noqa: E402
    extract_array, parse_keys, parse_ints, parse_rects)

PCK_REL = ("resources/hybrid_game/"
           "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
ATLAS = (".godot/imported/AdobeAnimateVisualTextureArray.png-"
         "8715e364d35f68768e479fefe3c2387b.s3tc.ctexarray")
MANIFEST = "addons/AdobeAnimateEditor/GeneratedAtlas/AdobeAnimateGlobalAtlasManifest.tres"

SHAPES = ("Circle", "Square", "Rhombus")
CLIPS = ("Appear", "Pulse", "Dissapper")   # .res 里的拼写（C# 侧写作 Dissappar）
FRAME_STEP = 3          # 原作 60fps，取每 3 帧 → 20fps
FRAMES_PER_PAGE = 4     # 与 png_sprite_cache.c 的分页约定一致

# 统一舞台画布：三形状 Pulse 的包围盒 (1.9,-13.3)~(135.7,193.2) 全部落在
# (0,-20)-(140,220) 内。Appear/Dissapper 共用一个画布，保证所有页对齐一致，
# 也避开个别 slice 在淡入首帧的极端缩放（见 filter_slice）。
OX, OY, CW, CH = 0.0, -20.0, 140, 220

OUT_ASSETS = os.path.join(ROOT, "native", "assets", "game", "portal")
OUT_HEADER = os.path.join(ROOT, "native", "src", "animation", "portal_art_catalog.h")
OUT_REPORT = os.path.join(ROOT, "work", "portal_art_report.json")


# ---------------------------------------------------------------- PNG ----
def _chunk(tag, data):
    return (struct.pack(">I", len(data)) + tag + data +
            struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff))


def write_png(path, w, h, rgba):
    """rgba: bytearray(RGBA8, 行优先)"""
    raw = bytearray()
    stride = w * 4
    for y in range(h):
        raw.append(0)                      # filter type 0 (None)
        raw += rgba[y * stride:(y + 1) * stride]
    png = (b"\x89PNG\r\n\x1a\n" +
           _chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)) +
           _chunk(b"IDAT", zlib.compress(bytes(raw), 6)) +
           _chunk(b"IEND", b""))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(png)


# ------------------------------------------------------------- GSTL ----
def load_layer(pck, layer_wanted, needed_rects):
    """只解码 GSTL 里指定层、且与 needed_rects 相交的 DXT5 块。"""
    raw = pck.read(pck.find(ATLAS))
    if raw[:4] != b"GSTL":
        raise ValueError("not GSTL")
    ver, layers, typ, df, ml = struct.unpack_from("<IIIII", raw, 4)
    off = 36
    target = None
    for i in range(layers):
        dd, iw, ih, nmip, ifmt = struct.unpack_from("<IHHII", raw, off)
        off += 16
        if dd in (1, 2):
            for _ in range(nmip + 1):
                (sz,) = struct.unpack_from("<I", raw, off)
                off += 4 + sz
            continue
        bw, bh = (iw + 3) // 4, (ih + 3) // 4
        bsz = 8 if ifmt == 17 else 16
        need = bw * bh * bsz * (1 if nmip == 0 else 2)
        if i == layer_wanted:
            target = (iw, ih, ifmt, off, bw, bh, bsz)
        off += need
    if target is None:
        raise ValueError("layer %d not found" % layer_wanted)
    iw, ih, ifmt, off, bw, bh, bsz = target
    if ifmt != 19:
        raise ValueError("layer %d is not DXT5 (fmt=%d)" % (layer_wanted, ifmt))

    # 预先算好需要解码的块列/行范围（媒体矩形都是连续图集像素，不做子像素外扩）
    boxes = [(math.floor(x), math.floor(y), math.ceil(x + w), math.ceil(y + h))
             for x, y, w, h in needed_rects]
    out = [(0, 0, 0, 0)] * (iw * ih)
    blocks = 0
    for by in range(bh):
        y0, y1 = by * 4, by * 4 + 4
        for bx in range(bw):
            x0, x1 = bx * 4, bx * 4 + 4
            if not any(x0 < b[2] and x1 > b[0] and y0 < b[3] and y1 > b[1]
                       for b in boxes):
                continue
            pos = off + (by * bw + bx) * bsz
            _bc3_block(raw[pos:pos + bsz], out, x0, y0, iw, ih)
            blocks += 1
    return out, iw, ih, blocks


def crop_media(atlas, aw, rect):
    """返回 (iw, ih, pixels, offx, offy)；与 anime_extract.raster_frame 同口径。"""
    fx, fy, fw, fh = [float(v) for v in rect]
    ix, iy = int(math.floor(fx)), int(math.floor(fy))
    iw = int(math.ceil(fx + fw)) - ix
    ih = int(math.ceil(fy + fh)) - iy
    pixels = []
    for j in range(ih):
        row = (iy + j) * aw
        for i in range(iw):
            px = row + ix + i
            pixels.append(atlas[px] if 0 <= px < len(atlas) else (0, 0, 0, 0))
    return iw, ih, pixels, fx - ix, fy - iy


# ------------------------------------------------------------- frame ----
def filter_slice(t, alpha):
    """滤掉原作淡入首帧里的病态 slice（极大缩放/零行列式/全透明）。

    Circle 的 Appear 前几帧有 a≈1e5 的插值残片，Godot 运行时会把它画到
    视口外；离线烘焙若不滤掉，包围盒会被拉到 6e6 像素。判据只针对这些
    极端值，正常 Pulse 帧全部保留。
    """
    a, b, c, d, tx, ty = [float(v) for v in t]
    if alpha <= 0.0:
        return False
    det = a * d - b * c
    if abs(det) < 1e-9 or abs(a) > 5.0 or abs(d) > 5.0:
        return False
    if abs(tx) > 1000.0 or abs(ty) > 1000.0:
        return False
    return True


def sample_bilinear(pix, iw, ih, sx, sy):
    """最近邻 + 双线性；越界返回全透明。"""
    if sx < 0.0 or sy < 0.0 or sx >= iw or sy >= ih:
        return (0, 0, 0, 0)
    x0, y0 = int(sx), int(sy)
    x1 = min(x0 + 1, iw - 1)
    y1 = min(y0 + 1, ih - 1)
    fx, fy = sx - x0, sy - y0
    p00 = pix[y0 * iw + x0]
    p10 = pix[y0 * iw + x1]
    p01 = pix[y1 * iw + x0]
    p11 = pix[y1 * iw + x1]
    out = []
    for k in range(4):
        v = (p00[k] * (1 - fx) + p10[k] * fx) * (1 - fy) + \
            (p01[k] * (1 - fx) + p11[k] * fx) * fy
        out.append(int(v + 0.5))
    return out


def render_frame(props, rects, pages, media_cache, frame_idx):
    """把一帧合成到固定画布 (OX,OY,CW,CH)，返回 bytearray RGBA8。"""
    offs, cnts = props["frameOffsets"], props["frameCounts"]
    media_ids = props["sliceMediaIds"]
    orders = props["sliceDrawOrders"]
    trans = props["sliceTransforms"]
    alphas = props["sliceAlpha"]
    layer_ids = props.get("sliceLayerIds")
    start, count = int(offs[frame_idx]), int(cnts[frame_idx])
    items = []
    skipped = 0
    for k in range(count):
        i = start + k
        mid = int(media_ids[i])
        if mid < 0 or mid >= len(rects):
            continue
        t = trans[i * 6:i * 6 + 6]
        alpha = float(alphas[i]) if i < len(alphas) else 1.0
        if not filter_slice(t, alpha):
            skipped += 1
            continue
        lid = int(layer_ids[i]) if layer_ids is not None else 0
        items.append((lid, int(orders[i]), mid, t, alpha))
    items.sort(key=lambda z: (z[0], z[1]))

    canvas = bytearray(CW * CH * 4)
    for lid, order, mid, t, alpha in items:
        iw, ih, pix, offx, offy = media_cache[mid]
        a, b, c, d, tx, ty = [float(v) for v in t]
        dx0, dy0 = tx - OX, ty - OY
        det = a * d - b * c
        ia, ib = d / det, -b / det
        ic, id_ = -c / det, a / det
        itx = -(ia * dx0 + ic * dy0) + (ia * offx + ic * offy)
        ity = -(ib * dx0 + id_ * dy0) + (ib * offx + id_ * offy)
        # 目标画布里该切片可能覆盖的范围（用四角正变换求 bbox）
        fw, fh = float(iw - offx), float(ih - offy)
        corners = [(a * px + c * py + tx, b * px + d * py + ty)
                   for px, py in ((0, 0), (fw, 0), (0, fh), (fw, fh))]
        x0 = max(0, int(math.floor(min(p[0] for p in corners) - OX)) - 1)
        y0 = max(0, int(math.floor(min(p[1] for p in corners) - OY)) - 1)
        x1 = min(CW, int(math.ceil(max(p[0] for p in corners) - OX)) + 2)
        y1 = min(CH, int(math.ceil(max(p[1] for p in corners) - OY)) + 2)
        for Y in range(y0, y1):
            base = Y * CW * 4
            for X in range(x0, x1):
                sx = ia * X + ic * Y + itx
                sy = ib * X + id_ * Y + ity
                r, g, bb, aa = sample_bilinear(pix, iw, ih, sx, sy)
                if aa == 0:
                    continue
                sa = (aa * alpha) / 255.0
                if sa <= 0.0:
                    continue
                o = base + X * 4
                da = canvas[o + 3] / 255.0
                outa = sa + da * (1.0 - sa)
                if outa <= 0.0:
                    continue
                w = sa / outa
                canvas[o] = int(r * w + canvas[o] * (1 - w))
                canvas[o + 1] = int(g * w + canvas[o + 1] * (1 - w))
                canvas[o + 2] = int(bb * w + canvas[o + 2] * (1 - w))
                canvas[o + 3] = int(outa * 255.0 + 0.5)
    return canvas, skipped


def make_page(frames):
    w = CW * len(frames)
    out = bytearray(w * CH * 4)
    for n, fr in enumerate(frames):
        for y in range(CH):
            src = y * CW * 4
            dst = (y * w + n * CW) * 4
            out[dst:dst + CW * 4] = fr[src:src + CW * 4]
    return out, w


# -------------------------------------------------------------- main ----
def main():
    pck = Pck(os.path.join(ROOT, *PCK_REL.split("/")))
    man_txt = pck.read(pck.find(MANIFEST)).decode("utf-8", "replace")
    keys = parse_keys(extract_array(man_txt, "SourceKeys"))
    starts = parse_ints(extract_array(man_txt, "SourceStarts"))
    counts = parse_ints(extract_array(man_txt, "SourceCounts"))
    all_pages = parse_ints(extract_array(man_txt, "MediaAtlasPages"))
    all_rects = parse_rects(extract_array(man_txt, "MediaRects"))
    by_key = {k: i for i, k in enumerate(keys)}

    prepared = []
    for shape in SHAPES:
        path = (".godot/exported/adobe_animate/Asset/Anime/Effect/Portal/"
                "%s/Portal%s.res" % (shape, shape))
        entry = pck.find(path)
        parser = godot_res4.Parser(pck.read(entry))
        parser.open()
        _, props = parser.read_main()
        idx = by_key[props["animeFile"]]
        s, c = starts[idx], counts[idx]
        rects = all_rects[s:s + c]
        pages = all_pages[s:s + c]
        clips = props["clips"]["__dict__"]
        prepared.append((shape, path, props, rects, pages, clips))

    needed = [r for _, _, _, rs, _, _ in prepared for r in rs]
    layers = sorted(set(p for _, _, _, _, ps, _ in prepared for p in ps))
    if len(layers) != 1:
        raise RuntimeError("Portal media spans multiple atlas layers: %s" % layers)
    atlas, aw, ah, blocks = load_layer(pck, layers[0], needed)
    print("atlas layer %d: %dx%d, decoded %d DXT5 blocks" %
          (layers[0], aw, ah, blocks), flush=True)

    report = {"source_pck": PCK_REL, "atlas": ATLAS, "atlas_layer": layers[0],
              "manifest": MANIFEST, "canvas": [OX, OY, CW, CH],
              "frame_step": FRAME_STEP, "source_fps": 60.0,
              "fps": 60.0 / FRAME_STEP, "frames_per_page": FRAMES_PER_PAGE,
              "shapes": {}}
    catalog = {}
    for shape, path, props, rects, pages, clips in prepared:
        media_cache = [crop_media(atlas, aw, r) for r in rects]
        report["shapes"][shape] = {"res": path, "media_rects": rects,
                                   "clips": {}}
        for ci, clip in enumerate(CLIPS):
            key = '"%s"' % clip
            if key not in clips:
                raise RuntimeError("%s missing clip %s" % (shape, clip))
            f0, f1 = clips[key]
            frame_list = list(range(f0, f1 + 1, FRAME_STEP))
            if frame_list[-1] != f1:
                frame_list.append(f1)
            frames, skipped = [], 0
            for f in frame_list:
                img, sk = render_frame(props, rects, pages, media_cache, f)
                frames.append(img)
                skipped += sk
            rel = "portal/%s/%s.png" % (shape, clip)
            page_files = []
            for first in range(0, len(frames), FRAMES_PER_PAGE):
                pack = frames[first:first + FRAMES_PER_PAGE]
                page, w = make_page(pack)
                target = os.path.join(OUT_ASSETS, shape,
                                      "%s__part%03d.png" % (clip, first // FRAMES_PER_PAGE))
                write_png(target, w, CH, page)
                page_files.append(os.path.relpath(target, ROOT).replace("\\", "/"))
            catalog[(shape, clip)] = (rel, len(frames), 60.0 / FRAME_STEP)
            report["shapes"][shape]["clips"][clip] = {
                "source_frames": [f0, f1], "frames": len(frames),
                "skipped_slices": skipped, "pages": page_files}
            print("  %-8s %-10s %3d frames -> %2d pages (skip %3d bad slices)" %
                  (shape, clip, len(frames), len(page_files), skipped), flush=True)

    lines = [
        "/* 自动生成，勿手改 —— tools/bake_portal_art.py",
        " * 像素全部来自原作 pck 的 AdobeAnimateVisualTextureArray 第 %d 层 DXT5，" % layers[0],
        " * 帧参数来自 Asset/Anime/Effect/Portal/{Circle,Square,Rhombus}/Portal*.res。",
        " * 画布 %.0f,%.0f + %dx%d；原作 60fps 每 %d 帧取 1 → %.1ffps；每页 4 帧。" %
        (OX, OY, CW, CH, FRAME_STEP, 60.0 / FRAME_STEP),
        " * clip 下标：0=Appear 1=Pulse 2=Dissapper；shape 下标：0=Circle 1=Square 2=Rhombus。 */",
        "#ifndef PORTAL_ART_CATALOG_H",
        "#define PORTAL_ART_CATALOG_H",
        "",
        "#define PORTAL_ART_CELL_W %d" % CW,
        "#define PORTAL_ART_CELL_H %d" % CH,
        "#define PORTAL_ART_OX %.1ff" % OX,
        "#define PORTAL_ART_OY %.1ff" % OY,
        "#define PORTAL_ART_SHAPES 3",
        "#define PORTAL_ART_CLIPS 3",
        "",
        "typedef struct { const char *path; int frames; float fps; } PortalArtClip;",
        "",
        "static const PortalArtClip PORTAL_ART[PORTAL_ART_SHAPES][PORTAL_ART_CLIPS] = {",
    ]
    for shape in SHAPES:
        rows = []
        for clip in CLIPS:
            rel, n, fps = catalog[(shape, clip)]
            rows.append('        {"%s", %d, %.1ff}' % (rel, n, fps))
        lines.append("    {  /* %s */" % shape)
        lines.append(",\n".join(rows))
        lines.append("    },")
    lines += ["};", "", "#endif /* PORTAL_ART_CATALOG_H */", ""]
    os.makedirs(os.path.dirname(OUT_HEADER), exist_ok=True)
    with io.open(OUT_HEADER, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    os.makedirs(os.path.dirname(OUT_REPORT), exist_ok=True)
    with io.open(OUT_REPORT, "w", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(report, ensure_ascii=False, indent=2) + "\n")
    print("wrote %s / %s" % (os.path.relpath(OUT_HEADER, ROOT),
                             os.path.relpath(OUT_REPORT, ROOT)))


if __name__ == "__main__":
    main()
