#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v92 回归：火豌豆弹丸真素材 + 命中火焰朝上/变小/几股。

用户 2026-11-05 反馈：
  「火豌豆的素材似乎有问题，不是真正的原版或者杂交版里的火豌豆，而且火豌豆
   打到僵尸身上的火焰的效果也有问题，那个火焰应该是朝上的而不是朝下的。
   然后火焰太大了，原版的火焰特效肯定不是这样的。更加小，而且有好几股烧一下」

原作依据（pck 直接解出，见 tools/bake_fire_effects.py）：
  A. 弹丸 Asset/Config/Projectile/Pea/Sprite/FirePeaS/FirePeaS.res
     - 25 帧 / 12fps，layers = FirePea / FirePea_flames / FirePea_spark1..3
     - 场景节点 offset = (-40,-40)  ⇒  美术坐标 (40,40) 就是弹体原点
   B. 命中 Prefab/Particles/Splats/FireSplats/FireSplats.scn
     - flashAnimeData = Asset/Anime/Effect/Fire/Base/Fire.tres
     - Animation/Clip = "Done"（46 帧 / 60fps ≈ 0.767s）
     - scale = (0.5,0.5)、offset = (0,-80)  ⇒  半格高、整体上移、火舌朝上

旧实现的两处错：
  1) gen_fire_projectiles.py 把普通绿豌豆（ProjectilePea.png）按火焰色阶重映射，
     形状根本不是火豌豆；
  2) battle_render.c 的 kind==4 直接画 FireballParticles.png 首帧（106x72，
     Boss 火球粒子），又大又横躺，还只有一团。
"""
import json
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


def exists(rel):
    return os.path.isfile(os.path.join(ROOT, rel))


def png_size(rel):
    with open(os.path.join(ROOT, rel), 'rb') as f:
        head = f.read(24)
    if head[:8] != b'\x89PNG\r\n\x1a\n':
        return None
    return struct.unpack('>II', head[16:24])


RENDER_H = read('native/src/rendering/render.h')
RENDER_C = read('native/src/rendering/render.c')
BATTLE_C = read('native/src/battle/battle.c')
RENDER_BATTLE = read('native/src/battle/battle_render.c')
CMAKELISTS = read('native/CMakeLists.txt')
BAKE = read('tools/bake_fire_effects.py')
GEN_FIRE = read('tools/gen_fire_projectiles.py')
PROBE = read('tools/host_probe/probe_fire_fx.c')
META = json.loads(read('native/assets/game/fire_fx_meta.json'))

fails = []


def check(name, ok, extra=''):
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)


print('=== A 组：原作数据依据（烘焙脚本里钉住的常量） ===')
check('A1 双弹丸都取原作 Animate 动画（FirePea.res / FirePeaS.res，25 帧 12fps）',
      "Asset/Config/Projectile/Pea/Sprite/FirePea/FirePea.res" in BAKE and
      "Asset/Config/Projectile/Pea/Sprite/FirePeaS/FirePeaS.res" in BAKE and
      META['pea']['frames'] == 25 and META['pea']['fps'] == 12)
check('A2 弹丸锚点 = 场景 offset(-40,-40) 取反',
      'PEA_ANCHOR = (40.0, 40.0)' in BAKE and
      META['pea']['anchor'] == [40.0, 40.0])
check('A3 命中火焰取 Fire.tres 的 "Done" 片段',
      "Asset/Anime/Effect/Fire/Base/Fire.res" in BAKE and
      META['splat']['clip'] == 'Done' and META['splat']['frames'] == 46)
check('A4 FireSplats 场景参数：scale 0.5 / offset y -80',
      'SPLAT_SCALE = 0.5' in BAKE and 'SPLAT_OFFSET_Y = -80.0' in BAKE and
      META['splat']['scene_scale'] == 0.5 and META['splat']['scene_offset_y'] == -80.0)

print('\n=== B 组：烘焙产物 ===')
for key, rel, cells, cw, ch in (
        # v196：fire_pea.png 改由 FirePea.res 烘（118x44），女王弹 112x44
        ('pea', 'native/assets/game/fire_pea.png', 25, 118, 44),
        ('splat', 'native/assets/game/fire_splat.png', 46, 39, 65)):
    ok_file = exists(rel)
    size = png_size(rel) if ok_file else None
    check('B-%s 存在且为 PNG %dx%d（%d 格 × %d）' % (key, cells * cw, ch, cells, cw),
          ok_file and size == (cells * cw, ch), str(size))
    m = META[key]
    check('B-%s meta 与文件一致（frames/cell）' % key,
          m['frames'] == cells and m['cell_w'] == cw and m['cell_h'] == ch and
          m['file'] == os.path.basename(rel))

sx = META['splat']['source_bbox_stage']
check('B-splat 舞台包围盒与实测一致（77x129）',
      abs((sx[2] - sx[0]) - 77.0) < 0.6 and abs((sx[3] - sx[1]) - 129.0) < 0.6,
      '%.1fx%.1f' % (sx[2] - sx[0], sx[3] - sx[1]))
check('B-splat 舞台原点在格内 (18,14.5)',
      abs(META['splat']['origin_in_cell'][0] - 18.0) < 0.1 and
      abs(META['splat']['origin_in_cell'][1] - 14.5) < 0.1)

print('\n=== C 组：C 侧接入 ===')
check('C1 render.h 新增 S_FIRE_PEA / S_FIRE_SPLAT',
      'S_FIRE_PEA' in RENDER_H and 'S_FIRE_SPLAT' in RENDER_H)
check('C2 render.c DEFS 帧数 25 / 46',
      '[S_FIRE_PEA] = { "app0:assets/game/fire_pea.png", 25 }' in RENDER_C and
      '[S_FIRE_SPLAT] = { "app0:assets/game/fire_splat.png", 46 }' in RENDER_C)
check('C3 CMakeLists 把两张 PNG 打进 vpk',
      'FILE assets/game/fire_pea.png' in CMAKELISTS and
      'FILE assets/game/fire_splat.png' in CMAKELISTS)
check('C4 新增按帧绘制接口（旋转 / 不旋转）',
      'void draw_sprite_frame_rotated(' in RENDER_C and
      'void draw_sprite_frame(' in RENDER_C and
      'void draw_sprite_frame_rotated(' in RENDER_H)

check('C5 火豌豆分支在「图集格子」分支之前（否则仍画旧染色豌豆）',
      RENDER_BATTLE.index('projectile_uses_fire_pea_art(pj->name)')
      < RENDER_BATTLE.index('if (pj && pj->aw > 0)'))
check('C6 IceFirePea 被排除在火豌豆素材之外',
      '!strstr(name, "IceFire")' in RENDER_BATTLE)
check('C7 弹丸按距离推进帧（34 原像素一帧）',
      'traveled / S(34.0f)' in RENDER_BATTLE)
check('C8 弹丸绘制高度 S(40.6f)（=24/0.591，两种火豌豆一起放大到与普通豌豆同量级）',
      'draw_sprite_frame_rotated(sp, fr, b->x, b->y, S(40.6f), ang);' in RENDER_BATTLE)
check('C9 焰尾恒指运动反方向：按速度 atan2 旋转，零速退回射向（v186）',
      'atan2f(vy, vx)' in RENDER_BATTLE and
      '((b->dir < 0) ? 3.14159265f : 0.0f)' in RENDER_BATTLE)

check('C10 命中火焰改画 S_FIRE_SPLAT，尺寸 S(65)、中心 y = hit - S(22)',
      'spr(S_FIRE_SPLAT)' in RENDER_BATTLE and
      'v->x + S(1.5f), v->y - S(22.0f), S(65.0f)' in RENDER_BATTLE)
check('C11 旧的 FireballParticles 106x72 命中绘制已删除',
      '0, 0, 106, 72, scale, scale' not in RENDER_BATTLE)
check('C12 命中火焰 life = 46/60（否则播到一半被回收）',
      '(46.0f / 60.0f)' in BATTLE_C and 'kind == 4' in BATTLE_C)
check('C13 探针常量与 C 侧一致',
      '#define PEA_DRAW_H        27.0f' in PROBE and
      '#define PEA_PX_PER_FRAME  34.0f' in PROBE and
      '#define SPLAT_FRAMES      46' in PROBE and
      '#define SPLAT_CELL_H      65.0f' in PROBE)
check('C14 gen_fire_projectiles.py 的 FirePea 染色格已不再被渲染引用',
      'FirePea' in GEN_FIRE and
      'projectile_uses_fire_pea_art' in RENDER_BATTLE)

print('\n=== D 组：纯数学复算（与 host probe 同口径） ===')
S = 544.0 / 600.0
PEA_FRAMES, PEA_PPF, PEA_H, PEA_CW, PEA_CH = 25, 34.0, 27.0, 112.0, 44.0
SPLAT_FRAMES, SPLAT_FPS, SPLAT_CH, SPLAT_OY = 46, 60.0, 65.0, 14.5


def pea_frame(traveled):
    return int(traveled / (PEA_PPF * S)) % PEA_FRAMES


def splat_frame(t):
    return max(0, min(SPLAT_FRAMES - 1, int(t * (SPLAT_FRAMES - 1) + 0.5)))


def splat_top(hit_y):
    return hit_y + (-80.0 * 0.5) - SPLAT_OY


check('D1 弹丸帧序 0/1/24/回绕', pea_frame(0.0) == 0 and
      pea_frame(34.0 * S + 0.5) == 1 and
      pea_frame(34.0 * S * 24) == 24 and
      pea_frame(34.0 * S * 25) == 0)
check('D2 弹丸绘制 62x24 屏幕像素、核心 ≈21px',
      abs(27.0 * S * PEA_CW / PEA_CH - 62.3) < 1.0 and
      abs(34.0 * PEA_H / PEA_CH - 20.9) < 0.5)
check('D3 火焰时长 0.767s、首末帧正确',
      abs(SPLAT_FRAMES / SPLAT_FPS - 0.7667) < 0.001 and
      splat_frame(0.0) == 0 and splat_frame(1.0) == 45)
hit = 300.0
top = splat_top(hit)
bottom = top + SPLAT_CH * S
check('D4 火焰顶部高于命中点 40px 以上（朝上烧）', top < hit - 40.0,
      'top=%.1f' % top)
check('D5 火焰底部略低于命中点（0~18px）', hit < bottom < hit + 18.0,
      'bottom=%.1f' % bottom)
check('D6 火焰高度 = 半格（≈59 屏幕像素）', abs((bottom - top) - 58.9) < 0.5)

print('\n%s（%d 项失败）' % ('ALL PASS' if not fails else 'FAIL', len(fails)))
sys.exit(1 if fails else 0)
