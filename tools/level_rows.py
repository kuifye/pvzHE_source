# -*- coding: utf-8 -*-
"""关卡行状态解析器（修正版）：按原作源码语义模拟每个关卡的
「车道可用性(lineUse)」与「每行可种植格类型(gridType)」。

原作机制（全部来自反编译源码）：
  1) 地图配置 lineUse 默认全开（Frontlawn*.tres: lineUse = [1,2,3,4,5]）
  2) 地图配置 cellConfig[0].gridType 决定每行能种什么：
       - Frontlawn（普通前院）无 gridType 字段 -> TowerDefenseCellConfig 默认
         GROUND+AIR，五行全可种
       - FrontlawnEmpty（裸地）gridType=[SOIL(1), AIR(4)] -> 裸土，只能种
         plantGridType 含 SOIL 的植物（睡莲等）
  3) 关卡 EventInit 的 LineUseSet(line, open) 开/关某行
  4) 关卡 EventReady 的 Row1Create / Row3CreateFromRow1 / Row5CreateFromRow3
     会 SetMapLineUse(...) 且 SetMapGridType(GROUND+AIR) 打开对应行
  5) ShowRow1/3/5 直接调 Row1Finish/Row3Finish/Row5Finish，效果同上

判定依据（TowerDefenseCellInstance.CanPacketPlant:989）：
  植物 plantGridType 含 ALL -> 任意格可种
  否则要求植物 plantGridType 与格子 gridType 有交集

line 是 1-based（SetLineUse 拒绝 line<1）。
"""
import sys, json, os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'

NOONE, SOIL, GROUND, WATER, AIR = 0, 1, 2, 3, 4
ALL = -1

# Row*Finish / Row*Create 打开的行（照抄 TowerDefenseMapFrontlawnEmpty.cs）
ROWS_FOR = {
    'Row1Finish':         [3],
    'Row3Finish':         [2, 3, 4],
    'Row5Finish':         [1, 2, 3, 4, 5],
    'ShowRow1':           [3],
    'ShowRow3':           [2, 3, 4],
    'ShowRow5':           [1, 2, 3, 4, 5],
    'Row1Create':         [3],
    'Row3CreateFromRow1': [2, 3, 4],
    'Row5CreateFromRow3': [1, 2, 3, 4, 5],
}

MAP_TRES = {
    'Frontlawn':           'FrontlawnMapFrontlawn',
    'FrontlawnEmpty':      'FrontlawnMapFrontlawnEmpty',
    'FrontlawnNight':      'FrontlawnMapFrontlawnNight',
    'FrontlawnNightEmpty': 'FrontlawnMapFrontlawnNightEmpty',
    'FrontlawnAfternoon':  'FrontlawnMapFrontlawnAfternoon',
    'FrontlawnPool':       'FrontlawnMapFrontlawnPool',
    'FrontlawnFog':        'FrontlawnMapFrontlawnFog',
}


def _ints_in(text):
    """从 '[1, 2, 3]' 这样的文本里抽出整数（要剥掉方括号，
    否则 '[1'.isdigit() 为 False，首尾两个数会被丢掉）"""
    seg = text.replace('[', ' ').replace(']', ' ').replace(',', ' ')
    return [int(x) for x in seg.split() if x.lstrip('-').isdigit()]


def map_grid_types(p, map_name):
    """读地图 .tres，返回 (lineuse_rows, {row: set(gridType)})"""
    res = MAP_TRES.get(map_name)
    e = p.find('Asset/Config/Map/Frontlawn/Config/%s.tres' % res) if res else None
    if not e:
        # 未知地图：按普通前院处理（GROUND+AIR，五行）
        return set(range(1, 6)), {r: {GROUND, AIR} for r in range(1, 6)}
    t = p.read(e).decode('utf-8', 'replace')

    lineuse = set(range(1, 6))
    i = t.find('lineUse = Array[int](')
    if i >= 0:
        j = t.find(')', i)
        lineuse = set(_ints_in(t[i + len('lineUse = Array[int]('):j]))

    # cellConfig 的 pos = Vector4i(x1, y1, x2, y2)；gridType 作用于该矩形
    types = {GROUND, AIR}          # TowerDefenseCellConfig 默认
    i = t.find('gridType = Array[int](')
    if i >= 0:
        j = t.find(')', i)
        got = _ints_in(t[i + len('gridType = Array[int]('):j])
        if got:
            types = set(got)

    # pos 矩形（默认整片 1..5 行）
    rect = (1, 1, 9, 5)
    i = t.find('pos = Vector4i(')
    if i >= 0:
        j = t.find(')', i)
        nums = _ints_in(t[i + len('pos = Vector4i('):j])
        if len(nums) >= 4:
            rect = tuple(nums[:4])

    cells = {}
    for r in range(1, 6):
        if rect[1] <= r <= rect[3]:
            cells[r] = set(types)
        else:
            cells[r] = set()
    return lineuse, cells


def event_fns(d, key):
    out = []
    for it in ((d.get('Event') or {}).get(key) or []):
        v = it.get('Value') or {}
        if isinstance(v, dict) and v.get('FunctionName'):
            args = v.get('Value')
            if not isinstance(args, list):
                args = []
            out.append((v['FunctionName'], args))
    return out


def simulate(d, p):
    """返回 (lineMask, groundMask)
    lineMask  bit(r-1) = 第 r 行有车道（出怪/小推车）
    groundMask bit(r-1) = 第 r 行可种「地面植物」(gridType 含 GROUND
                          或格子里已预放了花盆 PlantPot)
    """
    map_name = d.get('Map') or 'Frontlawn'
    lineuse, cells = map_grid_types(p, map_name)

    line = set(lineuse)
    grid = {r: set(v) for r, v in cells.items()}

    def apply_fn(fn, args):
        if fn == 'LineUseSet':
            if len(args) >= 2:
                r = int(args[0])
                if 1 <= r <= 5:
                    if bool(args[1]):
                        line.add(r)
                    else:
                        line.discard(r)
            return
        if fn in ROWS_FOR:
            for r in ROWS_FOR[fn]:
                line.add(r)
                # SetMapGridType(GROUND+AIR) 覆盖该行
                grid[r] = {GROUND, AIR}

    for fn, args in event_fns(d, 'EventInit'):
        apply_fn(fn, args)
    for fn, args in event_fns(d, 'EventReady'):
        apply_fn(fn, args)

    # PreSpawn 里预放的花盆（PlantPot）让 SOIL 格也能种地面植物
    # 花盆的 plantGridType = [GROUND(2), SOIL(1), BRICK(10)]
    for item in ((d.get('PreSpawn') or {}).get('Packet') or []):
        nm = item.get('Name') or ''
        if nm not in ('PlantPot', 'PlantPeaPot', 'PlantPotatoMine'):
            continue
        gp = item.get('GridPos') or []
        if len(gp) >= 2:
            r = int(gp[1])
            if 1 <= r <= 5:
                grid[r] = grid.get(r, set()) | {GROUND}

    lm = 0
    gm = 0
    for r in range(1, 6):
        if r in line:
            lm |= 1 << (r - 1)
        if GROUND in grid.get(r, ()):
            gm |= 1 << (r - 1)
    return lm, gm


def main():
    p = Pck(PCK)
    rows = json.load(open('work/pck_index.json', encoding='utf-8'))
    lv = [r for r in rows
          if r['path'].startswith('Asset/Config/Level/TowerDefense/Chapter')
          and r['path'].endswith('.json')
          and '_D' not in r['path'].split('/')[-1]]

    demo = sorted([r for r in lv if '/Chapter1/' in r['path']],
                  key=lambda r: (int(r['path'].split('Level1_')[1][:-5])))
    print('=== Chapter1 前 8 关 ===')
    for r in demo[:8]:
        d = json.loads(p.read(r).decode('utf-8'))
        lm, gm = simulate(d, p)
        usable = [i + 1 for i in range(5) if lm >> i & 1]
        plant = [i + 1 for i in range(5) if gm >> i & 1]
        print('  %-10s Map=%-18s 车道=%-14s 可种地面=%s'
              % (r['path'].split('/')[-1][:-5], d.get('Map'), usable, plant))

    out = {}
    for r in lv:
        try:
            d = json.loads(p.read(r).decode('utf-8'))
            lm, gm = simulate(d, p)
            out[r['path']] = [lm, gm]
        except Exception as ex:
            print('  skip', r['path'], ex)
    json.dump(out, open('work/level_rows.json', 'w', encoding='utf-8'), indent=1)
    print('\n全量 %d 关 -> work/level_rows.json' % len(out))


if __name__ == '__main__':
    main()
