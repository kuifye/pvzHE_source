# -*- coding: utf-8 -*-
"""植物表解析器（共用）

植物表由生成器写成一行一株、逗号分隔的 C 初始值列表。
字段顺序见 TowerDefensePlantRow（native/src/orig/td_plant.h）。

本模块只做「按逗号切分 + 按类型转换」，不写死正则，
这样生成器加字段时只要改这里的一处列表。

用法：
    from plant_table import parse_plants
    rows = parse_plants('native/src/orig/td_plant.h')
"""
import io
import re

# 字段顺序（与 TowerDefensePlantRow 一致）
#   name cn cost cd hp fire fn pj dmg prod sun ax ay aw ah
#   flags coverMask coverSelf traj gridMask shotCount offsetLineMask checkAllLine
#   meleeInterval meleeWidth meleeHeight meleeDamage meleeCheckLine
#   physiqueTypeFlags maskFlags collisionFlags gridOverride
#   explodeRangeX explodeRangeY explodeHurt
FIELD_INT = {
    'cost', 'fireNum', 'projectile', 'sunNum', 'ax', 'ay', 'aw', 'ah',
    'flags', 'coverMask', 'coverSelf', 'trajectory', 'gridMask',
    'shotCount', 'offsetLineMask', 'checkAllLine',
    'meleeCheckLine',
    'physiqueTypeFlags', 'maskFlags', 'collisionFlags', 'gridOverride',
}
FIELD_FLOAT = {
    'packetCooldown', 'hitpoints', 'fireInterval', 'projectileDamage',
    'produceInterval',
    'meleeInterval', 'meleeWidth', 'meleeHeight', 'meleeDamage',
    'explodeRangeX', 'explodeRangeY', 'explodeHurt',
}

# 完整顺序（与 TowerDefensePlantRow 一致，含 name/cn 与 4 个图集坐标）
ORDER = [
    'name', 'cn',
    'cost', 'packetCooldown', 'hitpoints', 'fireInterval', 'fireNum',
    'projectile', 'projectileDamage', 'produceInterval', 'sunNum',
    'ax', 'ay', 'aw', 'ah',
    'flags', 'coverMask', 'coverSelf', 'trajectory', 'gridMask',
    'shotCount', 'offsetLineMask', 'checkAllLine',
    'meleeInterval', 'meleeWidth', 'meleeHeight', 'meleeDamage',
    'meleeCheckLine', 'physiqueTypeFlags', 'maskFlags', 'collisionFlags',
    'gridOverride', 'explodeRangeX', 'explodeRangeY', 'explodeHurt',
]

# 便于阅读的别名（旧脚本用的短名）
ALIAS = {
    'packetCooldown': 'cd', 'hitpoints': 'hp', 'fireInterval': 'fire',
    'fireNum': 'fn', 'projectile': 'pj', 'projectileDamage': 'dmg',
    'produceInterval': 'prod', 'sunNum': 'sun',
    'trajectory': 'traj', 'gridMask': 'grid', 'gridOverride': 'override',
    'meleeInterval': 'meleeIv', 'meleeWidth': 'meleeW',
    'meleeHeight': 'meleeH', 'meleeDamage': 'meleeDmg',
    'physiqueTypeFlags': 'phys', 'explodeRangeX': 'exX',
    'explodeRangeY': 'exY', 'explodeHurt': 'exHurt',
}


def _split_row(line):
    """把一行 C 初始值切成字段列表（字符串里的逗号要保护）

    行尾可能挂着注释（`}, /* v188 阳光 125 -> 150 */`），注释里还常带逗号，
    先整段删掉再切，否则最后一个字段会变成 `0.0f }`。
    """
    body = re.sub(r'/\*.*?\*/', '', line).strip()
    if not body.startswith('{'):
        return None
    body = body[1:]
    if body.endswith('},'):
        body = body[:-2]
    elif body.endswith('}'):
        body = body[:-1]
    parts = []
    cur = ''
    in_str = False
    for ch in body:
        if ch == '"':
            in_str = not in_str
            cur += ch
        elif ch == ',' and not in_str:
            parts.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        parts.append(cur.strip())
    return parts


def _conv(key, raw):
    if key in ('name', 'cn'):
        return raw.strip().strip('"')
    # 十六进制优先（flags / coverMask / gridMask / offsetLineMask）
    if raw.lower().startswith('0x'):
        return int(raw, 16)
    if key in FIELD_FLOAT:
        return float(raw.rstrip('f'))
    if key in FIELD_INT:
        return int(raw.rstrip('f'))
    try:
        return int(raw)
    except ValueError:
        try:
            return float(raw.rstrip('f'))
        except ValueError:
            return raw


def parse_plants(path='native/src/orig/td_plant.h'):
    """解析植物表，返回 [{字段: 值}, ...]"""
    s = io.open(path, encoding='utf-8').read()
    m = re.search(r'TD_PLANTS\[\] = \{(.*?)\n\};', s, re.S)
    if not m:
        raise SystemExit('未找到 TD_PLANTS（%s）' % path)
    rows = []
    for ln in m.group(1).split('\n'):
        parts = _split_row(ln)
        if not parts or len(parts) < len(ORDER):
            continue
        row = {}
        for key, raw in zip(ORDER, parts):
            v = _conv(key, raw)
            row[key] = v
            if key in ALIAS:
                row[ALIAS[key]] = v
        rows.append(row)
    return rows


if __name__ == '__main__':
    import sys
    p = sys.argv[1] if len(sys.argv) > 1 else 'native/src/orig/td_plant.h'
    rows = parse_plants(p)
    print('植物行: %d' % len(rows))
    if rows:
        for k, v in rows[0].items():
            print('  %-20s %s' % (k, v))
