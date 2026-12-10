#!/usr/bin/env python3
"""把美术给的石牌图规整成与底图逐像素对齐的纹理。

背景
----
主菜单四个模式入口的高光机制统一为「同一张图提亮后替换」：
    冒险    classic_adventure.png   -> classic_adventure_highlight.png（官方）
    禅境    zen_garden.png          -> zen_garden_highlight.png（官方）
    图鉴    almanac.png             -> almanac_highlight.png（官方）
    小游戏/解谜/生存  原本没有官方 highlight 素材，早期退化成画金色描边框。
2026-11-06 用户自己画了三个模式石牌的高光图（亮），另外重画了生存的未选中底图（暗），
本脚本把它们规整成能直接替换的尺寸。

为什么要「规整」而不是直接用
--------------------------
美术给的原图分辨率是底图的 2.3~2.4 倍（751x314 / 680x292 / 632x287），
直接塞进 vpk 只会白占显存 —— PSV 上是 960x544 输出，底图 313px 宽已经够。
所以按「可见像素外框」对齐后缩放到与底图同尺寸：

  1. 取参考底图 alpha>8 的外框（石牌本身的可见范围）
  2. 取源图 alpha>8 的外框
  3. 源图裁到自己的外框，缩放到第 1 步的尺寸，贴回同尺寸透明画布

这样运行时只要用和底图完全相同的坐标绘制，就能严丝合缝地替换，不会出现
「比底图大一圈」或者错位。

两类任务
--------
  BASE_JOBS  美术重画的「未选中」底图 -> 就地覆盖原底图（原位同外框）
  JOBS       高光层 -> 输出 *_highlight.png（对齐到当前底图的外框）

**先后顺序不能反**：高光是按底图外框对齐的，底图换了高光必须跟着重跑。
脚本是幂等的 —— 底图被规整后外框不变，重复跑结果一致。

用法：
    python3 tools/gen_menu_highlight.py
"""
import os

try:
    from PIL import Image
except ImportError:
    raise SystemExit("需要 Pillow：pip install pillow")

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
SRC = os.path.join(ROOT, "assets-src", "menu_highlight_src")
OUT = os.path.join(ROOT, "native", "assets", "game", "menu")

# 未选中底图替换：源图 -> 被覆盖的底图
# native/assets/ 是 gitignored 烘焙产物，权威源在 assets-src/menu_highlight_src/，重跑本脚本即可复原
BASE_JOBS = [
    ("SURVIVAL_base.png", "mode_survival.png"),
]

# 高光层：源图 -> (底图, 输出)
JOBS = [
    ("minigames.png", "mode_minigames.png", "mode_minigames_highlight.png"),
    ("PUZZLE.png",    "mode_puzzle.png",    "mode_puzzle_highlight.png"),
    ("SURVIVAL.png",  "mode_survival.png",  "mode_survival_highlight.png"),
]

ALPHA_CUT = 8   # 判定「可见像素」的 alpha 阈值


def visible_bbox(im):
    a = im.split()[-1].point(lambda v: 255 if v > ALPHA_CUT else 0)
    box = a.getbbox()
    if box is None:
        raise SystemExit("图里没有可见像素")
    return box


def normalize(src_path, ref_path, dst_path):
    """把 src 规整成 ref 的画布尺寸 + 可见外框后写到 dst。

    返回 (画布尺寸, 源尺寸, 源外框, 目标外框)。ref 先读完再写，允许 ref == dst。
    """
    ref = Image.open(ref_path).convert("RGBA")
    src = Image.open(src_path).convert("RGBA")

    bb = visible_bbox(ref)
    hb = visible_bbox(src)

    fit = src.crop(hb).resize((bb[2] - bb[0], bb[3] - bb[1]), Image.LANCZOS)

    canvas = Image.new("RGBA", ref.size, (0, 0, 0, 0))
    canvas.paste(fit, (bb[0], bb[1]))
    canvas.save(dst_path)
    return ref.size, src.size, hb, bb


def main():
    # 底图先替换，高光再按新底图对齐
    for src_name, base_name in BASE_JOBS:
        src = os.path.join(SRC, src_name)
        base = os.path.join(OUT, base_name)
        if not os.path.exists(src):
            raise SystemExit("缺少源图：" + src)
        size, raw, hb, bb = normalize(src, base, base)
        print("[底图] %-18s %s -> 覆盖 %s  外框 src=%s dst=%s"
              % (src_name, raw, size, hb, bb))

    for src_name, base_name, dst_name in JOBS:
        src = os.path.join(SRC, src_name)
        base = os.path.join(OUT, base_name)
        dst = os.path.join(OUT, dst_name)
        if not os.path.exists(src):
            raise SystemExit("缺少源图：" + src)
        size, raw, hb, bb = normalize(src, base, dst)
        print("[高光] %-18s %s -> 对齐到 %s  外框 src=%s dst=%s"
              % (src_name, raw, size, hb, bb))


if __name__ == "__main__":
    main()
