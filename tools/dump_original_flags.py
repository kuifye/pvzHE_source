#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""探查：列出待补原版植物在 TD_PLANT_META 里的能力标签。"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

AF = {
    0x1: 'FLOAT', 0x2: 'SHIELD', 0x4: 'SHOOT', 0x8: 'PRODUCE',
    0x10: 'LAND', 0x20: 'WATER', 0x40: 'LILY', 0x80: 'POT',
    0x100: 'EXTEND', 0x200: 'TRACK', 0x400: 'LOB', 0x800: 'MAGNET',
    0x1000: 'SQUASH', 0x2000: 'CHOMPER', 0x4000: 'BLOVER',
    0x8000: 'MINE', 0x10000: 'ONESHOT', 0x20000: 'EXPLODE',
    0x40000: 'DEATH', 0x80000: 'MULTI', 0x100000: 'ALLLINE',
    0x200000: 'OFFSET', 0x400000: 'MELEE', 0x800000: 'MELEE_AREA',
    0x1000000: 'MELEE_ALL', 0x2000000: 'SPIKE', 0x4000000: 'NOEAT',
}

RE_META = re.compile(
    r'\s*\{\s*"([^"]*)",\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*'
    r'(\d+),\s*(\d+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*'
    r'([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*(\d+),'
    r'\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),'
    r'\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f\s*\}')


def main():
    meta = open(os.path.join(ROOT, 'native/src/orig/td_plant_meta.h'),
                encoding='utf-8').read()
    m = re.search(r'TD_PLANT_META\[\] = \{(.*?)\n\};', meta, re.S)
    M = {}
    for ln in m.group(1).split('\n'):
        mm = RE_META.match(ln)
        if mm:
            M[mm.group(1)] = int(mm.group(2), 16)
    todo = json.load(open(os.path.join(ROOT, 'work', 'original_plants.json'),
                           encoding='utf-8'))
    for n in todo:
        f = M.get(n, 0)
        tags = [v for k, v in sorted(AF.items()) if f & k]
        print('%-26s 0x%08X %s' % (n, f, ','.join(tags)))


if __name__ == '__main__':
    main()
