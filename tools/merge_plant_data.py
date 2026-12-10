#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
合并「C# 类字段初始值」+「.res 覆盖值」得到每个植物的真实完整配置。

依据：Godot C# 的 [Export] 属性在反编译产物里表现为
    private <type> _name = <默认值>;
    [Export] public <type> name { get => _name; set {...} }
因此真实值 = .res 里的 name（若存在），否则 _name 的初始值。
"""
import os
import re
import io
import json
import glob
import collections

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..',
                   'resources', 'decompiled_src', 'pvz_src')


def class_defaults(path):
    """返回 (类名, 基类名, {属性名: 默认值})"""
    s = io.open(path, encoding='utf-8', errors='replace').read()
    m = re.search(r'public class (\w+)\s*:\s*(\w+)', s)
    if not m:
        m2 = re.search(r'public class (\w+)', s)
        if not m2:
            return None, None, {}
        return m2.group(1), '', {}
    cls, base = m.group(1), m.group(2)

    defaults = {}
    # backing field: private <type> _name = value;
    for bm in re.finditer(r'private\s+([\w<>\[\]\.]+)\s+_(\w+)\s*=\s*([^;]+);', s):
        typ, name, val = bm.group(1), bm.group(2), bm.group(3).strip()
        defaults[name] = parse_literal(typ, val)
    # 没有初始值的 backing field（用类型零值，但不覆盖已有）
    for bm in re.finditer(r'private\s+([\w<>\[\]\.]+)\s+_(\w+)\s*;', s):
        typ, name = bm.group(1), bm.group(2)
        if name not in defaults:
            defaults[name] = zero_of(typ)
    return cls, base, defaults


def zero_of(typ):
    t = typ.strip()
    if t in ('double', 'float'):
        return 0.0
    if t in ('int', 'long', 'short', 'byte'):
        return 0
    if t == 'bool':
        return False
    if t == 'string':
        return ''
    return None


def parse_literal(typ, val):
    t = typ.strip()
    v = val.strip()
    v = re.sub(r'f$|d$|F$|D$|L$|m$', '', v)
    if t in ('double', 'float'):
        try:
            return float(v)
        except ValueError:
            return None
    if t in ('int', 'long', 'short', 'byte'):
        try:
            return int(v)
        except ValueError:
            return None
    if t == 'bool':
        return v.lower() == 'true'
    if t == 'string':
        m = re.match(r'^"(.*)"$', v)
        return m.group(1) if m else None
    return None


def main():
    files = sorted(glob.glob(os.path.join(SRC, 'TowerDefensePlant*.cs')))
    table = {}
    for f in files:
        cls, base, d = class_defaults(f)
        if not cls:
            continue
        table[cls] = {'base': base, 'file': os.path.basename(f), 'defaults': d}
    print('植物 C# 类 %d 个' % len(table))

    # 载入 .res 抽取结果
    plants = json.load(open('work/plant_db.json', encoding='utf-8'))
    merged = {}
    unmatched = []
    for x in plants:
        if 'error' in x:
            continue
        p = x['props']
        nm = p.get('name')
        if not nm:
            continue
        # 具体行为类挂在 .scn 上，配置 .res 只记基类。
        # 用命名约定反查：PlantSunflowerPea -> TowerDefensePlantSunflowerPea
        cls = ''
        guess = 'TowerDefensePlant' + nm[5:] if nm.startswith('Plant') else nm
        if guess in table:
            cls = guess
        elif (x.get('script_class') or '') in table:
            cls = x['script_class']
        d = table.get(cls, {}).get('defaults', {})
        rec = {'name': nm, 'cls': cls, 'path': x['path']}
        keys = set(d) | set(p)
        for k in sorted(keys):
            if k == 'script' or k.startswith('metadata/'):
                continue
            if k in p:
                rec[k] = p[k]
                rec.setdefault('_src', {})[k] = 'res'
            else:
                rec[k] = d[k]
                rec.setdefault('_src', {})[k] = 'default'
        if cls not in table:
            unmatched.append((nm, cls))
        merged[nm] = rec

    print('合并出植物 %d 个' % len(merged))
    if unmatched:
        print('未找到 C# 类的（取 .res 原值）: %d 个，示例 %s' % (
            len(unmatched), unmatched[:5]))
    json.dump(merged, open('work/plant_full.json', 'w', encoding='utf-8'),
              ensure_ascii=False, indent=1)
    print('wrote work/plant_full.json')

    # 统计关键玩法字段覆盖情况
    keys = ['cost', 'packetCooldown', 'hitpoints', 'fireInterval', 'fireNum',
            'projectileName', 'produceInterval', 'sunNum', 'attack']
    print('\n关键字段覆盖（有值的植物数 / %d）:' % len(merged))
    for k in keys:
        n = sum(1 for v in merged.values() if k in v and v[k] is not None)
        print('  %-18s %d' % (k, n))


if __name__ == '__main__':
    main()
