# -*- coding: utf-8 -*-
"""扫描全部植物子类（C#）的专有字段，得出「植物内禀属性」全集。

原作的植物配置分三层：
  1. TowerDefenseCharacterConfig  —— 所有角色共有（费用/冷却/血量/网格类型/护盾/各种 flag）
  2. TowerDefensePlantConfig      —— 植物共有（可食用植物药/extendGrid/coverEvents）
  3. TowerDefensePlant<Name>.cs   —— 每株植物专有（射击间隔/产阳光/爆炸/磁力/...）

本脚本扫出第 3 层的全部字段名 + 默认值，作为「内禀属性」字典的来源。
"""
import io, os, re, glob, json, collections

SRC = 'resources/decompiled_src/pvz_src'

# 只认「私有 backing field」形式：private <type> _<name> = <value>;
FIELD_RE = re.compile(r'private\s+([\w<>\[\]\.]+)\s+_(\w+)\s*=\s*([^;]+);')
# public 属性（可能有 getter/setter，值在 backing field 里）
PROP_RE = re.compile(r'public\s+([\w<>\[\]\.]+)\s+(\w+)\s*\n?\s*\{')

SKIP_TYPES = ('GodotObject', 'Node', 'Vector2I', 'Vector2')


def scan():
    files = sorted(glob.glob(os.path.join(SRC, 'TowerDefensePlant*.cs')))
    per_class = {}
    field_freq = collections.Counter()
    field_types = collections.defaultdict(collections.Counter)
    for f in files:
        cls = os.path.basename(f)[:-3]
        s = io.open(f, encoding='utf-8', errors='replace').read()
        # 去掉反编译的注释噪声
        fields = {}
        for m in FIELD_RE.finditer(s):
            typ, name, val = m.group(1), m.group(2), m.group(3).strip()
            if name in ('component', 'instance', 'config'):
                continue
            fields[name] = {'type': typ, 'default': val}
            field_freq[name] += 1
            field_types[name][typ] += 1
        if fields:
            per_class[cls] = fields
    return per_class, field_freq, field_types


def main():
    per_class, freq, types = scan()
    print('扫描到 %d 个有专有字段的植物类\n' % len(per_class))

    print('=== 专有字段频次（>=3 个类）===')
    for name, n in freq.most_common():
        if n < 3:
            continue
        t = types[name].most_common(1)[0][0]
        print('  %-34s %-22s %3d 个类' % (name, t, n))

    print('\n=== 只出现 1~2 次的字段（多为特例）===')
    rare = [(n, c) for n, c in freq.items() if c <= 2]
    for n, c in sorted(rare, key=lambda x: -x[1]):
        print('  %-34s %-22s %d' % (n, types[n].most_common(1)[0][0], c))

    json.dump({
        'per_class': per_class,
        'freq': dict(freq),
        'types': {k: dict(v) for k, v in types.items()},
    }, open('work/plant_fields.json', 'w', encoding='utf-8'),
        ensure_ascii=False, indent=1)
    print('\n-> work/plant_fields.json')


if __name__ == '__main__':
    main()
