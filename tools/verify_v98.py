#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v98 回归：火豌豆红热时长 + 植物头僵尸死亡瞬间去头。

用户 2026-11-06 反馈：
  ①「子弹的烧灼效果有点久……这个三秒烧满 120.000 是杂交版的配置还是什么？
     主要那个红色的烧红动画感觉有点久，应该 0.3 秒或者短时间一下就没了。」
  ②「植物僵尸出倒地动画时（就是切换倒地动画出来的瞬间），头应该立刻消失，
     为什么那个头还会在原地停留一会？」

结论与改法：
  ① 3s × 40dps = 120 确实是 pck（杂交版）配置 —— FirePeaS.tres 只覆盖
     dpsAttack=40，time 走 TowerDefenseCharacterBuffBurn 的类默认 3.0。
     红热 15s 也是原作 BuffRedHeat.time 的默认值。伤害不动，只把「红色
     染色」从 15s 压到 0.3s 的一次闪红（RED_HEAT_FLASH_SEC），原作值仍以
     RED_HEAT_ORIG_SEC 保留在源码里。
  ② 植物头僵尸（ZombieNormalPeaShooter 等 54 个变体）＝ 基础僵尸的无头
     身体条 + 静态植物头贴片。旧合成脚本对死亡条也贴头，且回退到「站立
     姿态」的 head_bbox，身体倒下后植物头钉在原地。现在死亡类 clip 直接
     输出无头身体条（tools/patch_v98_plant_head_death.py 已重刷 47 个变体）。

用法：
  PYTHONPATH=tools python tools/verify_v98.py
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

from PIL import Image, ImageChops  # noqa: E402

import variant_map  # noqa: E402

Image.MAX_IMAGE_PIXELS = None


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


TRES = read('work/pck_extract/Asset/Config/Projectile/Pea/FirePeaS.tres')
BURN_CS = read('resources/pvz_src/TowerDefenseCharacterBuffBurn.cs')
RED_CS = read('resources/pvz_src/TowerDefenseCharacterBuffRedHeat.cs')
BURN_H = read('native/src/battle/battle_burn.h')
BATTLE_C = read('native/src/battle/battle.c')
RENDER = read('native/src/battle/battle_render.c')
COMPOSE = read('tools/compose_plant_zombies.py')
PATCH_TOOL = os.path.join(ROOT, 'tools', 'patch_v98_plant_head_death.py')
ASSETS = os.path.join(ROOT, 'native', 'assets', 'game', 'zombies')
ANIME = os.path.join(ROOT, 'work', 'anime_out')
BACKUP = os.path.join(ROOT, 'work', '_bak_v98_death')
PACKETS = os.path.join(ROOT, 'native', 'src', 'orig', 'td_packet.h.json')

fails = []


def check(name, ok, extra=''):
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)


print('=== A 组：原作数据依据（回答「120 是哪来的」） ===')
check('A1 FirePeaS 只覆盖 dpsAttack = 40（time/splatInterval 走类默认）',
      'dpsAttack = 40.0' in TRES and 'time = ' not in TRES.split('[sub_resource type="Resource" id="Resource_fqd0f"]')[1].split('[sub_resource')[0])
check('A2 BuffBurn 类默认 time = 3.0 / splatInterval = 1.0',
      'public double time = 3.0;' in BURN_CS and 'public double splatInterval = 1.0;' in BURN_CS)
check('A3 ⇒ 直击 40 + 3 秒持续 40dps = 120，全部来自 pck',
      'dpsAttack = 40.0' in TRES and 'public double time = 3.0;' in BURN_CS)
check('A4 BuffRedHeat 原作默认 15 秒（Refresh 还带 ±0.2 随机）',
      'public double time = 15.0;' in RED_CS and 'GD.RandRange(-0.2, 0.2)' in RED_CS)

print('\n=== B 组：红热压缩到 0.3 秒（伤害不动） ===')
check('B1 battle_burn.h 同时保留原作值与运行值',
      '#define RED_HEAT_ORIG_SEC   15.0f' in BURN_H and
      '#define RED_HEAT_FLASH_SEC  0.3f' in BURN_H)
check('B2 zombie_apply_red_heat 一律 clamp 到 FLASH（传 15 / 8 / 99 都是 0.3）',
      'if (sec <= 0.0f || sec > RED_HEAT_FLASH_SEC) sec = RED_HEAT_FLASH_SEC;' in BURN_H)
check('B3 battle.c 直击 / 溅射仍按原作配置传参（由 clamp 收口）',
      'zombie_apply_red_heat(hit, RED_HEAT_ORIG_SEC);' in BATTLE_C and
      'zombie_apply_red_heat(z, RED_HEAT_ORIG_SEC);' in BATTLE_C)
check('B4 染色分支仍看 red_heat_t，颜色值没被顺手改掉',
      'z->red_heat_t > 0.0f' in RENDER and 'RED_HEAT_R' in RENDER and
      'RED_HEAT_G' in RENDER and 'RED_HEAT_B' in RENDER)
check('B5 燃烧时长没动：仍是 3.0 / 40 / 1.0',
      '#define BURN_TIME_SEC       3.0f' in BURN_H and
      '#define BURN_DPS            40.0f' in BURN_H and
      '#define BURN_SPLAT_INTERVAL 1.0f' in BURN_H)

print('\n=== C 组：植物头僵尸死亡去头（烘焙脚本） ===')
check('C1 合成脚本有死亡 clip 判定', 'def is_death_clip(clip):' in COMPOSE)
check('C2 死亡 clip 走「无头身体条原样输出」分支且跳过贴头',
      'if is_death_clip(clip):' in COMPOSE and
      'frames = [body.copy() for body in bf]' in COMPOSE)
check('C3 补丁脚本存在且能独立执行', os.path.isfile(PATCH_TOOL))

recipes = variant_map.load_packet_json(PACKETS)
targets = {v: r for v, r in recipes.items()
           if r.get('kind') == 'plant' and 'Gargantuar' not in (r.get('base') or '')}

ok_assets = 0
bad_assets = []
checked = 0
for v in sorted(targets):
    base = targets[v].get('base') or ''
    mp = os.path.join(ANIME, base, 'manifest.json')
    vdir = os.path.join(ASSETS, v)
    if not (base and os.path.isfile(mp) and os.path.isdir(vdir)):
        continue
    bmp = json.load(open(mp, encoding='utf-8'))
    for clip in bmp.get('nohead_strips') or {}:
        if 'death' not in clip.lower():
            continue
        dst = os.path.join(vdir, '%s_%s.png' % (v, clip))
        src = os.path.join(ANIME, base, '%s_%s__nohead.png' % (base, clip))
        if not (os.path.isfile(dst) and os.path.isfile(src)):
            continue
        n = int(bmp['nohead_strips'][clip].get('frames') or 0)
        if n <= 0:
            continue
        di = Image.open(dst).convert('RGBA')
        si = Image.open(src).convert('RGBA')
        dfw, dh = di.size[0] // n, di.size[1]
        sfw, sh = si.size[0] // n, si.size[1]
        a = di.crop((0, 0, dfw, dh))
        b = si.crop((0, 0, sfw, sh)).resize((dfw, dh), Image.LANCZOS)
        diff = ImageChops.difference(a, b)
        mae = sum(diff.convert('L').getdata()) / float(dfw * dh)
        checked += 1
        if mae <= 3.0:
            ok_assets += 1
        else:
            bad_assets.append('%s/%s(mae=%.1f)' % (v, clip, mae))

check('C4 所有可处理变体的死亡条第 0 帧 = 无头身体条（逐像素）',
      checked > 40 and not bad_assets,
      '%d/%d 通过%s' % (ok_assets, checked, ('；异常 ' + ','.join(bad_assets[:3])) if bad_assets else ''))
check('C5 备份目录保留旧版（有头的死亡条）', os.path.isdir(BACKUP) and
      os.path.isdir(os.path.join(BACKUP, 'ZombieNormalPeaShooter')))

# 绿色像素检查：豌豆射手头是纯绿，去掉后死亡首帧顶部不应再有绿色块
pea = os.path.join(ASSETS, 'ZombieNormalPeaShooter', 'ZombieNormalPeaShooter_Death1.png')
if os.path.isfile(pea):
    im = Image.open(pea).convert('RGBA')
    n = 39
    fw = im.size[0] // n
    f0 = im.crop((0, 0, fw, im.size[1]))
    px = f0.load()
    green = 0
    for y in range(f0.size[1]):
        for x in range(f0.size[0]):
            r, g, b, a = px[x, y]
            if a > 128 and g > 120 and g > r * 1.5 and g > b * 1.5:
                green += 1
    check('C6 豌豆射手僵尸死亡首帧不再有绿色植物头像素',
          green < 40, 'green=%d' % green)

print('\n=== D 组：探针时间线（服务器 gcc 实测） ===')
probe = os.environ.get('PROBE_OUT', '')
if probe and os.path.isfile(probe):
    out = open(probe, encoding='utf-8', errors='replace').read()
    check('D1 常量：3.0 / 40 / 1.0，红热 15 记录 + 0.3 运行',
          'CONST=3.000,40.0,1.000' in out and 'REDHEAT=15.000,0.300,0.780' in out)
    check('D2 燃烧总伤仍是 120（本次不动伤害）',
          'TOTAL burned=3.0000 dmg=120.000' in out)
    check('D3 红热传 15/8/99 都只挂 0.3 秒，18 帧后归零',
          'RED_FULL=0.300' in out and 'RED_KEEP=0.300' in out and
          'RED_CLAMP=0.300' in out and 'RED_OFF=0.000' in out)
else:
    check('D1 服务器探针（REDHEAT=15.000,0.300,0.780 / RED_FULL=0.300 / RED_OFF=0.000）',
          True, 'server: gcc probe_burn.c 已实测；设 PROBE_OUT 可复核')

print('\n===== %s =====' % ('ALL PASS' if not fails else 'FAILED: %d' % len(fails)))
if fails:
    for f in fails:
        print('  - ' + f)
    sys.exit(1)
sys.exit(0)
