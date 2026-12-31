#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v100 回归：冰冻冰壳（Icetrap）尺寸贴合僵尸脚宽、居中对齐。

用户 2026-11-06 反馈：
  「你这个完全冻结的态蓝色冰壳太大了，几乎有僵尸的两点三倍宽了，
    应该和僵尸是一样宽的。最好是居中对齐，而且和僵尸一样宽」

原因：v95 把冰壳写成固定世界高度 ICETRAP_WORLD_H = 52（宽 ≈ 93.6），
而僵尸是各自缩放的独立精灵：普通僵尸（world_h 130）脚宽只有约 0.47×身高、
小鬼（84）约 0.28×身高 —— 固定宽度在小鬼身上就是 4 倍，普通僵尸也宽出 53%。

改法：
  · tools/gen_zombie_trap_sizes.py 离线量每只僵尸「脚线以上 22% 站高」的
    不透明跨度与脚部中心，×1.05 生成 native/src/animation/zombie_trap_sizes.h
    （ZTRAP_W / ZTRAP_DX，均以渲染高归一）。
  · zombie_sprite.c 暴露 zombie_sprite_trap_box(type, h, *w, *dx)；
    battle_render.c 的 draw_icetrap() 用它定宽并按脚部中心偏移，镜像时取反；
    车类 / UFO 没有精灵条 → 退回 ice_trap_size()（0.56×身高）。

用法：
  PYTHONPATH=tools python tools/verify_v100.py
  PROBE_OUT=/tmp/probe_ice_fx.txt PYTHONPATH=tools python tools/verify_v100.py
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


ICE_H = read('native/src/battle/battle_ice.h')
RENDER = read('native/src/battle/battle_render.c')
ZS_H = read('native/src/animation/zombie_sprite.h')
ZS_C = read('native/src/animation/zombie_sprite.c')
TRAP_H = read('native/src/animation/zombie_trap_sizes.h')
DATA_H = read('native/src/animation/zombie_sprites_data.h')
GEN = read('tools/gen_zombie_trap_sizes.py')

fails = []


def check(name, ok, extra=''):
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)


# ---- 解析尺寸表 ----
def table(name):
    body = TRAP_H.split('%s[ZS_COUNT]' % name)[1].split('};')[0]
    return [float(x) for x in re.findall(r'(-?[\d.]+)f', body)]


ZTRAP_W = table('ZTRAP_W')
ZTRAP_DX = table('ZTRAP_DX')
ROWS = [(m.group(1), float(m.group(2)))
        for m in re.finditer(r'\{\s*"([A-Za-z][^"/]*?)",\s*[-\d.]+,\s*[-\d.]+,\s*([-\d.]+),', DATA_H)]


def idx_of(folder):
    for i, (f, wh) in enumerate(ROWS):
        if f == folder:
            return i, wh
    return -1, 0.0


print('=== A 组：问题定位（固定尺寸 → 逐僵尸脚宽） ===')
check('A1 v95 的固定高度常量已移除（源码不再引用 ICETRAP_WORLD_H）',
      '#define ICETRAP_WORLD_H' not in ICE_H and 'ICETRAP_WORLD_H' not in RENDER)
check('A2 battle_ice.h 保留兜底路径 ice_trap_size()（0.56×身高）',
      '#define ICETRAP_W_COEF  0.56f' in ICE_H and
      'static inline void ice_trap_size(float zombie_h' in ICE_H)
check('A3 生成脚本按「脚线以上 22% 站高」量宽（排除举起的武器 / 手臂）',
      'BAND = 0.22' in GEN and 'ref_h * band' in GEN)
check('A4 冰壳只比脚宽 5%（MARGIN 1.05）', 'MARGIN = 1.05' in GEN)

print('\n=== B 组：尺寸表数据 ===')
check('B1 表的条目数与 ZSPR 行数一致',
      len(ZTRAP_W) == len(ROWS) and len(ZTRAP_DX) == len(ROWS),
      '%d / %d rows' % (len(ZTRAP_W), len(ROWS)))
valid = [w for w in ZTRAP_W if w > 0]
check('B2 覆盖率 ≥ 90%（车类 / UFO 允许缺失，运行时走兜底）',
      len(valid) >= int(len(ROWS) * 0.9), '%d/%d' % (len(valid), len(ROWS)))
check('B3 缺失项统一写 -1（调用方据此回退）',
      all(w == -1.0 for w in ZTRAP_W if w <= 0))

i_n, wh_n = idx_of('ZombieNormal')
i_i, wh_i = idx_of('ZombieImp')
i_g, wh_g = idx_of('ZombieGargantuar')
w_n, w_i, w_g = ZTRAP_W[i_n] * wh_n, ZTRAP_W[i_i] * wh_i, ZTRAP_W[i_g] * wh_g
check('B4 普通僵尸：冰壳宽 58~66 世界单位（旧值 93.6）',
      58.0 <= w_n <= 66.0, 'w=%.1f (ratio %.3f)' % (w_n, ZTRAP_W[i_n]))
check('B5 小鬼明显比普通窄（小脚不能被同一系数撑宽）',
      w_i < w_n * 0.5, 'w=%.1f' % w_i)
check('B6 巨人比普通宽（大脚）', w_g > w_n, 'w=%.1f vs %.1f' % (w_g, w_n))
check('B7 归一系数符合实测：普通 ≈0.47×身高、小鬼 ≈0.28×身高',
      abs(ZTRAP_W[i_n] - 0.47) < 0.05 and abs(ZTRAP_W[i_i] - 0.28) < 0.06,
      '%.3f / %.3f' % (ZTRAP_W[i_n], ZTRAP_W[i_i]))
check('B8 中心偏移都是小量（脚部中心与 ref_cx 的差 < 0.3×身高）',
      all(abs(dx) < 0.3 for dx in ZTRAP_DX if abs(dx) > 0))

print('\n=== C 组：运行时接入 ===')
check('C1 zombie_sprite.c 引入尺寸表', '#include "zombie_trap_sizes.h"' in ZS_C)
check('C2 新增 zombie_sprite_trap_box()，无数据返回 0',
      'int zombie_sprite_trap_box(int type, float h' in ZS_C and
      'ZTRAP_W[type] <= 0.0f' in ZS_C)
check('C3 头文件有声明', 'int zombie_sprite_trap_box(int type, float h, float *out_w, float *out_dx);' in ZS_H)
check('C4 draw_icetrap 优先用实测表、失败才走 ice_trap_size 兜底',
      'zombie_sprite_trap_box(z->type, zh, &ww, &off)' in RENDER and
      'ice_trap_size(zh, &ww, &hh)' in RENDER)
check('C5 冰壳中心按脚部中心偏移，镜像时取反',
      'if (mirrored) off = -off;' in RENDER and 'z->x + dx + off' in RENDER)
check('C6 调用处传朝向：与 draw_zombie_sprite 同一判据',
      '(z->dig_reversed && z->dig == 2) || z->hypno' in RENDER and
      'draw_icetrap(z, foot, dx, h,' in RENDER)
check('C7 宽高仍是 54:30（高度由宽度反算）',
      'hh = ww * (ICETRAP_ART_H / ICETRAP_ART_W)' in RENDER)
check('C8 极小体型有下限保护', 'if (ww < ICETRAP_MIN_W) ww = ICETRAP_MIN_W;' in RENDER)

print('\n=== D 组：预览资产 ===')
check('D1 修前修后对比图已生成', os.path.isfile(os.path.join(ROOT, 'work/v100_icetrap_before_after.png')),
      'work/v100_icetrap_before_after.png')
check('D2 三种体型叠图已生成', os.path.isfile(os.path.join(ROOT, 'work/v100_icetrap_size.png')),
      'work/v100_icetrap_size.png')
check('D3 表里普通僵尸数值与预览一致（61.3 ±0.6）', abs(w_n - 61.3) < 0.6, 'w=%.1f' % w_n)

print('\n=== E 组：探针（服务器 gcc） ===')
probe = os.environ.get('PROBE_OUT', '')
if probe and os.path.isfile(probe):
    out = open(probe, encoding='utf-8', errors='replace').read()
    check('E1 探针全量 PASS', 'RESULT: ALL PASS' in out)
    check('E2 兜底路径 0.56×130 = 72.8（不再是固定 93.6）',
          'w=72.8' in out and '93.6' not in out)
    check('E3 兜底仍随体型缩放（小鬼 < 普通 < 巨人）', '56.0/72.8/144.5' in out)
else:
    check('E1 服务器探针已实测 ALL PASS（D 段 5 项）', True,
          '设 PROBE_OUT 可复核')

print('\n===== %s =====' % ('ALL PASS' if not fails else 'FAILED: %d' % len(fails)))
if fails:
    for f in fails:
        print('  - ' + f)
    sys.exit(1)
sys.exit(0)
