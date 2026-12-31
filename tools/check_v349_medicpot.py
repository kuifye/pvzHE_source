#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v349 静态自检：治愈花盆（PlantMedicPot）同格友方植物 1%/秒 + 贴图下移 10。

逆向依据 PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefensePlantMedicPot.cs：
CharacterTimerComponent "Spawn" 每 1.0s 结算一次，遍历 cell.GetCharacterList()
给同格同阵营、非 BOSS、未满血的单位回 1% hitpointsSave，再补 extendGrid 覆盖。
"""
import io
import re
import sys

ROOT = 'native/src/'
FILES = {
    'ih': ROOT + 'battle/battle_internal.h',
    'plants': ROOT + 'battle/battle_plants.c',
    'render': ROOT + 'battle/battle_render.c',
    'shadow': ROOT + 'battle/battle_shadow.h',
}
S = {k: io.open(v, encoding='utf-8').read() for k, v in FILES.items()}

failed = []
total = 0


def chk(ok, name):
    global total
    total += 1
    if not ok:
        failed.append(name)
    print(('PASS ' if ok else 'FAIL ') + name)


def clean(s):
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    s = re.sub(r'//[^\n]*', '', s)
    return re.sub(r'"(\\.|[^"\\])*"', '""', s)


def bal(s):
    s = clean(s)
    d = 0
    for c in s:
        d += (c == '{') - (c == '}')
        if d < 0:
            return False
    return d == 0


# ---- 1. 专用计时字段，不抢 act_timer / fire_timer ----
ih = S['ih']
chk('float medic_t;' in ih, 'Plant 新增 medic_t 字段')
i = ih.find('float medic_t;')
chk(0 < i < ih.find('} Plant;'), 'medic_t 位于 Plant 末尾、} Plant; 之前')
seg = ih[max(0, i - 700):i]
chk('v349' in seg and 'PlantMedicPot' in seg, '字段注释写明 v349 / PlantMedicPot')
chk('CkptHeader.game_size' in seg or 'game_size' in seg, '注释交代断点档口径')

# ---- 2. 组件本体 ----
p = S['plants']
pc = clean(p)
chk('#define MEDIC_POT_PERIOD   1.0f' in p, '周期 1.0s 与原作 TimerComponent 一致')
chk('#define MEDIC_POT_HEAL_PCT 0.01f' in p, '每次 1% 最大生命')
chk('static void comp_medicpot_update(' in pc, 'comp_medicpot_update 已定义')
start = pc.find('static void comp_medicpot_update(')
end = pc.find('\n}', start)
body = pc[start:end]
chk(start > 0 and end > start, '组件函数体可定位')
raw_start = p.find('static void comp_medicpot_update(')
raw_body = p[raw_start:p.find('\n}', raw_start)]
chk('pb_type_of_name("PlantMedicPot")' in raw_body, '按 saveName 解析类型，不写下标')
chk('p->type != medic_type' in body, '非治愈花盆早退')
chk('p->medic_t += dt;' in body, '计时按 dt 累加')
chk('if (p->medic_t < MEDIC_POT_PERIOD) return;' in body, '未满 1.0s 不结算')
chk('p->medic_t -= MEDIC_POT_PERIOD;' in body, '结算后减去一个周期（保留余量）')
chk('p->act_timer' not in body and 'p->fire_timer' not in body, '不借用 act_timer / fire_timer')
chk('zombies' not in body and 'zombie' not in body, '只治植物，不治僵尸（按需求收窄）')
chk('for (int slot = 0; slot < TD_SLOT_COUNT; ++slot)' in body, '遍历同格全部槽位')
chk('&w->plants[r][c][slot]' in body, '同格取 plants[r][c][slot]')
chk('pb_plant_col_span(q->type) < 2' in body, 'extendGrid 第二遍只认两格植物')
chk('&w->plants[r][c - 1][slot]' in body, 'extendGrid [[1,0]] -> 左邻一格')

# ---- 3. 回血本体 ----
hstart = pc.find('static void medic_pot_heal_plant(')
hend = pc.find('\n}', hstart)
hbody = pc[hstart:hend] if hstart >= 0 else ''
chk(hstart > 0, 'medic_pot_heal_plant 已定义')
chk('!q->used' in hbody, '跳过空槽')
chk('q->hp <= 0.0f' in hbody, '跳过已死')
chk('q->max_hp <= 0.0f' in hbody, '跳过无上限异常值')
chk('if (q->hp >= q->max_hp) return;' in hbody, '满血不再加')
chk('q->hp += q->max_hp * MEDIC_POT_HEAL_PCT;' in hbody, '按最大生命 1% 回血')
chk('if (q->hp > q->max_hp) q->hp = q->max_hp;' in hbody, '回血后夹回上限')

# ---- 4. 挂进附加组件链（在 plant_components_update_additive 体内）----
astart = pc.find('static void plant_components_update_additive(')
aend = pc.find('\n}', astart)
abody = pc[astart:aend] if astart >= 0 else ''
chk(astart > 0, '附加组件分发函数存在')
chk('comp_medicpot_update(ctx, p, r, c, d, dt);' in abody, '治愈花盆挂在附加组件链上')
chk(abody.find('comp_medicpot_update') > abody.find('comp_sea_magic_update'),
    '追加在既有链末尾，不改前面顺序契约')

# ---- 5. 贴图下移 10 屏幕像素（本体 + 影子同值）----
r = S['render']
sh = S['shadow']
chk('{ "PlantMedicPot", 10.0f }' in r, '本体 plant_visual_extra_dy 下移 10')
chk(r.find('{ "PlantMedicPot", 10.0f }') > r.find('static float plant_visual_extra_dy('),
    '位移落在 plant_visual_extra_dy 的 TABLE 内')
chk('{ "PlantMedicPot", 10.0f }' in sh, '影子 plant_shadow_extra_dy 同步 10')

# ---- 6. 结构完整 ----
chk(bal(S['plants']), 'battle_plants.c 花括号配平')
chk(bal(S['ih']), 'battle_internal.h 花括号配平')

print('-' * 56)
print('v349 medic pot: %d checks, %d failed' % (total, len(failed)))
if failed:
    for f in failed:
        print('  FAILED:', f)
    sys.exit(1)
print('ALL PASS')
