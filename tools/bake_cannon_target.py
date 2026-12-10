#!/usr/bin/env python3
"""烘焙手动炮的瞄准准星（v165）。

用户 2026-11-09：「原版当你点击了这种可以手动发射的植物，你的光标……
会变成一个发射的光标按钮」，给了两张原版素材
（CobCannon_target.png / CobCannon_target_shadow.png）。

杂交版 pck 里只有一张准星：
    Asset/Texture/Character/Effect/CobCannonTarget.png  (70x63, 主色 224,0,0)
没有 shadow 版本 —— 原版 PvZ 1 的 shadow 是同一轮廓的黑色剪影，用来表示
准星悬空时投在草坪上的位置。这里由准星本体派生一张：
RGB 全 0、alpha 乘 0.55（半透明黑），尺寸与本体一致，绘制时代码不做 tint，
所以只需要 vita2d_draw_texture_scale（不引入新的 vita2d API）。

产物（CMakeLists.txt 里已有 pick 目录的逐文件 FILE 条目，需同步加两行）：
    native/assets/game/pick/CobCannonTarget.png
    native/assets/game/pick/CobCannonTargetShadow.png

用法（仓库根目录）：
    python tools/bake_cannon_target.py
"""
import io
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
OUT = os.path.join(ROOT, 'native', 'assets', 'game', 'pick')
SHADOW_ALPHA = 0.55


def main():
    p = Pck(PCK)
    hit = [e for e in p.entries
           if 'CobCannonTarget.png-' in e['path'] and e['path'].endswith('.ctex')]
    if not hit:
        raise SystemExit('pck 内找不到 CobCannonTarget.png')
    img, _ = decode_ctex(p.read(hit[0]))
    img = img.convert('RGBA')
    box = img.getbbox()
    if box:
        # 裁到 alpha 包围盒：绘制时按格宽缩放，留白会让准星看起来偏小
        img = img.crop(box)
    os.makedirs(OUT, exist_ok=True)

    target = os.path.join(OUT, 'CobCannonTarget.png')
    img.save(target)

    shadow = Image.new('RGBA', img.size, (0, 0, 0, 0))
    px = img.load()
    sp = shadow.load()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            a = px[x, y][3]
            if a:
                sp[x, y] = (0, 0, 0, int(a * SHADOW_ALPHA + 0.5))
    shadow_path = os.path.join(OUT, 'CobCannonTargetShadow.png')
    shadow.save(shadow_path)

    print('target  -> %s  %s' % (target, img.size))
    print('shadow  -> %s  %s' % (shadow_path, shadow.size))


if __name__ == '__main__':
    main()
