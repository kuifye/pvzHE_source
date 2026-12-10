#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_plant_anchor.py — 生成「根茎锚点 + 出膛点」合成表（全量植物）。

两次「丢失」都在烘焙阶段发生，且共用同一套坐标链：

  bake_plant_batch.py:73  ox,oy = 整段动画并集包围盒左上角（舞台坐标）
  raster_frame(ox,oy,...)  舞台 (sx,sy) -> 画布 (sx-ox, sy-oy)
  导出 PNG 后 ox/oy 丢失 -> 移植版只能拿「内容中心」对齐格子中心

  AdobeAnimateSlot.cs:624  slot.Transform = layer_pose.Translated(sprite.offset)
  FireComponent.cs:3041    muzzle = GetLogicalGlobalPosition(Marker2D)
  => 「绘制用的烘焙画布」里格心 = -sprite.offset（多数 (40,40)）

⚠️ 两条链只在「绘制锚点」上共用坐标，发射点是两套父子链：
  followSlotId            -> 运行时含 sprite.offset，合成表要加 offset
  followParentSprite..    -> child_transform 已抵消，合成表不再加 offset
  这一步已在 gen_plant_muzzle.py 逐株完成（report 的 offset_applied），
  本脚本拿到的 muzzle 就是「相对格子中心」，**不要再加一次**。
  v162 曾对所有株统一 +sprite.offset，把豌豆系 (+30,-16) 错算成 (-10,-56)。

因此每株植物需要两个量（都是相对格子中心的世界单位，1 美术像素=1 世界单位）：

  anchor_dx = 内容中心_stage_x - 格心_stage_x
      当前 plant_visual_pose 的 px = grid_plant_cx + S(dx) 让「内容中心」
      对齐格心；加上 S(anchor_dx) 后改为让「格心_stage」对齐格心。
      只修水平 —— 垂直的 cell_bottom / pad 口径牵动 floating_offset 等
      一堆既有补偿，单独接入风险大于收益（见 docs/植物锚点与发射点-v161.md）。

  muzzle_x/y = work/plant_muzzle_report.json 的 muzzle
      已经是「相对格子中心」的成品值。gen_plant_muzzle.py 按父子链
      （followSlotId / followParentSpriteLayerId / 纯父链）分别决定是否
      补 sprite.offset，本脚本不再做任何坐标换算。

输出 native/src/battle/plant_anchor_catalog.h（含 plant_anchor_of 查询函数）
     work/plant_anchor_report.json

用法： python tools/gen_plant_anchor.py
"""
import argparse
import json
import re
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import anime_extract as a          # noqa: E402
from pvztool.paths import default_pck                    # noqa: E402
from gen_plant_muzzle import find_sprite_scene_offset     # noqa: E402
from gen_plant_world_size import plant_rows              # noqa: E402
from render_plant_anchors import load_catalog_entry, content_box  # noqa: E402

DEFAULT_OFFSET = (-40.0, -40.0)
ANCHOR_DX_LIMIT = 35.0   # 超过这个量级视为多格/压缩画布的误匹配，不修正


def load_muzzles(path):
    """PlantXxx -> (muzzle_x, muzzle_y, offset_x, offset_y)

    muzzle_x/y 已是「相对格子中心」的成品值；offset 只用于绘制锚点的
    cell_center_stage 兜底，不再参与发射点换算。
    """
    data = json.loads(path.read_text(encoding='utf-8'))
    out = {}
    for plant, v in data.items():
        mz = v.get('muzzle')
        if not mz:
            continue
        off = v.get('offset') or list(DEFAULT_OFFSET)
        out[plant] = (float(mz[0]), float(mz[1]), float(off[0]), float(off[1]))
    return out


def load_world_h(path):
    """PlantXxx -> (world_h, canvas_h)，均来自原生尺寸表（世界单位）。"""
    if not path.is_file():
        return {}
    data = json.loads(path.read_text(encoding='utf-8'))
    return {k: (float(v.get('world_h') or 0.0),
                float(v.get('canvas_h') or 0.0)) for k, v in data.items()}


def load_multicolumn(path):
    """横向占 2 格以上的 saveName 集合（td_plant_extend_grid.h）。

    这些植物走 grid_plant_cx(span) 的另一套居中，水平锚点修正会把整个
    炮身挪出格子；battle_plants.c 的出膛点也只对 span==1 查表。
    """
    if not path.is_file():
        return set()
    src = path.read_text(encoding='utf-8')
    return {m.group(1) for m in re.finditer(
        r'\{\s*"(Plant[A-Za-z0-9_]+)"\s*,\s*([1-9][0-9]*)\s*,\s*0\s*\}', src)}


def page_info(char, assets, canvas_h=0.0):
    """返回 (content_center_stage_xy, source_bounds, cell, k, src, fallback) 或 None。"""
    d = assets / char
    pages = sorted(d.glob('Idle__part*.png')) if d.is_dir() else []
    if not pages:
        return None
    page_w, page_h = Image.open(pages[0]).size
    cell_w_page = page_w // 4
    # v162：严格 catalog 匹配优先；失败时由 render_plant_anchors 用入库的
    # 源画布副本做等比兜底，找回 work/ 里被清理或换页后对不上的源画布。
    entry = load_catalog_entry(char, (cell_w_page, page_h), canvas_h or None)
    if entry is None:
        return None
    _, sb, cell, src = entry
    ox, oy, width, height = [float(v) for v in sb]
    k = cell[0] / width if width else 1.0
    box = content_box(pages, cell_w_page)
    if box is None:
        return None
    bx0, by0, bx1, by1 = box
    ccx = ox + ((bx0 + bx1) * 0.5) / k
    ccy = oy + ((by0 + by1) * 0.5) / k
    return (ccx, ccy), sb, cell, k, str(src), str(src).startswith('fallback:')


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--out', type=Path,
                    default=ROOT / 'native/src/battle/plant_anchor_catalog.h')
    ap.add_argument('--report', type=Path, default=ROOT / 'work/plant_anchor_report.json')
    ap.add_argument('--muzzle-report', type=Path,
                    default=ROOT / 'work/plant_muzzle_report.json')
    ap.add_argument('--assets', type=Path, default=ROOT / 'native/assets/game/plants_anim')
    args = ap.parse_args()

    muzzles = load_muzzles(args.muzzle_report)
    world_h = load_world_h(ROOT / 'work/plant_world_size_report.json')
    multi = load_multicolumn(ROOT / 'native/src/orig/td_plant_extend_grid.h')
    pck = a.Pck(default_pck())

    rows, report = [], {}
    for plant, cn in plant_rows():
        char = cn  # 中文名另说；这里只需要内部名
        # 内部名 = plant 去掉 Plant 前缀（td_plant.h 第一列）
        char = plant[5:] if plant.startswith('Plant') else plant
        wh, canvas_h = world_h.get(plant, (0.0, 0.0))
        pi = page_info(char, args.assets, canvas_h)
        mz = muzzles.get(plant)
        off = (mz[2], mz[3]) if mz else None
        if off is None:
            off = find_sprite_scene_offset(pck, char) or DEFAULT_OFFSET
        ccs = (-float(off[0]), -float(off[1]))
        if pi is not None:
            cc, sb, cell, k, src, fallback = pi
            # stage 单位 -> 屏幕的换算：draw_plant_at 的 sc = S(world_h)/ah，
            # 页面像素 -> stage 是 1/k，ah = source_height*k，
            # 所以 1 stage 单位 = world_h/source_height 世界单位。
            # 不能直接用 stage 差值当世界单位，否则高画布植物会被过度修正。
            height = float(sb[3]) or 1.0
            q = (wh / height) if wh > 0 else 1.0
            anchor_dx = (cc[0] - ccs[0]) * q
            anchor_dy = (cc[1] - ccs[1]) * q
            # 多格植物（加农炮 / 热狗 / 大南瓜）走 grid_plant_cx(span) 的
            # 另一套居中，且大画布被整体压过 128；锚点算出来会到几十上百
            # 单位。这类一律不修正，避免把整个两格植物挪出格子。
            outlier = abs(anchor_dx) > ANCHOR_DX_LIMIT
            if outlier:
                anchor_dx = anchor_dy = 0.0
            if plant in multi:
                # 两格植物（加农炮 / 热狗 / 大南瓜）不参与水平修正：
                # 它们由 grid_plant_cx(span) 居中，挪 15 世界单位会把炮身推出格子。
                anchor_dx = anchor_dy = 0.0
        else:
            cc, sb, cell, k, src, fallback = None, None, None, 1.0, None, False
            anchor_dx = anchor_dy = 0.0
            outlier = False
        # 有发射点才写非 0；其余植物只做根茎锚点修正
        mx = my = 0.0
        has_muzzle = 0
        if mz is not None:
            # muzzle 已是相对格心，勿再加 off（v162 的射手偏移 bug）
            mx = mz[0]
            my = mz[1]
            has_muzzle = 1
        rows.append((plant, cn, anchor_dx, anchor_dy, mx, my, has_muzzle))
        report[plant] = {
            'cn': cn, 'char': char, 'anchor_dx': round(anchor_dx, 3),
            'anchor_dy': round(anchor_dy, 3), 'content_center': cc,
            'cell_center_stage': list(ccs), 'offset': list(off),
            'muzzle_relative': [round(mx, 3), round(my, 3)] if has_muzzle else None,
            'source_bounds': sb, 'cell': cell, 'k': round(k, 4),
            'has_page': pi is not None, 'has_muzzle': bool(has_muzzle),
            'catalog': src, 'catalog_fallback': fallback,
            'anchor_outlier': outlier, 'multi_col': plant in multi,
        }

    L = []
    A = L.append
    A('/* 自动生成，勿手改 —— tools/gen_plant_anchor.py')
    A(' *')
    A(' * 每株植物的「根茎锚点修正」与「弹丸出膛点」，单位均为世界单位')
    A(' *（1 美术像素 = 1 世界单位），x 向右 / y 向下为正。')
    A(' *')
    A(' * anchor_dx : 加到 plant_visual_pose() 的 px 上，把「内容包围盒中心」')
    A(' *             对齐格子中心改为让「舞台 -sprite.offset」对齐格子中心。')
    A(' *             依据 AdobeAnimateSlot.cs:624 的 Translated(sprite.offset)。')
    A(' *             垂直方向暂不接入（cell_bottom / pad / floating_offset 的')
    A(' *             既有补偿链需要单独一轮验证），anchor_dy 仅留数据。')
    A(' * muzzle_x/y: 相对格子中心的出膛点，直接来自')
    A(' *             work/plant_muzzle_report.json 的 muzzle（gen_plant_muzzle.py')
    A(' *             已按 followSlotId / Head / 纯父链逐株决定是否补 offset，')
    A(' *             本表不再换算；report 的 offset_applied 可追溯）。')
    A(' * has_muzzle: 0 表示这株植物没有 FireComponent 发射点，C 侧应回退到')
    A(' *             原来的 grid_plant_muzzle_x / cell_shot_y，不要用 (0,0)。')
    A(' */')
    A('#ifndef PLANT_ANCHOR_CATALOG_H')
    A('#define PLANT_ANCHOR_CATALOG_H')
    A('#include <string.h>')
    A('')
    A('/* 关掉即可整体回退到 v160 的「内容中心对齐 + 固定 ±22px 出膛」。 */')
    A('#ifndef PLANT_ROOT_ANCHOR_ENABLE')
    A('#define PLANT_ROOT_ANCHOR_ENABLE 1')
    A('#endif')
    A('')
    A('typedef struct {')
    A('\tconst char *name;')
    A('\tfloat anchor_dx;   /* 根茎锚点水平修正（世界单位） */')
    A('\tfloat anchor_dy;   /* 根茎锚点垂直修正（暂未接入，仅留数据） */')
    A('\tfloat muzzle_x;    /* 出膛点相对格子中心 x */')
    A('\tfloat muzzle_y;    /* 出膛点相对格子中心 y（+ 向下） */')
    A('\tunsigned char has_muzzle;')
    A('} PlantAnchor;')
    A('')
    A('static const PlantAnchor PLANT_ANCHORS[] = {')
    for plant, cn, adx, ady, mx, my, hm in rows:
        A('\t{ "%s", %8.3ff, %8.3ff, %8.3ff, %8.3ff, %d }, /* %s */'
          % (plant, adx, ady, mx, my, hm, cn))
    A('};')
    A('')
    A('#define PLANT_ANCHOR_COUNT ((int)(sizeof(PLANT_ANCHORS)/sizeof(PLANT_ANCHORS[0])))')
    A('')
    A('static inline const PlantAnchor *plant_anchor_of(const char *name) {')
    A('\tif (!name) return 0;')
    A('\tfor (int i = 0; i < PLANT_ANCHOR_COUNT; ++i)')
    A('\t\tif (!strcmp(PLANT_ANCHORS[i].name, name)) return &PLANT_ANCHORS[i];')
    A('\treturn 0;')
    A('}')
    A('')
    A('#endif /* PLANT_ANCHOR_CATALOG_H */')
    args.out.write_text('\n'.join(L) + '\n', encoding='utf-8')
    args.report.write_text(json.dumps(report, ensure_ascii=False, indent=1), encoding='utf-8')

    n_anchor = sum(1 for r in rows if abs(r[2]) > 0.5)
    n_muzzle = sum(1 for r in rows if r[6])
    n_page = sum(1 for v in report.values() if v['has_page'])
    n_fallback = sum(1 for v in report.values() if v.get('catalog_fallback'))
    print('植物 %d 株；有源画布 %d（其中等比兜底 %d），锚点修正 |dx|>0.5 的 %d，有发射点 %d'
          % (len(rows), n_page, n_fallback, n_anchor, n_muzzle))
    print('-> %s' % args.out)
    print('-> %s' % args.report)
    return 0


if __name__ == '__main__':
    sys.exit(main())
