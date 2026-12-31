# -*- coding: utf-8 -*-
"""僵尸覆盖审计（v195）：配置有没有偏、行为有没有接。

三块事实，全部从源码 + pck 现算，不依赖任何手写名单：

  [A] 本体数值：TD_ZOMBIE_DEFS 的 hp / attack / mask 与 pck 里
      TowerDefenseZombie*.res 的 hitpoints / attack / maskFlags 逐条比对。
  [B] 护甲：列出「美术上有独立护甲层（zombie_head_armor.h 登记过）、
      但表里 armor=0」的僵尸 —— 这些的护甲层永远画 stage0、也永远吃不掉伤害。
  [C] 行为：按 TD_ZBF_* 位（含符号写法）分组，并列出代码里按名字/前缀
      接过的僵尸家族，用来判断哪些族「只有贴图没有行为」。

跑法：
    python3 tools/audit_zombie_coverage.py            # 摘要
    python3 tools/audit_zombie_coverage.py --full     # 连完整清单一起打
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

BITS = [('POLE', 1), ('POGO', 2), ('DIGGER', 4), ('PAPER', 8), ('IMPTHROW', 16),
        ('DANCER', 32), ('SELFDESTRUCT', 64), ('COLDFIELD', 128), ('MINE', 256),
        ('GENE', 512), ('BUNGEE', 1024), ('SMASH', 2048), ('HYPNO', 4096)]
BIT_MAP = dict(BITS)

SPR_RE = r'\{\s*"([^"]+)",\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*([\d.]+)f,\s*([^}]+?)\s*\}'


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


def behave_of(expr):
    """把 'TD_ZBF_BUNGEE | TD_ZBF_HYPNO' / '2048' 这类写法算成整数。"""
    while 'TD_ZBF_' in expr:
        def rep(m):
            name = m.group(1)
            return str(BIT_MAP.get(name, 0))
        expr = re.sub(r'TD_ZBF_([A-Z]+)', lambda m: str(BIT_MAP.get(m.group(1), 0)), expr)
    try:
        return int(eval(expr, {'__builtins__': {}}, {}))
    except Exception:
        return 0


def parse_defs():
    txt = read('native/src/orig/td_zombie.h')
    out = {}
    for m in re.finditer(SPR_RE, txt):
        name = m.group(1)
        out[name] = dict(hp=float(m.group(2)), armor=float(m.group(3)),
                         dps=float(m.group(4)), speed=float(m.group(5)),
                         coll=int(m.group(6)), mask=int(m.group(7)),
                         phys=int(m.group(8)), metal=int(m.group(9)),
                         smash=float(m.group(10)),
                         behave=behave_of(m.group(11)))
    return out


def section_a(defs, full):
    print('[A] 本体数值 vs pck .res')
    try:
        from pvztool.formats.pck_tool import Pck
        from pvztool.paths import default_pck
        from pvztool.animation import anime_extract as ae
        p = Pck(default_pck())
        byp = {}
        for e in p.entries:
            byp.setdefault(e['path'], e)
        idx = {}
        for path in byp:
            if '/Config/TowerDefenseZombie' in path and path.endswith('.res'):
                idx.setdefault(path.split('/')[-1][:-4][len('TowerDefense'):], path)
    except Exception as exc:                      # pck 不在/版本不对时不影响其它两节
        print('  (跳过：%s)' % exc)
        return
    diff = []
    for name, d in defs.items():
        path = idx.get(name)
        if not path:
            continue
        res = ae.parse_res(p.read(byp[path]))
        if res.get('hitpoints') is not None and abs(d['hp'] - res['hitpoints']) > 1e-6:
            diff.append((name, 'hp', res['hitpoints'], d['hp']))
        if res.get('attack') is not None and abs(d['dps'] - res['attack']) > 1e-6:
            diff.append((name, 'attack', res['attack'], d['dps']))
        if res.get('maskFlags') is not None and d['mask'] != res['maskFlags']:
            diff.append((name, 'mask', res['maskFlags'], d['mask']))
    print('  %d 条与 .res 不一致（本体血量/攻击/掩码）' % len(diff))
    for name, field, want, got in diff:
        print('    %-30s %-7s res=%-9s 表=%s' % (name, field, want, got))


def section_b(defs, full):
    print('[B] 有护甲图层、但表里 armor=0')
    kinds = dict(re.findall(r'\{\s*"([A-Za-z0-9]+)",\s*"([a-z0-9]+)"\s*\}',
                            read('native/src/animation/zombie_head_armor.h')))
    alm = read('native/src/orig/td_almanac_zombies.h')
    cn = {m.group(1): m.group(3)
          for m in re.finditer(r'\{"(Zombie[A-Za-z0-9]+)", "([^"]*)", "([^"]*)",', alm)}
    rows = []
    for name, kind in kinds.items():
        d = defs.get(name)
        if d and d['armor'] <= 0.0:
            rows.append((name, kind, cn.get(name, '')))
    print('  %d 只：护甲层永远 stage0、也吃不掉伤害' % len(rows))
    for name, kind, c in sorted(rows):
        print('    %-30s kind=%-16s %s' % (name, kind, c))


def section_c(defs, full):
    print('[C] 行为接入（TD_ZBF_*）')
    groups = {}
    for name, d in defs.items():
        b = d['behave']
        if not b:
            groups.setdefault('(无标签)', []).append(name)
            continue
        tag = '+'.join(n for n, v in BITS if b & v) or str(b)
        groups.setdefault(tag, []).append(name)
    for tag in sorted(groups, key=lambda k: -len(groups[k])):
        names = groups[tag]
        print('  %-26s %3d %s' % (tag, len(names),
                                  ', '.join(sorted(names)[:6]) + (' ...' if len(names) > 6 else '')))

    # 代码里按名字/前缀接过的家族（只看 battle 下的 .c）
    code = ''
    bd = os.path.join(ROOT, 'native/src/battle')
    for f in sorted(os.listdir(bd)):
        if f.endswith('.c'):
            code += read('native/src/battle/' + f)
    names_in_code = set(m.group(1) for m in re.finditer(r'"(Zombie[A-Za-z0-9]+)"', code))
    prefixes = set(m.group(1) for m in re.finditer(r'strncmp\([^,]+,\s*"(Zombie[A-Za-z0-9]+)"', code))
    print('  代码里出现过的名字 %d 个，前缀匹配 %d 个' % (len(names_in_code), len(prefixes)))
    if full:
        print('    names:', ', '.join(sorted(names_in_code)))
        print('    prefixes:', ', '.join(sorted(prefixes)))


def main():
    full = '--full' in sys.argv[1:]
    defs = parse_defs()
    print('TD_ZOMBIE_DEFS: %d 条' % len(defs))
    section_a(defs, full)
    section_b(defs, full)
    section_c(defs, full)


if __name__ == '__main__':
    main()
