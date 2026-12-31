# -*- coding: utf-8 -*-
"""audit_plant_projectiles.py —— 植物弹种映射审计

背景（v100）：
  真机反馈「寒冰射手打两发仙人掌刺」「双发射手打两发雪豌豆（穿过火炬树桩变火豌豆）」。
  根因：native/src/orig/td_plant.h 的 TD_PLANTS[].projectile 有一大段整体 +1 错位
  （生成时索引基准与 TD_PROJECTILES 数组实际顺序不符），而少数后来手工补录的行是对的。

真实弹种来源（优先级）：
  1. work/plant_full.json[plant].projectileName  —— 植物脚本导出属性（最权威）
  2. work/plant_attrs.json[plant].comps[*].projectileName
     —— FireComponent 内部弹种（玉米投手这类没有植物级 projectileName 的植物走这里）
     多套 Fire 配置时优先「能打地面」（collisionFlags & 1）那套，再取第一套 / 权重最大。
  3. 都没有 -> 0（不发射弹丸：近战 / 爆炸 / 纯生产）

用法：
  python tools/audit_plant_projectiles.py          # 只打印差异报告
  python tools/audit_plant_projectiles.py --json   # 附带输出 work/plant_projectile_truth.json
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HDR = os.path.join(ROOT, 'native/src/orig/td_plant.h')

# 源数据里的弹种名 -> TD_PROJECTILES 里的名字（大小写 / 无图元别名）
NAME_ALIAS = {
    'kernal': 'Kernal',
    'Popcorn': 'Kernal',        # 爆米花投手：pck 无独立图元，借玉米粒
    'PopcornX': 'Kernal',
    'FriedKernel': 'Kernal',    # 玉米旋转机：油炸玉米粒，同上
    'Magnet': 'MagnetDisable',
    'Garlic': 'GarlicP',
    'Jala': 'JalaCabbage',
    'PeaCobCannonCob': 'CabbageCob',
}


def load_json(name):
    p = os.path.join(ROOT, 'work', name)
    if not os.path.exists(p):
        return {}
    return json.load(open(p, encoding='utf-8'))


def parse_header():
    txt = open(HDR, encoding='utf-8').read()
    blk = txt[txt.index('TD_PROJECTILES[] = {'):txt.index('#define TD_PROJECTILE_COUNT')]
    # 必须先去注释再抓条目：表里每条都带大段说明注释，注释里只要出现一次
    # 「{ "名字" 」这种写法，findall 就会多出一条幻影项，把它后面所有弹种的
    # 下标整体推后 1（2026-11-07 就被一条注释里的占位写法坑过）。
    blk_nc = re.sub(r'/\*.*?\*/', '', blk, flags=re.S)
    projs = re.findall(r'\{\s*"([^"]*)"', blk_nc)
    off = txt.index('static const TowerDefensePlantRow TD_PLANTS[] = {')
    body = txt[off:]
    rows = []
    for m in re.finditer(r'^[ \t]*\{\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,\s*([^}]*)\},', body, re.M):
        # 偏移量转成全文绝对位置，调用方才能安全切片
        rows.append((m.group(1), m.group(2), m.group(3), off + m.start(), off + m.end()))
    return txt, projs, rows


def comp_candidates(attrs):
    """返回 [(name, collisionFlags, fireMethodFlags, weight)]，按文档顺序"""
    out = []
    for _, c in attrs.get('comps', {}).items():
        if not isinstance(c, dict):
            continue
        pj = c.get('projectileName')
        if not pj:
            continue
        out.append((pj, c.get('collisionFlags'), c.get('fireMethodFlags'), c.get('weight')))
    return out


def pick_primary(cands):
    if not cands:
        return None
    ground = [c for c in cands if isinstance(c[1], int) and (c[1] & 1)]
    pool = ground or cands
    # 有 weight 的取最大
    if any(isinstance(c[3], (int, float)) for c in pool):
        return max(pool, key=lambda c: c[3] if isinstance(c[3], (int, float)) else 0)[0]
    return pool[0][0]


def truth_table(projs, plants, attrs, rows):
    lower = {p.lower(): p for p in projs if p}
    alias = dict(NAME_ALIAS)
    alias.update({k.lower(): v for k, v in NAME_ALIAS.items()})
    res = {}
    for name, cn, rest, _a, _b in rows:
        f = [x.strip() for x in rest.split(',')]
        try:
            cur = int(f[5])
        except (IndexError, ValueError):
            continue
        src = plants.get(name, {}).get('projectileName')
        how = 'plant_full'
        if not src:
            src = pick_primary(comp_candidates(attrs.get(name, {})))
            how = 'fire_comp'
        if not src:
            res[name] = dict(cn=cn, want=None, idx=0, cur=cur, how='none')
            continue
        nm = src if src in projs else lower.get(src.lower())
        if nm is None:
            nm = alias.get(src) or alias.get(src.lower())
        res[name] = dict(cn=cn, want=nm, idx=(projs.index(nm) if nm in projs else None),
                         cur=cur, how=how, src=src)
    return res


def main():
    plants = load_json('plant_full.json')
    attrs = load_json('plant_attrs.json')
    txt, projs, rows = parse_header()
    tr = truth_table(projs, plants, attrs, rows)

    bad = []
    unmapped = []
    for name, d in tr.items():
        if d['want'] is None:
            if d['cur'] != 0:
                bad.append((name, d, projs[d['cur']] if d['cur'] < len(projs) else '?'))
            continue
        if d['idx'] is None:
            unmapped.append((name, d))
            continue
        if d['cur'] != d['idx']:
            bad.append((name, d, projs[d['cur']] if d['cur'] < len(projs) else '?'))
    ok = len(tr) - len(bad) - len(unmapped)

    print('植物行 %d | 已正确 %d | 需修正 %d | 无图元 %d' % (len(tr), ok, len(bad), len(unmapped)))
    print('\n-- 需修正 --')
    for name, d, cur_name in sorted(bad, key=lambda x: x[0]):
        print('  %-32s %-14s 现 %2d(%s) -> %2d(%s)  [%s]'
              % (name, d['cn'], d['cur'], cur_name, d['idx'], d['want'], d['how']))
    if unmapped:
        print('\n-- 源弹种无对应图元 --')
        for name, d in sorted(unmapped):
            print('  %-32s %-14s 现 %2d -> %s' % (name, d['cn'], d['cur'], d['src']))

    if '--json' in sys.argv:
        out = os.path.join(ROOT, 'work', 'plant_projectile_truth.json')
        json.dump({k: dict(cn=v['cn'], want=v['want'], idx=v['idx'])
                   for k, v in tr.items()}, open(out, 'w', encoding='utf-8'),
                  ensure_ascii=False, indent=1)
        print('\n写入', out)
    return 0


if __name__ == '__main__':
    sys.exit(main())
