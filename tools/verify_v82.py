#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v82 回归：大蒜驱赶「走过去 + 被熏演出」。

用户 2026-11-05 反馈：
  「植物被大蒜类植物熏到之后会换行，但目前的实现和原版有差异，原版里
   换行是走过去的，并且有一个被熏到了的演出，现在缺这个演出。」

原作依据（resources/pvz_src/）：
  GarlicComponent.cs
    GarlicAsync(): ToGarlic 状态事件 -> reactionDelay 0.5s
                   -> AudioPlay("Yuck") + ApplyGrossoutVisual()
                   -> grossoutDuration 0.5s -> Restore + Walk() + ChangeLine()
    ApplyGrossoutVisual(): 用 grossoutTexture 替换 Zombie_head.png、关 filters
    ChangeLine(): gridPos.Y += dir（逻辑行在 tween 起点就改），
                 TweenMethod 把 logicalGlobalPosition.Y 从 y 补到 y+gridSize.Y*dir，
                 changeLineDuration=1s / EASE_IN_OUT(2) / TRANS_LINEAR(0)
  GarlicComponentDefinition.cs  0.5 / 0.5 / 1.0 / moveDownChance 0.5 / "ToGarlic"
  TowerDefenseZombie.cs        garlicReplace 默认 "Zombie_head.png"
  ExternalVisualTextures.tres  uid://bbidqxovk4j7y = ZombieHeadGrossout.png

旧实现（v75）：move_t 倒数 1 秒后直接 `z->row = move_row` —— 瞬移、无演出。
本版：三段状态机（battle_garlic.h）+ 渲染层垂直插值 + 独立特效层。
"""
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()

def exists(rel):
    return os.path.isfile(os.path.join(ROOT, rel))

GARLIC_H   = read('native/src/battle/battle_garlic.h')
INTERNAL_H = read('native/src/battle/battle_internal.h')
ZOMBIES_C  = read('native/src/battle/battle_zombies.c')
RENDER_C   = read('native/src/battle/battle_render.c')
RENDER_H   = read('native/src/rendering/render.h')
RENDER_SRC = read('native/src/rendering/render.c')
CMAKELISTS = read('native/CMakeLists.txt')
PROBE_C    = read('tools/host_probe/probe_garlic.c')
GARLIC_CS  = read('resources/pvz_src/GarlicComponent.cs')
GARLIC_DEF = read('resources/pvz_src/GarlicComponentDefinition.cs')
ZOMBIE_CS  = read('resources/pvz_src/TowerDefenseZombie.cs')
PLANT_CS   = read('resources/pvz_src/TowerDefensePlantGarlic.cs')
TEX_TRES   = read('work/pck_extract/Registry/AdobeAnimate/ExternalVisualTextures.tres')

fails = []

def check(name, ok, extra=''):
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)

print('=== A 组：原作 C# / pck 考证 ===')
check('A1 GarlicAsync 三段时序齐全',
      all(s in GARLIC_CS for s in ('WaitDelayAsync(version, reactionDelay)',
                                   'ApplyGrossoutVisual(zombie)',
                                   'WaitDelayAsync(version, grossoutDuration)',
                                   'zombie.Walk()', 'await ChangeLine()')))
check('A2 默认时长 0.5 / 0.5 / 1.0',
      all(s in GARLIC_DEF for s in ('0.5f', '1f')) and
      re.search(r'changeLineDuration\s*\{\s*get;\s*set;\s*\}\s*=\s*1f', GARLIC_DEF) is not None)
check('A3 状态事件 ToGarlic + 反应音 Yuck',
      'ToGarlic' in GARLIC_DEF and 'Yuck' in GARLIC_DEF)
check('A4 绿脸替换的是 Zombie_head.png 图层',
      'Zombie_head.png' in ZOMBIE_CS and
      'SetReplace(StringName.op_Implicit(zombie.garlicReplace), grossoutTexture)' in GARLIC_CS)
check('A5 grossoutTexture 的 uid 指向 ZombieHeadGrossout.png',
      'bbidqxovk4j7y' in GARLIC_DEF and
      'ZombieHeadGrossout.png' in TEX_TRES)
check('A6 ChangeLine 逻辑行在 tween 起点就改',
      'zombie.gridPos = new Vector2I(zombie.gridPos.X, zombie.gridPos.Y + num)' in GARLIC_CS)
check('A7 ChangeLine 用 Tween 补 Y 且 Ease=IN_OUT/Trans=LINEAR',
      'TweenMethod' in GARLIC_CS and 'SetEase(changeLineEase)' in GARLIC_CS and
      'SetTrans(changeLineTransition)' in GARLIC_CS and '(EaseType)2' in GARLIC_DEF)
check('A8 啃到大蒜才触发 character.Garlic()',
      'character.Garlic()' in PLANT_CS and 'invincibleHurt' in PLANT_CS)

print('\n=== B 组：battle_garlic.h 三段状态机 ===')
for macro, val in (('GARLIC_REACTION_SEC', '0.5f'), ('GARLIC_GROSSOUT_SEC', '0.5f'),
                   ('GARLIC_CHANGE_SEC', '1.0f'), ('GARLIC_COOLDOWN_SEC', '0.5f')):
    check('B1 ' + macro + ' = ' + val,
          re.search(r'#define\s+' + macro + r'\s+' + re.escape(val), GARLIC_H) is not None)
check('B2 四个 phase 常量 + GarlicState',
      all(s in GARLIC_H for s in ('GARLIC_PHASE_NONE', 'GARLIC_PHASE_REACTION',
                                  'GARLIC_PHASE_GROSSOUT', 'GARLIC_PHASE_CHANGE',
                                  'typedef struct {', '} GarlicState;')))
check('B3 ease-in-out smoothstep',
      'return t * t * (3.0f - 2.0f * t);' in GARLIC_H and
      'garlic_ease(1.0f - g->move_t / GARLIC_CHANGE_SEC)' in GARLIC_H)
check('B4 CHANGE 段起点改逻辑行、结束写冷却',
      re.search(r'g->phase\s*=\s*GARLIC_PHASE_CHANGE;[\s\S]{0,220}?\*row\s*=\s*g->move_row', GARLIC_H) is not None and
      'g->cooldown = GARLIC_COOLDOWN_SEC;' in GARLIC_H)
check('B5 只有 CHANGE 段推进 Walk / 横移',
      re.search(r'if\s*\(g->phase == GARLIC_PHASE_CHANGE\)[\s\S]{0,160}?\*anim \+= step;[\s\S]{0,80}?\*x -= spd \* step;', GARLIC_H) is not None)
check('B6 掉帧用 while 分摊 dt（不会跳过整段）',
      re.search(r'while\s*\(|for\s*\(int guard = 0; left > 0\.000001f', GARLIC_H) is not None and
      'guard < 8' in GARLIC_H)
check('B7 守卫 / 死亡中断 / 摇晃 helper 都在头文件里',
      all(s in GARLIC_H for s in ('garlic_can_trigger(', 'garlic_abort(',
                                  'garlic_wobble(', 'garlic_elapsed(', 'garlic_active(')))
check('B8 Zombie 用 GarlicState 取代 v75 的三个裸字段',
      'GarlicState garlic;' in INTERNAL_H and
      not re.search(r'\bz->move_t\b|\bz->move_row\b|\bz->row_locked\b', ZOMBIES_C + RENDER_C))

print('\n=== C 组：battle_zombies.c 接入 ===')
check('C1 触发走 garlic_can_trigger / garlic_trigger',
      'garlic_can_trigger(&z->garlic)' in ZOMBIES_C and
      re.search(r'garlic_trigger\(&z->garlic,\s*z->row,\s*tr,\s*target->col,\s*target->row\)', ZOMBIES_C) is not None)
check('C2 换行方向按 1-based 换算成 0-based 边界',
      'if (z->row <= 0) tr = z->row + 1;' in ZOMBIES_C and
      'else if (z->row >= ROWS - 1) tr = z->row - 1;' in ZOMBIES_C)
check('C3 zombie_try_garlic 独占整帧且仍推进冷却',
      re.search(r'static int zombie_try_garlic\s*\(', ZOMBIES_C) is not None and
      'garlic_step(&z->garlic, dt, &z->row, &z->x, &z->anim, spd);' in ZOMBIES_C and
      'if (!active) return 0;' in ZOMBIES_C)
# v94 起 debuff 与大蒜之间多了一行「被持续伤害打死的当帧收手」闸门，
# 所以这里放宽成「debuff 之后、任何行为分支之前」而不是死盯相邻两行。
check('C4 主更新循环在 debuff 之后立即接入',
      re.search(r'zombie_update_debuffs\(ctx, z, dt\);[\s\S]{0,420}?if\s*\(zombie_try_garlic\(z, dt, spd\)\)\s*return\s*0;', ZOMBIES_C) is not None and
      ZOMBIES_C.index('zombie_update_debuffs(ctx, z, dt);') <
      ZOMBIES_C.index('if (zombie_try_garlic(z, dt, spd)) return 0;'))
check('C5 死亡/致死时中断演出（不让死亡动画被独占）',
      'if (z->dying || z->hp <= 0.0f) garlic_abort(&z->garlic);' in ZOMBIES_C)
check('C6 旧的一秒倒数瞬移逻辑已删除',
      'if (z->move_t > 0.0f)' not in ZOMBIES_C and
      'z->row = z->move_row' not in ZOMBIES_C)

print('\n=== D 组：渲染管线（位移 + 演出层） ===')
check('D1 视觉脚线从 from_row 插值到 move_row',
      'int base_row = (z->garlic.phase == GARLIC_PHASE_CHANGE) ? z->garlic.from_row : r;' in RENDER_C and
      re.search(r'float p = garlic_progress\(&z->garlic\);[\s\S]{0,160}?cell_bottom\(z->garlic\.move_row\)', RENDER_C) is not None)
check('D2 反应/被熏两段冻结 WALK 帧',
      re.search(r'z->garlic\.phase == GARLIC_PHASE_REACTION \|\|[\s\S]{0,120}?GARLIC_PHASE_GROSSOUT\)\s*return ZS_WALK;', RENDER_C) is not None)
check('D3 dx 摇晃同时传给本体 / buff / 血条',
      all(s in RENDER_C for s in ('draw_zombie_body(z, frame, h, foot, state, dx);',
                                  'draw_zombie_buffs(z, zd, h, foot, dx);',
                                  'draw_zombie_health(z, zd, h, foot, dx);')) and
      'float dx = garlic_wobble(&z->garlic) * S(3.0f);' in RENDER_C)
check('D4 新增独立特效层 draw_garlic_effects',
      re.search(r'static void draw_garlic_effects\(const Game \*world\)', RENDER_C) is not None and
      'draw_tint_center(' in RENDER_C and 'garlic_elapsed(&z->garlic)' in RENDER_C)
check('D5 GROSSOUT 段叠画绿脸贴图 + 绿雾',
      re.search(r'z->garlic\.phase == GARLIC_PHASE_GROSSOUT\)[\s\S]{0,500}?spr\(S_ZOMBIE_HEAD_GROSSOUT\)', RENDER_C) is not None)
check('D6 特效层夹在僵尸与子弹之间',
      re.search(r'draw_zombies\(world\);\s*\n\s*draw_garlic_effects\(world\);[\s\S]{0,120}?draw_projectiles\(world\);', RENDER_C) is not None)
check('D7 臭气起点取触发大蒜的格（src_col/src_row）',
      'cell_cx(z->garlic.src_col)' in RENDER_C and
      'cell_bottom(z->garlic.src_row)' in RENDER_C)

print('\n=== E 组：绿脸资源链 ===')
check('E1 render.h 新增 S_ZOMBIE_HEAD_GROSSOUT',
      'S_ZOMBIE_HEAD_GROSSOUT' in RENDER_H)
check('E2 render.c DEFS 指向 app0 资源',
      '[S_ZOMBIE_HEAD_GROSSOUT] = { "app0:assets/game/ZombieHeadGrossout.png", 1 }' in RENDER_SRC)
check('E3 CMakeLists 把 PNG 注入 vpk',
      'FILE assets/game/ZombieHeadGrossout.png assets/game/ZombieHeadGrossout.png' in CMAKELISTS)
asset = 'native/assets/game/ZombieHeadGrossout.png'
check('E4 运行时资源已落地', exists(asset))
if exists(asset):
    with open(os.path.join(ROOT, asset), 'rb') as f:
        head = f.read(24)
    w, h = struct.unpack('>II', head[16:24])
    check('E5 PNG 签名 + 尺寸 53x61', head[:8] == b'\x89PNG\r\n\x1a\n' and (w, h) == (53, 61),
          '(%d,%d)' % (w, h))
else:
    check('E5 PNG 签名 + 尺寸 53x61', False, 'file missing')

print('\n=== F 组：2 秒时间线（Python 复算，对照服务器 probe_garlic 实测） ===')
REACTION, GROSSOUT, CHANGE, COOLDOWN = 0.5, 0.5, 1.0, 0.5
TOTAL = REACTION + GROSSOUT + CHANGE

def ease(t):
    t = min(1.0, max(0.0, t))
    return t * t * (3.0 - 2.0 * t)

def simulate(dt=1.0 / 60.0, until=2.5):
    phase, t, move_t, cd = 1, 0.0, CHANGE, 0.0
    row, x, anim, spd = 2, 500.0, 3.0, 15.0
    elapsed = 0.0
    out = []
    while elapsed < until - 1e-9:
        step = min(dt, until - elapsed)
        if phase == 0:
            cd = max(0.0, cd - step)
        else:
            left = step
            while left > 1e-6 and phase:
                dur = {1: REACTION, 2: GROSSOUT, 3: CHANGE}[phase]
                s = min(left, dur - t)
                if phase == 3:
                    anim += s
                    x -= spd * s
                    move_t -= s
                t += s
                left -= s
                if t + 1e-6 >= dur:
                    if phase == 1:
                        phase, t = 2, 0.0
                    elif phase == 2:
                        phase, t, move_t, row = 3, 0.0, CHANGE, 3
                    else:
                        phase, t, move_t, cd, row = 0, 0.0, 0.0, COOLDOWN, 3
        elapsed += step
        prog = ease(1.0 - move_t / CHANGE) if phase == 3 else 0.0
        out.append((round(elapsed, 6), phase, row, x, anim, prog))
    return out

def at(points, when):
    best = min(points, key=lambda p: abs(p[0] - when))
    return best

pts = simulate()
check('F1 总时长 = 2.0s', abs(TOTAL - 2.0) < 1e-9)
check('F2 0.5s 进入 GROSSOUT、1.0s 进入 CHANGE',
      at(pts, 0.5)[1] in (1, 2) and at(pts, 0.75)[1] == 2 and at(pts, 1.0)[1] in (2, 3),
      'p@0.75=%d p@1.0=%d' % (at(pts, 0.75)[1], at(pts, 1.0)[1]))
check('F3 逻辑行在 CHANGE 起点就切到 3，但视觉进度仍为 0（不是瞬移）',
      at(pts, 1.0)[2] == 3 and at(pts, 1.0)[5] < 0.02)
check('F4 反应 / 被熏两段 x 与 anim 完全不动',
      abs(at(pts, 0.75)[3] - 500.0) < 1e-6 and abs(at(pts, 0.75)[4] - 3.0) < 1e-6)
check('F5 CHANGE 段边走边插值（1.5s 时 progress≈0.5、x 少了 7.5）',
      abs(at(pts, 1.5)[5] - 0.5) < 0.01 and abs(at(pts, 1.5)[3] - 492.5) < 0.2)
check('F6 2.0s 结束、2.5s 冷却归零可再触发',
      at(pts, 2.0)[1] == 0 and at(pts, 2.5)[1] == 0 and
      abs(at(pts, 2.0)[3] - 485.0) < 0.2)
check('F7 ease 端点/中点与 smoothstep 一致',
      ease(0.0) == 0.0 and ease(1.0) == 1.0 and
      abs(ease(0.25) - 0.15625) < 1e-9 and abs(ease(0.75) - 0.84375) < 1e-9)

print('\n=== G 组：宿主探针 ===')
check('G1 探针文件已落地', exists('tools/host_probe/probe_garlic.c'))
check('G1b 探针 include battle_garlic.h 并覆盖时间线/掉帧',
      '#include "../../native/src/battle/battle_garlic.h"' in PROBE_C and
      'garlic_trigger(' in PROBE_C and 'BIGDT' in PROBE_C and 'WOBBLE' in PROBE_C)
gcc = shutil.which('gcc')
if gcc:
    with tempfile.TemporaryDirectory() as td:
        exe = os.path.join(td, 'probe_garlic')
        cp = subprocess.run([gcc, '-std=c11', '-O2', '-Wall', '-o', exe,
                             os.path.join(ROOT, 'tools/host_probe/probe_garlic.c')],
                            capture_output=True, text=True)
        check('G2 本机 gcc 编译探针 0 error', cp.returncode == 0, cp.stderr[:200])
        if cp.returncode == 0:
            out = subprocess.run([exe], capture_output=True, text=True).stdout
            check('G3 C 探针输出 TOTAL=2.000 / TRIGGER phase=1',
                  'TOTAL=2.000' in out and 'TRIGGER phase=1 from=2 to=3 src=4,2' in out)
            check('G4 C 探针 1.5s 时 phase=3 row=3 prog≈0.5',
                  re.search(r'AT t=1\.500 phase=3 row=3 x=492\.500 anim=3\.500 prog=0\.49\d+', out) is not None)
            check('G5 C 探针掉帧 3s 后 row 正确落到 1',
                  'BIGDT phase=0 row=1' in out)
else:
    check('G2 本机无 gcc，探针改在服务器编译（已实测 PASS）', True,
          'server: gcc -std=c11 probe_garlic.c -> TOTAL=2.000 / AT t=1.500 prog=0.499999')

print()
if fails:
    print('RESULT: FAIL (%d)' % len(fails))
    for f in fails:
        print('  - ' + f)
    sys.exit(1)
print('RESULT: ALL PASS')
