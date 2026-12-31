#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# ==========================================================================
#  [已停用 / DEPRECATED]  严禁运行本脚本      2026-11-07
#
#  本脚本是早期「植物表生成器」：它会先删除 td_plant.h / td_plant_unlocks.h
#  里的标记块，再整块重写，把当前已大量手工修正的植物数据覆盖回旧的
#  逆向派生值（plant_attrs.json 的 derive），且不会给出任何提示。
#
#  >>> 植物表现为手工维护的正式源码，任何生成器都不再是可信来源。 <<<
#  >>> 详见 tools/_deprecated/README.md / tools/README.md / tools/AGENTS.md <<<
# ==========================================================================
"""把「全部尚未入主表」的植物统一接入 TD_PLANTS 主表 + 解锁表。

这是 gen_original_plants.py（原版 59 株）的泛化版本，覆盖所有分类
（White/Star/Diamond/Gold/Colour 等）里还没进主表的植物，走同一条管线，
不搞特殊。

数据来源
--------
* 数值    work/plant_attrs.json 的 derive 字段（cost/hitpoints/fireInterval/
          fireNum/projectile/produceInterval/sunNum/packetCooldown）
* 能力    native/src/orig/td_plant_meta.h 的 TD_PLANT_META[]（354 株全覆盖）
* 中文名  pck 内 Asset/Translate/Translate.zh.translation（tools/pvz_i18n.py）
* 解锁    work/plant_unlocks.json（tools/extract_plant_unlocks.py 逆向）
* 卡面    Idle 首帧合成（由 gen_original_card_art.py 单独负责，本脚本不碰）

做法
----
* 增量追加：在 TD_PLANTS[] 末尾追加新行，不改动已有行顺序（索引稳定是硬约束）。
* 幂等：先删旧标记块再重写。
* 解锁按 unlock_type 分派：adventure/challenge/survival 直接挂对应 levelSaveKey
  （挑战关 Challenge_LevelN_M 也照写，挑战关功能之后再做）；unconditional 不进
  解锁表；shop/packet_unlock/bank_collect 先跳过（商店/挑战机制尚未实装）。

用法
----
    py tools/gen_all_plants.py             # 写主表 + 解锁表
    py tools/gen_all_plants.py --dry-run   # 只报告，不落盘
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

PLANT_H = os.path.join(ROOT, 'native/src/orig/td_plant.h')
META_H = os.path.join(ROOT, 'native/src/orig/td_plant_meta.h')
UNLOCK_H = os.path.join(ROOT, 'native/src/orig/td_plant_unlocks.h')
ATTRS = os.path.join(ROOT, 'work', 'plant_attrs.json')
UNLOCKS = os.path.join(ROOT, 'work', 'plant_unlocks.json')

MARK_BEGIN = '/* ==== gen_all_plants 全量增量开始 ==== */'
MARK_END = '/* ==== gen_all_plants 全量增量结束 ==== */'

# 主表 35 列（与 TowerDefensePlantRow 严格一致）
COLS = (
    'name', 'cn', 'cost', 'cd', 'hp', 'fire', 'fn', 'pj', 'dmg',
    'prod', 'sun', 'ax', 'ay', 'aw', 'ah', 'flags', 'coverMask',
    'coverSelf', 'traj', 'gridMask', 'shotCount', 'offsetLineMask',
    'checkAllLine', 'meleeInterval', 'meleeWidth', 'meleeHeight',
    'meleeDamage', 'meleeCheckLine', 'physiqueTypeFlags', 'maskFlags',
    'collisionFlags', 'gridOverride', 'explodeRangeX', 'explodeRangeY',
    'explodeHurt',
)

RE_META = re.compile(
    r'\s*\{\s*"([^"]*)",\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*'
    r'(\d+),\s*(\d+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*'
    r'([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*(\d+),'
    r'\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),'
    r'\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f\s*\}')

# 弹种名 -> 归一（与 gen_original_plants.py 一致）
# v117 注：这里只决定「TD_PLANTS 表里每株的默认弹种索引」，不是运行时行为。
# 原版同一株植物可以挂多套 FireComponent、按权重抽不同弹，运行时由
# gameplay/plant_behavior.c 的 PB_SHOT_MIX 抽签（v117 已拆开
# Magnet / Garlic / Jala 三种候选弹），所以：
#   · 下面这些别名现在基本是 dead code —— TD_PROJECTILES 已各自登记
#     FriedKernel / Popcorn / Jala / Garlic / Magnet，proj_index 精确匹配
#     会先命中，别名不再生效；
#   · 保留它们是让重跑生成器时，多套 FireComponent 的植物仍稳定选中
#     权重较大的那一发作为表默认值（Jala->JalaCabbage 90%、
#     Magnet->MagnetDisable 75%、Garlic->GarlicP 见三行定义）。
COMP_ALIAS = {
    'kernal': 'Kernal', 'Popcorn': 'Kernal', 'PopcornX': 'Kernal',
    'FriedKernel': 'Kernal', 'Magnet': 'MagnetDisable', 'Garlic': 'GarlicP',
    'Jala': 'JalaCabbage', 'PeaCobCannonCob': 'CabbageCob',
}


def load_meta():
    """TD_PLANT_META[] -> name -> 20 个能力字段。"""
    text = open(META_H, encoding='utf-8').read()
    m = re.search(r'TD_PLANT_META\[\] = \{(.*?)\n\};', text, re.S)
    out = {}
    for ln in m.group(1).split('\n'):
        mm = RE_META.match(ln)
        if not mm:
            continue
        out[mm.group(1)] = dict(
            flags=int(mm.group(2), 16),
            coverMask=int(mm.group(3), 16),
            coverSelf=int(mm.group(4)),
            traj=int(mm.group(5)),
            gridMask=int(mm.group(6), 16),
            shotCount=int(mm.group(7)),
            offsetLineMask=int(mm.group(8), 16),
            checkAllLine=int(mm.group(9)),
            meleeInterval=float(mm.group(10)),
            meleeWidth=float(mm.group(11)),
            meleeHeight=float(mm.group(12)),
            meleeDamage=float(mm.group(13)),
            meleeCheckLine=int(mm.group(14)),
            physiqueTypeFlags=int(mm.group(15)),
            maskFlags=int(mm.group(16)),
            collisionFlags=int(mm.group(17)),
            gridOverride=int(mm.group(18)),
            explodeRangeX=float(mm.group(19)),
            explodeRangeY=float(mm.group(20)),
            explodeHurt=float(mm.group(21)),
        )
    return out


def load_projectiles():
    """TD_PROJECTILES[] -> 弹种名 -> 下标。"""
    text = open(PLANT_H, encoding='utf-8').read()
    m = re.search(r'TD_PROJECTILES\[\] = \{(.*?)\n\};', text, re.S)
    out = {}
    idx = 0
    for ln in m.group(1).split('\n'):
        mm = re.match(r'\s*\{\s*"([^"]*)"', ln)
        if mm:
            out[mm.group(1)] = idx
            idx += 1
    return out


def pj_key(name, proj):
    if not name:
        return 0
    name = str(name).strip().strip('"').strip("'").strip()
    if name in proj:
        return proj[name]
    low = {k.lower(): v for k, v in proj.items()}
    if name.lower() in low:
        return low[name.lower()]
    alias = COMP_ALIAS.get(name) or COMP_ALIAS.get(name.lower())
    if alias and alias in proj:
        return proj[alias]
    return 0


def cstr(s):
    return '"%s"' % str(s).replace('\\', '\\\\').replace('"', '\\"')


def find_cn(trans, name):
    key = name[5:]
    cands = [
        'TOWERDEFENSE_PLANT_%s_NAME' % key.upper(),
        'TOWERDEFENSE_PLANT_%s_NAME' % key.upper().replace('_', ''),
    ]
    for c in list(cands):
        cands.append(c.replace('_', ''))
    for c in cands:
        try:
            v = trans.get(c)
        except Exception:
            v = None
        if v:
            return v
    return key


def load_translations():
    from pvz_i18n import Translation
    return Translation(os.path.join(ROOT, 'work', 'trans-zh.bin'))


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--dry-run', action='store_true')
    ap.add_argument('--only', nargs='*', default=None,
                    help='只处理指定植物')
    args = ap.parse_args()

    # 权威植物名 = plant_attrs.json 的键（354 株）
    attrs = json.load(open(ATTRS, encoding='utf-8'))
    main_names = set(re.findall(r'\{\s*"(Plant\w+)"\s*,',
                                open(PLANT_H, encoding='utf-8').read()))
    todo = sorted(p for p in attrs if p not in main_names)
    if args.only:
        todo = [p for p in todo if p in set(args.only)]

    meta = load_meta()
    proj = load_projectiles()
    trans = load_translations()
    unlocks = {r['name']: r for r in json.load(open(UNLOCKS, encoding='utf-8'))}

    rows = []
    notes = []
    for name in todo:
        d = attrs[name].get('derive') or {}
        m = meta.get(name)
        if m is None:
            notes.append((name, 'meta 缺失，跳过'))
            continue

        cn = find_cn(trans, name)

        pj_name = d.get('projectile') or ''
        pj = pj_key(pj_name, proj)
        if pj_name and not pj:
            notes.append((name, '弹种 %s 不在表内，projectile=0' % pj_name))

        cost = int(d.get('cost') if d.get('cost') is not None else 100)
        cd = float(d.get('packetCooldown') or 5.0)
        hp = float(d.get('hitpoints') or 300.0)
        fire = float(d.get('fireInterval') or 0.0)
        fn = int(d.get('fireNum') or 0)
        if not fn and pj_name and fire > 0:
            fn = 1
        prod = float(d.get('produceInterval') or 0.0)
        sun = int(d.get('sunNum') or 0)

        f = [cstr(name), cstr(cn),
             '%d' % cost, '%.1ff' % cd, '%.1ff' % hp,
             '%.1ff' % fire, '%d' % fn, '%d' % pj,
             '20.0f', '%.1ff' % prod, '%d' % sun,
             '0', '0', '0', '0',
             '0x%07X' % m['flags'],
             '0x%08X' % m['coverMask'],
             '%d' % m['coverSelf'],
             '%d' % m['traj'],
             '0x%08X' % m['gridMask'],
             '%d' % m['shotCount'],
             '0x%08X' % m['offsetLineMask'],
             '%d' % m['checkAllLine'],
             '%.1ff' % m['meleeInterval'],
             '%.1ff' % m['meleeWidth'],
             '%.1ff' % m['meleeHeight'],
             '%.1ff' % m['meleeDamage'],
             '%d' % m['meleeCheckLine'],
             '%d' % m['physiqueTypeFlags'],
             '%d' % m['maskFlags'],
             '%d' % m['collisionFlags'],
             '%d' % m['gridOverride'],
             '%.1ff' % m['explodeRangeX'],
             '%.1ff' % m['explodeRangeY'],
             '%.1ff' % m['explodeHurt'],
             ]
        assert len(f) == len(COLS), (name, len(f), len(COLS))
        rows.append((name, f))

    print('待接入植物 %d 株 -> 生成主表行 %d 行' % (len(todo), len(rows)))
    for name, why in notes:
        print('  注意 %-26s %s' % (name, why))

    # 解锁分派
    unlock_rows = []  # (level, plant)
    for name, _f in rows:
        u = unlocks.get(name, {})
        t = u.get('unlock_type')
        target = u.get('unlock_target')
        if t in ('adventure', 'challenge', 'survival') and target:
            unlock_rows.append((target, name))

    print('解锁表将追加 %d 条（adventure/challenge/survival）' % len(unlock_rows))

    if args.dry_run:
        print('\n=== dry-run：前 20 行主表 ===')
        for name, f in rows[:20]:
            print('  %-28s %s' % (name, ' | '.join(f[:11])))
        print('\n=== dry-run：解锁样例 ===')
        for lvl, name in unlock_rows[:20]:
            print('  %-28s -> %s' % (name, lvl))
        return

    n1 = append_to_table(rows)
    n2 = append_unlocks(unlock_rows)
    print('主表追加 %d 行；解锁表追加 %d 条' % (n1, n2))


def append_to_table(rows):
    raw = open(PLANT_H, 'rb').read()
    nl = '\r\n' if b'\r\n' in raw else '\n'
    text = raw.decode('utf-8')
    if MARK_BEGIN in text:
        i = text.index(MARK_BEGIN)
        j = text.index(MARK_END) + len(MARK_END)
        while j < len(text) and text[j] in '\r\n':
            j += 1
        text = text[:i] + text[j:]

    block = [MARK_BEGIN,
             '/* 全量未入主表植物（White/Star/Diamond/Gold/Colour 等全分类）统一接入。',
             ' * 数值取自 plant_attrs.json derive，能力标签取自 TD_PLANT_META，',
             ' * 中文名取自 Translate.zh.translation，卡面由 Idle 首帧合成。',
             ' * 由 tools/gen_all_plants.py 生成，勿手改。 */']
    for name, f in rows:
        block.append('\t{ %s },' % ', '.join(f))
    block.append(MARK_END)
    seg = nl.join(block) + nl

    anchor = '\n};\n\n#define TD_PLANT_COUNT'
    if anchor not in text:
        raise SystemExit('主表锚点未找到，未写入')
    text = text.replace(anchor, nl + seg + '};\n\n#define TD_PLANT_COUNT', 1)
    open(PLANT_H, 'w', encoding='utf-8', newline='').write(text)
    return len(rows)


def append_unlocks(unlock_rows):
    if not unlock_rows:
        return 0
    raw = open(UNLOCK_H, 'rb').read()
    nl = '\r\n' if b'\r\n' in raw else '\n'
    text = raw.decode('utf-8')
    if MARK_BEGIN in text:
        i = text.index(MARK_BEGIN)
        j = text.index(MARK_END) + len(MARK_END)
        while j < len(text) and text[j] in '\r\n':
            j += 1
        text = text[:i] + text[j:]

    block = [MARK_BEGIN,
             '/* 全量植物按原作解锁来源发放（levelSaveKey）。',
             ' * 由 tools/gen_all_plants.py 生成，勿手改。 */']
    n = 0
    seen = set(re.findall(r'"Plant\w+"', text))
    for lvl, name in sorted(unlock_rows):
        if name in seen:
            continue
        block.append('\t{ "%s", "%s" },' % (lvl, name))
        seen.add(name)
        n += 1
    block.append(MARK_END)
    seg = nl.join(block) + nl

    m = re.search(r'PLANT_UNLOCK_REWARDS\[\] = \{', text)
    if not m:
        raise SystemExit('解锁表锚点未找到')
    idx = text.index('};', m.end())
    text = text[:idx] + nl + seg + text[idx:]
    open(UNLOCK_H, 'w', encoding='utf-8', newline='').write(text)
    return n


if __name__ == '__main__':
    raise SystemExit(
        '\n[已停用 / DEPRECATED] tools/_deprecated/gen_all_plants.py\n'
        '本脚本会整块重写 td_plant.h / td_plant_unlocks.h 的植物标记块，\n'
        '覆盖所有手工修正过的植物数据（数值、弹种索引、解锁）。禁止重跑。\n'
        '植物表现为手工维护的正式源码；详见 tools/_deprecated/README.md。\n'
    )
