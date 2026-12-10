#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v133：从 pck 全量生成「地图格位表」native/src/orig/td_map_cells.h。

原作每张地图的 Asset/Config/Map/**/*.tres 里有一组 cellConfig：
    [sub_resource] pos = Vector4i(x0,y0,x1,y1)      1-based 闭区间矩形
                   gridType = Array[int]([1,4])      允许的种植层
    [resource]     cellConfig = Array[...]([SubResource(...), ...])
                   lineUse    = Array[int]([1,2,...]) 可用行
后写的矩形覆盖先写的（TowerDefenseBattleFeatureMap 按顺序应用），
没被任何矩形覆盖的格子默认是草地。

PLANTGRIDTYPE（TowerDefenseEnum.cs:145）：
    0 NOONE / 1 SOIL / 2 GROUND / 3 WATER / 4 AIR / 5 LILYPAD / 6 POT /
    7 SURROUND / 8 GRAVESTONE / 9 CRATER / 10 BRICK / 11 ICECAP / 12 PLANT
其中 [4] 只剩空中层 = 弹坑/瓦砾，地面植物一律不可种；
[10,4] 是屋顶瓦片/硬地，必须先放花盆；[3,4] 是水面，只能水生或垫莲叶。

移植侧原先只在 battle_map.c 手写了 9 类地图的 MAP_CELLS，亡灵村 3 张、
场外后院、河谷、溪畔等地图的瓦片/水面行完全没接。这里改为按 lv->map
短名精确查表，不依赖 MapKind 分类是否齐全。

产出一张独立头文件；不改任何既有表，也不写中间数据。
"""
import os
import re
import sys
import json
import io
import collections

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from pvztool.formats.pck_tool import Pck

ROOT = os.path.dirname(HERE)
PCK = os.path.join(ROOT, "resources", "hybrid_game",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
OUT = os.path.join(ROOT, "native", "src", "orig", "td_map_cells.h")
LEVEL_PREFIX = "Asset/Config/Level/TowerDefense/"

# 移植侧 battle_map.h 的 MAP_LAYER_* 位值（这里不 include 战斗层头文件）
GROUND, WATER, AIR, BRICK = 1, 2, 4, 8
DEFAULT_LAYERS = GROUND | AIR          # 5 = 普通草地
# v161：移植侧网格已还原原作 .tres gridNum，数组上限取 SuperBig 的 27x15。
# 此前 9x7 会把 Big 的右侧 2 列、SuperBig 的绝大部分格子直接裁掉。
MAX_COLS, MAX_ROWS = 27, 15            # battle_internal.h GRID_MAX_*

GRID_BIT = {
    0: 0,    # NOONE
    1: GROUND,   # SOIL 裸土：能种地面植物
    2: GROUND,   # GROUND 草地
    3: WATER,    # WATER 水面
    4: AIR,      # AIR 空中
    5: AIR,      # LILYPAD（地图配置里不出现）
    6: GROUND,   # POT
    7: AIR,      # SURROUND
    8: 0,        # GRAVESTONE
    9: 0,        # CRATER
    10: BRICK,   # BRICK 瓦片/硬地
    11: GROUND,  # ICECAP
    12: GROUND,  # PLANT
}

LAYER_NAME = {
    GROUND | AIR: "草地/裸土（可种）",
    WATER | AIR: "水面（仅水生或莲叶）",
    BRICK | AIR: "瓦片硬地（需花盆）",
    AIR: "废墟/弹坑（不可种地面）",
    0: "无（不可种）",
}


def parse_tres(txt):
    subs = {}
    for m in re.finditer(
            r'\[sub_resource type="Resource" id="([^"]+)"\](.*?)(?=\n\[|\Z)',
            txt, re.S):
        body = m.group(2)
        pos = re.search(r'pos\s*=\s*Vector4i\(([^)]+)\)', body, re.I)
        gt = re.search(r'gridType\s*=\s*Array\[int\]\(\[([^\]]*)\]\)', body, re.I)
        subs[m.group(1)] = (
            [int(x) for x in pos.group(1).replace(' ', '').split(',')] if pos else None,
            [int(x) for x in gt.group(1).replace(' ', '').split(',') if x != '']
            if gt else None,
        )
    order = re.search(r'cellConfig\s*=\s*Array\[[^\]]+\]\(\[([^\]]*)\]\)', txt)
    ids = re.findall(r'SubResource\("([^"]+)"\)', order.group(1)) if order else []
    lu = re.search(r'lineUse\s*=\s*Array\[int\]\(\[([^\]]*)\]\)', txt)
    line_use = ([int(x) for x in lu.group(1).replace(' ', '').split(',') if x != '']
                if lu else [])
    rects = [(subs[i][0], subs[i][1]) for i in ids
             if i in subs and subs[i][0]]
    return rects, line_use


def grid_layers(grid):
    if grid is None:
        return DEFAULT_LAYERS
    v = 0
    for g in grid:
        v |= GRID_BIT.get(g, 0)
    return v


def norm(s):
    return s.lower().replace('_', '').replace('-', '')

# 关卡名与 .tres 文件名不完全同形的少数几张（白天版省略了 Day 后缀）。
EXTRA_ALIASES = {
    'MagicGardenDay': ['MagicGarden'],
    'MagicPoolDay':   ['MagicPool'],
}


def collect_level_maps(pk):
    """全库关卡 json 里出现过的地图名（含 MapChange 事件目标）。"""
    names = set()

    def walk(o):
        if isinstance(o, dict):
            for k, v in o.items():
                if k in ('Map', 'MapName') and isinstance(v, str) and v \
                        and not v.startswith('res://'):
                    names.add(v)
                walk(v)
        elif isinstance(o, list):
            for x in o:
                walk(x)

    for e in pk.entries:
        p = e['path']
        if not p.startswith(LEVEL_PREFIX) or not p.endswith('.json') \
                or p.endswith('_D.json'):
            continue
        try:
            walk(json.loads(pk.read(e).decode('utf-8-sig')))
        except Exception:
            pass
    return names


def report_map(name, rows, rects):
    """把逐格结果压成矩形摘要，用于人工核验「哪些地方不能种」。"""
    grid = [[DEFAULT_LAYERS for _ in range(MAX_COLS)] for _ in range(rows)]
    for x0, y0, x1, y1, layers in rects:
        for y in range(y0 - 1, min(y1, rows)):
            for x in range(x0 - 1, min(x1, MAX_COLS)):
                if 0 <= y < rows and 0 <= x < MAX_COLS:
                    grid[y][x] = layers
    buckets = collections.defaultdict(list)
    for y in range(rows):
        for x in range(MAX_COLS):
            buckets[grid[y][x]].append((y + 1, x + 1))
    out = []
    for layers, cells in sorted(buckets.items(), key=lambda kv: -len(kv[1])):
        if layers == DEFAULT_LAYERS:
            continue
        out.append('    %-28s %2d 格  行/列=%s' %
                   (LAYER_NAME.get(layers, str(layers)), len(cells),
                    ','.join('%d:%d' % c for c in cells[:12]) +
                    ('…' if len(cells) > 12 else '')))
    return out


def main():
    pk = Pck(PCK)
    by_norm = collections.defaultdict(list)
    for n in collect_level_maps(pk):
        by_norm[norm(n)].append(n)

    tres = [e for e in pk.entries
            if e['path'].startswith('Asset/Config/Map/')
            and e['path'].endswith('.tres')]
    defs = []
    for e in sorted(tres, key=lambda x: x['path']):
        txt = pk.read(e).decode('utf-8', 'replace')
        raw, line_use = parse_tres(txt)
        if not raw:
            continue                              # Gradient / Rules / LightTexture
        stem = os.path.basename(e['path'])[:-5]
        short = stem.rsplit('Map', 1)[-1] if 'Map' in stem else stem
        rows = max(line_use) if line_use else 5
        rects = []
        for pos, grid in raw:
            x0, y0, x1, y1 = pos[:4]
            if x0 > MAX_COLS or y0 > MAX_ROWS:
                continue                          # 超出移植网格，运行时也到不了
            x1, y1 = min(x1, MAX_COLS), min(y1, MAX_ROWS)
            rects.append((x0, y0, x1, y1, grid_layers(grid)))
        if not rects:
            rects.append((1, 1, MAX_COLS, min(rows, MAX_ROWS), DEFAULT_LAYERS))
        aliases = sorted(set(by_norm.get(norm(short), [])) | {short}
                          | set(EXTRA_ALIASES.get(short, [])))
        defs.append(dict(short=short, src=e['path'], rows=min(rows, MAX_ROWS),
                         line_use=line_use, rects=rects, names=aliases))

    L = []
    L.append('/* td_map_cells.h —— 地图格位表（tools/gen_map_cells.py 从 pck 生成，勿手改）')
    L.append(' * v133：全量还原原作 cellConfig 的 pos + gridType，按 lv->map 短名精确查表。')
    L.append(' * v161：网格上限提到 27x15，Big 的 11 列 / SuperBig 的 27 列不再被裁掉。')
    L.append(' * PLANTGRIDTYPE 1/2=可种地面、3=水面、4=空中、10=瓦片硬地；')
    L.append(' * 只有空中层(4)的格子 = 弹坑/瓦砾，地面植物一律不可种。')
    L.append(' * layers 位值与 battle_map.h 的 MAP_LAYER_* 一致；pos 为 1-based 闭区间。 */')
    L.append('#ifndef TD_MAP_CELLS_H')
    L.append('#define TD_MAP_CELLS_H')
    L.append('')
    L.append('/* 未被任何矩形覆盖的格子默认层位（普通草地）。 */')
    L.append('#define TD_MAP_CELL_DEFAULT_LAYERS %d' % DEFAULT_LAYERS)
    L.append('')
    L.append('typedef struct {')
    L.append('    short x0, y0, x1, y1;   /* 1-based 闭区间 */')
    L.append('    unsigned char layers;   /* MAP_LAYER_* 的或 */')
    L.append('} TDMapCellRect;')
    L.append('')
    L.append('typedef struct {')
    L.append('    const char *map;        /* lv->map 短名（含大小写变体别名） */')
    L.append('    short rows;             /* 原作 lineUse 行数 */')
    L.append('    unsigned short line_use;/* 可用行位掩码（1-based 行） */')
    L.append('    short first, count;     /* TD_MAP_CELL_RECTS 下标区间 */')
    L.append('} TDMapCellDef;')
    L.append('')
    L.append('static const TDMapCellRect TD_MAP_CELL_RECTS[] = {')
    first = 0
    for d in defs:
        L.append('    /* %s */' % d['src'])
        for r in d['rects']:
            L.append('    { %d, %d, %d, %d, %d },' % r)
        d['first'] = first
        first += len(d['rects'])
    L.append('};')
    L.append('')
    L.append('static const TDMapCellDef TD_MAP_CELLS[] = {')
    for d in defs:
        mask = sum(1 << (x - 1) for x in d['line_use'] if 1 <= x <= 15)
        for nm in d['names']:
            L.append('    { %s, %d, 0x%04X, %d, %d },' %
                     (json.dumps(nm, ensure_ascii=False), d['rows'], mask,
                      d['first'], len(d['rects'])))
    L.append('};')
    L.append('')
    L.append('#define TD_MAP_CELL_COUNT ((int)(sizeof(TD_MAP_CELLS) / sizeof(TD_MAP_CELLS[0])))')
    L.append('#define TD_MAP_CELL_RECT_COUNT ((int)(sizeof(TD_MAP_CELL_RECTS) / sizeof(TD_MAP_CELL_RECTS[0])))')
    L.append('#endif /* TD_MAP_CELLS_H */')
    io.open(OUT, 'w', encoding='utf-8', newline='\n').write('\n'.join(L) + '\n')

    print('maps=%d rects=%d defs(含别名)=%d bytes=%d' %
          (len(defs), first, sum(len(d['names']) for d in defs), os.path.getsize(OUT)))
    print('== 各地图非默认格位（不可种区域） ==')
    for d in defs:
        rep = report_map(d['short'], d['rows'], d['rects'])
        if not rep:
            continue
        print('  %-34s rows=%d [%s]' % (d['short'], d['rows'], d['src'].split('/')[-1]))
        for ln in rep:
            print(ln)
    used = set(n for d in defs for n in d['names'])
    allnames = set(by_norm)
    missing = sorted(n for grp in by_norm.values() for n in grp
                     if norm(n) not in set(norm(x) for x in used))
    print('== 关卡里出现但 pck 无对应地图配置的地图名 ==')
    print('  ', missing if missing else '(none)')


if __name__ == '__main__':
    main()
