#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""核弹菇（DoomShroom）爆炸蘑菇云的 PC 渲染探针。

按 native/src/battle/battle_render.c::draw_impacts() 里 kind 20..24 的
绘制公式，把三段粒子贴图在 PC 上合成出时间轴，用来对照原版
`.godot/exported/.../DoomShroomExplosion.scn` 的粒子语义。

不修改任何正式资源，只输出到 --out 目录。用法：

  PY="C:/Users/58330/AppData/Local/Programs/Python/Python312/python.exe"
  $PY tools/render_doom_cloud_probe.py --out work/doom-cloud-v1

输出：
  current_timeline.png   当前 C 渲染的 6 个时刻（含爆炸点中心线）
  centered_compare.png   当前 vs 仅修正水平居中，同一时刻并排
  base_sheet.png         Base 471x85 其实是 3 个 157px 粒子的横向条带
  missing_doom.png       .scn 里有、当前 C 侧完全没画的 Doom / HypnoDoom 拟声字
  source_textures.png    5 种变体的三段粒子贴图总览
"""
import argparse
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / 'assets-src' / 'effects' / 'doom_explosion'
S = 544.0 / 600.0            # 与 native 的 WORLD_SCALE 一致

VARIANTS = {
    20: ('DoomShroomExplosionBase.png',
         'DoomShroomExplosionStem.png',
         'DoomShroomExplosionTop.png'),
    21: ('DoomShroomF_Explosion_Base.png',
         'DoomShroomF_Explosion_Stem.png',
         'DoomShroomF_Explosion_Top.png'),
    22: ('DoomShroomGaExplosionBase.png',
         'DoomShroomGaExplosionStem.png',
         'DoomShroomGaExplosionTop.png'),
    23: ('HypnoDoomShroom_Explosion_Base.png',
         'HypnoDoomShroom_Explosion_Stem.png',
         'HypnoDoomShroom_Explosion_Top.png'),
    24: ('TabooDoomShroomExplosionBase.png',
         'TabooDoomShroomExplosionStem.png',
         'TabooDoomShroomExplosionTop.png'),
}

# (源宽, 源高, 左移量 dx, 上移量 dy, 缩放 k, dy 是否乘 grow)
# 与 battle_render.c:1649-1659 逐项对应。
LAYERS = (
    (471.0, 85.0, 235.5, 18.0, 0.42, False),
    (136.0, 229.0, 68.0, 145.0, 0.56, True),
    (147.0, 157.0, 73.5, 245.0, 0.66, True),
)

TIMES = (0.06, 0.12, 0.24, 0.50, 0.72, 0.90)
CELL_W, CELL_H = 330, 330


def checker(size, step=12):
    w, h = size
    im = Image.new('RGBA', (w, h), (214, 214, 220, 255))
    d = ImageDraw.Draw(im)
    for y in range(0, h, step):
        for x in range(0, w, step):
            if (x // step + y // step) % 2 == 0:
                d.rectangle([x, y, x + step - 1, y + step - 1],
                            fill=(238, 238, 243, 255))
    return im


def load(name):
    return Image.open(SRC / name).convert('RGBA')


def t_params(t):
    grow = t / 0.24 if t < 0.24 else 1.0
    fade = (1.0 - t) / 0.28 if t > 0.72 else 1.0
    fade = max(0.0, min(1.0, fade))
    return grow, fade


def compose(kind, t, centered=False, size=(CELL_W, CELL_H)):
    """复现一次 draw_impacts() 的三层合成。返回 RGBA 画布 + 各层偏左量。"""
    grow, fade = t_params(t)
    canvas = checker(size)
    cx, cy = size[0] // 2, size[1] - 55
    offsets = []
    for name, (w, h, dx, dy, k, dy_grows) in zip(VARIANTS[kind], LAYERS):
        scale = S * k * grow
        tw, th = max(1, int(round(w * scale))), max(1, int(round(h * scale)))
        im = load(name).resize((tw, th), Image.LANCZOS)
        if fade < 1.0:
            a = im.getchannel('A').point(lambda v: int(v * fade))
            im.putalpha(a)
        # C 侧：x = v->x - S(dx*grow)；正确居中应为 x = v->x - w*scale/2
        shift = S * dx * grow
        if centered:
            shift = w * scale / 2.0
        yshift = S * (dy * grow if dy_grows else dy)
        x = int(round(cx - shift))
        y = int(round(cy - yshift))
        canvas.alpha_composite(im, (x, y))
        offsets.append((S * dx * grow - w * scale / 2.0))
    d = ImageDraw.Draw(canvas)
    # 爆炸点竖线 + 地面线，让「左飘 / 三段错位」一目了然
    d.line([(cx, 6), (cx, size[1] - 8)], fill=(220, 40, 40, 255), width=1)
    d.line([(8, cy), (size[0] - 8, cy)], fill=(70, 130, 70, 255), width=1)
    return canvas, offsets


def draw_timeline(out):
    cols, rows = len(TIMES), 2
    W, H = cols * CELL_W, rows * (CELL_H + 26) + 34
    sheet = Image.new('RGB', (W, H), (250, 250, 252))
    d = ImageDraw.Draw(sheet)
    d.text((10, 8), 'DoomShroom explosion cloud - CURRENT C RENDER (kind 20) / '
                    'CENTERED FIX  |  red line = blast center, green = ground',
           fill=(20, 20, 20))
    for row, (label, centered) in enumerate((('CURRENT', False),
                                             ('CENTERED (x -= w*scale/2)', True))):
        for col, t in enumerate(TIMES):
            img, offs = compose(20, t, centered)
            x, y = col * CELL_W, 34 + row * (CELL_H + 26)
            sheet.paste(img.convert('RGB'), (x, y + 22))
            d.text((x + 8, y + 4),
                   '%s  t=%.2f  base-left=%+.0fpx stem=%+.0f top=%+.0f' %
                   (label, t, offs[0], offs[1], offs[2]), fill=(20, 20, 20))
    sheet.save(out / 'current_timeline.png')
    print('current_timeline.png', sheet.size)


def draw_compare(out):
    times = (0.30, 0.60, 0.90)
    W, H = 3 * CELL_W, 2 * CELL_H + 70
    sheet = Image.new('RGB', (W, H), (250, 250, 252))
    d = ImageDraw.Draw(sheet)
    d.text((10, 8), 'Left of each pair = current render, right = centered fix. '
                    'Note the base sheet draws THREE bowl arcs.', fill=(20, 20, 20))
    for row, centered in enumerate((False, True)):
        for col, t in enumerate(times):
            img, _ = compose(20, t, centered)
            sheet.paste(img.convert('RGB'), (col * CELL_W, 30 + row * (CELL_H + 20)))
            d.text((col * CELL_W + 8, 30 + row * (CELL_H + 20) - 16),
                   '%s t=%.2f' % ('CENTERED' if centered else 'CURRENT', t),
                   fill=(20, 20, 20))
    sheet.save(out / 'centered_compare.png')
    print('centered_compare.png', sheet.size)


def draw_base_sheet(out):
    im = load('DoomShroomExplosionBase.png')
    z = 3
    big = checker((471 * z, 85 * z), 18)
    big.alpha_composite(im.resize((471 * z, 85 * z), Image.LANCZOS))
    sheet = Image.new('RGB', (471 * z, 85 * z + 60), (250, 250, 252))
    sheet.paste(big.convert('RGB'), (0, 46))
    d = ImageDraw.Draw(sheet)
    d.text((8, 8), 'DoomShroomExplosionBase.png = 471x85 = 3 x 157px particle cells. '
                   'Current C code draws the WHOLE strip as one sprite.',
           fill=(20, 20, 20))
    for i in (1, 2):
        x = i * 157 * z
        d.line([(x, 46), (x, 46 + 85 * z)], fill=(220, 40, 40, 255), width=2)
        d.text((x + 6, 50), 'cell %d' % i, fill=(190, 30, 30))
    d.text((8, 46 + 85 * z + 6), 'cell 0', fill=(190, 30, 30))
    d.text((314 * z, 46 + 85 * z + 6), 'cell 1', fill=(190, 30, 30))
    d.text((628 * z if False else 2 * 157 * z + 6, 46 + 85 * z + 6),
           'cell 2', fill=(190, 30, 30))
    sheet.save(out / 'base_sheet.png')
    print('base_sheet.png', sheet.size)


def draw_missing_doom(out):
    names = ['Doom.png', 'HypnoDoom.png']
    z = 2
    sheet = Image.new('RGB', (2 * 200 * z + 30, 200 * z + 60), (250, 250, 252))
    d = ImageDraw.Draw(sheet)
    d.text((8, 8), 'Original .scn has a "Doom" Sprite2D (Sprite2DEffect.cs, shake). '
                   'kind 20..24 never draws it.', fill=(20, 20, 20))
    for i, n in enumerate(names):
        im = load(n)
        bg = checker((200, 200))
        bg.alpha_composite(im)
        sheet.paste(bg.resize((200 * z, 200 * z), Image.LANCZOS).convert('RGB'),
                    (10 + i * (200 * z + 10), 40))
        d.text((10 + i * (200 * z + 10), 40 + 200 * z + 4), n, fill=(20, 20, 20))
    sheet.save(out / 'missing_doom.png')
    print('missing_doom.png', sheet.size)


def draw_suggested(out):
    """示意：三段居中 + Base 只取一个粒子 cell + 补上 Doom 拟声字。

    注意这是「观感示意」，不是逐像素复刻原版 GPUParticles2D（原版有
    6 个发射器、随机速度/缩放/alpha 曲线与 Sprite2DEffect 抖动）。
    """
    times = (0.24, 0.50, 0.72)
    sheet = Image.new('RGB', (3 * CELL_W, CELL_H + 60), (250, 250, 252))
    d = ImageDraw.Draw(sheet)
    d.text((8, 8), 'ILLUSTRATIVE rebuild: centered layers + ONE base particle cell '
                   '+ missing "Doom" caption. Not a 1:1 Godot particle replay.',
           fill=(20, 20, 20))
    for col, t in enumerate(times):
        grow, fade = t_params(t)
        canvas = checker((CELL_W, CELL_H))
        cx, cy = CELL_W // 2, CELL_H - 55
        # 地面上一排 3 个 Base 粒子：只取 sprite sheet 的单个 157px cell
        base = load(VARIANTS[20][0]).crop((157, 0, 314, 85))
        for j, off in enumerate((-1, 0, 1)):
            s = S * (0.42 if j != 1 else 0.52) * grow
            im = base.resize((max(1, int(157 * s)), max(1, int(85 * s))),
                             Image.LANCZOS)
            a = im.getchannel('A').point(lambda v: int(v * fade * (0.8 if j != 1 else 1.0)))
            im.putalpha(a)
            x = int(cx + off * S * 78.0 * grow - im.width / 2)
            y = int(cy - S * 18.0)
            canvas.alpha_composite(im, (x, y))
        for name, (w, h, dx, dy, k, dy_grows) in zip(VARIANTS[20][1:], LAYERS[1:]):
            s = S * k * grow
            im = load(name).resize((max(1, int(w * s)), max(1, int(h * s))),
                                   Image.LANCZOS)
            a = im.getchannel('A').point(lambda v: int(v * fade))
            im.putalpha(a)
            canvas.alpha_composite(im,
                                   (int(cx - im.width / 2),
                                    int(cy - S * dy * grow)))
        # 原版 .scn 的 Doom Sprite2D：200x200 拟声字，压在云顶偏右上
        cap = load('Doom.png')
        cs = 0.62 * grow
        cap = cap.resize((int(200 * cs), int(200 * cs)), Image.LANCZOS)
        ca = cap.getchannel('A').point(lambda v: int(v * fade))
        cap.putalpha(ca)
        canvas.alpha_composite(cap, (int(cx + S * 30.0 * grow),
                                    int(cy - S * 250.0 * grow)))
        dd = ImageDraw.Draw(canvas)
        dd.line([(cx, 6), (cx, CELL_H - 8)], fill=(220, 40, 40, 255), width=1)
        dd.line([(8, cy), (CELL_W - 8, cy)], fill=(70, 130, 70, 255), width=1)
        sheet.paste(canvas.convert('RGB'), (col * CELL_W, 40))
        d.text((col * CELL_W + 8, 26), 't=%.2f' % t, fill=(20, 20, 20))
    sheet.save(out / 'suggested_rebuild.png')
    print('suggested_rebuild.png', sheet.size)


def draw_sources(out):
    names = [
        'Doom.png', 'DoomShroomExplosionBase.png',
        'DoomShroomExplosionStem.png', 'DoomShroomExplosionTop.png',
        'HypnoDoom.png', 'TabooDoomShroomExplosionTop.png',
    ]
    W, H = 900, 620
    sheet = Image.new('RGB', (W, H), (244, 244, 248))
    d = ImageDraw.Draw(sheet)
    d.text((10, 8), 'DoomShroomExplosion source particle textures '
                    '(checkerboard = transparent)', fill=(20, 20, 20))
    for i, n in enumerate(names):
        col, row = i % 4, i // 4
        x, y = 10 + col * 220, 40 + row * 280
        im = load(n)
        bg = checker(im.size)
        bg.alpha_composite(im)
        sc = min(200 / im.width, 210 / im.height, 1.0)
        q = bg.resize((int(im.width * sc), int(im.height * sc)), Image.LANCZOS)
        sheet.paste(q.convert('RGB'), (x, y))
        d.text((x, y + q.height + 4), '%s  %dx%d' % (n, im.width, im.height),
               fill=(20, 20, 20))
    sheet.save(out / 'source_textures.png')
    print('source_textures.png', sheet.size)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', type=Path, required=True)
    args = ap.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    draw_timeline(args.out)
    draw_compare(args.out)
    draw_base_sheet(args.out)
    draw_missing_doom(args.out)
    draw_suggested(args.out)
    draw_sources(args.out)
    print('all previews ->', args.out)


if __name__ == '__main__':
    main()
