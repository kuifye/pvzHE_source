#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""rebake_ground_fixed.py — 重烘「脚下多出一块地面」的角色，并修正被污染的几何。

背景
----
ZombieBobsledMember / ZombieBobsledMemberRedHelmet / ZombieNecromancer /
ZombieSkeleton 的 .res 里有一个 Ground.png 参考层，被 Godot 打包器填成了
120×120 的彩色占位块。v145 已在抽取阶段按媒体名过滤掉它，于是新画布比旧的
小了一圈。

为什么不能沿用旧几何
--------------------
旧 ZSPR 的 art_h / foot_y 是烘焙时按像素量出来的，而那块占位图**是实心**的，
把它一起量进了包围盒：

    ZombieSkeleton   art_h 159（真实 111）  foot_y 151（= 画布底边）

后果是这些角色一直被画得偏高偏大、脚底还沉到画布外。所以本脚本按真实美术
重算整行几何，而不是把新画布硬塞回旧 cell。

换算口径与 tools/pvztool/animation/bake_zombie_sprites.py 完全一致：
    world_h = art_h * ART2WORLD              (ART2WORLD = 1.0)
    sy      = WORLD_SCALE                    (= 544/600，目标密度)
    ref_h   = art_h * sy
    foot_y  = art_bottom * sy
    ref_cx  = art_center_x * sy
    PNG cell = (round(cw*sy), round(ch*sy))
    cell_w/cell_h 用新抽取的参考画布（运行时不用，只作记录）

只改这 4 行的 7 个数值字段，ZSCLIP / 索引一律不动。

用法
  python3 tools/rebake_ground_fixed.py --out C:/Temp/pvz_ground          # 预演+报告
  python3 tools/rebake_ground_fixed.py --out native/assets/game/zombies --write
"""
import argparse
import json
import re
import sys
from pathlib import Path

from PIL import Image  # noqa: E402
Image.MAX_IMAGE_PIXELS = None

ROOT = Path(__file__).resolve().parent.parent
ANIME_OUT = ROOT / 'work/anime_out'
ASSETS = ROOT / 'native/assets/game/zombies'
SPRITES_H = ROOT / 'native/src/animation/zombie_sprites_data.h'

DEFAULT_CHARS = ('ZombieBobsledMember', 'ZombieBobsledMemberRedHelmet',
                 'ZombieNecromancer', 'ZombieSkeleton')

ART2WORLD = 1.0
WORLD_SCALE = 544.0 / 600.0
STAND_CLIPS = ('Walk', 'Walk1', 'Idle', 'Idle1', 'Drive')

ROW_RE = r'(\{\s*"%s",\s*)[\d.]+,\s*[\d.]+,\s*[\d.]+,\s*[\d.]+,\s*[\d.]+,\s*[\d.]+,'


def zspr_rows(header):
    text = header.read_text(encoding='utf-8')
    out = {}
    pat = re.compile(r'\{\s*"([A-Za-z0-9_]+)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),'
                     r'\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),')
    for m in pat.finditer(text):
        out.setdefault(m.group(1), dict(
            cw=float(m.group(2)), ch=float(m.group(3)), world_h=float(m.group(4)),
            ref_h=float(m.group(5)), foot_y=float(m.group(6)), ref_cx=float(m.group(7))))
    return out


def clip_frames(header):
    text = header.read_text(encoding='utf-8')
    out = {}
    for m in re.finditer(r'\{\s*"zombies/([^/"]+)/([^"]+)\.png"\s*,\s*(\d+)', text):
        out.setdefault(m.group(1), {})[m.group(2)] = int(m.group(3))
    return out


def cells(im, frames):
    cw = im.width // frames
    return [im.crop((i * cw, 0, (i + 1) * cw, im.height)) for i in range(frames)]


def art_bbox(cell_list):
    x0 = y0 = 10 ** 9
    x1 = y1 = -1
    for c in cell_list:
        bb = c.getchannel('A').getbbox()
        if not bb:
            continue
        x0 = min(x0, bb[0]); y0 = min(y0, bb[1])
        x1 = max(x1, bb[2]); y1 = max(y1, bb[3])
    if x1 < 0:
        return None
    return (x0, y0, x1, y1)


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--chars', default=','.join(DEFAULT_CHARS))
    ap.add_argument('--anime-out', type=Path, default=ANIME_OUT)
    ap.add_argument('--assets', type=Path, default=ASSETS)
    ap.add_argument('--sprites-h', type=Path, default=SPRITES_H)
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--write', action='store_true',
                    help='写回正式资源（同时改写 ZSPR 的几何字段）')
    a = ap.parse_args()

    if a.out.resolve() == a.assets.resolve() and not a.write:
        print('拒绝直接覆盖正式资源：加 --write 或换一个 --out 目录')
        return 2

    rows = zspr_rows(a.sprites_h)
    fr = clip_frames(a.sprites_h)
    names = [x.strip() for x in a.chars.split(',') if x.strip()]

    made = 0
    new_rows = {}
    for name in names:
        geo = rows.get(name)
        mp_path = a.anime_out / name / 'manifest.json'
        if not geo or not mp_path.is_file():
            print('[ground] 跳过 %s（缺 ZSPR 行或 manifest）' % name)
            continue
        man = json.loads(mp_path.read_text(encoding='utf-8'))
        clips = man.get('clips') or {}
        # 站立 clip 的包围盒作基准：走路帧手脚摆动会把框撑大，取多帧并集比较稳。
        stand_clip = next((c for c in STAND_CLIPS if c in clips), None)
        if not stand_clip:
            print('[ground] 跳过 %s（没有站立 clip）' % name)
            continue
        rec = clips[stand_clip]
        src = a.anime_out / rec['strip'].replace('\\', '/')
        n = int(rec['frames'])
        with Image.open(src) as raw:
            cells_n = cells(raw.convert('RGBA'), n)
        bb = art_bbox(cells_n)
        if not bb:
            print('[ground] 跳过 %s（基准条全透明）' % name)
            continue
        cw, ch = float(man['cell_w']), float(man['cell_h'])
        art_h = float(bb[3] - bb[1])
        art_cx = (bb[0] + bb[2]) * 0.5
        art_bottom = float(bb[3])
        sy = WORLD_SCALE
        new_geo = dict(cw=cw, ch=ch, world_h=art_h * ART2WORLD,
                       ref_h=art_h * sy, foot_y=art_bottom * sy,
                       ref_cx=art_cx * sy)
        # 旧 art_h 反推：ref_h = art_h_old * (旧 PNG cell 高 / 旧 cell_h)
        old_png_h = 0
        for clip in clips:
            ref = a.assets / name / ('%s_%s.png' % (name, clip))
            if ref.is_file():
                with Image.open(ref) as im:
                    old_png_h = im.height
                break
        old_art_h = geo['ref_h'] * geo['ch'] / old_png_h if old_png_h else 0.0
        print('[ground] %-32s cell %gx%g  art_h %.1f (旧 %.1f)  '
              'foot_y %.1f (旧 %.1f)  world_h %.1f (旧 %.1f)'
              % (name, cw, ch, art_h, old_art_h,
                 new_geo['foot_y'], geo['foot_y'],
                 new_geo['world_h'], geo['world_h']))
        new_rows[name] = new_geo

        png_w = max(1, int(round(cw * sy)))
        png_h = max(1, int(round(ch * sy)))
        table = fr.get(name) or {}
        for clip, crec in sorted(clips.items()):
            ref = a.assets / name / ('%s_%s.png' % (name, clip))
            if not ref.is_file():
                continue
            frames = int(crec['frames'])
            if table.get('%s_%s' % (name, clip), frames) != frames:
                continue
            csrc = a.anime_out / crec['strip'].replace('\\', '/')
            if not csrc.is_file():
                continue
            with Image.open(ref) as old_im, Image.open(csrc) as raw:
                out = Image.new('RGBA', (png_w * frames, png_h), (0, 0, 0, 0))
                for i, c in enumerate(cells(raw.convert('RGBA'), frames)):
                    # 统一缩放 sy，不额外平移：锚点(ref_cx/foot_y)已经在同一
                    # 坐标系里按真实美术重算，偏移会变成双重补偿。
                    c = c.resize((png_w, png_h), Image.LANCZOS)
                    out.paste(c, (i * png_w, 0))
                dst = a.out / name / ('%s_%s.png' % (name, clip))
                dst.parent.mkdir(parents=True, exist_ok=True)
                out.save(dst)
            made += 1

    print('[ground] 落盘 %d 张' % made)

    if not a.write:
        print('[ground] 预演结束，未写入。加 --write 执行（会同时改写 ZSPR 几何行）。')
        return 0

    # 改写 ZSPR：只动这 4 行的 7 个数值字段
    raw = a.sprites_h.read_bytes()
    nl = '\r\n' if b'\r\n' in raw else '\n'
    text = raw.decode('utf-8')
    changed = 0
    for name, g in new_rows.items():
        pat = re.compile(ROW_RE % re.escape(name))
        nums = ('%.1f, %.1f, %.1f, %.1f, %.1f, %.1f,'
                % (g['cw'], g['ch'], g['world_h'], g['ref_h'],
                   g['foot_y'], g['ref_cx']))
        # 用函数式替换：返回串按字面量插入，不会被当成 \g<n> 之类的模板，
        # 也不会像 % 格式化那样把 %s 留在行首把名字吃掉。
        text, n = pat.subn(lambda m, _n=nums: m.group(1) + _n, text, count=1)
        changed += n
    if changed != len(new_rows):
        sys.exit('ZSPR 行改写数量不符（%d != %d），已放弃写回' % (changed, len(new_rows)))
    a.sprites_h.write_bytes(text.replace('\r\n', '\n').replace('\n', nl).encode('utf-8'))
    print('[ground] 已改写 %d 行 ZSPR 几何，并写入正式资源目录' % changed)
    return 0


if __name__ == '__main__':
    sys.exit(main())
