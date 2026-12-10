#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把 N:\\project\\卡图参考 的杂交版卡图立绘裁区烘焙进现有选卡图集。

背景
----
选卡卡面是「卡框 PacketNormal.png + plant_cards_original.png 图集里 64x64 的
植物立绘切片」两层。现有立绘切片来自原版 PvZ1（*Custom0.png 合成立绘），
清晰度一般。维护者提供杂交版自制卡图（N:\\project\\卡图参考 6 个子目录），
每张约 116x163，其中 (8,22)-(108,120) 这个 100x98 矩形是「去掉外框和费用条
的单纯立绘区」（带杂交版卡面自带的浅色圆角衬底，保留不抠）。

本脚本把每张命中植物的立绘裁区缩到 64x64，替换现有图集 plant_cards_original.png
里对应植物的那一格；未命中的植物（保龄球/逻辑变体，参考卡图没有）保留现有
切片不动。坐标表 plant_card_art.h 不变（仍是 name/x/y 三字段、354 条、64 网格
对齐），因此渲染层零改动。

映射
----
参考卡图文件名是中文名，TD_PLANTS 的 cnName 也是中文名，一一对应。少数原版
植物参考卡图用简称（「冰瓜投手」「叶子保护伞」「模仿者」等），靠 ALIAS 表把
简称映射回 saveName。

用法（仓库根目录，需在编译机跑，Windows 缺 Pillow）：
    python3 tools/bake_card_reference.py --ref '/mnt/nas/project/卡图参考'
    python3 tools/bake_card_reference.py --ref ... --dry-run
输出：
    native/assets/game/pick/plant_cards_original.png    （原地替换立绘切片）
    native/assets/game/pick_gray/plant_cards_original.png （v135 起已弃用：
        灰图由 sprite_desaturate.c 运行时生成，这里保留写出仅为兼容旧流程，
        不再打进 VPK，也不参与正确性校验）
    work/plant_cards_reference_manifest.json            （映射留档）
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, ROOT)

try:
    from PIL import Image
except ImportError:
    from pvztool.image.png_mini import Image

TD_PLANT_H = os.path.join(ROOT, 'native', 'src', 'orig', 'td_plant.h')
CARD_INDEX = os.path.join(ROOT, 'native', 'src', 'scenes', 'plant_card_art.h')
CARD_ATLAS = os.path.join(ROOT, 'native', 'assets', 'game', 'pick',
                          'plant_cards_original.png')
CARD_ATLAS_GRAY = os.path.join(ROOT, 'native', 'assets', 'game', 'pick_gray',
                               'plant_cards_original.png')
MANIFEST = os.path.join(ROOT, 'work', 'plant_cards_reference_manifest.json')

# 立绘裁区（卡图左上角原点，右 x 下 y）：(x0,y0)-(x1,y1)，100x98 纯立绘
CROP = (8, 22, 108, 120)
CELL = 64

# 原版植物简称 -> saveName（参考卡图用简称，TD_PLANTS 用杂交版全名）。
ALIAS = {
    '冰瓜投手': 'PlantWinterMelon',
    '叶子保护伞': 'PlantUmbrellaleaf',
    '地刺': 'PlantSpikeRock',
    '模仿者': 'PlantLmitater',
    '磁力菇': 'PlantMagnetsShroom',
    '阳光菇': 'PlantSunShroom',
}


def parse_plants():
    txt = open(TD_PLANT_H, encoding='utf-8').read()
    start = txt.find('static const TowerDefensePlantRow TD_PLANTS[] = {')
    body = txt[start:txt.find('\n};', start)]
    rows = []
    for line in body.splitlines():
        s = line.strip()
        if not s.startswith('{ "'):
            continue
        m = re.match(r'\{ "(Plant\w+)", "([^"]*)"', s)
        if m:
            rows.append((m.group(1), m.group(2)))
    return rows


def parse_index():
    """读现有坐标表，返回 {saveName: (x, y)}（按文件顺序）。"""
    txt = open(CARD_INDEX, encoding='utf-8').read()
    return re.findall(r'\{"(Plant\w+)", (\d+), (\d+)\}', txt)


def collect_ref(ref_dir):
    """返回 {中文名: (稀有度目录, 绝对路径)}。同名跨目录时后见覆盖前见。"""
    ref = {}
    for d in sorted(os.listdir(ref_dir)):
        dd = os.path.join(ref_dir, d)
        if not os.path.isdir(dd):
            continue
        for f in os.listdir(dd):
            if f.lower().endswith('.png'):
                ref[f[:-4]] = (d, os.path.join(dd, f))
    return ref


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--ref', required=True,
                    help='参考卡图根目录（含 6 个稀有度子目录）')
    ap.add_argument('--dry-run', action='store_true',
                    help='只打印映射，不写文件')
    args = ap.parse_args()

    plants = parse_plants()
    ref = collect_ref(args.ref)
    index = parse_index()          # [(saveName, x, y)]，文件顺序
    index_map = {n: (int(x), int(y)) for n, x, y in index}
    cn2save = {cn: sv for sv, cn in plants}

    # saveName -> 参考卡图路径（直接命中 + 别名命中）
    save2ref = {}
    alias_hit = []
    for sv, cn in plants:
        if cn in ref:
            save2ref[sv] = ref[cn][1]
    for alias_cn, sv in ALIAS.items():
        if sv not in save2ref and alias_cn in ref:
            save2ref[sv] = ref[alias_cn][1]
            alias_hit.append((alias_cn, sv))

    # 命中但不在现有坐标表里的（异常，仅报告）
    hit_saves = set(save2ref)
    index_saves = set(index_map)
    in_index = [sv for sv in hit_saves if sv in index_saves]
    not_in_index = [sv for sv in hit_saves if sv not in index_saves]
    missing = [sv for sv, cn in plants
               if sv not in save2ref and sv in index_saves]
    ref_unused = sorted(set(ref) - {cn for cn in ref
                                    if cn2save.get(cn) in save2ref})

    if args.dry_run:
        print('命中(直接+别名) = %d，其中在现有坐标表 = %d，不在 = %d'
              % (len(hit_saves), len(in_index), len(not_in_index)))
        print('未命中(沿用现有切片) = %d' % len(missing))
        print('参考卡图未用 = %d' % len(ref_unused))
        if alias_hit:
            print('--- 别名命中 ---')
            for cn, sv in alias_hit:
                print('  %s -> %s' % (cn, sv))
        if not_in_index:
            print('--- 命中但不在坐标表(会跳过) ---')
            for sv in not_in_index:
                print('  %s' % sv)
        print('--- 未命中植物 ---')
        for sv in missing:
            print('  %s' % sv)
        print('--- 参考卡图未用 ---')
        for cn in ref_unused:
            print('  %s (%s)' % (cn, ref[cn][0]))
        return

    # 以现有图集为基底，替换命中植物的 64x64 格
    atlas = Image.open(CARD_ATLAS).convert('RGBA')
    replaced = 0
    for sv, (x, y) in index_map.items():
        if sv not in save2ref:
            continue
        im = Image.open(save2ref[sv]).convert('RGBA')
        crop = im.crop(CROP).resize((CELL, CELL), Image.LANCZOS)
        atlas.alpha_composite(crop, (x, y))
        replaced += 1

    atlas.save(CARD_ATLAS)

    # 灰度版（模仿者灰层）：与彩色版同布局，去饱和
    try:
        gray = atlas.convert('L').convert('RGBA')
        gray.putalpha(atlas.split()[3])
        gray.save(CARD_ATLAS_GRAY)
    except Exception as e:
        print('灰度图集生成失败（可忽略）: %s' % e)

    with open(MANIFEST, 'w', encoding='utf-8') as f:
        json.dump({
            'replaced': replaced,
            'crop': list(CROP),
            'cell': CELL,
            'not_in_index': not_in_index,
            'missing': missing,
            'alias_hit': [{'cn': c, 'saveName': s} for c, s in alias_hit],
            'ref_unused': [{'cn': c, 'dir': ref[c][0]} for c in ref_unused],
        }, f, ensure_ascii=False, indent=2)

    print('已替换 %d 格（图集尺寸不变，坐标表不变）' % replaced)
    print('未命中 %d、命中但不在坐标表 %d、参考卡图未用 %d'
          % (len(missing), len(not_in_index), len(ref_unused)))


if __name__ == '__main__':
    main()
