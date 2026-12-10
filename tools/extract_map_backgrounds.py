#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""从原始 pck 提取各地图主背景图到 native/assets/game/bg_*.png（Phase A）。

移植版渲染目前只认前院（Frontlawn）背景，其余主线地图（后院/屋顶/宝藏岛/亡灵村）
在 pck 里以 Godot 压缩纹理（.ctex / GST2）形式存在。本脚本把它们的“主背景”
（一张完整背景图，如 Backyard.jpg）解码成 PNG，供 S_BG_* 精灵加载。

注意：只取“主背景”这一层；地面（*Floor.png）、水池遮罩（*PoolMask.png）、
水池着色（*PoolShading*.jpg）等分层资源留待后续细化，不在本次范围。
"""
import sys
import os
import re

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
from pvztool.formats import ctex_dump

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUTDIR = 'native/assets/game'

# 输出文件名 -> pck 内主背景基名（对应 imported/<base>.<ext>-<hash>.s3tc.ctex）
BG = {
    'bg_backyard': 'Backyard',
    'bg_backyard_night': 'BackyardNight',
    'bg_backyard_full': 'BackyardFull',
    'bg_backyard_night_full': 'BackyardNightFull',
    'bg_roof': 'Roof',
    'bg_roof_night': 'RoofNight',
    'bg_treasure_frontlawn': 'TreasureIslandFrontLawn',
    'bg_treasure_frontlawn_night': 'TreasureIslandFrontLawnNight',
    'bg_treasure_backyard': 'TreasureIslandBackyard',
    'bg_treasure_backyard_night': 'TreasureIslandBackyardNight',
    'bg_undead_lawn': 'UndeadVillageLawn',
    'bg_undead_halflawn': 'UndeadVillageHalfLawn',
    'bg_undead_empty': 'UndeadVillageEmpty',
    'bg_undead_broken': 'UndeadVillageBroken',
    'bg_frontlawn_cold': 'FrontlawnCold',
    'bg_frontlawn_cold_big': 'FrontlawnColdBig',
    'bg_frontlawn_night_cold': 'FrontlawnNightCold',
    'bg_frontlawn_night_cold_big': 'FrontlawnNightColdBig',
    'bg_chess': 'Chess',
    'bg_vampire': 'Vampire',
    'bg_heaven': 'Heaven',
    'bg_frontlawn_big': 'FrontlawnBig',
    'bg_frontlawn_night_big': 'FrontlawnNightBig',
    'bg_frontlawn_night_empty': 'FrontlawnNightEmpty',
    'bg_outside_frontlawn': 'OutsideFrontlawn',
    'bg_outside_frontlawn_night': 'OutsideFrontlawnNight',
}


def find_ctex(pk, base):
    # 路径形如 .godot/imported/<base>.<ext>-<hash>.s3tc.ctex，匹配末尾文件名
    # 必须按 basename 精确匹配：re.search 会让 'Frontlawn.jpg-' 误配
    # 'OutsideFrontlawn.jpg-' / 'TreasureIslandFrontlawn.jpg-'。
    for ext in ('jpg', 'png'):
        pat = re.compile(r'^' + re.escape(base) + r'\.' + ext +
                         r'-[0-9a-f]+\.s3tc\.ctex$', re.I)
        for e in pk.entries:
            if pat.match(os.path.basename(e['path'])):
                return e
    return None


def main():
    pk = Pck(PCK)
    os.makedirs(OUTDIR, exist_ok=True)
    for out, base in BG.items():
        e = find_ctex(pk, base)
        if not e:
            print('SKIP (未找到主背景):', base)
            continue
        data = pk.read(e)
        try:
            img, meta = ctex_dump.decode_ctex(data)
        except Exception as ex:
            print('DECODE FAIL:', base, ex)
            continue
        dst = os.path.join(OUTDIR, out + '.png')
        img.save(dst)
        print('OK %s  (%dx%d)' % (dst, img.size[0], img.size[1]))


if __name__ == '__main__':
    main()
