#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""审计报告：1-5（坚果保龄球）出怪量 / 波次 / 传送带发卡节奏 vs 原版 PvZ1。

只读取代码与反编译参考，不改任何文件。运行：
    python tools/audit_l15_parity.py

数据源：
  · 移植版波表   native/src/battle/battle_wave.c 的 g_l15_w*（v212 覆盖表）
  · 移植版传送带 native/src/gameplay/conveyor_rules.c（v211 覆盖 + v2026-11-10 间隔公式）
  · 原版波次     原版反编译 Lawn/Board.cpp::ZombieWaves / Lawn/Challenge.cpp::gZombieWaves
  · 原版传送带   原版反编译 Lawn/Challenge.cpp::UpdateConveyorBelt()
  · 原版帧率     Sexy.TodLib/Reanimator.h  SECONDS_PER_UPDATE = 0.01（100 逻辑帧/秒）
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)

REF = ('pvz原版、杂交版github代码参考/reverse_engineering/'
       '另一个杂交版本逆向参考/pvz引擎源码_原版反编译')


def rd(p):
    with open(p, encoding='utf-8') as f:
        return f.read()


wave_src = rd('native/src/battle/battle_wave.c')
conv_src = rd('native/src/gameplay/conveyor_rules.c')

# ---- 1. 移植版 1-5 波表 ----
start = wave_src.find('static const TowerDefenseLevelSpawnConfig g_l15_w1')
end = wave_src.find('static const TowerDefenseLevelWaveManagerConfig g_l15_wm')
blk = wave_src[start:end] if start >= 0 and end > start else ''
waves = re.findall(
    r'static const TowerDefenseLevelSpawnConfig (g_l15_w\d+)\[\] = \{(.*?)\};', blk, re.S)
per_wave = []
for name, body in waves:
    per_wave.append(sum(int(n) for n in re.findall(r'-1,\s*(\d+)', body)))
names = sorted(set(re.findall(r'\{\s*"(Zombie[^"]+)"', blk)))
wm = re.search(r'g_l15_waves,\s*(\d+)\s*\}', wave_src)
wave_count = int(wm.group(1)) if wm else -1

print('== 出怪量 / 波次 ==')
print('  原版 PvZ1 1-5       : 8 波 / 16 只（19 点），只有 普通 / 路障 / 旗帜')
print('  移植版 v212 覆盖表   : %d 波 / %d 只，种类 %s'
      % (wave_count, sum(per_wave), ', '.join(names)))
print('  逐波                 : %s' % ', '.join('W%d=%d' % (i + 1, n)
                                            for i, n in enumerate(per_wave)))
waves_ok = (wave_count == 8 and sum(per_wave) == 16 and len(waves) == 8
            and set(names) <= {'ZombieNormal', 'ZombieNormalCone', 'ZombieFlag'})
print('  结论                 : %s' % ('已对齐原版' if waves_ok else '与原版不一致！'))
print('                         level_wave_manager() 里 Level1_5 分支 %s'
      % ('生效' if 'strcmp(lv->name, "Level1_5")' in wave_src else '缺失'))

# ---- 2. 传送带发卡节奏 ----
cfg = re.search(
    r'static const ConveyorLevelConfig CONVEYOR_LEVEL_1_5_CLASSIC = \{(.*?)\};',
    conv_src, re.S)
# 只认紧跟在 "Level1_5","Default" 后面的四个数值，别把字符串里的 1_5、
# 或后面 sizeof 表达式里的数字混进参数。
nums = re.search(r'"Level1_5"\s*,\s*"Default"\s*,\s*([0-9.]+)\s*,\s*([0-9.]+)'
                 r'\s*,\s*([0-9.]+)\s*,\s*(\d+)\s*,', cfg.group(1)) if cfg else None
interval, every, mag, max_count = (
    (float(nums.group(1)), float(nums.group(2)),
     float(nums.group(3)), int(nums.group(4))) if nums else (0, 0, 0, 0))

# 原版 Challenge.cpp::UpdateConveyorBelt() 的分档（逻辑帧，100 fps）
orig_expr = ''
p = os.path.join(REF, 'Lawn', 'Challenge.cpp')
if os.path.exists(p):
    m = re.search(r'mConveyorBeltCounter = aConveyorSpeedMultiplier \* \((.*?)\);',
                  rd(p), re.S)
    orig_expr = m.group(1) if m else ''
orig_nums = [int(x) for x in re.findall(r'\b(1000|500|425|400)\b', orig_expr)]
if len(orig_nums) == 4:
    t9, t7, t5, t4 = [n / 100.0 for n in orig_nums]  # >8 / >6 / >4 / 其它
else:
    t9, t7, t5, t4 = 10.0, 5.0, 4.25, 4.0
FPS = 100.0  # SECONDS_PER_UPDATE = 0.01


def orig_interval(n):
    return t9 if n > 8 else t7 if n > 6 else t5 if n > 4 else t4


def port_interval(n, count):
    frac = min(1.0, max(0.0, count / float(max_count))) if max_count else 0.0
    return interval * (1.0 + frac * mag)


print('\n== 传送带来卡速度（发卡间隔，秒）==')
print('  原版  : counter %s / %d fps → 带上 ≤4 张 %.2fs，5~6 张 %.2fs，7~8 张 %.2fs，≥9 张 %.2fs'
      % ('/'.join(str(int(x * FPS)) for x in (t4, t5, t7, t9)),
         int(FPS), t4, t5, t7, t9))
print('  移植版: interval=%.1f, magnification=%.2f, max_count=%d，'
      'scale=1+(带上卡数/max_count)*mag（v2026-11-10 充盈度公式）'
      % (interval, mag, max_count))
print('  原版开局还会先白送一张 SEED_WALLNUT 并把 counter 设为 400；'
      '移植版 1-5 覆盖表 priority/event 全为 0。')
print('  %-8s %-12s %-12s %-10s' % ('带上卡数', '原版(s)', '移植版(s)', '快了多少'))
for n in (0, 2, 4, 5, 6, 7, 8, 9):
    a, b = orig_interval(n), port_interval(n, n)
    print('  %-8d %-12.2f %-12.2f %-10s' % (n, a, b, '%.2fx' % (a / b) if b else '-'))
print('  结论                 : 不一致 —— 移植版发卡明显更快，且没有原版'
      '「带子快满时骤降速」的分档。')

print('\n== 说明 ==')
print('  卡池（v211）已换成原版三件套的等价物：PlantWallnutBowling / '
      'PlantBowlingWallnutShooterBoom / PlantWallnutSquashBowling。')
print('  卡在带子上的滑动是固定格位布局（battle_render.h 的 '
      'CONVEYOR_BELT_*），没有独立速度参数，不纳入节奏对比。')

sys.exit(0 if waves_ok else 1)
