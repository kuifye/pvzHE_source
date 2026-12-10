#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_armor_art_table.py — 生成「护甲在整帧画布里的高度占比」表。

为什么需要
----------
护甲条（`__armor_<kind>[_stageN].png`）是**整帧画布**，只保留护甲像素，
上下有大量透明空白。打爆掉落时要让「护甲本体」落到地面，而不是让整张
画布的底边贴地 —— 否则路障会悬在半空、梯子会埋进土里。
画布里护甲像素的底边比例随种类差得很远（实测路障 0.37、铁桶 0.47、
安全帽 0.76、梯子 0.87），一个常数糊不过去，所以按 kind 烘一张表。

比例是 scale 无关的（bbox 底边 / 页高），换机器重烘素材不用重算。

产物：native/src/animation/zombie_armor_art.h（入库，勿手改）
用法：
  python3 tools/gen_armor_art_table.py            # 只打印
  python3 tools/gen_armor_art_table.py --write    # 写表头
"""
import argparse
import os
import re
import statistics
import sys
from collections import defaultdict

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, 'native/assets/game/zombies')
OUT_H = os.path.join(ROOT, 'native/src/animation/zombie_armor_art.h')

RE_ARMOR = re.compile(r'__armor_([a-z0-9_]+?)(?:_stage\d)?\.png$', re.I)
# 与 zs_armor_has_stages() 同一批；表里没有的 kind 由 C 侧兜底
FALLBACK = 0.45


def collect():
    # 只统计 Walk 条：运行时 zombie_armor_sprite_info() 固定取 ZS_WALK 那条，
    # 用 Eat/Dig 的姿势测会把「护甲在画布里的高度」算歪（安全帽 Dig 是 0.15，
    # Walk 是 0.5）。某 kind 没有 Walk 条时才退回全部 clip。
    per_kind = defaultdict(list)
    per_kind_any = defaultdict(list)
    for folder in sorted(os.listdir(ASSETS)):
        d = os.path.join(ASSETS, folder)
        if not os.path.isdir(d):
            continue
        for fn in os.listdir(d):
            m = RE_ARMOR.search(fn)
            if not m:
                continue
            p = os.path.join(d, fn)
            try:
                im = Image.open(p).convert('RGBA')
            except Exception:
                continue
            w, h = im.size
            bb = im.getbbox()
            if not bb or h <= 0:
                continue
            # 三边都要：底边贴地、中心当旋转支点。
            # bbox = (x0, y0, x1, y1)；比例都按页宽/页高归一，与缩放无关。
            item = (bb[3] / h, (bb[0] + bb[2]) * 0.5 / w, (bb[1] + bb[3]) * 0.5 / h, folder, fn)
            key = m.group(1).lower()
            per_kind_any[key].append(item)
            if '_walk' in fn.lower():
                per_kind[key].append(item)
    for k, v in per_kind_any.items():
        per_kind.setdefault(k, v)
    return per_kind


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--write', action='store_true')
    args = ap.parse_args()

    per_kind = collect()
    if not per_kind:
        sys.exit(f'没找到护甲条：{ASSETS}（先跑 bake_armor_split.py）')

    rows = []
    for kind, samples in sorted(per_kind.items()):
        vals = [s[0] for s in samples]
        cxs = [s[1] for s in samples]
        cys = [s[2] for s in samples]
        med = statistics.median(vals)
        med_cx = statistics.median(cxs)
        med_cy = statistics.median(cys)
        spread = max(vals) - min(vals)
        rows.append((kind, med_cx, med_cy, med))
        flag = '  <-- 波动大' if spread > 0.12 else ''
        print('%-16s n=%2d cx=%.3f cy=%.3f bottom=%.3f  (%.3f~%.3f)%s'
              % (kind, len(vals), med_cx, med_cy, med, min(vals), max(vals), flag))

    body = '\n'.join('    { "%s", %.3ff, %.3ff, %.3ff },' % (k, cx, cy, b)
                     for k, cx, cy, b in rows)
    header = f'''/* zombie_armor_art.h —— 由 tools/gen_armor_art_table.py 生成，勿手改。
 *
 * 护甲像素在整帧画布里的三个比例（都除以页宽/页高，与缩放无关）：
 *   cx, cy : bbox 中心 —— 掉落自转时当**旋转支点**（绕护甲本体转，
 *            不是绕画布中心转，否则会绕着一个看不见的轴甩大圈）
 *   bottom : bbox 底边 —— 落地时用它把护甲本体放在地面
 *            （页面左上角 y = 地面 − 页高 × bottom）
 * 比例与缩放无关，素材重烘不用重算；但**换过护甲条后要重跑生成器**。
 *
 * 覆盖 {len(rows)} 种 kind；表里没有的（新加的护甲）回落 {FALLBACK:.2f}。
 */
#ifndef ZOMBIE_ARMOR_ART_H
#define ZOMBIE_ARMOR_ART_H

typedef struct {{ const char *kind; float cx, cy, bottom; }} ZArmorArt;

static const ZArmorArt ZOMBIE_ARMOR_ART[] = {{
{body}
}};

static const int ZOMBIE_ARMOR_ART_COUNT =
    (int)(sizeof(ZOMBIE_ARMOR_ART) / sizeof(ZOMBIE_ARMOR_ART[0]));

/* kind -> 底边比例；未知 kind 返回兜底值。
 * 名字带 _by_kind：zombie_sprite.c 里另有一个按 type 查的对外接口。 */
static const ZArmorArt *zombie_armor_art_find(const char *kind) {{
    if (!kind || !kind[0]) return 0;
    for (int i = 0; i < ZOMBIE_ARMOR_ART_COUNT; ++i) {{
        const char *a = ZOMBIE_ARMOR_ART[i].kind;
        const char *b = kind;
        while (*a && *b && *a == *b) {{ ++a; ++b; }}
        if (!*a && !*b) return &ZOMBIE_ARMOR_ART[i];
    }}
    return 0;
}}

static float zombie_armor_bottom_frac_by_kind(const char *kind) {{
    const ZArmorArt *e = zombie_armor_art_find(kind);
    return e ? e->bottom : {FALLBACK:.2f}f;
}}

/* kind -> 护甲 bbox 中心（画布归一化坐标）。未知 kind 回落到画布中心，
 * 也就是「不自转」时与旧行为完全一致。 */
static void zombie_armor_pivot_frac_by_kind(const char *kind, float *cx, float *cy) {{
    const ZArmorArt *e = zombie_armor_art_find(kind);
    if (cx) *cx = e ? e->cx : 0.5f;
    if (cy) *cy = e ? e->cy : 0.5f;
}}

#endif /* ZOMBIE_ARMOR_ART_H */
'''
    if args.write:
        open(OUT_H, 'w', encoding='utf-8').write(header)
        print('->', os.path.relpath(OUT_H, ROOT))
    else:
        print(f'（{len(rows)} 种 kind；未写盘，加 --write 生效）')


if __name__ == '__main__':
    main()
