#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v72 验证：植物原生尺寸（不再把所有植物拉成 S(70)）

背景（用户 2026-11-05 反馈）：
  「植物的大小有问题，汉堡射手比杂交版原版小多了，同样的一些射手大了，
    一些小了。这个植物的大小是怎么渲染出来的？」

根因：
  battle_render.c 的 draw_plants() 里写死 `float ph = S(70.0f);`，然后
  plant_sprite_draw() 按 `height / tex_height` 缩放整张页面 —— 等于**把每株
  植物强行拉成同一高度**。而杂交版原作是 1 美术像素 = 1 世界单位地绘制的
  （向日葵约 75、高坚果 120~144、汉堡射手约 134、豌豆大炮约 132），
  这个相对大小被抹平后，大株显小、小株显大。

本版判据：
  A. 新增表 native/src/animation/plant_world_size_catalog.h（119 株），
     由 tools/gen_plant_world_size.py 从**真实烘焙页像素** + work/gen-fire|
     gen-idle 的源画布算出：canvas_h / world_h / pad / dx。
  B. draw_plants() 改走 plant_visual_size()：按 canvas_h 缩放、pad 贴底、
     dx 水平修正；图集回退用 world_h；血条跟着 world_h 抬。
  C. 数值自检：汉堡射手必须明显大于忧郁菇（原版比例），咖啡伞必须带
     真实底部留白（说明 pad 是从像素测出来的，不是照抄画布）。
"""
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pvztool.paths import native_source

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def P(x):
    return str(native_source(x))


def read(path):
    with open(path, encoding='utf-8', errors='replace') as f:
        return f.read()


CATALOG_PATH = P('animation/plant_world_size_catalog.h')
RENDER = read(P('battle/battle_render.c'))
SPRITE = read(P('animation/plant_sprite.c'))
SPRITE_H = read(P('animation/plant_sprite.h'))
TOOL = os.path.join(ROOT, 'tools/gen_plant_world_size.py')
REPORT = os.path.join(ROOT, 'work/plant_world_size_report.json')

fails = []


def check(name, cond, detail=''):
    if cond:
        print('  [OK] %s' % name)
    else:
        print('  [FAIL] %s  %s' % (name, detail))
        fails.append(name)


def func_body(text, sig_regex):
    m = re.search(sig_regex, text)
    if not m:
        return ''
    i = text.find('{', m.end() - 1)
    if i < 0:
        return ''
    depth = 0
    for j in range(i, len(text)):
        if text[j] == '{':
            depth += 1
        elif text[j] == '}':
            depth -= 1
            if depth == 0:
                return text[i:j + 1]
    return ''


# ---- 解析表 ----
ROWS = []
if os.path.isfile(CATALOG_PATH):
    txt = read(CATALOG_PATH)
    for m in re.finditer(r'\{\s*"([^"]+)",\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f,\s*(-?[\d.]+)f\s*\}', txt):
        ROWS.append((m.group(1), float(m.group(2)), float(m.group(3)),
                     float(m.group(4)), float(m.group(5))))
BY = {r[0]: r for r in ROWS}

print('A. 原生尺寸表')
# v76 维护：v75 之后又新增了 PlantSnowwood 等植物，表会继续长；
# 断言只要求「不少于本次落地时的 119 株」，不再钉死等号。
check('A1 表存在且不少于 119 株', os.path.isfile(CATALOG_PATH) and len(ROWS) >= 119,
      'file=%s rows=%d' % (os.path.isfile(CATALOG_PATH), len(ROWS)))
check('A2 名字唯一且以 Plant 开头',
      len(BY) == len(ROWS) and all(r[0].startswith('Plant') for r in ROWS),
      '%d/%d' % (len(BY), len(ROWS)))
bad_range = [r for r in ROWS if not (20.0 <= r[1] <= 260.0) or r[2] < r[1] - 2.0]
check('A3 world_h/canvas_h 区间与包含关系', not bad_range,
      str(bad_range[:3]))
bad_anchor = [r for r in ROWS if not (-0.5 <= r[3] <= 140.0) or abs(r[4]) > 40.0]
check('A4 pad / dx 在合理范围', not bad_anchor, str(bad_anchor[:3]))

hb = BY.get('PlantHamburger')
gl = BY.get('PlantGloomShroom')
check('A5 汉堡射手明显大于忧郁菇（原版比例 >=1.4x）',
      hb is not None and gl is not None and hb[1] >= gl[1] * 1.4,
      'burger=%s gloom=%s' % (hb and hb[1], gl and gl[1]))
check('A6 汉堡射手绘制高度已远超旧的 S(70) 口径（>=120 世界单位）',
      hb is not None and hb[1] >= 120.0, str(hb and hb[1]))

coffee = BY.get('PlantCoffeeleaf')
check('A7 咖啡伞底部留白由像素实测（pad > 40）',
      coffee is not None and coffee[3] > 40.0, str(coffee and coffee[3]))
pea_cannon = BY.get('PlantPeaCannon')
check('A8 豌豆大炮画布被 128 压缩后能还原（canvas_h > 300）',
      pea_cannon is not None and pea_cannon[2] > 300.0, str(pea_cannon and pea_cannon[2]))

print()
print('B. draw_plants 接线')
body = func_body(RENDER, r'static void draw_plants\s*\(const Game \*world\)')
check('B1 取到 draw_plants 函数体', len(body) > 400, 'len=%d' % len(body))
check('B2 调用 plant_visual_size(pd->saveName)',
      'plant_visual_size(pd->saveName)' in body)
check('B3 不再写死 float ph = S(70.0f)（旧的一刀切高度已移除）',
      'S(70.0f);' not in body, 'still present')
check('B4 绘制锚点叠加 vs->pad', 'vs ? vs->pad' in body)
check('B5 水平锚点叠加 vs->dx', 'vs ? vs->dx' in body)
check('B6 精灵路径用 canvas_h 缩放', 'vs ? vs->canvas_h' in body)
check('B7 图集回退用可视高度 S(vh)', 'S(vh)' in body)
check('B8 土豆雷未上膛仍缩到 0.72 倍', '0.72f' in body)

print()
print('C. 血条与数据源')
check('C1 血条按 world_h 抬升（不再固定 102）',
      'bvs->world_h' in RENDER and 'up < 102.0f' in RENDER)
check('C2 plant_sprite.c 引入尺寸表', 'plant_world_size_catalog.h' in SPRITE)
check('C3 查表遍历 PLANT_WORLD_SIZE_COUNT 并返回静态缓冲',
      'PLANT_WORLD_SIZE_COUNT' in SPRITE and 'static PlantVisualSize' in SPRITE)
check('C4 头文件声明 PlantVisualSize 与访问器',
      'PlantVisualSize' in SPRITE_H and 'plant_visual_size' in SPRITE_H)

print()
print('D. 生成链与报告')
check('D1 生成器存在且读烘焙页/源画布', os.path.isfile(TOOL)
      and 'plants_anim' in read(TOOL) and 'gen-fire' in read(TOOL))
rep = json.load(open(REPORT, encoding='utf-8')) if os.path.isfile(REPORT) else {}
check('D2 报告覆盖不少于 119 株', len(rep) >= 119, 'entries=%d' % len(rep))
mismatch = []
for name, world_h, canvas_h, pad, dx in ROWS:
    r = rep.get(name)
    if not r or 'canvas_h' not in r:
        # 报告是 v72 当时的快照，之后新增的植物不在里面属正常；
        # 它们的数值区间由 A3 的 world_h/canvas_h 断言兜住。
        continue
    if abs(r['canvas_h'] - canvas_h) > 0.05 or abs(r['world_h'] - world_h) > 0.05:
        mismatch.append(name)
check('D3 表与报告数值一致', not mismatch, str(mismatch[:3]))
check('D4 宿主探针源存在',
      os.path.isfile(os.path.join(ROOT, 'tools/host_probe/probe_plant_size.c')))

print()
if fails:
    print('FAILED %d: %s' % (len(fails), ', '.join(fails)))
    sys.exit(1)
print('ALL PASS')
