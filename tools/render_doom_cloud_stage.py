#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""核弹菇爆炸 · 按用户给定的舞台坐标重新拼装（V174 预研）。

用户口径（2026-11-09 22:01）：

  1. 一格 = 75 x 88 px（约数，以实际素材为准）。
  2. 弹坑在格子正中，缩到 60 x 42，居中。
  3. 以**弹坑底部中心**为原点，上 / 右为正向。
  4. (0, 9) = DoomShroomExplosionBase 的**下沿中心**；Base 宽 133，三帧循环。
  5. 柱子画在 Base **下面**（层级低于 Base、高于弹坑）：
     缩放 106 x 135，柱底中心在 Base 底中心上方 11px，即 (0, 20)。
     柱宽固定 106，随时间向上长高，末帧到 216 高。
  6. 烟雾团约 17 朵，整体挂在**柱顶中心**，层级高于柱；
     每朵自身不断旋转；越靠前颜色越深（同造型黑色位图 ~65% 正片叠底）。
  7. 先用 PC 模型渲一体成形 PNG 动画看效果。

坐标一律用「舞台坐标」：原点在弹坑底中心，y 向上为正，单位=像素。
输出：
  frames/cloud_%04d.png   透明背景的单帧（弹坑+柱+Base+云）
  cloud_sheet.png         精灵表（8 列）
  cloud_preview.gif/.mp4  叠草地背景的整体效果
  annotated.png           单帧 + 参数标注（核对用）
  stage_report.json       全部实际取值
"""
import argparse
import json
import math
import random
import shutil
from pathlib import Path

from PIL import Image, ImageDraw

# ---------------------------------------------------------------- 常量
CELL_W, CELL_H = 75.0, 88.0

CRATER_W, CRATER_H = 60.0, 42.0

BASE_W = 119.7                           # v178: 133 * 0.9，只压宽
BASE_H = 72.0                            # 原 133 宽时的等比高，高度保持不变
BASE_BOTTOM_Y = 9.0                       # 下沿中心，相对弹坑底
BASE_FRAME_SEC = 0.10                     # 三帧循环，10fps
BASE_N = 3

STEM_W = 106.0
STEM_W0_RATIO = 0.90          # 柱宽从 90% 长到 100%
STEM_H0 = 135.0
STEM_H1 = 216.0 * 0.95      # 用户要求最高点降 5%
STEM_BOTTOM_Y = BASE_BOTTOM_Y + 11.0      # (0, 20)

CLOUD_N = 17
CLOUD_GROW_SEC = 1.70                     # 柱长到 216 的时长
DURATION = 2.00
FPS = 30

DARK_BASE = 0.40                          # 所有云的基线变暗（原版边缘也不亮）
DARK_FRONT = 0.65                         # 最前面那朵的变暗量
TEXT_W = 159.0                            # 「轰隆!!」**字形**宽度（用户指定）
TEXT_BOTTOM_Y = 40.0                      # 字形下边缘距弹坑底（不用上下居中）
SEED = 20261109

ROOT = Path(__file__).resolve().parent.parent
EFF = ROOT / "assets-src" / "effects"

# 画布：原点（弹坑底中心）放这里
CANVAS_W, CANVAS_H = 360, 470
ORIGIN_X, ORIGIN_Y = 180.0, 420.0


def load(rel):
    return Image.open(EFF / rel).convert("RGBA")


def scaled(im, w, h=None):
    if h is None:
        h = w * im.height / im.width
    return im.resize((max(1, int(round(w))), max(1, int(round(h)))), Image.LANCZOS)


def darken(im, amount):
    """同造型黑色位图以 `amount` 不透明度正片叠底 —— 遮罩跟随 alpha，不出现方框。"""
    if amount <= 0.001:
        return im
    r, g, b, a = im.split()
    k = 1.0 - amount
    lut = [int(v * k) for v in range(256)]
    return Image.merge("RGBA", (r.point(lut), g.point(lut), b.point(lut), a))


def paste_center(canvas, im, cx, cy):
    """cx/cy = 图像中心在画布坐标。"""
    canvas.alpha_composite(im, (int(round(cx - im.width / 2.0)),
                                int(round(cy - im.height / 2.0))))


def paste_bottom_center(canvas, im, cx, bottom_y):
    canvas.alpha_composite(im, (int(round(cx - im.width / 2.0)),
                                int(round(bottom_y - im.height))))


def s2c(x, y):
    """舞台坐标 -> 画布坐标（y 向上转 y 向下）。"""
    return ORIGIN_X + x, ORIGIN_Y - y


GOLDEN = math.pi * (3.0 - math.sqrt(5.0))

# 云帽在 3D 里是一个**扁椭球体**（体积），不是一个平面圆盘：
#   RX / RY / RZ = 椭球半径，CY = 球心相对柱顶的高度。
# 柱从球心下方穿进来，所以球的下半部（y<0）横向收窄，形成蘑菇头收腰。
CAP_RX, CAP_RY, CAP_RZ = 88.0, 40.0, 44.0
CAP_CY = -26.0            # 用户要求所有云整体下移 66px（40 -> -26）
CAP_BOTTOM_SQUEEZE = 0.80      # y<0 时 x 乘以该系数


def make_clouds():
    """17 朵云：**中心聚拢 4 朵 + 外围一圈环 13 朵**，真 3D 采样后弱透视投影。

    真实核爆云帽是「中心上升气流 + 外围涡环」：
      * 中心 4 朵聚在柱顶正上方（花蕊），彼此错开一点；
      * 外围 13 朵在一圈水平涡环上（纬度 v 在赤道附近摆动），
        投影到屏幕就是一环，环的前半 z>0 更近、更大、更深。
    这样既不是平面圆盘，也不是均匀球壳，而是有「心 + 环」的纵深结构。
    """
    rng = random.Random(SEED)
    raw = []

    # 「星系」布局：中心像太阳（云密），外围像行星（云疏），整体压扁成飞盘。
    # 手工给坐标而不是极坐标撒点 —— 用户要的正是「中心多、边上少」的密度梯度。
    CORE = [   # 太阳：7 朵挤在半径 24 内
        (0, 2, 0.48), (-13, 11, 0.44), (14, 9, 0.44),
        (-7, 23, 0.42), (9, 25, 0.42), (-18, -9, 0.40), (17, -7, 0.40),
    ]
    MID = [    # 内行星带：6 朵
        (42, 15, 0.42), (-44, 13, 0.42), (27, 34, 0.40),
        (-29, 32, 0.40), (3, -26, 0.42), (50, -19, 0.40),
    ]
    OUT = [    # 外行星：4 朵，拉远、放大（原来太小）
        (84, 9, 0.40), (-86, 5, 0.40), (64, 34, 0.38), (-66, -28, 0.38),
    ]
    # 中心也给一段 z 梯度，否则 7 朵全是最深一档，糊成一片黑
    for group, zlo, zhi in ((CORE, 0.55, 0.95), (MID, 0.25, 0.70), (OUT, 0.0, 0.38)):
        for x, y, sc in group:
            raw.append(dict(
                x=x + rng.uniform(-3, 3),
                y=y + rng.uniform(-3, 3),
                z=rng.uniform(zlo, zhi) * CAP_RZ,
                s=sc * rng.uniform(0.97, 1.03),
                main=(group is CORE),
            ))

    zs = [p["z"] for p in raw]
    zmin, zmax = min(zs), max(zs)
    zspan = max(1e-3, zmax - zmin)

    out = []
    for p in raw:
        t = (p["z"] - zmin) / zspan           # 0 = 最远, 1 = 最近
        persp = 0.86 + 0.28 * t               # 近大远小
        # 飞碟状：横向 +10%、纵向 -10%（原版就是扁宽的飞碟轮廓）
        sx = p["x"] * persp * 1.10
        sy = p["y"] * persp * 0.90
        if p["y"] < 0.0:                      # 下半部收窄 -> 蘑菇头收腰
            sx *= CAP_BOTTOM_SQUEEZE
        # 自转方向：左侧 80% **顺时针**（Pillow 负角），右侧 80% **逆时针**（正角）。
        # 用户 2026-11-09 修正过：先前写反了。
        prefer = -1.0 if sx < 0 else 1.0
        sign = prefer if rng.random() < 0.8 else -prefer
        out.append(dict(
            ox=sx, oy=sy,
            w=147.0 * p["s"] * persp,
            z=t,
            flip=rng.random() < 0.45,
            spin0=rng.uniform(0, 360),
            omega=sign * rng.uniform(14.0, 44.0),
            main=p["main"],
        ))

    out.sort(key=lambda c: c["z"])            # 远的先画，近的后画
    for c in out:
        d = DARK_BASE + (DARK_FRONT - DARK_BASE) * (c["z"] ** 1.6)
        if c["oy"] < 0.0:                     # 下方远的云再稍微暗一点
            d += 0.05
        c["dark"] = min(0.72, d)
    return out


def _ease(age):
    t = min(1.0, age / CLOUD_GROW_SEC) if CLOUD_GROW_SEC > 0 else 1.0
    return 1.0 - (1.0 - t) ** 2


def stem_width_ratio(age):
    return STEM_W0_RATIO + (1.0 - STEM_W0_RATIO) * _ease(age)


def cloud_scale(age):
    """每朵云自身 80% -> 120%，曲线用 t^2.2 做「前慢后快」。"""
    t = min(1.0, age / CLOUD_GROW_SEC) if CLOUD_GROW_SEC > 0 else 1.0
    return 0.80 + 0.40 * (t ** 2.2)


def radial_spread(age):
    """离心力：所有云随时间长开，外圈比内圈多飘一点。"""
    t = min(1.0, age / CLOUD_GROW_SEC) if CLOUD_GROW_SEC > 0 else 1.0
    return 0.90 + 0.16 * (t ** 1.6)


def stem_height(age):
    t = min(1.0, age / CLOUD_GROW_SEC) if CLOUD_GROW_SEC > 0 else 1.0
    ease = 1.0 - (1.0 - t) ** 2
    return STEM_H0 + (STEM_H1 - STEM_H0) * ease


def render(age, clouds=None, with_crater=True, with_stem=True, with_base=True,
           with_clouds=True):
    clouds = clouds or CLOUDS
    canvas = Image.new("RGBA", (CANVAS_W, CANVAS_H), (0, 0, 0, 0))

    # 1) 弹坑：60x42，底部中心在原点
    if with_crater:
        cr = load("crater/crater.png")
        cel = cr.crop((0, 0, cr.width // 2, cr.height))
        im = scaled(cel, CRATER_W, CRATER_H)
        paste_bottom_center(canvas, im, *s2c(0, 0))

    # 2) 柱子：底 (0,20)，宽 90%->100%、高 135->205，向上长高（层级最低，先画）
    h = stem_height(age)
    wratio = stem_width_ratio(age)
    if with_stem:
        stem = load("doom_explosion/DoomShroomExplosionStem.png")
        im = scaled(stem, STEM_W * wratio, h)
        bx, by = s2c(0, STEM_BOTTOM_Y)
        paste_bottom_center(canvas, im, bx, by)

    # 3) Base：133 宽，下沿 (0,9)，三帧循环（盖住柱底）
    if with_base:
        base = load("doom_explosion/DoomShroomExplosionBase.png")
        fw = base.width // BASE_N
        f = int(age / BASE_FRAME_SEC) % BASE_N
        fr = base.crop((f * fw, 0, (f + 1) * fw, base.height))
        im = scaled(fr, BASE_W, BASE_H)      # v178：宽高独立，不按原图比例
        bx, by = s2c(0, BASE_BOTTOM_Y)
        paste_bottom_center(canvas, im, bx, by)

    # 4) 云团：整体中心 = 柱顶，各自旋转，越靠前越深
    if with_clouds:
        top_y = STEM_BOTTOM_Y + h
        ccx, ccy = s2c(0, top_y + CAP_CY)
        sp = radial_spread(age)
        for c in clouds:
            im = scaled(load("doom_explosion/DoomShroomExplosionTop.png"), c["w"])
            if c.get("flip"):
                im = im.transpose(Image.FLIP_LEFT_RIGHT)
            cg = cloud_scale(age)
            if cg != 1.0:
                im = im.resize((max(1, int(im.width * cg)), max(1, int(im.height * cg))),
                               Image.LANCZOS)
            im = im.rotate(c["spin0"] + c["omega"] * age, resample=Image.BICUBIC,
                           expand=True)
            im = darken(im, c["dark"])
            paste_center(canvas, im, ccx + c["ox"] * sp, ccy - c["oy"] * sp)
    return canvas


def grass_bg():
    bg = Image.new("RGBA", (CANVAS_W, CANVAS_H), (108, 168, 92, 255))
    d = ImageDraw.Draw(bg)
    ox, oy = s2c(0, 0)
    # 一格 75x88，画出来方便核对比例
    for i in range(-6, 7):
        x = ox + i * CELL_W
        d.line([(x, 0), (x, CANVAS_H)], fill=(98, 150, 82, 255))
    for j in range(-6, 7):
        y = oy + j * CELL_H
        d.line([(0, y), (CANVAS_W, y)], fill=(98, 150, 82, 255))
    return bg


def composite(age, clouds=None, with_text=True):
    bg = grass_bg()
    fg = render(age, clouds)
    bg.alpha_composite(fg)
    if with_text:
        # 全屏级演出只用于看整体观感，不进一体 PNG。
        # 口径：字形宽 159、水平居中对柱、字形下边缘距弹坑底 40、压在最上层。
        txt = load("doom_explosion/Doom.png")
        bb = txt.getchannel("A").getbbox()
        gw = max(1, bb[2] - bb[0])
        k = TEXT_W / gw
        im = txt.resize((max(1, round(txt.width * k)), max(1, round(txt.height * k))),
                        Image.LANCZOS)
        x = ORIGIN_X - im.width / 2.0
        y = ORIGIN_Y - TEXT_BOTTOM_Y - bb[3] * k
        # 抖动：原版 Sprite2DEffect(shake, interval 0.05, spread 2,2) 每 0.05s
        # 在 ±spread 内重取一次 Offset。确定性步进，避免帧率变化时乱跳。
        step = int(age / 0.05)
        jx = ((step * 37) % 5 - 2) * 0.8
        jy = ((step * 53) % 5 - 2) * 0.8
        bg.alpha_composite(im, (int(round(x + jx)), int(round(y + jy))))
    return bg.convert("RGB")


def annotate():
    age = CLOUD_GROW_SEC
    canvas = grass_bg()
    canvas.alpha_composite(render(age))
    d = ImageDraw.Draw(canvas)

    def mark(x, y, color, text):
        cx, cy = s2c(x, y)
        d.ellipse([cx - 3, cy - 3, cx + 3, cy + 3], fill=color)
        d.text((cx + 6, cy - 6), text, fill=color)

    ox, oy = s2c(0, 0)
    d.line([(ox - 120, oy), (ox + 120, oy)], fill=(30, 30, 30), width=2)
    d.line([(ox, oy + 60), (ox, oy - 300)], fill=(30, 30, 30), width=1)
    mark(0, 0, (200, 30, 30), "origin: crater bottom-center")
    mark(0, 9, (30, 90, 220), "Base bottom (0,9)  w=133")
    mark(0, STEM_BOTTOM_Y, (150, 30, 160), "Stem bottom (0,20)")
    mark(0, STEM_BOTTOM_Y + STEM_H1, (20, 130, 60), "Stem top / cloud center (0,236)")
    d.rectangle([ox - CRATER_W / 2, oy - CRATER_H, ox + CRATER_W / 2, oy],
                outline=(200, 30, 30))
    d.text((ox - CRATER_W / 2, oy + 3), "crater 60x42", fill=(200, 30, 30))
    d.text((10, 8), "V174 stage layout  (cell 75x88, origin = crater bottom-center)",
           fill=(20, 20, 20))
    d.text((10, 24), "Base 133w 3-frame loop | Stem 106x135 -> 216 | 17 clouds @ stem top",
           fill=(20, 20, 20))
    return canvas.convert("RGB")


def anim(out, fps=FPS, duration=DURATION):
    import subprocess
    n = max(2, int(round(duration * fps)))
    fdir = out / "frames"
    if fdir.exists():
        fdir.mkdir(exist_ok=True)
    else:
        fdir.mkdir(parents=True, exist_ok=True)
    frames = []
    for i in range(n):
        im = render(i / fps)
        im.save(fdir / ("cloud_%04d.png" % i))
        frames.append(composite(i / fps))

    gw, gh = int(CANVAS_W * 0.85), int(CANVAS_H * 0.85)
    base = frames[min(n - 1, int(n * 0.2))].resize((gw, gh), Image.LANCZOS)
    pal = base.quantize(colors=200, method=Image.MEDIANCUT)
    gif_frames = [f.resize((gw, gh), Image.LANCZOS).quantize(
        palette=pal, dither=Image.FLOYDSTEINBERG) for f in frames]
    gif = out / "cloud_preview.gif"
    gif_frames[0].save(gif, save_all=True, append_images=gif_frames[1:],
                       duration=int(1000 / fps), loop=0, optimize=True, disposal=2)
    print("saved", gif, gif.stat().st_size // 1024, "KB")

    tmp = out / "_mp4frames"
    tmp.mkdir(parents=True, exist_ok=True)
    for i, f in enumerate(frames):
        f.save(tmp / ("f%04d.png" % i))
    mp4 = out / "cloud_preview.mp4"
    try:
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-framerate", str(fps),
                        "-i", str(tmp / "f%04d.png"), "-c:v", "libx264",
                        "-pix_fmt", "yuv420p", "-crf", "18", "-movflags", "+faststart",
                        str(mp4)], check=True)
        print("saved", mp4, mp4.stat().st_size // 1024, "KB")
    except Exception as ex:
        print("mp4 skipped:", ex)

    cols = 8
    rows = math.ceil(n / cols)
    tw, th = CANVAS_W // 2, CANVAS_H // 2
    sheet = Image.new("RGB", (cols * tw, rows * th), (238, 238, 242))
    for i in range(n):
        r, c = divmod(i, cols)
        sheet.paste(frames[i].resize((tw, th), Image.LANCZOS), (c * tw, r * th))
    sheet.save(out / "cloud_sheet.png")
    print("saved", out / "cloud_sheet.png")


def report(out):
    clouds = CLOUDS
    data = dict(
        cell=[CELL_W, CELL_H],
        crater=dict(size=[CRATER_W, CRATER_H], anchor="cell center",
                    bottom_center=[0, 0]),
        base=dict(width=BASE_W, height=BASE_H, bottom_center=[0, BASE_BOTTOM_Y],
                  frames=BASE_N, frame_sec=BASE_FRAME_SEC, loop=True),
        stem=dict(width=STEM_W, height=[STEM_H0, STEM_H1],
                  bottom_center=[0, STEM_BOTTOM_Y],
                  note="bottom = base bottom + 11; width fixed"),
        clouds=dict(count=CLOUD_N, main=7, small=10,
                    center="stem top center", dark_front=DARK_FRONT,
                    layers=[dict(ox=round(c["ox"], 1), oy=round(c["oy"], 1),
                                 w=round(c["w"], 1), dark=round(c["dark"], 3),
                                 omega=round(c["omega"], 1)) for c in clouds]),
        duration=DURATION, fps=FPS,
        canvas=[CANVAS_W, CANVAS_H], origin=[ORIGIN_X, ORIGIN_Y],
    )
    (out / "stage_report.json").write_text(
        json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    print("saved", out / "stage_report.json")


CLOUDS = make_clouds()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="work/doom-cloud-v174")
    ap.add_argument("--no-anim", action="store_true")
    args = ap.parse_args()
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)

    annotate().save(out / "annotated.png")
    print("saved", out / "annotated.png")
    composite(CLOUD_GROW_SEC).resize((CANVAS_W * 2, CANVAS_H * 2),
                                     Image.LANCZOS).save(out / "single_late.png")
    print("saved", out / "single_late.png")
    composite(0.35).resize((CANVAS_W * 2, CANVAS_H * 2),
                           Image.LANCZOS).save(out / "single_early.png")
    print("saved", out / "single_early.png")
    report(out)
    if not args.no_anim:
        anim(out)


if __name__ == "__main__":
    main()
