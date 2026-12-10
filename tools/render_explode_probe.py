#!/usr/bin/env python3
"""炮弹 / 地雷落点爆炸的 PC 复现（V179）。

与 native/src/battle/battle_render.c 的 EXPLODE_ART[] / draw_explode_art()
逐项对齐：三层 = 贴地痕迹（先画）→ 碎片序列 → 拟声字（最上层）。
坐标是**屏幕像素**，原点 = 落点；y 向下为正（与 ImpactVisual 一致）。

用法：
    PY="C:/Users/58330/AppData/Local/Programs/Python/Python312/python.exe"
    $PY tools/render_explode_probe.py --out work/explosion-v179
"""
import argparse
import math
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
FX = ROOT / 'native/assets/game/effects/explosion'

S = 544.0 / 600.0          # WORLD_SCALE
CELL_W, CELL_H = 80.0, 98.0
LIFE = 0.95

# 与 battle_render.c 的 EXPLODE_ART[] 完全一致
ARTS = [
    dict(kind=30, name='CobCannon',
         burst='CobCannonPopcorn.png', frames=5, fps=12.0,
         count=16, chunk_w=34.0, speed=80.0, gravity=220.0,
         mark='BlastMark.png', mark_w=84.0, mark_dy=0.0, mark_alpha=0.42,
         word=None, word_w=0.0, word_dy=0.0),
    dict(kind=31, name='IceCobCannon',
         burst='IceCobCannonPopcorn.png', frames=5, fps=12.0,
         count=16, chunk_w=34.0, speed=80.0, gravity=220.0,
         mark='BlastMark.png', mark_w=84.0, mark_dy=0.0, mark_alpha=0.42,
         word=None, word_w=0.0, word_dy=0.0),
    dict(kind=32, name='PumpkinCannon',
         burst='PumpkinCannonParticles.png', frames=6, fps=13.0,
         count=12, chunk_w=30.0, speed=72.0, gravity=205.0,
         mark='PumpkinCannonMashed.png', mark_w=86.0, mark_dy=-4.0, mark_alpha=0.85,
         word='ExplosionSpudow.png', word_w=100.0, word_dy=46.0),
    dict(kind=33, name='PotatoMine',
         burst='MineExplosionParticles.png', frames=6, fps=13.0,
         count=12, chunk_w=30.0, speed=70.0, gravity=200.0,
         mark='MineMashed.png', mark_w=88.0, mark_dy=-4.0, mark_alpha=0.85,
         word='ExplosionSpudow.png', word_w=96.0, word_dy=44.0),
    dict(kind=34, name='PotatoMineQX',
         burst='MineQXExplosionParticles.png', frames=6, fps=13.0,
         count=12, chunk_w=30.0, speed=70.0, gravity=200.0,
         mark='MineQXMashed.png', mark_w=88.0, mark_dy=-4.0, mark_alpha=0.85,
         word='ExplosionSpudow.png', word_w=96.0, word_dy=44.0),
    dict(kind=35, name='CherryMine',
         burst='CherryMineExplosionParticles.png', frames=6, fps=13.0,
         count=12, chunk_w=30.0, speed=70.0, gravity=200.0,
         mark='CherryMineMashed.png', mark_w=88.0, mark_dy=-4.0, mark_alpha=0.85,
         word='ExplosionPowie.png', word_w=96.0, word_dy=44.0),
]

_cache = {}


def load(name):
    if name not in _cache:
        _cache[name] = Image.open(FX / name).convert('RGBA')
    return _cache[name]


def blit(dst, im, cx, cy, alpha=1.0):
    """以中心贴图；alpha 是整体不透明度乘子。"""
    if im is None or alpha <= 0.0:
        return
    w = im.width
    h = im.height
    x = int(round(cx - w * 0.5))
    y = int(round(cy - h * 0.5))
    if alpha < 1.0:
        a = im.getchannel('A').point(lambda v: int(v * alpha))
        im = im.copy()
        im.putalpha(a)
    dst.alpha_composite(im, (x, y))


def draw_state(art, age, cx, cy, layers_only=None):
    """layers_only: None=全画；1=只痕迹；2=+碎片；3=+字"""
    bg = Image.new('RGBA', (canvas_w, canvas_h), (108, 168, 92, 255))
    d = ImageDraw.Draw(bg)
    cw, ch = CELL_W * S, CELL_H * S
    for i in range(3):
        for j in range(2):
            x0 = cx - cw * 1.5 + i * cw
            y0 = cy - ch + j * ch
            d.rectangle([x0, y0, x0 + cw, y0 + ch], outline=(96, 150, 80, 255))
    t = max(0.0, age / LIFE)
    fade = (1.0 - t) / 0.30 if t > 0.70 else 1.0
    fade = max(0.0, fade)

    # ① 贴地痕迹
    if art['mark'] and art['mark_w'] > 0.0:
        im = load(art['mark'])
        w = art['mark_w'] * S
        h = w * im.height / im.width
        blit(bg, im.resize((max(1, int(w)), max(1, int(h))), Image.LANCZOS),
             cx, cy + art['mark_dy'] * S, fade * art['mark_alpha'])
    if layers_only == 1:
        return bg

    # ② 碎片：多实例抛射（与 C 的 draw_fx_chunks 逐项一致）
    if art['burst'] and art['frames'] > 0 and art['count'] > 0:
        cf = 1.0 - (age - 0.55) / 0.20 if age > 0.55 else 1.0
        cf = max(0.0, cf)
        if cf > 0.0:
            sheet = load(art['burst'])
            fw = sheet.width // art['frames']
            for j in range(art['count']):
                h = (0 * 7919 + j * 104729) & 0xFFFFFFFF
                ang = j * 2.39996323 + (h % 97) * 0.0241
                spd = art['speed'] * (0.45 + 0.55 * ((h >> 5) % 100) * 0.01)
                vx = math.cos(ang) * spd
                vu = math.sin(ang) * spd + art['speed'] * 0.55
                px = cx + vx * age * S
                py = cy - vu * age * S + 0.5 * art['gravity'] * age * age * S
                w = art['chunk_w'] * (0.80 + 0.40 * ((h >> 17) % 100) * 0.01) * S
                f = (int(age * art['fps']) + (h >> 13) % art['frames']) % art['frames']
                fr = sheet.crop((f * fw, 0, (f + 1) * fw, sheet.height))
                hh = w * fr.height / fw
                sc = fr.resize((max(1, int(w)), max(1, int(hh))), Image.LANCZOS)
                rot = math.degrees(((h >> 9) % 360) * 0.0174533
                                   + age * (6.5 if (h >> 3) & 1 else -6.5))
                sc = sc.rotate(-rot, resample=Image.BICUBIC, expand=True)
                blit(bg, sc, px, py, fade * cf)
    if layers_only == 2:
        return bg

    # ③ 拟声字
    if art['word'] and art['word_w'] > 0.0 and age < 1.0:
        step = int(age / 0.05)
        jx = ((step * 37) % 5 - 2) * 0.8
        jy = ((step * 53) % 5 - 2) * 0.8
        wf = (1.0 - age) / 0.25 if age > 0.75 else 1.0
        im = load(art['word'])
        w = art['word_w'] * S
        h = w * im.height / im.width
        blit(bg, im.resize((max(1, int(w)), max(1, int(h))), Image.LANCZOS),
             cx + jx * S, cy - art['word_dy'] * S + jy * S, max(0.0, wf))
    return bg


def timeline(out, times, scale=1.6):
    pad, label_w = 6, 92
    cw = int(canvas_w * scale)
    chh = int(canvas_h * scale)
    W = label_w + len(times) * (cw + pad) + pad
    H = len(ARTS) * (chh + 20) + 26
    img = Image.new('RGB', (W, H), (240, 240, 244))
    d = ImageDraw.Draw(img)
    d.text((8, 6), 'V179 explode: mark -> burst strip -> word   (each cell = 3x2 grid, green line = ground)',
           fill=(20, 20, 20))
    for r, art in enumerate(ARTS):
        y = 22 + r * (chh + 20)
        d.text((8, y + chh // 2), 'kind %d\n%s' % (art['kind'], art['name']), fill=(30, 30, 30))
        for c, t in enumerate(times):
            x = label_w + c * (cw + pad)
            frame = draw_state(art, t, canvas_w * 0.5, canvas_h * 0.62)
            img.paste(frame.convert('RGB').resize((cw, chh), Image.LANCZOS), (x, y))
            d.rectangle([x, y, x + cw, y + chh], outline=(150, 150, 160))
            d.text((x + 3, y + 2), 't=%.2f' % t, fill=(30, 30, 30))
    img.save(out / 'explode_timeline.png')
    return out / 'explode_timeline.png'


def layers(out):
    art = ARTS[3]
    steps = [(1, 'mark only'), (2, '+ burst'), (3, '+ word')]
    cw, chh = int(canvas_w * 1.8), int(canvas_h * 1.8)
    img = Image.new('RGB', (3 * (cw + 8) + 8, chh + 30), (240, 240, 244))
    d = ImageDraw.Draw(img)
    d.text((8, 6), 'kind 33 PotatoMine @ t=0.30  layer build-up', fill=(20, 20, 20))
    for i, (lv, label) in enumerate(steps):
        f = draw_state(art, 0.30, canvas_w * 0.5, canvas_h * 0.62, layers_only=lv)
        x = 8 + i * (cw + 8)
        img.paste(f.convert('RGB').resize((cw, chh), Image.LANCZOS), (x, 24))
        d.text((x + 2, 8), label, fill=(30, 30, 30))
    img.save(out / 'explode_layers.png')
    return out / 'explode_layers.png'


def anim(out, fps=30, scale=1.0):
    frames = []
    n = int(LIFE * fps) + 2
    for k in range(n):
        age = k / float(fps)
        frames.append(draw_state(ARTS[3], age, canvas_w * 0.5, canvas_h * 0.62).convert('RGB'))
    if scale != 1.0:
        frames = [f.resize((int(f.width * scale), int(f.height * scale)), Image.LANCZOS)
                  for f in frames]
    gif = out / 'mine_explode.gif'
    frames[0].save(gif, save_all=True, append_images=frames[1:],
                   duration=int(1000 / fps), loop=0, optimize=True)
    return gif


canvas_w, canvas_h = 300, 260

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default='work/explosion-v179')
    ap.add_argument('--anim', action='store_true')
    args = ap.parse_args()
    o = Path(args.out)
    o.mkdir(parents=True, exist_ok=True)
    print('saved', timeline(o, [0.05, 0.15, 0.30, 0.55, 0.85]))
    print('saved', layers(o))
    if args.anim:
        print('saved', anim(o))
