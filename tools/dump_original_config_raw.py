#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""探查：全量扫原版植物的 Config .res，看 cost / hitpoints 等字段的实际覆盖。

plant_full.json 里 7 株没有 cost（_src.cost = None），说明解析时
Config .res 里没有该字段。但这可能是解析器漏读，所以这里直接用
godot_res4 逐个读 Config .res 的原始 props，确认字段到底在不在。
"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

from pvztool.formats import godot_res4 as G  # noqa: E402

PCK_ROOT = os.path.join(ROOT, 'work', 'pck_extract', '.godot', 'exported',
                        'gameplay', 'Asset', 'Anime', 'Character', 'Plant')

KEYS = ('cost', 'hitpoints', 'packetCooldown', 'fireInterval', 'fireNum',
        'projectileName', 'produceInterval', 'sunNum', 'collisionFlags',
        'maskFlags', 'homeWorld')


def main():
    todo = json.load(open(os.path.join(ROOT, 'work', 'original_plants.json'),
                           encoding='utf-8'))
    plants = json.load(open(os.path.join(ROOT, 'work', 'plant_full.json'),
                             encoding='utf-8'))
    for name in todo:
        rel = plants.get(name, {}).get('path', '')
        if not rel:
            print('%-26s no path' % name)
            continue
        f = os.path.join(ROOT, 'work', 'pck_extract', rel)
        if not os.path.isfile(f):
            print('%-26s file missing' % name)
            continue
        try:
            pr = G.load_file(f)
            for pth, rtype, props in pr.read_all():
                got = {k: props.get(k) for k in KEYS if k in props}
                miss = [k for k in KEYS if k not in props]
                print('%-26s %s' % (name, json.dumps(got, ensure_ascii=False)))
                if miss:
                    print('%-26s 缺: %s' % ('', ','.join(miss)))
        except Exception as e:
            print('%-26s ERR %s' % (name, e))


if __name__ == '__main__':
    main()
