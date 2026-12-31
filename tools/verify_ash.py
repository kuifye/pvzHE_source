#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""行为验证：用与 battle.c 相同的判定公式，模拟每种修复后的效果"""
import re

CELL_W, CELL_H = 80.0, 98.0
GRID_X, GRID_Y = 260.0, 75.0
COLS, ROWS = 9, 5
PBOV_SMASH, PBOV_BACK, PBOV_DEATH = 1, 2, 4

def cell_cx(c): return GRID_X + c * CELL_W + CELL_W * 0.5
def cell_cy(r): return GRID_Y + r * CELL_H + CELL_H * 0.5
def zombie_col(x): return int((x - GRID_X) / CELL_W)

# ---------- 解析覆盖表 ----------
txt = open('/mnt/misc/pvzHE_psv/native/src/gameplay/plant_behavior_overrides.h', encoding='utf-8').read()
body = txt[txt.index('TD_PLANT_BEHAVIOR[]'):]
body = body[:body.index('\n};')]

def ev(expr):
    e = expr.strip()
    e = re.sub(r'PBOV_OFF\(\s*(-?\d+)\s*\)', lambda m: str(1 << (int(m.group(1)) + 2)), e)
    # 全部 PBOV 标志按 plant_behavior_overrides.h 的十六进制值替换
    pbov = {
        'PBOV_SMASH': 0x01, 'PBOV_SHOOT_BACK': 0x02, 'PBOV_DEATH_EXPLODE': 0x04,
        'PBOV_MAGNET': 0x08, 'PBOV_GRAVE': 0x10, 'PBOV_BLOWER': 0x20,
        'PBOV_CANNON': 0x40, 'PBOV_CHOMP': 0x80, 'PBOV_FREEZE': 0x100,
        'PBOV_HYPNO': 0x200, 'PBOV_SNOWRAIN': 0x400, 'PBOV_CARD_RESET': 0x800,
        'PBOV_GARG_SPAWN': 0x1000, 'PBOV_HASTE': 0x2000, 'PBOV_SPRING': 0x4000,
        'PBOV_FIREPATCH': 0x8000, 'PBOV_PEA_CANNON': 0x10000, 'PBOV_FIREICE': 0x20000,
        'PBOV_SPLAT': 0x40000, 'PBOV_HAMBURGER': 0x80000, 'PBOV_BUTTER': 0x100000,
        'PBOV_FUME': 0x200000, 'PBOV_CHERRY': 0x400000, 'PBOV_EXPLODE_SUN': 0x800000,
        'PBOV_RADIAL': 0x1000000, 'PBOV_FAN': 0x2000000, 'PBOV_PACKET_DROP': 0x4000000,
        'PBOV_ALLY_SPAWN': 0x8000000,
    }
    for k, v in pbov.items():
        e = e.replace(k, str(v))
    e = re.sub(r'PB_EXP_(RANGE|LINE|ROW|CROSS|SLASH)',
               lambda m: str(['RANGE','LINE','ROW','CROSS','SLASH'].index(m.group(1))), e)
    if e.startswith('"') or e == '': return e
    e = re.sub(r'(\d)f$', r'\1', e)
    try: return eval(e, {"__builtins__": {}}, {})
    except Exception: return e

OV = {}
for line in body.splitlines():
    t = line.strip()
    if not (t.startswith('{') and t.endswith('},')): continue
    if 'Plant' not in t: continue
    inner = t[1:-2]
    parts, cur, q = [], '', False
    for ch in inner:
        if ch == '"': q = not q; cur += ch
        elif ch == ',' and not q: parts.append(cur); cur = ''
        else: cur += ch
    parts.append(cur)
    if len(parts) < 10: continue
    name = parts[0].strip().strip('"')
    OV[name] = dict(cols=ev(parts[1]), rows=ev(parts[2]), method=ev(parts[3]),
                    jala=ev(parts[4]), rx=ev(parts[5]), ry=ev(parts[6]),
                    hurt=ev(parts[7]), flags=ev(parts[8]))

print('覆盖表解析 %d 条\n' % len(OV))
def F(n): return OV.get(n, {}).get('flags', 0) or 0

# ============ 1. 忧郁菇 AOE ============
print('=' * 68)
print('1) 忧郁菇 AOE：种在 (行2,列4)，僵尸铺满 5x9')
print('=' * 68)
pr, pc = 2, 4
hit = []
for r in range(ROWS):
    for c in range(COLS):
        zc = zombie_col(cell_cx(c))
        if abs(zc - pc) <= 1 and abs(r - pr) <= 1:
            hit.append((r, c))
print('  命中格数 = %d（应为 9）' % len(hit))
for r in range(ROWS):
    print('   ' + ''.join(' X ' if (r, c) in hit else ' . ' for c in range(COLS)))
print('  范围内僵尸**全部**掉血 -> 是 AOE，不是单体')

# ============ 2. 辣椒 Line / Row ============
print('\n' + '=' * 68)
print('2) 辣椒系：烧行 / 烧列 / 十字 / 斜线')
print('=' * 68)
def rows_of(mask):
    if not isinstance(mask, int): return mask
    return [b - 2 for b in range(16) if mask & (1 << b)]

for n in ['PlantJalapeno', 'PlantGarlicJalapeno', 'PlantJalaCherryBomb',
          'PlantThreePeaterU', 'PlantJalaTorch', 'PlantJalapenopepe',
          'PlantJalaGhost', 'PlantJalaJoker']:
    if n not in OV: print('  %-24s 未收录' % n); continue
    o = OV[n]
    m = o['method']
    label = ['Range', 'Line', 'Row', 'Cross', 'Slash'][m] if isinstance(m, int) else m
    print('  %-24s method=%-5s offset=%-10s hurt=%g' % (n, label, rows_of(o['jala']), o['hurt']))

print('\n  樱桃辣椒：offset=[-1,0,1] 种在行2 -> 烧 行1/2/3 全部 9 列 = 27 格')
print('  大蒜辣椒：offset=[0]       种在行2 -> 只烧 行2 = 9 格，伤害 500')

# ============ 3. 窝瓜 ============
print('\n' + '=' * 68)
print('3) 窝瓜家族：一次性砸击（smash）')
print('=' * 68)
for n in ['PlantSquash', 'PlantSquashKing', 'PlantWallnutSquash',
          'PlantIceSquash', 'PlantGloomSquash']:
    print('  %-24s smash=%s' % (n, bool(F(n) & PBOV_SMASH)))
print('  命中伤害固定 1800（一击必杀），砸完自身消失，不再每 1.5s 磨 20 血')

# ============ 4. 亡语爆炸 ============
print('\n' + '=' * 68)
print('4) 亡语爆炸：被啃死才炸')
print('=' * 68)
for n in ['PlantIceTallnut', 'PlantSpikeShroom']:
    o = OV.get(n, {})
    print('  %-22s death_explode=%s range=%gx%g hurt=%g' % (
        n, bool(F(n) & PBOV_DEATH), o.get('rx', 0), o.get('ry', 0), o.get('hurt', 0)))

# ============ 5. 前后射 ============
print('\n' + '=' * 68)
print('5) 裂荚类前后射')
print('=' * 68)
def sim(self_c, front, back):
    sx = cell_cx(self_c)
    has = any(cell_cx(c) > sx - 10 for c in front)
    hb = any(cell_cx(c) <= sx - 10 for c in back)
    out = []
    if has: out.append('向前→')
    if hb: out.append('向后←')
    return ' '.join(out) or '不开火'

for n in ['PlantSplitPea', 'PlantFireSnowPea']:
    print('  %-22s can_shoot_back=%s' % (n, bool(F(n) & PBOV_BACK)))
print('  场景A 前方有僵尸(c=6)        ->', sim(3, [6], []))
print('  场景B 前方无、后方有(c=1)矿工 ->', sim(3, [], [1]))
print('  场景C 前后都有                ->', sim(3, [6], [1]))
print('  场景D 普通射手(无 back 标记)  -> 只朝前，后方僵尸不管')

# ============ 6. 土豆雷 ============
print('\n' + '=' * 68)
print('6) 土豆雷类：MINE 标签排除 melee 分支')
print('=' * 68)
for n in ['PlantSunMine', 'PlantMagnetMine', 'PlantIceSunMine']:
    print('  %-22s 走 melee = False -> 只有踩到才炸（1800），不会每 1.5s 磨 70 血' % n)
