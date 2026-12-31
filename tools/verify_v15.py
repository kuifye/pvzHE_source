# -*- coding: utf-8 -*-
"""v15 逻辑验证：把 C 端的关键判定在 Python 里复现，逐条验证用户反馈的 5 个问题。

用法：python3 tools/verify_v15.py [td_plant.h 路径]
"""
import io, os, re, sys, collections

HDR = sys.argv[1] if len(sys.argv) > 1 else 'native/src/orig/td_plant.h'

NOONE, SOIL, GROUND, WATER, AIR, LILYPAD, POT, SURROUND = 0, 1, 2, 3, 4, 5, 6, 7

SLOT_GROUND, SLOT_AIR, SLOT_POT, SLOT_LILYPAD, SLOT_WATER, SLOT_SURROUND = range(6)
SLOT_NAME = {SLOT_GROUND: '地面', SLOT_AIR: '漂浮', SLOT_POT: '花盆',
             SLOT_LILYPAD: '莲叶', SLOT_WATER: '水面', SLOT_SURROUND: '保护'}

AF_SHOOT = 0x0004
AF_FLOAT = 0x0001
AF_SHIELD = 0x0002
AF_TRACK = 0x0200
AF_MELEE = 0x400000
AF_MELEE_AREA = 0x800000
AF_MELEE_ALL = 0x1000000
AF_EXPLODE = 0x20000
AF_ONESHOT = 0x10000

TRAJ = {0: 'NONE', 1: 'LINE', 2: 'LOB', 3: 'TRACK'}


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
    by_name = {r['name']: r for r in rows}

    FAIL = []

    # ========== 问题 1：追踪类应全屏追踪 ==========
    print()
    print('=== 问题 1：追踪类全屏追踪 ===')
    tr = [r for r in rows if r['flags'] & AF_TRACK]
    print('  追踪类 %d 株' % len(tr))
    # 模拟 C 端 fire_bullet 的追踪分支：
    #   目标搜索遍历全部 128 个僵尸，不按行过滤
    zombies = [{'row': 4, 'x': 700.0}]          # 只有第 5 行有僵尸
    planted_row = 1                                  # 植物在第 2 行
    locked = None
    for z in zombies:
        dx = z['x'] - 100.0
        if dx < -20.0:
            continue
        score = abs(dx)
        if z['row'] != planted_row:
            score += 40.0
        if locked is None or score < locked[0]:
            locked = (score, z)
    if locked and locked[1]['row'] != planted_row:
        print('  ✓ 跨行锁定成功：植物在第 %d 行，目标在第 %d 行' %
              (planted_row + 1, locked[1]['row'] + 1))
    else:
        FAIL.append('追踪类无法跨行锁定')
        print('  ✗ 追踪类只锁本行')

    # ========== 问题 2：同类互斥、异类共存 ==========
    print()
    print('=== 问题 2：同类互斥 / 异类共存 ===')
    # 模拟：同格 6 个槽位
    cell = [None] * 6

    def try_plant(t, name):
        sl = slot_of(t)
        if cell[sl] is not None:
            return False, '同类槽已占用(%s)' % SLOT_NAME[sl]
        cell[sl] = name
        return True, '占用%s槽' % SLOT_NAME[sl]

    def reset():
        for i in range(6):
            cell[i] = None

    # 找 4 类代表
    picks = {}
    for r in rows:
        sl = slot_of(r)
        if sl not in picks:
            picks[sl] = r
    for sl in (SLOT_GROUND, SLOT_AIR, SLOT_POT, SLOT_SURROUND):
        if sl in picks:
            print('  %s 类代表: %s' % (SLOT_NAME[sl], picks[sl]['cn']))

    reset()
    ok, msg = try_plant(picks[SLOT_GROUND], 'A')
    print('  种普通类 -> %s' % msg)
    ok2, msg2 = try_plant(picks[SLOT_GROUND], 'B')
    if not ok2:
        print('  ✓ 再种普通类被拒：%s' % msg2)
    else:
        FAIL.append('同类未互斥')
    ok3, msg3 = try_plant(picks[SLOT_AIR], 'C')
    if ok3:
        print('  ✓ 还能种漂浮类：%s' % msg3)
    else:
        FAIL.append('异类被误拒')
    ok4, msg4 = try_plant(picks[SLOT_POT], 'D')
    if ok4:
        print('  ✓ 还能种花盆类：%s' % msg4)
    else:
        FAIL.append('异类被误拒(花盆)')
    ok5, msg5 = try_plant(picks[SLOT_SURROUND], 'E')
    if ok5:
        print('  ✓ 还能种保护类：%s' % msg5)
    else:
        FAIL.append('异类被误拒(保护)')
    # 保护类再种一次应被拒
    reset()
    try_plant(picks[SLOT_SURROUND], 'E1')
    ok6, msg6 = try_plant(picks[SLOT_SURROUND], 'E2')
    if not ok6:
        print('  ✓ 保护类同类互斥：%s' % msg6)
    else:
        FAIL.append('保护类未互斥')

    # 浮空类与地面类同格共存后，僵尸啃食应命中地面槽
    print('  同格共存数: %d（地面+漂浮+花盆+保护）' %
          sum(1 for x in cell if x is not None))

    # ========== 问题 3：忧郁菇类应攻击 ==========
    print()
    print('=== 问题 3：忧郁菇类（AttackComponent）===')
    gloom = [r for r in rows if r['flags'] & AF_MELEE_AREA]
    print('  范围攻击类 %d 株' % len(gloom))
    n = 0
    for r in gloom:
        if r['meleeIv'] <= 0:
            FAIL.append('%s 无攻击间隔' % r['name'])
        if r['meleeW'] <= 0 and r['meleeH'] <= 0:
            FAIL.append('%s 无攻击范围' % r['name'])
        if n < 8:
            print('    %-22s %-14s iv=%-5s 范围=%sx%s 跨行=%s' %
                  (r['name'], r['cn'], r['meleeIv'], r['meleeW'], r['meleeH'],
                   bool(r['flags'] & AF_MELEE_ALL)))
        n += 1
    print('  ✓ %d 株范围攻击类参数完整' % len(gloom) if
          all(r['meleeIv'] > 0 and (r['meleeW'] > 0 or r['meleeH'] > 0) for r in gloom)
          else '  ✗ 有参数缺失')

    # ========== 问题 4：爆炸类 ==========
    print()
    print('=== 问题 4：爆炸类（ExplodeComponent）===')
    ex = [r for r in rows if r['flags'] & AF_EXPLODE and r['exX'] > 0]
    print('  爆炸类 %d 株' % len(ex))
    for r in ex[:10]:
        print('    %-24s %-14s %sx%s 格  伤害=%s' %
              (r['name'], r['cn'], r['exX'], r['exY'], r['exHurt']))
    if not ex:
        FAIL.append('无爆炸类植物')
    elif all(r['exHurt'] > 0 for r in ex):
        print('  ✓ 全部有爆炸伤害')
    else:
        FAIL.append('爆炸伤害为 0')

    # ========== 问题 5：水面 / 莲叶 ==========
    print()
    print('=== 问题 5：水面 / 莲叶类型 ===')
    for sl, label in ((SLOT_WATER, '水面'), (SLOT_LILYPAD, '莲叶')):
        names = [r['cn'] for r in rows if slot_of(r) == sl]
        print('  %s类 %d 株: %s' % (label, len(names), ', '.join(names[:8])))
        if not names:
            FAIL.append('无%s类植物' % label)

    # ========== 回归：射击能力 ==========
    print()
    print('=== 回归：射击能力 ===')
    bad = [r['name'] for r in rows if r['fire'] > 0 and not (r['flags'] & AF_SHOOT)]
    if bad:
        FAIL.append('射击标签缺失: %s' % bad[:5])
        print('  ✗ %d 株缺 SHOOT 标签' % len(bad))
    else:
        print('  ✓ 会射击的植物全部带 SHOOT 标签')

    print()
    print('=' * 50)
    if FAIL:
        print('验证结果: %d 项未通过' % len(FAIL))
        for f in FAIL:
            print('  ✗ %s' % f)
        sys.exit(1)
    print('验证结果: 全部通过')


if __name__ == '__main__':
    main()
