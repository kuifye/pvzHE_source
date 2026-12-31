#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""audit_anchor.py — 核对 ZSPR 的 ref_h / foot_y / ref_cx 与**实际 PNG** 是否同一像素空间。

为什么只查这三个：`cell_w/cell_h` 在运行时是**死数据**（zombie_sprite.c 从
`vita2d_texture_get_width()/page_frames` 取真实帧宽、从 texture 高取 th，
从没读过 ZSpr.cell_w/cell_h）。所以「表 182x239 但 PNG 165x217」本身不一定是
bug —— 只要 ref_h/foot_y/ref_cx 是按 165x217 量的就行。

真正的判据只有一条：
  scale = h / ref_h，屏幕上的站立高 = art_h_png * scale
若 ref_h != art_h_png，角色在场上就比设计值大/小，图鉴立绘也跟着歪。

v152 用它修掉了全库最后 3 个目录：巨人植物头三只（PresentBox / WallnutZ /
Gloompult，ref_h 只有真实的一半，场上被放大 1.84 倍 = 又糊又大一圈）和摇旗
（两行共用 ZombieFlag 目录，1.29 倍）。这三只没有 manifest（是从基础巨人 /
基础僵尸合成出来的），rebake_sharp 量不到站立包围盒，只能反过来从落盘 PNG
量了直接改表 —— 也就是 `--apply`。

用法：
  py -3.12 tools/audit_anchor.py [--verbose]
  py -3.12 tools/audit_anchor.py --detail ZombieFlag
  py -3.12 tools/audit_anchor.py --apply ZombieGargantuarPresentBox,... [--write]
"""
from __future__ import annotations

import json
import os
import re
import shutil
import sys
import time

from PIL import Image

Image.MAX_IMAGE_PIXELS = None

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from pvztool.paths import ROOT  # noqa: E402

DATA_H = ROOT / 'native/src/animation/zombie_sprites_data.h'
ASSETS = ROOT / 'native/assets/game/zombies'
ANIME = ROOT / 'work/anime_out'
BACKUP = ROOT / 'work'

WORLD_SCALE = 544.0 / 600.0

# 手工锚点：只有这些目录的「站立包围盒」不能直接当 ref_h。
#
# ZombieFlag（含共用同一目录的 ZombieFlagCone）：旗杆 + 旗面是**手持道具**，
# 从 y=11 一直伸到头顶，直接并进包围盒会把站立高算成 151 —— 身体在 178 的
# 格子里只剩 100px（普通僵尸 127px），缩了一圈。旗杆在 x=72..81、旗面更宽，
# 用「每行连续段宽度 18..55 且落在 x>=84」把身体单独抠出来：
#   身体 top=49、最低脚线 161 -> 站立高 112、高与普通僵尸持平。
# 中心仍用包围盒的 111.6：合成时身体就摆在那儿（和 ZombieNormalWallnut 的
# 127.4 不同是因为那个头是坚果，测量并集被撑胖了）。
MANUAL = {
    'ZombieFlag': (112.0, 161.0, 111.6),
}

ROW_RE = re.compile(
    r'\{\s*"([A-Za-z0-9_]+)",\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),'
    r'\s*([\d.]+),\s*([\d.]+),')
CLIP_RE = re.compile(r'\{\s*"zombies/([^/"]+)/([^"]+)\.png"\s*,\s*(\d+),')


def parse():
    text = DATA_H.read_text(encoding='utf-8')
    rows = {}
    order = []
    for m in ROW_RE.finditer(text):
        f = m.group(1)
        rows[f] = {'folder': f, 'cw': float(m.group(2)), 'ch': float(m.group(3)),
                   'world_h': float(m.group(4)), 'ref_h': float(m.group(5)),
                   'foot_y': float(m.group(6)), 'ref_cx': float(m.group(7))}
        order.append(f)
    clips = {}
    for m in CLIP_RE.finditer(text):
        folder, rest, n = m.group(1), m.group(2), int(m.group(3))
        stem = folder + '_'
        if rest.startswith(stem):
            rest = rest[len(stem):]
        clips.setdefault(folder, []).append((rest, n))
    return rows, order, clips


def measure_clip(folder, name, nframes):
    d = ASSETS / folder
    p = d / ('%s_%s.png' % (folder, name))
    if not p.is_file():
        return None
    im = Image.open(p).convert('RGBA')
    w, h = im.size
    nf = max(1, nframes)
    fw = w / float(nf)
    alpha = im.split()[-1]
    box = alpha.getbbox()
    if not box:
        return None
    cxs = []
    step = max(1, nf // 8)
    for i in range(0, nf, step):
        bx = alpha.crop((int(i * fw), 0, int((i + 1) * fw), h)).getbbox()
        if bx:
            cxs.append((bx[0] + bx[2]) * 0.5)
    if not cxs:
        return None
    return {'cell': (fw, h), 'box': box, 'frames': nf, 'clip': name,
            'cx': sum(cxs) / float(len(cxs))}


def measure_png(folder, clips):
    """从落盘 PNG 量：cell、站立 bbox、脚底线、水平中心（baked px）。"""
    d = ASSETS / folder
    if not d.is_dir():
        return None
    # 站立参考优先 Idle / Walk（和 measure_stand 的取向一致）
    pick = None
    for want in ('Idle0', 'Idle', 'Walk0', 'Walk', 'Run', 'Drive'):
        for name, n in clips:
            if name == want:
                pick = (name, n)
                break
        if pick:
            break
    if pick is None:
        for name, n in clips:
            low = name.lower()
            if ('walk' in low or 'idle' in low or 'run' in low) and \
               'death' not in low and 'angry' not in low:
                pick = (name, n)
                break
    if pick is None:
        return None
    return measure_clip(folder, pick[0], pick[1])


def detail(folder, rows, clips):
    r = rows.get(folder)
    if not r:
        print('没有这一行：%s' % folder)
        return
    print('=' * 78)
    print('%s  world_h=%.1f  ref_h=%.1f  foot_y=%.1f  ref_cx=%.1f   表 cell %.0fx%.0f'
          % (folder, r['world_h'], r['ref_h'], r['foot_y'], r['ref_cx'],
             r['cw'], r['ch']))
    print('%-22s %6s %10s %8s %9s %7s %7s' %          ('clip', 'frames', 'png cell', 'art_h', 'ref_h比', 'bottom', 'cx'))
    for name, n in clips.get(folder, []):
        m = measure_clip(folder, name, n)
        if not m:
            print('%-22s %6d  (无 PNG)' % (name, n))
            continue
        ah = float(m['box'][3] - m['box'][1])
        print('%-22s %6d %10s %8.0f %9.2f %7.0f %7.1f' %
              (name, n, '%.0fx%.0f' % m['cell'], ah, ah / r['ref_h'],
               float(m['box'][3]), m['cx']))



def apply_fix(folders, write):
    """按落盘 PNG 的实测值改写 ref_h / foot_y / ref_cx。

    只动这三个数：cell_w/cell_h 是死数据（运行时从不读），world_h 是设计高度
    （改它等于改僵尸的体型，不能顺手改），片段盒 part[] 这几行都是 -1。
    """
    text = DATA_H.read_text(encoding='utf-8')
    rows, order, clips = parse()
    todo = {}
    for f in folders:
        if f not in rows:
            print('  [!!] 表里没有 %s' % f)
            continue
        m = measure_png(f, clips.get(f, []))
        if m is None:
            print('  [!!] %s 量不到（没有 Idle/Walk 条带？）' % f)
            continue
        art_h = float(m['box'][3] - m['box'][1])
        foot = float(m['box'][3])
        cx = float(m['cx'])
        if f in MANUAL:
            art_h, foot, cx = MANUAL[f]
        old = rows[f]
        sc_old = old['world_h'] * WORLD_SCALE / old['ref_h']
        sc_new = old['world_h'] * WORLD_SCALE / art_h
        todo[f] = {'ref_h': art_h, 'foot_y': foot, 'ref_cx': cx,
                   'cell': (m['cell'][0], m['cell'][1])}
        print('  %-34s ref_h %7.1f -> %7.1f   foot %7.1f -> %7.1f   cx %6.1f -> %6.1f'
              '   场上 %.2fx -> %.2fx  图鉴 %.2fx -> %.2fx'
              % (f, old['ref_h'], art_h, old['foot_y'], foot,
                 old['ref_cx'], cx, sc_old, sc_new,
                 142.0 / old['ref_h'], 142.0 / art_h))
    if not todo:
        print('[anchor] 没有可改的行')
        return 0
    if not write:
        print('\n[anchor] 试算（未落盘）。加 --write 改写 %s' % DATA_H.name)
        return 0
    stamp = time.strftime('%Y%m%d-%H%M%S')
    bak = BACKUP / ('backup-anchor-' + stamp)
    bak.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(DATA_H, bak / DATA_H.name)

    # 只换 cell_w / cell_h / ref_h / foot_y / ref_cx 五个数，其余（含 clip
    # 起始表、护甲名、片段盒）原样保留 —— 用 re.sub 会把尾部吃掉，所以逐行重建。
    # cell 是死数据（运行时按贴图真实帧宽高画），但让它和落盘 PNG 一致，
    # 后面谁再拿表里的 cell 去切图就不会切错。
    FULL = re.compile(
        r'^(\s*\{ ")([A-Za-z0-9_]+)(", )([\d.]+)(, )([\d.]+)(, )([\d.]+)(, )'
        r'([\d.]+)(, )([\d.]+)(, )([\d.]+)(,.*)$')
    out, n = [], 0
    for line in text.splitlines():
        mo = FULL.match(line)
        if mo and mo.group(2) in todo:
            v = todo[mo.group(2)]
            line = (mo.group(1) + mo.group(2) + mo.group(3)
                    + '%.1f' % v['cell'][0] + mo.group(5)
                    + '%.1f' % v['cell'][1] + mo.group(7) + mo.group(8) + mo.group(9)
                    + '%.1f, %.1f, %.1f' % (v['ref_h'], v['foot_y'], v['ref_cx'])
                    + mo.group(15))
            n += 1
        out.append(line)
    DATA_H.write_text('\n'.join(out) + '\n', encoding='utf-8', newline='\r\n')
    print('\n[anchor] 改写 %d 行；备份 %s' % (n, bak / DATA_H.name))
    return 0


def main():
    verbose = '--verbose' in sys.argv
    rows, order, clips = parse()
    if '--detail' in sys.argv:
        detail(sys.argv[sys.argv.index('--detail') + 1], rows, clips)
        return 0
    if '--apply' in sys.argv:
        fs = [x.strip() for x in sys.argv[sys.argv.index('--apply') + 1].split(',')
              if x.strip()]
        return apply_fix(fs, '--write' in sys.argv)
    bad = []
    nopng = []
    nosrc = []
    for f in order:
        r = rows[f]
        m = measure_png(f, clips.get(f, []))
        if m is None:
            (nopng if (ASSETS / f).is_dir() else nosrc).append(f)
            continue
        art_h = float(m['box'][3] - m['box'][1])
        art_bottom = float(m['box'][3])
        art_cx = float(m['cx'])
        # ref_h 是「站立高」；脚底线该落在 bbox 底边；ref_cx 该是 bbox 中心
        dh = r['ref_h'] - art_h
        ef = abs(r['foot_y'] - art_bottom)
        ec = abs(r['ref_cx'] - art_cx)
        rec = dict(r, art_h=art_h, art_bottom=art_bottom, art_cx=art_cx,
                   dh=dh, ef=ef, ec=ec, cell=m['cell'], clip=m['clip'])
        # 容差：高 ±6%、脚线 ±4px、水平 ±4px
        if abs(dh) > max(4.0, art_h * 0.06) or ef > 4.0 or ec > 4.0:
            bad.append(rec)
        elif verbose:
            print('  ok  %-34s ref_h %6.1f / art %6.1f' % (f, r['ref_h'], art_h))

    print('=' * 78)
    print('核对 %d 行：ref_h/foot_y/ref_cx 与 PNG 像素空间' % len(order))
    print('  不一致 %d，无 PNG %d，无目录 %d' % (len(bad), len(nopng), len(nosrc)))
    if nopng:
        print('  无可用 PNG: ' + ', '.join(nopng[:12]))
    if nosrc:
        print('  无目录    : ' + ', '.join(nosrc[:12]))
    if bad:
        print('-' * 78)
        print('%-32s %8s %8s %7s %7s %7s  %s' %
              ('folder', 'ref_h', 'art_h', 'dH%', 'dFoot', 'dCx', 'png cell'))
        for r in sorted(bad, key=lambda x: -abs(x['dh'])):
            print('%-32s %8.1f %8.1f %7.1f %7.1f %7.1f  %.0fx%.0f' %
                  (r['folder'], r['ref_h'], r['art_h'],
                   r['dh'] / max(1.0, r['art_h']) * 100.0, r['ef'], r['ec'],
                   r['cell'][0], r['cell'][1]))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
