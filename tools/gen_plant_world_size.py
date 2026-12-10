#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成每株植物的「原生渲染尺寸」表（世界单位 / 缩放系数 / 锚点修正）。

问题
----
植物原先在 battle_render.c 里统一按 S(70) 的高度绘制：把所有植物强行
拉成同一高度。杂交版原作是 1:1 美术像素绘制的（向日葵约 75、高坚果 120、
汉堡射手 129），这个相对大小被抹平后，玩家看到的是「汉堡射手比原版小多了，
另一些射手反而偏大」。

口径
----
1 美术像素 = 1 世界单位（与僵尸烘焙 ART2WORLD=1.0 同源；世界 1400x600，
格子 80x98）。所以原生绘制就是「页面像素 × 1」——除了烘焙时为了塞进 128
画布对**大画布角色整体缩过**的那一批，需要乘回 invk = 源画布高 / 页面高。

为什么要 pad / dx
-----------------
烘焙页的画布是「整段动画所有帧的并集外框」，多数角色内容贴底贴边，
但有一部分（咖啡叶、无卡植物、盆栽类）内容只占画布上部，底部留 20~58px
空白 —— 直接按画布底边对齐会让植物悬空。这里实测**实际像素**的包围盒，
把「内容底边到画布底边」的空白折算成世界单位（pad），并把内容的水平
中心相对画布中心的偏移折算成 dx，渲染时补偿掉。

数据来源
--------
  页面：native/assets/game/plants_anim/<角色>/Idle__partNNN.png（真正打进包里的那份）
  缩放：按 tools/plants_anim_sources.json 登记的每个烘焙批次的 catalog.json
        （canvas / source_bounds 与 cell 高匹配后取 invk）；两者差一大截时
        （早期 128px 上限压过大画布）改用「源 cell 与页面 cell 等比」还原，
        见 main() 里的 scale-restored 分支
  兜底：assets-src/plant_canvas_source.json（入库副本，work/ 被清空也能重跑）
  缺目录表的多节点角色：invk 记 1.0，并在报告里标 capped 供后续重烘焙时修正

输出
----
  native/src/animation/plant_world_size_catalog.h
  work/plant_world_size_report.json
"""
import argparse
import json
import os
import re
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / 'tools') not in sys.path:
    sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import sources as registry  # noqa: E402

# work/ 是随时可清理的暂存区；这份副本保证重跑时仍能还原被压过的画布。
CANVAS_SOURCE = ROOT / 'assets-src' / 'plant_canvas_source.json'


def norm(s):
    return re.sub(r'[^a-z0-9]', '', s.lower())


def plant_rows():
    src = (ROOT / 'native/src/orig/td_plant.h').read_text(encoding='utf-8')
    out = []
    for line in src.splitlines():
        s = line.strip()
        if not s.startswith('{ "') or s.count(',') < 28:
            continue
        b = s.rstrip(',')
        b = b[b.index('{') + 1:b.rindex('}')]
        p = [x.strip() for x in re.split(r',(?=(?:[^"]*"[^"]*")*[^"]*$)', b)]
        out.append((p[0].strip('"'), p[1].strip('"')))
    return out


def load_catalogs():
    """norm(角色名) -> [(源画布宽, 源画布高, cell宽, cell高, 来源)]"""
    table = {}
    fire = ROOT / 'work/gen-fire/catalog.json'
    if fire.is_file():
        for e in json.loads(fire.read_text(encoding='utf-8')):
            if not e.get('canvas') or not e.get('cell'):
                continue
            c, cell = e['canvas'], e['cell']
            table.setdefault(norm(e['name']), []).append((c[2], c[3], cell[0], cell[1], 'fire'))
    idle = ROOT / 'work/gen-idle/catalog.json'
    if idle.is_file():
        for e in json.loads(idle.read_text(encoding='utf-8')):
            b, cell = e.get('source_bounds'), e.get('cell')
            if not b or not cell:
                continue
            table.setdefault(norm(e['character']), []).append((b[2], b[3], cell[0], cell[1], 'idle'))
    # Standalone baked assets keep source bounds with the asset, not in a
    # disposable work directory. Existing fire/idle catalogs retain priority.
    for meta in sorted(ROOT.glob('assets-src/plants_anim_extras/*/source.json')):
        e = json.loads(meta.read_text(encoding='utf-8'))
        b, cell = e.get('source_bounds'), e.get('cell')
        if b and cell and e.get('character'):
            entry = (b[2], b[3], cell[0], cell[1], 'extra')
            if e['character'] in {'Pumpkin','PumpkinFort','PumpkinFire','PumpkinFireIce','PumpkinSun','CatPumpkin','CherryPea','ImitaterW','JalaGhost','JalaJoker','Relife','WallnutSquash','PotatoSquash','BungiSquash','SquashCandy','DoomTanglekelp','Squash','IceSquash','SquashKing','FireSnowPea','FireSnowPeaG'}:
                table.setdefault(norm(e['character']), []).insert(0, entry)
            else:
                table.setdefault(norm(e['character']), []).append(entry)
    for multi in sorted(ROOT.glob('work/multinode-*/catalog.json')):
        for e in json.loads(multi.read_text(encoding='utf-8')):
            cell = e.get('cell')
            if not cell:
                continue
            table.setdefault(norm(e['character']), []).append((0, 0, cell[0], cell[1], 'multinode'))
    # 兜底：work/gen-fire|gen-idle 被清理后，仍能从入库副本还原缩放系数。
    # setdefault 语义保证 work/ 存在时行为完全不变（优先用最新抽取结果）。
    if CANVAS_SOURCE.is_file():
        frozen = json.loads(CANVAS_SOURCE.read_text(encoding='utf-8'))
        for e in frozen.get('fire', []):
            if e.get('canvas') and e.get('cell'):
                c, cell = e['canvas'], e['cell']
                table.setdefault(norm(e['name']), []).append(
                    (c[2], c[3], cell[0], cell[1], 'fire'))
        for e in frozen.get('idle', []):
            if e.get('source_bounds') and e.get('cell'):
                b, cell = e['source_bounds'], e['cell']
                table.setdefault(norm(e['character']), []).append(
                    (b[2], b[3], cell[0], cell[1], 'idle'))

    # 登记表里还有「不在这三条老路径里」的批次（v123 的 C 类 36 株、多节点 1:1 重烘等）。
    # 不加进来时这些角色匹配不到源画布，cell_w_page 会退化成整页宽 → dx 算错。
    for entry, rows in registry.catalogs():
        kind = entry.get('kind', '?')
        label = 'registry:%s' % kind
        for e in rows:
            char = e.get('character') or e.get('name')
            cell = e.get('cell')
            if not char or not cell:
                continue
            if e.get('canvas'):
                c = e['canvas']
                item = (c[2], c[3], cell[0], cell[1], label)
            elif e.get('source_bounds'):
                b = e['source_bounds']
                item = (b[2], b[3], cell[0], cell[1], label)
            else:
                item = (0, 0, cell[0], cell[1], label)   # 多节点：没有源画布宽
            bucket = table.setdefault(norm(char), [])
            if item not in bucket:
                bucket.append(item)
    return table


def frame_boxes(pages, cell_w):
    """逐帧求内容包围盒并并入同一个画布坐标；返回 (bx0,by0,bx1,by1,页高)。"""
    bx0 = by0 = 10 ** 9
    bx1 = by1 = -1
    page_h = 0
    for path in pages:
        im = Image.open(path).convert('RGBA')
        w, h = im.size
        page_h = max(page_h, h)
        n = max(1, w // max(1, cell_w))
        for i in range(n):
            cell = im.crop((i * cell_w, 0, min(w, (i + 1) * cell_w), h))
            bb = cell.getbbox()
            if not bb:
                continue
            bx0 = min(bx0, bb[0]); by0 = min(by0, bb[1])
            bx1 = max(bx1, bb[2]); by1 = max(by1, bb[3])
    if bx0 > bx1:
        return None
    return bx0, by0, bx1, by1, page_h


def best_match(cands, page_w, page_h):
    """在 catalog 候选里找与页面同高的那条。

    光比高度不够：CaltropMelon 换页后页面 85x28，旧的 gen-fire 记录是
    cell 77x29 —— 高度差 1 就会误配，invk 变成 32/28=1.14，整株放大 14%。
    所以再要求「页面宽必须是 候选帧宽 的整数倍（1~4 帧/页）」。
    """
    for src_w, src_h, cell_w, cell_h, label in cands:
        if src_w <= 0 or cell_w <= 0 or cell_h <= 0:
            continue
        if abs(cell_h - page_h) > 1:
            continue
        frame_w = cell_w * (page_h / float(cell_h))
        n = page_w / frame_w if frame_w > 0 else 0
        if not (0.98 <= n <= 4.02) or abs(n - round(n)) > 0.02:
            continue
        return (src_w, src_h, cell_w, cell_h, label)
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--assets', type=Path, default=ROOT / 'native/assets/game/plants_anim')
    ap.add_argument('--out', type=Path,
                    default=ROOT / 'native/src/animation/plant_world_size_catalog.h')
    ap.add_argument('--report', type=Path, default=ROOT / 'work/plant_world_size_report.json')
    ap.add_argument('--default', type=float, default=70.0)
    args = ap.parse_args()

    catalogs = load_catalogs()
    rows, report = [], {}
    for name, cn in plant_rows():
        key = name[5:] if name.startswith('Plant') else name
        d = args.assets / key
        pages = sorted(d.glob('Idle__part*.png')) if d.is_dir() else []
        if not pages:
            rows.append((name, cn, args.default, args.default, 0.0, 0.0))
            report[name] = {'cn': cn, 'source': 'default', 'world_h': args.default}
            print('缺页 %-26s -> 默认 %.0f' % (name, args.default))
            continue
        probe = Image.open(pages[0])
        page_w, page_h = probe.size
        cands = catalogs.get(norm(key), [])
        best = best_match(cands, page_w, page_h)
        if best:
            src_w, src_h, cell_w, cell_h, label = best
            invk = src_h / float(page_h)
            n = max(1, page_w // max(1, cell_w))
            cell_w_page = max(1, page_w // n)
            src = 'baked-%s' % label
        else:
            multi = next((c for c in cands if abs(c[3] - page_h) <= 1), None)
            cell_w_page = page_w if not multi else max(1, page_w // max(1, page_w // multi[2]))
            invk = 1.0
            src = 'baked-page(no-scale-info)' if not multi else 'baked-multinode(assume1:1)'
            # 早期烘焙把大画布整体压到 128px 上限（加农炮家族最明显：源画布
            # 325 / 322 / 301 / 239 被压成 128），于是 cell_h 与 page_h 差一大截，
            # 上面的 best 匹配不到，尺寸表会把 canvas_h 当成 128 —— 两格植物
            # 直接缩到一半以下。这里按「源 cell 与页面 cell 等比」还原：
            #   k     = page_h / 源cell高
            #   invk  = 源画布底边 / page_h   -> canvas_h 回到源画布（世界单位）
            # 页面每页固定 4 帧（png_sprite_cache.c: page=frame/4）。等比校验
            # 通过才应用，避免把本来就是 1:1 的角色误放大。
            page_cell_w = page_w / 4.0
            for src_w, src_h, cell_w, cell_h, label in cands:
                if cell_w <= 0 or cell_h <= 0 or src_h <= 0:
                    continue
                k = page_h / float(cell_h)
                if k >= 0.98:      # 没被压缩，保持原 1:1 口径
                    continue
                if abs(cell_w * k - page_cell_w) / max(cell_w * k, page_cell_w, 1.0) > 0.06:
                    continue
                invk = src_h / float(page_h)
                src = 'baked-page(scale-restored-%s)' % label
                break
        # Split shells must retain their shared front/back anchor.
        rear_pages = sorted(d.glob('IdleBack__part*.png'))
        boxes = frame_boxes(pages + rear_pages, cell_w_page)
        if boxes is None:
            rows.append((name, cn, args.default, args.default, 0.0, 0.0))
            report[name] = {'cn': cn, 'source': src, 'world_h': args.default, 'note': 'empty pages'}
            continue
        bx0, by0, bx1, by1, ph = boxes
        pad = (ph - by1) * invk
        dx = -(((bx0 + bx1) * 0.5) - cell_w_page * 0.5) * invk
        world_h = (by1 - by0) * invk
        canvas_h = ph * invk
        rows.append((name, cn, world_h, canvas_h, pad, dx))
        report[name] = {'cn': cn, 'source': src, 'cell': [cell_w_page, ph], 'invk': round(invk, 4),
                        'world_h': round(world_h, 2), 'canvas_h': round(canvas_h, 2),
                        'pad': round(pad, 2), 'dx': round(dx, 2),
                        'content_box': [bx0, by0, bx1, by1]}

    hs = sorted(r[2] for r in rows)
    print('植物 %d 株；可视高度 %.1f..%.1f（中位 %.1f）'
          % (len(rows), hs[0], hs[-1], hs[len(hs) // 2]))
    pads = sorted((r[4] for r in rows), reverse=True)
    print('底部留白 >6 世界单位的有 %d 株（最大 %.1f）；水平偏移 >6 的有 %d 株'
          % (sum(1 for p in pads if p > 6), pads[0], sum(1 for r in rows if abs(r[5]) > 6)))
    from collections import Counter
    print('来源：', dict(Counter(v.get('source') for v in report.values())))

    L = []
    A = L.append
    A('/* 自动生成，勿手改 —— tools/gen_plant_world_size.py')
    A(' *')
    A(' * 每株植物的原生渲染尺寸（世界单位）。')
    A(' *   world_h : 可视内容高度（世界单位），图集回退/血条定位用')
    A(' *   canvas_h: 画布高度（世界单位）= 页面像素 x invk，绘制时按这个高度缩放')
    A(' *             （大画布角色烘焙时整体缩过 128，invk 就是还原系数）')
    A(' *   pad     : 画布底部空白（世界单位）—— 内容底边贴到格底时要往下补的量')
    A(' *   dx      : 内容水平中心相对画布中心的偏移（世界单位，已取反）')
    A(' *')
    A(' * 口径：1 美术像素 = 1 世界单位（与僵尸 ART2WORLD=1.0 同源，世界 1400x600）。')
    A(' * 来源：native/assets/game/plants_anim 的真实页面像素 + work/gen-fire|gen-idle 的源画布。')
    A(' */')
    A('#ifndef PLANT_WORLD_SIZE_CATALOG_H')
    A('#define PLANT_WORLD_SIZE_CATALOG_H')
    A('')
    A('typedef struct {')
    A('\tconst char *name;')
    A('\tfloat world_h;   /* 可视高度（世界单位） */')
    A('\tfloat canvas_h;  /* 整张画布的高度（世界单位）= 绘制时的 height 参数 */')
    A('\tfloat pad;       /* 画布底部空白（世界单位） */')
    A('\tfloat dx;        /* 内容水平中心修正（世界单位） */')
    A('} PlantWorldSize;')
    A('')
    A('static const PlantWorldSize PLANT_WORLD_SIZES[] = {')
    for name, cn, world_h, canvas_h, pad, dx in rows:
        A('\t{ "%s", %7.2ff, %7.2ff, %6.2ff, %6.2ff }, /* %s */'
          % (name, world_h, canvas_h, pad, dx, cn))
    A('};')
    A('')
    A('#define PLANT_WORLD_SIZE_COUNT ((int)(sizeof(PLANT_WORLD_SIZES)/sizeof(PLANT_WORLD_SIZES[0])))')
    A('#define PLANT_WORLD_H_DEFAULT 70.0f')
    A('')
    A('#endif /* PLANT_WORLD_SIZE_CATALOG_H */')
    args.out.write_text('\n'.join(L) + '\n', encoding='utf-8')
    args.report.write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding='utf-8')
    print('-> %s' % args.out)
    print('-> %s' % args.report)


if __name__ == '__main__':
    main()
