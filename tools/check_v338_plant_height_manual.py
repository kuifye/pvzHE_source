#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v338 校验：手工追加植物必须有高度登记，否则敌方直线弹能打到它。

背景
----
敌方**直线弹**命中植物前会过一道高度闸（`battle.c: zombie_bullet_reaches_plant`）：

    return pb_plant_height(p->type) >= ZOMBIE_BULLET_HEIGHT_BAND;   /* NORMAL=2 */

`pb_plant_height()` 查 `orig/td_plant_height.h`，表外一律回落 NORMAL(2)。
而那张表由 `tools/gen_plant_height.py` 从 `work/plant_full.json` 生成 ——
只存在于 `td_plant.h` 的手工株（v246 小喷菇丛、v267 盛水陶盆）在 json 里
查不到，于是被当成普通高度，僵尸豌豆就打得到。

用户 2026-11-26 反馈的就是这个：小喷菇丛会被僵尸子弹打，普通小喷菇不会。

本脚本把「手工株必须登记」变成断言：
  1. td_plant.h 里所有 saveName，凡不在 plant_full.json 的，都必须出现在
     gen_plant_height.py 的 MANUAL_HEIGHTS 里；
  2. 这些名字必须在生成出来的 td_plant_height.h 里，且值等于登记值；
  3. 小喷菇丛 / 盛水陶盆按用户口径必须是 LOW(1)，且 pb_plant_height 的
     默认值仍是 NORMAL(2)（否则整条闸失效，所有表外植物又都能被弹打）。
"""
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TD_PLANT = os.path.join(ROOT, 'native', 'src', 'orig', 'td_plant.h')
TD_HEIGHT = os.path.join(ROOT, 'native', 'src', 'orig', 'td_plant_height.h')
GEN = os.path.join(ROOT, 'tools', 'gen_plant_height.py')
JSON = os.path.join(ROOT, 'work', 'plant_full.json')
BATTLE_C = os.path.join(ROOT, 'native', 'src', 'battle', 'battle.c')

H_GROUND, H_LOW, H_NORMAL, H_TALL = 0, 1, 2, 3
CMAP = {'GROUND': H_GROUND, 'LOW': H_LOW, 'NORMAL': H_NORMAL, 'TALL': H_TALL}
# 用户口径：小喷菇丛「和普通小喷菇一样矮，和花盆一样」。
MUST_BE_LOW = {
    'PlantPuffShroomCluster': '小喷菇丛（母本 PlantPuffShroom 是 LOW）',
    'PlantWaterPot': '盛水陶盆（花盆类，与 PlantPot 同为 LOW）',
}

errors = []
warns = []


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


def main():
    plant_h = read(TD_PLANT)
    save_names = set(re.findall(r'^\s*\{\s*"(Plant[A-Za-z0-9_]+)"\s*,', plant_h, re.M))
    if not save_names:
        errors.append('td_plant.h 里没解析到任何 saveName')

    data = json.loads(read(JSON))
    gen_src = read(GEN)
    height_h = read(TD_HEIGHT)

    # --- 1. 生成器里的 MANUAL_HEIGHTS ---------------------------------------
    m = re.search(r'MANUAL_HEIGHTS\s*=\s*\{(.*?)\n\}', gen_src, re.S)
    if not m:
        errors.append('gen_plant_height.py 里找不到 MANUAL_HEIGHTS 字典')
        manual = {}
    else:
        manual = {n: CMAP[v] for n, v in
                  re.findall(r'"(Plant[A-Za-z0-9_]+)"\s*:\s*(?:H_)?(GROUND|LOW|NORMAL|TALL)',
                             m.group(1))}

    # --- 2. 生成表里的实际内容 ----------------------------------------------
    table = {n: int(v) for n, v in
             re.findall(r'\{\s*"(Plant[A-Za-z0-9_]+)"\s*,\s*(\d+)\s*\}', height_h)}

    # --- 3. json 里查不到的手工株，必须登记 ---------------------------------
    hand_made = sorted(n for n in save_names if n not in data)
    for n in hand_made:
        if n not in manual:
            errors.append('手工株 %s 在 td_plant.h 里，但没登记 MANUAL_HEIGHTS '
                          '-> pb_plant_height() 回落 NORMAL，敌方直线弹会打到它' % n)
            continue
        if table.get(n) != manual[n]:
            errors.append('手工株 %s 登记 %d，生成表里是 %s（生成器没重跑？）'
                          % (n, manual[n], table.get(n)))

    # --- 4. 用户点名的两株必须是 LOW ----------------------------------------
    for n, why in MUST_BE_LOW.items():
        if n not in save_names:
            warns.append('%s 不在 td_plant.h（改名了？）' % n)
            continue
        if table.get(n) != H_LOW:
            errors.append('%s 高度应为 LOW(%d)，实际 %s —— %s'
                          % (n, H_LOW, table.get(n), why))

    # --- 5. 默认值必须还是 NORMAL，且闸门仍按 pb_plant_height 判 ------------
    if 'return TD_HEIGHT_NORMAL;' not in height_h:
        errors.append('td_plant_height.h 的默认返回值不再是 TD_HEIGHT_NORMAL')
    battle = read(BATTLE_C)
    if 'pb_plant_height(p->type) >= ZOMBIE_BULLET_HEIGHT_BAND' not in battle:
        errors.append('battle.c 的 zombie_bullet_reaches_plant() 高度闸不见了/被改写')
    if '#define ZOMBIE_BULLET_HEIGHT_BAND PB_BULLET_BAND_NORMAL' not in battle:
        errors.append('ZOMBIE_BULLET_HEIGHT_BAND 不再是 NORMAL(2)')

    print('td_plant.h 株数 %d / json 条目 %d / 手工株 %d / 高度表条目 %d'
          % (len(save_names), len(data), len(hand_made), len(table)))
    for n in hand_made:
        print('  手工株 %-24s height=%s' % (n, table.get(n)))
    for w in warns:
        print('  WARN %s' % w)
    for e in errors:
        print('  FAIL %s' % e)
    print('失败项 %d' % len(errors) if errors else '全部通过')
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
