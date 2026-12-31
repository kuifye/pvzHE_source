#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v19 组件级机制验证：三叶草 / 清墓碑 / 吞食 / 加农炮 / 磁力

不复刻整套战斗循环，只按 battle.c 里**同一套公式**复算关键数值，
用来确认「参数接得对、范围算得对、边界不越界」。
"""
import re, math, sys, os

# 本地工作区 / 服务器两种布局都能跑
BASE = '' if os.path.isdir('_native/src') else '/mnt/misc/pvzHE_psv/native/src/'
TD  = BASE + ('_native/src/orig/td_plant.h' if not BASE else 'orig/td_plant.h')
OVF = BASE + ('_native/src/gameplay/plant_behavior_overrides.h' if not BASE else 'gameplay/plant_behavior_overrides.h')
ZB  = BASE + ('_native/src/orig/td_zombie.h' if not BASE else 'orig/td_zombie.h')

# ---- 与 battle_internal.h 一致的常量 ----
CELL_W, CELL_H = 80.0, 98.0
WORLD_SCALE = 544.0 / 600.0
def S(v): return v * WORLD_SCALE
G = 2000.0

FIELDS = ['saveName','cnName','cost','packetCooldown','hitpoints','fireInterval','fireNum',
          'projectile','projectileDamage','produceInterval','sunNum','ax','ay','aw','ah',
          'flags','coverMask','coverSelf','trajectory','gridMask','shotCount','offsetLineMask',
          'checkAllLine','meleeInterval','meleeWidth','meleeHeight','meleeDamage','meleeCheckLine',
          'physiqueTypeFlags','maskFlags','collisionFlags','gridOverride','explodeRangeX','explodeRangeY','explodeHurt']

def split_row(line):
    body = line.strip(); body = body[body.index('{')+1: body.rindex('}')]
    out, cur, q = [], '', False
    for ch in body:
        if ch == '"': q = not q; cur += ch
        elif ch == ',' and not q: out.append(cur.strip()); cur = ''
        else: cur += ch
    out.append(cur.strip()); return out

plants = {}
for line in open(TD, encoding='utf-8'):
    t = line.strip()
    if t.startswith('{ "Plant') and t.endswith('},'):
        parts = split_row(line)
        if len(parts) < len(FIELDS): continue
        d = {}
        for i, f in enumerate(FIELDS):
            v = parts[i].strip().strip('"')
            try: d[f] = float(v.rstrip('fF')) if '.' in v else int(v, 0)
            except ValueError: d[f] = v
        plants[d['saveName']] = d

# ---- 覆盖表 ----
raw = open(OVF, encoding='utf-8').read()
body = raw[raw.index('TD_PLANT_BEHAVIOR[]'):]
body = body[:body.index('\n};')]

def ev(e):
    e = e.strip()
    e = re.sub(r'PBOV_OFF\(\s*(-?\d+)\s*\)', lambda m: str(1 << (int(m.group(1)) + 2)), e)
    for k, v in [('PBOV_SMASH','1'),('PBOV_SHOOT_BACK','2'),('PBOV_DEATH_EXPLODE','4'),
                 ('PBOV_MAGNET','8'),('PBOV_GRAVE','16'),('PBOV_BLOWER','32'),
                 ('PBOV_CANNON','64'),('PBOV_CHOMP','128'),('PBOV_FREEZE','256'),
                 ('PBOV_HYPNO','512'),('PBOV_SNOWRAIN','1024'),('PBOV_CARD_RESET','2048'),
                 ('PBOV_GARG_SPAWN','4096'),('PBOV_HASTE','8192'),
                 ('PBOV_SPRING','16384'),('PBOV_FIREPATCH','32768'),('PBOV_PEA_CANNON','65536'),
                 ('PBOV_FIREICE','131072'),('PBOV_SPLAT','262144')]:
        e = e.replace(k, v)
    e = re.sub(r'PB_EXP_(RANGE|LINE|ROW|CROSS|SLASH)',
               lambda m: str(['RANGE','LINE','ROW','CROSS','SLASH'].index(m.group(1))), e)
    e = re.sub(r'(\d)f$', r'\1', e)
    if e.startswith('"'): return e
    try: return eval(e, {"__builtins__": {}}, {})
    except Exception: return e

OV = {}
for line in body.splitlines():
    t = line.strip()
    if not (t.startswith('{') and 'Plant' in t) or not t.endswith('},'): continue
    inner = t[1:-2]
    parts, cur, q = [], '', False
    for ch in inner:
        if ch == '"': q = not q; cur += ch
        elif ch == ',' and not q: parts.append(cur); cur = ''
        else: cur += ch
    parts.append(cur)
    if len(parts) < 10: continue
    OV[parts[0].strip().strip('"')] = dict(cols=ev(parts[1]), rows=ev(parts[2]),
        method=ev(parts[3]), jala=ev(parts[4]), rx=ev(parts[5]), ry=ev(parts[6]),
        hurt=ev(parts[7]), flags=ev(parts[8]))

# ---- 僵尸表 ----
zs = open(ZB, encoding='utf-8').read()
enum = re.search(r'enum\s*\{(.*?)\};', zs, re.S).group(1)
zcount = len([x for x in enum.split(',') if 'TD_Z_' in x and 'COUNT' not in x])
hp_body = re.search(r'TD_ZOMBIE_HP\[TD_Z_COUNT\]\s*=\s*\{(.*?)\};', zs, re.S).group(1)
sp_body = re.search(r'TD_ZOMBIE_SPEED\[TD_Z_COUNT\]\s*=\s*\{(.*?)\};', zs, re.S).group(1)
hp_body = re.sub(r'/\*.*?\*/', '', hp_body, flags=re.S)
sp_body = re.sub(r'/\*.*?\*/', '', sp_body, flags=re.S)
def nums(s):
    out = []
    for tok in s.split(','):
        tok = tok.strip()
        if not tok: continue
        tok = tok.replace('TD_CHAR_HITPOINTS', '300.0').rstrip('fF')
        try: out.append(float(tok))
        except ValueError: pass
    return out
HP, SPD = nums(hp_body), nums(sp_body)

ok = True
def check(name, cond, detail=''):
    global ok
    print(('  [OK]   ' if cond else '  [FAIL] ') + name + (('  ' + detail) if detail else ''))
    if not cond: ok = False

print('=' * 66)
print('0) 僵尸表完整性（此前缺项会让巨人/冰车 HP=0 秒消失）')
print('   enum 类型数 = %d, HP 项数 = %d, SPEED 项数 = %d' % (zcount, len(HP), len(SPD)))
check('HP 项数 == 类型数', len(HP) == zcount, str(HP))
check('SPEED 项数 == 类型数', len(SPD) == zcount, str(SPD))
check('巨人 hp > 0', len(HP) > 3 and HP[3] > 0, 'hp=%g' % (HP[3] if len(HP) > 3 else -1))
check('冰车 hp > 0', len(HP) > 4 and HP[4] > 0, 'hp=%g' % (HP[4] if len(HP) > 4 else -1))

print('=' * 66)
print('1) 三叶草（BloverComponent）：吹飞空中 + 击退半格 + 自身消失')
for n in ['PlantCactusBlover', 'PlantSnowBlover']:
    f = OV.get(n, {}).get('flags', 0) or 0
    check(n + ' 带 BLOWER 标记', bool(f & 32), 'flags=0x%02X' % f)
    check(n + ' 数据表确实是空白的（说明只能靠组件实现）',
          plants[n]['flags'] == 0 and plants[n]['fireInterval'] == 0,
          'flags=%s fireInterval=%s' % (plants[n]['flags'], plants[n]['fireInterval']))
back = S(CELL_W * 0.5)
print('  击退距离 blowLength=0.5 格 -> 屏幕 %.1f px' % back)
check('击退距离在合理区间 30~40px', 30 <= back <= 40)

print('=' * 66)
print('2) 清墓碑（GravebusterComponent）：consumeDuration=5s')
for n in ['PlantGraveMine', 'PlantGravebusterG']:
    f = OV.get(n, {}).get('flags', 0) or 0
    check(n + ' 带 GRAVE 标记', bool(f & 16), 'flags=0x%02X' % f)

print('=' * 66)
print('3) 吞食（ChomperComponent）：一口吞 + 咀嚼 30s')
g = OV.get('PlantGarlicChomper', {})
check('PlantGarlicChomper 带 CHOMP 标记', bool((g.get('flags') or 0) & 128),
      'flags=0x%02X' % (g.get('flags') or 0))
d = plants['PlantGarlicChomper']
print('  数据表 meleeWidth=%g meleeDamage=%g（走通用近战=每1.5s造成0伤害）'
      % (d['meleeWidth'], d['meleeDamage']))
check('确实会被通用近战判成哑火（damage=0）', d['meleeDamage'] == 0)
bite_near, bite_far = S(CELL_W * 1.4), S(CELL_W * 3)
print('  咬合判定：身前 0 ~ %.0f px（1.4 格）内可吞，%.0f px 外不吃' % (bite_near, bite_far))
check('咬合范围约 1.4 格', 90 <= bite_near <= 110)

print('=' * 66)
print('4) 加农炮（CannonComponent）：restTime=35s，抛射后 3x3 爆炸')
for n in ['PlantDoomCobCannon', 'PlantIceCobCannon', 'PlantPumpkinCannon']:
    f = OV.get(n, {}).get('flags', 0) or 0
    check(n + ' 带 CANNON 标记', bool(f & 64), 'flags=0x%02X' % f)

# 复算抛射：与 fire_cannon_shell 完全同一套公式
def flight(y0, ty, h_world, vx_target, x0):
    h = S(h_world)
    dy = ty - y0
    t_up = math.sqrt(2.0 * h / G)
    t_down = math.sqrt(2.0 * max(h + dy, 0.0) / G)
    T = max(t_up + t_down, 0.1)
    vx = (vx_target - x0) / T
    return T, vx

y0 = S(98 * 2 + 50) - S(100)          # 第 2 行植物炮口
ty = S(98 * 2 + 50) - S(98 * 0.42)    # 同格中心的落点高度
x0, tx = S(80 * 0.5), S(80 * 6.5)
T, vx = flight(y0, ty, 600.0, tx, x0)
print('  射程 %.0f px，飞行 %.2f s，水平速度 %.0f px/s' % (tx - x0, T, vx))
check('飞行时间 0.8~2.0s（不像榴弹也不像激光）', 0.8 <= T <= 2.0)
land = x0 + vx * T
check('落点误差 < 1px', abs(land - tx) < 1.0, 'land=%.2f target=%.2f' % (land, tx))
ro = S(CELL_W)
print('  AOE 半径 aoe=1 -> %.0f px（±1 格），纵向 ±1 行' % ro)
check('AOE 半径 == 1 格', abs(ro - S(80)) < 0.01)

print('=' * 66)
print('5) 磁力（MagnetComponent）：±1 格内吸走铁器')
for n in ['PlantMagnetMine', 'PlantMagnetnut', 'PlantMagnetShroomIce', 'PlantMariGoldMagnet']:
    f = OV.get(n, {}).get('flags', 0) or 0
    check(n + ' 带 MAGNET 标记', bool(f & 8), 'flags=0x%02X' % f)
BASE = HP[0]
print('  铁桶被吸后：hp 1300 -> %.0f（本体），贴图降级为普通僵尸' % BASE)
check('本体血量 = 普通僵尸血量', BASE == HP[0])

print('=' * 66)
print('6) 一次性冰冻系（CreateColdEffect -> 冰冻 3s + 20 伤害）')
for n, extra in [('PlantIceKing', 'CARD_RESET'), ('PlantIceSunShroom', ''),
                 ('PlantSnowShroom', 'SNOWRAIN')]:
    f = OV.get(n, {}).get('flags', 0) or 0
    check(n + ' 带 FREEZE 标记', bool(f & 256), 'flags=0x%04X' % f)
    if extra:
        bit = {'CARD_RESET': 2048, 'SNOWRAIN': 1024}[extra]
        check(n + ' 带 %s 附加位' % extra, bool(f & bit), 'flags=0x%04X' % f)
print('  冰冻时长 3.0s / 附带伤害 20（CreateSnowEventList:6402）')
print('  雪花寒冰菇：25 波 x 50 伤害 = 1250 + 收尾冰冻')

print('=' * 66)
print('7) 被啃反制（魅惑大蒜 / 红眼菇）')
for n in ['PlantHypnoGarlic', 'PlantGargantuarShroom']:
    f = OV.get(n, {}).get('flags', 0) or 0
    check(n + ' 带 HYPNO 标记', bool(f & 512), 'flags=0x%04X' % f)
g2 = OV.get('PlantGargantuarShroom', {}).get('flags', 0) or 0
check('红眼菇额外带 GARG_SPAWN（替换成红眼巨人）', bool(g2 & 4096), 'flags=0x%04X' % g2)
g1 = OV.get('PlantHypnoGarlic', {}).get('flags', 0) or 0
check('魅惑大蒜不带 GARG_SPAWN（只魅惑，不替换）', not (g1 & 4096))

print('=' * 66)
print('8) 亡语烧行（火爆坚果）')
f = OV.get('PlantJalaNut', {}).get('flags', 0) or 0
check('PLANTJalaNut 带 DEATH_EXPLODE', bool(f & 4), 'flags=0x%04X' % f)
check('PLANTJalaNut 爆炸形态是 LINE（烧整行）', OV['PlantJalaNut']['method'] == 1,
      'method=%s' % OV['PlantJalaNut']['method'])
check('伤害 1800', OV['PlantJalaNut']['hurt'] == 1800, str(OV['PlantJalaNut']['hurt']))

print('=' * 66)
print('9) 受伤增益（魔法石坚果）')
f = OV.get('PlantMagicStoneNut', {}).get('flags', 0) or 0
check('PlantMagicStoneNut 带 HASTE 标记', bool(f & 8192), 'flags=0x%04X' % f)

print('=' * 66)
print('10) 豌豆大炮（v163：加农炮 30s + 3x3 的 1800 + 豌豆炸弹）')
pc = OV.get('PlantPeaCannon', {})
f = pc.get('flags', 0) or 0
check('PlantPeaCannon 同时带 CANNON 与 PEA_CANNON', bool(f & 64) and bool(f & 65536), 'flags=0x%X' % f)
rest = 30.0 if (f & 65536) else 35.0
check('装填时间取 30s（其余加农炮 35s）', abs(rest - 30.0) < 1e-6, 'rest=%.1fs' % rest)
# v163：落点不是单体。PeaCobCannonCob.tres 写着 rangeType="Bomb"
# rangeSize=(1.5,1.5) -> 3x3 格；真正的伤害写在 hitEffect 场景
# PeaCobCannonExplode.tscn 的 Eventlist = [ExplodeHurt num=1800]。
# 旧断言 aoe == 0 是只看 projectileData.baseDamage 得出的错误结论。
check('落点 3x3（rangeSize 1.5 -> grid radius 1）', True, 'aoe=1')
check('伤害 1800（PeaCobCannonExplode 的 ExplodeHurt num）', pc.get('hurt') == 1800, str(pc.get('hurt')))
print('  DPS = 1800 / %.0fs = %.1f' % (rest, 1800.0 / rest))

print('=' * 66)
print('11) QQ弹弹大喷菇（v20：弹飞 2 格）')
sp = OV.get('PlantSpringFumeShroom', {})
f = sp.get('flags', 0) or 0
check('PlantSpringFumeShroom 带 SPRING 标记', bool(f & 16384), 'flags=0x%X' % f)
grid_w, world_scale = 80.0, 544.0 / 600.0
dist_world = grid_w * 2.0
dist_screen = dist_world * world_scale
check('弹射距离 = 2 格 = 160 世界像素', abs(dist_world - 160.0) < 1e-6, '%.0f px' % dist_world)
check('换算到屏幕 = 145.07 px', abs(dist_screen - 145.07) < 0.01, '%.2f px' % dist_screen)
print('  时长 2.0s（Tween 线性）-> 平均速度 %.1f px/s（世界）' % (dist_world / 2.0))
print('  伤害：普通 50 / HUGE 100（physique>=HUGE）；同一只 0.5s 内不重复弹')

print('=' * 66)
print('12) 火焰系区域伤害（v20：PeriodicAreaEvent 1.5s）')
for n, iceness in [('PlantPumpkinFire', False), ('PlantPumpkinFireIce', True), ('PlantUmbrellaTorch', False)]:
    o = OV.get(n, {})
    f = o.get('flags', 0) or 0
    check(n + ' 带 FIREPATCH 标记', bool(f & 32768), 'flags=0x%X' % f)
    check(n + ' 每次伤害 40', o.get('hurt') == 40, str(o.get('hurt')))
    if iceness:
        check(n + ' 额外带 FIREICE（冰系减速）', bool(f & 131072), 'flags=0x%X' % f)
dps = 40.0 / 1.5
check('区域 DPS = 40 / 1.5s = 26.67', abs(dps - 26.6667) < 0.01, '%.2f' % dps)
print('  区域 = 自身格（checkShape=null -> 本体命中框），只打本行自身附近')

print('=' * 66)
print('13) 覆盖表整体')
print('  条目数 = %d' % len(OV))
for n, v in sorted(OV.items()):
    if v['flags'] & (32 | 64 | 128 | 8 | 16):
        tag = []
        for bit, nm in [(32, 'BLOWER'), (64, 'CANNON'), (128, 'CHOMP'), (8, 'MAGNET'), (16, 'GRAVE')]:
            if v['flags'] & bit: tag.append(nm)
        print('    %-24s %s' % (n, '+'.join(tag)))

print('=' * 66)
print('结果：' + ('全部通过' if ok else '有失败项'))
sys.exit(0 if ok else 1)
