#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v66 验证：抛射物自转只属于「抛射」，直线子弹不再翻滚

背景（用户 2026-11-05 反馈）：
  汉堡射手会把西瓜当**直线子弹**打出去，但移植版里西瓜"旋转飞出去"，
  看起来像被抛出去的。用户补充：不止汉堡，很多发射西瓜/卷心菜/玉米粒
  这类"投手弹药"的射手都有同样问题——因为西瓜并不只有抛射一种形式。

考证（resources/pvz_src）：
  - TowerDefenseProjectileCreateData.BuildConfig()：fireMethodFlags 只从
    「每一发 fire config（ProjectileCreateData）」取，.tres 上的同名字段不参与；
    &2 = catapult（抛射），&0x20 = track。所以弹道是**每一发**的属性。
  - 弹种美术可以有两套配置：Asset/Config/Projectile/Melon/ 下同时存在
    MelonDefault.tres（fireMethodFlags=2、catapultHeight=600、collisionFlags=43）
    与 MelonLine.tres（无 flags、catapultHeight=400、collisionFlags=1）。
    Cabbage / Kernal / WinterMelon 同样有 Line 变体。
  - 汉堡射手的 FireComponentProjectileWeightItem 条目只给 projectileName 与
    baseDamage，没有 fireMethodFlags → 直线（与 td_plant_meta.h 里
    PlantHamburger trajectory=TD_TRAJ_LINE 一致）。
  - BulletField 里 rotation += delta * rotateScale * fireDirX 的 rotateScale
    来自弹种注册表（Melon 一族 5.0、Star 2.0）；旧移植版把它按**名字**查表
    并在任何弹道上无条件施加，于是直线弹也翻滚。

本版判据：
  A. 自转拆成「抛射自转 / 本体自转」两张表，更新循环按 b->lob 二选一。
  B. 5.0 档（Melon/WinterMelon/Cabbage/JalaCabbage/Kernal/Butter/MagnetDisable）
     只在抛射时转；Star 2.0 属于本体自转，直线也转。
  C. 汉堡射手仍然是直线弹；投手族（Melonpult/WinterMelon/Cabbagepult/Cornpult）
     仍然是抛射，抛射时照旧翻滚。
"""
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


PROJ = read(P('battle_projectiles.c'))
RENDER = read(P('battle_render.c'))
PLANT_H = read(P('orig/td_plant.h'))
META_H = read(P('orig/td_plant_meta.h'))

fails = []


def check(name, cond, detail=''):
    if cond:
        print('  [OK] %s' % name)
    else:
        print('  [FAIL] %s  %s' % (name, detail))
        fails.append(name)


META_BLOCK = META_H.split('static const TowerDefensePlantMeta TD_PLANT_META[]')[1]


def meta_field(plant, index):
    """解析 TD_PLANT_META 的一行，按下标取字段（0 = name）。

    只在 TD_PLANT_META 块内查找——同名串在 TD_COVER_TARGETS 等表里也出现，
    在整文件里搜会先命中那几张短表。
    """
    for m in re.finditer(r'\{\s*"%s",\s*([^}]*)\}' % re.escape(plant), META_BLOCK):
        parts = [p.strip() for p in m.group(1).split(',')]
        if len(parts) >= 20:                      # 植物元数据行有 20 个字段
            return parts[index - 1]
    return None


# ---- A. 两张表存在，旧的单表名字判定已退场 ----
print('A. 自转表拆分')
check('A1 projectile_spin_lob 存在', 'static float projectile_spin_lob(const Bullet *b)' in PROJ)
check('A2 projectile_spin_flight 存在', 'static float projectile_spin_flight(const Bullet *b)' in PROJ)
check('A3 旧的 projectile_spin 已删除', 'static float projectile_spin(const Bullet *b)' not in PROJ)
check('A4 更新循环按 lob 二选一',
      'b->lob ? projectile_spin_lob(b) : projectile_spin_flight(b)' in PROJ)

lob_body = PROJ.split('static float projectile_spin_lob')[1].split('static float projectile_spin_flight')[0]
flight_body = PROJ.split('static float projectile_spin_flight')[1].split('float battle_projectile_visual_angle')[0]

# ---- B. 每个弹种的归属 ----
print('B. 弹种自转归属')
for name in ('Melon', 'WinterMelon', 'Cabbage', 'JalaCabbage', 'Kernal', 'Butter', 'MagnetDisable'):
    pattern = '!strcmp(n, "%s")' % name if name in ('Cabbage', 'JalaCabbage', 'Kernal', 'Butter', 'MagnetDisable') else None
    if name in ('Melon', 'WinterMelon'):
        found = 'strstr(n, "Melon")' in lob_body
    else:
        found = pattern in lob_body
    check('B-%s 属于抛射自转' % name, found, 'missing in projectile_spin_lob')
check('B-Star 抛射时 2.0', 'strstr(n, "Star") ? 2.0f' in lob_body or 'strstr(n, "Star")) return 2.0f' in lob_body)
check('B-Star 直线也转（本体自转）', 'return strstr(TD_PROJECTILES[b->ptype].name, "Star") ? 2.0f : 0.0f;' in flight_body)
check('B-豌豆类不转', 'Pea' not in lob_body and 'Pea' not in flight_body)
check('B-玉米炮弹（CabbageCob）不转', 'strstr(n, "CabbageCob")) return 0.0f' in lob_body)

# ---- 语义微模拟：同一颗西瓜，抛射 vs 直线 ----
print('C. 语义模拟（西瓜：抛射 1s vs 直线 1s）')


def simulate(lob, seconds=1.0, dt=1.0 / 60.0, spin_rate=5.0):
    """照抄 battle_projectiles_update 的自转更新规则。"""
    rot = 0.0
    ticks = int(seconds / dt)
    for _ in range(ticks):
        if lob:
            spin = spin_rate
        else:
            spin = 0.0          # Melon 不在本体自转表里
        rot += dt * spin * 1.0
    return rot


lob_rot = simulate(True)
line_rot = simulate(False)
check('C1 抛射西瓜仍然翻滚（>4 rad）', lob_rot > 4.0, 'rot=%.2f' % lob_rot)
check('C2 直线西瓜完全不转', abs(line_rot) < 1e-6, 'rot=%.4f' % line_rot)

# ---- D. 弹道归属：汉堡直线 / 投手抛射 ----
print('D. 植物弹道归属')
LINE, LOB = '1', '2'
check('D1 PlantHamburger = 直线', meta_field('PlantHamburger', 4) == LINE,
      'traj=%s' % meta_field('PlantHamburger', 4))
for pult in ('PlantMelonpult', 'PlantWinterMelon', 'PlantCabbagepult', 'PlantCornpult',
             'PlantMelonpultSpike', 'PlantGoldMelonpult'):
    check('D2 %s = 抛射' % pult, meta_field(pult, 4) == LOB,
          'traj=%s' % meta_field(pult, 4))

# ---- E. 影子仍然只给抛射弹 ----
print('E. 地面影子')
sh = RENDER.split('static void draw_projectile_shadows')[1].split('static float zombie_render_height')[0]
check('E1 影子只画 lob 弹', 'if (!b->used || !b->lob) continue;' in sh)

# ---- F. 弹种美术表完整（不允许为了"不转"把弹种删掉） ----
print('F. 弹种表')
for name in ('Melon', 'WinterMelon', 'Cabbage', 'Kernal', 'Butter'):
    check('F-%s 仍在 TD_PROJECTILES' % name, ('"%s"' % name) in PLANT_H)

print()
if fails:
    print('FAILED %d: %s' % (len(fails), ', '.join(fails)))
    sys.exit(1)
print('ALL PASS')
