#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
批量抽取杂交版所有植物 / 僵尸的真实配置 -> work/plant_db.json / work/zombie_db.json

数值来源：pck 内 .res 二进制资源（由 godot_res4.py 按引擎源码严格解析）。
.res 只存「覆盖值」，未覆盖的走 C# 类字段初始值 —— 那部分由 td_plant.h 里转写的宏提供。
"""
import sys
import os
import json
import collections

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
import godot_res4

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'


def collect(p, pred, label):
    out = []
    for e in p.entries:
        if pred(e['path']):
            try:
                pr = godot_res4.Parser(p.read(e))
                pr.open()
                rtype, props = pr.read_main()
            except Exception as ex:
                out.append({'path': e['path'], 'error': '%s: %s' % (type(ex).__name__, ex)})
                continue
            out.append({
                'path': e['path'],
                'type': rtype,
                'script_class': pr.script_class,
                'props': props,
            })
    print('%s: %d 个，成功 %d，失败 %d' % (
        label, len(out),
        sum(1 for x in out if 'error' not in x),
        sum(1 for x in out if 'error' in x)))
    return out


def main():
    p = Pck(PCK)

    plants = collect(p, lambda s: '/Character/Plant/' in s and s.endswith('.res')
                     and '/Config/' in s, '植物 Config')
    zombies = collect(p, lambda s: '/Character/Zombie/' in s and s.endswith('.res')
                      and '/Config/' in s, '僵尸 Config')
    produce = collect(p, lambda s: 'ProduceComponent/Definitions' in s and s.endswith('.res'),
                      'Produce 组件')
    packets = collect(p, lambda s: '/Character/Plant/' in s and s.endswith('.res')
                      and '/Packet/' in s, '种子卡 Packet')

    json.dump(plants, open('work/plant_db.json', 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    json.dump(zombies, open('work/zombie_db.json', 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    json.dump(produce, open('work/produce_db.json', 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    json.dump(packets, open('work/packet_db.json', 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)

    # 属性出现频次，用于确认哪些字段真的被覆盖
    keys = collections.Counter()
    for x in plants:
        if 'error' in x:
            continue
        for k in x['props']:
            keys[k] += 1
    print('\n植物配置里出现的属性字段（次数）:')
    for k, v in keys.most_common(40):
        print('  %-34s %d' % (k, v))


if __name__ == '__main__':
    main()
