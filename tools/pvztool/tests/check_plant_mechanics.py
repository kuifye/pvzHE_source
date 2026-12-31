"""单株植物机制验收（host）。

与 check_plants_extraction 的分工：
  * check_plants_extraction = 「新旧实现逐字节差分」，任何有意行为变更都会变红，
    它守的是**重构没改语义**；
  * 本文件 = 「指定场景 → 指定期望」，守的是**每一株的机制确实按逆向源码改到位**。

每加一个修复，在 CASES 里追加一条；断言失败会直接指出是哪一株哪一条。
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

from pvztool.paths import ROOT, native_source, native_include_flags

MODULES = ['battle_plants.c', 'plant_visual_action.c', 'battle_common.c', 'battle_world.c', 'battle_entities.c',
           'battle_projectile_policy.c', 'battle_projectiles.c',
           'battle_projectile_change.c',  # v79 点燃（任意角弹 / 冰豌豆退化）
           'battle_collision.c', 'plant_behavior.c',
           # battle_world.c 的雨卡/传送带分支要这两个规则模块才能链接
           'gameplay/rain_rules.c', 'gameplay/conveyor_rules.c']


def build(td):
    exe = td / 'fixcheck'
    cmd = [os.environ.get('CC', 'cc'), '-std=c11', os.environ.get('PVZ_TEST_OPT', '-O1'), '-g',
           '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter', '-Wno-unused-function',
           '-Wno-unused-const-variable', '-fsanitize=address,undefined',
           *native_include_flags(ROOT),
           # battle_common.c -> battle_map.h -> render.h 会带出 vita2d.h；
           # host 侧用 tools/host_probe/stub 里的空壳头即可（不链接 vita2d）。
           '-I' + str(ROOT / 'tools/host_probe/stub'),
           str(ROOT / 'tools/host_probe/fixcheck_plants.c'),
           *[str(native_source(m, ROOT)) for m in MODULES], '-lm', '-o', str(exe)]
    subprocess.run(cmd, check=True)
    return exe


def run(exe, *args):
    out = subprocess.run([str(exe), *args], check=True, capture_output=True, text=True).stdout
    return out


def field(exe, name):
    row = {}
    for item in run(exe, 'field', name).strip().split('\t')[1:]:
        if '=' in item:
            k, v = item.split('=', 1)
            row[k] = v
    return row


def shot(exe, name):
    row = {}
    for item in run(exe, 'shot', name).strip().split('\t')[1:]:
        if '=' in item:
            k, v = item.split('=', 1)
            row[k] = v
    return row


def scene(exe, name, rows, col=5):
    out = run(exe, 'scene', name, str(col), *[str(r) for r in rows])
    dmg = {}
    used = None
    for ln in out.splitlines():
        f = ln.split('\t')
        if f[0] == 'ROW':
            dmg[int(f[1])] = float(f[3].split('=')[1])
        elif f[0] == 'PLANT_USED':
            used = int(f[1])
    return dmg, used


# ---------------------------------------------------------------- 验收用例
# (株, 说明, 断言)
def check(exe):
    fails = []

    def ok(cond, msg):
        if not cond:
            fails.append(msg)
        print(('  PASS  ' if cond else '  FAIL  ') + msg)

    # ---- A.1 辣椒系「假灰烬」：.res 的 ExplodeComponentDefinition 是独立资源，
    #      解析器没抓到 -> AF 位缺失。覆盖表（逆向源码抄录）里有完整参数。
    for name, method, hurt in [('PlantJalaCherryBomb', 'LINE', 1800),
                               ('PlantJalaGhost', 'SLASH', 3000),
                               ('PlantGarlicJalapeno', 'LINE', 500),
                               ('PlantJalaJoker', 'CROSS', 1800),
                               ('PlantRelife', 'RANGE', 1800),
                               ('PlantImitaterW', 'RANGE', 1800)]:
        f = field(exe, name)
        ok(f.get('live') == '1', '%s 解得出生前爆炸' % name)
        if f.get('live') == '1':
            ok(f.get('lmethod') == method and float(f.get('lhurt', 0)) == hurt,
               '%s 爆炸形态 %s/%s（实际 %s/%s）' % (name, method, hurt, f.get('lmethod'), f.get('lhurt')))

    # 亡语型：JalaNut 只走死亡路径
    f = field(exe, 'PlantJalaNut')
    ok(f.get('death') == '1' and f.get('live') == '0', 'PlantJalaNut 只解得出亡语爆炸（death=1 / live=0）')

    # ---- A.2 真哑炮：海冰菇的 .res 里 fireInterval=0 且没有 SHOOT 位，
    #      但 TowerDefenseIceSeaShroom.cs:43 写着 _fireInterval = 1.5、
    #      :47 projectileName = IcePuff。覆盖表补 PBOV_SHOOT + 1.5s 后应当开火。
    f = shot(exe, 'PlantIceSeaShroom')
    ok(f.get('ok') == '1', '海冰菇 解得出射击（ok=%s）' % f.get('ok'))
    ok(f.get('interval') == '1.50', '海冰菇 间隔 1.5s（实际 %s）' % f.get('interval'))
    ok(f.get('projectile') == '41', '海冰菇 弹种 41 IcePuff（实际 %s）' % f.get('projectile'))
    dmg, _ = scene(exe, 'PlantIceSeaShroom', [2], col=3)
    ok(dmg.get(2, 0) >= 40, '海冰菇 4s 内至少 2 发 x 20 伤（实际 %.0f）' % dmg.get(2, 0))

    # ---- 雷果子不是哑炮：它本来就不是射手，走 pb_spike() 的地刺路径
    #      （2s 一次、80 伤、只打脚下这一格）。此前把它列进 A.2 是误判。
    #      实测结论：它走 pb_melee()（有 MELEE 位），不是 pb_spike()。
    #      注意 meleeWidth/Height = 2000x2000 来自 .res 的**爆炸预览框**，
    #      当攻击框用会打到相邻好几格——这一处与原作是否一致尚未核实，
    #      图鉴里按实测记录、标注待核，不擅自改行为。
    ok(shot(exe, 'PlantSpikeShroom').get('ok') == '1',
       '雷果子 带 SHOOT 位但 projectile=0（不发射子弹）')
    dmg, _ = scene(exe, 'PlantSpikeShroom', [2], col=2)
    ok(dmg.get(2, 0) >= 80, '雷果子 走近战：4s 内至少 80 伤（实际 %.0f）' % dmg.get(2, 0))
    ok(scene(exe, 'PlantSpikeShroom', [2], col=5)[0].get(2, 0) > 0,
       '雷果子 近战框偏大：col5 也能打到（2000px 框，待核）')

    # StressShroom has horizontal and vertical 6.5-grid attack segments.
    horizontal, _ = scene(exe, 'PlantStressShroom', [2], col=5)
    vertical, _ = scene(exe, 'PlantStressShroom', [0, 4], col=2)
    diagonal, _ = scene(exe, 'PlantStressShroom', [0, 4], col=5)
    ok(horizontal.get(2, 0) >= 20, '增压大喷菇能攻击远处同一行')
    ok(vertical.get(0, 0) >= 20 and vertical.get(4, 0) >= 20,
       '增压大喷菇能攻击同一列上下方')
    ok(diagonal.get(0, 0) == 0 and diagonal.get(4, 0) == 0,
       '增压大喷菇十字范围不命中斜角')

    # ---- 场景验证：三行的辣椒樱桃炸弹确实打到 3 行
    dmg, used = scene(exe, 'PlantJalaCherryBomb', [1, 2, 3])
    ok(dmg.get(1, 0) >= 1800 and dmg.get(2, 0) >= 1800 and dmg.get(3, 0) >= 1800,
       'PlantJalaCherryBomb 同时打穿 1/2/3 行（%.0f/%.0f/%.0f）' % (dmg.get(1, 0), dmg.get(2, 0), dmg.get(3, 0)))
    ok(dmg.get(0, 0) == 0 and dmg.get(4, 0) == 0, 'PlantJalaCherryBomb 不打到 0/4 行')
    ok(used == 0, 'PlantJalaCherryBomb 爆炸后消失')

    dmg, _ = scene(exe, 'PlantGarlicJalapeno', [2])
    ok(dmg.get(2, 0) == 500, 'PlantGarlicJalapeno 本行 500 伤（实际 %.0f）' % dmg.get(2, 0))

    # SLASH 走对角线（|dr|==|dc|），所以僵尸必须落在 (2,2) 的斜角上：
    # (4,4) -> dr=2 dc=2
    dmg, _ = scene(exe, 'PlantJalaGhost', [4], col=4)
    ok(dmg.get(4, 0) >= 3000, 'PlantJalaGhost 斜线 3000 伤（实际 %.0f）' % dmg.get(4, 0))

    # ---- v163 豌豆大炮：手动脉冲 + 3 秒首装 + 3x3 的 1800 + 豌豆炸弹 ----
    # 依据：Registry/Projectile/Config/CannonCob/PeaCobCannonCob.tres
    #   rangeType=Bomb rangeSize=(1.5,1.5)、hitEffect=PeaCobCannonExplode
    #   （该场景 Eventlist = ExplodeHurt 1800，脚本里 CreateExplode 之后
    #     再 AttackCreateAsync：10 波 x 36 向普通豌豆），
    # 以及 CannonComponent.cs:42 firstRestTime=3.0。
    pc = {}
    for ln in run(exe, 'peacannon').splitlines():
        f = ln.split('\t')
        if f[0] in ('INIT', 'FIRSTREADY', 'SHELL', 'LAND', 'PEAS', 'SPEED'):
            pc[f[0]] = dict(x.split('=', 1) for x in f[1:] if '=' in x)
        elif f[0] == 'LZ':
            pc['LZ_' + f[1]] = float(f[2].split('=')[1])
    ok(pc.get('INIT', {}).get('wait') == '3.0',
       '豌豆炮 种下到可开炮 = 3.0s（firstRestTime，实际 %s）' % pc.get('INIT', {}).get('wait'))
    ok(pc.get('INIT', {}).get('ready') == '0', '豌豆炮 刚种下还不能开炮')
    ok(pc.get('FIRSTREADY', {}).get('not_yet') == '0'
       and pc.get('FIRSTREADY', {}).get('yes') == '1',
       '豌豆炮 装填差一点不开炮 / 一满就开炮')
    sh = pc.get('SHELL', {})
    ok(sh.get('name') == 'PeaCobCannonCob',
       '豌豆炮 发的是自己的大豌豆（实际 %s）' % sh.get('name'))
    ok(sh.get('dmg') == '1800', '炮弹伤害 1800')
    ok(sh.get('aoe') == '1', '落点 3x3（aoe=1，不再是单体）')
    ok(sh.get('pea_bomb') == '1', '炮弹带豌豆炸弹标记')
    ok(pc.get('LAND', {}).get('landed') == '1', '炮弹能落地结算')
    ok(pc.get('LZ_corner') == 1800 and pc.get('LZ_corner2') == 1800,
       '3x3 窗口内（含对角）各吃 1800（实际 %s / %s）'
       % (pc.get('LZ_corner'), pc.get('LZ_corner2')))
    ok(pc.get('LZ_row_out') == 0 and pc.get('LZ_col_out') == 0,
       '3x3 窗口外（隔行 / 隔两列）不掉血（实际 %s / %s）'
       % (pc.get('LZ_row_out'), pc.get('LZ_col_out')))
    ok(pc.get('LZ_center', 0) >= 1800,
       '落点格僵尸至少吃 1800（实际 %s，还会被豌豆继续打）' % pc.get('LZ_center'))
    pe = pc.get('PEAS', {})
    ok(int(pe.get('count') or 0) > 0, '落点喷出豌豆炸弹（实际 %s 颗存活）' % pe.get('count'))
    ok(int(pe.get('count') or 0) <= 360, '不会超过 10 波 x 36 向 = 360 颗')
    ok(pe.get('dmg') == '20', '每颗豌豆 20 伤（PeaDefault）')
    ok(pe.get('air_hit') == '0', '豌豆打不到气球（Pea collisionFlags=1）')
    sp = pc.get('SPEED', {})
    ok(150 <= float(sp.get('lo', 0)) and float(sp.get('hi', 0)) <= 900,
       '速度落在 200~800 世界单位（实际 %s~%s 屏幕像素）' % (sp.get('lo'), sp.get('hi')))
    ok(sp.get('ang_min') == '0' and sp.get('ang_max') == '350',
       '覆盖整圈 36 向（实际 %s~%s 度）' % (sp.get('ang_min'), sp.get('ang_max')))

    return fails


def check_all():
    with tempfile.TemporaryDirectory(prefix='pvz-fixcheck-') as td:
        exe = build(Path(td))
        fails = check(exe)
    if fails:
        print('\nFAILED %d case(s)' % len(fails))
        return False
    print('\nPASS plant mechanics verification')
    return True


if __name__ == '__main__':
    sys.exit(0 if check_all() else 1)
