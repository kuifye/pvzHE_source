#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v394：墓碑爆破者（PlantGravebomber）接入墓碑吞噬者通道的回归校验。"""
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
OV  = (ROOT/'native/src/gameplay/plant_behavior_overrides.h').read_text(encoding='utf-8', errors='replace')
GV  = (ROOT/'native/src/battle/battle_plant_grave.c').read_text(encoding='utf-8', errors='replace')
ACT = (ROOT/'native/src/battle/battle_actions.c').read_text(encoding='utf-8', errors='replace')

bad = 0
def chk(cond, msg):
    global bad
    print(('PASS ' if cond else 'FAIL ') + msg)
    if not cond: bad += 1

chk('{ "PlantGravebomber"' in OV and 'PBOV_GRAVE' in OV.split('{ "PlantGravebomber"')[1].split('}')[0],
    'A1 overrides 表登记 PlantGravebomber + PBOV_GRAVE')
chk('{ "PlantGravebomber",    -1, -1, -1, 0, 0, 0,    0, PBOV_GRAVE,' in OV,
    'A2 method=-1（不触发 oneshot 引信/爆炸覆盖）')
chk('PlantGravebomber' in GV.split('if (pb_is_gravebuster(p->type))')[1],
    'B1 battle_plant_grave.c 吃碑分支含爆破者 GravebusterOver 实现')
chk('ex.method = PB_EXP_RANGE' in GV and 'ex.hurt   = 1800.0f' in GV,
    'B2 爆炸参数：PB_EXP_RANGE / 1800（樱桃档近似）')
chk('battle_plants_explode(world, effects, &ex, r, c, 0)' in GV,
    'B3 伤害走 battle_plants_explode 公共通道')
chk('for (int dr = -1; dr <= 1; ++dr)' in GV and 'battle_world_clear_grave(world, r + dr, c + dc)' in GV,
    'B4 吃完清 3x3 邻域墓碑（原作 GravebusterOver）')
chk('battle_plants_explode_visual(world, &ex, r, c, "PlantCherryBomb")' in GV,
    'B5 爆炸云借樱桃素材（原作同用 CherryBombExplosion）')
chk('!pb_is_gravebuster(sd->plant_type)) return plant_deny(ctx,"不能种在墓碑上")' in ACT
    and '!battle_world_grave_at(ctx->world, r, c)) return plant_deny(ctx,"墓碑吞噬者必须种在墓碑上")' in ACT,
    'C1 两道种植门保持原样（放行/碑上限定对爆破者自动生效）')
chk('if (cell->blocked && !pb_is_gravebuster(type)) return 0;' in
    (ROOT/'native/src/gameplay/plant_behavior.c').read_text(encoding='utf-8', errors='replace'),
    'C2 pb_can_place blocked 豁免保持原样')

print('BAD=%d' % bad)
sys.exit(1 if bad else 0)
