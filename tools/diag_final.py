#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""最终诊断：可种植 116 株 × (数据表字段 + 行为覆盖表 + 原作组件) 三方对照"""
import json, re

TD = '/mnt/misc/pvzHE_psv/native/src/orig/td_plant.h'
OVF = '/mnt/misc/pvzHE_psv/native/src/gameplay/plant_behavior_overrides.h'
ATTRS = '/mnt/misc/pvzHE_psv/work/plant_attrs.json'

FIELDS = ['saveName','cnName','cost','packetCooldown','hitpoints','fireInterval','fireNum',
          'projectile','projectileDamage','produceInterval','sunNum','ax','ay','aw','ah',
          'flags','coverMask','coverSelf','trajectory','gridMask','shotCount','offsetLineMask',
          'checkAllLine','meleeInterval','meleeWidth','meleeHeight','meleeDamage','meleeCheckLine',
          'physiqueTypeFlags','maskFlags','collisionFlags','gridOverride',
          'explodeRangeX','explodeRangeY','explodeHurt']

def split_row(line):
    body = line.strip(); body = body[body.index('{')+1: body.rindex('}')]
    out, cur, q = [], '', False
    for ch in body:
        if ch == '"': q = not q; cur += ch
        elif ch == ',' and not q: out.append(cur.strip()); cur = ''
        else: cur += ch
    out.append(cur.strip()); return out

s = open(TD, encoding='utf-8').read()
plants = {}
for line in s.splitlines():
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

# 覆盖表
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
    if not (t.startswith('{') and t.endswith('},')) or 'Plant' not in t: continue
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

attrs = json.load(open(ATTRS, encoding='utf-8'))

def has_comp(p, *kw):
    ks = list((p.get('comps') or {}).keys())
    return any(any(k in x for k in kw) for x in ks)

issues = []
for name, info in sorted(plants.items()):
    p = attrs.get(name) or {}
    dv = p.get('derive') or {}
    o = OV.get(name, {})
    of = o.get('flags', 0) or 0
    if not isinstance(of, int): of = 0

    fi, pj = info['fireInterval'], info['projectile']
    mw = info['meleeWidth']
    rx, ry, rh = info['explodeRangeX'], info['explodeRangeY'], info['explodeHurt']
    pi = info['produceInterval']
    tg = info['flags']

    # 有效爆炸？（数据表 or 覆盖表）
    eff_explode = (rx > 0 or ry > 0) or (isinstance(o.get('method'), int) and o.get('method') >= 0)
    eff_melee = mw > 0 or (isinstance(o.get('cols'), int) and o['cols'] > 0)
    eff_shoot = pj > 0
    eff_produce = pi > 0
    # v19：组件级机制（三叶草/加农炮/吞食/磁力/清墓碑）也算「有主动行为」
    MECH = 0x20 | 0x40 | 0x80 | 0x08 | 0x10 | 0x100 | 0x200 | 0x2000 | 0x4000 | 0x8000 | 0x10000 | 0x20000
    eff_mech = bool(of & MECH)

    probs = []
    # 数据表里 fireInterval>0 但没弹种，且没有 AOE/产阳光/爆炸 -> 哑火
    if fi > 0 and pj == 0 and not eff_melee and not eff_explode and not eff_produce and not eff_mech:
        probs.append('射手哑火(fireInterval=%g, projectile=0)' % fi)
    # 原作有 Fire 组件但完全不射击
    if has_comp(p, 'FireDefinition', 'FireComponent') and not eff_shoot and not eff_melee \
       and not eff_explode and not eff_produce and not eff_mech:
        probs.append('原作有火控组件但无任何输出')
    # 完全无行为
    if not eff_shoot and not eff_melee and not eff_explode and not eff_produce and not eff_mech:
        probs.append('★ 无主动行为')
    # 未实现的机制
    if has_comp(p, 'Blover') and not (of & 0x20):
        probs.append('三叶草吹走未实现')
    if has_comp(p, 'Gravebuster') and not (of & 0x10):
        probs.append('清墓碑未实现')
    if has_comp(p, 'Magnet') and not (of & 0x08):
        probs.append('磁力未实现')
    if has_comp(p, 'Chomp') and not (of & 0x80):
        probs.append('吞食未实现')
    if has_comp(p, 'CobCannon') and not (of & 0x40):
        probs.append('加农炮未实现')

    if probs:
        issues.append((name, info['cnName'], probs))

print('可种植 %d 株，仍有问题 %d 株\n' % (len(plants), len(issues)))

from collections import Counter, defaultdict
grp = defaultdict(list)
for n, cn, ps in issues:
    for p in ps:
        grp[p].append((n, cn))

for k in sorted(grp, key=lambda x: -len(grp[x])):
    lst = grp[k]
    print('\n【%s】%d 株' % (k, len(lst)))
    print('   ' + ', '.join(cn or n for n, cn in lst))

print('\n\n===== 汇总 =====')
for k, v in sorted(grp.items(), key=lambda x: -len(x[1])):
    print('  %-30s %d' % (k, len(v)))
