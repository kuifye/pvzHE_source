#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v350 静态自检：治愈路灯花（PlantMedicPlantern）3x3 友方植物 1%/秒。

逆向依据 PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefenseMedicPlantern.cs：
_Ready 里 SetGridRadius(Vector2I.One)，CharacterTimerComponent "Spawn" 每 1.0s
Timeout 时遍历 GetCampFriendly(camp)，只治 IsInGridArea(self.gridPos, One)
（TowerDefenseCharacter.cs:4834，比较 gridPos 差值，|dr|<=1 且 |dc|<=1）、
非保龄球底座、非 BOSS、未满血的单位，每次回 1% hitpointsSave。
"""
import io
import re
import sys

ROOT = 'native/src/'
FILES = {
    'plants': ROOT + 'battle/battle_plants.c',
    'table': ROOT + 'orig/td_plant.h',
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


def block(text, head):
    """取从 head 开始的函数体（到行首 '}' 结束），返回原文切片。"""
    i = text.find(head)
    if i < 0:
        return ''
    j = text.find('\n}', i)
    return text[i:j] if j > i else text[i:]


p = S['plants']
pc = clean(p)

# ---- 1. 数据表条目仍在（75 阳光、1000 血、非花盆槽）----
row = [l for l in S['table'].splitlines() if '"PlantMedicPlantern"' in l]
chk(len(row) == 1, 'td_plant.h 有唯一 PlantMedicPlantern 条目')
if row:
    cells = [c.strip() for c in row[0].strip().strip('{}').split(',')]
    chk(cells[1] == '"治愈路灯花"', '中文名 = 治愈路灯花')
    chk(cells[2].isdigit() and int(cells[2]) == 75, '价格 75 未被动到')
    chk(cells[4].rstrip('f').split('.')[0] == '1000', '血量 1000 未被动到')

# ---- 2. 常量与回血原语 ----
chk('#define MEDIC_PLANTERN_PERIOD   1.0f' in p, '周期 1.0s 与原作 TimerComponent 一致')
chk('#define MEDIC_PLANTERN_HEAL_PCT 0.01f' in p, '每次 1% 最大生命')
chk('#define MEDIC_PLANTERN_RADIUS   1' in p, '范围半径 1（SetGridRadius(Vector2I.One)）')

hbody = block(pc, 'static void medic_plantern_heal_plant(')
chk(bool(hbody), 'medic_plantern_heal_plant 已定义')
chk('!q->used' in hbody, '跳过空槽')
chk('q->hp <= 0.0f' in hbody, '跳过已死')
chk('q->max_hp <= 0.0f' in hbody, '跳过无上限异常值')
chk('if (q->hp >= q->max_hp) return;' in hbody, '满血不再加')
chk('q->hp += q->max_hp * MEDIC_PLANTERN_HEAL_PCT;' in hbody, '按最大生命 1% 回血')
chk('if (q->hp > q->max_hp) q->hp = q->max_hp;' in hbody, '回血后夹回上限')

# ---- 3. 组件本体 ----
cbody = block(pc, 'static void comp_medicplantern_update(')
raw = block(p, 'static void comp_medicplantern_update(')
chk(bool(cbody), 'comp_medicplantern_update 已定义')
chk('pb_type_of_name("PlantMedicPlantern")' in raw, '按 saveName 解析类型，不写下标')
chk('p->type != plantern_type' in cbody, '非治愈路灯花早退')
chk('p->medic_t += dt;' in cbody, '计时按 dt 累加')
chk('if (p->medic_t < MEDIC_PLANTERN_PERIOD) return;' in cbody, '未满 1.0s 不结算')
chk('p->medic_t -= MEDIC_PLANTERN_PERIOD;' in cbody, '结算后减去一个周期（保留余量）')
chk('p->act_timer' not in cbody and 'p->fire_timer' not in cbody,
    '不借用 act_timer / fire_timer')
chk('zombie' not in cbody.lower(), '只治植物，不治僵尸（按需求收窄）')
chk('for (int dr = -MEDIC_PLANTERN_RADIUS; dr <= MEDIC_PLANTERN_RADIUS; ++dr)' in cbody,
    '行方向 ±1')
chk('for (int dc = -MEDIC_PLANTERN_RADIUS; dc <= MEDIC_PLANTERN_RADIUS; ++dc)' in cbody,
    '列方向 ±1')
chk('if (rr < 0 || rr >= w->rows) continue;' in cbody, '行越界跳过（不写死 5 行）')
chk('if (cc < 0 || cc >= w->cols) continue;' in cbody, '列越界跳过（兼容 Big/SuperBig）')
chk('for (int slot = 0; slot < TD_SLOT_COUNT; ++slot)' in cbody, '遍历该格全部槽位')
chk('&w->plants[rr][cc][slot]' in cbody, '取 plants[rr][cc][slot]')
chk('pb_plant_col_span' not in cbody, '按原作 IsInGridArea 口径只看锚点格，不补 extendGrid')

# ---- 4. 挂进附加组件链 ----
abody = block(pc, 'static void plant_components_update_additive(')
chk('comp_medicplantern_update(ctx, p, r, c, d, dt);' in abody, '治愈路灯花挂在附加组件链上')
chk(abody.find('comp_medicplantern_update') > abody.find('comp_medicpot_update'),
    '排在 v349 治愈花盆之后，追加在链末尾')
chk(abody.find('comp_medicplantern_update') > abody.find('comp_sea_magic_update'),
    '不改前面各条组件的顺序契约')

# ---- 5. 与 v349 互不影响 ----
chk('comp_medicpot_update(ctx, p, r, c, d, dt);' in abody, 'v349 治愈花盆仍在链上')
chk('MEDIC_POT_PERIOD' in p and 'MEDIC_PLANTERN_PERIOD' in p, '两株各自独立周期常量')

# ---- 6. 结构完整 ----
chk(bal(S['plants']), 'battle_plants.c 花括号配平')

print('-' * 56)
print('v350 medic plantern: %d checks, %d failed' % (total, len(failed)))
if failed:
    for f in failed:
        print('  FAILED:', f)
    sys.exit(1)
print('ALL PASS')
