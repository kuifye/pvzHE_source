#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""导出「亡语坑洞」图集 + 死灵法师施法条带（v190）。

## 为什么要这个脚本

杂交版里死灵法师僵尸 / 骷髅僵尸 / 骷髅小鬼僵尸 / 重生法师僵尸都有同一条亡语：
**在地面上首次死亡时原地留下一个坑洞，30 秒后借助坑洞复活**。坑洞不是「空坑」，
而是「半埋在土里的僵尸脑袋 + 土块」，30 秒里分两个阶段（完整 -> 半塌），
到点把对应僵尸从坑里放出来。贴图在 pck 的 Adobe Animate 图集里，按图层组
（AdobeAnimateSprite.SetFliter）分阶段：

    layer 0 = "CraterWhole"  第 0 阶段（0 ~ dieDownTime/2）
    layer 1 = "CraterHalf"   第 1 阶段（dieDownTime/2 ~ dieDownTime）
    layer 2 = "AnimeClips"   空组，运行时 SetFliter 到第三阶段时什么都不画

`export_character()` 默认把三组叠在一张图上，所以这里按 stage 传 drop_layers
只留一组 —— 这正是原作 SetFliter 的等价做法。

## 数据出处（全部实测，不是估的）

| 项 | 值 | 来源 |
|---|---|---|
| 坑洞存续 | 30 秒 | `TowerDefenseCraterN.res` 的 `dieDownTime = 30.0` |
| 阶段数 | 2 | 同上 `dieDownFliters = ["CraterWhole","CraterHalf"]` |
| 推进规则 | 每 `dieDownTime/stageMax*(stage+1)` 秒进一阶 | `WeatheringComponent.Processing()` |
| 到点行为 | `DieDown()` -> `SpawnWeatheredZombie(<名字>)` | `TowerDefenseCraterN/K/NG/Imp.cs` |
| 各坑洞对应僵尸 | N=Necromancer / K=Skeleton / NG=NecromancerG / Imp=ImpSkeleton | 同名 .cs |
| 四套地形 | Day / Night / Water / WaterNight | 各坑洞 .res 的 clips |

地面/夜晚/水面分支与 `TowerDefenseCrater.environmentAnimeComponent.SetFrame(isNight,isWater)`
一一对应，和工程里毁灭菇弹坑（v163）用的是同一套四选一规则。

## 输出

1. `native/assets/game/zombie_craters.png` —— 图集，CELL_W x CELL_H 一格：

       列 = 地形 0 Day / 1 Night / 2 Water / 3 WaterNight
       行 = kind*2 + stage
           0 N-whole   1 N-half
           2 K-whole   3 K-half
           4 NG-whole  5 NG-half
           6 Imp-whole 7 Imp-half

   每格内按「水平居中、底边贴格底」摆放（运行时底边对齐格脚线）。

2. `native/src/battle/zombie_crater_art.h` —— 上面布局的 C 侧常量。

3. `native/assets/game/zombies/ZombieNecromancer/ZombieNecromancer_Spawn.png`
   —— 死灵法师的召唤动作（25 帧 @12fps，Spawn 剪辑 144..168 帧），
   尺寸与同目录 Walk/Eat/Death 完全一致（204x211/帧），
   供 `zombie_sprite.c` 的 NECRO_EXTRA_CLIPS 显示专用状态使用。

运行：cd <repo> && PYTHONPATH=tools python3 tools/export_zombie_crater_art.py
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image

from pvztool.formats.pck_tool import Pck
from pvztool.animation.anime_extract import (
    Atlas, GlobalAtlasManifest, export_character,
    DEFAULT_ATLAS, DEFAULT_MANIFEST)

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PCK = os.path.join(ROOT, 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck')
OUT = os.path.join(ROOT, 'native/assets/game/zombie_craters.png')
HDR = os.path.join(ROOT, 'native/src/battle/zombie_crater_art.h')
TMP = os.path.join(ROOT, 'work/zombie_crater_anim')

# 顺序即 C 侧 ZCR_KIND_* 与图集行号，勿随意重排。
KINDS = ['CraterN', 'CraterK', 'CraterNG', 'CraterImp']
KIND_NAMES = ['NECROMANCER', 'SKELETON', 'NECROMANCER_G', 'IMP_SKELETON']
TERRAINS = ['Day', 'Night', 'Water', 'WaterNight']
# stage 0 只留 CraterWhole(0)，stage 1 只留 CraterHalf(1)；AnimeClips(2) 运行时不可见。
STAGES = [('whole', [1, 2]), ('half', [0, 2])]
CELL_W = 96
CELL_H = 96


def char_res(pck, name):
    return pck.find('.godot/exported/adobe_animate/Asset/Anime/Character/Crater/'
                    '%s/%s.res' % (name, name))


def frame_of(m, clip, sub):
    """取某 clip 的第 0 帧（坑洞每 clip 只有 1 帧）。"""
    c = m['clips'][clip]
    img = Image.open(os.path.join(sub, c['strip'].replace('\\', '/')))
    return img.convert('RGBA').crop((0, 0, m['cell_w'], m['cell_h']))


def main():
    assert os.path.exists(PCK), PCK
    pck = Pck(PCK)
    atlas = Atlas(pck.read(pck.find(DEFAULT_ATLAS)))
    manifest = GlobalAtlasManifest(pck.read(pck.find(DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    os.makedirs(TMP, exist_ok=True)

    out = Image.new('RGBA', (CELL_W * len(TERRAINS), CELL_H * len(KINDS) * len(STAGES)),
                    (0, 0, 0, 0))
    cell_w_max = 0
    cell_h_max = 0

    for ki, name in enumerate(KINDS):
        e = char_res(pck, name)
        assert e, 'no Animate .res for ' + name
        for si, (label, drop) in enumerate(STAGES):
            sub = os.path.join(TMP, '%s_%s' % (name, label))
            os.makedirs(sub, exist_ok=True)
            m = export_character(pck, atlas, manifest, e, sub, False, drop_layers=set(drop))
            assert m, 'export failed for %s/%s' % (name, label)
            cell_w_max = max(cell_w_max, m['cell_w'])
            cell_h_max = max(cell_h_max, m['cell_h'])
            row = ki * len(STAGES) + si
            for ti, terrain in enumerate(TERRAINS):
                im = frame_of(m, terrain, sub)
                bb = im.getchannel('A').getbbox()
                if bb:
                    im = im.crop(bb)
                # 水平居中、底边贴格底（运行时的落点是格脚线）
                x = ti * CELL_W + (CELL_W - im.width) // 2
                y = row * CELL_H + CELL_H - im.height
                out.alpha_composite(im, (x, y))
            print('  [%s/%s] cell %dx%d clips=%s'
                  % (name, label, m['cell_w'], m['cell_h'], sorted(m['clips'].keys())))

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    out.save(OUT)
    print('wrote', OUT, out.size, os.path.getsize(OUT), 'bytes  (max source cell %dx%d)'
          % (cell_w_max, cell_h_max))

    hdr = '''/* zombie_crater_art.h —— 由 tools/export_zombie_crater_art.py 生成，勿手改。
 *
 * 图集 native/assets/game/zombie_craters.png 的格号布局。每个坑洞有两张（两阶段），
 * 四套地形各一列 —— 与毁灭菇弹坑（v163）同一套「水面 > 夜间 > 白天」四选一。
 * 数据出处：TowerDefenseCraterN/K/NG/Imp.res 的 dieDownFliters
 * = ["CraterWhole","CraterHalf"]、dieDownTime = 30.0。
 */
#ifndef ZOMBIE_CRATER_ART_H
#define ZOMBIE_CRATER_ART_H

#define ZCR_ART_CELL_W   %d
#define ZCR_ART_CELL_H   %d
#define ZCR_ART_TERRAINS 4   /* 0 Day / 1 Night / 2 Water / 3 WaterNight */
#define ZCR_ART_STAGES   2   /* 0 whole / 1 half */

/* 行号 = kind * ZCR_ART_STAGES + stage */
#define ZCR_ART_KIND_NECROMANCER   0
#define ZCR_ART_KIND_SKELETON      1
#define ZCR_ART_KIND_NECROMANCER_G 2
#define ZCR_ART_KIND_IMP_SKELETON  3
#define ZCR_ART_KINDS              4

#endif
''' % (CELL_W, CELL_H)
    with open(HDR, 'w', encoding='utf-8', newline='\n') as f:
        f.write(hdr)
    print('wrote', HDR)

    # ---- 法师三兄弟的施法条带 -------------------------------------------
    #   N 的召唤动作在剪辑 "Spawn" 里，B/G 的治疗/强化动作在剪辑 "Shooting" 里
    #   （三个 .cs 各自的 SpawnEntered / ShootingEntered 就是这一条）。
    #   三者都是 25 帧 @12fps，施法期间 sprite.timeScale = 1.5。
    #   缩放口径不自己算：直接读同目录已有的 Walk 条带，按它的「单帧宽 x 高」
    #   缩放出新条带，这样与 ZSPR[] 已登记的 ref_cx / foot_y / ref_h 完全对齐
    #   （烘焙管线对每个角色的缩放系数不同：N 约 0.907、B 约 1.294、G 约 1.225）。
    from pvztool.animation.anime_extract import find_char_res
    for name, clip in (('ZombieNecromancer', 'Spawn'),
                       ('ZombieNecromancerB', 'Shooting'),
                       ('ZombieNecromancerG', 'Shooting')):
        ce = find_char_res(pck, name)
        assert ce, 'no %s res' % name
        csub = os.path.join(TMP, 'necro_' + name)
        os.makedirs(csub, exist_ok=True)
        cm = export_character(pck, atlas, manifest, ce, csub, False)
        info = cm['clips'][clip]
        frames = info['frames']
        strip = Image.open(os.path.join(
            csub, info['strip'].replace('\\', '/'))).convert('RGBA')
        outdir = os.path.join(ROOT, 'native/assets/game/zombies', name)
        ref_path = os.path.join(outdir, name + '_Walk.png')
        ref = Image.open(ref_path)
        ref_fw = ref.width // cm['clips']['Walk']['frames']
        ref_fh = ref.height
        strip = strip.resize((ref_fw * frames, ref_fh), Image.LANCZOS)
        os.makedirs(outdir, exist_ok=True)
        dst = os.path.join(outdir, '%s_%s.png' % (name, clip))
        strip.save(dst)
        print('wrote %s %s (source cell %dx%d -> %dx%d/frame, %d frames)'
              % (dst, strip.size, cm['cell_w'], cm['cell_h'],
                 ref_fw, ref_fh, frames))

    pck.close()


if __name__ == '__main__':
    main()
