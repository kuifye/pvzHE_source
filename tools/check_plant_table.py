# -*- coding: utf-8 -*-
"""校验植物表：槽位分类 / 追踪 / 近战 / 爆炸
直接按 TowerDefensePlantRow 的字段顺序解析，模拟 C 端判定。
用法：python3 tools/check_plant_table.py [td_plant.h 路径]
"""
import io, os, re, sys, collections

HDR = sys.argv[1] if len(sys.argv) > 1 else 'native/src/orig/td_plant.h'

# PLANTGRIDTYPE（照抄 TowerDefenseEnum.PLANTGRIDTYPE）
NOONE, SOIL, GROUND, WATER, AIR, LILYPAD, POT, SURROUND = 0, 1, 2, 3, 4, 5, 6, 7

SLOT_GROUND, SLOT_AIR, SLOT_POT, SLOT_LILYPAD, SLOT_WATER, SLOT_SURROUND = range(6)
SLOT_NAME = {SLOT_GROUND: 'GROUND', SLOT_AIR: 'AIR', SLOT_POT: 'POT',
             SLOT_LILYPAD: 'LILYPAD', SLOT_WATER: 'WATER', SLOT_SURROUND: 'SURROUND'}

AF_SHOOT = 0x0004
AF_TRACK = 0x0200
AF_LOB = 0x0400
AF_FLOAT = 0x0001
AF_MELEE = 0x400000
AF_MELEE_AREA = 0x800000
AF_MELEE_ALL = 0x1000000
AF_EXPLODE = 0x20000
AF_ONESHOT = 0x10000


from plant_table import parse_plants  # 共用解析器




def slot_of(r):
    """复现 plant_behavior.c 的 pb_slot_of()"""
    gm, ov = r['grid'], r['override']
    if ov == POT:      return SLOT_POT
    if ov == LILYPAD:  return SLOT_LILYPAD
    if ov == SURROUND: return SLOT_SURROUND
    if ov == AIR:      return SLOT_AIR
    if ov == WATER:    return SLOT_WATER
    if ov == GROUND:   return SLOT_GROUND
    if gm & (1 << AIR):      return SLOT_AIR
    if gm & (1 << WATER):    return SLOT_WATER
    if gm & (1 << LILYPAD):  return SLOT_LILYPAD
    if gm & (1 << POT):      return SLOT_POT
    if gm & (1 << SURROUND): return SLOT_SURROUND
    return SLOT_GROUND


def main():
    if not os.path.exists(HDR):
        raise SystemExit('找不到 ' + HDR)
    rows = parse_plants(HDR)
    print('植物行: %d' % len(rows))
    if not rows:
        raise SystemExit('解析失败')

    print()
    print('=== 1. 槽位分类分布（同类互斥的依据）===')
    c = collections.Counter(slot_of(r) for r in rows)
    for k in (SLOT_GROUND, SLOT_AIR, SLOT_POT, SLOT_LILYPAD, SLOT_WATER, SLOT_SURROUND):
        print('   %-10s %3d 株' % (SLOT_NAME[k], c.get(k, 0)))
    print()
    for k in (SLOT_GROUND, SLOT_AIR, SLOT_POT, SLOT_LILYPAD, SLOT_WATER, SLOT_SURROUND):
        names = [r['cn'] for r in rows if slot_of(r) == k][:6]
        print('   %-10s %s' % (SLOT_NAME[k], ', '.join(names)))

    print()
    print('=== 2. 射击能力校验（fire>0 必须有 TD_AF_SHOOT）===')
    bad = [(r['name'], r['fire'], hex(r['flags'])) for r in rows
           if r['fire'] > 0 and not (r['flags'] & AF_SHOOT)]
    print('   会射击但缺 SHOOT 标签: %d 株' % len(bad))
    for b in bad[:8]:
        print('     ', b)

    print()
    print('=== 3. 追踪类（应跨行追踪）===')
    tr = [r for r in rows if r['flags'] & AF_TRACK]
    print('   追踪类: %d 株（traj=TRACK 的会在 C 端走全屏搜索）' % len(tr))
    for r in tr[:8]:
        print('     %-22s %-12s traj=%d shots=%d allLine=%d' %
              (r['name'], r['cn'], r['traj'], r['shotCount'], r['checkAllLine']))

    print()
    print('=== 4. 近战/范围攻击（AttackComponent，忧郁菇类）===')
    ml = [r for r in rows if r['flags'] & AF_MELEE]
    print('   近战类: %d 株' % len(ml))
    for r in ml[:10]:
        print('     %-22s %-14s iv=%-5s w=%-6s h=%-6s allRow=%s' %
              (r['name'], r['cn'], r['meleeIv'], r['meleeW'], r['meleeH'],
               bool(r['flags'] & AF_MELEE_ALL)))
    # 校验：meleeIv>0 的必须有 MELEE 标签
    bad2 = [r['name'] for r in rows if r['meleeIv'] > 0 and not (r['flags'] & AF_MELEE)]
    print('   meleeIv>0 但缺 MELEE 标签: %d 株 %s' % (len(bad2), bad2[:5]))

    print()
    print('=== 5. 爆炸类（explodeRange）===')
    ex = [r for r in rows if r['exX'] > 0]
    print('   有爆炸范围: %d 株' % len(ex))
    for r in ex[:12]:
        print('     %-24s %-14s %sx%s 格  伤害=%s  flags=%s' %
              (r['name'], r['cn'], r['exX'], r['exY'], r['exHurt'], hex(r['flags'])))
    # 一次性 + 爆炸标记的（樱桃炸弹这类）
    oneshot = [r for r in rows if r['flags'] & AF_ONESHOT]
    print('   一次性植物: %d 株' % len(oneshot))
    for r in oneshot[:10]:
        print('     %-24s %-14s explode=%sx%s 伤害=%s flags=%s' %
              (r['name'], r['cn'], r['exX'], r['exY'], r['exHurt'], hex(r['flags'])))

    print()
    print('=== 6. 漂浮类抽样（AIR 槽）===')
    fl = [r for r in rows if r['flags'] & AF_FLOAT]
    print('   漂浮类: %d 株' % len(fl))
    for r in fl[:8]:
        print('     %-22s %-12s slot=%s' % (r['name'], r['cn'], SLOT_NAME[slot_of(r)]))

    print()
    print('=== 7. 护盾类抽样 ===')
    sh = [r for r in rows if r['flags'] & 0x0002]
    print('   护盾类: %d 株' % len(sh))
    for r in sh[:8]:
        print('     %-22s %-12s slot=%s coverSelf=%d' %
              (r['name'], r['cn'], SLOT_NAME[slot_of(r)], r['coverSelf']))


if __name__ == '__main__':
    main()
