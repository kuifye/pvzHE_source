#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
把「所有能拿到官方立绘的杂交版植物」导出成一张图集 + 生成 C 植物表。

输入：
  work/plant_full.json  —— 每株植物的数值（.res 覆盖值 + C# 字段初始值合并）
  work/packet_db.json   —— 种子卡资源，含翻译 key（TOWERDEFENSE_PLANT_XXX_NAME）
  work/trans.tsv        —— 中文翻译（Godot 从 Translate.zh.translation 查出来的）
  pck 内的 Award*Custom0.png（官方立绘）

输出：
  native/assets/game/plants_atlas.png   1440x1728（10 列 x 12 行，每格 144x144）
  native/src/orig/td_plant.h            115 行植物表（含图集坐标）
"""
if __name__ == '__main__':
    raise SystemExit('已停用批量植物数据生成：现有数据包含手工调整，禁止覆盖。')
import os
import sys
import re
import json

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
from ctex_dump import decode_ctex
from PIL import Image, ImageChops, ImageFilter

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT_ATLAS = 'native/assets/game/plants_atlas.png'
OUT_H = 'native/src/orig/td_plant_gen.h'

CELL = 144
COLS = 10


# ---------------- 抠图（与 export_plants.py 同款） ----------------
def _comps(mask, w, h):
    seen = bytearray(w * h)
    comps = []
    px = mask.load()
    for y0 in range(h):
        row = y0 * w
        for x0 in range(w):
            if seen[row + x0] or px[x0, y0] == 0:
                continue
            stack = [(x0, y0)]
            seen[row + x0] = 1
            comp = []
            while stack:
                x, y = stack.pop()
                comp.append((x, y))
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and 0 <= ny < h:
                        j = ny * w + nx
                        if not seen[j] and px[nx, ny]:
                            seen[j] = 1
                            stack.append((nx, ny))
            comps.append(comp)
    return comps


def _fill_holes(mask, w, h):
    inv = mask.point(lambda v: 0 if v else 255)
    seen = bytearray(w * h)
    px = inv.load()
    stack = []
    for x in range(w):
        for y in (0, h - 1):
            if px[x, y] and not seen[y * w + x]:
                seen[y * w + x] = 1
                stack.append((x, y))
    for y in range(h):
        for x in (0, w - 1):
            if px[x, y] and not seen[y * w + x]:
                seen[y * w + x] = 1
                stack.append((x, y))
    while stack:
        x, y = stack.pop()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < w and 0 <= ny < h:
                j = ny * w + nx
                if px[nx, ny] and not seen[j]:
                    seen[j] = 1
                    stack.append((nx, ny))
    out = mask.copy()
    p = out.load()
    for y in range(h):
        for x in range(w):
            if p[x, y] == 0 and not seen[y * w + x]:
                p[x, y] = 255
    return out


def cutout(img):
    img = img.convert('RGBA')
    w, h = img.size
    inset = int(min(w, h) * 0.17)
    img = img.crop((inset, inset, w - inset, h - inset))
    w, h = img.size
    rgb = img.convert('RGB')
    r, g, b = rgb.split()
    mx = ImageChops.lighter(ImageChops.lighter(r, g), b)
    mn = ImageChops.darker(ImageChops.darker(r, g), b)
    sat = ImageChops.subtract(mx, mn)
    lum = rgb.convert('L')
    fg = ImageChops.lighter(sat.point(lambda v: 255 if v > 58 else 0),
                            lum.point(lambda v: 255 if v < 165 else 0))
    fg = fg.filter(ImageFilter.MedianFilter(3))
    comps = _comps(fg, w, h)
    if not comps:
        return img
    big = max(len(c) for c in comps)
    out = Image.new('L', (w, h), 0)
    op = out.load()
    for c in comps:
        if len(c) >= big * 0.05:
            for x, y in c:
                op[x, y] = 255
    out = _fill_holes(out, w, h)
    out = out.filter(ImageFilter.MedianFilter(3))
    out = _fill_holes(out, w, h)
    alpha = out.filter(ImageFilter.GaussianBlur(0.6))
    res = img.copy()
    res.putalpha(alpha)
    bb = alpha.point(lambda v: 255 if v > 24 else 0).getbbox()
    return res.crop(bb) if bb else res


# ---------------- 行为归类 ----------------
PJ_MAP = {
    'Pea': 'PJ_PEA', 'SnowPea': 'PJ_SNOWPEA', 'Spike': 'PJ_SPIKE',
    'Puff': 'PJ_PUFF', 'Sun': 'PJ_SUN',
}


def pj_of(name):
    if not name:
        return 'PJ_NONE'
    return PJ_MAP.get(name, 'PJ_PEA')   # 未知弹种先按豌豆处理


def cstr(s):
    return '"%s"' % str(s).replace('\\', '\\\\').replace('"', '\\"')


def main():
    rows = json.load(open('work/pck_index.json', encoding='utf-8'))
    plants = json.load(open('work/plant_full.json', encoding='utf-8'))
    packets = json.load(open('work/packet_db.json', encoding='utf-8'))
    trans = {}
    for line in open('work/trans.tsv', encoding='utf-8'):
        line = line.rstrip('\n')
        if '\t' not in line:
            continue
        k, v = line.split('\t', 1)
        trans[k] = v

    # 立绘索引
    art = {}
    for r in rows:
        if not r['path'].endswith('.ctex'):
            continue
        b = r['path'].split('/')[-1]
        m = re.match(r'(?:Award)?(\w+?)Custom0\.png-', b)
        if m:
            art.setdefault(m.group(1), r)

    # 翻译 key：植物的 name 字段
    name_key = {}
    for x in packets:
        if 'error' in x:
            continue
        p = x['props']
        nm = p.get('saveKey')
        k = p.get('name')
        if nm and isinstance(k, str):
            name_key[nm] = k

    # 组装
    items = []
    for nm in sorted(plants):
        key = nm[5:] if nm.startswith('Plant') else nm
        if key not in art:
            continue
        v = plants[nm]
        cn = ''
        k = name_key.get(nm)
        if k:
            cn = trans.get(k, '')
        items.append({
            'name': nm, 'cn': cn or key,
            'cost': int(v['cost'] if v.get('cost') is not None else 100),
            'cd': float(v.get('packetCooldown') or 5.0),
            'hp': float(v.get('hitpoints') or 300.0),
            'fire': float(v.get('fireInterval') or 0.0),
            'fn': int(v.get('fireNum') or (1 if (v.get('fireInterval') or 0) > 0 else 0)),
            'proj': pj_of(v.get('projectileName')),
            'dmg': 20.0,
            'prod': float(v.get('produceInterval') or 0.0),
            'sun': int(v.get('sunNum') or 0),
            'art': art[key],
        })
    print('可导出植物 %d 株' % len(items))

    nrows = (len(items) + COLS - 1) // COLS
    W, H = COLS * CELL, nrows * CELL
    atlas = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    p = Pck(PCK)
    ok = 0
    for i, it in enumerate(items):
        cx = (i % COLS) * CELL
        cy = (i // COLS) * CELL
        try:
            img, meta = decode_ctex(p.read(it['art']))
            sp = cutout(img)
        except Exception as ex:
            print('  skip %-26s %s' % (it['name'], ex))
            continue
        # 缩放到格子内（留 4px 边），底部对齐
        maxh = CELL - 8
        maxw = CELL - 8
        sc = min(maxh / sp.height, maxw / sp.width)
        w2 = max(1, int(sp.width * sc))
        h2 = max(1, int(sp.height * sc))
        sp = sp.resize((w2, h2), Image.LANCZOS)
        px = cx + (CELL - w2) // 2
        py = cy + CELL - 4 - h2
        atlas.alpha_composite(sp, (px, py))
        it['ax'], it['ay'], it['aw'], it['ah'] = px, py, w2, h2
        ok += 1
    p.close()
    print('成功 %d / %d' % (ok, len(items)))
    os.makedirs(os.path.dirname(OUT_ATLAS), exist_ok=True)
    atlas.save(OUT_ATLAS)
    print('atlas -> %s %dx%d' % (OUT_ATLAS, W, H))

    # 只保留成功进图集的
    items = [it for it in items if 'ax' in it]

    # ---- 生成 C 头 ----
    L = []
    A = L.append
    A('/* 自动生成，勿手改 —— tools/gen_plant_atlas.py')
    A(' * 数值：pck 内 .res 覆盖值 + C# 字段初始值（work/plant_full.json）')
    A(' * 中文名：Asset/Translate/Translate.zh.translation')
    A(' * 图集：native/assets/game/plants_atlas.png（%dx%d，每格 %d）' % (W, H, CELL))
    A(' * 未覆盖项按基类默认：hitpoints=300.0  cost=100  packetCooldown=5.0  baseDamage=20.0')
    A(' */')
    A('#ifndef TD_PLANT_H')
    A('#define TD_PLANT_H')
    A('')
    A('/* 弹种（对应原作 projectileName） */')
    A('enum { PJ_NONE = 0, PJ_PEA, PJ_SNOWPEA, PJ_SPIKE, PJ_PUFF, PJ_SUN };')
    A('')
    A('typedef struct {')
    A('\tconst char *saveName;   /* 原作 .res 的 name 字段 */')
    A('\tconst char *cnName;     /* 官方中文名 */')
    A('\tint   cost;')
    A('\tfloat packetCooldown;')
    A('\tfloat hitpoints;')
    A('\tfloat fireInterval;     /* 0 = 不射击 */')
    A('\tint   fireNum;')
    A('\tint   projectile;       /* PJ_* */')
    A('\tfloat projectileDamage; /* TowerDefenseProjectileConfig.baseDamage */')
    A('\tfloat produceInterval;  /* 0 = 不产阳光 */')
    A('\tint   sunNum;')
    A('\tint   ax, ay, aw, ah;   /* 在 plants_atlas.png 上的内容区域 */')
    A('} TowerDefensePlantRow;')
    A('')
    A('static const TowerDefensePlantRow TD_PLANTS[] = {')
    for it in items:
        A('\t{ %s, %s, %d, %.1ff, %.1ff, %.1ff, %d, %s, %.1ff, %.1ff, %d, %d, %d, %d, %d },'
          % (cstr(it['name']), cstr(it['cn']), it['cost'], it['cd'], it['hp'],
             it['fire'], it['fn'], it['proj'], it['dmg'], it['prod'], it['sun'],
             it['ax'], it['ay'], it['aw'], it['ah']))
    A('};')
    A('')
    A('#define TD_PLANT_COUNT ((int)(sizeof(TD_PLANTS)/sizeof(TD_PLANTS[0])))')
    A('')
    A('#endif /* TD_PLANT_H */')
    open(OUT_H, 'w', encoding='utf-8').write('\n'.join(L) + '\n')
    print('植物表 -> %s（%d 株）' % (OUT_H, len(items)))

    # 抽查
    print('\n抽查 8 株:')
    for it in items[:8]:
        print('  %-24s %-10s 费%3d 冷%4.1f 血%5.0f 攻%4.1fs x%d %-10s 产%4.0fs/%d'
              % (it['name'], it['cn'], it['cost'], it['cd'], it['hp'],
                 it['fire'], it['fn'], it['proj'], it['prod'], it['sun']))


if __name__ == '__main__':
    main()
