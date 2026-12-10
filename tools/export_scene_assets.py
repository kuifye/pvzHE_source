#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
导出关卡场景背景：真实背景图。

背景：`Asset/Config/Map/Frontlawn/Config/FrontlawnMapFrontlawnEmpty.tres`
      mapTexturePath = FrontlawnEmpty.jpg，1400x600（与 TowerDefenseMapConfig.mapSize 一致）。

阳光**不在这里导**了：旧实现是从顶栏计数器 `SunBankMobile.png` 里裁那颗
~33px 的图标再放大到 128，糊、带灰边，而且根本不是掉在地上的阳光实体。
现在改由 `tools/export_sun_sprite.py` 从原作动画
`Asset/Anime/Effect/Sun/Sun/Sun.res`（61 帧 / 60fps 脉动）抽帧生成
多帧横条。**不要再把太阳图标写回 sun.png**，否则会覆盖掉真素材。
"""
import os
import sys
import json

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
from ctex_dump import decode_ctex
from PIL import Image

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT = 'native/assets/game'


def load(p, rows, base_name):
    for r in rows:
        b = r['path'].split('/')[-1]
        if not b.endswith('.ctex'):
            continue
        base = b.split('.png-')[0].split('.jpg-')[0]
        if base == base_name:
            img, meta = decode_ctex(p.read(r))
            return img.convert('RGBA'), meta
    return None, None


def main():
    rows = json.load(open('work/pck_index.json', encoding='utf-8'))
    p = Pck(PCK)
    os.makedirs(OUT, exist_ok=True)

    bg, meta = load(p, rows, 'FrontlawnEmpty')
    print('FrontlawnEmpty %dx%d' % (meta['w'], meta['h']))
    bg.convert('RGB').save(os.path.join(OUT, 'bg_frontlawn.png'))
    print('-> bg_frontlawn.png', bg.size)

    # 阳光贴图见 tools/export_sun_sprite.py —— 原来那段「从 SunBankMobile
    # 裁图标再放大」的代码已删除（产出糊图 + 灰边，且不是阳光实体）。
    p.close()


if __name__ == '__main__':
    main()
