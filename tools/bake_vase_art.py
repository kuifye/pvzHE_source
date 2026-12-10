#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_vase_art.py —— 从原作 pck 烘焙「砸罐子 / 锤僵尸」的罐子与锤子动画帧条。

【素材来源，全部为逆向所得，本脚本不绘制任何图形】
  · 像素：res://.godot/imported/AdobeAnimateVisualTextureArray...s3tc.ctexarray
          的 GSTL 各层（DXT5），按 addons/AdobeAnimateEditor/GeneratedAtlas/
          AdobeAnimateGlobalAtlasManifest.tres 的 MediaRects / MediaAtlasPages 裁切。
  · 帧结构：
      .godot/exported/adobe_animate/Asset/Anime/Character/Vase/{Normal,Plant,Zombie}/Vase*.res
        clips: Idle=[0,0] / Show=[1,1]      —— 2 帧，80x101，变换为单位矩阵
      .godot/exported/adobe_animate/Asset/Anime/Effect/Hammer/Hammer.res
        clips: Idle=[0,0] / OpenPot=[50,85] / WhackZombie=[5,45]
        frameRate=60, frameScale=5            —— 41 帧 @60fps ≈ 0.68s
  · 关卡侧调用：
      TowerDefenseVase.cs:500        HandleVasePressed()
        _hammer.SetAnimation("OpenPot", loop:false) → 播完 Destroy()
      TowerDefenseHammerMode.cs:64   _Input()
        hammer.SetAnimation("WhackZombie", loop:false, 0.1) → AnimeCompleted 回 Idle

为什么不用 pvztool.animation.anime_extract：本机没有 Pillow / numpy，也无法
联网安装。这里复用 tools/bake_portal_art.py 里已经验证过的纯标准库实现
（DXT5 解码 / 仿射采样 / 4 帧分页 PNG），只把画布参数按本角色改写。

用法：python3 tools/bake_vase_art.py
产物：
  native/assets/game/vase/{Normal,Plant,Zombie}.png        （2 帧/条）
  native/assets/game/vase/Hammer_OpenPot.png              （36 帧/条）
  native/assets/game/vase/Hammer_WhackZombie.png          （41 帧/条）
  native/src/animation/vase_art_catalog.h
  work/vase_art_report.json
"""
import glob
import io
import json
import math
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import bake_portal_art as B  # noqa: E402  复用纯标准库烘焙原语

PLANT_H = os.path.join(ROOT, "native", "src", "orig", "td_plant.h")
OUT_ASSETS = os.path.join(ROOT, "native", "assets", "game", "vase")
OUT_HEADER = os.path.join(ROOT, "native", "src", "animation", "vase_art_catalog.h")
OUT_REPORT = os.path.join(ROOT, "work", "vase_art_report.json")

# name, res 路径, 要烘的 clip, 每几帧取 1（0 = 全取）
VASES = [
    ("Normal", ".godot/exported/adobe_animate/Asset/Anime/Character/Vase/Normal/VaseNormal.res"),
    ("Plant",  ".godot/exported/adobe_animate/Asset/Anime/Character/Vase/Plant/VasePlant.res"),
    ("Zombie", ".godot/exported/adobe_animate/Asset/Anime/Character/Vase/Zombie/VaseZombie.res"),
]
VASE_CLIPS = ("Idle", "Show")     # 顺序 = 帧号，2 帧一条
HAMMER_RES = ".godot/exported/adobe_animate/Asset/Anime/Effect/Hammer/Hammer.res"
HAMMER_STEP = 1                   # 全帧保留：36/41 帧 @60fps → 0.60/0.68s
FRAMES_PER_PAGE = 4               # 与 png_sprite_cache.c 的分页约定一致

# (clip, 磁盘文件基名, 宏前缀, 用途)
#   OpenPot      TowerDefenseVase.HandleVasePressed()            砸罐子
#   WhackZombie  TowerDefenseHammerMode._Input()                 锤僵尸
# 两个 clip 的出框包围盒不同，各自求画布。
HAMMER_CLIPS = [
    ("OpenPot",     "Hammer_OpenPot",     "VASE_HAMMER", "砸罐子"),
    ("WhackZombie", "Hammer_WhackZombie", "VASE_WHACK",  "锤僵尸"),
]


def make_page(frames, cw, ch):
    w = cw * len(frames)
    out = bytearray(w * ch * 4)
    for n, fr in enumerate(frames):
        for y in range(ch):
            src = y * cw * 4
            dst = (y * w + n * cw) * 4
            out[dst:dst + cw * 4] = fr[src:src + cw * 4]
    return out, w


def set_canvas(ox, oy, cw, ch):
    """改写 bake_portal_art 的画布全局量（render_frame / make_page 都读它们）。"""
    B.OX, B.OY, B.CW, B.CH = float(ox), float(oy), int(cw), int(ch)


def frame_bbox(props, rects, clips_range):
    """用 sliceTransforms 的四角正变换求一段 clip 的像素包围盒（不含滤波）。"""
    offs, cnts = props["frameOffsets"], props["frameCounts"]
    media_ids = props["sliceMediaIds"]
    trans = props["sliceTransforms"]
    alphas = props["sliceAlpha"]
    f0, f1 = clips_range
    lo_x = lo_y = 1e18
    hi_x = hi_y = -1e18
    for f in range(f0, f1 + 1):
        start, count = int(offs[f]), int(cnts[f])
        for k in range(count):
            i = start + k
            mid = int(media_ids[i])
            if mid < 0 or mid >= len(rects):
                continue
            a, b, c, d, tx, ty = [float(v) for v in trans[i * 6:i * 6 + 6]]
            alpha = float(alphas[i]) if i < len(alphas) else 1.0
            if not B.filter_slice((a, b, c, d, tx, ty), alpha):
                continue
            # 切片本地坐标范围：0..(原图像素尺寸)
            rx, ry, rw, rh = [float(v) for v in rects[mid]]
            # crop_media 的口径：iw = ceil(x+w)-floor(x)
            ix, iy = math.floor(rx), math.floor(ry)
            iw = math.ceil(rx + rw) - ix
            ih = math.ceil(ry + rh) - iy
            for px, py in ((0, 0), (iw, 0), (0, ih), (iw, ih)):
                X = a * px + c * py + tx
                Y = b * px + d * py + ty
                lo_x = min(lo_x, X); hi_x = max(hi_x, X)
                lo_y = min(lo_y, Y); hi_y = max(hi_y, Y)
    return lo_x, lo_y, hi_x, hi_y


def load_character(pck, res_path):
    from pvztool.formats import godot_res4
    from pvztool.formats.parse_manifest import (
        extract_array, parse_keys, parse_ints, parse_rects)
    man_txt = pck.read(pck.find(B.MANIFEST)).decode("utf-8", "replace")
    keys = parse_keys(extract_array(man_txt, "SourceKeys"))
    starts = parse_ints(extract_array(man_txt, "SourceStarts"))
    counts = parse_ints(extract_array(man_txt, "SourceCounts"))
    all_pages = parse_ints(extract_array(man_txt, "MediaAtlasPages"))
    all_rects = parse_rects(extract_array(man_txt, "MediaRects"))
    by_key = {k: i for i, k in enumerate(keys)}

    parser = godot_res4.Parser(pck.read(pck.find(res_path)))
    parser.open()
    _, props = parser.read_main()
    idx = by_key[props["animeFile"]]
    s, c = starts[idx], counts[idx]
    rects = all_rects[s:s + c]
    pages = all_pages[s:s + c]
    return props, rects, pages


def bake_character(pck, res_path, file_base, catalog_path, frame_lists,
                   canvas, report):
    """frame_lists: [(标签, [帧号...])]，按顺序拼成一条帧条写文件。

    canvas: (ox,oy,cw,ch)。返回 [(标签, frames, 页文件...)]。
    file_base 是 OUT_ASSETS 下的文件名（不含 .png），catalog_path 是运行时路径。
    """
    props, rects, pages = load_character(pck, res_path)

    # 按图集层分组解码：同一层只解一次
    media_cache = [None] * len(rects)
    for layer in sorted(set(int(p) for p in pages)):
        need = [rects[i] for i in range(len(rects)) if int(pages[i]) == layer]
        atlas, aw, ah, blocks = B.load_layer(pck, layer, need)
        for i in range(len(rects)):
            if int(pages[i]) != layer:
                continue
            media_cache[i] = B.crop_media(atlas, aw, rects[i])
        print("    layer %d %dx%d decoded %d blocks (%d media)"
              % (layer, aw, ah, blocks, len(need)), flush=True)

    ox, oy, cw, ch = canvas
    set_canvas(ox, oy, cw, ch)

    results = []
    for label, frame_idx in frame_lists:
        frames, skipped = [], 0
        for f in frame_idx:
            img, sk = B.render_frame(props, rects, pages, media_cache, f)
            frames.append(img)
            skipped += sk
        page_files = []
        for first in range(0, len(frames), FRAMES_PER_PAGE):
            pack = frames[first:first + FRAMES_PER_PAGE]
            page, w = make_page(pack, cw, ch)
            target = os.path.join(OUT_ASSETS, "%s__part%03d.png"
                                  % (file_base, first // FRAMES_PER_PAGE))
            B.write_png(target, w, ch, page)
            page_files.append(os.path.relpath(target, ROOT).replace("\\", "/"))
        entry = {"label": label, "frames": len(frames),
                 "frame_indices": frame_idx,
                 "skipped_slices": skipped, "pages": page_files,
                 "path": catalog_path}
        report["clips"].append(entry)
        results.append(entry)
        print("    %-10s %3d frames -> %2d pages (skip %3d bad slices)"
              % (label, len(frames), len(page_files), skipped), flush=True)
    return results


def main():
    pck = B.Pck(os.path.join(ROOT, *B.PCK_REL.split("/")))
    os.makedirs(OUT_ASSETS, exist_ok=True)

    report = {"source_pck": B.PCK_REL, "atlas": B.ATLAS,
              "manifest": B.MANIFEST,
              "frames_per_page": FRAMES_PER_PAGE,
              "vases": {}, "hammers": {}, "clips": []}

    # ---------------- 罐子：3 种罐壳 × Idle/Show 两帧，拼成一条 2 帧帧条 ----------------
    vase_w = vase_h = 0
    for name, res in VASES:
        print("  vase %s" % name, flush=True)
        props, rects, _ = load_character(pck, res)
        clips = props["clips"]["__dict__"]
        idxs = []
        for clip in VASE_CLIPS:
            key = '"%s"' % clip
            if key not in clips:
                raise RuntimeError("%s missing clip %s" % (res, clip))
            f0, f1 = clips[key]
            idxs.extend(range(int(f0), int(f1) + 1))
        # 画布 = 媒体矩形本身（变换为单位矩阵）：80x101
        rx, ry, rw, rh = [float(v) for v in rects[0]]
        cw, ch = int(round(rw)), int(round(rh))
        vase_w, vase_h = cw, ch
        entries = bake_character(pck, res, name, "vase/%s.png" % name,
                                 [(name, idxs)], (0, 0, cw, ch), report)
        report["vases"][name] = {"res": res, "w": cw, "h": ch,
                                 "frames": entries[0]["frames"],
                                 "path": "vase/%s.png" % name}

    # ---------------- 锤子：OpenPot（砸罐）+ WhackZombie（锤僵尸） ----------------
    for clip, base, macro, use in HAMMER_CLIPS:
        print("  hammer %s (%s)" % (clip, use), flush=True)
        props, rects, _ = load_character(pck, HAMMER_RES)
        f0, f1 = props["clips"]["__dict__"]['"%s"' % clip]
        lo_x, lo_y, hi_x, hi_y = frame_bbox(props, rects, (int(f0), int(f1)))
        ox = math.floor(lo_x) - 2
        oy = math.floor(lo_y) - 2
        cw = int(math.ceil(hi_x) + 2 - ox)
        ch = int(math.ceil(hi_y) + 2 - oy)
        idxs = list(range(int(f0), int(f1) + 1, HAMMER_STEP))
        if idxs[-1] != int(f1):
            idxs.append(int(f1))
        entries = bake_character(pck, HAMMER_RES, base,
                                 "vase/%s.png" % base,
                                 [(clip, idxs)], (ox, oy, cw, ch), report)
        report["hammers"][clip] = {
            "res": HAMMER_RES, "clip": clip, "use": use, "macro": macro,
            "canvas": [ox, oy, cw, ch], "bbox": [lo_x, lo_y, hi_x, hi_y],
            "path": "vase/%s.png" % base,
            "frames": entries[0]["frames"], "fps": 60.0 / HAMMER_STEP}

    # ---------------- 头文件 ----------------
    L = [
        "/* vase_art_catalog.h —— 自动生成，勿手改（tools/bake_vase_art.py）",
        " *",
        " * 像素来自原作 pck 的 AdobeAnimateVisualTextureArray（各层 DXT5），",
        " * 帧结构来自 Asset/Anime/Character/Vase/.../Vase*.res 与",
        " * Asset/Anime/Effect/Hammer/Hammer.res。每页 %d 帧，走" % FRAMES_PER_PAGE,
        " * png_sprite_cache.c 的 png_sprite_page()。",
        " *",
        " * 罐壳下标：0=Normal 1=Plant 2=Zombie（与 orig/td_vase_levels.h 的",
        " * VASE_SHELL_* 一一对应）。罐子 2 帧：0=Idle 完整罐（Normal 画问号、",
        " * Plant 画叶片、Zombie 画僵尸脸），1=Show 砸开后露出的空内胆。",
        " * 站着的罐子一律画第 0 帧。",
        " */",
        "#ifndef VASE_ART_CATALOG_H",
        "#define VASE_ART_CATALOG_H",
        "",
        "#define VASE_ART_W %d" % vase_w,
        "#define VASE_ART_H %d" % vase_h,
        "#define VASE_ART_FRAMES 2",
        "#define VASE_ART_SHELLS 3",
        "",
        "typedef struct { const char *path; int frames; } VaseArtClip;",
        "",
        "static const VaseArtClip VASE_ART[VASE_ART_SHELLS] = {",
    ]
    for name in ("Normal", "Plant", "Zombie"):
        v = report["vases"][name]
        L.append('    {"vase/%s.png", %d},   /* %s */'
                 % (name, v["frames"], name))
    L += ["};", ""]
    SRC_OF = {
        "OpenPot": "TowerDefenseVase.HandleVasePressed() 播 OpenPot",
        "WhackZombie": "TowerDefenseHammerMode._Input() 播 WhackZombie",
    }
    for clip, base, macro, use in HAMMER_CLIPS:
        h = report["hammers"][clip]
        hx, hy, hw, hh = h["canvas"]
        L += [
            "/* %s锤：原作 %s。" % (use, SRC_OF[clip]),
            " * 画布 %.0f,%.0f + %dx%d（按 %s 全帧变换包围盒自动求出）。 */"
            % (hx, hy, hw, hh, clip),
            "#define %-18s \"%s\"" % (macro + "_PATH", h["path"]),
            "#define %-18s %d" % (macro + "_W", hw),
            "#define %-18s %d" % (macro + "_H", hh),
            "#define %-18s %.1ff" % (macro + "_OX", hx),
            "#define %-18s %.1ff" % (macro + "_OY", hy),
            "#define %-18s %d" % (macro + "_FRAMES", h["frames"]),
            "#define %-18s 60.0f" % (macro + "_FPS"),
            "",
        ]
    L += [
        "#endif /* VASE_ART_CATALOG_H */",
        "",
    ]
    os.makedirs(os.path.dirname(OUT_HEADER), exist_ok=True)
    with io.open(OUT_HEADER, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L))
    os.makedirs(os.path.dirname(OUT_REPORT), exist_ok=True)
    with io.open(OUT_REPORT, "w", encoding="utf-8", newline="\n") as f:
        f.write(json.dumps(report, ensure_ascii=False, indent=2) + "\n")

    total = len(glob.glob(os.path.join(OUT_ASSETS, "*.png")))
    print("pages %d  vase %dx%d" % (total, vase_w, vase_h))
    for clip, base, macro, use in HAMMER_CLIPS:
        h = report["hammers"][clip]
        print("  %-12s %2d frames  %dx%d  ox/oy %.0f/%.0f"
              % (clip, h["frames"], h["canvas"][2], h["canvas"][3],
                 h["canvas"][0], h["canvas"][1]))
    print("wrote", os.path.relpath(OUT_HEADER, ROOT),
          "/", os.path.relpath(OUT_REPORT, ROOT))


if __name__ == "__main__":
    main()
