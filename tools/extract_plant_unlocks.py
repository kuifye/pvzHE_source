#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""逆向全部植物的「解锁来源」，生成 plant_unlocks.json + plant_unlocks.csv。

解锁信息载体：每株植物的 Packet .res 里有一个 unlockCheckList 数组，
元素是 UnlockCondition*Config 子资源。五种类型：
  * UnlockConditionLevelFinishConfig           -> levelSaveKey（通关冒险关）
  * UnlockConditionLevelSurvivalRoundConfig    -> levelSaveKey + roundNum（生存/挑战轮次）
  * UnlockConditionPacketBankCategoryPacketUnlockNumConfig
        -> packetBankName + category + num（某分类收集 N 株）
  * UnlockConditionPacketUnlockConfig          -> packetName（先解锁另一植物）
  * UnlockConditionBaseConfig                  -> 空（无条件，直接可用）

用法：PYTHONPATH=tools python3 tools/extract_plant_unlocks.py
"""
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from pvztool.formats import godot_res4 as G

PCK_ROOT = os.path.join(ROOT, 'work', 'pck_extract', '.godot', 'exported',
                        'gameplay', 'Asset', 'Anime', 'Character', 'Plant')
PLANT_H = os.path.join(ROOT, 'native', 'src', 'orig', 'td_plant.h')
CAT_H = os.path.join(ROOT, 'native', 'src', 'orig', 'td_packet_categories.h')
OUT_JSON = os.path.join(ROOT, 'work', 'plant_unlocks.json')
OUT_CSV = os.path.join(ROOT, 'work', 'plant_unlocks.csv')


def resolve_internal(ref, items):
    """把 {__internal__: n} 解成 items[n] 的 props。"""
    if not isinstance(ref, dict):
        return {}
    idx = ref.get('__internal__')
    if idx is None or not (0 <= idx < len(items)):
        return {}
    return items[idx][2]


def classify(sprops):
    """根据子资源字段判断解锁类型。"""
    if 'roundNum' in sprops:
        return ('survival_round', sprops.get('levelSaveKey'), sprops.get('roundNum'))
    if 'packetName' in sprops:
        return ('packet_unlock', sprops.get('packetName'), None)
    if 'category' in sprops:
        return ('bank_collect',
                '%s/%s x%d' % (sprops.get('packetBankName'),
                               sprops.get('category'), sprops.get('num')),
                None)
    if 'levelSaveKey' in sprops:
        return ('level_finish', sprops.get('levelSaveKey'), None)
    return ('unconditional', None, None)


def main():
    res_files = glob.glob(os.path.join(PCK_ROOT, '*', '*', 'Packet', 'Plant*.res'))
    # 去重（同一植物可能多章节有同名 res，取第一个）
    seen = {}
    for f in sorted(res_files):
        base = os.path.basename(f)
        name = base[:-4]
        if name.endswith('Back'):
            continue
        if name not in seen:
            seen[name] = f

    out = {}
    errs = []
    for name, f in sorted(seen.items()):
        try:
            items = list(G.load_file(f).read_all())
        except Exception as e:
            errs.append((name, '%s: %s' % (type(e).__name__, e)))
            continue
        rec = {'name': name, 'res': os.path.relpath(f, ROOT)}
        found = False
        for _pth, rtype, props in items:
            if props.get('saveKey') == name:
                ul = props.get('unlockCheckList')
                rec['levelSaveKey'] = props.get('levelSaveKey')  # Packet 自身的（可能为 null）
                if not ul:
                    rec['unlock_type'] = 'unconditional'
                    rec['unlock_target'] = None
                    rec['unlock_param'] = None
                else:
                    # 可能多条条件，逐条记录
                    conds = []
                    for ref in ul:
                        sprops = resolve_internal(ref, items)
                        t, target, param = classify(sprops)
                        conds.append({'type': t, 'target': target, 'param': param})
                    rec['unlock_type'] = conds[0]['type']
                    rec['unlock_target'] = conds[0]['target']
                    rec['unlock_param'] = conds[0]['param']
                    if len(conds) > 1:
                        rec['all_conditions'] = conds
                found = True
                break
        if not found:
            rec['unlock_type'] = 'no_packet_res'
            rec['unlock_target'] = None
            rec['unlock_param'] = None
        out[name] = rec

    # 补中文名 + 分类
    cn = {}
    trans = {}
    try:
        from pvz_i18n import Translation
        tr = Translation(os.path.join(ROOT, 'work', 'trans-zh.bin'))
        trans = tr
    except Exception:
        pass
    # 用简单方式取中文名：优先 plant_full.json 里有没有，否则翻译资源
    plant_full = {}
    pf = os.path.join(ROOT, 'work', 'plant_full.json')
    if os.path.isfile(pf):
        plant_full = json.load(open(pf, encoding='utf-8'))

    cat = open(CAT_H, encoding='utf-8').read()
    cat_map = {}
    for m in re.finditer(r'\{\s*"([^"]+)",\s*"([^"]+)",\s*"(Plant\w+)"', cat):
        cat_map[m.group(3)] = (m.group(1), m.group(2))  # (packetBank, category)

    rows = []
    for name, rec in sorted(out.items()):
        cnm = plant_full.get(name, {}).get('cn') or ''
        bank, catg = cat_map.get(name, ('', ''))
        rows.append({
            'name': name,
            'cn': cnm,
            'bank': bank,
            'category': catg,
            'unlock_type': rec['unlock_type'],
            'unlock_target': rec['unlock_target'],
            'unlock_param': rec['unlock_param'],
            'in_main_table': bool(re.search(r'\{\s*"%s"\s*,' % re.escape(name),
                                            open(PLANT_H, encoding='utf-8').read())),
        })

    json.dump(rows, open(OUT_JSON, 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)

    # CSV
    import csv
    with open(OUT_CSV, 'w', encoding='utf-8-sig', newline='') as fp:
        w = csv.writer(fp)
        w.writerow(['植物名', '中文名', '分类池', '原作分类', '解锁类型',
                    '解锁目标', '参数', '已入主表'])
        for r in rows:
            w.writerow([r['name'], r['cn'], r['bank'], r['category'],
                        r['unlock_type'], r['unlock_target'] or '',
                        r['unlock_param'] or '', '是' if r['in_main_table'] else '否'])

    # 统计
    from collections import Counter
    c = Counter(r['unlock_type'] for r in rows)
    print('共 %d 株，解锁类型分布:' % len(rows))
    for t, n in c.most_common():
        print('  %-18s %d' % (t, n))
    print('已入主表 %d，未入主表 %d' % (
        sum(1 for r in rows if r['in_main_table']),
        sum(1 for r in rows if not r['in_main_table'])))
    print('输出 ->', OUT_JSON)
    print('输出 ->', OUT_CSV)
    if errs:
        print('解析失败 %d 株:' % len(errs))
        for n, e in errs[:10]:
            print('  ', n, e)


if __name__ == '__main__':
    main()
