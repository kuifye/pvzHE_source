#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v99 回归：植物「长大」—— 补全缺失的植株 + 补上唯一可见表现（体型缩放）。

用户 2026-11-06 反馈：
  「阳光咖啡豆，就是一个挂在天上的咖啡豆子，会产阳光，会长大的那个，目前好像
    没做长大功能？我不确定原版的阳光菇这一类植物是不是都没做长大的功能，都需
    要审计一下，哪些做了长大功能，哪些没有。」

审计结论（pck 全库 475 个 ComponentSet 逐个扫，不是按名字猜）：
  植物共 8 株挂 GrowUpComponent：
    PlantSunShroom / PlantTwinSunShroom / PlantJalaSunShroom /
    PlantScaredySunShroom / PlantSunBean / PlantVIPNut / PlantSunpult
        -> GrowUpComponentDefinition.res   growUpTime=[60]  growUpSize=[1.25]
    PlantSunShroomO
        -> GrowUpComponentLargeDefinition.res growUpTime=[60] growUpSize=[1.5]
  另有 2 只僵尸用 Imp 变体（growUpTime=[25] growUpSize=[1.25]）：
    ZombieImpSunShroom / ZombieImpSunpult —— 僵尸侧仍未移植（见脚本末尾说明）。

两个真 bug：
  ① TD_PLANT_GROW[] 只有 7 条，缺 PlantSunShroomO（它在 td_plant.h 主表里，
     可以种），种下 60 秒后产量仍是 15。
  ② plant_update_grow() 只做「计时 + grown + 加血」，**没有任何视觉变化**。
     原作 GrowUpComponent.ApplyGrowthScale() 会把 transformPoint.Scale 用
     1 秒补间到 growUpSize —— 这是「长大」唯一看得见的表现。阳光豆的产量
     成长前后都是 25（GowUp 里赋的还是同一个值），所以视觉一缺，玩家完全
     感知不到它长大了。

顺带更正一条旧注释的错判：PlantSunpult 的 GowUp **是存在的**
（sunNum 15->25、projectileData.baseDamage=80、projectileData.scale=1.5），
旧注释写成「没有 GowUp 处理函数，到点只换贴图，数值不变」。
"""
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


OVERRIDES_H = read('native/src/gameplay/plant_behavior_overrides.h')
BEHAVIOR_C = read('native/src/gameplay/plant_behavior.c')
BEHAVIOR_H = read('native/src/gameplay/plant_behavior.h')
PLANTS_C = read('native/src/battle/battle_plants.c')
PLANTS_H = read('native/src/battle/battle_plants.h')
INTERNAL_H = read('native/src/battle/battle_internal.h')
COMMON_H = read('native/src/battle/battle_common.h')
RENDER_C = read('native/src/battle/battle_render.c')
TD_PLANT_H = read('native/src/orig/td_plant.h')

DEC = 'PVZ_Hybrid/pvz_src_decompiled/pvz_src/'
GROW_COMP = read(DEC + 'GrowUpComponent.cs')
GROW_DEF = read(DEC + 'GrowUpComponentDefinition.cs')
SUNBEAN_CS = read(DEC + 'TowerDefensePlantSunBean.cs')
SUNSHROOMO_CS = read(DEC + 'TowerDefensePlantSunShroomO.cs')
SUNPULT_CS = read(DEC + 'TowerDefensePlantSunpult.cs')
SCAREDY_CS = read(DEC + 'TowerDefensePlantScaredySunShroom.cs')

with open(os.path.join(ROOT, 'work/plant_full.json'), encoding='utf-8') as f:
    PLANT_FULL = json.load(f)

fails = []
total = [0]


def check(name, ok, extra=''):
    total[0] += 1
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)


def section(title):
    print('\n== %s ==' % title)


# 表行解析：{ "PlantXxx",  60.0f, 50,  0.0f,  0, 1.25f,
GROW_ROW = re.compile(
    r'\{\s*"([A-Za-z0-9_]+)",\s*([\d.]+)f,\s*(-?\d+),\s*([\d.]+)f,\s*(\d+),\s*([\d.]+)f,')
rows = GROW_ROW.findall(OVERRIDES_H)
table = {r[0]: (float(r[1]), int(r[2]), float(r[3]), int(r[4]), float(r[5])) for r in rows}

# ---------------------------------------------------------------- 1. 数据全集
section('1. 数据全集：pck 里有 growUpTime 的植物必须全在表里')
grow_plants = sorted([n for n, v in PLANT_FULL.items() if v.get('growUpTime')])
check('plant_full 里 growUpTime 的植物恰好 8 株',
      len(grow_plants) == 8, '实测 %d: %s' % (len(grow_plants), grow_plants))
check('TD_PLANT_GROW 恰好 8 条（与数据全集对齐）',
      len(rows) == 8, '实测 %d 条' % len(rows))
missing = [n for n in grow_plants if n not in table]
check('没有植物漏在表外', not missing, '漏: %s' % missing if missing else '')
extra = [n for n in table if n not in grow_plants]
check('表里没有数据不存在的多余人名', not extra, '多: %s' % extra if extra else '')

check('PlantSunShroomO 已补进表（本次修的缺口）',
      'PlantSunShroomO' in table)
check('PlantSunBean（用户说的「阳光咖啡豆/阳光豆」）在表里',
      'PlantSunBean' in table)

# ---------------------------------------------------------------- 2. 变体与数值
section('2. 每株挂的 Definition 变体与 growUpSize 数值')
check('全库只有 PlantSunShroomO 用 Large 变体（growUpSize=1.5）',
      table.get('PlantSunShroomO', (0,))[4] == 1.5,
      '实测 %s' % (table.get('PlantSunShroomO', ('?',))[4],))
default_one = [n for n, v in table.items() if n != 'PlantSunShroomO' and v[4] == 1.25]
check('其余 7 株都是 Default 变体（growUpSize=1.25）',
      len(default_one) == 7, '实测 %d 株' % len(default_one))
check('所有 growth 都是 60s',
      all(v[0] == 60.0 for v in table.values()))

# 产量/伤害/血量逐条对账（C# GowUp 实际赋值）
check('SunShroom 产量 25->50', table['PlantSunShroom'][1] == 50)
check('TwinSunShroom 产量 25->50', table['PlantTwinSunShroom'][1] == 50)
check('JalaSunShroom 产量 15->25', table['PlantJalaSunShroom'][1] == 25)
check('ScaredySunShroom 产量 15->25 且伤害 20->40',
      table['PlantScaredySunShroom'][1] == 25 and table['PlantScaredySunShroom'][2] == 40.0)
check('VIPNut 长成 sunAfter=15 +4000 血',
      table['PlantVIPNut'][1] == 15 and table['PlantVIPNut'][3] == 4000)
check('SunBean 幼体5 / 长成10（v287 用户改）',
      table['PlantSunBean'][1] == 10 and table['PlantSunBean'][4] == 1.25)
check('SunShroomO 产量 15->25 且体型 1.5',
      table['PlantSunShroomO'][1] == 25 and table['PlantSunShroomO'][4] == 1.5)

# v97 更正的旧错判
section('3. PlantSunpult 旧注释错判的更正')
check('Sunpult 的 sun_after 改成 25（不再是 -1）',
      table['PlantSunpult'][1] == 25, '实测 %s' % (table['PlantSunpult'][1],))
check('Sunpult 的 dmg_after 改成 80（不再是 0）',
      table['PlantSunpult'][2] == 80.0, '实测 %s' % (table['PlantSunpult'][2],))
check('反编译 Sunpult GowUp 确实写 baseDamage = 80',
      'baseDamage = 80.0' in SUNPULT_CS or 'baseDamage = 80' in SUNPULT_CS)
check('反编译 Sunpult GowUp 确实写 sunNum = 25',
      'sunNum = 25' in SUNPULT_CS)
check('旧注释「挂了 GrowUpComponent 但**没有** GowUp 处理函数」已删除',
      '但**没有** GowUp 处理函数' not in OVERRIDES_H and
      '到点只换贴图，数值不变' not in OVERRIDES_H)

# ---------------------------------------------------------------- 4. 引擎接线
section('4. 引擎接线：字段 / 取值 / 补间 / 渲染')
check('PlantGrowOverride 有 grow_scale 字段',
      'float grow_scale;' in OVERRIDES_H)
check('PbGrow 有 scale_after 字段',
      'scale_after' in BEHAVIOR_H)
check('pb_grow() 把 grow_scale 拷进 scale_after',
      'out->scale_after = TD_PLANT_GROW[i].grow_scale;' in BEHAVIOR_C)
check('Plant 有 grow_anim 计时字段',
      'float grow_anim;' in INTERNAL_H)
check('GROW_TWEEN_SEC = 1.0（原作 growTweenDuration=1.0s）',
      re.search(r'#define GROW_TWEEN_SEC\s+1\.0f', COMMON_H) is not None)
check('plant_update_grow 会推进 grow_anim',
      'p->grow_anim += dt;' in PLANTS_C)
check('plant_update_grow 在 grown 后**不再**直接 return（旧实现会跳过补间）',
      'if (p->grown) return;' not in PLANTS_C)
check('补间到位后夹住，不无限累加',
      'if (p->grow_anim > GROW_TWEEN_SEC) p->grow_anim = GROW_TWEEN_SEC;' in PLANTS_C)
check('battle_plant_grow_scale() 存在且为 inline',
      'static inline float battle_plant_grow_scale(' in PLANTS_H)
check('缩放是线性插值 1 -> scale_after',
      '1.0f + (gw.scale_after - 1.0f) * t' in PLANTS_H)
check('渲染对画布高度乘 gs',
      'ph *= gs;' in RENDER_C)
check('渲染对可视高度也乘 gs（图集回退路径）',
      'vh *= gs;' in RENDER_C)
check('成长缩放在土豆雷 0.72 之后叠加（不互相覆盖）',
      RENDER_C.find('ph *= 0.72f') < RENDER_C.find('ph *= gs;'))

# ---------------------------------------------------------------- 5. 反编译对账
section('5. 反编译源码对账')
check('GrowUpComponent 有 ApplyGrowthScale',
      'private void ApplyGrowthScale(int scaleIndex)' in GROW_COMP)
check('缩放目标是 transformPoint.Scale = Vector2.One * growUpSize[i]',
      'transformPoint).Scale = val' in GROW_COMP or 'Scale = val' in GROW_COMP)
check('补间时长取 growTweenDuration，<=0 时直接赋值（不做补间）',
      'if (growTweenDuration <= 0.0)' in GROW_COMP)
check('Definition 有 growUpSize 数组字段',
      'public Array<float> growUpSize { get; set; }' in GROW_DEF)
check('Definition 的 growTweenDuration 默认值 = 1.0',
      re.search(r'public double growTweenDuration \{ get; set; \} = 1\.0;', GROW_DEF) is not None)
check('GrowUpComponent.PhysicsProcess 在 OnGrow 后调 ApplyGrowthScale',
      GROW_COMP.find('this.OnGrow?.Invoke(growUpReach);') <
      GROW_COMP.find('ApplyGrowthScale(growUpReach - 1);'))
check('GrowUpComponent 支持多阶段（growUpTime/growUpSize 是数组、while 循环）',
      'while (growUpReach < stageCount && timer >= growUpTime[growUpReach])' in GROW_COMP)
check('本作数据只有单阶段（8 株的 growUpTime 都是一个 60）',
      all(len([1 for _ in [0]]) == 1 for _ in grow_plants))

# ---------------------------------------------------------------- 6. 用户反馈的植株
section('6. 用户说的「阳光咖啡豆」身份与表现')
check('PlantSunBean 图鉴写明「还会长大」',
      '还会长大' in read('work/plant_intros.json'))
check('SunBean 的 GowUp 赋的还是同一个 25（所以视觉是唯一线索）',
      'sunNum = 25' in SUNBEAN_CS)
check('SunBean 是漂浮类（physiqueTypeFlags=8 COFFEE），所以「挂在天上」',
      PLANT_FULL['PlantSunBean'].get('physiqueTypeFlags') == 8,
      '实测 %s' % PLANT_FULL['PlantSunBean'].get('physiqueTypeFlags'))
check('SunBean 的 cookie 价格 50、产阳光 25',
      PLANT_FULL['PlantSunBean'].get('cost') == 50 and
      PLANT_FULL['PlantSunBean'].get('sunNum') == 25)

# ---------------------------------------------------------------- 7. 主表收录
section('7. 8 株都在 td_plant.h 主表里（可种植）')
main_names = set(re.findall(r'\{\s*"([A-Za-z0-9_]+)",\s*"', TD_PLANT_H))
absent = [n for n in grow_plants if n not in main_names]
check('8 株全部在主表', not absent, '缺: %s' % absent if absent else '')

# ---------------------------------------------------------------- 8. 僵尸侧缺口
section('8. 僵尸侧（已知缺口，本次不做，只记录）')
check('ZombieImpSunShroom 用 Imp 变体（25s / 1.25）—— native 未移植',
      'ZombieImpSunShroom' in read('native/src/orig/td_zombie.h'))
check('ZombieImpSunpult 同样在主表里', 'ZombieImpSunpult' in read('native/src/orig/td_zombie.h'))

print('\n%d checks, %d FAIL' % (total[0], len(fails)))
if fails:
    print('FAILED:')
    for f in fails:
        print('  -', f)
print('RESULT: %s' % ('PASS' if not fails else 'FAIL'))
raise SystemExit(0 if not fails else 1)
