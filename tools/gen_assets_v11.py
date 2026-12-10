#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
生成 v11 素材与数据表：

  1. native/assets/game/proj_atlas.png   弹种图集（每格 64x64）
  2. native/assets/game/plants_atlas.png 植物图集（每格 144x144）
  3. native/src/orig/td_plant.h          植物表 + 弹种表

数据来源：
  植物数值  work/plant_full.json（.res 覆盖值 + C# 字段初始值）
  弹种名字  plant_full.json 的 projectileName
  弹种贴图  pck 内 Projectile*.png（89 个），非同名的手工别名兜底
  中文名    work/trans.tsv（Godot 查 Translate.zh.translation）
"""
if __name__ == '__main__':
    raise SystemExit('已停用批量植物数据生成：现有数据包含手工调整，禁止覆盖。')
import io
import os
import sys
import re
import json

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pck_tool import Pck
from ctex_dump import decode_ctex
from PIL import Image, ImageChops, ImageFilter

PCK = 'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck'
OUT_H = 'native/src/orig/td_plant_gen.h'
OUT_PLANT_ATLAS = 'native/assets/game/plants_atlas.png'
OUT_PROJ_ATLAS = 'native/assets/game/proj_atlas.png'

PLANT_CELL, PLANT_COLS = 144, 10
PROJ_CELL, PROJ_COLS = 64, 8

# 弹种名 -> 贴图名（Projectile 后面的部分）
# 只为「没有同名贴图」的 11 种手工兜底，其余走同名匹配
PROJ_ALIAS = {
    'Puff': 'Pow',                     # 大喷菇气团
    'PuffShroomElfPuff': 'PuffShroomPuff',
    'MagicPea': 'Pea',
    'WhiteFirePea': 'Pea',
    'FirePeaS': 'Pea',
    'FeverStar': 'Star',
    'PearBomb': 'Pea',
    'SpikeZ': 'Spike',
    'WhiteFireSpike': 'Spike',
    'CoinDiamond': 'Coin',
    'CoinGold': 'Coin',
}


# ---------------- 抠图 ----------------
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
    """去掉图鉴卡片的边框与浅蓝底"""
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


def cstr(s):
    return '"%s"' % str(s).replace('\\', '\\\\').replace('"', '\\"')


def main():
    rows = json.load(open('work/pck_index.json', encoding='utf-8'))
    plants = json.load(open('work/plant_full.json', encoding='utf-8'))
    packets = json.load(open('work/packet_db.json', encoding='utf-8'))
    trans = {}
    for line in open('work/trans.tsv', encoding='utf-8'):
        line = line.rstrip('\n')
        if '\t' in line:
            k, v = line.split('\t', 1)
            trans[k] = v

    # 贴图索引：名字 -> entry
    ctex = {}
    for r in rows:
        if not r['path'].endswith('.ctex'):
            continue
        b = r['path'].split('/')[-1].split('.png-')[0].split('.jpg-')[0]
        ctex.setdefault(b, r)

    proj_art = {}      # 贴图名(去掉 Projectile 前缀) -> entry
    for name, r in ctex.items():
        if name.startswith('Projectile'):
            proj_art[name[len('Projectile'):]] = r

    # ---------------- 1. 收集弹种 ----------------
    used = []
    for nm in sorted(plants):
        v = plants[nm]
        if not v.get('fireInterval'):
            continue
        pj = v.get('projectileName')
        if pj and pj not in used:
            used.append(pj)
    # 稳定排序：Pea / SnowPea / Spike 优先
    prio = {'Pea': 0, 'SnowPea': 1, 'Spike': 2, 'Puff': 3, 'Sun': 4}
    used.sort(key=lambda n: (prio.get(n, 99), n))
    print('弹种 %d 种' % len(used))

    # ---------------- 2. 弹种图集 ----------------
    proj_row = {}
    nrows = (len(used) + PROJ_COLS - 1) // PROJ_COLS
    pj_atlas = Image.new('RGBA', (PROJ_COLS * PROJ_CELL, nrows * PROJ_CELL), (0, 0, 0, 0))
    p = Pck(PCK)
    ok = 0
    for i, name in enumerate(used):
        art = proj_art.get(name) or proj_art.get(PROJ_ALIAS.get(name, '')) or proj_art.get('Pea')
        if not art:
            print('  !! %-22s 无贴图' % name)
            continue
        try:
            img, meta = decode_ctex(p.read(art))
        except Exception as ex:
            print('  skip %-22s %s' % (name, ex))
            continue
        sp = img.convert('RGBA')
        bb = sp.getchannel('A').point(lambda v: 255 if v > 8 else 0).getbbox()
        if bb:
            sp = sp.crop(bb)
        cx = (i % PROJ_COLS) * PROJ_CELL
        cy = (i // PROJ_COLS) * PROJ_CELL
        sc = min((PROJ_CELL - 4) / sp.width, (PROJ_CELL - 4) / sp.height, 1.0)
        w2 = max(1, int(sp.width * sc))
        h2 = max(1, int(sp.height * sc))
        sp = sp.resize((w2, h2), Image.LANCZOS)
        px = cx + (PROJ_CELL - w2) // 2
        py = cy + (PROJ_CELL - h2) // 2
        pj_atlas.alpha_composite(sp, (px, py))
        # 记录原生像素尺寸（裁剪后、缩放前）：原作按 1:1 世界像素绘制，
        # 缩放只用于贴合 64x64 格子，不影响实际显示大小
        proj_row[name] = (px, py, w2, h2, art['path'], sp.width, sp.height)
        ok += 1
    pj_atlas.save(OUT_PROJ_ATLAS)
    print('弹种图集 -> %s %s（%d/%d）' % (OUT_PROJ_ATLAS, pj_atlas.size, ok, len(used)))

    # ---------------- 3. 植物图集 ----------------
    art_plant = {}
    for r in rows:
        if not r['path'].endswith('.ctex'):
            continue
        b = r['path'].split('/')[-1]
        m = re.match(r'(?:Award)?(\w+?)Custom0\.png-', b)
        if m:
            art_plant.setdefault(m.group(1), r)

    name_key = {}
    for x in packets:
        if 'error' in x:
            continue
        pr = x['props']
        nm, k = pr.get('saveKey'), pr.get('name')
        if nm and isinstance(k, str):
            name_key[nm] = k

    items = []
    for nm in sorted(plants):
        key = nm[5:] if nm.startswith('Plant') else nm
        if key not in art_plant:
            continue
        v = plants[nm]
        cn = trans.get(name_key.get(nm, ''), '') or key
        pj = v.get('projectileName')
        items.append({
            'name': nm, 'cn': cn,
            'cost': int(v['cost'] if v.get('cost') is not None else 100),
            'cd': float(v.get('packetCooldown') or 5.0),
            'hp': float(v.get('hitpoints') or 300.0),
            'fire': float(v.get('fireInterval') or 0.0),
            'fn': int(v.get('fireNum') or (1 if (v.get('fireInterval') or 0) > 0 else 0)),
            'pj': pj if pj in used else '',
            'prod': float(v.get('produceInterval') or 0.0),
            'sun': int(v.get('sunNum') or 0),
            'art': art_plant[key],
        })

    nr = (len(items) + PLANT_COLS - 1) // PLANT_COLS
    W, H = PLANT_COLS * PLANT_CELL, nr * PLANT_CELL
    atlas = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    p2 = Pck(PCK)
    ok2 = 0
    for i, it in enumerate(items):
        cx = (i % PLANT_COLS) * PLANT_CELL
        cy = (i // PLANT_COLS) * PLANT_CELL
        try:
            img, meta = decode_ctex(p2.read(it['art']))
            sp = cutout(img)
        except Exception as ex:
            print('  skip %-24s %s' % (it['name'], ex))
            continue
        sc = min((PLANT_CELL - 8) / sp.width, (PLANT_CELL - 8) / sp.height)
        w2 = max(1, int(sp.width * sc))
        h2 = max(1, int(sp.height * sc))
        sp = sp.resize((w2, h2), Image.LANCZOS)
        px = cx + (PLANT_CELL - w2) // 2
        py = cy + PLANT_CELL - 4 - h2
        atlas.alpha_composite(sp, (px, py))
        it['ax'], it['ay'], it['aw'], it['ah'] = px, py, w2, h2
        ok2 += 1
    p2.close()
    p.close()
    atlas.save(OUT_PLANT_ATLAS)
    print('植物图集 -> %s %dx%d（%d/%d）' % (OUT_PLANT_ATLAS, W, H, ok2, len(items)))
    items = [it for it in items if 'ax' in it]

    # ---------------- 3.5 载入能力元数据 ----------------
    # 由 tools/gen_plant_meta.py 生成（源自 tools/plant_attrs.py 的四层解析）
    META = {}
    _mf = 'native/src/orig/td_plant_meta.h'
    if os.path.exists(_mf):
        _ms = io.open(_mf, encoding='utf-8').read()
        _m = re.search(r'TD_PLANT_META\[\] = \{(.*?)\n\};', _ms, re.S)
        # 元数据行：name, flags, coverMask, coverSelf, traj, gridMask,
        #            shotCount, offsetLineMask, checkAllLine
        # v15：15 个字段（新增近战/范围攻击、槽位覆盖、爆炸范围）
        _re_meta = re.compile(
            r'\s*\{\s*"([^"]*)",\s*0x([0-9A-Fa-f]+),\s*0x([0-9A-Fa-f]+),\s*'
            r'(\d+),\s*(\d+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*'
            r'([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*(\d+),'
            r'\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),'
            r'\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f\s*\}')
        for _ln in _m.group(1).split('\n'):
            _mm = _re_meta.match(_ln)
            if _mm:
                META[_mm.group(1)] = {
                    'flags': int(_mm.group(2), 16),
                    'coverMask': int(_mm.group(3), 16),
                    'coverSelf': int(_mm.group(4)),
                    'traj': int(_mm.group(5)),
                    'gridMask': int(_mm.group(6), 16),
                    'shotCount': int(_mm.group(7)),
                    'offsetLineMask': int(_mm.group(8), 16),
                    'checkAllLine': int(_mm.group(9)),
                    'meleeInterval': float(_mm.group(10)),
                    'meleeWidth': float(_mm.group(11)),
                    'meleeHeight': float(_mm.group(12)),
                    'meleeDamage': float(_mm.group(13)),
                    'meleeCheckLine': int(_mm.group(14)),
                    'physiqueTypeFlags': int(_mm.group(15)),
                    'maskFlags': int(_mm.group(16)),
                    'collisionFlags': int(_mm.group(17)),
                    'gridOverride': int(_mm.group(18)),
                    'explodeRangeX': float(_mm.group(19)),
                    'explodeRangeY': float(_mm.group(20)),
                    'explodeHurt': float(_mm.group(21)),
                }
    print('能力元数据 %d 株' % len(META))

    # ---------------- 4. 生成头文件 ----------------
    # TD_PROJECTILES 表第 0 项是空行（索引 0 = 无弹道），之后才是 used 里的弹种。
    # 索引必须按「实际写入顺序」建立，否则植物的 projectile 字段整体错位一位：
    #   Pea 拿到 0（无弹道）-> 豌豆向日葵不攻击
    #   SnowPea 拿到 1（Pea）-> 冰坚果发豌豆图
    #
    # ⚠️ v101：本脚本只按 work/plant_full.json 的 projectileName 取弹种，
    # 而「卷心菜投手 / 玉米投手 / 海蘑菇」这类植物的弹种只写在 FireComponent
    # 子资源里（plant_full 里是空的），单跑本脚本会把它们写成 0 = 不攻击。
    # 原版 59 株走 tools/gen_original_plants.py（v101 起已带 comps 兜底）；
    # 若要用本脚本整体重生成，先跑 tools/audit_plant_projectiles.py 比对差异。
    proj_rows = []
    for name in used:
        if name not in proj_row:
            continue
        ax, ay, aw, ah, _p, ow, oh = proj_row[name]
        proj_rows.append((name, ax, ay, aw, ah, ow, oh))
    pj_index = {name: i + 1 for i, (name, _a, _b, _c, _d, _e, _f) in enumerate(proj_rows)}
    L = []
    A = L.append
    A('/* 自动生成，勿手改 —— tools/gen_assets_v11.py')
    A(' * 植物数值：pck 内 .res 覆盖值 + C# 字段初始值')
    A(' * 弹种贴图：pck 内 Projectile*.png')
    A(' * 中文名  ：Asset/Translate/Translate.zh.translation')
    A(' * 未覆盖项取基类默认：hitpoints=300 cost=100 packetCooldown=5 baseDamage=20')
    A(' */')
    A('#ifndef TD_PLANT_H')
    A('#define TD_PLANT_H')
    A('')
    A('/* 弹种（对应原作 projectileName），索引 0 = 无弹道 */')
    A('typedef struct { const char *name; int ax, ay, aw, ah; int ow, oh; } TowerDefenseProjectileRow;')
    A('static const TowerDefenseProjectileRow TD_PROJECTILES[] = {')
    A('\t{ "", 0, 0, 0, 0, 0, 0 },')
    for name, ax, ay, aw, ah, ow, oh in proj_rows:
        A('\t{ %s, %d, %d, %d, %d, %d, %d },'
          % (cstr(name), ax, ay, aw, ah, ow, oh))
    A('};')
    A('#define TD_PROJECTILE_COUNT ((int)(sizeof(TD_PROJECTILES)/sizeof(TD_PROJECTILES[0])))')
    A('')
    A('typedef struct {')
    A('\tconst char *saveName;')
    A('\tconst char *cnName;')
    A('\tint   cost;')
    A('\tfloat packetCooldown;')
    A('\tfloat hitpoints;')
    A('\tfloat fireInterval;   /* 0 = 不射击 */')
    A('\tint   fireNum;')
    A('\tint   projectile;     /* TD_PROJECTILES 下标，0 = 无 */')
    A('\tfloat projectileDamage;')
    A('\tfloat produceInterval;/* 0 = 不产阳光 */')
    A('\tint   sunNum;')
    A('\tint   ax, ay, aw, ah; /* plants_atlas.png 上的内容区域 */')
    A('\tint   flags;        /* TD_AF_* 能力标签（见 td_plant_meta.h） */')
    A('\tunsigned int coverMask; /* 护盾可保护对象位图 */')
    A('\tint   coverSelf;    /* 1 = 覆盖自己 */')
    A('\tint   trajectory;   /* TD_TRAJ_* 弹道类型 */')
    A('\tint   gridMask;     /* plantGridType 位掩码 */')
    A('\tint   shotCount;    /* 同时发射路数（fireProjectileList 数量） */')
    A('\tint   offsetLineMask; /* 行偏移位掩码（bit N+1 = 偏移 N） */')
    A('\tint   checkAllLine; /* 1 = 搜索所有行 */')
    A('\tfloat meleeInterval; /* 近战/范围攻击间隔（秒） */')
    A('\tfloat meleeWidth;   /* 攻击范围宽（世界像素） */')
    A('\tfloat meleeHeight;  /* 攻击范围高（世界像素） */')
    A('\tfloat meleeDamage;  /* 近战/范围攻击伤害（0 = 用默认 20） */')
    A('\tint   meleeCheckLine;/* 1 = 范围攻击限本行；0 = 跨所有行（AOE） */')
    A('\tint   physiqueTypeFlags; /* CHARACTER_PHYSIQUE_TYPE 位掩码 */')
    A('\tint   maskFlags;     /* 碰撞掩码 */')
    A('\tint   collisionFlags;/* 碰撞掩码 */')
    A('\tint   gridOverride; /* plantGridOverrideType（槽位覆盖类型） */')
    A('\tfloat explodeRangeX;/* 爆炸范围 X（格） */')
    A('\tfloat explodeRangeY;/* 爆炸范围 Y（格） */')
    A('\tfloat explodeHurt;  /* 爆炸伤害（默认 1800） */')
    A('} TowerDefensePlantRow;')
    A('')
    A('static const TowerDefensePlantRow TD_PLANTS[] = {')
    for it in items:
        pj = pj_index.get(it['pj'], 0) if it['pj'] else 0
        m = META.get(it['name'], {})
        # 逐字段构造，避免格式串与参数个数错位
        _f = [
            cstr(it['name']), cstr(it['cn']),
            '%d' % it['cost'], '%.1ff' % it['cd'], '%.1ff' % it['hp'],
            '%.1ff' % it['fire'], '%d' % it['fn'], '%d' % pj,
            '20.0f', '%.1ff' % it['prod'], '%d' % it['sun'],
            '%d' % it['ax'], '%d' % it['ay'], '%d' % it['aw'], '%d' % it['ah'],
            '0x%07X' % m.get('flags', 0),
            '0x%08X' % m.get('coverMask', 0),
            '%d' % m.get('coverSelf', 0),
            '%d' % m.get('traj', 0),
            '0x%08X' % m.get('gridMask', 0),
            '%d' % m.get('shotCount', 0),
            '0x%08X' % m.get('offsetLineMask', 0),
            '%d' % m.get('checkAllLine', 0),
            '%.1ff' % m.get('meleeInterval', 0.0),
            '%.1ff' % m.get('meleeWidth', 0.0),
            '%.1ff' % m.get('meleeHeight', 0.0),
            '%.1ff' % m.get('meleeDamage', 0.0),
            '%d' % m.get('meleeCheckLine', 0),
            '%d' % m.get('physiqueTypeFlags', 0),
            '%d' % m.get('maskFlags', 1),
            '%d' % m.get('collisionFlags', 1),
            '%d' % m.get('gridOverride', 0),
            '%.1ff' % m.get('explodeRangeX', 0.0),
            '%.1ff' % m.get('explodeRangeY', 0.0),
            '%.1ff' % m.get('explodeHurt', 0.0),
        ]
        A('\t{ %s },' % ', '.join(_f))
    A('};')
    A('')
    A('#define TD_PLANT_COUNT ((int)(sizeof(TD_PLANTS)/sizeof(TD_PLANTS[0])))')
    A('')
    A('#endif /* TD_PLANT_H */')
    open(OUT_H, 'w', encoding='utf-8').write('\n'.join(L) + '\n')
    print('数据表 -> %s（%d 株 / %d 弹种）' % (OUT_H, len(items), len(proj_row)))

    print('\n弹种 → 贴图:')
    for name in used[:16]:
        if name in proj_row:
            print('  %-20s <- %s' % (name, proj_row[name][4].split('/')[-1]))

    # 火豌豆 / 冰焰豌豆是「用真实素材配色染真实豌豆图元」派生出来的
    # （pck 里这两种弹丸只有 Adobe Animate 动画，没有静态 PNG），
    # 必须在整张图集重建**之后**重新染一遍，否则会被这次重建冲掉。
    try:
        import gen_fire_projectiles
        gen_fire_projectiles.build(OUT_PROJ_ATLAS)
    except Exception as ex:
        print('  !! 火豌豆染色跳过：%s' % ex)

    # 火豌豆 / 冰焰豌豆是「用真实素材配色染真实豌豆图元」派生出来的
    # （pck 里这两种弹丸只有 Adobe Animate 动画，没有静态 PNG），
    # 必须在整张图集重建**之后**重新染一遍，否则会被这次重建冲掉。
    try:
        import gen_fire_projectiles
        gen_fire_projectiles.build(OUT_PROJ_ATLAS)
    except Exception as ex:
        print('  !! 火豌豆染色跳过：%s' % ex)


if __name__ == '__main__':
    main()
