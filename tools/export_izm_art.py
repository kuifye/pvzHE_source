#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v195「我是僵尸」(IZM) 原作美术导出 —— 全部像素来自 pck，本脚本不绘制图形。

维护者口径 2026-11-10：「素材用逆向的，不要自己手绘」。
首版 IZM 曾在 battle_render.c 里用 vita2d_draw_rectangle 堆椭圆画脑子、
用虚线画分界列、解谜页拿通用小游戏图标凑数；这些全部作废，改由本脚本
从原作资源包导出真图，渲染层只负责贴图。

【素材来源（全部为逆向所得）】
  A) 脑子（每行最左端、僵尸进屋吃掉的目标）
     .godot/exported/adobe_animate/Asset/Anime/Character/Item/Brain/Brain.res
       clips: Idle=[0,0]，单帧；mediaDictionary {"brain.png": 0}
       媒体切片 rect 32x31，sliceTransforms 平移 (-16,-16) → 真实包围盒
       以 (0,0) 为中心。像素来自
       .godot/imported/AdobeAnimateVisualTextureArray...s3tc.ctexarray 层 0
       的 DXT5，按 AdobeAnimateGlobalAtlasManifest.tres 的 MediaRects 裁切。
       逆向依据：TowerDefenseBattleFeatureBrain.BrainInit()/CreateBrain(line)
       （GetMapCellPlantPos(new Vector2I(0,line)) + config.horizontalOffset）。
  B) 脑子阳光（IZM 货币图标，原作 SunBrain / OBJECT.SUN_BRAIN）
     .godot/exported/adobe_animate/Asset/Anime/Effect/Sun/SunBrain/SunBrain.res
       clips: Idle=[0,60]，60fps，3 个媒体（Sun1/2/3.png）。取第 0 帧作
       HUD 静态图标；逆向依据 DropItemRegistry.cs:110 注册 "SunBrain"。
  C) 分界列条纹
     Asset/Texture/TowerDefense/Background/TowerDefenseMap/Stripe.png.import
       → .godot/imported/Stripe.png-*.s3tc.ctex，12x252 DXT 竖条。
       逆向依据 TowerDefenseMap.UseStripe(row)：
         stripe.GlobalPosition.X = GetMapCellPos(new Vector2I(row+1,1)).X - 10
       即把这条 12px 宽的警戒条纹竖在第 row+1 列左缘。
  D) 解谜页 40 关专属插图
     Asset/Texture/GUI/TowerDefense/Level/IZM/YiZhiGame_LEVEL_iz001..040.png.import
       → .godot/imported/... .ctex（内嵌 WEBP，308x257）。
       与 IZM_LEVELS[0..39] 一一对应（iz001 = IZM_Level1）。按 mode_ui_card
       的缩略图位 80x65 降采样，排成 8 列图集。

【产物（native/assets 是构建产物，可随时重跑；build.sh 缺图自动重导）】
    native/assets/game/izm/Brain.png
    native/assets/game/izm/SunBrain.png
    native/assets/game/izm/Stripe.png
    native/assets/game/mode_ui/izm_atlas.png
    native/src/orig/td_izm_art.h       尺寸与路径常量（勿手改）

【用法】
    python3 tools/export_izm_art.py
需要 Pillow（解 WEBP / DXT ctex）；编译机已具备，Windows 本机若缺 Pillow
请到编译机执行。动画帧烘焙走 bake_portal_art 的纯标准库 DXT5 原语。
"""
from __future__ import annotations

import math
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

try:
    from PIL import Image
except ImportError:
    raise SystemExit("需要 Pillow：请在编译机执行（python3 tools/export_izm_art.py）")

from pvztool.formats.pck_tool import Pck        # noqa: E402
from pvztool.formats.ctex_dump import decode_ctex  # noqa: E402
import bake_portal_art as B                      # noqa: E402
import bake_vase_art as V                        # noqa: E402

OUT_IZM = os.path.join(ROOT, "native", "assets", "game", "izm")
OUT_MODE_UI = os.path.join(ROOT, "native", "assets", "game", "mode_ui")
OUT_HEADER = os.path.join(ROOT, "native", "src", "orig", "td_izm_art.h")

BRAIN_RES = ".godot/exported/adobe_animate/Asset/Anime/Character/Item/Brain/Brain.res"
SUNBRAIN_RES = ".godot/exported/adobe_animate/Asset/Anime/Effect/Sun/SunBrain/SunBrain.res"
STRIPE_CTEX = ".godot/imported/Stripe.png-7dd26887f66956360af7f21c4e63927e.s3tc.ctex"
ICON_DIR = "Asset/Texture/GUI/TowerDefense/Level/IZM/"
ICON_RE = re.compile(r"YiZhiGame_LEVEL_iz(\d{3})\.png\.import$")

CELL_W, CELL_H = 80, 65          # mode_ui_card 的缩略图位
ATLAS_COLS = 8
LEVEL_COUNT = 40

REL = {
    "brain": "app0:assets/game/izm/Brain.png",
    "sunbrain": "app0:assets/game/izm/SunBrain.png",
    "stripe": "app0:assets/game/izm/Stripe.png",
    "atlas": "app0:assets/game/mode_ui/izm_atlas.png",
}


def export_anim(pck, res_path, frame, dst):
    """把 AdobeAnimate 的一帧按真实包围盒烘成 PNG（纯标准库 DXT5 原语）。

    画布口径与 bake_vase_art.bake_character 完全一致：
      ox/oy = floor(bbox 左上) - 2，宽高按 ceil(bbox 右下) + 2 补齐，
    这样 sliceTransforms 的负平移不会把角色裁掉（Brain 的 tx=ty=-16）。
    """
    props, rects, pages = V.load_character(pck, res_path)
    lo_x, lo_y, hi_x, hi_y = V.frame_bbox(props, rects, (frame, frame))
    ox = math.floor(lo_x) - 2
    oy = math.floor(lo_y) - 2
    cw = int(math.ceil(hi_x) + 2 - ox)
    ch = int(math.ceil(hi_y) + 2 - oy)

    media = [None] * len(rects)
    for layer in sorted(set(int(p) for p in pages)):
        need = [rects[i] for i in range(len(rects)) if int(pages[i]) == layer]
        atlas, aw, _ah, _blocks = B.load_layer(pck, layer, need)
        for i in range(len(rects)):
            if int(pages[i]) == layer:
                media[i] = B.crop_media(atlas, aw, rects[i])

    B.OX, B.OY, B.CW, B.CH = float(ox), float(oy), cw, ch
    rgba, skipped = B.render_frame(props, rects, pages, media, frame)
    nz = sum(1 for j in range(3, len(rgba), 4) if rgba[j] > 0)
    if nz == 0:
        raise RuntimeError("%s frame %d 烘出全透明图，画布 %s"
                           % (res_path, frame, (ox, oy, cw, ch)))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    B.write_png(dst, cw, ch, rgba)
    print("  %-12s %dx%d  非透明像素 %d / %d  (跳过 %d 片)"
          % (os.path.basename(dst), cw, ch, nz, cw * ch, skipped), flush=True)
    return cw, ch


def export_stripe(pck, dst):
    e = pck.find(STRIPE_CTEX)
    if e is None:
        raise RuntimeError("pck 里找不到分界线条纹 " + STRIPE_CTEX)
    img, meta = decode_ctex(pck.read(e))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    img.convert("RGBA").save(dst)
    print("  Stripe.png    %dx%d  fmt=%s" % (img.width, img.height, meta["fmt"]),
          flush=True)
    return img.width, img.height


def export_icons(pck, dst):
    """40 张关卡插图 → 8 列 80x65 图集；index n-1 对应 izNNN。"""
    found = {}
    for e in pck.entries:
        path = e["path"]
        if not path.startswith(ICON_DIR):
            continue
        m = ICON_RE.search(path)
        if not m:
            continue
        n = int(m.group(1))
        if 1 <= n <= LEVEL_COUNT:
            found[n] = e
    missing = [n for n in range(1, LEVEL_COUNT + 1) if n not in found]
    if missing:
        raise RuntimeError("IZM 关卡插图缺 %d 张：%s" % (len(missing), missing))

    rows = (LEVEL_COUNT + ATLAS_COLS - 1) // ATLAS_COLS
    atlas = Image.new("RGBA", (ATLAS_COLS * CELL_W, rows * CELL_H), (0, 0, 0, 0))
    for n in range(1, LEVEL_COUNT + 1):
        remap = pck.read(found[n]).decode("utf-8", "replace")
        m = re.search(r'path="res://([^"]+)"', remap)
        if not m:
            raise RuntimeError("iz%03d 的 .import 没有 ctex 路径" % n)
        ctex = pck.find(m.group(1))
        if ctex is None:
            raise RuntimeError("iz%03d 的 ctex 不在 pck：%s" % (n, m.group(1)))
        img, _meta = decode_ctex(pck.read(ctex))
        thumb = img.convert("RGBA").resize((CELL_W, CELL_H), Image.LANCZOS)
        k = n - 1
        atlas.paste(thumb, ((k % ATLAS_COLS) * CELL_W, (k // ATLAS_COLS) * CELL_H))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    atlas.save(dst)
    print("  izm_atlas.png %dx%d  %d 格（iz001..iz%03d）"
          % (atlas.width, atlas.height, LEVEL_COUNT, LEVEL_COUNT), flush=True)
    return atlas.width, atlas.height


def write_header(dims):
    lines = [
        "/* td_izm_art.h —— 自动生成，勿手改（tools/export_izm_art.py）",
        " *",
        " * v195「我是僵尸」全部美术来自原作 pck，渲染层不得自行绘制任何形状。",
        " * 像素来源与逆向依据见 tools/export_izm_art.py 顶部注释；build.sh 在",
        " * 缺图时自动重跑导出。native/assets/ 是构建产物，不入库。",
        " */",
        "#ifndef TD_IZM_ART_H",
        "#define TD_IZM_ART_H",
        "",
        "/* 战斗内三张单图 */",
        '#define IZM_ART_BRAIN_PATH    "%s"' % REL["brain"],
        '#define IZM_ART_SUNBRAIN_PATH "%s"' % REL["sunbrain"],
        '#define IZM_ART_STRIPE_PATH   "%s"' % REL["stripe"],
        "#define IZM_ART_BRAIN_W       %d" % dims["brain"][0],
        "#define IZM_ART_BRAIN_H       %d" % dims["brain"][1],
        "#define IZM_ART_SUNBRAIN_W    %d" % dims["sunbrain"][0],
        "#define IZM_ART_SUNBRAIN_H    %d" % dims["sunbrain"][1],
        "#define IZM_ART_STRIPE_W      %d" % dims["stripe"][0],
        "#define IZM_ART_STRIPE_H      %d" % dims["stripe"][1],
        "",
        "/* 解谜页 40 关插图图集：cell = IZM 关序号（0 起），与 IZM_LEVELS[] 同序 */",
        '#define IZM_ART_ATLAS_PATH    "%s"' % REL["atlas"],
        "#define IZM_ART_CELL_W        %d" % CELL_W,
        "#define IZM_ART_CELL_H        %d" % CELL_H,
        "#define IZM_ART_ATLAS_COLS    %d" % ATLAS_COLS,
        "#define IZM_ART_LEVELS        %d" % LEVEL_COUNT,
        "",
        "#endif /* TD_IZM_ART_H */",
        "",
    ]
    os.makedirs(os.path.dirname(OUT_HEADER), exist_ok=True)
    with open(OUT_HEADER, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print("  wrote native/src/orig/td_izm_art.h", flush=True)


def main():
    pck = B.Pck(os.path.join(ROOT, *B.PCK_REL.split("/")))
    print("IZM 原作美术导出（pck 只读）", flush=True)
    dims = {}
    dims["brain"] = export_anim(
        pck, BRAIN_RES, 0, os.path.join(OUT_IZM, "Brain.png"))
    dims["sunbrain"] = export_anim(
        pck, SUNBRAIN_RES, 0, os.path.join(OUT_IZM, "SunBrain.png"))
    dims["stripe"] = export_stripe(pck, os.path.join(OUT_IZM, "Stripe.png"))
    export_icons(pck, os.path.join(OUT_MODE_UI, "izm_atlas.png"))
    write_header(dims)
    pck.close()
    print("IZM art OK", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
