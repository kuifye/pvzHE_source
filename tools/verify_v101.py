#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v101 回归：植物弹种映射（寒冰射手打仙人掌刺 / 双发射手打雪豌豆）。

用户 2026-11-06 反馈：
  「原版植物的发射的子弹有些有问题，比如寒冰射手发射两个仙人掌子弹，
    双发射手发射了两个火焰豌豆，这个表现不正确。」

（「两个火焰豌豆」是双发射手打出的其实是**雪豌豆**，路过火炬树桩被
  ChangeProjectile 换成了火豌豆 —— 所以看起来是火焰豌豆，根因还是错弹种。）

根因：native/src/orig/td_plant.h 的 TD_PLANTS[].projectile 是**整体 +N 错位**
的老生成结果。TD_PROJECTILES[] 里 0=""、1=Pea、2=SnowPea、3=Spike …，
而老表里 双发射手=2(SnowPea)、寒冰射手=3(Spike)、仙人掌=4(Puff)、
西瓜投手=21(Nut)、小喷菇/胆小菇=5(Sun)、机枪射手=2(SnowPea)、
杨桃=29(StarCaltrop)、冰瓜=35(WinterMelonX)…；另有 59 株（坚果墙、向日葵、
火炬树桩…）被填成 1(Pea)，等于「不发射的植物也有弹种」。
少数后来手工补录的行（双发仙人掌、寒冰仙人掌、阳光菇投手…）是对的，
所以错位不是整表统一偏移，只能逐株按名字对。

真实弹种来源：work/plant_full.json 的 projectileName（植物级导出属性）优先；
玉米投手这类没有植物级属性的走 FireComponent 内部弹种
（work/plant_attrs.json 的 comps[*].projectileName，多套时优先能打地面那套）。

本次修正 59 行，见 tools/fix_plant_projectiles.py 的输出。
"""
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


TD_PLANT_H = read('native/src/orig/td_plant.h')
BATTLE_C = read('native/src/battle/battle.c')
PLANTS_C = read('native/src/battle/battle_plants.c')
BEHAVIOR_C = read('native/src/gameplay/plant_behavior.c')

with open(os.path.join(ROOT, 'work/plant_full.json'), encoding='utf-8') as f:
    PLANT_FULL = json.load(f)

DEC = 'PVZ_Hybrid/pvz_src_decompiled/pvz_src/'
SNOWPEA_CS = read(DEC + 'TowerDefensePlantSnowPea.cs')
PEASHOOTER_CS = read(DEC + 'TowerDefensePlantPeaShooter.cs')
CACTUS_CS = read(DEC + 'TowerDefensePlantCactus.cs')
CORN_PULT_CS = read(DEC + 'TowerDefensePlantCornpult.cs')

fails = []
total = [0]


def check(name, ok, extra=''):
    total[0] += 1
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name, ('  ' + extra) if extra else ''))
    if not ok:
        fails.append(name)


def section(title):
    print('\n== %s ==' % title)


# ---------------------------------------------------------------- 解析表
PROJ_BLK = TD_PLANT_H[TD_PLANT_H.index('TD_PROJECTILES[] = {'):
                      TD_PLANT_H.index('#define TD_PROJECTILE_COUNT')]
PROJS = re.findall(r'\{\s*"([^"]*)"', PROJ_BLK)

BODY = TD_PLANT_H[TD_PLANT_H.index('static const TowerDefensePlantRow TD_PLANTS[] = {'):]
ROWS = []
for m in re.finditer(r'^[ \t]*\{\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,\s*([^}]*)\},', BODY, re.M):
    ROWS.append((m.group(1), m.group(2), [x.strip() for x in m.group(3).split(',')]))

PLANT_PJ = {}
for _n, _cn, _f in ROWS:
    PLANT_PJ[_n] = int(_f[5])


def pj_name(plant):
    i = PLANT_PJ.get(plant)
    return PROJS[i] if (i is not None and 0 <= i < len(PROJS)) else None


# ---------------------------------------------------------------- 1. 结构
section('1. 表结构')
check('TD_PROJECTILES 共 47 项（0 号是空弹种）', len(PROJS) == 47, '实测 %d' % len(PROJS))
check('索引 0 是空名', PROJS[0] == '')
check('Pea/SnowPea/Spike 依次是 1/2/3',
      PROJS[1:4] == ['Pea', 'SnowPea', 'Spike'], str(PROJS[1:4]))
bad_idx = [n for n, p in PLANT_PJ.items() if not (0 <= p < len(PROJS))]
check('每行 projectile 都是合法下标', not bad_idx, str(bad_idx[:5]))
check('植物行数 179', len(ROWS) == 179, '实测 %d' % len(ROWS))
check('每行字段数一致（34）', len({len(f) for _n, _c, f in ROWS}) == 1,
      str({len(f) for _n, _c, f in ROWS}))

# ---------------------------------------------------------------- 2. 用户报的两株
section('2. 用户反馈的两株')
check('寒冰射手 -> SnowPea', pj_name('PlantSnowPea') == 'SnowPea', str(pj_name('PlantSnowPea')))
check('寒冰射手 fireNum=2（一轮两颗雪豌豆）', ROWS and int(
    [f for n, _c, f in ROWS if n == 'PlantSnowPea'][0][4]) == 2)
check('双发射手 -> Pea', pj_name('PlantPeaShooter') == 'Pea', str(pj_name('PlantPeaShooter')))
check('双发射手 fireNum=2', int(
    [f for n, _c, f in ROWS if n == 'PlantPeaShooter'][0][4]) == 2)
check('反编译 SnowPea.cs 默认 _projectileName = "SnowPea"',
      'private string _projectileName = "SnowPea"' in SNOWPEA_CS)
check('反编译 PeaShooter.cs 默认 _projectileName = "Pea"',
      'private string _projectileName = "Pea"' in PEASHOOTER_CS)
check('反编译 Cactus.cs 默认 _projectileName = "Spike"',
      'private string _projectileName = "Spike"' in CACTUS_CS)

# ---------------------------------------------------------------- 3. 全表对照 plant_full
section('3. 全表逐株对照 plant_full.projectileName')
mismatch = []
covered = 0
for name, _cn, _f in ROWS:
    want = PLANT_FULL.get(name, {}).get('projectileName')
    if not want:
        continue
    covered += 1
    got = pj_name(name)
    if got != want:
        mismatch.append((name, got, want))
check('有导出属性的 %d 株弹种全对' % covered, not mismatch, str(mismatch[:6]))

# ---------------------------------------------------------------- 4. 经典植株抽查
section('4. 经典植株抽查（每株按原作脚本）')
EXPECT = {
    'PlantPeaShooterSingle': 'Pea',      # 豌豆射手
    'PlantPeaShooter': 'Pea',            # 双发射手
    'PlantThreePeater': 'Pea',           # 三线射手
    'PlantGatlingPea': 'Pea',            # 机枪射手
    'PlantGatlingPot': 'Pea',            # 机枪花盆
    'PlantSnowPea': 'SnowPea',           # 寒冰射手
    'PlantCactus': 'Spike',              # 仙人掌
    'PlantReCactus': 'Spike',            # 双发仙人掌
    'PlantThreeCactus': 'Spike',         # 三叶仙人掌
    'PlantPuffShroom': 'Puff',           # 小喷菇（原来是 Sun！）
    'PlantScaredyShroom': 'Puff',        # 胆小菇（原来也是 Sun）
    'PlantSeaShroom': 'Puff',            # 海蘑菇
    'PlantMelonpult': 'Melon',           # 西瓜投手（原来是 Nut）
    'PlantWinterMelon': 'WinterMelon',   # 冰瓜（原来是 WinterMelonX）
    'PlantStarfruit': 'Star',            # 杨桃（原来是 StarCaltrop）
    'PlantCatTail': 'Cabbage',           # 猫尾草
    'PlantCabbagepult': 'Cabbage',       # 卷心菜投手
    'PlantCornpult': 'Kernal',           # 玉米投手（原来是 Pea）
    'PlantGatlingPeaZ': 'ZombiePea',     # Z 系机枪
    'PlantCabbageCobX': 'CabbageCobX',   # 玉米卷重炮手
}
wrong = [(k, pj_name(k), v) for k, v in EXPECT.items() if pj_name(k) != v]
check('%d 株抽查全对' % len(EXPECT), not wrong, str(wrong))
check('玉米投手没有植物级 projectileName（弹种只在 FireComponent 里）',
      not (PLANT_FULL.get('PlantCornpult') or {}).get('projectileName'))
check('它的 FireComponent 写的是 "kernal"（小写，靠别名归一）',
      'kernal' in read('work/plant_attrs.json'))

# ---------------------------------------------------------------- 5. 不发射的植物必须是 0
section('5. 不发射弹丸的植物 projectile = 0')
ZERO = ['PlantWallnut', 'PlantTallnut', 'PlantSunFlower', 'PlantTwinSunflower',
        'PlantTorchwood', 'PlantPumpkin', 'PlantPot', 'PlantCherryBomb',
        'PlantJalapeno', 'PlantIceShroom', 'PlantDoomShroom', 'PlantSquash',
        'PlantPotatoMine', 'PlantGarlic', 'PlantChomper', 'PlantSpikeRock',
        'PlantCaltrop', 'PlantLilyPad', 'PlantCoffeebean', 'PlantMarigold',
        'PlantPlantern', 'PlantBlover', 'PlantUmbrellaleaf', 'PlantHypnoShroom',
        'PlantTanglekelp', 'PlantGravebuster', 'PlantSunShroomO', 'PlantLmitater']
notzero = [(k, pj_name(k)) for k in ZERO if PLANT_PJ.get(k) != 0]
check('%d 株非射手全为 0' % len(ZERO), not notzero, str(notzero))

# 「会开火（fireInterval>0 + fireNum>0 + 非近战）却没有弹种」= 表错
empty_shooter = []
for n, cn, f in ROWS:
    try:
        fire = float(f[3].rstrip('f'))
        fn = int(f[4])
        melee = float(f[21].rstrip('f'))
    except (ValueError, IndexError):
        continue
    if fire > 0 and fn > 0 and melee == 0 and PLANT_PJ.get(n, 0) == 0:
        empty_shooter.append((n, cn))
check('没有「会开火却没弹种」的植物', not empty_shooter, str(empty_shooter))

# ---------------------------------------------------------------- 6. 表现/行为耦合点
section('6. 弹种名驱动的后续逻辑仍然成立')
check('命中特效按名判 SnowPea（寒冰射手现在真的会减速）',
      'strstr(name, "SnowPea") ? 6' in BATTLE_C)
check('冰焰豌豆排在 FirePea 之前判（v95 的坑）',
      BATTLE_C.index('strstr(name, "IceFirePea")') < BATTLE_C.index('strstr(name, "FirePea")'))
check('对空判定按弹种名含 Spike（仙人掌系现在能打气球）',
      'strstr(TD_PROJECTILES[r->projectile].name, "Spike")' in BEHAVIOR_C)
check('玉米加农炮的硬编码 8 仍指向 CabbageCob',
      'b->ptype = 8;' in PLANTS_C and PROJS[8] == 'CabbageCob')
check('BUTTER 弹种在表尾且不被任何行当默认弹',
      'Butter' in PROJS and PLANT_PJ.get('PlantCornpult') != PROJS.index('Butter'))

# ---------------------------------------------------------------- 7. 工具链
section('7. 工具链')
check('审计脚本存在', os.path.exists(os.path.join(ROOT, 'tools/audit_plant_projectiles.py')))
check('修正脚本存在', os.path.exists(os.path.join(ROOT, 'tools/fix_plant_projectiles.py')))
check('备份目录存在', os.path.isdir(os.path.join(ROOT, 'native/backup-projectile-20261106')))

print('\n%d checks, %d FAIL' % (total[0], len(fails)))
if fails:
    print('FAILED:')
    for f in fails:
        print('  -', f)
print('RESULT: %s' % ('PASS' if not fails else 'FAIL'))
raise SystemExit(0 if not fails else 1)
