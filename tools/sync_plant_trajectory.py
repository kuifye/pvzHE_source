#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把 TD_PLANTS[].trajectory 同步成 TD_PLANT_META[] 的权威值。

为什么会有两张表、为什么必须同步：
  - `orig/td_plant_meta.h` 的 trajectory 由 `tools/plant_attrs.py` 从**每一发
    fire config 的 fireMethodFlags** 推出（0x20=TRACK / 0x02=LOB / 0x01=LINE），
    与反编译源码 `TowerDefenseProjectileCreateData.BuildConfig()` 的判据一致。
  - `orig/td_plant.h` 的 `TD_PLANTS[]` 是更早的生成脚本（gen_assets_v11.py）产物，
    它的 trajectory 列来自旧的启发式，**运行时真正被 `pb_shot()` 读的就是这一列**
    （`meta_get()` → `row_of()` → `TD_PLANTS[type]`）。
  - 结果：飞镖/豌豆一类射手被判成抛射（射出去的豌豆走抛物线），投手反被判直线。
    2026-11-05 用户报「汉堡射手发西瓜旋转飞出去 / 很多射手都这样」，根因在这里。

本脚本只改**这一个列**，别的一律不动；保留 CRLF 与原有排版。
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PLANT_H = ROOT / 'native/src/orig/td_plant.h'
META_H = ROOT / 'native/src/orig/td_plant_meta.h'
TRAJ_COL = 17          # 捕获组内下标：0=cnName 1=cost … 17=trajectory


def read(path):
    return path.read_bytes().decode('utf-8')


def parse_meta():
    txt = read(META_H)
    blk = txt.split('static const TowerDefensePlantMeta TD_PLANT_META[]', 1)[1]
    out = {}
    for m in re.finditer(r'\{\s*"(Plant[^"]+)",\s*([^}]*)\}', blk):
        parts = [p.strip() for p in m.group(2).split(',')]
        if len(parts) < 20:
            continue
        out[m.group(1)] = parts[3]
    return out


def main(apply):
    meta = parse_meta()
    txt = read(PLANT_H)
    head, sep, tail = txt.partition('static const TowerDefensePlantRow TD_PLANTS[]')
    if not sep:
        sys.exit('TD_PLANTS 表没找到')
    diffs = []

    def fix(m):
        name = m.group(1)
        parts = m.group(2).split(',')
        if len(parts) <= TRAJ_COL or name not in meta:
            return m.group(0)
        want = meta[name]
        have = parts[TRAJ_COL].strip()
        if have == want:
            return m.group(0)
        diffs.append((name, have, want))
        lead = parts[TRAJ_COL][:len(parts[TRAJ_COL]) - len(parts[TRAJ_COL].lstrip())]
        parts[TRAJ_COL] = ' %s ' % want if lead else ' %s' % want
        return '{ "%s",%s}' % (name, ','.join(parts))

    tail = re.sub(r'\{\s*"(Plant[^"]+)",\s*([^}]*)\}', fix, tail)
    print('需要同步：%d 条' % len(diffs))
    for name, have, want in diffs:
        print('  %-28s %s -> %s' % (name, have, want))
    if not apply:
        print('\n(dry-run，未写盘；加 --apply 生效)')
        return 0
    if not diffs:
        print('已是最新，无需写盘')
        return 0
    out = head + sep + tail
    PLANT_H.write_bytes(out.replace('\r\n', '\n').replace('\n', '\r\n').encode('utf-8'))
    print('\n已写回 %s（CRLF）' % PLANT_H)
    return 0


if __name__ == '__main__':
    sys.exit(main('--apply' in sys.argv))
