#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""bake_fire_effects.py —— 火豌豆弹丸 + 命中火焰的**真素材**烘焙

背景（2026-11-05 用户报）
------------------------
1) 弹丸素材不对：`gen_fire_projectiles.py` 当年拿不到静态图元，只能把
   `ProjectilePea.png`（普通绿豌豆）按火焰色阶重映射，于是「火豌豆」其实
   是一颗染成橙色的绿豌豆，形状与原作完全不同。
2) 命中火焰不对：`battle_render.c` 的 `kind == 4` 直接画
   `FireballParticles.png` 的第一帧（106×72，Boss 火球粒子），又大又横躺，
   而且只有一团，跟原作的「几股小火苗往上窜一下」差得远。

本脚本从 pck 里直接取两处原作数据：

  A. 弹丸（v159 起是**两套独立动画**，不能共用一张图）：
     - `Asset/Config/Projectile/Pea/Sprite/FirePea/FirePea.res`
       金心葵花籽核心，普通豌豆经过火焰点燃后的火豌豆（橙红火焰 + 金黄花心）；
       原作 PeaToFirePea.tres 的 projectileScene 就指向 FirePea.tscn。
       输出 `native/assets/game/fire_pea.png`（25 帧，118x44 一格）。
     - `Asset/Config/Projectile/Pea/Sprite/FirePeaS/FirePeaS.res`
       橙红火球核心，向日葵女王发射的追踪火豌豆；原作 FirePeaS.tres 的
       hitTargetEventList 挂 BuffBurn、hitCharacterEventList 挂 BuffRedHeat，
       还有同格溅射（见 battle_burn.h）。
       输出 `native/assets/game/fire_pea_queen.png`（25 帧，112x44 一格）。
     两套都是 25 帧 / 12fps，layers: FirePea / FirePea_flames / spark1..3；
     两个场景节点的 `offset` 都是 `Vector2(-40,-40)`，即**美术坐标 (40,40)
     对应弹体位置**（实测正好落在豌豆核心中心），所以烘焙时以 (40,40) 为
     锚点，把锚点对齐到单元格中心，运行时绕中心旋转才不会甩偏。

     ⚠ 2026-11-10 维护者实机核对：「火豌豆有两种，一种是向日葵的，一种是
     普通火豌豆，两种贴图用反了（仅仅贴图反了，别的没反）」。v159~v195 把
     `fire_pea.png` 烘成 FirePeaS.res、`fire_pea_queen.png` 烘成 FirePea.res，
     与实机观感相反。这里只交换**两个 res 的来源**，弹种名、伤害、命中附加
     效果一律不动（FirePea/FirePeaS 的数值口径见 battle_burn.h 与
     battle.c 的 fire_pea_after_hit）。要回退只需把下面两行常量换回来重烘。

  B. 命中火焰：`Asset/Anime/Effect/Fire/Base/Fire.res` 的 `Done` 片段
     - FireSplats 场景 = flashAnimeData:Fire.tres + clip "Done" +
       scale (0.5,0.5) + offset (0,-80)
     - 46 帧 / 60fps ≈ 0.77s；起手三股朝上的火舌，随后上窜、收小、消失。
     - 烘焙时按 0.5 倍降采样（运行时就是按 0.5 画，提前缩不让 GPU 双线性糊）
     - 输出 `native/assets/game/fire_splat.png`（横条，单元格 W×H 见运行输出）

两个输出都保留单元格左上的**舞台原点**信息，写进 `fire_fx_meta.json`，
C 侧常量与它对齐（见 battle_render.c 里的 FIRE_* 注释）。
"""
import json
import math
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import anime_extract as A

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT = 'native/assets/game'
META = os.path.join(OUT, 'fire_fx_meta.json')

# 弹丸：锚点 = 场景 offset(-40,-40) 取反后的美术坐标（两套场景一致）
# v196（2026-11-10 维护者实机核对）：两套美术的归属与 v159 注释相反 ——
#   PEA_RES       = 普通豌豆被点燃后的火豌豆（焦黑核 + 黄色火星 + 黄色火舌）
#   PEA_QUEEN_RES = 向日葵女王的追踪火球（橙红圆核 + 橙色火舌）
# 只交换来源，弹种名 / 伤害 / 命中效果不动。
#
# ⚠ 别按 .res 名字「修正」回去：原作注册表里 **名字与美术是交叉的** ——
#   `TowerDefensePlantQueenSunFlowerFireComponentDefinition.res` 的
#   projectileName = "FirePea"，`Registry/Projectile/Config/Pea/FirePea.tres`
#   的 projectileScene 也指向 `FirePea/FirePea.tscn`，但实机女王打出来的是
#   **橙红核**（即 FirePeaS.res 那套）。维护者 2026-11-10 二次确认「女王=橙红核」，
#   并以实际观感为准（FirePea.tscn 在 pck 里只导出 .scn 二进制，未逐层解出来，
#   可能内部 flashAnimeData 或染色另接了 FirePeaS）。同样，点燃规则
#   `ProjectileChange/Single/Fire/PeaToFirePea` 落到 FirePea → 焦黑核，与实机的
#   「点燃豌豆=焦黑核」一致。即两套美术与弹种**外观上**是对的上的。
PEA_RES = 'Asset/Config/Projectile/Pea/Sprite/FirePea/FirePea.res'
PEA_QUEEN_RES = 'Asset/Config/Projectile/Pea/Sprite/FirePeaS/FirePeaS.res'
PEA_ANCHOR = (40.0, 40.0)

# 命中火焰：FireSplats 场景的 clip / 缩放 / 偏移
SPLAT_RES = 'Asset/Anime/Effect/Fire/Base/Fire.res'
SPLAT_CLIP = 'Done'
SPLAT_SCALE = 0.5
SPLAT_OFFSET_Y = -80.0

CANVAS = (-260, -300, 520, 560)   # 栅格化暂存画布（原点在中心）


def load_res(pck, rel):
    for e in pck.entries:
        if e['path'].endswith(rel):
            return e
    raise SystemExit('pck 里找不到 ' + rel)


def raster_all(pck, atlas, manifest, rel, clip=None, fps_skip=1):
    entry = load_res(pck, rel)
    props = A.parse_res(pck.read(entry))
    _, _, rects, pages = manifest.resolve(props['animeFile'])
    skip = A.detect_fill_media(atlas, rects, pages)
    clips = A.get_clips(props)
    if clip and clip in clips:
        f0, f1 = clips[clip]
    elif clips:
        f0, f1 = list(clips.values())[0]
    else:
        f0, f1 = 0, int(props['frameMax']) - 1
    ox, oy, cw, ch = CANVAS
    frames = []
    for i in range(f0, f1 + 1):
        if (i - f0) % fps_skip:
            continue
        frames.append(A.raster_frame(props, atlas, i, rects, pages, ox, oy, cw, ch, skip))
    return frames, props, (ox, oy, cw, ch)


def union_bbox(frames):
    boxes = [f.getbbox() for f in frames if f.getbbox()]
    if not boxes:
        raise SystemExit('全部帧为空')
    return (min(b[0] for b in boxes), min(b[1] for b in boxes),
            max(b[2] for b in boxes), max(b[3] for b in boxes))


def bake_pea(pck, atlas, manifest, res=PEA_RES, out_name='fire_pea.png'):
    """25 帧火豌豆，锚点 (40,40) 居中。res/out_name 用于两套动画分别烘焙。"""
    frames, props, (ox, oy, _, _) = raster_all(pck, atlas, manifest, res)
    # 画布坐标 -> 舞台坐标
    def st(b):
        return (b[0] + ox, b[1] + oy, b[2] + ox, b[3] + oy)
    bx = st(union_bbox(frames))
    ax, ay = PEA_ANCHOR
    half_w = max(ax - bx[0], bx[2] - ax)
    half_h = max(ay - bx[1], bx[3] - ay)
    cw = int(math.ceil(half_w * 2))
    ch = int(math.ceil(half_h * 2))
    left, top = ax - cw * 0.5, ay - ch * 0.5
    out = []
    for f in frames:
        cell = Image.new('RGBA', (cw, ch), (0, 0, 0, 0))
        cell.alpha_composite(f, (int(round(-left)) + ox, int(round(-top)) + oy))
        out.append(cell)
    strip = A.make_strip(out)
    strip.save(os.path.join(OUT, out_name))
    print('%s  %dx%d  cells=%d  cell=%dx%d  fps=%.0f  anchor=(%.1f,%.1f)'
          % (out_name, strip.width, strip.height, len(out), cw, ch,
             props['frameRate'], ax, ay))
    return {'file': out_name, 'frames': len(out), 'cell_w': cw, 'cell_h': ch,
            'fps': props['frameRate'], 'anchor': [ax, ay],
            'source': res, 'source_bbox_stage': list(bx)}


def bake_splat(pck, atlas, manifest):
    """46 帧命中火焰，按 0.5 降采样；记录舞台原点在单元格内的位置。"""
    frames, props, (ox, oy, _, _) = raster_all(pck, atlas, manifest, SPLAT_RES,
                                                clip=SPLAT_CLIP)
    bx = union_bbox(frames)
    sx, sy = bx[0] + ox, bx[1] + oy
    ex, ey = bx[2] + ox, bx[3] + oy
    cw = int(math.ceil((ex - sx) * SPLAT_SCALE))
    ch = int(math.ceil((ey - sy) * SPLAT_SCALE))
    # 舞台原点 (0,0) 在单元格里的位置（按 0.5 缩放后）
    origin_x = (0.0 - sx) * SPLAT_SCALE
    origin_y = (0.0 - sy) * SPLAT_SCALE
    out = []
    for f in frames:
        crop = f.crop(bx)
        crop = crop.resize((max(1, int(round(crop.width * SPLAT_SCALE))),
                            max(1, int(round(crop.height * SPLAT_SCALE)))),
                           Image.LANCZOS)
        cell = Image.new('RGBA', (cw, ch), (0, 0, 0, 0))
        cell.alpha_composite(crop, (0, 0))
        out.append(cell)
    strip = A.make_strip(out)
    strip.save(os.path.join(OUT, 'fire_splat.png'))
    print('fire_splat.png %dx%d  cells=%d  cell=%dx%d  fps=%.0f  origin_in_cell=(%.1f,%.1f)'
          % (strip.width, strip.height, len(out), cw, ch, props['frameRate'],
             origin_x, origin_y))
    return {'file': 'fire_splat.png', 'frames': len(out), 'cell_w': cw, 'cell_h': ch,
            'fps': props['frameRate'], 'origin_in_cell': [origin_x, origin_y],
            'scene_scale': SPLAT_SCALE, 'scene_offset_y': SPLAT_OFFSET_Y,
            'source': SPLAT_RES, 'clip': SPLAT_CLIP,
            'source_bbox_stage': [sx, sy, ex, ey]}


def main():
    os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    pck = A.Pck(PCK)
    atlas = A.Atlas(pck.read(pck.find(A.DEFAULT_ATLAS)))
    manifest = A.GlobalAtlasManifest(
        pck.read(pck.find(A.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    meta = {'pea': bake_pea(pck, atlas, manifest),
            'pea_queen': bake_pea(pck, atlas, manifest, PEA_QUEEN_RES,
                                  'fire_pea_queen.png'),
            'splat': bake_splat(pck, atlas, manifest)}
    with open(META, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(meta, f, ensure_ascii=False, indent=1)
    print('->', META)


if __name__ == '__main__':
    main()
