#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V310：把「宝箱弹」原作图元导出并烘焙（v313 起只烘这一张）。

来源（pck 0.30.0.Csharp，Godot .ctex）：
  .godot/imported/ProjectileChest.png-*.ctex   50x45  Asset/Config/Projectile/Chest/

产物：
  native/assets/game/ProjectileChest.png   50x45，烘进 proj_atlas.png 的 (256,576)

v313：黄金碎片亡语整套关闭，原先一起导出的 GoldShard.png（98x98）不再需要，
      精灵注册 / CMake 资源项 / 贴图文件都已删除，本脚本不再产出它。

(256,576) 是图集底部空白区：v296 的 SunSpore 占 (208,576)-(253,619)，
右侧 (256,576)-(306,621) 与所有 68 个已登记弹种矩形都不相交，且像素全透明。
脚本每次先清空目标矩形再贴，重复运行幂等；不触碰任何已有弹种图元。

用法（仓库根目录，需带 Pillow 的 Python）：
    py -3 tools/bake_richwood.py
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

from pck_tool import Pck            # noqa: E402
from ctex_dump import decode_ctex   # noqa: E402
from PIL import Image              # noqa: E402

PCK = os.path.join(ROOT, 'resources', 'hybrid_game',
                   '植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
ASSETS = os.path.join(ROOT, 'native', 'assets', 'game')
ATLAS = os.path.join(ASSETS, 'proj_atlas.png')
ATLAS_X, ATLAS_Y = 256, 576


def extract(pck, name, out_name):
    hit = [e for e in pck.entries
           if ('/' + name + '.png-') in e['path'] and e['path'].endswith('.ctex')]
    if not hit:
        raise SystemExit('pck 内找不到 %s 的 ctex' % name)
    img = decode_ctex(pck.read(hit[0]))[0].convert('RGBA')
    out = os.path.join(ASSETS, out_name)
    img.save(out)
    print('  %-22s %dx%d -> %s' % (name, img.width, img.height, out_name))
    return img


def main():
    pck = Pck(PCK)
    chest = extract(pck, 'ProjectileChest', 'ProjectileChest.png')

    atlas = Image.open(ATLAS).convert('RGBA')
    if atlas.width < ATLAS_X + chest.width or atlas.height < ATLAS_Y + chest.height:
        raise SystemExit('proj_atlas.png 尺寸不足：%s' % (atlas.size,))
    # 幂等：只清这一格再贴；该格在 V310 之前恒为全透明。
    atlas.paste((0, 0, 0, 0),
                (ATLAS_X, ATLAS_Y, ATLAS_X + chest.width, ATLAS_Y + chest.height))
    atlas.alpha_composite(chest, (ATLAS_X, ATLAS_Y))
    atlas.save(ATLAS)
    print('  Chest -> proj_atlas.png (%d,%d)，表尾追加：' % (ATLAS_X, ATLAS_Y))
    print('    { "Chest", %d, %d, %d, %d, %d, %d },' %
          (ATLAS_X, ATLAS_Y, chest.width, chest.height, chest.width, chest.height))


if __name__ == '__main__':
    main()
