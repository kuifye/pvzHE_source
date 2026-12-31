# -*- coding: utf-8 -*-
# v398: 屋顶/花盆地形上裸地墓碑格种不上墓碑吞噬者 —— pb_can_place 地形门豁免
import io, sys

ok = 0
fail = 0

def check(name, cond):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print('FAIL:', name)

# ---------- A. pb_can_place 修复 ----------
src = io.open('native/src/gameplay/plant_behavior.c', 'r', encoding='utf-8', newline='').read()

A1 = "\tif (cell->blocked && pb_is_gravebuster(type)) return 1;\n"
check('A1 v398 新豁免行存在且唯一', src.count(A1) == 1)

anchor = "\tif (cell->occupied & (1u << slot)) return 0;\n"
v83 = "if (cell->blocked && !pb_is_gravebuster(type)) return 0;"
check('A2 顺序: v83豁免 < slot总闸门 < v398豁免',
      src.index(v83) < src.index(anchor) < src.index(A1))

check('A3 v83 旧豁免保持（非墓碑植物仍被 blocked 拒）', src.count(v83) == 1)
check('A4 行尾仍纯 LF', '\r' not in src)

# v394 的登记与吃碑分支不被回退
ov = io.open('native/src/gameplay/plant_behavior_overrides.h', 'r', encoding='utf-8', newline='').read()
check('B1 v394 overrides 登记 PBOV_GRAVE 保持',
      '{ "PlantGravebomber",    -1, -1, -1, 0, 0, 0,    0, PBOV_GRAVE,' in ov)

gr = io.open('native/src/battle/battle_plant_grave.c', 'r', encoding='utf-8', newline='').read()
check('B2 v394 Gravebomber 爆炸分支保持',
      '"PlantGravebomber"' in gr and 'battle_plants_explode_visual' in gr)

# v194 门（必须碑上）仍在 battle_actions
ba = io.open('native/src/battle/battle_actions.c', 'r', encoding='utf-8', newline='').read()
check('C1 battle_actions 墓碑门保持', 'pb_is_gravebuster' in ba and 'grave' in ba.lower())

print('check_v398: %d ok, %d fail' % (ok, fail))
sys.exit(1 if fail else 0)
