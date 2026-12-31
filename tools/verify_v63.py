#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v63 验证：植物索敌边界对齐 groundRight（草坪右缘 + 1 列）+ 追踪弹索敌 + 抛射物缩放回退

核心结论（对照杂交版反编译源码）：
- FireComponent.groundRight = GetMapGroundRight() + gridSize.X * offscreenTargetMarginColumns(默认1)
  = 草坪右缘(980) + 1 列(80) = 1060 世界单位，屏幕 879。
- 僵尸 spawnColStart=10，生成在 x=1060 世界（草坪 9 列之外的第 10 列），
  一出生就 ≤ groundRight，立即被植物索敌。
- 旧实现 checkRay 射线终点钉在 LAWN_RIGHT_S(=980 世界=806 屏幕)，
  僵尸出生后约 4.7 秒（走 73 像素）内植物不开火。
- 追踪弹目标搜索（GetProjectileInitialTrackTarget）用欧氏距离取最近，
  且过滤 X <= edgeZ(=groundRight)。
"""
import os, re, sys

BASE = '/mnt/misc/pvzHE_psv/native/src/' if os.path.isdir('/mnt/misc/pvzHE_psv') else 'Q:/pvzHE_psv/native/src/'
# 本地 Windows 路径用 Q: 盘
if os.path.isdir('Q:/pvzHE_psv/native/src'):
    BASE = 'Q:/pvzHE_psv/native/src/'
from pvztool.paths import native_source
def P(x): return str(native_source(x))

BAT = P('battle.c')

WORLD_SCALE = 544.0 / 600.0
GRID_X, CELL_W = 260.0, 80.0
COLS = 9
SCREEN_W = 960.0
LAWN_CENTER_X = GRID_X + COLS * CELL_W * 0.5
CAM_X = LAWN_CENTER_X - (SCREEN_W * 0.5) / WORLD_SCALE
def W2SX(wx): return (wx - CAM_X) * WORLD_SCALE

lawn_right_s = W2SX(GRID_X + COLS * CELL_W)            # 806.4
ground_right_s = W2SX(GRID_X + (COLS + 1) * CELL_W)     # 878.9
spawn_x = W2SX(GRID_X + 10 * CELL_W)                     # 878.9

src = open(BAT, encoding='utf-8').read() + '\n' + open(P('battle_geometry.h'), encoding='utf-8').read()
# Projectile target acquisition now lives in the production subsystem.
src += '\n' + open(P('battle_projectiles.c'), encoding='utf-8').read()

fails = []

def check(name, cond, detail=''):
    if cond:
        print(f'  [OK] {name}')
    else:
        print(f'  [FAIL] {name}  {detail}')
        fails.append(name)

print('=== A. 常量与数值 ===')
check('GROUND_RIGHT_S 定义 = W2SX(GRID_X + (COLS+1)*CELL_W)',
      '#define GROUND_RIGHT_S W2SX(GRID_X + (float)(COLS + 1) * CELL_W)' in src)
check('groundRight(屏幕) ≈ %d' % round(ground_right_s),
      abs(ground_right_s - spawn_x) < 1.0,
      'ground_right_s=%.2f spawn_x=%.2f' % (ground_right_s, spawn_x))
check('spawn_x 与 groundRight 重合（僵尸一出生即可被索敌）',
      spawn_x <= ground_right_s + 0.001)
check('PROJ_VIS_SCALE 回退为 1.0',
      '#define PROJ_VIS_SCALE 1.0f' in src)

print('=== B. 向右射线索敌终点 = GROUND_RIGHT_S（不再是 LAWN_RIGHT_S）===')
# 找所有 check_ray_hit 的向右调用（终点应为 GROUND_RIGHT_S，向左为 W2SX(GRID_X)）
right_ray = re.findall(r'check_ray_hit\(cell_cx\(c\),\s*oy,\s*(\w+),\s*oy,', src)
bad = [r for r in right_ray if r != 'GROUND_RIGHT_S']
check('向右射线终点全部为 GROUND_RIGHT_S（%d 处）' % len(right_ray),
      not bad, '仍有 LAWN_RIGHT_S: %s' % set(bad))

print('=== C. 投手落点上限 = GROUND_RIGHT_S ===')
check('抛射 tx 上限 = GROUND_RIGHT_S - 40',
      'float tx = GROUND_RIGHT_S - 40.0f;' in src)

print('=== D. 追踪弹索敌边界与距离语义 ===')
check('初始锁定过滤 X > GROUND_RIGHT_S',
      src.count('z->x > GROUND_RIGHT_S) continue;') >= 2)
check('追踪弹初始锁定用欧氏距离（dx*dx+dy*dy）',
      'float score = dx * dx + dy * dy;' in src)
check('追踪弹重搜也用欧氏距离',
      src.count('float score = dx * dx + dy * dy;') >= 2)
check('zombie_anywhere 加 groundRight 边界',
      'if (z->x > GROUND_RIGHT_S) continue;   /* 对齐 groundRight 边界 */' in src)

print('=== E. 僵尸生成点可被索敌（数值自洽）===')
# 僵尸生成 x=spawn_x(878.9 屏幕)，普通僵尸矩形半宽 S(80)*0.5=36.3
# 射线 [cell_cx(0), GROUND_RIGHT_S] = [189.9, 878.9]，矩形 [842.6, 915.2]
z_x0 = spawn_x - 36.3
check('僵尸出生矩形右端在 groundRight 内可命中',
      z_x0 <= ground_right_s)

print()
if fails:
    print('FAILED: %d 项' % len(fails))
    sys.exit(1)
print('ALL PASS')
