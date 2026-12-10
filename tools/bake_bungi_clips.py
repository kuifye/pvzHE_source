#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_bungi_clips.py — 蹦极系（Bungi / BungiBin / BungiSP / Hypnotist）
的 Drop / Grab / Hold / Raise 四条整帧条。

背景
----
`ZombieBungi.res` / `ZombieBungiBin.res` / `ZombieBungiSP.res` /
`ZombieHypnotist.res` 原来是同一套骨架（Hypnotist 就是蹦极换皮），clip 是：

    Idle  0..19  挂在绳上晃
    Drop  20..28 倒挂着往下探
    Grab  29..43 俯身去抱植物
    Hold  44..53 蹲住抱稳
    Raise 54..66 抱着往上升

（BungiBin 多 Down 29..43 / DownIdle 44..63，偷整格的垃圾箱版本）

ZSPR 里这几只只有一个 clip 槽，所以之前只烘了 Idle —— 运行时 `bungi_z`
在动、姿势却一直是「挂着晃」。本工具把另外四条也按**同一个符号画布**烘出来，
落盘尺寸对齐各角色现有的 Idle 条（同 cell、同 origin），运行时直接复用
ZSPR 的 ref_cx / foot_y / ref_h 定位即可，不需要单独记锚点。

用法：
    py -3.12 tools/bake_bungi_clips.py            # 只打印计划
    py -3.12 tools/bake_bungi_clips.py --write    # 落盘到 native/assets
"""
from __future__ import annotations

import argparse
import math
import os
import sys

from PIL import Image

Image.MAX_IMAGE_PIXELS = None

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'pvztool'))

import pvztool.animation.anime_extract as a  # noqa: E402
from pvztool.animation.bake_zombie_sprites import resize_strip  # noqa: E402
from pvztool.paths import ROOT  # noqa: E402

ASSETS = ROOT / 'native/assets/game/zombies'

# 角色 -> 要烘的 clip（BungiBin 的 Down/DownIdle 也一起，箱体停地上那段）
JOBS = {
    'ZombieBungi': ('Drop', 'Grab', 'Hold', 'Raise'),
    'ZombieBungiBin': ('Drop', 'Down', 'DownIdle', 'Grab', 'Hold', 'Raise'),
    'ZombieBungiSP': ('Drop', 'Grab', 'Hold', 'Raise'),
    'ZombieHypnotist': ('Drop', 'Grab', 'Hold', 'Raise'),
}


def source_canvas(pck, atlas, man, name):
    """整个角色（所有帧）的并集画布：和抽 Idle 时同一套 ox/oy/cw/ch。"""
    e = a.find_char_res(pck, name)
    body = a.parse_res(pck.read(e))
    _s, _c, rects, pages = man.resolve(body['animeFile'])
    skip = a.detect_fill_media(atlas, rects, pages)
    drop, _armor = a.layer_masks(body, name)
    bounds = [a.slice_bbox(body, f, rects, pages, skip, drop_layers=drop)
              for f in range(int(body['frameMax']))]
    valid = [b for b in bounds if b[0] < 1e17]
    ox = math.floor(min(b[0] for b in valid))
    oy = math.floor(min(b[1] for b in valid))
    cw = math.ceil(max(b[2] for b in valid)) - ox
    ch = math.ceil(max(b[3] for b in valid)) - oy
    return body, rects, pages, skip, drop, (ox, oy, cw, ch)


def target_cell(name, idle_frames):
    """落盘格子 = 现有 Idle 条的帧宽/高（保证四条与 Idle 完全同格）。

    注意要除 **Idle 的帧数**（20），不是当前要烘的这条 clip 的帧数 ——
    早先这里错用了新 clip 的帧数，导致只烘出 Hold 一条。
    """
    p = ASSETS / name / ('%s_Idle.png' % name)
    if not p.is_file():
        return None
    with Image.open(p) as im:
        if idle_frames <= 0 or im.width % idle_frames:
            return None
        return (im.width // idle_frames, im.height)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--write', action='store_true')
    args = ap.parse_args()
    pck = a.Pck(a.DEFAULT_PCK)
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    man = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    total = 0
    for name, clips in JOBS.items():
        body, rects, pages, skip, drop, (ox, oy, cw, ch) = source_canvas(pck, atlas, man, name)
        all_clips = a.get_clips(body)
        idle_f0, idle_f1 = all_clips['Idle']
        idle_frames = idle_f1 - idle_f0 + 1
        print('== %-18s 画布 %dx%d  frameMax=%s' % (name, cw, ch, body['frameMax']))
        for clip in clips:
            if clip not in all_clips:
                print('   [skip] %-9s 无此 clip' % clip)
                continue
            f0, f1 = all_clips[clip]
            n = f1 - f0 + 1
            cell = target_cell(name, idle_frames)
            if cell is None:
                print('   [skip] %-9s 落盘格子推不出（Idle 宽不是帧数整数倍？）' % clip)
                continue
            frames = [a.raster_frame(body, atlas, f0 + i, rects, pages, ox, oy, cw, ch,
                                     skip, drop_layers=drop) for i in range(n)]
            strip = a.make_strip(frames)
            strip = resize_strip(strip, n, cell[0], cell[1])
            out = ASSETS / name / ('%s_%s.png' % (name, clip))
            print('   %-9s %2d 帧  -> %-40s %dx%d' %
                  (clip, n, out.name, strip.width, strip.height))
            if args.write:
                strip.save(out)
            total += 1
    print('[bungi] %s %d 条' % ('已落盘' if args.write else '计划（加 --write 落盘）', total))


if __name__ == '__main__':
    main()
