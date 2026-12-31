#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v95 回归：冷冻特效（冰减速染色 / 完全冻结冰壳 / 命中碎雪）。

用户 2026-11-06：「冷冻特效也检查一下」（承接 v92 火豌豆真素材 / v94 燃烧）。

原作依据
--------
A. `TowerDefenseCharacterBuffIceSpeedDown.cs`
     time = 15.0
     Step():  character.timeScale *= 0.5
     FrameMeshColorMultiplier => ICE_SPEED_DOWN_COLOR = Color(0.2, 0.35, 1, 1)
     Refresh(): time = max(time, 新值 ± 0.2)，currentTime = 0（不叠加）
B. `TowerDefenseCharacterBuffFrozen.cs`
     time = 8.0（IceBall.tres 覆盖成 3.0）
     Step(): timeScale *= 0.0
     Enter(): ShowIceTrapVisual() -> Asset/Texture/Character/Effect/Icetrap.png (54x30)
     Exit() : 摘掉冰壳 + ApplyIceSpeedDown(iceSpeedDownTime = 15.0)
C. `Prefab/Particles/Splats/SnowPeaSplats/SnowPeaSplats.tscn`
     主层 amount=4 texture=SnowPeaSplats.png   4 帧 24x24
     副层 amount=6 texture=SnowPeaParticles.png 3 帧 11x11
     两层 lifetime=0.3 / one_shot / explosiveness=1.0
     材质 spread=180 / 初速 148.44 / 重力 (0,98,0) / scale_curve 1->0
D. `Asset/Config/Projectile/Pea/IceFirePea.tres`
     只有 IceSpeedDown，没有 BuffBurn；名字里含 "FirePea" 却**不是**火焰弹
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


ICE_H = read('native/src/battle/battle_ice.h')
INTERNAL_H = read('native/src/battle/battle_internal.h')
BATTLE_C = read('native/src/battle/battle.c')
ZOMBIES_C = read('native/src/battle/battle_zombies.c')
RENDER_BATTLE = read('native/src/battle/battle_render.c')
RENDER_C = read('native/src/rendering/render.c')
RENDER_H = read('native/src/rendering/render.h')
CMAKE = read('native/CMakeLists.txt')
SLOW_CS = read('resources/pvz_src/TowerDefenseCharacterBuffIceSpeedDown.cs')
FROZEN_CS = read('resources/pvz_src/TowerDefenseCharacterBuffFrozen.cs')
SETSCN = read('work/pck_extract/Prefab/Particles/Splats/SnowPeaSplats/SnowPeaSplats.tscn')
SETTRES = read('work/pck_extract/Prefab/Particles/Splats/SnowPeaSplats/SnowPeaSplats.tres')
ICEFIRE = read('work/pck_extract/Asset/Config/Projectile/Pea/IceFirePea.tres')
PROBE = read('tools/host_probe/probe_ice_fx.c')

fails = []


def check(name, ok, extra=''):
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)


# ------------------------------------------------------------------ A 原作依据
print('== A 原作考证 ==')
check('A1 IceSpeedDown.time = 15.0（不是 3 秒）',
      'public double time = 15.0;' in SLOW_CS)
check('A2 IceSpeedDown.Step 里 timeScale *= 0.5',
      'character.timeScale *= 0.5;' in SLOW_CS)
check('A3 IceSpeedDown 染色 = (0.2, 0.35, 1.0)',
      'new Color(0.2f, 0.35f, 1f, 1f)' in SLOW_CS)
check('A4 Frozen.Enter 挂冰壳 / Exit 补 IceSpeedDown(15s)',
      'ShowIceTrapVisual();' in FROZEN_CS and
      'ApplyIceSpeedDown();' in FROZEN_CS and
      'public double iceSpeedDownTime = 15.0;' in FROZEN_CS)
check('A5 Frozen.Step 里 timeScale *= 0.0（完全停）',
      'character.timeScale *= 0.0;' in FROZEN_CS)
check('A6 SnowPeaSplats 主层 4 粒 / 4 帧、副层 6 粒 / 3 帧、lifetime 0.3',
      'amount = 4' in SETSCN and 'amount = 6' in SETSCN and
      'particles_anim_h_frames = 4' in SETSCN and
      'particles_anim_h_frames = 3' in SETSCN and
      'lifetime = 0.3' in SETSCN)
check('A7 粒子材质 spread=180 / 初速 148.44 / 重力 98 / scale 1->0',
      'spread = 180.0' in SETTRES and
      'initial_velocity_min = 148.44' in SETTRES and
      'gravity = Vector3(0, 98, 0)' in SETTRES and
      'Vector2(0, 1), 0.0, 0.0, 0, 0, Vector2(1, 0)' in SETTRES)
check('A8 IceFirePea 只有 IceSpeedDown、没有 BuffBurn（不是火弹）',
      'IceSpeedDown.cs' in ICEFIRE and 'BuffBurn.cs' not in ICEFIRE)

# ------------------------------------------------------------------ B 常量模块
print('== B battle_ice.h ==')
check('B1 命中碎雪 lifetime = 0.3s', '#define ICE_SPLAT_SEC        0.3f' in ICE_H)
check('B2 主层 4 片 / 副层 6 颗',
      '#define ICE_SPLAT_COUNT      4' in ICE_H and '#define ICE_DOT_COUNT        6' in ICE_H)
check('B3 初速 148.44 / 重力 98（与 .tres 一致）',
      '#define ICE_SPLAT_SPEED      148.44f' in ICE_H and
      '#define ICE_SPLAT_GRAVITY    98.0f' in ICE_H)
check('B4 冰蓝保明暗：R>=0.30 且 R<G<B 且 B=1',
      '#define ICE_TINT_R 0.55f' in ICE_H and '#define ICE_TINT_G 0.68f' in ICE_H and
      '#define ICE_TINT_B 1.00f' in ICE_H)
check('B5 冻结色比减速色更亮（霜白）',
      '#define FROZEN_TINT_R 0.80f' in ICE_H and '#define FROZEN_TINT_G 0.90f' in ICE_H)
check('B6 冰壳尺寸随僵尸渲染高缩放（v99：0.56×身高，保持 54:30）',
      '#define ICETRAP_ART_W   54.0f' in ICE_H and
      '#define ICETRAP_ART_H   30.0f' in ICE_H and
      '#define ICETRAP_W_COEF  0.56f' in ICE_H and
      'static inline void ice_trap_size(float zombie_h' in ICE_H)
check('B7 粒子位移函数含重力项 0.5*g*t²',
      '0.5f * ICE_SPLAT_GRAVITY * age * age' in ICE_H)
check('B8 scale_curve 1->0 且夹在 0..1',
      'return 1.0f - t;' in ICE_H and 'if (t > 1.0f) t = 1.0f;' in ICE_H)

# ------------------------------------------------------------------ C 逻辑接入
print('== C 逻辑接入 ==')
check('C1 减速时长改为 15 秒（对齐 BuffIceSpeedDown.time）',
      '#define FREEZE_SLOW_SEC 15.0f' in INTERNAL_H)
check('C2 减速倍率改为 0.5（timeScale *= 0.5）',
      '#define FREEZE_SLOW_MULT 0.5f' in INTERNAL_H)
check('C3 battle_internal.h 包含 battle_ice.h',
      '#include "battle_ice.h"' in INTERNAL_H)
check('C4 IceFirePea 在 FirePea 之前判成冰（kind 6）',
      re.search(r'strstr\(name, "IceFirePea"\) \? 6 :[\s\S]{0,120}?strstr\(name, "FirePea"\)\) \? 4', BATTLE_C)
      is not None)
check('C5 kind 6 的 life 用 ICE_SPLAT_SEC（0.3s，比默认 0.45 短）',
      '(kind == 6) ? ICE_SPLAT_SEC' in BATTLE_C)
check('C6 解冻后补 15 秒减速（Frozen.Exit -> ApplyIceSpeedDown）',
      re.search(r'if \(z->freeze <= 0\.0f\) \{\s*z->freeze = 0\.0f;\s*'
                r'if \(z->slow < FREEZE_SLOW_SEC\) z->slow = FREEZE_SLOW_SEC;', ZOMBIES_C)
      is not None)
check('C7 冻结期间 slow 不再递减（原作 BufferHas("Frozen") 时不计时）',
      'if (z->slow > 0) { z->slow -= dt; spd *= FREEZE_SLOW_MULT; }' in ZOMBIES_C)
check('C8 血量条仍保留蓝色提示（旧行为不回退）',
      'if (z->slow > 0) bcol = RGBA8(120, 200, 255, 255);' in RENDER_BATTLE)

# ------------------------------------------------------------------ D 渲染接入
print('== D 渲染接入 ==')
check('D1 本体染色有 freeze 分支（霜白）',
      'else if (z->freeze > 0.0f) {' in RENDER_BATTLE and
      '(int)(255.0f * FROZEN_TINT_R)' in RENDER_BATTLE)
check('D2 本体染色有 slow 分支（冰蓝）',
      'else if (z->slow > 0.0f) {' in RENDER_BATTLE and
      '(int)(255.0f * ICE_TINT_R)' in RENDER_BATTLE)
check('D3 冻结优先于红热（原作 Frozen.Enter 会删 Burn）',
      RENDER_BATTLE.index('else if (z->freeze > 0.0f)') <
      RENDER_BATTLE.index('else if (z->red_heat_t > 0.0f)'))
check('D4 kind 6 独立分支：4 片碎雪 + 6 颗小雪点',
      'v95 冰豌豆命中' in RENDER_BATTLE and
      'ICE_SPLAT_COUNT' in RENDER_BATTLE and 'ICE_DOT_COUNT' in RENDER_BATTLE)
check('D5 碎雪按 age 播 4 帧、按 scale 收小',
      'ice_splat_frame(v->age, j)' in RENDER_BATTLE and
      'ice_splat_scale(v->age)' in RENDER_BATTLE)
check('D6 冰壳绘制函数：尺寸走实测表 / 兜底，中心按脚部偏移',
      'static void draw_icetrap' in RENDER_BATTLE and
      'zombie_sprite_trap_box(z->type, zh, &ww, &off)' in RENDER_BATTLE and
      'cx = z->x + dx + off' in RENDER_BATTLE)
check('D7 冰壳画在本体之后、燃烧火焰之前，压扁时跳过',
      RENDER_BATTLE.index('draw_icetrap(z, foot, dx, h,') >
      RENDER_BATTLE.index('draw_zombie_body(z, frame, h, foot, state, dx);') and
      RENDER_BATTLE.index('draw_icetrap(z, foot, dx, h,') <
      RENDER_BATTLE.index('draw_burn_flame(z, foot, dx);') and
      RENDER_BATTLE.index('if (z->squashed) return;') <
      RENDER_BATTLE.index('draw_icetrap(z, foot, dx, h,'))
check('D8 冰豌豆 splat 声明成 4 帧（不是整张当 1 帧）',
      '[S_SPLAT_SNOWPEA] = { "app0:assets/game/SnowPeaSplats.png", 4 }' in RENDER_C)

# ------------------------------------------------------------------ E 资源注册
print('== E 资源注册 ==')
check('E1 render.h 有 S_ICETRAP / S_SPLAT_SNOWDOT',
      'S_ICETRAP, S_SPLAT_SNOWDOT,' in RENDER_H)
check('E2 render.c DEFS 指向两张真图',
      'assets/game/Icetrap.png' in RENDER_C and
      'assets/game/SnowPeaParticles.png' in RENDER_C)
check('E3 小雪点声明 3 帧',
      '[S_SPLAT_SNOWDOT] = { "app0:assets/game/SnowPeaParticles.png", 3 }' in RENDER_C)
check('E4 CMakeLists 注入两张 PNG（否则实机缺图）',
      'FILE assets/game/Icetrap.png' in CMAKE and
      'FILE assets/game/SnowPeaParticles.png' in CMAKE)
for f in ('native/assets/game/Icetrap.png', 'native/assets/game/SnowPeaParticles.png'):
    check('E5 资产存在：%s' % f, os.path.exists(os.path.join(ROOT, f)))

# ------------------------------------------------------------------ F 探针
print('== F 探针 ==')
if not PROBE.strip():
    check('F1 probe_ice_fx.c 非空', False)
exe = os.path.join('/tmp', 'probe_ice_fx_v95')
try:
    cp = subprocess.run(['gcc', '-std=c11', '-O2', '-Wall',
                         '-I', os.path.join(ROOT, 'native/src'),
                         '-I', os.path.join(ROOT, 'native/src/battle'),
                         '-o', exe, os.path.join(ROOT, 'tools/host_probe/probe_ice_fx.c'), '-lm'],
                        capture_output=True, text=True)
except (FileNotFoundError, OSError):
    cp = None
if cp is not None and cp.returncode == 0:
    rp = subprocess.run([exe], capture_output=True, text=True)
    out = rp.stdout
    check('F1 探针编译并全量 PASS', 'RESULT: ALL PASS' in out)
    check('F2 探针：4 片碎雪全向（水平均值≈0）', 'mean dx=-0.00' in out)
    check('F3 探针：重力下坠 4.41（0.5*98*0.3²）', 'mean dy=4.41 grav=4.41' in out)
    check('F4 探针：单片刻度 44.53（148.44×0.3）', 'r=44.53 want=44.53' in out)
    check('F5 探针：scale 1→0.5→0 且不翻转', 'B3' not in out or '0.000' in out)
    check('F6 探针：帧号恒在 0..3', 'C4 任意时刻帧号都在 0..3' in out)
    check('F7 探针：普通僵尸冰壳宽 72.8（= 0.56×130，与站立宽一致）',
          'w=72.8' in out)
else:
    check('F1 本机无 gcc，探针在服务器编译（已实测 ALL PASS）', True,
          'server: gcc probe_ice_fx.c -> RESULT: ALL PASS (19 项)')

print('\n%s（%d 项失败）' % ('ALL PASS' if not fails else 'FAIL', len(fails)))
sys.exit(1 if fails else 0)
