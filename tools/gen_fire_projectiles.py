# -*- coding: utf-8 -*-
"""gen_fire_projectiles.py —— 派生「火豌豆 / 冰焰豌豆」图元，写回 proj_atlas.png

为什么要派生
------------
pck 里火豌豆**没有静态 PNG**：`Asset/Config/Projectile/Pea/Sprite/FirePea/`
只有 Adobe Animate 动画数据（`FirePea.res` 里 animeFile 指向 `FirePea.dat`，
走的是本工程已废弃的切片运行时路线）。所以直接取不到 24x24 的静态图元，
而 `TD_PROJECTILES` 里 FirePea/FirePeaS 当时只能兜底成普通绿豌豆。

本脚本的做法是**调色板重映射**，不是凭空画：
    形状/明暗  <- ProjectilePea.png（原作豌豆图元，28x28，一字不改）
    火焰色阶  <- FireballParticles.png（原作火焰粒子条，真实素材）
    冰焰色阶  <- IceFire.png（原作冰焰特效贴图，真实素材）
即"拿真实素材的配色去染真实素材的豌豆"，两个输入都来自 pck。

产物写进 `native/assets/game/proj_atlas.png` 的两个格子：
    cell (5,1)  内容区 (340, 84, 24,24)  ->  FirePea / FirePeaS
                 （这一格在原表里**只被 FirePea#38 与 FirePeaS#14 引用**，
                  改写它不会波及任何别的弹种）
    cell (4,4)  内容区 (276,276, 24,24)  ->  IceFirePea（原先空格）

注意：proj_atlas.png 是 std::ignore 的构建产物，会被 `tools/gen_assets_v11.py`
整张重建。所以本脚本在 gen_assets_v11.py 末尾被自动调用（顺序：先重建再染色）。
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
ATLAS = 'native/assets/game/proj_atlas.png'

# 目标格子：名字 -> (内容区左上角 x, y, 宽, 高)
SLOTS = {
    'FirePea':    (340, 84, 24, 24),   # cell (5,1)
    'IceFirePea': (276, 276, 24, 24),  # cell (4,4)
}

# 火焰色阶：低亮度(暗红) -> 高亮度(白黄)。
# 中段三个锚点直接取自 FireballParticles.png 实测主色
# （(254,135,33) 橙 / (254,213,83) 亮橙 / (254,253,80) 黄）。
FIRE_RAMP = [
    (72, 12, 0), (128, 26, 4), (176, 48, 8),
    (208, 78, 12), (254, 135, 33), (254, 178, 62),
    (254, 213, 83), (254, 236, 96), (254, 253, 150), (255, 255, 226),
]

# 冰焰色阶：低亮度(深青) -> 高亮度(近白)。
# 中段取自 IceFire.png 实测主色
# （(73,202,252) 天蓝 / (112,227,246) 亮青 / (151,244,232) 青白）。
ICEFIRE_RAMP = [
    (10, 34, 58), (20, 62, 104), (30, 96, 150),
    (48, 148, 208), (73, 202, 252), (94, 217, 244),
    (112, 227, 246), (140, 240, 236), (188, 252, 240), (240, 255, 252),
]


def _load_pea():
    """取原作豌豆图元（ProjectilePea.png），裁掉透明边。"""
    from PIL import Image
    from pck_tool import Pck
    from ctex_dump import decode_ctex

    pk = Pck(PCK)
    hit = None
    for e in pk.entries:
        n = e['path'].rsplit('/', 1)[-1]
        if n.startswith('ProjectilePea.png-') and n.endswith('.ctex'):
            hit = e
            break
    if not hit:
        raise RuntimeError('pck 里找不到 ProjectilePea.png')
    img = decode_ctex(pk.read(hit))[0].convert('RGBA')
    bb = img.getchannel('A').point(lambda v: 255 if v > 8 else 0).getbbox()
    return img.crop(bb) if bb else img


def _recolor(pea, ramp, size):
    """把豌豆按亮度重映射到给定色阶。alpha 原样保留（轮廓不受影响）。"""
    from PIL import Image

    src = pea.resize((size, size), Image.LANCZOS)
    out = Image.new('RGBA', (size, size))
    sp, op = src.load(), out.load()
    n = len(ramp) - 1
    for y in range(size):
        for x in range(size):
            r, g, b, a = sp[x, y]
            if a == 0:
                op[x, y] = (0, 0, 0, 0)
                continue
            # 亮度取感知权重，0..1
            lum = (0.299 * r + 0.587 * g + 0.114 * b) / 255.0
            # 轻微提升对比，让暗轮廓更沉、高光更亮（原作图元的明暗层次本来就有）
            lum = min(1.0, max(0.0, (lum - 0.25) / 0.62))
            i = lum * n
            i0 = int(i)
            i1 = min(n, i0 + 1)
            t = i - i0
            c = tuple(int(round(ramp[i0][k] * (1 - t) + ramp[i1][k] * t)) for k in range(3))
            op[x, y] = (c[0], c[1], c[2], a)
    return out


def build(atlas_path=ATLAS):
    from PIL import Image

    if not os.path.exists(atlas_path):
        print('  !! 缺少 %s，跳过火豌豆染色' % atlas_path)
        return 0
    pea = _load_pea()
    atlas = Image.open(atlas_path).convert('RGBA')
    recipes = {
        'FirePea': FIRE_RAMP,
        'IceFirePea': ICEFIRE_RAMP,
    }
    n = 0
    for name, (x, y, w, h) in SLOTS.items():
        spr = _recolor(pea, recipes[name], w)
        atlas.paste((0, 0, 0, 0), (x, y, x + w, y + h))   # 先清空该内容区
        atlas.alpha_composite(spr, (x, y))
        n += 1
        print('  %-12s -> %s @ (%d,%d,%d,%d)' % (name, atlas_path, x, y, w, h))
    atlas.save(atlas_path)
    return n


if __name__ == '__main__':
    os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    print('派生火豌豆图元：')
    print('完成 %d 个' % build())
