#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""为「可被模仿的原版植物」烘焙灰度 Idle 页。

【v135 起已弃用，不要再跑】灰层改由
`native/src/rendering/sprite_desaturate.c` 在纹理解码后原地降饱和
（HSL 的 S=0，L / 色相 / alpha 不变），运行时不再读取本脚本产物。
本脚本的 BT.601 亮度加权 y=0.299R+0.587G+0.114B 既改明度又丢色相，
还与选卡那套 HSL 版互相矛盾；产物保留在磁盘上只作回归对照样本，
`native/package_data.py` / CMakeLists 已不再把它打进包。

原版 PvZ1 的模仿者变身后靠 `SetSpriteGroupShaderParameter("imitater", true)`
把整株精灵去饱和。vita2d 是固定管线，没有自定义 shader，所以在烘焙期把
Idle 每一页转成灰度，运行时按 `plants_anim_gray/<Plant>/Idle__partNNN.png`
取图即可，效果和 shader 染灰一致，代价只是多一份图。

范围：GeneralPlant/Original 卡池里的全部植物，排除模仿者自己（68 株，
390 页，源图 12.6MB，灰度后在 8MB 以内）。

用法：
    python3 tools/bake_imitater_gray.py            # 只补缺失
    python3 tools/bake_imitater_gray.py --force    # 全部重烘
"""
import argparse
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from pvztool.image.png_mini import read_png, write_png  # noqa: E402

SRC = os.path.join(ROOT, 'native', 'assets', 'game', 'plants_anim')
DST = os.path.join(ROOT, 'native', 'assets', 'game', 'plants_anim_gray')


def imitatable_plants():
    """与 scene_pick.c::rebuild_imitater_pool 同一口径。"""
    src = open(os.path.join(ROOT, 'native/src/orig/td_plant.h'), encoding='utf-8').read()
    plants = set(re.findall(
        r'\{\s*"(Plant\w+)"',
        re.search(r'TD_PLANTS\[\] = \{(.*?)\n\};', src, re.S).group(1)))
    cats = open(os.path.join(ROOT, 'native/src/orig/td_packet_categories.h'),
                encoding='utf-8').read()
    seen, out = set(), []
    for bank, cat, name in re.findall(r'\{"(\w+)",\s*"(\w+)",\s*"(Plant\w+)"\}', cats):
        if bank != 'GeneralPlant' or cat != 'Original':
            continue
        if name == 'PlantLmitater' or name in seen or name not in plants:
            continue
        seen.add(name)
        out.append(name)
    return out


def to_gray(rgba):
    """按 ITU-R BT.601 亮度去饱和，alpha 原样保留。"""
    out = bytearray(len(rgba))
    for i in range(0, len(rgba), 4):
        a = rgba[i + 3]
        if not a:
            continue
        y = (rgba[i] * 299 + rgba[i + 1] * 587 + rgba[i + 2] * 114) // 1000
        out[i] = out[i + 1] = out[i + 2] = y
        out[i + 3] = a
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--force', action='store_true', help='已有文件也重新烘焙')
    args = ap.parse_args()

    names = imitatable_plants()
    made = skipped = missing = 0
    total = 0
    for name in names:
        char = name[5:]
        srcdir = os.path.join(SRC, char)
        if not os.path.isdir(srcdir):
            missing += 1
            print('  跳过（无源目录）:', name)
            continue
        pages = sorted(f for f in os.listdir(srcdir)
                       if f.startswith('Idle__part') and f.endswith('.png'))
        if not pages:
            missing += 1
            print('  跳过（无 Idle 页）:', name)
            continue
        dstdir = os.path.join(DST, char)
        os.makedirs(dstdir, exist_ok=True)
        for page in pages:
            dstpath = os.path.join(dstdir, page)
            if not args.force and os.path.exists(dstpath):
                skipped += 1
                continue
            w, h, data = read_png(os.path.join(srcdir, page))
            write_png(dstpath, w, h, to_gray(data))
            made += 1
            total += os.path.getsize(dstpath)

    size = 0
    for dirpath, _dirs, files in os.walk(DST):
        for f in files:
            size += os.path.getsize(os.path.join(dirpath, f))
    print('可模仿株数 %d；新烘 %d 页 / 跳过 %d / 缺源 %d' % (len(names), made, skipped, missing))
    print('plants_anim_gray 合计 %.1f MB' % (size / 1048576.0))


if __name__ == '__main__':
    main()
