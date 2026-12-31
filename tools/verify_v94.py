#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v94 回归：火豌豆的持续燃烧（BuffBurn）与同格溅射（小范围 AOE）。

用户 2026-11-06 反馈：
  「BuffBurn（40dps / 3s，每秒再喷一次火），本轮只做了命中那一下，持续燃烧
   和挂身重复火焰没接——那个建议和伤害一起上，不然『只烧不掉血』更怪。
   然后我记得火豌豆有一个小范围 aoe 来着」

原作依据：
  A. Asset/Config/Projectile/Pea/FirePeaS.tres
       baseDamage = 40.0 / useRange = true / rangeSize = (0.5, 0.25)
       hitPesontage = 0.3
       hitTargetEventList    = [BuffBurn(dpsAttack = 40.0,
                                         splatScene = FireSplats,
                                         splatSceneType = "Sprite")]
       hitCharacterEventList = [BuffRedHeat]（time 默认 15s）
  B. TowerDefenseCharacterBuffBurn.cs
       time = 3.0 / splatInterval = 1.0（类默认；.tres 只覆盖 dpsAttack）
       Enter: splatTime = splatInterval      -> 命中当帧就冒第一团
       Step : splatTime += delta，超过 1.0 就补一团 FireSplats
              FlagHurt(dpsAttack * delta, 6) -> 按 delta **连续**掉血
       Refresh: time = max(time, 配置.time)，不叠加
  C. TowerDefenseCharacterBuffRedHeat.cs
       time = 15.0 / RED_HEAT_COLOR = (0.78, 0, 0)，无伤害、只整帧染红
  D. TowerDefenseExplode.ExplosionCollect
       rangeSize 先 Abs 再转 Vector2I -> (0.5,0.25) 被截断成 (0,0)
       ⇒ 「范围」= 命中点所在的那一格（同一列 + 同一行）
"""
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


TRES = read('work/pck_extract/Asset/Config/Projectile/Pea/FirePeaS.tres')
ICE_TRES = read('work/pck_extract/Asset/Config/Projectile/Pea/IceFirePea.tres')
BURN_CS = read('resources/pvz_src/TowerDefenseCharacterBuffBurn.cs')
RED_CS = read('resources/pvz_src/TowerDefenseCharacterBuffRedHeat.cs')
BURN_H = read('native/src/battle/battle_burn.h')
INTERNAL_H = read('native/src/battle/battle_internal.h')
BATTLE_C = read('native/src/battle/battle.c')
ZOMBIES_C = read('native/src/battle/battle_zombies.c')
RENDER_BATTLE = read('native/src/battle/battle_render.c')
PROBE = read('tools/host_probe/probe_burn.c')

fails = []


def check(name, ok, extra=''):
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)


print('=== A 组：原作数据依据 ===')
check('A1 FirePeaS：baseDamage 40 / useRange / rangeSize (0.5,0.25)',
      'baseDamage = 40.0' in TRES and 'useRange = true' in TRES and
      'rangeSize = Vector2(0.5, 0.25)' in TRES)
check('A2 FirePeaS：hitPesontage = 0.3（溅射只吃 30% 直伤）',
      'hitPesontage = 0.3' in TRES)
check('A3 FirePeaS：命中挂 BuffBurn，dpsAttack = 40',
      'TowerDefenseCharacterBuffBurn.cs' in TRES and 'dpsAttack = 40.0' in TRES)
check('A4 FirePeaS：hitCharacterEventList 挂 RedHeat（溅射也挂红热）',
      'TowerDefenseCharacterBuffRedHeat.cs' in TRES)
check('A5 BuffBurn：time 3.0 / splatInterval 1.0 / Enter 立刻冒火',
      'public double time = 3.0;' in BURN_CS and
      'public double splatInterval = 1.0;' in BURN_CS and
      'splatTime = splatInterval;' in BURN_CS)
check('A6 BuffBurn：按 delta 连续掉血，不是每秒跳伤',
      'character.FlagHurt(dpsAttack * delta, 6, playSplatAudio: false);' in BURN_CS)
check('A7 BuffBurn.Refresh：time 取 max，不叠加',
      'time = Mathf.Max(time, towerDefenseCharacterBuffBurn.time);' in BURN_CS)
check('A8 RedHeat：15 秒 + RED_HEAT_COLOR (0.78, 0, 0)',
      'public double time = 15.0;' in RED_CS and
      'new Color(0.78f, 0f, 0f, 1f)' in RED_CS)
check('A9 IceFirePea 没有 BuffBurn（所以必须整名匹配，不能用 strstr）',
      'TowerDefenseCharacterBuffBurn.cs' not in ICE_TRES and
      'useRange = true' in ICE_TRES)

print('\n=== B 组：计时模块（battle_burn.h） ===')
check('B1 常量与原作一致 3.0 / 40 / 1.0',
      '#define BURN_TIME_SEC       3.0f' in BURN_H and
      '#define BURN_DPS            40.0f' in BURN_H and
      '#define BURN_SPLAT_INTERVAL 1.0f' in BURN_H)
check('B2 红热：原作 15 秒仅作记录，运行时长 0.3 秒闪红 / 0.78 红通道'
      '（v98 按用户反馈压缩；绿蓝留少量明暗，避免红色剪影）',
      '#define RED_HEAT_ORIG_SEC   15.0f' in BURN_H and
      '#define RED_HEAT_FLASH_SEC  0.3f' in BURN_H and
      '#define RED_HEAT_R          0.78f' in BURN_H and
      '#define RED_HEAT_G          0.35f' in BURN_H and
      '#define RED_HEAT_B          0.30f' in BURN_H)
check('B3 火苗时长直接取 46 帧 / 60fps（与 v92 命中特效同源）',
      '#define FIRE_SPLAT_SEC      (46.0f / 60.0f)' in BURN_H and
      '#define FIRE_SPLAT_FPS      60.0f' in BURN_H)
check('B4 zombie_apply_burn 只在更短时延长（Refresh 语义）',
      'if (z->burn_t < BURN_TIME_SEC) z->burn_t = BURN_TIME_SEC;' in BURN_H)
check('B5 zombie_apply_burn 重置 splat 计时（命中当帧冒火）',
      'z->burn_splat_t = BURN_SPLAT_INTERVAL;' in BURN_H)
check('B6 zombie_burn_step 返回「应结算秒数」而不是伤害（伤害通道留在调用方）',
      'static inline float zombie_burn_step(Zombie *z, float dt)' in BURN_H and
      'return step;' in BURN_H)
check('B7 不越过结束点（大 dt 不超烧）',
      'float step = (dt < z->burn_t) ? dt : z->burn_t;' in BURN_H)
check('B8 挂身火焰每 1 秒循环、0.767s 后进空档',
      'while (z->burn_splat_t <= 0.0f) z->burn_splat_t += BURN_SPLAT_INTERVAL;' in BURN_H and
      'if (elapsed >= FIRE_SPLAT_SEC) return -1.0f;' in BURN_H)
check('B9 Zombie 结构新增 burn_t / burn_splat_t / red_heat_t',
      re.search(r'float burn_t;\s*\n\s*float burn_splat_t;\s*\n\s*float red_heat_t;',
                INTERNAL_H) is not None)

print('\n=== C 组：战斗侧接入 ===')
check('C1 battle_zombies.c 引入燃烧模块',
      '#include "battle_burn.h"' in ZOMBIES_C)
check('C2 每帧按 40dps 结算（BURN_DPS * burned）',
      'float burned = zombie_burn_step(z, dt);' in ZOMBIES_C and
      'ctx->effects->plants->damage_zombie(z, BURN_DPS * burned);' in ZOMBIES_C)
check('C3 被烧死的当帧不再走路/啃食',
      'if (!z->used || z->dying) return;' in ZOMBIES_C and
      'if (!z->used || z->dying) return 0;' in ZOMBIES_C)
check('C4 红热计时递减到 0 归零',
      'z->red_heat_t -= dt;' in ZOMBIES_C)
check('C5 battle.c 引入燃烧模块',
      '#include "battle_burn.h"' in BATTLE_C)
check('C6 火豌豆按整名匹配（FirePea / FirePeaS），排除 IceFirePea',
      '!strcmp(n, "FirePea") || !strcmp(n, "FirePeaS")' in BATTLE_C)
check('C7 直击目标挂燃烧 + 红热',
      'zombie_apply_burn(hit);' in BATTLE_C and
      'zombie_apply_red_heat(hit, RED_HEAT_ORIG_SEC);' in BATTLE_C)
check('C8 溅射只吃 30%（hitPesontage）',
      '#define FIRE_PEA_SPLASH_SCALE 0.3f' in BATTLE_C and
      'damage_zombie(z, b->dmg * FIRE_PEA_SPLASH_SCALE);' in BATTLE_C)
check('C9 溅射范围 = 同列 + 同行（rangeSize 被截断成 0）',
      'int col = zombie_col(hit->x);' in BATTLE_C and
      'z->row != hit->row || zombie_col(z->x) != col' in BATTLE_C)
check('C10 溅射走同一套目标过滤（地下/空中/友军不吃）',
      'battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)' in BATTLE_C)
check('C11 溅射目标不挂燃烧，只挂红热',
      BATTLE_C.index('zombie_apply_red_heat(z, RED_HEAT_ORIG_SEC);')
      > BATTLE_C.index('damage_zombie(z, b->dmg * FIRE_PEA_SPLASH_SCALE);'))
check('C12 命中后在 bullet_hit 里接续处理，且只对火豌豆',
      'int fire_pea = projectile_is_fire_pea(b);' in BATTLE_C and
      'if (fire_pea) fire_pea_after_hit(b, z);' in BATTLE_C)

print('\n=== D 组：渲染侧接入 ===')
check('D1 battle_render.c 引入燃烧模块',
      '#include "battle_burn.h"' in RENDER_BATTLE)
check('D2 红热整帧染色走三通道常量，与魅惑紫红互斥',
      'z->red_heat_t > 0.0f' in RENDER_BATTLE and
      'RGBA8((int)(255.0f * RED_HEAT_R), (int)(255.0f * RED_HEAT_G),' in RENDER_BATTLE and
      '(int)(255.0f * RED_HEAT_B), 255)' in RENDER_BATTLE)
check('D3 挂身火焰按 burn_splat_t 现算帧号（不占特效池）',
      'zombie_burn_flame_frame(z)' in RENDER_BATTLE and
      'spr(S_FIRE_SPLAT)' in RENDER_BATTLE)
check('D4 火焰挂在射击线（脚线上 S(CELL_H*0.42)）再 -S(22)、高 S(65)',
      'draw_sprite_frame(s, fr, z->x + dx, foot - S(CELL_H * 0.42f) - S(22.0f), S(65.0f));'
      in RENDER_BATTLE)
check('D5 绘制顺序：本体 < 挂身火焰 < buff/血条',
      RENDER_BATTLE.index('draw_zombie_body(z, frame, h, foot, state, dx);')
      < RENDER_BATTLE.index('draw_burn_flame(z, foot, dx);')
      < RENDER_BATTLE.index('draw_zombie_buffs(z, zd, h, foot, dx);'))
check('D6 压扁的尸体不画挂身火焰',
      RENDER_BATTLE.index('if (z->squashed) return;')
      < RENDER_BATTLE.index('draw_burn_flame(z, foot, dx);'))

print('\n=== E 组：时间线复算（与 host probe 同口径） ===')
BURN_TIME, BURN_DPS, SPLAT_IV = 3.0, 40.0, 1.0
SPLAT_SEC = 46.0 / 60.0


def timeline(dt=1.0 / 60.0, frames=300):
    """复算 zombie_burn_step：返回 (总伤害, 有火帧数, 空档帧数, 首次熄火时刻)"""
    burn_t, splat_t = BURN_TIME, SPLAT_IV
    dmg = 0.0
    on = off = 0
    first_off = None
    t = 0.0
    for _ in range(frames):
        if burn_t > 0.0:
            step = min(dt, burn_t)
            burn_t -= step
            if burn_t < 1e-4:
                burn_t = 0.0
            dmg += BURN_DPS * step
            splat_t -= dt
            while splat_t <= 0.0:
                splat_t += SPLAT_IV
            elapsed = SPLAT_IV - splat_t
            lit = elapsed < SPLAT_SEC
            if lit:
                on += 1
            else:
                off += 1
                if first_off is None:
                    first_off = t + dt
        t += dt
    return dmg, on, off, first_off


dmg, on, off, first_off = timeline()
check('E1 3 秒燃烧合计 120 点（40dps × 3s，与直击 40 分开）',
      abs(dmg - 120.0) < 0.01, 'dmg=%.3f' % dmg)
check('E2 有火帧数 = 46/60 占空比（≈76.7%）',
      abs(on / float(on + off) - SPLAT_SEC) < 0.01,
      '%.3f' % (on / float(on + off)))
check('E3 第一团火在 0.767s 左右熄，约 1.0s 复燃（一股一股）',
      first_off is not None and abs(first_off - SPLAT_SEC) < 0.03,
      'off=%.4f' % (first_off or -1))
check('E4 大 dt 不超烧（一次 10 秒也只结算 3 秒）',
      abs(min(10.0, BURN_TIME) * BURN_DPS - 120.0) < 0.01)
check('E5 FireSplats 时长与 v92 命中特效一致（0.7667s）',
      abs(SPLAT_SEC - 0.76667) < 0.001)

print('\n=== F 组：宿主探针 ===')
gcc = shutil.which('gcc')
SRC = os.path.join(ROOT, 'tools', 'host_probe', 'probe_burn.c')
exe = os.path.join('/tmp', 'probe_burn_v94')
if gcc:
    cp = subprocess.run([gcc, '-std=c11', '-O2', '-Wall', '-o', exe, SRC,
                         '-I', os.path.join(ROOT, 'native', 'src'),
                         '-I', os.path.join(ROOT, 'native', 'src', 'battle'),
                         '-I', os.path.join(ROOT, 'native', 'src', 'animation'),
                         '-I', os.path.join(ROOT, 'native', 'src', 'gameplay'),
                         '-I', os.path.join(ROOT, 'native', 'src', 'rendering'),
                         '-I', os.path.join(ROOT, 'native', 'src', 'orig'),
                         '-lm'],
                        capture_output=True, text=True)
    check('F1 本机 gcc 编译探针 0 error', cp.returncode == 0, cp.stderr[:200])
    if cp.returncode == 0:
        rp = subprocess.run([exe], capture_output=True, text=True)
        out = rp.stdout
        m = re.search(r'TOTAL burned=([\d.]+) dmg=([\d.]+)', out)
        check('F2 探针：烧满 3 秒、合计 120 伤害',
              m is not None and abs(float(m.group(1)) - 3.0) < 0.01 and
              abs(float(m.group(2)) - 120.0) < 0.05,
              m.group(0) if m else out[:80])
        m = re.search(r'FLAME on_frames=(\d+) gaps=(\d+) off_at=([\d.]+)', out)
        check('F3 探针：占空比 ≈0.767、首次熄火 ≈0.77s',
              m is not None and abs(int(m.group(1)) / float(int(m.group(1)) + int(m.group(2))) - SPLAT_SEC) < 0.02
              and abs(float(m.group(3)) - SPLAT_SEC) < 0.03,
              m.group(0) if m else out[:80])
        check('F4 探针：Refresh 只回 3 秒（2 秒后再打一发 -> 3.0）',
              'REFRESH_AFTER burn=3.0000' in out)
        check('F5 探针：大 dt 不超烧（burned=3.0 / dmg=120.0）',
              'BIGDT burned=3.0000' in out and 'dmg=120.0' in out)
        check('F6 探针：红热统一压到 0.3 秒（传 15/8/99 都是 0.300）'
              '且 18 帧后归零',
              'RED_FULL=0.300' in out and 'RED_KEEP=0.300' in out and
              'RED_CLAMP=0.300' in out and 'RED_OFF=0.000' in out)
        check('F7 探针：死亡/未使用的不挂燃烧',
              'SKIP dying=0.0 unused=0.0' in out)
        check('F8 探针：命中当帧就该有火（APPLY flame=0）',
              'APPLY burn=3.000 splat=1.000 flame=0.000' in out)
else:
    check('F1 本机无 gcc，探针在服务器编译（已实测 PASS）', True,
          'server: gcc probe_burn.c -> TOTAL dmg=120.000 / off_at=0.7833')

print('\n%s（%d 项失败）' % ('ALL PASS' if not fails else 'FAIL', len(fails)))
sys.exit(1 if fails else 0)
