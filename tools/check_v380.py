#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v380 校验：用户 2026-11-30/12-01 两批需求（v380 + 第二批数值/行为）。

覆盖：
  A. 价格 / 射速 / 弹数（td_plant.h）
  B. 成长咖啡豆（数据行 / meta / 解锁 / 描述 / 美术目录 / 亡语 / 高度）
  C. 隐藏 VIPNutBowling 并从 Challenge_Level9_3 奖励行移除
  D. 辣椒大炮菇整行 + 底座 QQ弹弹大喷菇（s_upgrade_base / CHB_DEPS / allRow）
  E. 豌豆大炮吃豌豆花盆（dual_here 全槽扫描 + 覆盖 span）
  F. 生命重塑者种植优先于开炮（cannon_tap_impl 早退）
  G. 礼物盒双过滤 + 骄阳莲叶冰系豁免
  H. 小盆菇：0 价 / 2-4 解锁 / 射速同胆小菇 / 移出射程表
  I. 磁力土豆雷未上膛不炸
  J. 阳光胆小菇长大后三发
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
S = os.path.join(ROOT, 'native', 'src')

ok = 0
fail = 0


def rd(rel):
    with open(os.path.join(S, rel), encoding='utf-8') as f:
        return f.read()


def chk(cond, msg):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print('  FAIL  ' + msg)


def row(text, name):
    m = re.search(r'^\s*\{\s*"' + name + r'",.*$', text, re.M)
    return m.group(0) if m else ''


def fields(text, name):
    r = row(text, name)
    if not r:
        return None
    r = re.sub(r'/\*.*?\*/', '', r)   # 去掉行内注释（如 PlantThreePeaterG 的调价备注）
    m = re.search(r'^\s*\{\s*"[^"]+",\s*"[^"]*",\s*(\d+),\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*(\d+),',
                  r)
    if not m:
        return None
    return {'cost': int(m.group(1)), 'cd': float(m.group(2)), 'hp': float(m.group(3)),
            'fi': float(m.group(4)), 'fn': int(m.group(5))}


P = rd('orig/td_plant.h')

print('== A. 价格 / 射速 / 弹数 ==')
COST = {
    'PlantButterGloomShroom': 50, 'PlantScaredySunShroom': 25,
    'PlantFumeShroom': 50, 'PlantCherryPea': 100, 'PlantThreePeaterG': 325,
    'PlantKabbageTail': 225, 'PlantSplitPeaCat': 245, 'PlantPotatoStar': 175,
    'PlantTallnutUmbrella': 100, 'PlantSeaNut': 100, 'PlantPuffPot': 0,
    'PlantPotGarlic': 50, 'PlantLampShroom': 0, 'PlantSunpult': 25,
    'PlantHypnoShroomIce': 125, 'PlantSnowwood': 125, 'PlantMelonnut': 75,
    'PlantJalaPuffShroom': 10,
    # v380 第一批
    'PlantHamburger': 400, 'PlantHotDog': 350, 'PlantQueenSunFlower': 300,
    'PlantPrimalNut': 50,
}
for n, want in COST.items():
    f = fields(P, n)
    chk(f is not None and f['cost'] == want, '%s cost 应为 %d，实为 %s' % (n, want, f and f['cost']))

f = fields(P, 'PlantJalapult')
chk(f is not None and abs(f['fi'] - 1.4) < 1e-4, '川菜投手 fireInterval 应为 1.4，实为 %s' % (f and f['fi']))
f = fields(P, 'PlantKabbageTail')
chk(f is not None and f['fn'] == 2, '玉米卷香蒲 fireNum 应为 2（一次两发），实为 %s' % (f and f['fn']))
f = fields(P, 'PlantPuffPot')
chk(f is not None and abs(f['fi'] - 1.5) < 1e-4 and f['fn'] == 1,
    '小盆菇射速应为 1.5s / 1 发（同胆小菇），实为 %s' % (f,))

print('== B. 成长咖啡豆 ==')
chk(row(P, 'PlantGrowCoffeebean') != '', 'td_plant.h 缺 PlantGrowCoffeebean 行')
f = fields(P, 'PlantGrowCoffeebean')
chk(f is not None and f['cost'] == 25 and abs(f['cd'] - 30.0) < 1e-4,
    '成长咖啡豆应 25 阳光 / 30s CD，实为 %s' % (f,))
chk('PlantGrowCoffeebean' in rd('orig/td_plant_meta.h'), 'td_plant_meta.h 缺 PlantGrowCoffeebean')
chk('PlantGrowCoffeebean' in rd('orig/td_plant_intros.h'), 'td_plant_intros.h 缺描述')
U = rd('orig/td_plant_unlocks.h')
chk(re.search(r'\{\s*"Level5_15"\s*,\s*"PlantGrowCoffeebean"\s*\}', U) is not None,
    '7-15（Level5_15）奖励行不是 PlantGrowCoffeebean')
for rel in ['animation/plant_idle_catalog.h', 'animation/plant_world_size_catalog.h',
            'scenes/plant_card_art.h', 'battle/plant_anchor_catalog.h']:
    chk('PlantGrowCoffeebean' in rd(rel), '%s 缺 PlantGrowCoffeebean 美术别名' % rel)
chk('#define PB_DEATH_GROW_CELL' in rd('gameplay/plant_behavior.h'), 'plant_behavior.h 缺 PB_DEATH_GROW_CELL')
PB = rd('gameplay/plant_behavior.c')
chk(re.search(r'\{\s*"PlantGrowCoffeebean",\s*\{\s*PB_DEATH_GROW_CELL', PB) is not None,
    'DEATH_EVENTS 缺 PlantGrowCoffeebean -> PB_DEATH_GROW_CELL')
BP = rd('battle/battle_plants.c')
chk('static void grow_cell_effect(' in BP, 'battle_plants.c 缺 grow_cell_effect')
chk('case PB_DEATH_GROW_CELL:' in BP, 'battle_plants.c 缺 PB_DEATH_GROW_CELL 分派')
chk('growbean_once_type' in BP, 'battle_plants.c 缺成长咖啡豆化灰节奏')
chk('{ "PlantGrowCoffeebean"' in rd('orig/td_plant_height.h'), 'td_plant_height.h 缺高度登记')
chk('"PlantGrowCoffeebean": H_NORMAL' in open(os.path.join(ROOT, 'tools', 'gen_plant_height.py'),
                                             encoding='utf-8').read(),
    'gen_plant_height.py MANUAL_HEIGHTS 缺成长咖啡豆')

print('== C. 隐藏 VIPNutBowling ==')
chk('plant_is_hidden' in rd('gameplay/plant_sources.h'), 'plant_sources.h 缺 plant_is_hidden 声明')
chk('PlantVIPNutBowling' in rd('gameplay/plant_sources.c'), 'plant_sources.c 缺 VIPNutBowling 隐藏判定')
APP = rd('app.c')
m = APP.find('int app_plant_unlocked(')
seg = APP[m:m + 600]
chk('if (plant_is_hidden(name)) return 0;' in seg and
    seg.find('if (plant_is_hidden(name)) return 0;') < seg.find('if (cheat_all_plants()) return 1;'),
    'app_plant_unlocked 未在 cheat_all_plants 之前做隐藏判定')
chk(re.search(r'"Challenge_Level9_3"\s*,\s*"PlantVIPNutBowling"', U) is None,
    'Challenge_Level9_3 仍在发 VIPNutBowling')

print('== D. 辣椒大炮菇整行 + QQ弹弹大喷菇底座 ==')
chk(re.search(r'\{\s*"PlantPowShroom",\s*\{\s*"PlantFumeShroom",\s*"PlantSpringFumeShroom"\s*\},\s*2\s*\}', PB) is not None,
    's_upgrade_base 中 PowShroom 底座未加入 PlantSpringFumeShroom')
chk(re.search(r'\{\s*"PlantPowShroom",\s*\{\s*"PlantFumeShroom",\s*"PlantSpringFumeShroom"\s*\},\s*2\s*\}',
              rd('gameplay/challenge_balance.h')) is not None,
    'CHB_DEPS 中 PowShroom 底座未同步')
chk('if (ml->allRow) return z->row == r;' in BP, 'melee_in_range 缺整行（allRow）判定')

print('== E. 豌豆大炮吃豌豆花盆 ==')
BA = rd('battle/battle_actions.c')
chk('if (dual_bases) {\n\t\tfor (int s = 0; s < TD_SLOT_COUNT && !dual_here; ++s)' in BA,
    'dual_here 未改成逐槽全扫描（花盆在 POT 槽）')
chk('for (int k = 0; k < span2; ++k)' in BA, 'dual 落位覆盖 span 未从 k=0 起')

print('== F. 生命重塑者优先于开炮 ==')
m = BA.find('static int cannon_tap_impl(')
seg = BA[m:m + 900]
chk('pb_is_relife' in seg, 'cannon_tap_impl 缺生命重塑者早退')

print('== G. 礼物盒双过滤 + 骄阳莲叶冰系豁免 ==')
chk('DEATH_PICK_ADVENTURE' in BP and 'DEATH_PICK_ELEMENT' in BP, 'battle_plants.c 缺礼物盒过滤位')
chk('battle_plants_pick_present_box' in BP, 'battle_plants.c 缺 battle_plants_pick_present_box')
chk('app_plant_obtainable(' in BP, '礼物盒未接冒险可得过滤')
chk('battle_plants_pick_present_box' in rd('battle/battle_plant_death_events.c'), 'death_events 未切到 present_box 抽卡')
AU = rd('battle/battle_plant_auras.c')
chk('plant_is_ice_element' in AU, '骄阳莲叶灼烧豁免未包含冰系')

print('== H. 小盆菇 ==')
chk(re.search(r'\{\s*"Level2_4"\s*,\s*"PlantPuffPot"\s*\}', U) is not None, '2-4 未发小盆菇')
chk('{ "PlantPuffPot",        3.0f }' not in PB, '小盆菇仍在射程表（未对齐胆小菇不限射程）')
chk('PlantPuffPot' in PB, 'plant_behavior.c 里找不到小盆菇（被误删？）')

print('== I. 磁力土豆雷未上膛不炸 ==')
m = BP.find('int battle_plants_magnet_mine_explode(')
seg = BP[m:m + 700]
chk('if (!p->armed) return 0;' in seg, 'magnet_mine_explode 缺 armed 门')

print('== J. 阳光胆小菇长大后三发 ==')
chk('PlantScaredySunShroom' in BP and 'volley = 3;' in BP, '缺阳光胆小菇满级三发')

print('v380 check: %d passed, %d failed' % (ok, fail))
sys.exit(0 if fail == 0 else 1)
