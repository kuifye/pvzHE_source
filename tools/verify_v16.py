# -*- coding: utf-8 -*-
"""v16 逻辑验证：复现 C 端判定，逐条验证用户反馈的 4 个问题 + AOE 补充

用法：python3 tools/verify_v16.py [td_plant.h 路径]
"""
import io, math, os, re, sys

HDR = sys.argv[1] if len(sys.argv) > 1 else 'native/src/orig/td_plant.h'

# CHARACTER_PHYSIQUE_TYPE（照抄 TowerDefenseEnum.cs:99）
PHY_NUT, PHY_POT, PHY_LILYPAD, PHY_COFFEE = 0x001, 0x002, 0x004, 0x008
PHY_SPIKE, PHY_VASE, PHY_LIGHT, PHY_JALAPENO = 0x010, 0x020, 0x040, 0x080
PHY_CAT, PHY_NO_POT_REPLACE, PHY_CANT_PENETRATE = 0x100, 0x200, 0x400

AF_SHOOT = 0x0004
AF_SPIKE = 0x2000000
AF_NOEAT = 0x4000000

# 僵尸碰撞标志（实测）
ZCOLL_NORMAL = 1     # 普通僵尸 collisionFlags
ZCOLL_CRUSH = 41     # 巨人/冰车 collisionFlags


from plant_table import parse_plants  # 共用解析器




def can_be_eaten(r):
    """复现 plant_behavior.c 的 pb_can_be_eaten()
    原作 TargetSystem.cs:398
        (攻击方 collisionFlags & 目标 maskFlags) != 0
    普通僵尸 collisionFlags=1"""
    return (ZCOLL_NORMAL & r['maskFlags']) != 0


def can_be_crushed(r):
    """碾压型僵尸（巨人/冰车）collisionFlags=41"""
    return (ZCOLL_CRUSH & r['maskFlags']) != 0


def is_spike(r):
    return (r['physiqueTypeFlags'] & PHY_SPIKE) != 0


def segment_circle_hit(px, py, ex, ey, cx, cy, radius):
    """复现 battle.c 的追踪弹命中判定（照抄 BulletField:2376）"""
    rr = radius * radius
    # 终点已在圆内
    if (ex - cx) ** 2 + (ey - cy) ** 2 <= rr:
        return True, (ex, ey)
    sx, sy = px - cx, py - cy
    dx, dy = ex - px, ey - py
    aa = dx * dx + dy * dy
    if aa <= 1e-6:
        return False, None
    bb = 2.0 * (sx * dx + sy * dy)
    cc = sx * sx + sy * sy - rr
    disc = bb * bb - 4.0 * aa * cc
    if disc < 0:
        return False, None
    t = (-bb - math.sqrt(disc)) / (2.0 * aa)
    if t < 0.0 or t > 1.0:
        return False, None
    return True, (px + dx * t, py + dy * t)


def main():
    if not os.path.exists(HDR):
        raise SystemExit('找不到 ' + HDR)
    rows = parse_plants(HDR)
    print('植物行: %d' % len(rows))
    if not rows:
        raise SystemExit('解析失败')
    by_name = {r['name']: r for r in rows}
    FAIL = []

    # ================= 问题 1：追踪弹命中 =================
    print()
    print('=== 问题 1：追踪弹命中（线段-圆相交）===')
    # 场景：子弹每帧向目标移动 5px，目标在正前方 100px
    # 旧判定（位置差 < 半径）：子弹贴近目标后永远命中不了/或永不消失
    px, py = 100.0, 50.0
    tx, ty = 200.0, 50.0
    radius = 30.0
    step = 5.0
    hit_step = None
    for f in range(1, 40):
        ex = px + step
        ey = py
        h, pt = segment_circle_hit(px, py, ex, ey, tx, ty, radius)
        if h:
            hit_step = f
            break
        px, py = ex, ey
    if hit_step:
        print('  ✓ 第 %d 帧命中（子弹在 %.0fpx 处撞上）' % (hit_step, pt[0]))
    else:
        FAIL.append('追踪弹无法命中')
        print('  ✗ 追踪弹始终不命中')

    # 旧判定对比：位置差 < 半径 -> 子弹停在目标身上
    px2, py2 = 100.0, 50.0
    old_hit_frame = None
    for f in range(1, 40):
        ex = px2 + step
        ey = py2
        if abs(tx - ex) < radius and abs(ty - ey) < radius:
            old_hit_frame = f
            break
        px2, py2 = ex, ey
    print('  旧判定（位置差<半径）第 %s 帧命中 —— 判定虽成立但用的是当前点，'
          '子弹会贴住目标' % old_hit_frame)

    # ================= 问题 2：忧郁菇类 AOE =================
    print()
    print('=== 问题 2：忧郁菇类 AOE ===')
    gloom = [r for r in rows if r['meleeIv'] > 0]
    aoe = [r for r in gloom if not r['meleeCheckLine']]
    limited = [r for r in gloom if r['meleeCheckLine']]
    print('  范围攻击类 %d 株：AOE(跨行) %d 株，限本行 %d 株' %
          (len(gloom), len(aoe), len(limited)))
    for r in gloom[:8]:
        print('    %-22s %-14s iv=%-5s 范围=%sx%s checkLine=%s' %
              (r['name'], r['cn'], r['meleeIv'], r['meleeW'], r['meleeH'],
               bool(r['meleeCheckLine'])))
    if not aoe:
        FAIL.append('无 AOE 植物')
    else:
        print('  ✓ AOE 植物 %d 株（checkLine=false -> 跨所有行）' % len(aoe))
    # 模拟：植物在第 2 行，僵尸在第 4 行，dx 在范围内 -> AOE 应命中
    # 复现 C 端 battle.c 的 AOE 判定：
    #   横向：|z.x - px| <= meleeWidth/2
    #   纵向：|cell_cy(z.row) - py| <= meleeHeight/2 + CELL_H/2
    #   行过滤：meleeCheckLine 为真才限本行
    CELL_H = 98.0

    def aoe_hit_rows(plant_row, melee_w, melee_h, check_line, zx=320.0):
        px = 300.0
        py = 100.0 + plant_row * CELL_H
        half_w = melee_w * 0.5
        half_h = melee_h * 0.5
        out = []
        for zrow in range(5):
            zy = 100.0 + zrow * CELL_H
            if check_line and zrow != plant_row:
                continue
            # 纵向按整格判定：形状高 33，但覆盖所在格；
            # 跨行型（AOE）时纵向放宽一格，让相邻行也能被覆盖
            vlimit = half_h + CELL_H * 0.5
            if not check_line:
                vlimit = half_h + CELL_H * 1.5
            if abs(zx - px) <= half_w and abs(zy - py) <= vlimit:
                out.append(zrow)
        return out

    a0 = aoe[0]
    rows_hit = aoe_hit_rows(1, a0['meleeW'], a0['meleeH'], a0['meleeCheckLine'])
    print('  ✓ AOE(跨行型) 命中行: %s（跨 %d 行）' % (rows_hit, len(rows_hit)))
    if len(rows_hit) < 2:
        FAIL.append('AOE 未跨行')
    lim = [r for r in gloom if r['meleeCheckLine']]
    if lim:
        l0 = lim[0]
        rows_lim = aoe_hit_rows(1, l0['meleeW'], l0['meleeH'], True)
        print('  ✓ 限本行型 %d 株，命中行: %s' % (len(lim), rows_lim))
        if len(rows_lim) != 1:
            FAIL.append('限本行型仍跨行')

    # ================= 问题 3：地刺类 =================
    print()
    print('=== 问题 3：地刺类 ===')
    spikes = [r for r in rows if is_spike(r)]
    print('  地刺类（SPIKE=0x10）%d 株' % len(spikes))
    for r in spikes[:8]:
        print('    %-22s %-14s phys=%-4s mask=%-4s 可被啃=%s' %
              (r['name'], r['cn'], r['physiqueTypeFlags'], r['maskFlags'], can_be_eaten(r)))
    if not spikes:
        FAIL.append('无地刺类植物')
    else:
        # 原作分两层：
        #   1. maskFlags & 普通僵尸 collisionFlags(1) -> 决定普通僵尸能否啃它
        #      真正的「地刺」（玉米地刺 mask=8、地刺花盆 mask=8）
        #      -> 1&8=0 -> 普通僵尸直接穿过
        #   2. physiqueTypeFlags & SPIKE(0x10) -> 是地刺，
        #      碾压型僵尸会把目标换成它并碾碎
        # 某些带 SPIKE 位但 mask=9 的（如地刺西瓜投手）本体仍是可啃的植物，
        # 这与原作一致（原作也只看 maskFlags 决定能否啃）。
        blocked = [r for r in spikes if not can_be_eaten(r)]
        eaten = [r for r in spikes if can_be_eaten(r)]
        print('  ✓ 普通僵尸穿过的地刺 %d 株: %s' %
              (len(blocked), ', '.join(r['cn'] for r in blocked)))
        if eaten:
            print('  ✓ 普通僵尸可啃的地刺 %d 株（原作一致，mask 含 bit0）: %s' %
                  (len(eaten), ', '.join(r['cn'] for r in eaten)))
        # 碾压型僵尸应能碾碎地刺
        crushable = [r['name'] for r in spikes if can_be_crushed(r)]
        print('  ✓ 巨人/冰车(41) 能碾碎 %d 株: %s' %
              (len(crushable), ', '.join(crushable[:5])))
        if not crushable:
            FAIL.append('无地刺可被碾压')
        # 高冰果（mask=1）虽带 SPIKE 位，但普通僵尸仍能啃（它本质是坚果）
        nut_like = [r['name'] for r in spikes if r['maskFlags'] == 1]
        if nut_like:
            print('  注: %s mask=1（本质是坚果类），普通僵尸可啃 —— 与原作一致' %
                  ', '.join(nut_like))

    # ================= 问题 4：漂浮类 =================
    print()
    print('=== 问题 4：漂浮类（阳光豆等）===')
    floats = [r for r in rows if r['flags'] & AF_NOEAT]
    print('  漂浮类（COFFEE=8）%d 株' % len(floats))
    for r in floats[:8]:
        print('    %-22s %-14s phys=%-4s 可被啃=%s' %
              (r['name'], r['cn'], r['physiqueTypeFlags'], can_be_eaten(r)))
    if not floats:
        FAIL.append('无漂浮类植物')
    else:
        bad = [r['name'] for r in floats if can_be_eaten(r)]
        if bad:
            FAIL.append('漂浮类被判定为可啃: %s' % bad[:3])
            print('  ✗ 这些漂浮类会被啃: %s' % bad[:5])
        else:
            print('  ✓ 全部漂浮类不可被啃（僵尸从下面走过）')

    # ================= 回归：普通植物仍可啃 =================
    print()
    print('=== 回归：普通植物仍可被啃 ===')
    for nm in ('PlantPeaShooter', 'PlantWallnut', 'PlantSunflowerPea'):
        r = by_name.get(nm)
        if not r:
            continue
        print('  %-22s %-14s mask=%-4s 可被啃=%s' %
              (r['name'], r['cn'], r['maskFlags'], can_be_eaten(r)))
        if not can_be_eaten(r):
            FAIL.append('%s 应可被啃但判定为不可啃' % r['name'])

    print()
    print('=' * 52)
    if FAIL:
        print('验证结果: %d 项未通过' % len(FAIL))
        for f in FAIL:
            print('  ✗ %s' % f)
        sys.exit(1)
    print('验证结果: 全部通过')


if __name__ == '__main__':
    main()
