#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v69b 验证：贴地范围攻击（忧郁菇家族）打不到飞行 / 地下单位

背景（用户 2026-11-05 反馈）：
  「原版里忧郁菇是打不到飞行单位和地下单位（矿工）的，我感觉这个判定有问题。」

原作依据：
  - AttackComponent.cs:3331 先按格窗/检测框取候选，随后还有一步
    TargetIntersectsEachCheckShape(item2)：判定框是**贴地**形状，
    气球飞行时整个 WorldHitRect 被抬高，与框不相交 → 取不到目标 → 不开火。
  - 同一份数据里忧郁菇的 collisionFlags = 43
    (GROUND|OFF_GROUND|GRIDITEM|UNDER_WATER)，那份掩码的本意是
    「落地后什么都能砸」，不代表「够得着飞行高度」。
    上一版（v68 之前）把它当成对空资格，忧郁菇每 2 秒对气球连爆 4 下全空。
  - 矿工：dig==1 / dig==2 且 <0.75s 没有地面碰撞位（v68 已建
    zombie_underground_hidden），伤害侧早被拦，但近战索敌侧没拦 →
    忧郁菇对着地底下的矿工把 4 连爆放完再蓄力，等于空放。

本版判据：
  A. 新增 pb_melee_can_hit_air()，固定 0（贴地检测框够不着空中）。
     近战路径改用它；子弹（pb_shot_can_hit_air）与爆炸（pb_can_hit_air）不受影响。
  B. melee_has_target / melee_apply / melee_apply_butter / 地刺两处遍历 /
     加农炮densest_zombie 统一跳过 zombie_underground_hidden。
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


PLANTS = read(P('battle/battle_plants.c'))
BEHAVIOR = read(P('gameplay/plant_behavior.c'))
BEHAVIOR_H = read(P('gameplay/plant_behavior.h'))
COMMON_H = read(P('battle/battle_common.h'))
PLANT_H = read(P('orig/td_plant.h'))

fails = []


def check(name, cond, detail=''):
    if cond:
        print('  [OK] %s' % name)
    else:
        print('  [FAIL] %s  %s' % (name, detail))
        fails.append(name)


def func_body(text, sig_regex):
    """取某个函数定义的函数体（按花括号配平），取不到返回空串。"""
    m = re.search(sig_regex, text)
    if not m:
        return ''
    i = text.find('{', m.end() - 1)
    if i < 0:
        return ''
    depth = 0
    for j in range(i, len(text)):
        if text[j] == '{':
            depth += 1
        elif text[j] == '}':
            depth -= 1
            if depth == 0:
                return text[i:j + 1]
    return ''


# ---- A. 判定函数 ----
print('A. 贴地范围攻击的对空资格')
check('A1 pb_melee_can_hit_air 已声明',
      'int pb_melee_can_hit_air(int type);' in BEHAVIOR_H)
melee_air = func_body(BEHAVIOR, r'int pb_melee_can_hit_air\(int type\)')
check('A2 实现存在', bool(melee_air))
check('A3 固定返回 0（不读 collisionFlags）',
      re.search(r'\(void\)type;\s*return 0;', melee_air) is not None and
      'collisionFlags' not in melee_air,
      melee_air[:120])

# ---- B. 近战路径接线 ----
print('B. 近战路径')
melee_update = func_body(PLANTS, r'static void plant_update_melee\(')
check('B1 近战 air_ok 改走 pb_melee_can_hit_air',
      'int air_ok = pb_melee_can_hit_air(p->type);' in melee_update)
check('B2 近战路径不再读 pb_can_hit_air',
      'pb_can_hit_air(' not in melee_update)

has_t = func_body(PLANTS, r'static int melee_has_target\(')
apply_ = func_body(PLANTS, r'static int melee_apply\(')
butter = func_body(PLANTS, r'static int melee_apply_butter\(')
check('B3 melee_has_target 跳过地下矿工',
      'zombie_underground_hidden(z)' in has_t)
check('B4 melee_apply 跳过地下矿工',
      'zombie_underground_hidden(z)' in apply_)
check('B5 melee_apply_butter 跳过地下矿工',
      'zombie_underground_hidden(z)' in butter)
check('B6 三条路径仍然过滤空中单位',
      all('z->air && !air_ok' in b for b in (has_t, apply_, butter)))

# ---- C. 其它贴地路径 ----
print('C. 其他贴地判定')
check('C1 地刺「框内有没有僵尸」跳过地下矿工',
      PLANTS.count('zombie_underground_hidden(z)') >= 5)
# v95：v81 把 densest_zombie 重写成 bool 型的 zombie_anywhere（只回答「范围内
# 有没有可打的目标」，不再返回 Zombie*）。断言语义不变：仍然要跳过地下矿工。
check('C2 加农炮选点过滤打不到的目标',
      re.search(r'static int zombie_anywhere\(BattlePlantsContext \*ctx, int air_ok\)', PLANTS)
      is not None and
      'zombie_underground_hidden(z)' in func_body(PLANTS, r'static int zombie_anywhere\('))
check('C3 加农炮把 air_ok 一路传下去',
      'zombie_anywhere(ctx, air_ok)' in PLANTS and
      # v72：调用尾部多了「冰弹」参数，只认 air_ok 这一段
      re.search(r'1800\.0f,\s*aoe,\s*air_ok', PLANTS) is not None)

# ---- D. 不做过头 ----
print('D. 边界（没被连坐的东西）')
explode_air = 'int air_ok = pb_can_hit_air(p->type);' in PLANTS
check('D1 爆炸路径仍用 pb_can_hit_air（樱桃/毁灭菇不受影响）', explode_air)
check('D2 子弹对空仍用 pb_shot_can_hit_air',
      'b->air_hit = pb_shot_can_hit_air(ptype);' in PLANTS)
check('D3 三叶草吹风不走近战路径',
      'pb_is_blower(p->type)' in PLANTS)
check('D4 空中判定仍由 z->air 决定（气球破了就落地可打）',
      'z->air && !air_ok' in has_t)

# ---- E. 数据核对 ----
print('E. 数据核对（TD_PLANTS）')
blk = PLANT_H.split('static const TowerDefensePlantRow TD_PLANTS[]')[1]
rows = {}
for m in re.finditer(r'\{\s*"(Plant[^"]+)",\s*"[^"]*",\s*([^}]*)\}', blk):
    parts = [p.strip() for p in m.group(2).split(',')]
    if len(parts) != 33:
        continue
    rows[m.group(1)] = parts

gloom_family = ('PlantGloomShroom', 'PlantButterGloomShroom',
                'PlantSquidGloomShroom', 'PlantGloomSquash')
for name in gloom_family:
    r = rows.get(name)
    # 字段序：0=名字 1=显示名 …… 第 28 项（去掉名字/显示名后的下标）是 collisionFlags
    coll = int(r[28]) if r else -1
    check('E-%s collisionFlags 含 OFF_GROUND 但近战仍判 0' % name,
          r is not None and (coll & 2) != 0,
          'coll=%s' % coll)

print()
if fails:
    print('FAILED %d: %s' % (len(fails), ', '.join(fails)))
    sys.exit(1)
print('ALL PASS')
