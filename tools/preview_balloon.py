#!/usr/bin/env python3
"""气球僵尸姿态样张（v150）。

用与 native/src/battle/battle_render.c + animation/zombie_sprite.c 完全相同的
几何口径离线合成，方便在不动 eboot 的情况下核对：

    h       = world_h * 544/600          （battle_internal.h WORLD_SCALE）
    scale   = h / ref_h                  （气球角色恒为 1.0）
    x       = cx - ref_cx * scale
    y       = foot - foot_y * scale
    foot    = ground - 54 * 544/600      （air 时的离地量，S(54)）

    Pop 期间离地量按 1 - t/sec 收到 0（sec = pop_frames / 24），0.17s 内收完，
    所以 Pop 行里那条虚线（原飞行高度）会看到身体一路落到实地。

三张图：
    balloon_states_<角色>.png  每条姿态一行 × 抽样帧（含帧号）
    balloon_scene.png          960x544 场上仿真（含普通僵尸做尺寸参照）
    balloon_before_after.png   旧路径（地面 Walk + 代码椭圆）对比新路径（飞行条）
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / 'native' / 'assets' / 'game'
ZOMBIES = ASSETS / 'zombies'
SPRITES = ROOT / 'native' / 'src' / 'animation' / 'zombie_sprites_data.h'
BALLOON = ROOT / 'native' / 'src' / 'animation' / 'zombie_balloon_clips.h'
OUT = Path('C:/Users/58330/AppData/Local/Temp/pvz_preview_balloon')


def _font(size=14):
    """PIL 默认字体没有中文，符号全部画成方块；有中文字体就用系统里的。"""
    for name in ('msyh.ttc', 'simhei.ttf', 'simsun.ttc'):
        p = Path('C:/Windows/Fonts') / name
        if p.is_file():
            try:
                return ImageFont.truetype(str(p), size)
            except Exception:
                pass
    return ImageFont.load_default()


FONT = _font(14)
FONT_S = _font(12)


def T(draw, xy, text, fill=(20, 20, 20), small=False):
    draw.text(xy, text, fill=fill, font=FONT_S if small else FONT)


WORLD_SCALE = 544.0 / 600.0
AIR_LIFT = 54.0   # battle_render.c zombie_render_foot()
POP_SEC = 28.0 / 24.0


def lift_px(F=1.0):
    """离地量在样张里的像素高度（运行时是 S(54)，样张再乘放大倍数 F）。"""
    return AIR_LIFT * WORLD_SCALE * F


# ---------------------------------------------------------------- 表解析
def parse_sprites():
    """ZSCLIP（帧数）+ ZSPR（几何）。"""
    text = SPRITES.read_text(encoding='utf-8')
    clips = {}
    for m in re.finditer(r'\{\s*"zombies/([^/"]+)/([^"]+)\.png"\s*,\s*(\d+)', text):
        folder, name, frames = m.group(1), m.group(2), int(m.group(3))
        clips.setdefault(folder, {})[name[len(folder) + 1:]] = frames
    rows = {}
    seg = text[text.find('static const struct ZSpr ZSPR'):]
    pat = re.compile(r'\{\s*"([A-Za-z0-9_]+)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),'
                     r'\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),')
    for m in pat.finditer(seg):
        rows.setdefault(m.group(1), {
            'cw': float(m.group(2)), 'ch': float(m.group(3)),
            'world_h': float(m.group(4)), 'ref_h': float(m.group(5)),
            'foot_y': float(m.group(6)), 'ref_cx': float(m.group(7))})
    return clips, rows


def parse_balloon():
    """ZBALLOON：folder -> {field: clip..., 'pop_frames': int}。"""
    text = BALLOON.read_text(encoding='utf-8')
    out = {}
    parts = re.split(r'\n\t\{ "([A-Za-z0-9_]+)",', text)
    keys = ('fly', 'swing', 'fly_eat', 'pop', 'prop', 'burst')
    for i in range(1, len(parts) - 1, 2):
        folder, body = parts[i], parts[i + 1]
        fields = re.findall(r'\{\s*"([^"]*)",\s*(\d+),\s*([\d.]+)f,\s*(\d)\s*\}', body)
        entry = {k: {'file': f, 'frames': int(n), 'fps': float(fp), 'loop': bool(lp)}
                 for k, (f, n, fp, lp) in zip(keys, fields)}
        m = re.search(r'\n\t\s*(\d+) \},', body)
        entry['pop_frames'] = int(m.group(1)) if m else 0
        out[folder] = entry
    return out


def pop_pose(folder, table, ground, frame, F=1.0):
    """该帧的 (clip, frame, burst, foot)，几何与 battle_render.c 一致。"""
    rec = table[folder]['pop']
    use = table[folder]['pop_frames'] or rec['frames']
    fps = rec['fps']
    sec = use / fps
    frame = min(frame, use - 1)
    t = frame / fps
    fade = min(0.17, sec)
    k = max(0.0, min(1.0, (t / sec) / fade)) if sec > 0 else 1.0
    # 运行时给的是世界单位，样张里换成像素：先 S() 再乘放大倍数
    return rec, frame, table[folder]['burst'], ground - lift_px(F) * (1.0 - k)


# ---------------------------------------------------------------- 绘制
_CACHE = {}


def load_strip(path, frames):
    key = (path, frames)
    if key not in _CACHE:
        im = Image.open(ASSETS / path).convert('RGBA')
        cw = im.width // frames
        _CACHE[key] = [im.crop((i * cw, 0, (i + 1) * cw, im.height)) for i in range(frames)]
    return _CACHE[key]


def sprite_scale(geo, F=1.0):
    s = (geo['world_h'] * WORLD_SCALE) / geo['ref_h'] if geo['ref_h'] else 1.0
    return s * F


def cell_px(clip, geo, F=1.0):
    strip = load_strip(clip['file'], clip['frames'])
    s = sprite_scale(geo, F)
    return strip[0].width * s, strip[0].height * s


def compose(canvas, folder, geo, clip, frame, cx, foot, F=1.0):
    """把 folder 的某条 clip 的第 frame 帧贴到 canvas 上（几何同运行时）。"""
    frames = clip['frames']
    strip = load_strip(clip['file'], frames)
    cell = strip[min(frame, frames - 1)]
    scale = sprite_scale(geo, F)
    w = max(1, int(round(cell.width * scale)))
    h = max(1, int(round(cell.height * scale)))
    img = cell.resize((w, h), Image.LANCZOS)
    x = cx - geo['ref_cx'] * scale
    y = foot - geo['foot_y'] * scale
    canvas.paste(img, (int(round(x)), int(round(y))), img)
    return img


def prop_overlay(canvas, folder, geo, prop, t, cx, foot, F=1.0):
    frames = prop['frames']
    if frames <= 0:
        return
    frame = int(t * prop['fps']) % frames
    compose(canvas, folder, geo, prop, frame, cx, foot, F)


def old_balloon_icon(draw, cx, cy, colour, S=WORLD_SCALE):
    """复刻 battle_render.c 旧的 draw_balloon_icon（v150 已删除）。"""
    rx, ry = 13.0 * S, 17.0 * S
    c1 = (228, 62, 58, 255)
    c2 = (255, 150, 120, 255)
    if colour:
        c1 = (90, 200, 250, 255)
        c2 = (250, 220, 90, 255)
    for k in range(5):
        t = (k + 0.5) / 5.0
        w = rx * 2.0 * (1.0 - (2.0 * t - 1.0) ** 2) ** 0.5
        yy = cy - ry + 2.0 * ry * t
        col = c2 if k in (1, 3) else c1
        if colour and k == 2:
            col = (120, 220, 120, 255)
        draw.rectangle([cx - w * 0.5, yy - ry / 5.0, cx + w * 0.5, yy - ry / 5.0 + ry * 0.42], fill=col)
    draw.rectangle([cx - 1, cy + ry * 0.85, cx + 1, cy + ry * 0.85 + 16 * S], fill=(210, 210, 210, 190))
    draw.rectangle([cx - 3 * S, cy + ry * 0.75, cx + 3 * S, cy + ry * 0.75 + 5 * S], fill=c1)


def lawn(w, h):
    """画一块草坪当底（只是为了让位置关系看得清，不是游戏背景）。"""
    img = Image.new('RGB', (w, h), (120, 168, 92))
    d = ImageDraw.Draw(img)
    for y in range(0, h, 8):
        d.line([(0, y), (w, y)], fill=(114, 161, 87))
    return img


def dashed(draw, y, w, fill=(70, 110, 60), dash=6, gap=5):
    x = 0
    while x < w:
        draw.line([(x, y), (min(w, x + dash), y)], fill=fill)
        x += dash + gap


# ---------------------------------------------------------------- 样张 1
FRAMES_OF = {
    'fly': [0, 3, 6, 9, 12],
    'fly_eat': [0, 6, 12, 18, 24],
    'pop': [0, 1, 2, 5, 9, 14, 20, 27],
    'walk': [0, 8, 16, 24, 32],
}


def _row(folder, geo, table, kind, clip, frames, prop, F):
    """一条姿态 → (整行 RGBA, 地面线 y, 各帧中心 x, 实际帧号表)。

    只在竖直方向裁到内容包围盒：飞行条的画布上部绝大多数是给气球留的空白，
    不裁的话行高一半是空的，整张图被压小后字都看不清；水平方向保留原始间距，
    确保帧与帧之间的相对位置（Pop 的落体）不被破坏。
    """
    cw_px, _ = cell_px(clip, geo, F)
    step = cw_px + 6.0
    W = int(round(step * len(frames))) + 10
    H = 640
    ground = H - 60
    layer = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    xs, acts = [], []
    for j, fr in enumerate(frames):
        cx = 10.0 + step * j + cw_px * 0.5
        burst = None
        if kind == 'pop':
            clip, fr, burst, foot = pop_pose(folder, table, ground, fr, F)
        elif kind == 'walk':
            foot = ground
        else:
            foot = ground - lift_px(F)
        if burst and burst['frames'] > 0 and fr < burst['frames']:
            compose(layer, folder, geo, burst, fr, cx, foot, F)
        compose(layer, folder, geo, clip, fr, cx, foot, F)
        if prop:
            prop_overlay(layer, folder, geo, table[folder]['prop'], fr / 12.0, cx, foot, F)
        xs.append(cx)
        acts.append(fr)
    bbox = layer.getbbox()
    if not bbox:
        return None, ground, xs, acts
    top = max(0, bbox[1] - 8)
    bot = min(H, bbox[3] + 8)
    return layer.crop((0, top, W, bot)), ground - top, xs, acts


def sheet_states(clips, rows, table):
    """每个角色一张：4 条姿态 × 抽样帧。"""
    made = []
    F = 1.5
    HDR, FTR = 20, 16
    for folder in ('ZombieBalloon', 'ZombieBalloonColour', 'ZombieBalloonJackson'):
        geo = rows[folder]
        walk = {'file': 'zombies/%s/%s_Walk.png' % (folder, folder),
                'frames': clips[folder]['Walk'], 'fps': 12.0}
        use = table[folder]['pop_frames'] or table[folder]['pop']['frames']
        pop_frames = [f for f in FRAMES_OF['pop'] if f < use]
        if not pop_frames or pop_frames[-1] != use - 1:
            pop_frames.append(use - 1)
        states = [
            ('飞行 Idle（循环，叠螺旋桨）', 'fly', table[folder]['fly'], FRAMES_OF['fly'], True),
            ('飞行啃食 FlyEat', 'fly_eat', table[folder]['fly_eat'], FRAMES_OF['fly_eat'], True),
            ('破裂 Pop（一次性，条里自带落体）', 'pop', table[folder]['pop'], pop_frames, False),
            ('破后地面 Walk（气球已消失）', 'walk', walk, FRAMES_OF['walk'], False),
        ]
        blocks = []
        for label, kind, clip, frames, prop in states:
            crop, gy, xs, acts = _row(folder, geo, table, kind, clip, frames, prop, F)
            if crop is None:
                continue
            w, h = crop.size
            bg = lawn(w, h)
            bd = ImageDraw.Draw(bg)
            bd.line([(0, gy), (w, gy)], fill=(64, 104, 54))
            if kind in ('fly', 'fly_eat'):
                # 虚线 = 不带离地量时的地面高度，直观看出「悬空多少」
                dashed(bd, gy, w)
            elif kind == 'pop':
                # 棕虚线 = 破裂前的飞行高度；身体从这条线一路落到实地上
                y_air = gy - int(round(lift_px(F)))
                if y_air > 2:
                    dashed(bd, y_air, w, (168, 132, 66))
            bg.paste(crop, (0, 0), crop)
            blk = Image.new('RGB', (w, HDR + h + FTR), (246, 246, 244))
            bd2 = ImageDraw.Draw(blk)
            T(bd2, (8, 2), label, fill=(16, 16, 16))
            blk.paste(bg, (0, HDR))
            for j, fr in enumerate(acts):
                T(bd2, (int(xs[j]) - 5, HDR + h + 1), str(fr), fill=(30, 30, 30), small=True)
            blocks.append(blk)

        W = max(b.width for b in blocks) + 12
        H = HDR + sum(b.height + 6 for b in blocks) + 26
        sheet = Image.new('RGB', (W, H), (240, 240, 236))
        d = ImageDraw.Draw(sheet)
        T(d, (8, 4), '%s    world_h %.0f  ref_h %.0f  scale %.2f   样张 ×%.1f'
               % (folder, geo['world_h'], geo['ref_h'],
                  sprite_scale(geo), F))
        y = 22
        for b in blocks:
            sheet.paste(b, (6, y))
            y += b.height + 6
        path = OUT / ('balloon_states_%s.png' % folder)
        sheet.save(path)
        made.append(path)
    return made


# ---------------------------------------------------------------- 样张 2
def scene(clips, rows, table):
    W, H = 960, 544
    img = lawn(W, H)
    d = ImageDraw.Draw(img)
    ground = H - 60
    d.line([(0, ground), (W, ground)], fill=(96, 140, 76))
    lift = lift_px(1.0)
    items = [
        ('ZombieNormal', 'Walk1', 860, 'Normal（尺寸参照）'),
        ('ZombieBalloon', 'fly', 640, 'Balloon 飞行'),
        ('ZombieBalloonColour', 'fly', 440, 'Colour 飞行'),
        ('ZombieBalloonJackson', 'fly', 240, 'Jackson 飞行'),
    ]
    for name, kind, cx, label in items:
        geo = rows[name]
        if name == 'ZombieNormal':
            clip = {'file': 'zombies/%s/%s_Walk1.png' % (name, name), 'frames': clips[name]['Walk1']}
            compose(img, name, geo, clip, 0, cx, ground)
        else:
            compose(img, name, geo, table[name]['fly'], 0, cx, ground - lift)
            prop_overlay(img, name, geo, table[name]['prop'], 0.0, cx, ground - lift)
    # 破裂中的一只（第 6 帧，身体已开始落）+ 破完之后走路的同一只
    clip, fr, burst, foot = pop_pose('ZombieBalloon', table, ground, 6)
    compose(img, 'ZombieBalloon', rows['ZombieBalloon'], clip, fr, 60, foot, 1.0)
    compose(img, 'ZombieBalloon', rows['ZombieBalloon'],
            {'file': 'zombies/ZombieBalloon/ZombieBalloon_Walk.png',
             'frames': clips['ZombieBalloon']['Walk']}, 4, 780, ground, 1.0)
    for cx, label in ((60, 'Pop 第6帧'), (240, 'Jackson 飞行'), (440, 'Colour 飞行'),
                      (640, 'Balloon 飞行'), (780, '破后 Walk'), (860, 'Normal（参照）')):
        T(d, (int(cx) - 40, 18), label, fill=(255, 255, 255))
    dashed(d, ground - int(round(lift)), W, (210, 230, 190))
    T(d, (W - 150, ground - int(round(lift)) - 16), '离地 54 单位', fill=(235, 245, 220), small=True)
    path = OUT / 'balloon_scene.png'
    img.save(path)
    return path


# ---------------------------------------------------------------- 样张 3
def before_after(clips, rows, table):
    folders = ['ZombieBalloon', 'ZombieBalloonColour', 'ZombieBalloonJackson']
    F = 1.4
    cw = int(190 * F)
    ch = int(230 * F)
    panel = cw * 2
    gapx = 16
    W = (panel + gapx) * len(folders) + gapx
    H = ch + 34
    sheet = Image.new('RGB', (W, H), (250, 250, 248))
    d = ImageDraw.Draw(sheet)
    lift = lift_px(F)
    for i, folder in enumerate(folders):
        geo = rows[folder]
        ground = ch - 12
        x0 = gapx + i * (panel + gapx)
        # 旧：地面 Walk + 头顶代码椭圆
        old = lawn(cw, ch)
        od = ImageDraw.Draw(old)
        od.line([(0, ground), (cw, ground)], fill=(96, 140, 76))
        compose(old, folder, geo,
                {'file': 'zombies/%s/%s_Walk.png' % (folder, folder),
                 'frames': clips[folder]['Walk']}, 0, cw / 2, ground - lift, F)
        old_balloon_icon(od, cw / 2,
                         ground - lift - geo['world_h'] * WORLD_SCALE * F - 4,
                         folder.endswith('Colour'), S=WORLD_SCALE * F)
        sheet.paste(old, (x0, 26))
        # 新：整条飞行条
        new = lawn(cw, ch)
        nd = ImageDraw.Draw(new)
        nd.line([(0, ground), (cw, ground)], fill=(96, 140, 76))
        compose(new, folder, geo, table[folder]['fly'], 0, cw / 2, ground - lift, F)
        prop_overlay(new, folder, geo, table[folder]['prop'], 0.0, cw / 2, ground - lift, F)
        sheet.paste(new, (x0 + cw, 26))
        T(d, (x0, 6), '%s   左=旧（地面 Walk + 代码椭圆）  右=v150 飞行条' % folder,
          fill=(10, 10, 10), small=True)
        d.line([(x0 + cw, 26), (x0 + cw, 26 + ch)], fill=(180, 180, 180))
    path = OUT / 'balloon_before_after.png'
    sheet.save(path)
    return path


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    clips, rows = parse_sprites()
    table = parse_balloon()
    made = sheet_states(clips, rows, table)
    made.append(scene(clips, rows, table))
    made.append(before_after(clips, rows, table))
    for p in made:
        im = Image.open(p)
        print('%-52s %s' % (p, im.size))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
