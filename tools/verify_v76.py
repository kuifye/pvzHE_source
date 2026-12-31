#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v76 验证：矿工（含雪人矿工）钻地/出土动画与行为。

背景（用户 2026-11-05 反馈）：
  「矿工僵尸的行为表现不正确（还有类似的雪人矿工）：钻地、除磁力外无法
    被攻击（灰烬似乎能炸死）、最后一行出土眩晕一会，然后反向吃植物。
    这里有几个 bug：矿工僵尸，包括雪人矿工出土后缺失贴图；雪人僵尸钻地
    时动画配置不正确，需要和矿工僵尸的钻地动画一致（一个镐子在挖地）。」

根因（两处，都在渲染层而非状态机）：
  1. battle_render.c::zombie_render_state() 用 `strncmp(name,"ZombieDigger",12)`
     判定矿工 —— ZombieYetiDigger 不匹配，虽然 td_zombie.h 里它的 behave
     同样带 TD_ZBF_DIGGER、状态机照常钻地/出土，渲染却整段退回 ZS_WALK。
  2. zombie_sprite.c 的 DIGGER_EXTRA_CLIPS folder 白名单只有三组，雪人矿工
     不在其中；状态 17..20 编号又在 ZS_NSTATES(12) 之外，zs_pick 不会兜底，
     `if (!c) return 0` 直接让僵尸从场上消失（=「缺失贴图」）。

本版判据：状态判定改按行为位；雪人矿工复用 ZombieDigger 的
Dig/Drill/Land/Dizzy 四条（原作 YetiDigger 同样是 SetAnimation("Dig")，
镐子由 ArmorPick 图层提供）；任何 DIGGER 状态都不得返回 0。
"""
import glob
import math
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'native/src')
DATA = os.path.join(ROOT, 'vpk/PVZH/assets/game/zombies')
if not os.path.isdir(DATA):
    DATA = os.path.join(ROOT, 'native/assets/game/zombies')

fails = []


def check(name, ok, detail=''):
    print('%-4s %s%s' % ('OK' if ok else 'FAIL', name,
                         ('  ' + detail) if (detail and not ok) else ''))
    if not ok:
        fails.append(name)


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace') as f:
        return f.read()


render = read('native/src/battle/battle_render.c')
sprite = read('native/src/animation/zombie_sprite.c')
extra = read('native/src/animation/zombie_digger_extra.h')
zombies = read('native/src/battle/battle_zombies.c')
common = read('native/src/battle/battle_common.h')
plants = read('native/src/battle/battle_plants.c')
tdz = read('native/src/orig/td_zombie.h')
yeti_cs = read('resources/pvz_src/TowerDefenseZombieYetiDigger.cs')

# ---- A. 状态判定改按行为位 ----
check('A1 矿工状态按 TD_ZBF_DIGGER 行为位判定',
      re.search(r'if\s*\(z->zbh\s*&\s*TD_ZBF_DIGGER\)\s*\{', render) is not None)
check('A2 不再用 ZombieDigger 名字前缀排除雪人矿工',
      'strncmp(zdef(z)->name, "ZombieDigger", 12)' not in render)
for tag, pat in (
    ('A3 dig==1 播 Dig', r'z->dig == 1\) return ZS_DIGGER_DIG'),
    ('A4 dig_t<0.75 播 Drill', r'dig_t < 0\.75f\) return ZS_DIGGER_DRILL'),
    ('A5 dig_t<2.0 播 Land', r'dig_t < 2\.0f\) return ZS_DIGGER_LAND'),
    ('A6 dig_t<3.75 播 Dizzy', r'dig_t < 3\.75f\) return ZS_DIGGER_DIZZY'),
):
    check(tag, re.search(pat, render) is not None)
check('A7 注释记录了 dig_reversed 反向吃植物', 'dig_reversed' in render)
# 出土三段是强制动画，不能被上一帧残留的 attacking 顶掉；
# 但 attacking 判定本身必须保留（普通僵尸的啃食动画靠它）。
rstate = render[render.find('static int zombie_render_state('):]
check('A8 attacking 判定仍在且排在矿工四段之后',
      'if (z->attacking) return ZS_ATTACK;' in rstate and
      rstate.find('ZS_DIGGER_DIZZY') < rstate.find('if (z->attacking) return ZS_ATTACK;'))

# ---- B. 四条 clip 表 ----
clips = re.findall(r'\{\s*"([^"]+)",\s*(\d+),\s*(\d+),\s*([\d.]+),\s*(-?\d+)\s*\}', extra)
check('B1 DIGGER_EXTRA_CLIPS 共 16 条', len(clips) == 16)
check('B2 前三组是矿工/机枪豌豆矿工/土豆雷矿工',
      len(clips) >= 12 and
      all('ZombieDigger' in clips[i][0] for i in range(0, 4)) and
      all('DiggerGatlingPea' in clips[i][0] for i in range(4, 8)) and
      all('DiggerPotatoMine' in clips[i][0] for i in range(8, 12)))
check('B3 第 13~16 条是雪人矿工复用的矿工镐子动画',
      len(clips) == 16 and
      [os.path.basename(c[0]) for c in clips[12:16]] ==
      ['ZombieDigger_Dig.png', 'ZombieDigger_Drill.png',
       'ZombieDigger_Land.png', 'ZombieDigger_Dizzy.png'])
check('B4 帧数按 18/18/15/21 与 zanim 时序对齐',
      len(clips) >= 16 and [int(clips[i][1]) for i in range(12, 16)] == [18, 18, 15, 21])

# ---- C. clip 映射与兜底 ----
check('C1 folder 映射含 ZombieYetiDigger -> 12',
      re.search(r'strcmp\(folder,\s*"ZombieYetiDigger"\)\s*\?\s*12', sprite) is not None)
check('C2 其它带 DIGGER 位的矿工回退到 base=0',
      'TD_ZOMBIE_DEFS[type].behave & TD_ZBF_DIGGER' in sprite and
      re.search(r'base\s*=\s*0;', sprite) is not None)
check('C3 DIGGER 显示态永远有 clip 兜底（不返回 0）',
      re.search(r'if\s*\(!c\s*&&\s*st\s*>=\s*ZS_DIGGER_DIG\s*&&\s*st\s*<=\s*ZS_DIGGER_DIZZY\)\s*\n?\s*c\s*=\s*zs_pick\(type,\s*ZS_WALK', sprite) is not None)
# 只在 draw_zombie_sprite 函数体内比位置（文件前面还有别的 `if (!c) return 0;`）
body = sprite[sprite.find('int draw_zombie_sprite('):]
check('C4 兜底位于 draw_zombie_sprite 的 return 0 之前',
      'zs_pick(type, ZS_WALK, var)' in body and
      body.find('zs_pick(type, ZS_WALK, var)') < body.find('if (!c) return 0;'))

# ---- D. 素材实际存在且非空 ----
def pages(folder, clip):
    stem = '%s_%s' % (folder, clip)
    return sorted(glob.glob(os.path.join(DATA, folder, stem + '__part*.png')))

check('D1 雪人矿工自身没有 Dig/Drill/Land/Dizzy 条（所以必须复用）',
      all(len(pages('ZombieYetiDigger', c)) == 0
          for c in ('Dig', 'Drill', 'Land', 'Dizzy')))
check('D2 雪人矿工 Walk/Eat 条在包里',
      len(pages('ZombieYetiDigger', 'Walk')) > 0 and
      len(pages('ZombieYetiDigger', 'Eat')) > 0)
for i, (clip, frames) in enumerate((('Dig', 18), ('Drill', 18), ('Land', 15), ('Dizzy', 21))):
    n = len(pages('ZombieDigger', clip))
    check('D3.%d ZombieDigger_%s 分页 >= %d' % (i, clip, math.ceil(frames / 4)),
          n >= math.ceil(frames / 4))
for i, folder in enumerate(('ZombieDigger', 'ZombieDiggerGatlingPea', 'ZombieDiggerPotatoMine')):
    ok = True
    for clip, frames in (('Dig', 18), ('Drill', 18), ('Land', 15), ('Dizzy', 21)):
        if len(pages(folder, clip)) < math.ceil(frames / 4):
            ok = False
    check('D4.%d %s 四段齐全' % (i, folder), ok)
try:
    from PIL import Image
    im = Image.open(pages('ZombieDigger', 'Land')[0]).convert('RGBA')
    check('D5 Land 首帧不是全透明（不是空贴图）', im.getbbox() is not None)
except Exception as ex:
    check('D5 Land 首帧不是全透明（不是空贴图） [%s]' % ex, False)

# ---- E. 行为位数据 ----
def behave(name):
    m = re.search(r'\{\s*"%s",[^}]*?,\s*(\d+)\s*\}' % re.escape(name), tdz)
    return int(m.group(1)) if m else -1

check('E1 ZombieDigger behave 带 TD_ZBF_DIGGER(4)', behave('ZombieDigger') & 4 == 4)
check('E2 ZombieYetiDigger behave 带 TD_ZBF_DIGGER(4)', behave('ZombieYetiDigger') & 4 == 4)
check('E3 土豆雷矿工 behave 也带 4', behave('ZombieDiggerPotatoMine') & 4 == 4)

# ---- F. 状态机与索敌（回归：本轮没动，别被改坏）----
check('F1 地下隐身覆盖 dig==1 与出土 Drill 段',
      'z->dig == 1 || (z->dig == 2 && z->dig_t < 0.75f)' in common)
check('F2 磁力吸镐仍是地下矿工的唯一交互',
      'best->dig = 2;' in plants and 'best->dig_reversed = 0;' in plants)
check('F3 钻到最左端出土并置 dig_reversed = !hypno',
      'z->dig_reversed = !z->hypno;' in zombies and
      'W2SX(MOWER_WORLD_X) + 30.0f' in zombies)
check('F4 出土三段共 3.75s 内不移动不啃食',
      'z->dig == 2 && z->dig_t < 3.75f' in zombies)
check('F5 既有矿工状态机探针仍在',
      os.path.isfile(os.path.join(ROOT, 'tools/host_probe/digger_state_probe.c')))

# ---- G. 原作对照 ----
check('G1 原作雪人矿工有 DigEntered/DrillEntered/LandEntered',
      all(k in yeti_cs for k in ('DigEntered', 'DrillEntered', 'LandEntered')))
check('G2 原作钻地播 Dig / Drill / Land + Vertigo',
      all('SetAnimation("%s"' % k in yeti_cs for k in ('Dig', 'Drill', 'Land')) and
      'AddAnimation("Vertigo"' in yeti_cs)
check('G3 原作 Dig 时 collisionFlags=16(UNDER_GROUND)',
      'instance.collisionFlags = 16' in yeti_cs)
check('G4 原作镐子是 ArmorPick 图层，出土时卸掉',
      'ArmorDelete("Pick")' in yeti_cs)

# ---- H. 模拟 clip 选择：4 类矿工 × 4 个显示态都必须落到真实存在的分页 ----
# 复刻 zombie_sprite.c 的 folder -> base 映射（含行为位回退），
# 逐状态算出 png_sprite_page_aligned 会拼出的 stem，再核对磁盘。
FOLDER_BASE = {'ZombieDigger': 0, 'ZombieDiggerGatlingPea': 4,
               'ZombieDiggerPotatoMine': 8, 'ZombieYetiDigger': 12}
missing = []
for folder in ('ZombieDigger', 'ZombieDiggerGatlingPea',
               'ZombieDiggerPotatoMine', 'ZombieYetiDigger'):
    base = FOLDER_BASE[folder]
    for st in range(17, 21):            # ZS_DIGGER_DIG .. ZS_DIGGER_DIZZY
        rel = clips[base + st - 17][0]
        stem = os.path.basename(rel)[:-4]
        sub = rel.split('/')[1]
        if not glob.glob(os.path.join(DATA, sub, stem + '__part000.png')):
            missing.append('%s/st%d -> %s' % (folder, st, rel))
check('H1 16 组「矿工 × 出土/钻地态」全部命中非空分页', not missing, str(missing[:3]))
check('H2 雪人矿工四态全部复用矿工镐子动画',
      all(clips[12 + st - 17][0] == clips[st - 17][0] for st in range(17, 21)))
check('H3 任意 DIGGER 状态都不会返回 0（兜底 Walk 在 return 之前）',
      'zs_pick(type, ZS_WALK, var)' in body and
      body.find('zs_pick(type, ZS_WALK, var)') < body.find('if (!c) return 0;'))

print()
if fails:
    print('FAILED %d: %s' % (len(fails), ', '.join(fails)))
    sys.exit(1)
print('ALL PASS')
