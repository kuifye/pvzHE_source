# -*- coding: utf-8 -*-
"""从 work/plant_attrs.json 生成 C 端植物元数据表。

设计原则（用户要求：同类植物共享行为，新增植物零改动）：
  行为由「能力标签 + 参数」驱动，不在 C 代码里逐株硬编码。
  新增植物只需重新跑本脚本，C 代码零改动。

能力标签（位标志，写进 td_plant.h 的 flags 字段）：
  TD_AF_FLOAT   0x0001  漂浮：plantGridType 含 AIR，落点与绘制特殊处理
  TD_AF_SHIELD  0x0002  护盾：可为其他植物提供保护
  TD_AF_SHOOT   0x0004  射击
  TD_AF_PRODUCE 0x0008  产出（阳光/金币）
  TD_AF_LAND    0x0010  地面植物（gridType 含 GROUND）
  TD_AF_WATER   0x0020  水生（gridType 含 WATER）
  TD_AF_LILY    0x0040  睡莲类（gridType 含 LILYPAD）
  TD_AF_POT     0x0080  花盆类（gridType 含 POT）
  TD_AF_EXTEND  0x0100  占多格（extendGrid）
  TD_AF_TRACK   0x0200  追踪弹道（fireMethodFlags & 0x20）
  TD_AF_LOB     0x0400  抛物弹道（fireMethodFlags & 0x02）
  TD_AF_MAGNET  0x0800  磁力
  TD_AF_SQUASH  0x1000  窝瓜类一次性
  TD_AF_CHOMPER 0x2000  大嘴类
  TD_AF_BLOVER  0x4000  三叶草类吹风
  TD_AF_MINE    0x8000  地雷类

护盾可保护对象用「保护位图」表示（32 位，每位对应一株被保护植物），
在 td_plant.h 里用 TD_COVER_* 常量表描述。
"""
import json, os, re, collections

ATTRS = 'work/plant_attrs.json'
OUT_H = 'native/src/orig/td_plant_meta.h'

AF_FLOAT   = 0x0001
AF_SHIELD  = 0x0002
AF_SHOOT   = 0x0004
AF_PRODUCE = 0x0008
AF_LAND    = 0x0010
AF_WATER   = 0x0020
AF_LILY    = 0x0040
AF_POT     = 0x0080
AF_EXTEND  = 0x0100
AF_TRACK   = 0x0200
AF_LOB     = 0x0400
AF_MAGNET  = 0x0800
AF_SQUASH  = 0x1000
AF_CHOMPER = 0x2000
AF_BLOVER  = 0x4000
AF_MINE    = 0x8000
# v13 批次 2：一次性 / 爆炸 / 死亡触发 / 多路发射
AF_ONESHOT   = 0x10000
AF_EXPLODE   = 0x20000
AF_DEATH     = 0x40000
AF_MULTI     = 0x80000
AF_ALLLINE   = 0x100000
AF_OFFSET    = 0x200000
# v15 批次 3：近战/范围攻击（AttackComponent，如忧郁菇）
AF_MELEE      = 0x400000  # 有近战/范围攻击组件
AF_MELEE_AREA = 0x800000  # 范围喷毒（AttackComponent attackType=Default）
AF_MELEE_ALL  = 0x1000000
# v16 批次 4：碰撞/啃食相关
AF_SPIKE      = 0x2000000  # 地刺（physiqueTypeFlags & SPIKE(0x10)）
AF_NOEAT      = 0x4000000  # 不可被啃食（漂浮类 COFFEE(8) 等） # 攻击覆盖所有行（checkAll）


def main():
    attrs = json.load(open(ATTRS, encoding='utf-8'))

    # ---- 护盾：被保护植物名 -> 位序号 ----
    covered = set()
    for nm, r in attrs.items():
        for c in (r['derive']['cover'] or []):
            covered.add(c)
    covered = sorted(covered)
    cover_bit = {c: i for i, c in enumerate(covered)}
    print('被保护植物 %d 种' % len(covered))

    # ---- 组件标签 -> 能力位 ----
    COMP_AF = {
        'MAGNET': AF_MAGNET,
        'SQUASH': AF_SQUASH,
        'CHOMPER': AF_CHOMPER,
        'BLOVER': AF_BLOVER,
    }

    rows = []
    for nm in sorted(attrs):
        r = attrs[nm]
        d = r['derive']
        fl = d.get('flags') or []

        flags = 0
        if 'FLOAT' in fl:
            flags |= AF_FLOAT
        if 'SHIELD' in fl:
            flags |= AF_SHIELD
        if 'SHOOT' in fl:
            flags |= AF_SHOOT
        if 'PRODUCE' in fl:
            flags |= AF_PRODUCE
        if 'EXTEND' in fl:
            flags |= AF_EXTEND
        if d['trajectory'] == 'TRACK':
            flags |= AF_TRACK
        if d['trajectory'] == 'LOB':
            flags |= AF_LOB

        gt = d.get('gridType') or []
        if 2 in gt:
            flags |= AF_LAND
        if 3 in gt:
            flags |= AF_WATER
        if 5 in gt:
            flags |= AF_LILY
        if 6 in gt:
            flags |= AF_POT
        if 'MAGNET' in fl:
            flags |= AF_MAGNET
        if 'SQUASH' in fl:
            flags |= AF_SQUASH
        if 'CHOMPER' in fl:
            flags |= AF_CHOMPER
        if 'BLOVER' in fl:
            flags |= AF_BLOVER
        # 地雷：collisionFlags 含 25 的是地雷类（原作标志）
        if (r['props'].get('collisionFlags') or 0) & 16:
            flags |= AF_MINE
        # v13：一次性 / 爆炸 / 死亡触发 / 多路发射
        if 'ONESHOT' in fl:
            flags |= AF_ONESHOT
        if 'EXPLODE' in fl:
            flags |= AF_EXPLODE
        if 'DEATH_CAST' in fl or 'DEATH_PULSE' in fl or 'ASH' in fl:
            flags |= AF_DEATH
        if 'MULTI_SHOT' in fl:
            flags |= AF_MULTI
        if 'ALL_LINE' in fl:
            flags |= AF_ALLLINE
        if 'OFFSET_LINE' in fl:
            flags |= AF_OFFSET
        # v15：近战/范围攻击
        if 'MELEE' in fl:
            flags |= AF_MELEE
        if 'MELEE_AREA' in fl:
            flags |= AF_MELEE_AREA
        if 'MELEE_ALL_ROW' in fl:
            flags |= AF_MELEE_ALL
        if 'SPIKE' in fl:
            flags |= AF_SPIKE
        if 'NO_EAT' in fl:
            flags |= AF_NOEAT

        # 护盾位图
        cmask = 0
        for c in (d.get('cover') or []):
            if c in cover_bit and cover_bit[c] < 32:
                cmask |= 1 << cover_bit[c]

        rows.append({
            'name': nm,
            'flags': flags,
            'coverMask': cmask,
            'coverSelf': 1 if d.get('coverSelf') else 0,
            'traj': d['trajectory'],
            'grid': gt,
            'shotCount': d.get('shotCount', 0),
            'offsetLines': d.get('offsetLines') or [],
            'checkAllLine': 1 if d.get('checkAllLine') else 0,
            'meleeInterval': d.get('meleeInterval') or 0.0,
            'meleeWidth': d.get('meleeWidth') or 0.0,
            'meleeHeight': d.get('meleeHeight') or 0.0,
            'meleeDamage': d.get('meleeDamage') or 0.0,
            'meleeCheckLine': 1 if d.get('meleeCheckLine') else 0,
            'physiqueTypeFlags': d.get('physiqueTypeFlags') or 0,
            'maskFlags': d.get('maskFlags') or 1,
            'collisionFlags': d.get('collisionFlags') or 1,
            'gridOverride': d.get('gridOverride') or 0,
            'explodeRangeX': (d.get('explodeRange') or (0, 0))[0] or 0.0,
            'explodeRangeY': (d.get('explodeRange') or (0, 0))[1] or 0.0,
            'explodeHurt': d.get('explodeHurt') or 0.0,
        })

    # ---- 输出 ----
    L = []
    A = L.append
    A('/* 自动生成，勿手改 —— tools/gen_plant_meta.py')
    A(' * 植物能力元数据：由 tools/plant_attrs.py 解析原作 4 层配置得出')
    A(' *   1) TowerDefenseCharacterConfig（基类：费用/冷却/血量/网格/护盾/flag）')
    A(' *   2) TowerDefensePlantConfig（植物共有）')
    A(' *   3) TowerDefensePlant<Name>.cs（每株专有字段）')
    A(' *   4) ComponentSet（组件：Fire/Produce/Magnet/Squash/Chomper/...）')
    A(' * 行为由能力标签驱动，新增植物只需重跑生成器，C 代码零改动。')
    A(' */')
    A('#ifndef TD_PLANT_META_H')
    A('#define TD_PLANT_META_H')
    A('')
    A('/* ---- 能力标签 ---- */')
    for nm, v in (('FLOAT', AF_FLOAT), ('SHIELD', AF_SHIELD),
                  ('SHOOT', AF_SHOOT), ('PRODUCE', AF_PRODUCE),
                  ('LAND', AF_LAND), ('WATER', AF_WATER),
                  ('LILY', AF_LILY), ('POT', AF_POT),
                  ('EXTEND', AF_EXTEND), ('TRACK', AF_TRACK),
                  ('LOB', AF_LOB), ('MAGNET', AF_MAGNET),
                  ('SQUASH', AF_SQUASH), ('CHOMPER', AF_CHOMPER),
                  ('BLOVER', AF_BLOVER), ('MINE', AF_MINE),
                  ('ONESHOT', AF_ONESHOT), ('EXPLODE', AF_EXPLODE),
                  ('DEATH', AF_DEATH), ('MULTI', AF_MULTI),
                  ('ALLLINE', AF_ALLLINE), ('OFFSET', AF_OFFSET),
                  ('MELEE', AF_MELEE), ('MELEE_AREA', AF_MELEE_AREA),
                  ('MELEE_ALL', AF_MELEE_ALL),
                  ('SPIKE', AF_SPIKE), ('NOEAT', AF_NOEAT)):
        A('#define TD_AF_%-8s 0x%07X' % (nm, v))
    A('')
    A('/* ---- 弹道类型 ---- */')
    A('#define TD_TRAJ_NONE  0')
    A('#define TD_TRAJ_LINE  1   /* 直线 */')
    A('#define TD_TRAJ_LOB   2   /* 抛物线（fireMethodFlags & 0x02） */')
    A('#define TD_TRAJ_TRACK 3   /* 追踪（fireMethodFlags & 0x20） */')
    A('')
    A('/* ---- 护盾可保护对象位图（每位对应一株被保护植物）---- */')
    A('typedef struct { const char *name; int bit; } TDCoverTarget;')
    A('static const TDCoverTarget TD_COVER_TARGETS[] = {')
    for c in covered[:32]:
        A('\t{ %s, %d },' % ('"%s"' % c, cover_bit[c]))
    A('};')
    A('#define TD_COVER_TARGET_COUNT ((int)(sizeof(TD_COVER_TARGETS)/sizeof(TD_COVER_TARGETS[0])))')
    A('')
    A('/* ---- 植物元数据 ---- */')
    A('typedef struct {')
    A('\tconst char *name;')
    A('\tint flags;          /* TD_AF_* 位标志 */')
    A('\tunsigned int coverMask; /* 护盾可保护对象位图 */')
    A('\tint coverSelf;      /* 1 = 覆盖自己（南瓜套娃） */')
    A('\tint trajectory;     /* TD_TRAJ_* */')
    A('\tint gridMask;       /* plantGridType 位掩码（bit N = 类型 N） */')
    A('\tint shotCount;      /* 同时发射路数（fireProjectileList 数量） */')
    A('\tint offsetLineMask; /* 行偏移位掩码（bit N+1 = 偏移 N） */')
    A('\tint checkAllLine;   /* 1 = 搜索所有行（checkAllLine） */')
    A('\tfloat meleeInterval; /* 近战/范围攻击间隔（秒） */')
    A('\tfloat meleeWidth;   /* 攻击范围宽（世界像素） */')
    A('\tfloat meleeHeight;  /* 攻击范围高（世界像素） */')
    A('\tfloat meleeDamage;  /* 近战/范围攻击伤害（0 = 用默认 20） */')
    A('\tint   meleeCheckLine;/* 1 = 范围攻击限本行；0 = 跨所有行（AOE） */')
    A('\tint   physiqueTypeFlags; /* CHARACTER_PHYSIQUE_TYPE 位掩码 */')
    A('\tint   maskFlags;     /* 碰撞掩码 */')
    A('\tint   collisionFlags;/* 碰撞掩码 */')
    A('\tint gridOverride;   /* plantGridOverrideType（槽位覆盖类型） */')
    A('\tfloat explodeRangeX;/* 爆炸范围 X（格） */')
    A('\tfloat explodeRangeY;/* 爆炸范围 Y（格） */')
    A('\tfloat explodeHurt;  /* 爆炸伤害（默认 1800） */')
    A('} TowerDefensePlantMeta;')
    A('')
    A('static const TowerDefensePlantMeta TD_PLANT_META[] = {')
    for r in rows:
        gm = 0
        for g in r['grid']:
            if 0 <= g < 32:
                gm |= 1 << g
        tj = {'NONE': 0, 'LINE': 1, 'LOB': 2, 'TRACK': 3}[r['traj']]
        om = 0
        for ol in r['offsetLines']:
            if -1 <= ol < 30:
                om |= 1 << (ol + 1)   # 偏移 0 存 bit1，-1 存 bit0
        # 逐字段构造，避免格式串与参数个数错位
        _f = [
            '"%s"' % r['name'],
            '0x%07X' % r['flags'],
            '0x%08X' % r['coverMask'],
            '%d' % r['coverSelf'],
            '%d' % tj,
            '0x%08X' % gm,
            '%d' % r['shotCount'],
            '0x%08X' % om,
            '%d' % r['checkAllLine'],
            '%.1ff' % r['meleeInterval'],
            '%.1ff' % r['meleeWidth'],
            '%.1ff' % r['meleeHeight'],
            '%.1ff' % r['meleeDamage'],
            '%d' % r['meleeCheckLine'],
            '%d' % r['physiqueTypeFlags'],
            '%d' % r['maskFlags'],
            '%d' % r['collisionFlags'],
            '%d' % r['gridOverride'],
            '%.1ff' % r['explodeRangeX'],
            '%.1ff' % r['explodeRangeY'],
            '%.1ff' % r['explodeHurt'],
        ]
        A('\t{ %s },' % ', '.join(_f))
    A('};')
    A('#define TD_PLANT_META_COUNT ((int)(sizeof(TD_PLANT_META)/sizeof(TD_PLANT_META[0])))')
    A('')
    A('/* 名称 -> 元数据下标 的二分查找表（按名称排序）*/')
    A('typedef struct { const char *name; int metaIndex; } TDMetaNameIndex;')
    A('static const TDMetaNameIndex TD_META_NAME_INDEX[] = {')
    _srt = sorted(rows, key=lambda r: r['name'])
    for i, r in enumerate(_srt):
        A('\t{ %s, %d },' % ('"%s"' % r['name'], i))
    A('};')
    A('#define TD_META_NAME_COUNT ((int)(sizeof(TD_META_NAME_INDEX)/sizeof(TD_META_NAME_INDEX[0])))')
    A('')
    A('#endif /* TD_PLANT_META_H */')

    os.makedirs(os.path.dirname(OUT_H), exist_ok=True)
    open(OUT_H, 'w', encoding='utf-8').write('\n'.join(L) + '\n')
    print('-> %s（%d 株）' % (OUT_H, len(rows)))

    # ---- 统计 ----
    c = collections.Counter()
    for r in rows:
        for nm, v in (('FLOAT', AF_FLOAT), ('SHIELD', AF_SHIELD),
                      ('SHOOT', AF_SHOOT), ('PRODUCE', AF_PRODUCE),
                      ('LAND', AF_LAND), ('WATER', AF_WATER),
                      ('LILY', AF_LILY), ('POT', AF_POT),
                      ('TRACK', AF_TRACK), ('LOB', AF_LOB),
                      ('MAGNET', AF_MAGNET), ('SQUASH', AF_SQUASH),
                      ('CHOMPER', AF_CHOMPER), ('BLOVER', AF_BLOVER),
                      ('ONESHOT', AF_ONESHOT), ('EXPLODE', AF_EXPLODE),
                      ('DEATH', AF_DEATH), ('MULTI', AF_MULTI),
                      ('ALLLINE', AF_ALLLINE), ('OFFSET', AF_OFFSET),
                      ('MELEE', AF_MELEE), ('MELEE_AREA', AF_MELEE_AREA),
                      ('MELEE_ALL', AF_MELEE_ALL),
                      ('SPIKE', AF_SPIKE), ('NOEAT', AF_NOEAT)):
            if r['flags'] & v:
                c[nm] += 1
    print('\n=== 能力分布 ===')
    for k, n in c.most_common():
        print('  %-10s %3d' % (k, n))


if __name__ == '__main__':
    main()
