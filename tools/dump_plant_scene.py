#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""打印杂交版植物战斗场景的节点树（影子 / 出膛点 / 精灵锚点的真值）。

背景
----
每株植物在 pck 里有一份 `.../Character/Plant/<章节>/<角色>/Scene/
TowerDefensePlant<角色>.scn`（Godot PackedScene 二进制）。里面有：

  ShadowSprite     影子节点，position 就是「影子画在哪」（相对根 = 格中心）
  TransformPoint   精灵的变换中心
  <角色>            动画精灵节点（它的 position 决定画布锚点）
  Marker2D         出膛点（tools/gen_plant_muzzle.py 取的就是它）

这三个数就是 `battle_render.c` 里影子基线、`plant_anchor_catalog.h` 里
muzzle 的来源。怀疑某株「影子偏 / 子弹从别处冒出来」时，先在这里看真值。

用法
----
  python tools/dump_plant_scene.py PlantSunPeashooter
  python tools/dump_plant_scene.py --all            # 全量：影子相对格中心的 y 分布
  python tools/dump_plant_scene.py --shadow-table   # 输出可直接抄进 battle_shadow.h 的候选

坐标约定：x 向右、y 向下为正；根节点 = 格中心（GetMapCellPlantPos）；
数值是美术像素 = 世界单位，屏幕上要再乘 WORLD_SCALE(544/600)。
"""
import argparse
import collections
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

from pvztool.formats.pck_tool import Pck          # noqa: E402
from pvztool.formats import godot_res4            # noqa: E402
from pvztool.paths import default_pck             # noqa: E402

# Godot PackedScene 二进制里 name/type 是 names 索引 + 0x40000 高位标记
_NAME_MASK = 0xFFFF
_IDX_MASK = 0x3FFFFFFF
_HAS_PARENT = 0x40000000


def _bundled(blob):
    """取 PackedScene 的 __dict__（有的资源外面多包一层 _bundled）。"""
    pr = godot_res4.Parser(blob)
    pr.open()
    _, main = pr.read_main()
    if '_bundled' in main:
        d = main['_bundled']['__dict__']
    elif '__dict__' in main:
        d = main['__dict__']
    else:
        d = main
    return {(k.strip('"') if isinstance(k, str) else k): v for k, v in d.items()}


def parse_scene(blob):
    """返回 [{name, type, parent, props}]，parent 是节点下标（根为 -1）。

    注意 prop 的 key 是 names 的**直接**下标；name/type 带 0x40000 高位，
    必须 & 0xFFFF，否则会取到一个不存在的名字（早期探针就是这么崩的）。
    """
    b = _bundled(blob)
    names, variants, packed = b['names'], b['variants'], b['nodes']
    pos = 0
    out = []
    for _ in range(b['node_count']):
        parent, _owner, typ, name, _inst, cnt = packed[pos:pos + 6]
        pos += 6
        props = {}
        for _ in range(cnt):
            k, v = packed[pos], packed[pos + 1]
            pos += 2
            props[names[k & _IDX_MASK]] = variants[v]
        g = packed[pos]
        pos += g + 1
        # parent = -1（0xFFFFFFFF）是根；0x40000000 才表示「有父」，低 30 位是下标。
        # -1 也带这个位，所以必须先判 -1，否则会取到 1073741823 而越界。
        pi = -1
        if parent != -1 and (parent & _HAS_PARENT):
            pi = parent & _IDX_MASK
        out.append({
            'name': names[name & _NAME_MASK],
            'type': names[typ & _NAME_MASK] if typ < len(names) else 'Instance',
            'parent': pi if 0 <= pi < b['node_count'] else -1,
            'props': props,
        })
    return out


def global_pos(nodes):
    """逐节点累加 position（纯平移链；植物场景没有旋转/缩放）。"""
    cum = {}
    for i, n in enumerate(nodes):
        p = n['props'].get('position')
        loc = (float(p[0]), float(p[1])) if isinstance(p, (list, tuple)) and len(p) >= 2 else (0.0, 0.0)
        base = cum.get(n['parent'], (0.0, 0.0))
        cum[i] = (base[0] + loc[0], base[1] + loc[1])
    return cum


def scene_paths(pck):
    return [e['path'] for e in pck.entries
            if '/Character/Plant/' in e['path'] and '/Scene/' in e['path']
            and e['path'].endswith('.scn')]


def char_of(path):
    base = path.rsplit('/', 1)[-1]
    return base[len('TowerDefensePlant'):-4] if base.startswith('TowerDefensePlant') else base[:-4]


def dump_one(pck, charm):
    hits = [p for p in scene_paths(pck) if char_of(p) == charm]
    # 也接受 saveName 口径（PlantThreePeater），场景里存的是去掉 Plant 前缀的名字
    if not hits and charm.startswith('Plant'):
        alt = charm[len('Plant'):]
        hits = [p for p in scene_paths(pck) if char_of(p) == alt]
    if not hits:
        print('找不到 %s 的场景（试 --all 看看有哪些）' % charm)
        return 1
    for path in hits:
        nodes = parse_scene(pck.read(pck.find(path)))
        cum = global_pos(nodes)
        print('===== %s' % path)
        for i, n in enumerate(nodes):
            pv = n['props'].get('position')
            loc = (pv[0], pv[1]) if isinstance(pv, (list, tuple)) and len(pv) >= 2 else (0.0, 0.0)
            par = nodes[n['parent']]['name'] if n['parent'] >= 0 else '-'
            extra = ''
            if n['name'] == 'ShadowSprite':
                extra = '   <- 影子锚点（相对格中心）'
            elif n['type'] == 'Marker2D':
                extra = '   <- 出膛点（muzzle）'
            print('  %2d %-26s %-14s parent=%-22s local=(%7.2f,%7.2f) glob=(%7.2f,%7.2f)%s'
                  % (i, n['name'], n['type'], par, loc[0], loc[1], cum[i][0], cum[i][1], extra))
        sh = next((cum[i] for i, n in enumerate(nodes) if n['name'] == 'ShadowSprite'), None)
        if sh:
            # 影子相对格中心 → 相对 cell_bottom：格底 = 格中心 + (CELL_H-56)
            print('  影子：格中心下方 %.2f 世界单位；相对格底(cell_bottom) %.2f 世界单位'
                  % (sh[1], sh[1] - (98.0 - 56.0)))
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('chars', nargs='*', help='角色名，如 PlantSunPeashooter')
    ap.add_argument('--pck', default=default_pck())
    ap.add_argument('--all', action='store_true', help='统计全部植物的影子 y 分布')
    ap.add_argument('--shadow-table', action='store_true',
                    help='列出影子 y 不是主流的株（候选逐株修正）')
    a = ap.parse_args()

    pck = Pck(a.pck)
    if a.all or a.shadow_table:
        rows = []
        for path in scene_paths(pck):
            try:
                nodes = parse_scene(pck.read(pck.find(path)))
            except Exception:
                continue
            cum = global_pos(nodes)
            sh = next((cum[i] for i, n in enumerate(nodes) if n['name'] == 'ShadowSprite'), None)
            if sh is None:
                continue
            rows.append((char_of(path), sh))
        cnt = collections.Counter(round(s[1], 1) for _, s in rows)
        print('影子相对格中心的 y 分布（样本 %d）：' % len(rows))
        for y, n in sorted(cnt.items()):
            print('  y=%-7s %d 株' % (y, n))
        if a.shadow_table:
            print('\n非主流（y != 30）明细：')
            for name, s in sorted(rows):
                if abs(s[1] - 30.0) > 0.01:
                    print('  %-26s (%7.2f, %7.2f)' % (name, s[0], s[1]))
        return 0

    if not a.chars:
        ap.print_help()
        return 1
    rc = 0
    for c in a.chars:
        rc |= dump_one(pck, c)
    return rc


if __name__ == '__main__':
    sys.exit(main())
