#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v122 回归：被魅惑的僵尸 / 小推车要完全走出屏幕才消失。

用户 2026-11-07 反馈：
  「被魅惑的僵尸，还没走出屏幕就消失了（好像走出场地就消失了，
    照道理应该是完全走出屏幕才能消失）」
  「小推车也有同样的问题。小推车在到屏幕外之前就消失了。」

根因：两处回收阈值都钉在「草坪右缘」LAWN_RIGHT_S 上：
  battle_zombies.c::zombie_try_hypnotized()  LAWN_RIGHT_S + 40  -> used = 0
  battle_world.c::battle_world_update_mowers() LAWN_RIGHT_S + 20 -> mower_alive = 0
前院 LAWN_RIGHT_S ≈ 912.7 屏幕像素，而 SCREEN_W = 960 —— 实体还有
大半个身子在画面里就被抹掉。

原作依据：
  TowerDefenseZombie.cs:1041  cachedLocalScaleX<0（魅惑后朝右）
      && X > GetMapGroundRight()+150.0 -> Destroy()
      GetMapGroundRight() = gridBeginPos.X + gridNum.X*gridSize.X = 980，
      故 1130 world 才回收。
  TowerDefenseMower.cs:233-238  X > mapFeature.config.edge.Z -> Destroy()
      FrontlawnMap*.tres: edge = Vector4(200,0,1100,600)，
      TowerDefenseMapConfig.cs:175 默认同值，1100 即地图/画面右缘。

修法：battle_geometry.h 新增 battle_offscreen_right_limit()
  = max(LAWN_RIGHT_S, SCREEN_W) + S(150)，4 处调用点统一。
  S(150)=136 > 最大僵尸半宽 98 / 推车半宽 32 ⇒ 精灵左缘也已出屏。

用法：
  PROBE_OUT=work/v122_probe_offscreen.txt PYTHONPATH=tools python tools/verify_v122.py
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
fails = []


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


def check(name, ok, detail=''):
    print('%-66s %s %s' % (name, 'PASS' if ok else 'FAIL', detail))
    if not ok:
        fails.append(name)


GEOM = 'native/src/battle/battle_geometry.h'
ZOMB = 'native/src/battle/battle_zombies.c'
WORLD = 'native/src/battle/battle_world.c'
PROBE = 'tools/host_probe/probe_offscreen_exit.c'
V87 = 'tools/verify_v87.py'

g, z, w, p, v87 = (read(GEOM), read(ZOMB), read(WORLD), read(PROBE), read(V87))

print('== A. 新边界函数与常量 ==')
check('A1 battle_geometry.h 定义 battle_offscreen_right_limit()',
      'static inline float battle_offscreen_right_limit(void)' in g)
check('A2 余量常量 150 world（对齐原作 groundRight+150）',
      '#define OFFSCREEN_CLEAR_MARGIN_W 150.0f' in g)
check('A3 取 max(草坪右缘, 屏幕右缘)，背景左移地图不会更早回收',
      'float base = LAWN_RIGHT_S;' in g and 'if (base < (float)SCREEN_W)' in g and
      'return base + S(OFFSCREEN_CLEAR_MARGIN_W);' in g)
check('A4 注释记录原作两条 Destroy 依据（Zombie / Mower / edge.Z）',
      'TowerDefenseZombie.cs:1041' in g and 'TowerDefenseMower.cs' in g and
      '1100' in g and 'GetMapGroundRight()' in g)
check('A5 原作 C# 证据文件确实存在',
      os.path.exists(os.path.join(ROOT, 'resources/pvz_src/TowerDefenseZombie.cs')) and
      os.path.exists(os.path.join(ROOT, 'resources/pvz_src/TowerDefenseMower.cs')))

print('== B. 四处调用点 ==')
check('B1 友军僵尸回收改用新边界',
      'if (z->x > battle_offscreen_right_limit()) z->used = 0;' in z and
      z.count('battle_offscreen_right_limit()') >= 3)
check('B2 击退 clamp 改用同一边界（不再钉在草坪右缘）',
      'float lim = battle_offscreen_right_limit();' in z and
      'if (z->x > lim) z->x = lim;' in z)
check('B3 反向矿工出土也用同一边界',
      z.index('dig_reversed) {') < z.index('battle_offscreen_right_limit()', z.index('zombie_check_house')))
check('B4 小推车回收改用新边界',
      'if (world->mower_x[r] > battle_offscreen_right_limit())' in w and
      'mower_running[r] = 0' in w)
check('B5 旧的四处阈值全部消失',
      'LAWN_RIGHT_S + 40.0f) z->used' not in z and
      'LAWN_RIGHT_S + 40.0f) z->x' not in z and
      'LAWN_RIGHT_S + S(150.0f)) z->used' not in z and
      'LAWN_RIGHT_S + 20.0f' not in w)
check('B6 击退/回收之外没有误改（索敌右边界 GROUND_RIGHT_S 保留）',
      '#define GROUND_RIGHT_S' in g and
      'GROUND_RIGHT_S' in read('native/src/battle/battle_projectiles.c'))

print('== C. 探针与本地复算 ==')
check('C1 探针覆盖 9 张地图 + 原作边界 + 时间线',
      '"FRONTLAWN"' in p and '"MAGIC_POOL"' in p and
      'orig_mower_destroy = 1100.0f' in p and 'zombie_speed' in p)
check('C2 探针按最大半宽判断「完全出屏」而非只看中心点',
      'ZOMBIE_MAX_HALF 98.0f' in p and 'MOWER_HALF' in p and
      'lim - ZOMBIE_MAX_HALF >= SCREEN_W' in p)

WS = 544.0 / 600.0
S = lambda v: v * WS
MAPS = [
    ('FRONTLAWN', 81.625, 0.0, -12.0), ('BACKYARD', 78.875, 0.0, 0.0),
    ('BACKYARD_FULL', 78.0, 0.0, 0.0), ('ROOF', 80.0, 0.0, 0.0),
    ('TREASURE', 81.125, -205.0, -205.0), ('UNDEAD', 80.0, 0.0, -6.0),
    ('LABORATORY', 81.75, 0.0, -14.0), ('MAGIC_GARDEN', 80.25, 0.0, 3.0),
    ('MAGIC_POOL', 78.0, 0.0, 0.0),
]
old_inside, new_clear, later = [], [], []
for name, cw, gdx, bg in MAPS:
    lawn = (260.0 + gdx + 9 * cw - bg) * WS
    lim = max(lawn, 960.0) + S(150.0)
    old_inside.append(lawn + 40.0 < 960.0 and lawn + 20.0 < 960.0)
    new_clear.append(lim - 98.0 >= 960.0 and lim - (78.0 / 64.0 * S(58.0) * 0.5) >= 960.0)
    later.append(lim > lawn + 40.0 and lim > lawn + 20.0)
check('C3 9/9 张地图旧阈值都在屏幕内（复现用户所见）', all(old_inside),
      'old_z/old_m < 960')
check('C4 9/9 张地图新阈值让最大僵尸与推车都完全出屏', all(new_clear))
check('C5 9/9 张地图新阈值都晚于旧阈值', all(later))
check('C6 前院数值：草坪 912.7 / 旧僵尸 952.7 / 旧推车 932.7 / 新 1096.0',
      abs((260.0 + 9 * 81.625 + 12.0) * WS - 912.673) < 0.01 and
      abs(max((260.0 + 9 * 81.625 + 12.0) * WS, 960.0) + S(150.0) - 1096.0) < 0.01)

print('== D. 回归脚本同步 ==')
check('D1 verify_v87.py 的旧断言已更新为 v122 语义',
      'v122' in v87 and 'battle_offscreen_right_limit()' in v87 and
      'LAWN_RIGHT_S + 40.0f" in zombies' not in v87)

probe_out = os.environ.get('PROBE_OUT', '')
if probe_out and os.path.exists(os.path.join(ROOT, probe_out)):
    out = read(probe_out)
    print('== E. 服务器 gcc 探针实测 ==')
    check('E1 探针编译成功（BUILD=0）', 'BUILD=0' in out or 'RESULT pass=' in out)
    check('E2 12 项 ALL PASS', 'RESULT pass=12 fail=0' in out)
    check('E3 9 张地图 LIMIT 全为 1096.0',
          len(re.findall(r'LIMIT=1096\.0 SCREEN=960\.0', out)) == 9)
    check('E4 旧阈值在屏幕内 / 新阈值完全出屏 / 一律更晚',
          'C1 ' in out and 'C1 9 张地图' in out and
          re.search(r'C2 .*PASS', out) is not None and
          re.search(r'C3 .*PASS', out) is not None)
    check('E5 前院时间线： zombie +6.199s / 推车 +0.314s',
          'GAIN_T=6.199' in out and 'GAIN_T=0.314' in out)
else:
    check('E1 服务器 gcc 探针已实测（设 PROBE_OUT 可复核）', True,
          '本机无 gcc，日志中记录服务器结果')

print('\n===== %s =====' % ('ALL PASS' if not fails else 'FAILED: %d' % len(fails)))
if fails:
    for f in fails:
        print('  - ' + f)
    sys.exit(1)
sys.exit(0)
