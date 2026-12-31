#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""探查：解析原作 TowerDefensePacketInit.json 的植物卡条目结构。"""
import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

d = json.load(open(os.path.join(ROOT, 'work', 'packet_init.json'), encoding='utf-8'))
plant_keys = [k for k in d if k.startswith('Plant')]
print('Plant* 键:', len(plant_keys))
for k in ('PlantCornpult', 'PlantBlover', 'PlantCaltrop', 'PlantCabbagepult',
          'PlantMagnetsShroom', 'PlantUmbrellaleaf', 'PlantPeaShooter',
          'PlantLmitater', 'PlantWallnutBowling'):
    v = d.get(k)
    print('=== %s ===' % k)
    print('  ', json.dumps(v, ensure_ascii=False)[:400] if v is not None else 'MISSING')
print()
print('非 Plant 键样例:')
for k in list(d)[:3]:
    print('  ', k, json.dumps(d[k], ensure_ascii=False)[:120])
