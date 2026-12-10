#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
从 pck 里的关卡 json 生成 C 关卡表 `native/src/orig/td_levels_data.h`。

范围：`Asset/Config/Level/TowerDefense/Chapter{1..10}/Level{ch}_{i}.json`
      （只取主版本，排除 `_D` / `D` 难度变体）

逐字段对应原作：
  data.Name / Map / BGM / PacketBank.{Method,Type}
  data.SunManager.{Open,Begin,SpawnInterval,SpawnNum,MovingMethod}
  data.WaveManager.{FlagZombie,FlagWaveInterval,Max/MinNextWaveHealthPercentage,
                    BeginCol,SpawnColStart,SpawnColEnd,Wave[]}
  wave.Spawn[].{Zombie,Line,Num}
"""
if __name__ == '__main__':
    raise SystemExit('已停用批量关卡生成：现有数据包含手工调整，禁止覆盖。')
import sys
import os
import re
import json
import collections

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT = 'native/src/orig/td_levels_data.h'
OUT_PREPLANT = 'native/src/orig/td_preplant.h'
BASE = 'Asset/Config/Level/TowerDefense/'
CHAPTERS = range(1, 11)
PAT = re.compile(r'^Level(\d+)_(\d+)\.json$')


def fnum(v, cast=float):
    try:
        return cast(v)
    except Exception:
        return cast(0)


def cstr(s):
    if s is None:
        s = ''
    return '"%s"' % str(s).replace('\\', '\\\\').replace('"', '\\"')


def normalize(d):
    """Chapter9/10 把 Map/BGM/Sun/Wave/PacketBank 放在 Feature[] 里
    （每项 {Name, Data}），Chapter1-8 直接放在顶层。这里统一成顶层旧字段，
    下游解析逻辑无需分叉。"""
    if d.get('WaveManager') or d.get('SunManager') or d.get('Map'):
        return d                      # 旧结构，原样返回
    feats = {}
    for f in d.get('Feature') or []:
        feats[f.get('Name')] = f.get('Data') or {}
    if 'Map' in feats:
        d['Map'] = feats['Map'].get('MapName')
    if 'BGM' in feats:
        d['BGM'] = feats['BGM'].get('BackgroundMusic')
    if 'Sun' in feats:
        d['SunManager'] = feats['Sun']
    if 'Wave' in feats:
        d['WaveManager'] = feats['Wave']
    if 'PacketBank' in feats:
        d['PacketBank'] = {
            'Type': feats['PacketBank'].get('PacketBankName', 'GeneralPlant'),
            'Method': (feats.get('SeedBank') or {}).get('Method', 'Choose'),
        }
    return d

def main():
    p = Pck(PCK)
    rows = json.load(open('work/pck_index.json', encoding='utf-8'))

    # 收集目标文件
    targets = []
    for r in rows:
        path = r['path']
        if not path.startswith(BASE) or not path.endswith('.json'):
            continue
        parts = path[len(BASE):].split('/')
        if len(parts) != 2 or not parts[0].startswith('Chapter'):
            continue
        try:
            ch = int(parts[0][len('Chapter'):])
        except ValueError:
            continue
        if ch not in CHAPTERS:
            continue
        m = PAT.match(parts[1])
        if not m:
            continue
        targets.append((int(m.group(1)), int(m.group(2)), r['path']))

    targets.sort(key=lambda t: (t[0], t[1]))
    print('目标关卡 %d 个，覆盖章节 %s'
          % (len(targets), sorted(set(t[0] for t in targets))))

    lines = []
    A = lines.append
    A('/* 自动生成，勿手改 —— 由 tools/gen_levels.py 从 pck 内关卡 json 生成')
    A(' * 范围：Chapter1~Chapter10 主线（排除 _D 难度变体）')
    A(' */')
    A('#ifndef TD_LEVELS_DATA_H')
    A('#define TD_LEVELS_DATA_H')
    A('#include "td_level.h"')
    A('')

    per_chapter = collections.defaultdict(list)
    stats = []
    # 载入行状态（tools/level_rows.py 产出）
    ROW_STATES = {}
    _rf = 'work/level_rows.json'
    if os.path.exists(_rf):
        ROW_STATES = {k: tuple(v) for k, v in
                      json.load(open(_rf, encoding='utf-8')).items()}

    for ch, idx, path in targets:
        e = p.find(path)
        if not e:
            continue
        d = normalize(json.loads(p.read(e).decode('utf-8')))
        tag = 'L%d_%d' % (ch, idx)
        sun = d.get('SunManager') or {}
        wm = d.get('WaveManager') or {}
        pb = d.get('PacketBank') or {}
        waves = wm.get('Wave') or []

        # 行状态（车道 lineMask + 可种地面 plantMask）由 tools/level_rows.py
        # 按原作语义统一解析：lineUse 车道、gridType 可种类型、PreSpawn 花盆
        mask, pmask = ROW_STATES.get(path, (0x1F, 0x1F))

        A('/* ---- Ch%d %s : Sun=%g/%gs/%g Wave=%d Map=%s Bank=%s Lines=0x%02X --*/'
          % (ch, d.get('Name', tag), fnum(sun.get('Begin', 300)),
             fnum(sun.get('SpawnInterval', 6)), fnum(sun.get('SpawnNum', 50)),
             len(waves), d.get('Map', '?'), pb.get('Method', 'Choose'), mask))
        _ = pmask

        wave_refs = []
        for wi, w in enumerate(waves):
            spawns = w.get('Spawn') or []
            if not spawns:
                spawns = [{'Zombie': 'ZombieNormal', 'Line': -1, 'Num': 1}]
            items = ', '.join(
                '{ %s, %d, %d }' % (cstr(s.get('Zombie', 'ZombieNormal')),
                                    fnum(s.get('Line', -1), int),
                                    fnum(s.get('Num', 1), int))
                for s in spawns)
            A('static const TowerDefenseLevelSpawnConfig %s_W%d[] = { %s };'
              % (tag, wi + 1, items))
            wave_refs.append('{ %s_W%d, %d, 0 }' % (tag, wi + 1, len(spawns)))
        A('static const TowerDefenseLevelWaveConfig %s_WAVES[] = {' % tag)
        for r in wave_refs:
            A('\t%s,' % r)
        A('};')
        A('')
        per_chapter[ch].append(tag)
        stats.append((ch, idx, d.get('Name', tag), len(waves), d.get('Map', '?'),
                      pb.get('Method', 'Choose'), fnum(sun.get('Begin', 300))))

    # 关卡表
    A('static const TowerDefenseLevelConfig TD_LEVEL_TABLE[] = {')
    # 按 stats 顺序生成（与上面的 body 顺序一致）
    for idx_s, (ch, li, name, nwave, mp, method, begin) in enumerate(stats):
        tag = 'L%d_%d' % (ch, li)
        _path = next(t[2] for t in targets if t[0] == ch and t[1] == li)
        e = p.find(_path)
        d = normalize(json.loads(p.read(e).decode('utf-8')))
        sun = d.get('SunManager') or {}
        wm = d.get('WaveManager') or {}
        pb = d.get('PacketBank') or {}
        A('\t/* [%d] Ch%d %s */' % (idx_s, ch, name))
        mask, pmask = ROW_STATES.get(_path, (0x1F, 0x1F))
        A('\t{ %d, 0x%02X, 0x%02X, %s, %s, %s, %s,' % (ch, mask, pmask,
                                       cstr(d.get('Name')),
                                       cstr(d.get('Map')), cstr(d.get('BGM')),
                                       cstr(pb.get('Type', 'GeneralPlant'))))
        A('\t  { %d, %.4ff, %.4ff, %.4ff, %s },' % (
            1 if sun.get('Open', True) else 0,
            fnum(sun.get('Begin', 300)), fnum(sun.get('SpawnInterval', 6)),
            fnum(sun.get('SpawnNum', 50)), cstr(sun.get('MovingMethod', 'Land'))))
        A('\t  { %s, %.4ff, %.4ff, %.4ff, %.4ff, %.4ff, %.4ff,' % (
            cstr(wm.get('FlagZombie', 'ZombieFlag')),
            fnum(wm.get('FlagWaveInterval', 5)),
            fnum(wm.get('MaxNextWaveHealthPercentage', 0.15)),
            fnum(wm.get('MinNextWaveHealthPercentage', 0.1)),
            fnum(wm.get('BeginCol', 6)),
            fnum(wm.get('SpawnColStart', 10)),
            fnum(wm.get('SpawnColEnd', 20))))
        A('\t    %s_WAVES, %d } },' % (tag, nwave))
    A('};')
    A('')
    A('#define TD_LEVEL_TABLE_COUNT ((int)(sizeof(TD_LEVEL_TABLE)/sizeof(TD_LEVEL_TABLE[0])))')
    A('')

    # 章节索引
    A('static const TowerDefenseChapterIndex TD_CHAPTER_INDEX[] = {')
    first = 0
    for ch in sorted(per_chapter):
        n = len(per_chapter[ch])
        A('\t{ %d, %d, %d },' % (ch, first, n))
        first += n
    A('};')
    A('#define TD_CHAPTER_COUNT ((int)(sizeof(TD_CHAPTER_INDEX)/sizeof(TD_CHAPTER_INDEX[0])))')
    A('')
    A('#endif /* TD_LEVELS_DATA_H */')

    txt = '\n'.join(lines) + '\n'
    with open(OUT, 'w', encoding='utf-8') as f:
        f.write(txt)
    print('wrote %s (%.1f KB)' % (OUT, len(txt) / 1024.0))

    # ---- 预置植物表（原作关卡 PreSpawn.Packet[]）----
    # 屋顶关的 3 列花盆、裸地关的花盆/向日葵、泳池关的莲叶都在这里；
    # 屋顶瓦片格不能直接种，靠预置花盆提供落脚点。
    pre = []
    for ch, idx, path in targets:
        e = p.find(path)
        if not e:
            continue
        d = normalize(json.loads(p.read(e).decode('utf-8')))
        name = d.get('Name') or ('Level%d_%d' % (ch, idx))
        for it in ((d.get('PreSpawn') or {}).get('Packet') or []):
            nm = it.get('Name') or ''
            gp = it.get('GridPos') or []
            if not nm or len(gp) < 2:
                continue
            # 原作 GridPos = [col, row]（1-based，Level5_1 实测 cols 1..3 / rows 1..5）
            col = int(gp[0]) - 1
            row = int(gp[1]) - 1
            # v161：网格上限已还原原作（GRID_MAX 27x15），Big/SuperBig 的
            # 第 10/11 列预置植物不再被静默丢弃。
            if not (0 <= row < 15 and 0 <= col < 27):
                print('  skip preplant out of range', name, gp)
                continue
            pre.append((name, row, col, nm))
    pre.sort(key=lambda t: (t[0], t[1], t[2], t[3]))

    pl = []
    B = pl.append
    B('/* 自动生成，勿手改 —— tools/gen_levels.py')
    B(' * 关卡预置植物：原作 Level json 的 PreSpawn.Packet[]（按关卡名索引）。')
    B(' * GridPos 原作是 [col, row]（1-based），这里已转成 0-based 的 row/col。')
    B(' * 非植物条目（ChestCoinGold 金币箱 / ZombieBoss 僵王）也原样保留，')
    B(' * 运行时按名字查不到植物类型就跳过（见 battle_actions_apply_preplants）。')
    B(' * 范围：Chapter1~Chapter10 主线（与 td_levels_data.h 同一批关卡）。')
    B(' */')
    B('#ifndef TD_PREPLANT_H')
    B('#define TD_PREPLANT_H')
    B('')
    B('typedef struct {')
    B('\tconst char *level;   /* 关卡名（与 TowerDefenseLevelConfig.name 一致） */')
    B('\tshort row, col;      /* 0-based 行列 */')
    B('\tconst char *plant;   /* 原作 plant saveName */')
    B('} TDPreplant;')
    B('')
    B('static const TDPreplant TD_PREPLANTS[] = {')
    for name, row, col, nm in pre:
        B('\t{ "%s", %d, %d, "%s" },' % (name, row, col, nm))
    B('};')
    B('#define TD_PREPLANT_COUNT ((int)(sizeof(TD_PREPLANTS)/sizeof(TD_PREPLANTS[0])))')
    B('')
    B('#endif /* TD_PREPLANT_H */')
    ptxt = '\n'.join(pl) + '\n'
    with open(OUT_PREPLANT, 'w', encoding='utf-8') as f:
        f.write(ptxt)
    print('wrote %s (%d 条预置植物, %.1f KB)'
          % (OUT_PREPLANT, len(pre), len(ptxt) / 1024.0))

    # 章节概览
    maps = collections.Counter()
    for (ch, li, name, nwave, mp, method, begin) in stats:
        maps[mp] += 1
    print('\n章节分布:')
    for ch in sorted(per_chapter):
        print('  Chapter%-3d %3d 关' % (ch, len(per_chapter[ch])))
    print('\n地图分布（前 12）:')
    for m, n in maps.most_common(12):
        print('  %-26s %d' % (m, n))


if __name__ == '__main__':
    main()
