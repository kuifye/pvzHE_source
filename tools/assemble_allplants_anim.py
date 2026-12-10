#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把 gen-allplants-* 三个烘焙产物合并进正式动画源 native/assets/game/plants_anim。

产物（互不重叠，均已校验）：
  * work/gen-allplants-attack/plants_anim      112 角色（Idle+Fire 共用并集画布，权威版）
  * work/gen-allplants-multinode-v2/plants_anim 12 角色（多节点）
  * work/gen-allplants-idle/plants_anim         86 角色（纯待机）

合并规则（幂等、不丢 clip）：
  1. 角色目录不存在 -> 整目录复制
  2. 角色目录已存在 -> 只按 clip 覆盖同 clip 的 part 文件，
     保留正式源里产物没有的 clip（例如 MagnetShroomDM 的 Shooting）。
     覆盖前先清掉该 clip 的旧 part 文件，避免帧数变化残留。
"""
import argparse
import os
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / 'native/assets/game/plants_anim'

BAKES = [
    ROOT / 'work/gen-allplants-attack/plants_anim',
    ROOT / 'work/gen-allplants-multinode-v2/plants_anim',
    ROOT / 'work/gen-allplants-idle/plants_anim',
]


def clip_of(fname):
    return fname.split('__part')[0]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dry-run', action='store_true')
    args = ap.parse_args()

    added_dirs = []
    merged_dirs = []
    for bake in BAKES:
        if not bake.is_dir():
            print('跳过（不存在）: %s' % bake)
            continue
        for name in sorted(os.listdir(bake)):
            bdir = bake / name
            if not bdir.is_dir():
                continue
            sdir = SRC / name
            if not sdir.is_dir():
                added_dirs.append((name, bake))
                continue
            merged_dirs.append((name, bake))

    print('新增角色 %d 个，合并角色 %d 个' % (len(added_dirs), len(merged_dirs)))
    for name, bake in added_dirs:
        print('  + %-22s <- %s' % (name, bake.name))
    for name, bake in merged_dirs:
        print('  ~ %-22s <- %s' % (name, bake.name))

    if args.dry_run:
        return

    n_add = n_merge = 0
    for name, bake in added_dirs:
        shutil.copytree(bake / name, SRC / name)
        n_add += 1
    for name, bake in merged_dirs:
        bdir = bake / name
        sdir = SRC / name
        # 产物里有哪些 clip，就覆盖哪些 clip
        clips = {clip_of(f) for f in os.listdir(bdir)}
        for clip in clips:
            # 清掉正式源该 clip 的旧 part
            for f in os.listdir(sdir):
                if clip_of(f) == clip:
                    os.remove(sdir / f)
            # 复制产物该 clip 的 part
            for f in sorted(os.listdir(bdir)):
                if clip_of(f) == clip:
                    shutil.copy2(bdir / f, sdir / f)
        n_merge += 1

    print('完成：新增 %d，合并 %d' % (n_add, n_merge))


if __name__ == '__main__':
    main()
