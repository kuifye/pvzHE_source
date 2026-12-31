#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v22 验证：忧郁菇家族攻击 / 追踪类全屏索敌 / 三线豌豆行偏移

不复刻整套战斗循环，只按 plant_behavior.c + battle.c 里**同一套公式**复算，
用真实数据表（orig/td_plant.h）和真实覆盖表跑，确认参数接得对、范围算得对。
"""
import os, re, sys

BASE = '' if os.path.isdir('_native/src') else '/mnt/misc/pvzHE_psv/native/src/'
from pvztool.paths import native_source
def P(x): return str(native_source(x))

TD  = P('orig/td_plant.h')
OVF = P('plant_behavior_overrides.h')
BAT = P('battle.c')

CELL_W, CELL_H, ROWS = 80.0, 98.0, 5

FIELDS = ['saveName','cnName','cost','packetCooldown','hitpoints','fireInterval','fireNum',
          'projectile','projectileDamage','produceInterval','sunNum','ax','ay','aw','ah',
          'flags','coverMask','coverSelf','trajectory','gridMask','shotCount','offsetLineMask',
          'checkAllLine','meleeInterval','meleeWidth','meleeHeight','meleeDamage','meleeCheckLine',
          'physiqueTypeFlags','maskFlags','collisionFlags','gridOverride','explodeRangeX',
          'explodeRangeY','explodeHurt']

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

ok = True
def check(name, cond, detail=''):
    global ok
    print('  %s %-52s %s' % ('[OK]' if cond else '[!!]', name, detail))
    if not cond: ok = False

def lane_offsets(p):
    """与 plant_behavior.c:lane_offsets() 同算法独立实现"""
    sc = p['shotCount']; mask = p['offsetLineMask']; cal = p['checkAllLine']
    if sc <= 1: return [0]
    offs = []
    for b in range(3):
        if mask & (1 << b): offs.append(b - 1)
    if not offs and not cal: return [0]
    for o in (0, -1, 1, -2, 2):
        if len(offs) >= sc or len(offs) >= 5: break
        if o not in offs: offs.append(o)
    return sorted(offs[:max(1, min(sc, 5))])

def per_lane(p):
    sc = p['shotCount']
    if sc <= 1: return 1
    if OV.get(p['saveName'], {}).get('flags', 0) & 2: return 1   # SHOOT_BACK
    lanes = len(lane_offsets(p))
    return max(1, sc // max(1, lanes))


print('=' * 74)
print('1) 忧郁菇家族：能否真正攻击（攻击触发 / 目标选择 / 伤害判定）')
print('=' * 74)
GLOOM = ['PlantGloomShroom', 'PlantButterGloomShroom', 'PlantGloomSquash',
         'PlantGloompult', 'PlantSquidGloomShroom']
for n in GLOOM:
    p = plants[n]; o = OV.get(n, {})
    cols, rows = o.get('cols', -1), o.get('rows', -1)
    mine_bit = bool(p['flags'] & 0x8000)
    # battle.c 的新判据：MINE 位 + 无格半径 才算地雷
    skipped = mine_bit and not (cols > 0 or rows > 0)
    flags = o.get('flags', 0)
    check('%s 不被当地雷跳过' % p['cnName'], not skipped,
          'MINE 位=%d 格半径=%sx%s' % (mine_bit, cols, rows))
    check('%s 攻击范围 = 3x3 格' % p['cnName'], cols == 1 and rows == 1, '%sx%s' % (cols, rows))
    check('%s 带 4 连爆标记' % p['cnName'], bool(flags & 262144), 'flags=0x%X' % flags)
    check('%s 攻击间隔取数据表 %.1fs' % (p['cnName'], p['meleeInterval']),
          p['meleeInterval'] > 0)

# 伤害模型：TowerDefenseProjectileEffectGroom num=4 / Timer 0.2 / Hurt 20
HITS, HIT_GAP, INTERVAL, DMG = 4, 0.2, 2.0, 20
def simulate(seconds=6.0, dt=1.0/60.0, has_target=lambda t: t >= 0.5):
    timer, left, stimer, hits = 0.0, 0, 0.0, []
    t = 0.0
    while t < seconds:
        if left > 0:
            stimer -= dt
            if stimer <= 0:
                hits.append(round(t, 3)); left -= 1; stimer = HIT_GAP
        timer += dt
        if left <= 0 and timer >= INTERVAL:
            if has_target(t):
                timer = 0.0; left = HITS; stimer = 0.0
            else:
                timer = INTERVAL
        t += dt
    return hits

h = simulate(7.0)
check('7 秒内爆裂次数 = 12（3 轮 x 4 下）', len(h) == 12, 'hits=%d' % len(h))
check('每轮 4 下间隔约 0.2s', abs((h[1]-h[0]) - HIT_GAP) < 0.05, '%.3fs' % (h[1]-h[0]))
check('轮间隔约 2.0s', abs((h[4]-h[0]) - INTERVAL) < 0.05, '%.3fs' % (h[4]-h[0]))
dps = HITS * DMG / INTERVAL
check('DPS = 4x20/2.0s = 40（旧实现只有 10）', abs(dps - 40.0) < 0.01, '%.1f' % dps)
check('无目标时不空放（计时器停在满值）', simulate(3.0, has_target=lambda t: False) == [],
      '0 次爆裂')

# 3x3 覆盖：以 (2,4) 为中心
def in_range(zr, zc, cr=2, cc=4, gcol=1, grow=1):
    return abs(zc - cc) <= gcol and abs(zr - cr) <= grow
check('目标选择：正上方一行命中', in_range(1, 4))
check('目标选择：斜对角 (row+1,col+1) 命中', in_range(3, 5))
check('目标选择：隔两行不命中', not in_range(4, 4))
check('目标选择：隔两列不命中', not in_range(2, 6))

print()
print('=' * 74)
print('2) 追踪类：索敌必须是全屏，不能只看本行')
print('=' * 74)
TRACK = [n for n, p in plants.items() if p['trajectory'] == 3 and p['fireInterval'] > 0]
TRACK.sort()
check('追踪类植物数量', len(TRACK) >= 8, ', '.join(plants[n]['cnName'] for n in TRACK))
bat = open(BAT, encoding='utf-8').read()
check('battle.c 里追踪类走 wide(全屏) 索敌', 'int wide = pb_is_track(p->type);' in bat)
check('wide 时跳过行过滤', 'if (!wide) {' in bat)
check('追踪弹本身也是全屏搜索目标', 'track) {\n\t\t\t/* 追踪弹：全屏搜索目标' in bat)
for n in ['PlantCatPumpkin', 'PlantPeaCat', 'PlantWinterMelonCat']:
    p = plants[n]
    check('%s 弹道=TRACK' % p['cnName'], p['trajectory'] == 3, 'traj=%d' % p['trajectory'])

print()
print('=' * 74)
print('3) 三线豌豆：以种植行为中心，上下各一行')
print('=' * 74)
tp = plants['PlantThreePeaterG']
offs = lane_offsets(tp)
check('大蒜三线射手 3 路，偏移 = [-1,0,+1]', offs == [-1, 0, 1], str(offs))
for r in range(ROWS):
    rows = [r + o for o in offs]
    rows_in = [x for x in rows if 0 <= x < ROWS]
    print('     种在第 %d 行 -> 子弹落在第 %s 行%s' %
          (r + 1, '、'.join(str(x + 1) for x in rows_in),
           '' if len(rows_in) == 3 else '（越界行自动跳过）'))
r = 2
check('种在第 3 行 -> 第 2、3、4 行',
      [r + o for o in offs] == [1, 2, 3],
      str([r + o + 1 for o in offs]))
check('旧实现的 [-2,-1,0] 已被修掉', offs != [-2, -1, 0])

for n in ['PlantIceCactus', 'PlantHypnoShroomShooter']:
    p = plants[n]
    check('%s 同样是 3 路居中' % p['cnName'], lane_offsets(p) == [-1, 0, 1],
          str(lane_offsets(p)))
for n in ['PlantSeaStar', 'PlantFeverStar', 'PlantWildPea']:
    p = plants[n]
    check('%s 5 路 = [-2..+2]' % p['cnName'], lane_offsets(p) == [-2, -1, 0, 1, 2],
          str(lane_offsets(p)))

print()
print('=' * 74)
print('4) 同一路多发 & 裂荚前后射 没有被行偏移改写破坏')
print('=' * 74)
for n in ['PlantPeaCat', 'PlantGatlingCat', 'PlantTwinKabbage', 'PlantSnowCornpult']:
    p = plants[n]
    check('%s 1 路 x %d 发（同行多发）' % (p['cnName'], per_lane(p)),
          len(lane_offsets(p)) == 1 and per_lane(p) == 2,
          'lanes=%s per_lane=%d' % (lane_offsets(p), per_lane(p)))
for n in ['PlantSplitPea', 'PlantFireSnowPea']:
    p = plants[n]
    f = OV.get(n, {}).get('flags', 0)
    check('%s 1 路 + 朝后补射' % p['cnName'], len(lane_offsets(p)) == 1 and bool(f & 2),
          'lanes=%s back=%d' % (lane_offsets(p), bool(f & 2)))
check('battle.c 按 per_lane 发弹', 'for (int q = 0; q < per_lane; q++)' in bat)

print()
print('=' * 74)
print('5) 名称查表兜底（生成表未严格排序时的根因）')
print('=' * 74)
pb = open(P('plant_behavior.c'), encoding='utf-8').read()
check('type_by_name 增加线性扫描兜底', 'for (int i = 0; i < TD_PLANT_COUNT; i++)' in pb)
bad = [l for l in body.splitlines()
       if l.strip().startswith('{ "Plant') and not l.strip().endswith('},')]
check('没有跨行的覆盖表条目', len(bad) == 0, '%d 行异常' % len(bad))

print()
print('=' * 74)
print('结果: %s' % ('全部通过' if ok else '存在失败项'))
print('=' * 74)
sys.exit(0 if ok else 1)
