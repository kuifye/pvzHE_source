#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_dolphin_clips.py — 海豚系（Dolphinrider / DolphinDC / DolphinMJ /
DolphinriderGatlingPea / DolphiSN）的入水 / 滑行 / 跃起 / 上浮四条整帧条。

背景
----
这 5 只在 .res 里的 clip 是：

    Idle          0..14   岸上站着
    DolphinWalk  15..53   扛着海豚走（39 帧）
    Walk         54..92   普通走（39 帧）
    JumpInWater  93..137  跳进泳池（Dolphinrider 45 帧 / DolphiSN 27 帧）
    DolphinRun  138..142  水面滑行（5 帧循环）
    DolphinJump 143..165  跃过植物（23 帧，事件 audio@2 / check@6 / jumpOver@末帧）
    SwimEat / SwimWalk / SwimDeath / DolphinAttack / DolphinDeath / Death / Eat
    UpToEat     155..166  潜水海豚上浮啃咬（只有 DolphiSN 有，12 帧）

移植版此前只烘了 Walk / DolphinWalk / SwimWalk / SwimEat / UpToEat 里的
一部分，运行时用「DolphinWalk 姿势 + 抛物线」近似入水与跃起。本工具把
JumpInWater / DolphinRun / DolphinJump / UpToEat 按**同一个符号画布**补出来，
落盘格子对齐各自现有的 Walk 条（同 cell、同 origin），运行时直接复用
ZSPR 的 ref_cx / foot_y / ref_h 定位，不需要额外的锚点表。

产物：
    native/assets/game/zombies/<Folder>/<Folder>_<Clip>.png
    native/src/animation/zombie_dolphin_clips.h    （生成表）

用法：
    py -3.12 tools/bake_dolphin_clips.py           # 只打印计划
    py -3.12 tools/bake_dolphin_clips.py --write   # 落盘 + 生成表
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
HEADER = ROOT / 'native/src/animation/zombie_dolphin_clips.h'

# folder -> 要补的 clip。四段在 5 只里都尽量补齐，缺的自动跳过。
FOLDERS = ('ZombieDolphinrider', 'ZombieDolphinDC', 'ZombieDolphinMJ',
           'ZombieDolphinriderGatlingPea', 'ZombieDolphiSN')
CLIPS = ('JumpInWater', 'DolphinRun', 'DolphinJump', 'UpToEat')

# 变体自己没有 .res（植物头版复用本体动画、逐张换图），画布与帧序向本体借。
BASE = {'ZombieDolphinriderGatlingPea': 'ZombieDolphinrider'}

# 事件帧（从 .res 扫出来的绝对帧，转成 clip 内相对帧）：
#   DolphinJump: audio@+2, check@+6, jumpOver@末帧
# 运行时只需要 jumpOver（末帧 = 丢弃海豚），其余不落表。

# 表字段 -> clip 名
FIELD = {
    'jump_in': 'JumpInWater',
    'run': 'DolphinRun',
    'jump': 'DolphinJump',
    'up_eat': 'UpToEat',
}


def source_canvas(pck, atlas, man, name):
    """整个角色（所有帧）的并集画布：与抽 Walk 时同一套 ox/oy/cw/ch。"""
    e = a.find_char_res(pck, name)
    if e is None:
        e = a.find_char_res(pck, BASE.get(name, name))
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


def target_cell(name, walk_frames):
    """落盘格子 = 现有 Walk 条的帧宽/高（这几只都没有 Idle 页）。
    必须除 **Walk 的帧数**（39），不是当前 clip 的帧数。"""
    p = ASSETS / name / ('%s_Walk.png' % name)
    if not p.is_file() or walk_frames <= 0:
        return None
    with Image.open(p) as im:
        if im.width % walk_frames:
            return None
        return (im.width // walk_frames, im.height)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--write', action='store_true')
    ap.add_argument('--pck', default=str(a.DEFAULT_PCK))
    args = ap.parse_args()
    pck = a.Pck(args.pck)
    atlas = a.Atlas(pck.read(pck.find(a.DEFAULT_ATLAS)))
    man = a.GlobalAtlasManifest(pck.read(pck.find(a.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))

    rows = []
    total = 0
    for name in FOLDERS:
        body, rects, pages, skip, drop, (ox, oy, cw, ch) = source_canvas(pck, atlas, man, name)
        clips = a.get_clips(body)
        fps = float(body.get('frameRate', 12.0) or 12.0)
        if 'Walk' not in clips:
            print('== %-28s [skip] 没有 Walk' % name)
            continue
        walk_frames = clips['Walk'][1] - clips['Walk'][0] + 1
        cell = target_cell(name, walk_frames)
        print('== %-28s 画布 %dx%d  Walk %d 帧 cell=%s fps=%.0f'
              % (name, cw, ch, walk_frames, cell, fps))
        if cell is None:
            print('    [skip] Walk 页推不出格子')
            continue
        entry = {'folder': name, 'fps': fps}
        for field, clip in FIELD.items():
            entry[field] = None
            if clip not in clips:
                print('    %-12s 无此 clip' % clip)
                continue
            f0, f1 = clips[clip]
            n = f1 - f0 + 1
            frames = [a.raster_frame(body, atlas, f0 + i, rects, pages, ox, oy, cw, ch,
                                     skip, drop_layers=drop) for i in range(n)]
            strip = resize_strip(a.make_strip(frames), n, cell[0], cell[1])
            out = ASSETS / name / ('%s_%s.png' % (name, clip))
            loop = 1 if clip == 'DolphinRun' else 0
            print('    %-12s %2d 帧  loop=%d  -> %-42s %dx%d'
                  % (clip, n, loop, out.name, strip.width, strip.height))
            if args.write:
                strip.save(out)
            entry[field] = (clip, n, loop)
            total += 1
        rows.append(entry)

    print('[dolphin] %s %d 条'
          % ('已落盘' if args.write else '计划（加 --write 落盘）', total))

    if args.write:
        lines = [
            '/* 海豚系（Dolphinrider / DolphinDC / DolphinMJ /',
            ' * DolphinriderGatlingPea / DolphiSN）的动作表 —— 由',
            ' * tools/bake_dolphin_clips.py 生成，勿手改。',
            ' *',
            ' * 这 5 只在水里是三段动作：入水（JumpInWater）-> 水面滑行',
            ' * （DolphinRun 循环）-> 遇植物跃起（DolphinJump，末帧丢弃海豚）。',
            ' * 丢海豚之后按潜水条走；DolphiSN 啃食前先播 UpToEat 上浮。',
            ' * 所有条与各自的 Walk **同 cell、同 origin**，运行时直接用 ZSPR',
            ' * 的 ref_cx / foot_y / ref_h 定位。',
            ' */',
            '#ifndef ZOMBIE_DOLPHIN_CLIPS_H',
            '#define ZOMBIE_DOLPHIN_CLIPS_H',
            '',
            'typedef struct {',
            '\tconst char *file;',
            '\tint frames;',
            '\tint loop;',
            '\tfloat fps;',
            '} ZDolphinClip;',
            '',
            'typedef struct {',
            '\tconst char *folder;',
            '\tZDolphinClip jump_in;   /* JumpInWater：跳进泳池那一下 */',
            '\tZDolphinClip run;       /* DolphinRun：贴水面滑行（循环） */',
            '\tZDolphinClip jump;      /* DolphinJump：跃过植物，末帧丢海豚 */',
            '\tZDolphinClip up_eat;    /* UpToEat：潜水海豚上浮啃咬（可缺） */',
            '} ZDolphinSet;',
            '',
            '#define ZDOLPHIN_COUNT %d' % len(rows),
            '',
            'static const ZDolphinSet ZDOLPHIN[ZDOLPHIN_COUNT] = {',
        ]
        for e in rows:
            parts = []
            for field, _clip in FIELD.items():
                v = e[field]
                if v is None:
                    parts.append('{ 0, 0, 0, 0.0f }')
                else:
                    clip, n, loop = v
                    parts.append('{ "zombies/%s/%s_%s.png", %d, %d, %.1ff }'
                                 % (e['folder'], e['folder'], clip, n, loop,
                                    e.get('fps', 12.0)))
            lines.append('\t{ "%s",' % e['folder'])
            lines.append('\t  %s,' % parts[0])
            lines.append('\t  %s,' % parts[1])
            lines.append('\t  %s,' % parts[2])
            lines.append('\t  %s },' % parts[3])
        lines += ['};', '', '#endif /* ZOMBIE_DOLPHIN_CLIPS_H */', '']
        HEADER.write_text('\n'.join(lines), encoding='utf-8')
        print('[dolphin] 表 -> %s（%d 只）' % (HEADER, len(rows)))


if __name__ == '__main__':
    main()
