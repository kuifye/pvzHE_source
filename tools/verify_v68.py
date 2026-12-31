#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v68 验证：地下矿工不可索敌 / 气球只吃刺类与追踪刺

背景（用户 2026-11-05 反馈，两条）：
  1) 「地面的矿工僵尸可能被索敌到，植物一直攻击，但其实没有目标——
      矿工在地下，除了磁力能吸走镐子之外不应该被索敌到」
  2) 「气球僵尸（漂浮类单位）只应该被仙人掌或者猫葡（香蒲）一类的刺打下来，
      不然就不会被地面单位索敌到」

原作依据：
  - CHARACTER_COLLISION_FLAGS（TowerDefenseEnum.cs）：
      GROUND=1 / OFF_GROUND=2 / DYING=4 / GRIDITEM=8 / UNDER_GROUND=0x10 / UNDER_WATER=0x20
    ZombieNormal coll=1 mask=9；ZombieBalloon 飞行中 coll=2 mask=2，
    ArmorHitpointsEmpty("Balloon") 之后 coll=1 mask=9（落地变地面单位）。
  - BulletField.CanCollisionStruct(b, maskFlags) => (maskFlags & b.collisionFlags) != 0
    ——子弹打不到 coll 里没有自己那一位的目标。
  - 矿工 dig==1（潜行）/ dig==2 且 <0.75s（Drill 钻出）两段没有地面碰撞位。

本版判据：
  A. 新增 zombie_underground_hidden()，索敌（射线/全场）、子弹目标过滤、伤害三条路都过它。
     磁力吸镐是唯一例外，仍然放行（MagnetComponent 自判，不走这个函数）。
  B. 子弹对空改由 pb_shot_can_hit_air() 判定：追踪弹 / 刺类弹种 -> 1；
     抛射（投手、加农炮）与其余直射 -> 0。
     爆/AOE 仍用 pb_can_hit_air()，樱桃/毁灭菇这类不被这条规则连坐。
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


COMMON_H = read(P('battle/battle_common.h'))
POLICY = read(P('battle/battle_projectile_policy.c'))
PLANTS = read(P('battle/battle_plants.c'))
DAMAGE = read(P('battle/battle_damage.c'))
BEHAVIOR = read(P('gameplay/plant_behavior.c'))
BEHAVIOR_H = read(P('gameplay/plant_behavior.h'))
PLANT_H = read(P('orig/td_plant.h'))

fails = []


def check(name, cond, detail=''):
    if cond:
        print('  [OK] %s' % name)
    else:
        print('  [FAIL] %s  %s' % (name, detail))
        fails.append(name)


# ---- A. 地下矿工 ----
print('A. 地下矿工不可索敌')
check('A1 判定函数在 battle_common.h（static inline）',
      'static inline int zombie_underground_hidden(const Zombie *z)' in COMMON_H)
check('A2 判据 = digger 且 (dig==1 或 dig==2 且 dig_t<0.75)',
      'z->dig == 1 || (z->dig == 2 && z->dig_t < 0.75f)' in COMMON_H)
check('A3 子弹目标过滤使用它', '!zombie_underground_hidden(z)' in POLICY)
check('A4 射线/近战碰撞盒使用它',
      'zombie_ray_rect' in PLANTS and
      re.search(r'zombie_ray_rect[^{]*\{[^}]*zombie_underground_hidden\(z\)', PLANTS, re.S) is not None)
check('A5 全场索敌使用它',
      re.search(r'zombie_anywhere[^{]*\{[^}]*zombie_underground_hidden\(z\)', PLANTS, re.S) is not None)
# v81：normal 与 ash 共用 damage_common()，闸门挪到共用主体里（!ash 条件）。
# 断言改成「普通通道确实走 ash=0 且共用主体仍拦地下」，不再钉死函数体位置。
check('A6 伤害入口兜底（normal）',
      re.search(r'void battle_damage_normal[^{]*\{[^}]*zombie_underground_hidden\(z\)', DAMAGE, re.S) is not None or
      (re.search(r'void battle_damage_normal[\s\S]{0,220}?damage_common\([^;]*,\s*0\s*\)', DAMAGE) is not None and
       'if (!ash && zombie_underground_hidden(z)) return;' in DAMAGE))
check('A7 伤害入口兜底（body/穿盾）',
      re.search(r'void battle_damage_body[^{]*\{[^}]*zombie_underground_hidden\(z\)', DAMAGE, re.S) is not None)
check('A8 磁力吸镐仍放行地下矿工', 'underground_pick' in PLANTS and
      'best->dig = 2;' in PLANTS)

# ---- B. 子弹对空 ----
print('B. 子弹对空判定')
check('B1 pb_shot_can_hit_air 已声明', 'int pb_shot_can_hit_air(int type);' in BEHAVIOR_H)
check('B2 追踪弹算能打', 'if (tj == TD_TRAJ_TRACK) return 1;' in BEHAVIOR)
check('B3 抛射算不能打', 'if (tj == TD_TRAJ_LOB) return 0;' in BEHAVIOR)
check('B4 刺类弹种算能打',
      'strstr(TD_PROJECTILES[r->projectile].name, "Spike") != NULL' in BEHAVIOR)
check('B5 发射时子弹 air_hit 用新判定', 'b->air_hit = pb_shot_can_hit_air(ptype);' in PLANTS)
check('B6 索敌 air_ok 用新判定', 'shot.air_ok = pb_shot_can_hit_air(type);' in PLANTS)
check('B7 扇形/全圆弹幕用新判定',
      PLANTS.count('int air_ok = pb_shot_can_hit_air(ptype);') == 2)
check('B8 加农炮弹用新判定',
      # 2026-11-05 v72：加农炮弹调用多了「冰弹」参数（4 参），
      # 断言改成只认「1800 伤害 + aoe + air_ok」这一段，不再钉死右括号。
      (re.search(r'1800\.0f,\s*aoe,\s*pb_shot_can_hit_air\(p->type\)', PLANTS) is not None) or
      ('int air_ok = pb_shot_can_hit_air(p->type);' in PLANTS and
       re.search(r'1800\.0f,\s*aoe,\s*air_ok', PLANTS) is not None))
check('B9 爆炸/近战仍用 pb_can_hit_air（不被连坐）',
      'int air_ok = pb_can_hit_air(p->type);' in PLANTS)

# ---- C. 语义模拟：按数据推一遍 ----
print('C. 语义模拟（按 TD_PLANTS 数据）')
TRAJ = {0: 'NONE', 1: 'LINE', 2: 'LOB', 3: 'TRACK'}


def plant_rows():
    blk = PLANT_H.split('static const TowerDefensePlantRow TD_PLANTS[]')[1]
    out = {}
    for m in re.finditer(r'\{\s*"(Plant[^"]+)",\s*"[^"]*",\s*([^}]*)\}', blk):
        parts = [p.strip() for p in m.group(2).split(',')]
        if len(parts) != 33:
            continue
        out[m.group(1)] = {'proj': int(parts[5]), 'traj': int(parts[16])}
    return out


PROJ_NAMES = []
pblk = PLANT_H.split('static const TowerDefenseProjectileRow TD_PROJECTILES[]')[1]
for m in re.finditer(r'\{\s*"([^"]*)",\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)', pblk):
    PROJ_NAMES.append(m.group(1))


def shot_air(row):
    if row['traj'] == 3:
        return 1
    if row['traj'] == 2:
        return 0
    pj = row['proj']
    if pj <= 0 or pj >= len(PROJ_NAMES):
        return 0
    return 1 if 'Spike' in PROJ_NAMES[pj] else 0


rows = plant_rows()
expect = {
    'PlantPeaShooterSingle': 0,
    'PlantSunPeashooter': 0,
    'PlantReCactus': 1,
    'PlantIceCactus': 1,
    'PlantSunCactus': 1,
    'PlantCatPot': 1,
    'PlantMelonpultSpike': 0,
    'PlantCornpultM': 0,
    'PlantWinterMelonX': 0,
    'PlantGloomShroom': 0,
}
for name, want in expect.items():
    r = rows.get(name)
    got = shot_air(r) if r else None
    check('C-%s 对空=%d' % (name, want), got == want, 'got=%s traj=%s' % (
        got, TRAJ.get(r['traj']) if r else '?'))

# ---- D. 不做过头的事 ----
print('D. 边界')
check('D1 气球落地后仍是地面单位（air 由 coll 推导，未写死）',
      'td_zombie_is_air' in read(P('orig/td_zombie.h')))
shot_body = BEHAVIOR.split('int pb_shot_can_hit_air(int type)')[1].split('\n}')[0]
check('D2 对空判定里没有植物名字硬编码',
      '"Plant' not in shot_body and "'Plant" not in BEHAVIOR.split('int pb_shot_can_hit_air(int type)')[1], shot_body[:80])
check('D3 地刺类自发刺仍然对空',
      'b->air_hit = 1;' in PLANTS)

print()
if fails:
    print('FAILED %d: %s' % (len(fails), ', '.join(fails)))
    sys.exit(1)
print('ALL PASS')
