#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""核弹菇爆炸演出（V173）的 PC 复现探针。

目的：在不跑 Vita 的前提下，把 battle_render.c::draw_impacts() kind 20..24
与 draw_doom_screen_fx() 的公式**逐行**复现成图片，用来核对：

  * Base 471x85 是否按 3 帧连续播放（不是三个并排粒子）
  * 底座 / 柱 / 云顶团簇的水平居中是否漏乘各自 scale
  * 坑洞（crater）与蘑菇的层次关系
  * 全屏淡紫加深（DarkSlateBlue #483D8B, 0.5s, rise=false）的强度曲线
  * 漫画拟声字（Doom.png「轰隆!!」）的位置 / 弹出 / 抖动

素材全部从 assets-src/effects 读原版粒子贴图；本脚本只做合成预览，
不写回任何正式资源。

用法：
  python tools/render_doom_show_probe.py --out work/doom-show-v1
"""
import argparse
import math
from pathlib import Path

from PIL import Image, ImageDraw

# ---- 与 battle_render.c 保持一致的常量 ----------------------------------
SCREEN_W, SCREEN_H = 960, 544
WORLD_SCALE = 544.0 / 600.0

DOOM_FLASH_SEC = 0.5
# v191（2026-11-10 用户要求）：紫色再明显 30%（0.62 -> 0.806），
# 震屏力度 5 -> 6（「再强烈一点点」）。
DOOM_FLASH_PEAK = 0.806
DOOM_FLASH_RGB = (72, 61, 139)          # Colors.DarkSlateBlue

# v191 新增：寒冰菇类植物用同一套曲线，只把色相换成冰蓝。
COLD_FLASH_RGB = (38, 94, 164)
# 实际使用哪一种由 --cold 切换；默认紫色（毁灭菇）。
FLASH_RGB = DOOM_FLASH_RGB
# 峰值系数：1.0 = 标准；0.5 = 寒冰炮的弱化版（--alpha-scale 0.5）。
FLASH_SCALE = 1.0

DOOM_BASE_FRAME_SEC = 0.085
DOOM_BASE_SCALE = 1.45
DOOM_STEM_SCALE = 0.60
DOOM_TXT_SEC = 1.05
DOOM_TXT_POP_SEC = 0.10

DOOM_SHAKE_FORCE = 6.0
DOOM_SHAKE_STEP_SEC = 0.05
DOOM_SHAKE_STEPS = 4

TOPS = [
    (0.0, -200.0, 1.00),
    (-58.0, -176.0, 0.86),
    (60.0, -180.0, 0.88),
    (-30.0, -258.0, 0.72),
    (34.0, -262.0, 0.70),
]

ROOT = Path(__file__).resolve().parent.parent
EFF = ROOT / "assets-src" / "effects"


def S(v):
    return v * WORLD_SCALE


def load(rel):
    return Image.open(EFF / rel).convert("RGBA")


def grow_fade(age, life=2.0):
    """与 C 侧一致：按绝对秒，不按 age/life 归一化。"""
    grow = age / 0.22 if age < 0.22 else 1.0
    grow = max(0.0, grow)
    fade = (life - age) / 0.55 if age > life - 0.55 else 1.0
    return age, grow, max(0.0, min(1.0, fade))


def blit_alpha(canvas, im, xy, alpha):
    if alpha >= 0.999:
        canvas.alpha_composite(im, (int(xy[0]), int(xy[1])))
        return
    if alpha <= 0.004:
        return
    cp = im.copy()
    a = cp.getchannel("A").point(lambda v: int(v * alpha))
    cp.putalpha(a)
    canvas.alpha_composite(cp, (int(xy[0]), int(xy[1])))


def scaled(im, sx, sy=None):
    sy = sx if sy is None else sy
    w = max(1, int(round(im.width * sx)))
    h = max(1, int(round(im.height * sy)))
    return im.resize((w, h), Image.LANCZOS)


def draw_cloud(canvas, age, cx, cy, life=2.0):
    """复现 draw_impacts() 的 kind 20..24 分支（不含坑洞与字）。"""
    t, grow, fade = grow_fade(age, life)
    alpha = fade

    # (1) Base：三帧连续播放，只取当前格 157x85
    base = load("doom_explosion/DoomShroomExplosionBase.png")
    bf = max(0, min(2, int(age / DOOM_BASE_FRAME_SEC)))
    frame = base.crop((bf * 157, 0, (bf + 1) * 157, 85))
    bg = DOOM_BASE_SCALE * grow
    if bg > 0.01:
        im = scaled(frame, S(bg))
        x = cx - im.width * 0.5
        y = cy - S(85.0 * bg) + S(2.0)
        blit_alpha(canvas, im, (x, y), alpha)

    # (2) Stem
    stem = load("doom_explosion/DoomShroomExplosionStem.png")
    sg = DOOM_STEM_SCALE * grow
    if sg > 0.01:
        im = scaled(stem, S(sg))
        x = cx - im.width * 0.5
        y = cy - S(229.0 * sg) + S(12.0)
        blit_alpha(canvas, im, (x, y), alpha)

    # (3) Top 团簇
    top = load("doom_explosion/DoomShroomExplosionTop.png")
    for dx, dy, s in TOPS:
        g = s * grow
        if g <= 0.01:
            continue
        im = scaled(top, S(g))
        x = cx + S(dx * grow) - im.width * 0.5
        y = cy + S(dy * grow) - im.height * 0.5
        blit_alpha(canvas, im, (x, y), alpha)


def draw_crater(canvas, cx, cy):
    """draw_craters() 的白天地面分支：crater.png cel0，180x61（2 cel）。"""
    cr = load("crater/crater.png")
    cel = cr.crop((0, 0, cr.width // 2, cr.height))
    # 原版按格子等比铺开；这里用格宽 80 / 格高 100 的口径近似。
    cw, ch = S(80.0), S(100.0)
    bw = cw * (cel.width / 80.0)
    bh = ch * (cel.height / 100.0)
    im = cel.resize((max(1, int(bw)), max(1, int(bh))), Image.LANCZOS)
    # 爆炸点在格心；坑洞贴图以格心为基准居中，底边压在脚线附近。
    x = cx - im.width * 0.5
    y = cy + ch * 0.02
    blit_alpha(canvas, im, (x, y), 1.0)


def draw_flash(canvas, age):
    if age >= DOOM_FLASH_SEC:
        return
    k = max(0.0, 1.0 - age / DOOM_FLASH_SEC)
    a = int(DOOM_FLASH_PEAK * FLASH_SCALE * k * 255 + 0.5)
    if a <= 0:
        return
    ov = Image.new("RGBA", canvas.size, FLASH_RGB + (a,))
    canvas.alpha_composite(ov)


def draw_text(canvas, age, cx, cy, idx=0, hypno=False):
    if age >= DOOM_TXT_SEC:
        return
    name = "doom_explosion/HypnoDoom.png" if hypno else "doom_explosion/Doom.png"
    im0 = load(name)
    pop = min(1.0, age / DOOM_TXT_POP_SEC) if age < DOOM_TXT_POP_SEC else 1.0
    sc = (1.12 - 0.24 * pop) * WORLD_SCALE
    fade = (DOOM_TXT_SEC - age) / 0.25 if age > DOOM_TXT_SEC - 0.25 else 1.0
    fade = max(0.0, min(1.0, fade))
    step = int(age / 0.05)
    jx = ((step * 37 + idx * 11) % 5 - 2) * 0.8
    jy = ((step * 53 + idx * 7) % 5 - 2) * 0.8
    im = scaled(im0, sc)
    w = 200.0 * sc
    x = cx + S(jx) - w * 0.5
    y = cy - S(72.0) + S(jy) - w * 0.5
    blit_alpha(canvas, im, (x, y), fade)


def shake(age, idx=0):
    if age >= DOOM_SHAKE_STEP_SEC * DOOM_SHAKE_STEPS:
        return 0.0, 0.0
    step = int(age / DOOM_SHAKE_STEP_SEC)
    mag = DOOM_SHAKE_FORCE
    for _ in range(step):
        mag = -mag * 0.5
    return (mag * (0.7071 if idx & 1 else -0.7071), mag * 0.7071)


def frame_at(age, cx, cy, with_cloud=True, with_flash=True, with_text=True,
             shake_bg=True):
    canvas = Image.new("RGBA", (SCREEN_W, SCREEN_H), (108, 168, 92, 255))

    sx, sy = shake(age)
    ox, oy = S(sx), S(sy)
    # 震屏是 Camera2D.Offset，整个画面一起位移（含背景格线）；
    # 早先只挪云会让云看起来自己在抖，不像镜头震。
    bx, by = (ox, oy) if shake_bg else (0.0, 0.0)
    d = ImageDraw.Draw(canvas)
    for i in range(-2, int(SCREEN_W / S(80)) + 3):
        x = bx + i * S(80)
        d.line([(x, 0), (x, SCREEN_H)], fill=(98, 150, 82, 255))
    for j in range(-2, int(SCREEN_H / S(98)) + 3):
        y = by + j * S(98)
        d.line([(0, y), (SCREEN_W, y)], fill=(98, 150, 82, 255))

    px, py = cx + ox, cy + oy

    draw_crater(canvas, px, py)
    if with_cloud:
        draw_cloud(canvas, age, px, py)
    if with_flash:
        draw_flash(canvas, age)
    if with_text:
        draw_text(canvas, age, px, py)
    return canvas.convert("RGB")


def timeline(out, cx, cy, times):
    ims = [frame_at(a, cx, cy) for a in times]
    cols = 4
    rows = math.ceil(len(ims) / cols)
    tw, th = SCREEN_W // 2, SCREEN_H // 2
    pad, top = 8, 26
    sheet = Image.new("RGB", (cols * (tw + pad) + pad,
                              rows * (th + top + pad) + pad), (238, 238, 242))
    d = ImageDraw.Draw(sheet)
    for i, (im, a) in enumerate(zip(ims, times)):
        r, c = divmod(i, cols)
        x = pad + c * (tw + pad)
        y = pad + r * (th + top + pad) + top
        sheet.paste(im.resize((tw, th), Image.LANCZOS), (x, y))
        d.text((x, y - 16), "t=%.2fs  frame=%d" % (a, min(2, int(a / DOOM_BASE_FRAME_SEC))),
               fill=(20, 20, 20))
    sheet.save(out)
    print("saved", out, sheet.size)


def curves(out):
    """染色 alpha 与震屏位移曲线。"""
    W, H = 720, 300
    im = Image.new("RGB", (W, H), (250, 250, 252))
    d = ImageDraw.Draw(im)
    d.line([(50, 20), (50, H - 40)], fill=(30, 30, 30))
    d.line([(50, H - 40), (W - 20, H - 40)], fill=(30, 30, 30))
    d.text((52, 4), "alpha: old purple .62 (grey) / new purple .806 / new ice-blue .806",
           fill=(20, 20, 20))
    n = 120
    for i in range(n):
        t = i / (n - 1) * 1.2
        k = max(0.0, 1.0 - t / DOOM_FLASH_SEC) if t < DOOM_FLASH_SEC else 0.0
        sx, sy = shake(t)
        pts = []
        for val, col, scale in ((0.62 * k, (150, 150, 160), 1.0),
                                (DOOM_FLASH_PEAK * k, (72, 61, 139), 1.0),
                                (DOOM_FLASH_PEAK * k, (38, 94, 164), 0.995),
                                (sx, (200, 50, 40), 0.02),
                                (sy, (230, 140, 30), 0.02)):
            x = 50 + int(t / 1.2 * (W - 80))
            y = H - 40 - int(val * 200 * scale)
            pts.append((x, y, col))
        for x, y, col in pts:
            d.ellipse([x - 1, y - 1, x + 1, y + 1], fill=col)
    d.text((52, H - 32), "t=0 .. 1.2s   (flash peaks at t=0, shake ends at 0.20s)", fill=(20, 20, 20))
    im.save(out)
    print("saved", out)


def layers(out, age, cx, cy):
    """分层拆解：坑洞 / Base 单帧 / +Stem / +Top / +字。"""
    steps = [
        ("1 crater", False, False, False),
        ("2 +Base f0..2", True, False, False),
        ("3 +Stem", True, False, False),
        ("4 +Top x5", True, False, False),
    ]
    # 用 with_cloud 的阶段性渲染手写，保证与 C 顺序一致
    ims = []
    for label in ("crater", "Base", "Stem", "Top x5", "+DOOM"):
        canvas = Image.new("RGBA", (SCREEN_W, SCREEN_H), (108, 168, 92, 255))
        d = ImageDraw.Draw(canvas)
        for i in range(0, SCREEN_W, int(S(80))):
            d.line([(i, 0), (i, SCREEN_H)], fill=(98, 150, 82, 255))
        for j in range(0, SCREEN_H, int(S(98))):
            d.line([(0, j), (SCREEN_W, j)], fill=(98, 150, 82, 255))
        draw_crater(canvas, cx, cy)
        if label in ("Base", "Stem", "Top x5", "+DOOM"):
            base = load("doom_explosion/DoomShroomExplosionBase.png")
            bf = max(0, min(2, int(age / DOOM_BASE_FRAME_SEC)))
            fr = base.crop((bf * 157, 0, (bf + 1) * 157, 85))
            _, grow, fade = grow_fade(age)
            bg = DOOM_BASE_SCALE * grow
            im = scaled(fr, S(bg))
            blit_alpha(canvas, im, (cx - im.width * 0.5, cy - S(85 * bg) + S(2)), fade)
        if label in ("Stem", "Top x5", "+DOOM"):
            stem = load("doom_explosion/DoomShroomExplosionStem.png")
            _, grow, fade = grow_fade(age)
            sg = DOOM_STEM_SCALE * grow
            im = scaled(stem, S(sg))
            blit_alpha(canvas, im, (cx - im.width * 0.5, cy - S(229 * sg) + S(12)), fade)
        if label in ("Top x5", "+DOOM"):
            top = load("doom_explosion/DoomShroomExplosionTop.png")
            _, grow, fade = grow_fade(age)
            for dx, dy, s in TOPS:
                g = s * grow
                im = scaled(top, S(g))
                blit_alpha(canvas, im, (cx + S(dx * grow) - im.width * 0.5,
                                        cy + S(dy * grow) - im.height * 0.5), fade)
        if label == "+DOOM":
            draw_text(canvas, 0.30, cx, cy)
        ims.append((label, canvas.convert("RGB")))

    tw, th = SCREEN_W // 2, SCREEN_H // 2
    pad, top = 8, 26
    sheet = Image.new("RGB", (len(ims) * (tw + pad) + pad, th + top + pad + 4), (238, 238, 242))
    d = ImageDraw.Draw(sheet)
    for i, (label, im) in enumerate(ims):
        x = pad + i * (tw + pad)
        y = pad + top
        sheet.paste(im.resize((tw, th), Image.LANCZOS), (x, y))
        d.text((x, y - 16), label, fill=(20, 20, 20))
    sheet.save(out)
    print("saved", out, sheet.size)


def anim(out, cx, cy, fps=30, seconds=2.05, scale=0.75):
    """逐帧渲染成 GIF / MP4。全屏染色、震屏、底座三帧、字抖动都按真实时间走。"""
    import shutil
    import subprocess

    n = max(2, int(round(seconds * fps)))
    frames = [frame_at(i / fps, cx, cy) for i in range(n)]
    tw, th = int(SCREEN_W * scale), int(SCREEN_H * scale)

    # GIF：用同一张调色板，避免逐帧量化导致颜色跳动。
    base = frames[min(n - 1, int(n * 0.15))].resize((tw, th), Image.LANCZOS)
    pal = base.quantize(colors=192, method=Image.MEDIANCUT)
    gif_frames = [f.resize((tw, th), Image.LANCZOS).quantize(
        palette=pal, dither=Image.FLOYDSTEINBERG) for f in frames]
    gif = out / "show.gif"
    gif_frames[0].save(gif, save_all=True, append_images=gif_frames[1:],
                       duration=int(1000 / fps), loop=0, optimize=True, disposal=2)
    print("saved", gif, gif.stat().st_size // 1024, "KB")

    # MP4：无损画质，方便逐帧看。
    tmp = out / "_frames"
    if tmp.exists():
        shutil.rmtree(tmp)
    tmp.mkdir()
    for i, f in enumerate(frames):
        f.save(tmp / ("f%04d.png" % i))
    mp4 = out / "show.mp4"
    try:
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-framerate", str(fps),
                        "-i", str(tmp / "f%04d.png"), "-c:v", "libx264",
                        "-pix_fmt", "yuv420p", "-crf", "18", "-movflags", "+faststart",
                        str(mp4)], check=True)
        print("saved", mp4, mp4.stat().st_size // 1024, "KB")
    except Exception as ex:
        print("mp4 skipped:", ex)
    shutil.rmtree(tmp)


def main():
    global FLASH_RGB, FLASH_SCALE
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="work/doom-show-v1")
    ap.add_argument("--anim", action="store_true", help="额外输出 show.gif / show.mp4")
    ap.add_argument("--fps", type=int, default=30)
    ap.add_argument("--seconds", type=float, default=2.05)
    ap.add_argument("--cold", action="store_true",
                    help="改画寒冰菇的冰蓝闪（同一套曲线，只换色相）")
    ap.add_argument("--alpha-scale", type=float, default=1.0,
                    help="染色峰值系数，0.5 = 寒冰炮的弱化版（CC 侧 COLD_FLASH_WEAK）")
    args = ap.parse_args()
    if args.cold:
        FLASH_RGB = COLD_FLASH_RGB
    FLASH_SCALE = args.alpha_scale
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)

    cx, cy = 480.0, 400.0     # 爆炸点（世界坐标 = 屏幕坐标 / WORLD_SCALE 的反算）
    times = [0.02, 0.06, 0.12, 0.20, 0.30, 0.55, 0.95, 1.55]
    timeline(out / "show_timeline.png", cx, cy, times)
    curves(out / "curves.png")
    layers(out / "layers.png", 0.22, cx, cy)

    # 单帧大图（看清拼接）
    big = frame_at(0.22, cx, cy)
    big.resize((SCREEN_W * 2, SCREEN_H * 2), Image.LANCZOS).save(out / "single_t0.22.png")
    print("saved", out / "single_t0.22.png")

    if args.anim:
        anim(out, cx, cy, args.fps, args.seconds)


if __name__ == "__main__":
    main()
