#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_ice_effects.py —— 冷冻特效的三张真素材（v95）

用户 2026-11-06：「冷冻特效也检查一下」（承接 v92 火豌豆 / v94 燃烧）。

旧实现的问题不是「素材缺」，而是**素材用错了层级**：
`SnowPeaSplats.png` 是 96x24 的 4 帧横条，`render.c` 却按 frames=1 注册，
`draw_impacts` 里又把 j*24 当成「4 个碎片的第 j 帧」一起摊在命中点两侧 ——
既没有动画推进，也没有「炸开」的方向。完全冻结则根本没有视觉（只有
`z->freeze` 计时），原作那圈冰柱 `Icetrap.png` 从未被导出过。

本脚本从 pck 直接解出三张图（都是 Godot 导入产物 .ctex，没有裸 PNG）：

  A. `Asset/Texture/Character/Effect/Icetrap.png`      54x30
     `TowerDefenseCharacterBuffFrozen.ShowIceTrapVisual()` 挂到 spriteGroup 的
     就是这张 —— 一圈立在僵尸脚边的冰柱。运行时按 54:30 等比放大到
     52 世界单位高（宽约 93，略宽于一格 80），对应 battle_ice.h 的
     ICETRAP_* 常量。

  B. `Asset/Anime/Particles/Splats/SnowPeaParticles.png` 33x11 = 3 帧 11x11
     SnowPeaSplats.tscn 的副层（amount=6）用的雪点。

  C. `Asset/Anime/Particles/Splats/SnowPeaSplats.png`    96x24 = 4 帧 24x24
     主层（amount=4）的碎雪。这张之前就在 assets/game 里，但**帧数注册错了**；
     这里一并重导，保证可复现。

输出 `native/assets/game/ice_fx_meta.json`：记录每张图的尺寸/帧数与粒子参数，
C 侧常量（battle_ice.h）与它对齐。
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from pvztool.animation import anime_extract as A
from pvztool.formats.ctex_dump import decode_ctex

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT = 'native/assets/game'
META = os.path.join(OUT, 'ice_fx_meta.json')

# (ctex 基名, 输出文件, 备注)
TARGETS = [
    ('Icetrap.png', 'Icetrap.png', 'Frozen.Enter -> ShowIceTrapVisual 的冰柱圈'),
    ('SnowPeaParticles.png', 'SnowPeaParticles.png', 'SnowPeaSplats 副层：6 颗小雪点'),
    ('SnowPeaSplats.png', 'SnowPeaSplats.png', 'SnowPeaSplats 主层：4 片碎雪'),
]

# 与 .tres / .tscn 对齐的运行时参数（写进 meta，方便 C 侧对表）
PARTICLES = {
    'splat': {
        'amount': 4, 'frames': 4, 'cell': [24, 24],
        'lifetime': 0.3, 'initial_velocity': 148.44,
        'gravity': [0, 98], 'spread_deg': 180, 'scale_curve': '1 -> 0',
    },
    'dot': {
        'amount': 6, 'frames': 3, 'cell': [11, 11],
        'lifetime': 0.3, 'spread_deg': 180, 'scale_curve': '1 -> 0',
    },
}


def main():
    pck = A.Pck(PCK)
    # ctex 文件名形如 `.godot/imported/Icetrap.png-<md5>.ctex`
    index = {}
    for e in pck.entries:
        base = os.path.basename(e['path'])
        if not base.endswith('.ctex'):
            continue
        name = base.split('-', 1)[0]
        index.setdefault(name, []).append(e)

    os.makedirs(OUT, exist_ok=True)
    meta = {'particles': PARTICLES, 'images': {}}

    for key, out_name, note in TARGETS:
        cands = index.get(key) or []
        if not cands:
            print('MISS %-24s（pck 里没有同名 ctex）' % key)
            continue
        # 同名可能有多份（不同导入设置），取第一份并记录总数
        entry = cands[0]
        img, _ = decode_ctex(pck.read(entry))
        img = img.convert('RGBA')
        dst = os.path.join(OUT, out_name)
        img.save(dst)
        meta['images'][out_name] = {
            'source': entry['path'],
            'size': list(img.size),
            'note': note,
            'candidates': len(cands),
        }
        print('OK   %-24s %dx%d -> %s（%s）' % (key, img.width, img.height, dst, note))

    with open(META, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(meta, f, ensure_ascii=False, indent=2)
        f.write('\n')
    print('META', META)


if __name__ == '__main__':
    main()
