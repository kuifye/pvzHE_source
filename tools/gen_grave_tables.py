#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_grave_tables.py —— 导出「墓碑/宝箱」数据表与波次生成事件

产出三张表：
  native/src/orig/td_gravestone.h          16 种占格障碍的名字 -> hp + 外观类别
  native/src/orig/td_grave_events.h        50 关 250 条 GravestoneCreateRandom 事件
  native/src/orig/td_grave_zombie_events.h 21 关 65 条 GravestoneSpawnZombie 事件

原作依据：
  1. 角色配置 = pck 内 .godot/exported/gameplay/Asset/Anime/Character/GraveStone/
     <目录>/Config/TowerDefense<名字>.res，脚本类 TowerDefenseGravestoneConfig，
     带 isChests / blocksPlanting / hitpoints。
  2. 关卡 json 的 WaveManager.Wave[].Event[]，事件名 GravestoneCreateRandom：
       Value = { GravestoneNames: [...], GravestoneNum: N,
                 GravestonePos: {x,y,z,w} }
     GravestonePos 与地图 .tres 的 cellConfig.pos 同构，是 1-based 闭区间
     (x0, y0, x1, y1)；语义 = 在该矩形内随机挑 N 个空格，各生成一个墓碑，
     名字从 GravestoneNames 里随机挑。
"""
import io
import json
import os
import sys

sys.path.insert(0, 'tools')
from pvztool.formats.pck_tool import Pck
import godot_res4 as G

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT_GRAVESTONE = 'native/src/orig/td_gravestone.h'
OUT_EVENTS = 'native/src/orig/td_grave_events.h'
OUT_ZOMBIE_EVENTS = 'native/src/orig/td_grave_zombie_events.h'
CHAPTERS = range(1, 11)

# 名字 -> 角色目录（GraveStone 下的子目录名）。
# 规律是去掉 "GraveStone" 前缀，剩下几个手动兜住目录名不一致的。
DIR_OF = {
    'ChestCoin': 'ChestCoin',
    'ChestCoinGold': 'ChestCoinGold',
    'GraveStoneDefault': 'Default',
    'GraveStoneTarget': 'Target',
    'GraveStoneTargetBomb': 'TargetBomb',
    'GraveStoneTargetCold': 'TargetCold',
    'GraveStoneTargetGargantuar': 'TargetGargantuar',
    'GraveStoneTargetGhost': 'TargetGhost',
    'GraveStoneTargetHealth': 'TargetHealth',
    'GraveStoneTargetMagnet': 'TargetMagnet',
    'GraveStoneTargetSheild': 'TargetSheild',
    'GraveStoneTargetSkeleton': 'TargetSkeleton',
    'RuneStones': 'RuneStones',
    'RuneStonesD': 'RuneStonesD',
    'RuneStonesDLow': 'RuneStonesDLow',
    'RuneStonesLow': 'RuneStonesLow',
}

# 外观类别：只影响渲染，不影响占格语义。
#   STONE = 灰石牌，RUNE = 蓝色符文石，CHEST_COIN/GOLD = 宝箱
KIND_OF = {
    'ChestCoin': 'TD_GRAVE_LOOK_CHEST_COIN',
    'ChestCoinGold': 'TD_GRAVE_LOOK_CHEST_GOLD',
    'RuneStones': 'TD_GRAVE_LOOK_RUNE',
    'RuneStonesD': 'TD_GRAVE_LOOK_RUNE',
    'RuneStonesDLow': 'TD_GRAVE_LOOK_RUNE',
    'RuneStonesLow': 'TD_GRAVE_LOOK_RUNE',
}


def cfg_path(name):
    d = DIR_OF[name]
    return ('.godot/exported/gameplay/Asset/Anime/Character/GraveStone/'
            f'{d}/Config/TowerDefense{name}.res')


def read_hp(pck, name):
    path = cfg_path(name)
    e = pck.find(path)
    if not e:
        return None, path
    pr = G.Parser(pck.read(e))
    pr.open()
    _rtype, props = pr.read_main()
    hp = props.get('hitpoints')
    return (float(hp) if hp is not None else 0.0), path


def main():
    pck = Pck(PCK)

    # ---- 收集事件 ------------------------------------------------
    events = []            # (level, wave, x0, y0, x1, y1, num, [names])
    names_seen = set()
    # GravestoneSpawnZombie：{ ZombieNames[], ZombieNum } —— 从该行已有墓碑里
    # 随机挑 ZombieNum 座，各冒出一只僵尸。原作 Event[] 里它总排在
    # GravestoneCreateRandom 之后，所以运行时也必须先建墓碑再冒僵尸。
    zombie_events = []     # (level, wave, num, [zombie names])
    znames_seen = set()
    for ch in CHAPTERS:
        for i in range(1, 41):
            level = f'Level{ch}_{i}'
            e = pck.find(f'Asset/Config/Level/TowerDefense/Chapter{ch}/{level}.json')
            if not e:
                continue
            d = json.loads(pck.read(e).decode('utf-8', 'replace'))
            waves = ((d.get('WaveManager') or {}).get('Wave')) or []
            for wi, w in enumerate(waves):
                for ev in (w.get('Event') or []):
                    if ev.get('EventName') == 'GravestoneSpawnZombie':
                        zv = ev.get('Value') or {}
                        zn = [n for n in (zv.get('ZombieNames') or []) if n]
                        if not zn or len(zn) > 6:
                            print(f'  !! {level} wave{wi}: 僵尸候选名数量异常 {zn}')
                            continue
                        zombie_events.append((level, wi,
                                              int(zv.get('ZombieNum') or 1), zn))
                        znames_seen.update(zn)
                        continue
                    if ev.get('EventName') != 'GravestoneCreateRandom':
                        continue
                    v = ev.get('Value') or {}
                    pos = v.get('GravestonePos') or {}
                    ns = [n for n in (v.get('GravestoneNames') or []) if n]
                    if not ns or len(ns) > 4:
                        print(f'  !! {level} wave{wi}: 候选名数量异常 {ns}')
                        continue
                    events.append((level, wi,
                                   int(pos.get('x', 1)), int(pos.get('y', 1)),
                                   int(pos.get('z', 9)), int(pos.get('w', 5)),
                                   int(v.get('GravestoneNum') or 1), ns))
                    names_seen.update(ns)

    print(f'生成事件 {len(events)} 条，覆盖 {len(set(e[0] for e in events))} 关，'
          f'出现 {len(names_seen)} 种名字')
    print(f'冒僵尸事件 {len(zombie_events)} 条，覆盖 '
          f'{len(set(e[0] for e in zombie_events))} 关，'
          f'{len(znames_seen)} 种僵尸')

    # ---- 解析每种名字的 hp ---------------------------------------
    infos = []
    for name in sorted(names_seen):
        if name not in DIR_OF:
            print(f'  !! 未登记的墓碑名 {name}')
            continue
        hp, path = read_hp(pck, name)
        if hp is None:
            print(f'  !! 找不到配置 {path}')
            hp = 0.0
        infos.append((name, hp, KIND_OF.get(name, 'TD_GRAVE_LOOK_STONE')))
        print(f'  {name:26s} hp={hp:8.0f}  {KIND_OF.get(name, "TD_GRAVE_LOOK_STONE")}')

    # ---- 输出 td_gravestone.h ------------------------------------
    buf = io.StringIO()
    buf.write('/* td_gravestone.h —— 占格障碍（墓碑 / 符文石 / 宝箱）总表\n'
              ' *\n'
              ' * 由 tools/gen_grave_tables.py 从 pck 生成，**不要手改**。\n'
              ' *\n'
              ' * 这些角色在 pck 里都落在 Asset/Anime/Character/GraveStone/ 下，\n'
              ' * 脚本类同为 TowerDefenseGravestoneConfig（isChests / blocksPlanting /\n'
              ' * hitpoints）。它们占住一个格子并挡住种植，被清掉之前那格种不了。\n'
              ' *\n'
              ' * hp 取自各自的 Config/TowerDefense<名字>.res 的 hitpoints。\n'
              ' * look 只决定渲染外观，不影响占格语义。\n'
              ' */\n'
              '#ifndef TD_GRAVESTONE_H\n#define TD_GRAVESTONE_H\n\n'
              '#define TD_GRAVE_LOOK_STONE      0\n'
              '#define TD_GRAVE_LOOK_RUNE       1\n'
              '#define TD_GRAVE_LOOK_CHEST_COIN 2\n'
              '#define TD_GRAVE_LOOK_CHEST_GOLD 3\n\n'
              'typedef struct {\n'
              '\tconst char *name;   /* 原作角色名（Prestige/PreSpawn 里用的名字） */\n'
              '\tfloat hp;           /* 原作 hitpoints */\n'
              '\tint look;           /* TD_GRAVE_LOOK_* */\n'
              '} TDGravestoneInfo;\n\n'
              '/* 按 name 升序，可二分；运行时用 td_gravestone_find() 取。 */\n'
              'static const TDGravestoneInfo TD_GRAVESTONES[] = {\n')
    for name, hp, kind in infos:
        buf.write(f'\t{{ "{name}", {hp:.1f}f, {kind} }},\n')
    buf.write('};\n'
              '#define TD_GRAVESTONE_COUNT '
              '((int)(sizeof(TD_GRAVESTONES)/sizeof(TD_GRAVESTONES[0])))\n\n'
              '#endif\n')
    io.open(OUT_GRAVESTONE, 'w', encoding='utf-8', newline='\n').write(buf.getvalue())

    # ---- 输出 td_grave_events.h ---------------------------------
    events.sort(key=lambda x: (x[0], x[1]))
    buf = io.StringIO()
    buf.write('/* td_grave_events.h —— 波次墓碑生成事件（原作 GravestoneCreateRandom）\n'
              ' *\n'
              ' * 由 tools/gen_grave_tables.py 从 pck 生成，**不要手改**。\n'
              ' *\n'
              ' * 语义：第 wave 波开始时，在 (x0,y0)-(x1,y1) 这个 1-based 闭区间矩形里\n'
              ' * 随机挑 num 个**空格**（没有植物、没有障碍），每个格子从 names 里\n'
              ' * 随机挑一个名字生成一座占格障碍。\n'
              ' *\n'
              ' * 原作 Level2/Level7 的夜晚关就靠这个把符文石和宝箱「长」到右侧几列，\n'
              ' * 那些格子在没有障碍时是能种的 —— 不实现这个事件，地图看起来就比\n'
              ' * 原作「空」很多，正是「不该能种的地方能种」的一大来源。\n'
              ' */\n'
              '#ifndef TD_GRAVE_EVENTS_H\n#define TD_GRAVE_EVENTS_H\n\n'
              'typedef struct {\n'
              '\tconst char *level;        /* 关卡名 */\n'
              '\tunsigned char wave;       /* 0-based 波次下标 */\n'
              '\tunsigned char x0, y0;     /* 1-based 闭区间左上（列, 行） */\n'
              '\tunsigned char x1, y1;     /* 1-based 闭区间右下（列, 行） */\n'
              '\tunsigned char num;        /* 要生成的个数 */\n'
              '\tunsigned char name_count; /* names 有效个数（1..4） */\n'
              '\tconst char *names[4];     /* 候选名字 */\n'
              '} TDGraveEvent;\n\n'
              '/* 按 (level, wave) 升序，运行时可提前 break。 */\n'
              'static const TDGraveEvent TD_GRAVE_EVENTS[] = {\n')
    for level, wi, x0, y0, x1, y1, num, ns in events:
        padded = ns + [None] * (4 - len(ns))
        lit = ', '.join(f'"{n}"' if n else '0' for n in padded)
        buf.write(f'\t{{ "{level}", {wi}, {x0}, {y0}, {x1}, {y1}, {num}, '
                  f'{len(ns)}, {{ {lit} }} }},\n')
    buf.write('};\n'
              '#define TD_GRAVE_EVENT_COUNT '
              '((int)(sizeof(TD_GRAVE_EVENTS)/sizeof(TD_GRAVE_EVENTS[0])))\n\n'
              '#endif\n')
    io.open(OUT_EVENTS, 'w', encoding='utf-8', newline='\n').write(buf.getvalue())

    print(f'写出 {OUT_GRAVESTONE}（{len(infos)} 条）')
    print(f'写出 {OUT_EVENTS}（{len(events)} 条）')

    # ---- 输出 td_grave_zombie_events.h --------------------------
    zombie_events.sort(key=lambda x: (x[0], x[1]))
    buf = io.StringIO()
    buf.write('/* td_grave_zombie_events.h —— 波次「从墓碑冒僵尸」事件\n'
              ' * （原作 Wave.Event[] 的 GravestoneSpawnZombie）\n'
              ' *\n'
              ' * 由 tools/gen_grave_tables.py 从 pck 生成，**不要手改**。\n'
              ' *\n'
              ' * 语义：第 wave 波开始时，在该行**已有的墓碑/宝箱**里随机挑 num 座，\n'
              ' * 每座冒出一只僵尸（原作 TombStone.create_new_zombie ->\n'
              ' * zombie_up_from_tombstone，僵尸从墓碑里升起来，不是从右边走进来）。\n'
              ' * 名字从 names 里随机挑。\n'
              ' *\n'
              ' * 原作 Event[] 里这个事件总排在 GravestoneCreateRandom 之后，\n'
              ' * 所以运行时必须先建墓碑、再冒僵尸。\n'
              ' */\n'
              '#ifndef TD_GRAVE_ZOMBIE_EVENTS_H\n#define TD_GRAVE_ZOMBIE_EVENTS_H\n\n'
              'typedef struct {\n'
              '\tconst char *level;        /* 关卡名 */\n'
              '\tunsigned char wave;       /* 0-based 波次下标 */\n'
              '\tunsigned char num;        /* 要冒出的僵尸数 */\n'
              '\tunsigned char name_count; /* names 有效个数（1..6） */\n'
              '\tconst char *names[6];     /* 僵尸候选名 */\n'
              '} TDGraveZombieEvent;\n\n'
              '/* 按 (level, wave) 升序，运行时可提前 break。 */\n'
              'static const TDGraveZombieEvent TD_GRAVE_ZOMBIE_EVENTS[] = {\n')
    for level, wi, num, zn in zombie_events:
        padded = zn + [None] * (6 - len(zn))
        lit = ', '.join(f'"{n}"' if n else '0' for n in padded)
        buf.write(f'\t{{ "{level}", {wi}, {num}, {len(zn)}, {{ {lit} }} }},\n')
    buf.write('};\n'
              '#define TD_GRAVE_ZOMBIE_EVENT_COUNT '
              '((int)(sizeof(TD_GRAVE_ZOMBIE_EVENTS)/sizeof(TD_GRAVE_ZOMBIE_EVENTS[0])))\n\n'
              '#endif\n')
    io.open(OUT_ZOMBIE_EVENTS, 'w', encoding='utf-8', newline='\n').write(buf.getvalue())
    print(f'写出 {OUT_ZOMBIE_EVENTS}（{len(zombie_events)} 条）')


if __name__ == '__main__':
    main()
