#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""临时探查：打印 plant_full.json 里若干原版植物的完整字段。"""
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

DB = os.path.join(ROOT, 'work', 'plant_full.json')


def main():
    d = json.load(open(DB, encoding='utf-8'))
    names = sys.argv[1:] or ['PlantPeaShooter', 'PlantSunFlower']
    for n in names:
        e = d.get(n)
        print('===', n, '===')
        if not e:
            print('  MISSING')
            continue
        for k, v in e.items():
            print('  %-22s %s' % (k, v))


if __name__ == '__main__':
    main()
