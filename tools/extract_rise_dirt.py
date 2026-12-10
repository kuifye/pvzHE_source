#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v86：烘焙原作「破土尘土」动画帧，供舞王伴舞出土时贴在地面破口。

原作里和「从地里冒出来」相关的资源有两套：
  * Prefab/Particles/Dirt/RiseDirt/RiseDirt.tscn + RiseDirt.tres /
    RiseDirtBig.tres 是 Godot ParticleProcessMaterial（粒子系统），
    没有可烘焙的帧，PSV 侧也没有对应粒子运行时，本移植不直接复刻。
  * Asset/Anime/Effect/DiggerRisingDirt/DiggerRisingDirt.res 是 Adobe
    Animate 的 121 帧 / 60fps / 89x30 动画，画面正是原作破土时
    「土粒从中心向外扩散」，可用工程现役烘焙管线导出。

本脚本复用 tools/pvztool/animation/anime_extract.py 的
Pck / Atlas / GlobalAtlasManifest / find_char_res / export_character，
与 v85 的 tools/extract_grave_art.py 走同一条管线，不手抠 ctex。

导出的 strip 是 10769x30 横向长条，超过 PSV 纹理宽度上限，
因此重排为 12 列 x 11 行网格（1068x330），C 侧按帧号换算格子。

输出（两项都入库）：
  assets-src/rise_dirt.png                 1068x330
  native/src/rendering/rise_dirt_cells.h  帧尺寸/网格/帧率常量（本脚本生成，勿手改）

运行： cd <repo> && PYTHONPATH=tools python3 tools/extract_rise_dirt.py
"""
import os
import sys
import math

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
from pvztool.formats.pck_tool import Pck
from pvztool.animation.anime_extract import (
    Atlas, GlobalAtlasManifest, export_character,
    DEFAULT_ATLAS, DEFAULT_MANIFEST)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PCK = os.path.join(ROOT, 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
OUT = os.path.join(ROOT, 'assets-src/rise_dirt.png')
CELLS_H = os.path.join(ROOT, 'native/src/rendering/rise_dirt_cells.h')
TMP = os.path.join(ROOT, 'work/rise_dirt')

CHAR = 'DiggerRisingDirt'
CLIP = 'Idle'
COLS = 12


def main():
    pck = Pck(PCK)
    ae = pck.find(DEFAULT_ATLAS)
    me = pck.find(DEFAULT_MANIFEST)
    assert ae and me, 'shared atlas / global manifest missing'
    atlas = Atlas(pck.read(ae))
    manifest = GlobalAtlasManifest(pck.read(me).decode('utf-8', 'replace'))

    # DiggerRisingDirt 在 Asset/Anime/Effect/ 下而不是 Character/，
    # find_char_res() 限定了 Character/ 会漏掉；这里用 anime_extract 的
    # `char` 子命令同一套宽松规则（只排除 Config/Packet/Scene/Armor 等）。
    e = None
    for x in pck.entries:
        p = x['path']
        if not p.endswith('/%s.res' % CHAR):
            continue
        if any(k in p for k in ('/Config/', '/Packet/', '/Scene/', '/Armor/',
                                '/DamagePoint/', 'StateMachine', 'ComponentSet')):
            continue
        e = x
        break
    assert e, 'no Animate .res for ' + CHAR
    os.makedirs(TMP, exist_ok=True)
    m = export_character(pck, atlas, manifest, e, TMP, False)
    assert m and CLIP in m['clips'], 'export failed for ' + CHAR
    clip = m['clips'][CLIP]
    cw, ch = int(m['cell_w']), int(m['cell_h'])
    frames = int(clip.get('frames', m['frame_max']))
    fps = float(m['fps'])
    strip = Image.open(os.path.join(TMP, clip['strip'])).convert('RGBA')
    assert strip.width >= frames * cw and strip.height >= ch, \
        (strip.size, frames, cw, ch)

    rows = int(math.ceil(frames / float(COLS)))
    out = Image.new('RGBA', (COLS * cw, rows * ch), (0, 0, 0, 0))
    for i in range(frames):
        f = strip.crop((i * cw, 0, (i + 1) * cw, ch))
        out.alpha_composite(f, ((i % COLS) * cw, (i // COLS) * ch))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    out.save(OUT)
    print('wrote', OUT, out.size, os.path.getsize(OUT), 'bytes')

    hdr = (
        '/* rise_dirt_cells.h —— 由 tools/extract_rise_dirt.py 生成，勿手改。\n'
        ' * assets-src/rise_dirt.png 是 DiggerRisingDirt 的 Idle 动画重排成的网格，\n'
        ' * 帧号 f 对应格子 (f %% RISE_DIRT_COLS, f / RISE_DIRT_COLS)。 */\n'
        '#ifndef RISE_DIRT_CELLS_H\n#define RISE_DIRT_CELLS_H\n\n'
        '#define RISE_DIRT_CELL_W %d\n'
        '#define RISE_DIRT_CELL_H %d\n'
        '#define RISE_DIRT_COLS %d\n'
        '#define RISE_DIRT_ROWS %d\n'
        '#define RISE_DIRT_FRAMES %d\n'
        '#define RISE_DIRT_FPS %ff\n\n'
        '#endif\n'
    ) % (cw, ch, COLS, rows, frames, fps)
    with open(CELLS_H, 'w', encoding='utf-8', newline='\n') as f:
        f.write(hdr)
    print('wrote', CELLS_H, 'frames=%d fps=%g grid=%dx%d' %
          (frames, fps, COLS, rows))


if __name__ == '__main__':
    main()
