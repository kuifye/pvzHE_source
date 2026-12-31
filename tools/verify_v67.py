#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v67 验证：旋转绘制的支点必须是图像中心（弹丸原地自转）

背景（用户 2026-11-05 反馈）：
  v66 让抛射弹恢复翻滚之后，用户看实机说「5 rad/s 本该在西瓜中心自转，
  现在像是转轴不对 / 没定义在中心」——即西瓜不是在原地转，而是绕着某个点甩。

考证（libvita2d.a 反汇编，头文件无任何说明）：
  vita2d_draw_texture_part_tint_scale_rotate(tex, x, y, ...) 里，(x, y) 是
  **图像中心兼旋转支点**：顶点先按 ±(w*scale/2, h*scale/2) 建在原点，
  用 cos/sin 旋转，再整体 vadd 到 (x, y)。（见 arm-vita2e-abi-objdump 输出中
  连续四条 vstr 0.5 / vmul 半宽半高 / vadd s19,s1 的序列。）

  旧实现 draw_part_rotated 却把「旋转之后的左上角」算出来再传进去：
      dx=-aw*scale/2, dy=-h/2;  x' = cx + dx*c - dy*s ...
  由于 vita2d 会把 (x', y') 当成中心，等于把半宽半高偏移施加了两次——
  绘制中心被搬到 (cx,cy)+R·(-w/2,-h/2)，半径 = 半条对角线，
  于是弹丸一边自转一边绕着弹丸坐标画圆（西瓜 26 世界单位 ≈ 1/3 格）。

本版判据：
  A. draw_part_rotated 直接把 (cx, cy) 传给 vita2d，不再自己算偏移。
  B. 僵尸断肢（zombie_sprite.c）同一签名问题一并修正：给中心而不是
     「旋转后的左上角」。
  C. 数值模拟：旧写法下绘制中心偏离弹丸坐标 ≥ 半宽；新写法偏差为 0。
  D. 自转角度仍然从 battle_projectile_visual_angle 取（v66 的弹道语义没被改掉）。
  E. 全仓不再有「先算旋转后左上角再调 *_rotate」的调用点。
"""
import math
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pvztool.paths import native_source


def P(x):
    return str(native_source(x))


def read(path):
    with open(path, encoding='utf-8', errors='replace') as f:
        return f.read()


RENDER = read(P('rendering/render.c'))
ZS = read(P('animation/zombie_sprite.c'))
BATTLE_RENDER = read(P('battle/battle_render.c'))
PLANT_H = read(P('orig/td_plant.h'))

fails = []


def check(name, cond, detail=''):
    if cond:
        print('  [OK] %s' % name)
    else:
        print('  [FAIL] %s  %s' % (name, detail))
        fails.append(name)


# ---- A. 弹丸旋转：支点 = 中心 ----
print('A. 弹丸旋转支点')
part = RENDER.split('static void draw_part_rotated')[1].split('void draw_proj_rotated')[0]
check('A1 直接把 cx, cy 交给 vita2d',
      re.search(r'vita2d_draw_texture_part_tint_scale_rotate\(\s*tex\s*,\s*cx\s*,\s*cy\s*,', part) is not None,
      '调用实参不是 (tex, cx, cy, ...)')
check('A2 不再自己算旋转后的左上角', 'dx*c - dy*s' not in part and 'dx * c' not in part)
check('A3 不再出现头文件里的 cos/sin 预变换',
      'cosf(angle)' not in part and 'sinf(angle)' not in part)
check('A4 缩放仍按 h/ah', 'float scale = h / ah;' in part)
check('A5 空图元仍早退', 'aw <= 0.0f || ah <= 0.0f' in part)

# ---- B. 僵尸断肢：同一签名问题 ----
print('B. 僵尸断肢旋转支点')
zpart = ZS.split('int draw_zombie_part')[1].split('static int zs_armor_path')[0]
check('B1 传中心点 cxx/cyy',
      re.search(r'_scale_rotate\(\s*t\s*,\s*cxx\s*,\s*cyy\s*,', zpart) is not None,
      '调用实参不是 (t, cxx, cyy, ...)')
check('B2 不再把左上角旋转后传入', 'float rx = cxx' not in zpart and 'float ry = cyy' not in zpart)

# ---- C. 数值模拟：旧 vs 新 ----
print('C. 数值模拟（西瓜 Melon 54x46）')
m = re.search(r'\{\s*"Melon",\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)', PLANT_H)
aw, ah = (int(m.group(3)), int(m.group(4))) if m else (54, 46)
PROJ_VIS_SCALE = 0.8
WORLD_SCALE = 544.0 / 600.0
h = ah * WORLD_SCALE * PROJ_VIS_SCALE
scale = h / ah
half_w, half_h = aw * scale * 0.5, h * 0.5


def old_center(cx, cy, angle):
    """旧写法：传给 vita2d 的 (x,y)。vita2d 视其为绘制中心。"""
    dx, dy = -half_w, -half_h
    c, s = math.cos(angle), math.sin(angle)
    return cx + dx * c - dy * s, cy + dx * s + dy * c


def new_center(cx, cy, angle):
    return cx, cy


for ang in (0.0, 0.7, 1.6, 3.1):
    ox, oy = old_center(100.0, 200.0, ang)
    dev_old = math.hypot(ox - 100.0, oy - 200.0)
    nx, ny = new_center(100.0, 200.0, ang)
    dev_new = math.hypot(nx - 100.0, ny - 200.0)
    check('C-%.1frad 旧写法偏移 > 半宽' % ang, dev_old > half_w * 0.99,
          'dev=%.2f half_w=%.2f' % (dev_old, half_w))
    check('C-%.1frad 新写法偏移为 0' % ang, dev_new < 1e-6, 'dev=%.4f' % dev_new)

orbit_r = math.hypot(half_w, half_h)
check('C5 旧写法画圆半径 = 半对角线（≈1/3 格）', orbit_r > 20.0,
      'r=%.1f 世界单位' % orbit_r)

# ---- D. v66 的弹道语义没被改掉 ----
print('D. 与 v66 弹道语义共存')
check('D1 绘制仍取 battle_projectile_visual_angle',
      'battle_projectile_visual_angle(b)' in BATTLE_RENDER)
check('D2 弹丸自转仍按 lob/flight 二选一',
      'projectile_spin_lob' in read(P('battle/battle_projectiles.c')))

# ---- E. 全仓不再有「先算旋转后左上角」的调用点 ----
print('E. 其他旋转调用点')
hits = []
for root, _dirs, files in os.walk(str(native_source(''))):
    for fn in files:
        if not fn.endswith('.c'):
            continue
        path = os.path.join(root, fn)
        src = read(path)
        for mm in re.finditer(r'(\w+)\s*=\s*\w+k\s*\*\s*cs\s*-\s*\w+k\s*\*\s*sn', src):
            hits.append('%s: %s' % (os.path.basename(path), mm.group(0)))
check('E1 没有 cos/sin 预变换左上角的残留', not hits, '; '.join(hits[:3]))

print()
if fails:
    print('FAILED %d: %s' % (len(fails), ', '.join(fails)))
    sys.exit(1)
print('ALL PASS')
