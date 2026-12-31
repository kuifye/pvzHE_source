#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""把 loops.json 按「索引可替换性」分类，产出 markdown 清单。只读分析，不改源码。"""
import json, re, pathlib
from collections import Counter

d = json.loads(pathlib.Path(__file__).with_name('loops.json').read_text(encoding='utf-8'))

# 函数名里能一眼判定语义的特例（优先级高于 body 启发式）
FORCE = {
    'battle_zombie_draw_order': ('E', '每帧绘制排序本身就要全池 + 建链表，索引无意义'),
    'zombie_groan_update':      ('E', '每池槽音频计时，按槽位索引天然 O(n)，别动'),
    'draw_garlic_effects':      ('E', '遍历所有大蒜特效，全池是语义要求'),
    'battle_plants_update':     ('C', '全场 alive_count 统计，索引不减少遍历'),
    'cold_effect_all_ex':       ('C', '全场冰冻/阳光，语义就是全场'),
    'rune_apply':               ('D', '符文事件一次性全场，低频'),
    'rune_guardian':            ('D', '符文守护一次性给甲，低频'),
    'battle_zombies_spawn':     ('D', '找空槽 + 蹦极占位检查，生成时一次性'),
    'zombie_selfdestruct_explode': ('D', '自爆事件一次性'),
    'zombie_gene_payload':      ('D', '基因突变事件一次性'),
    'zombie_cherry_explode':    ('D', '樱桃炸弹事件一次性'),
    'magic_restore_consume':    ('D', '30 秒复原事件，低频'),
    'zombie_hypno_ice_death':   ('D', '死亡事件一次性'),
    'fire_pea_after_hit':       ('D', '命中后溅射，事件触发'),
    'melon_after_hit':          ('D', '命中后溅射，事件触发'),
}

def classify(x):
    f, b = x['func'], x['body']
    for key, (cat, why) in FORCE.items():
        if key in f:
            return cat, why
    # 行过滤 -> 行段索引直接受益
    if re.search(r'z->row\s*[!=]=|q->row\s*[!=]=|t->row\s*[!=]=|o->row\s*[!=]=|row\s*[!=]=\s*r|abs\(.*row.*-.*r\)|z->row\s*[<>]', b):
        return 'A', '有明确行过滤，按行桶可砍掉 5/6 遍历'
    if re.search(r'z\.row\s*[!=]=|row\s*[!=]=\s*r', b):
        return 'A', '有明确行过滤，按行桶可砍掉 5/6 遍历'
    # 只有 x / 距离过滤 -> 行段 + x 有序段
    if re.search(r'\.x|fabsf|dx|dz|grid_col|cell_bottom', b):
        return 'B', '仅 x/距离过滤，需行段 + x 有序段（或格桶）'
    return 'C', '无明显行列过滤，索引无收益'

rows = []
for x in d:
    cat, why = classify(x)
    rows.append((cat, x, why))

order = {'A': 0, 'B': 1, 'C': 2, 'D': 3, 'E': 4}
rows.sort(key=lambda r: (order[r[0]], r[1]['file'], r[1]['line']))

NAME = {
    'A': 'A 可索引·行过滤（优先）',
    'B': 'B 可索引·x/距离过滤',
    'C': 'C 全场扫描（不动）',
    'D': 'D 事件触发·低频（不动）',
    'E': 'E 绘制/排序/音频（不动）',
}

print('| 类 | 文件:行 | 所属函数 | 判据 |')
print('|---|---|---|---|')
for cat, x, why in rows:
    print('| %s | `%s:%d` | `%s` | %s |' % (
        cat, x['file'].split('/')[-1], x['line'], x['func'][:64].replace('|', '\\|'), why))
print()
print('COUNTS', dict(Counter(r[0] for r in rows)))
print('A+B by file', dict(Counter(r[1]['file'] for r in rows if r[0] in 'AB')))
