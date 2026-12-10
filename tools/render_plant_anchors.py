#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""render_plant_anchors.py — 把植物的「各个渲染点」画在一张诊断图里。

背景
----
烘焙时 raster_frame(props, ..., ox, oy, w, h) 把动画舞台 (0,0) 映射到画布
左上角，(ox,oy) 即舞台原点在画布里的坐标（bake_plant_batch.py:73）。导出
PNG 后这层信息丢失，移植版只能拿「内容包围盒中心」去对格子中心。

口径（2026-11-09 由反编译源码锁定）
----------------------------------
AdobeAnimateSlot.cs:624  `transform = layer_pose.Translated(sprite.offset)`，
FireComponent.cs:3041 用 `GetLogicalGlobalPosition(Marker2D)`。因此
「植物根 / 格子中心」在舞台里的位置是 **-sprite.offset**，多数植物为
(40, 40)，并不是舞台 (0,0)。烘焙 PNG 是舞台坐标系的截图，两者差 40 单位。

图中 6 个渲染点：
  1 绿  格子中心 / 根茎锚点（世界原点 = 舞台 -offset）
  2 红  内容包围盒中心（移植版当前对齐基准，错误）
  3 蓝  Marker2D 真实发射点（stage 坐标，弹药球/嘴部）
  4 橙  移植版当前硬编码出膛点（cell_cx+22 / cell_shot_y）
  5 紫  当前版里根茎被推到的实际位置（仅左面板）
  6 灰  烘焙画布的舞台原点 (0,0)（参考，不是格心）

左面板 = 当前移植版（内容中心对齐格心）
右面板 = 接入后（根茎对齐格心 + 发射点查表）

输出 work/plant_anchor_preview/<Char>_anchors.png
"""
import argparse
import functools
import json
import math
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent

CELL_W = 80.0
CELL_H = 98.0
PLANT_OFFSET = 50.0
OLD_MUZZLE_X = 22.0
OLD_MUZZLE_Y = (CELL_H - 6.0) - CELL_H * 0.42 - PLANT_OFFSET

FONT_PATH = 'C:/Windows/Fonts/msyh.ttc'
GREEN = (46, 204, 113)
RED = (231, 76, 60)
BLUE = (52, 152, 255)
ORANGE = (255, 165, 0)
PURPLE = (175, 90, 235)
GREY = (150, 160, 175)
WHITE = (245, 245, 245)
GRID = (120, 190, 120)
INK = (225, 232, 240)
DIM = (140, 152, 168)
BG = (24, 28, 36)
BG2 = (31, 37, 47)


def font(sz):
    try:
        return ImageFont.truetype(FONT_PATH, sz, index=0)
    except Exception:
        return ImageFont.load_default()


@functools.lru_cache(maxsize=1)
def _catalog_index():
    """一次性把所有烘焙批次 catalog.json 读进内存，避免全量生成时重复解析。"""
    idx = {}
    for p in list((ROOT / 'work').glob('**/catalog.json')) + \
             list((ROOT / 'assets-src').glob('**/source.json')):
        try:
            rows = json.loads(p.read_text(encoding='utf-8'))
        except Exception:
            continue
        if isinstance(rows, dict):
            rows = [rows]
        for e in rows:
            ch = e.get('character') or e.get('name')
            sb = e.get('source_bounds') or e.get('canvas')
            cell = e.get('cell')
            if not ch or not sb or not cell:
                continue
            idx.setdefault(ch, []).append((sb, cell, str(p)))
    return idx


@functools.lru_cache(maxsize=1)
def _canvas_source_index():
    """v162：入库的源画布副本 + 烘焙来源登记表，作为 catalog 匹配的兜底。

    work/**/catalog.json 是随时可清理的暂存区，且很多批次只登记了烘焙时的
    目标 cell（后来换页/缩放就对不上）。assets-src/plant_canvas_source.json
    是入库副本，fire/idle 两类都带完整的 [ox,oy,width,height] 和 cell；
    tools/plants_anim_sources.json 登记的批次补上剩余角色。
    """
    idx = {}
    src = ROOT / 'assets-src' / 'plant_canvas_source.json'
    if src.is_file():
        try:
            data = json.loads(src.read_text(encoding='utf-8'))
        except Exception:
            data = {}
        for kind in ('fire', 'idle'):
            for e in data.get(kind, []):
                ch = e.get('name') or e.get('character')
                sb = e.get('canvas') or e.get('source_bounds')
                cell = e.get('cell')
                if ch and sb and cell:
                    idx.setdefault(ch, []).append(
                        (sb, cell, 'plant_canvas_source.json:%s' % kind))
    try:
        import pvztool.animation.sources as registry
        for entry, rows in registry.catalogs():
            for e in rows:
                ch = e.get('character') or e.get('name')
                sb = e.get('canvas') or e.get('source_bounds')
                cell = e.get('cell')
                if ch and sb and cell:
                    idx.setdefault(ch, []).append(
                        (sb, cell, 'registry:%s' % entry.get('catalog')))
    except Exception:
        pass
    return idx


def _fallback_catalog_entry(char, cell_wh, canvas_h):
    """严格 cell 尺寸匹配失败时，用「源画布与页面帧等比缩放」挑正确批次。

    页面帧 (cw, ph) 与源画布 (w, h) 必须近似等比（|kx-ky|/max <= 6%），
    这一条能自动排掉 idle / attack 两种不同并集画布混用的记录
    （例：地刺西瓜投手 fire 画布 155x158 等比 0.91，idle 画布 131x112
    的 kx/ky 差 20% 会被拒）。canvas_h 再与尺寸表的画布高核对一次，
    双重保证不会拿错批次的 ox/oy。

    返回的 cell 用**实际页面帧尺寸**，让调用方的 k = cell[0]/width 天然正确。
    """
    cw, ph = float(cell_wh[0]), float(cell_wh[1])
    best = None
    for sb, cell, src in _canvas_source_index().get(char, []):
        w, h = float(sb[2]), float(sb[3])
        if w <= 0 or h <= 0:
            continue
        kx, ky = cw / w, ph / h
        if abs(kx - ky) / max(kx, ky) > 0.06:
            continue
        if canvas_h and abs(h - canvas_h) > 2.5:
            continue
        score = abs(cell[0] - cw) + abs(cell[1] - ph) + abs(kx - ky) * 200
        if best is None or score < best[0]:
            best = (score, sb, [cw, ph], 'fallback:' + str(src))
    return best


def load_catalog_entry(char, cell_wh, canvas_h=None):
    """在所有烘焙批次 catalog 里找与页面 cell 尺寸吻合的源画布记录。

    canvas / source_bounds 语义相同：[ox, oy, width, height]。
    第一优先仍是严格的 cell 尺寸匹配（v161 口径，保证既有 212 株零回归）；
    只有它失败才走 v162 的等比兜底，从入库画布副本找回源画布。
    """
    hits = []
    for sb, cell, src in _catalog_index().get(char, []):
        hits.append((abs(cell[0] - cell_wh[0]) + abs(cell[1] - cell_wh[1]),
                     sb, cell, src))
    hits.sort(key=lambda h: h[0])
    # cell 尺寸对不上就是另一个烘焙批次（典型：加农炮家族 128px 压过的
    # 旧页 vs 现在 1:1 的 195px 页），硬拿它的 source_bounds 会把 k 算错，
    # 进而得到上百单位的假锚点。宁可不修正，也不要把植物挪飞。
    if hits and hits[0][0] <= 6:
        return hits[0]
    return _fallback_catalog_entry(char, cell_wh, canvas_h)


def content_box(pages, cell_w):
    """逐帧 cell 内内容包围盒的并集（页面像素，不含帧偏移）。"""
    bx0 = by0 = 10 ** 9
    bx1 = by1 = -1
    for path in pages:
        im = Image.open(path).convert('RGBA')
        w, h = im.size
        for i in range(max(1, w // max(1, cell_w))):
            cell = im.crop((i * cell_w, 0, min(w, (i + 1) * cell_w), h))
            bb = cell.getbbox()
            if not bb:
                continue
            bx0 = min(bx0, bb[0]); by0 = min(by0, bb[1])
            bx1 = max(bx1, bb[2]); by1 = max(by1, bb[3])
    return None if bx0 > bx1 else (bx0, by0, bx1, by1)


def draw_num(d, x, y, color, num):
    r = 10
    d.ellipse([x - r - 2, y - r - 2, x + r + 2, y + r + 2], fill=(12, 14, 18))
    d.ellipse([x - r, y - r, x + r, y + r], outline=color, width=3)
    d.line([x - 15, y, x - 12, y], fill=color, width=2)
    d.line([x + 12, y, x + 15, y], fill=color, width=2)
    d.line([x, y - 15, x, y - 12], fill=color, width=2)
    d.line([x, y + 12, x, y + 15], fill=color, width=2)
    f = font(13)
    t = str(num)
    bb = d.textbbox((0, 0), t, font=f)
    d.text((x - (bb[2] - bb[0]) / 2, y - (bb[3] - bb[1]) / 2 - 2), t,
           font=f, fill=color)


def render_panel(T, title, subtitle, show_purple, info):
    """T = 植物 stage 坐标 -> 世界坐标的平移量。

    右面板 T = -cell_center_stage（格心对齐）；
    左面板 T = -content_center（内容中心对齐格心，即当前移植版）。
    """
    VIEW, S = 96.0, 4.0
    SZ = int(2 * VIEW * S)
    im = Image.new('RGB', (SZ, SZ), BG)
    d = ImageDraw.Draw(im)

    def PW(sx, sy):   # 世界/屏幕固定点
        return (int(round((sx + VIEW) * S)), int(round((sy + VIEW) * S)))

    def PP(sx, sy):   # 跟着植物走的 stage 点
        return PW(sx + T[0], sy + T[1])

    # 格子框（世界坐标，中心 = 原点）
    gx0, gy0 = PW(-CELL_W / 2, -PLANT_OFFSET)
    gx1, gy1 = PW(CELL_W / 2, CELL_H - PLANT_OFFSET)
    d.rectangle([gx0, gy0, gx1, gy1], fill=(30, 44, 34), outline=GRID, width=2)
    for k in (-1, 1):
        ax0 = PW(-CELL_W / 2 + k * CELL_W, -PLANT_OFFSET)[0]
        ax1 = PW(CELL_W / 2 + k * CELL_W, -PLANT_OFFSET)[0]
        d.line([ax0, gy0, ax0, gy1], fill=(58, 80, 60), width=1)
        d.line([ax1, gy0, ax1, gy1], fill=(58, 80, 60), width=1)

    # 植物：页面 cell 还原成源画布尺寸，按 stage (ox,oy) 贴
    plant = info['frame'].convert('RGBA')
    plant = plant.resize((int(round(info['width'] * S)),
                          int(round(info['height'] * S))), Image.LANCZOS)
    px, py = PP(info['ox'], info['oy'])
    im.paste(plant, (px, py), plant)
    d = ImageDraw.Draw(im)
    d.rectangle([px, py, px + plant.width, py + plant.height],
                outline=(70, 80, 95), width=1)

    # 格心十字
    cx, cy = PW(0, 0)
    d.line([cx, gy0, cx, gy1], fill=(40, 120, 75), width=1)
    d.line([gx0, cy, gx1, cy], fill=(40, 120, 75), width=1)

    pts = [
        (PW(0, 0), GREEN, 1),
        (PP(*info['content_center']), RED, 2),
        (PP(*info['muzzle']), BLUE, 3),
        (PW(OLD_MUZZLE_X, OLD_MUZZLE_Y), ORANGE, 4),
        (PP(0, 0), GREY, 6),
    ]
    if show_purple:
        pts.append((PP(*info['cell_center_stage']), PURPLE, 5))
        sx, sy = PP(*info['cell_center_stage'])
        d.line([cx, cy, sx, sy], fill=PURPLE, width=2)
        d.text((20, SZ - 34),
               '根茎漂移 %.1f 世界单位（水平）' % ((sx - cx) / S),
               font=font(15), fill=PURPLE)
    # 旧出膛点 -> 真实发射点 的错位线
    d.line([PW(OLD_MUZZLE_X, OLD_MUZZLE_Y)[0], PW(OLD_MUZZLE_X, OLD_MUZZLE_Y)[1],
            PP(*info['muzzle'])[0], PP(*info['muzzle'])[1]],
           fill=(255, 165, 0), width=1)
    for (x, y), c, n in pts:
        draw_num(d, x, y, c, n)

    d.rectangle([0, 0, SZ, 62], fill=BG2)
    d.text((18, 8), title, font=font(23), fill=WHITE)
    d.text((18, 38), subtitle, font=font(14), fill=DIM)
    return im


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('plants', nargs='*', default=['PlantCabbagepult'])
    ap.add_argument('--out', type=Path, default=ROOT / 'work' / 'plant_anchor_preview')
    args = ap.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)

    assets = ROOT / 'native/assets/game/plants_anim'
    muzzle_report = json.loads((ROOT / 'work/plant_muzzle_report.json').read_text(encoding='utf-8'))
    size_path = ROOT / 'work/plant_world_size_report.json'
    size_report = json.loads(size_path.read_text(encoding='utf-8')) if size_path.is_file() else {}
    anchor_path = ROOT / 'work/plant_anchor_report.json'
    anchor_report = json.loads(anchor_path.read_text(encoding='utf-8')) if anchor_path.is_file() else {}

    for plant in args.plants:
        cn = plant[5:] if plant.startswith('Plant') else plant
        directory = assets / cn
        pages = sorted(directory.glob('Idle__part*.png')) if directory.is_dir() else []
        if not pages:
            print('跳过 %s：无 Idle 页' % cn)
            continue
        page_w, page_h = Image.open(pages[0]).size
        cell_w_page = page_w // 4
        canvas_h = (size_report.get(plant) or {}).get('canvas_h')
        entry = load_catalog_entry(cn, (cell_w_page, page_h), canvas_h)
        if entry is None:
            print('跳过 %s：catalog 无源画布记录（页面 cell %s）' % (cn, (cell_w_page, page_h)))
            continue
        _, sb, cell, src = entry
        ox, oy, width, height = [float(v) for v in sb]
        k = cell[0] / width
        box = content_box(pages, cell_w_page)
        if box is None:
            print('跳过 %s：空页' % cn)
            continue
        bx0, by0, bx1, by1 = box
        ccx = ox + ((bx0 + bx1) * 0.5) / k
        ccy = oy + ((by0 + by1) * 0.5) / k
        rep = muzzle_report.get(plant, {})
        # V162C：report 的 muzzle 已是「相对格心」成品值；muzzle_stage 是
        # 画布 stage 原值，画在烘焙帧上必须用后者，否则蓝点会整体偏 -offset。
        muzzle = tuple(rep.get('muzzle', [0.0, 0.0]))
        muzzle_stage = tuple(rep.get('muzzle_stage', muzzle))
        # v162：格心优先取锚点表里的逐株真实值。没有发射点的植物在
        # muzzle report 里查不到 offset，旧版一律回退 [-40,-40]，但
        # 生成器会逐株从 pck 读 sprite.offset（如大蒜大嘴花是 [-30,-45]），
        # 两者不一致会让诊断图上的绿点画错位置。
        arep = anchor_report.get(plant, {})
        if arep.get('cell_center_stage'):
            ccs = (float(arep['cell_center_stage'][0]),
                   float(arep['cell_center_stage'][1]))
            off = arep.get('offset') or [-ccs[0], -ccs[1]]
        else:
            off = rep.get('offset') or [-40.0, -40.0]
            ccs = (-float(off[0]), -float(off[1]))

        info = {
            'frame': Image.open(pages[0]).convert('RGBA').crop((0, 0, cell_w_page, page_h)),
            'ox': ox, 'oy': oy, 'width': width, 'height': height,
            'content_center': (ccx, ccy), 'muzzle': muzzle_stage,
            'cell_center_stage': ccs,
        }
        left = render_panel((-ccx, -ccy),
                            '当前移植版：内容包围盒居中',
                            '根茎被推偏；子弹从固定点冒出，与投掷手错位',
                            True, info)
        right = render_panel((-ccs[0], -ccs[1]),
                             '接入后：根茎锚点居中 + 发射点查表',
                             '舞台 (-offset) 对齐格心；子弹从 Marker2D 出膛',
                             False, info)

        W, H = left.width * 2 + 24, left.height + 236
        out = Image.new('RGB', (W, H), (14, 17, 22))
        out.paste(left, (0, 0))
        out.paste(right, (left.width + 24, 0))
        d = ImageDraw.Draw(out)
        y0 = left.height + 12
        d.text((20, y0), '%s（%s）渲染锚点诊断' % (cn, rep.get('cn', '')),
               font=font(21), fill=WHITE)
        legend = [
            (GREEN, '1  格子中心 / 根茎锚点 = 世界 (0,0) = 舞台 (%.0f, %.0f)' % ccs),
            (RED, '2  内容包围盒中心  stage (%.1f, %.1f) —— 当前对齐基准' % (ccx, ccy)),
            (BLUE, '3  Marker2D 发射点  相对格心 (%.1f, %.1f) —— 真值' % muzzle),
            (ORANGE, '4  当前硬编码出膛点  (%.0f, %.0f) = cell_cx+22 / cell_shot_y' %
             (OLD_MUZZLE_X, OLD_MUZZLE_Y)),
            (PURPLE, '5  当前版根茎实际落点  (%.1f, %.1f)' %
             (ccs[0] - ccx, ccs[1] - ccy)),
            (GREY, '6  烘焙画布 stage (0,0) —— 不是格心，两者差 -offset'),
        ]
        for i, (c, t) in enumerate(legend):
            x = 20 + (i // 3) * (W // 2)
            y = y0 + 34 + (i % 3) * 27
            d.ellipse([x, y + 2, x + 13, y + 15], outline=c, width=3)
            d.text((x + 22, y - 1), t, font=font(14), fill=INK)
        summary = (
            'source_bounds=[%s]  cell=%s  k=%.3f  '
            '当前水平漂移 %.1f 世界单位 | '
            '发射点相对格心 (%.1f, %.1f)；画布 stage (%.1f, %.1f)，补 offset (%.0f, %.0f)' %
            (','.join('%g' % v for v in sb), str(cell), k, ccs[0] - ccx,
             muzzle[0], muzzle[1], muzzle_stage[0], muzzle_stage[1],
             muzzle[0] - muzzle_stage[0], muzzle[1] - muzzle_stage[1]))
        d.text((20, y0 + 132), summary, font=font(14), fill=DIM)
        note = ('发射点按父子链换算：followSlotId 补 sprite.offset；Head / 纯父链不补'
                '（child_transform 已抵消 parent visual offset）；绘制锚点仍按舞台 -offset 对齐格心')
        d.text((20, y0 + 158), note, font=font(13), fill=(110, 122, 138))
        d.text((20, y0 + 182), '数据来源：%s' % src, font=font(12), fill=(95, 105, 120))

        path = args.out / ('%s_anchors.png' % cn)
        out.save(path)
        print('%s -> %s' % (cn, path))
        print('   cell_center_stage=%s content_center=(%.1f,%.1f) drift=(%.1f,%.1f) '
              'muzzle_relative=(%.1f,%.1f)' %
              (ccs, ccx, ccy, ccs[0] - ccx, ccs[1] - ccy,
               muzzle[0], muzzle[1]))


if __name__ == '__main__':
    sys.exit(main())
