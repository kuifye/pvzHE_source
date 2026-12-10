#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v226：三叶大嘴花（PlantChomperBlow）「吃 / 吸 / 吞咽」动作页宽画布重烘。

问题
----
v193c 的 `bake_plant_state_clips.py` 有一条核心不变量：**所有补烘页与正式
Idle 页共用完全相同的画布**（`(-15,-17,112,108)`，即 112x108），这样
`plant_sprite.c` 用 `height / tex_height` 归一化时不用动 world_size / anchor
两张表。这对状态替代页（Chew）是对的，但对一次性动作页是错的：

  三叶大嘴花咬合时上颚向上顶、吸尘器向右伸、吞咽时整个头右移，
  源场景里这些帧的图层会远远越出 Idle 画布。按 Idle 画布光栅化 =
  把伸出去的部分硬切掉，实机看到的就是「吃的时候动画短暂出框 / 没渲染完整」。

修法
----
**只**给两条一次性动作页（Attack=BiteChain、Swallow）换宽画布；Idle 与状态
替代页 Chew 一字不动（它们的内容本来就在旧画布内）。宽画布动作页由
`native/src/animation/plant_wide_canvas.h` 的几何补偿表在绘制时还原：
scale 改用旧画布高 108 作基准、cx 补 (R-L)/2、top 上移 T，
因此 Idle 与动作页的像素坐标系完全重合，world_size / anchor 两表无需改动。

画布参数**不硬编码**：先用全图层 slice bbox 求逻辑画布（保证装得下所有切片），
在该画布上渲染全部目标帧求 alpha>=8 的严格并集，四边各留 2px 安全边距。
产物写进 `<out>/wide_canvas.json`，由
`tools/check_v226_chomper_wide_canvas.py` 与 C 头文件逐项对账。

门禁（任一不过即拒绝 --write）
-----------------------------
1. 宽画布裁回旧画布区域，与旧画布渲染**逐帧逐像素一致**（证明无偏移、无重采样）；
2. 宽画布内所有目标帧的 alpha 并集离四边 >= 2px（证明没有再被裁）；
3. 旧画布外确实存在非透明像素（证明确实补回了内容，不是空跑）；
4. 单帧宽 x4 <= 2048、页高 <= 2048（package_data.py 的硬限制）。

用法（需要 Pillow；pck 走 pvztool.paths.default_pck()）
-------------------------------------------------------
  python tools/rebake_chomper_wide_canvas.py --out work/chomper-wide-v226
  # 验收 work/chomper-wide-v226/ 下的样张与 wide_canvas.json 后再写正式资源：
  python tools/rebake_chomper_wide_canvas.py --out work/chomper-wide-v226 --write

重建链位置：必须跟在 `bake_plant_state_clips.py --group all --install` **之后**，
否则它产出的 112x108 页会把本次宽画布页覆盖回去。
"""
import argparse
import json
import math
import shutil
import sys
from pathlib import Path

from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT / 'tools') not in sys.path:
    sys.path.insert(0, str(ROOT / 'tools'))

from pvztool.animation import anime_extract as ax          # noqa: E402
from pvztool.animation import plant_char_alias             # noqa: E402
from pvztool.paths import default_pck                     # noqa: E402

ASSETS = ROOT / 'native/assets/game/plants_anim'
CHAR = 'ChomperBlow'
# 正式 Idle 页的画布（v193c 记录值），也是旧动作页的画布。
OLD_CANVAS = (-15, -17, 112, 108)
OLD_W, OLD_H = 112, 108
# 一次性动作页：BiteStart[25..38] + BiteLoop[39..44] + BiteEnd[45..55] = BiteChain[31]
# Swallow[72..99] = 28 帧，第 15 帧（源 86）挂 blow 事件。
WIDE_CLIPS = {'BiteChain': (25, 55), 'Swallow': (72, 99)}
MARGIN = 2


def union_bbox(props, rects, pages, skip, lo, hi):
    """全图层 slice 的逻辑包围盒（照抄 bake_plant_state_clips.py 口径）。"""
    boxes = [ax.slice_bbox(props, f, rects, pages, skip, drop_layers=set())
             for f in range(lo, hi + 1)]
    boxes = [b for b in boxes if b[0] < 1e17]
    if not boxes:
        raise ValueError('no slices in target frames')
    ox = math.floor(min(b[0] for b in boxes)) - 1
    oy = math.floor(min(b[1] for b in boxes)) - 1
    w = math.ceil(max(b[2] for b in boxes)) - ox + 1
    h = math.ceil(max(b[3] for b in boxes)) - oy + 1
    if w > 1024 or h > 1024:
        raise ValueError('oversized logical canvas %dx%d' % (w, h))
    return (ox, oy, w, h)


def alpha_bbox(im, threshold=8):
    m = im.split()[3].point(lambda v, t=threshold: 255 if v >= t else 0)
    return m.getbbox()


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--pck', default=str(default_pck()))
    ap.add_argument('--out', type=Path, required=True)
    ap.add_argument('--write', action='store_true',
                    help='把试跑产物写入正式资源（先把旧页备份到 <out>/backup/）')
    args = ap.parse_args()
    out = args.out
    out.mkdir(parents=True, exist_ok=True)

    pck = ax.Pck(args.pck)
    atlas = ax.Atlas(pck.read(pck.find(ax.DEFAULT_ATLAS)))
    manifest = ax.GlobalAtlasManifest(
        pck.read(pck.find(ax.DEFAULT_MANIFEST)).decode('utf-8', 'replace'))
    props = ax.parse_res(pck.read(
        ax.find_char_res(pck, plant_char_alias.resolve(CHAR))))
    clips = ax.get_clips(props)
    for name, (lo, hi) in WIDE_CLIPS.items():
        if name == 'BiteChain':
            expect = (clips['BiteStart'][0], clips['BiteEnd'][1])
        else:
            expect = clips[name]
        if (lo, hi) != expect:
            raise SystemExit('%s frame range drift: script %s vs pck %s'
                             % (name, (lo, hi), expect))
    _r, _l, rects, pages = manifest.resolve(props['animeFile'])
    skip = ax.detect_fill_media(atlas, rects, pages)

    def raster(frame, canvas):
        return ax.raster_frame(props, atlas, frame, rects, pages,
                               *[int(v) for v in canvas], skip,
                               drop_layers=set()).convert('RGBA')

    all_frames = [f for lo, hi in WIDE_CLIPS.values() for f in range(lo, hi + 1)]
    logical = union_bbox(props, rects, pages, skip,
                         min(all_frames), max(all_frames))
    # 1) 逻辑画布上求严格 alpha 并集
    mnx, mny, mxx, mxy = 10 ** 9, 10 ** 9, -1, -1
    for f in all_frames:
        bb = alpha_bbox(raster(f, logical))
        if bb:
            mnx, mny = min(mnx, bb[0]), min(mny, bb[1])
            mxx, mxy = max(mxx, bb[2]), max(mxy, bb[3])
    if mxx < 0:
        raise SystemExit('all target frames are empty')
    # 2) 四边留 MARGIN，得到宽画布（源场景坐标）
    wide_ox = logical[0] + mnx - MARGIN
    wide_oy = logical[1] + mny - MARGIN
    wide_w = (mxx + MARGIN) - (mnx - MARGIN)
    wide_h = (mxy + MARGIN) - (mny - MARGIN)
    wide = (wide_ox, wide_oy, wide_w, wide_h)
    L = OLD_CANVAS[0] - wide_ox
    T = OLD_CANVAS[1] - wide_oy
    R = (wide_ox + wide_w) - (OLD_CANVAS[0] + OLD_W)
    B = (wide_oy + wide_h) - (OLD_CANVAS[1] + OLD_H)
    assert OLD_W + L + R == wide_w and OLD_H + T + B == wide_h
    assert min(L, T, R, B) >= 0, 'wide canvas must be a superset of the old one'

    # 3) 门禁 4：分页 2048 限制
    if wide_w * 4 > 2048 or wide_h > 2048:
        raise SystemExit('page exceeds 2048: %dx%d' % (wide_w * 4, wide_h))

    # 4) 逐帧像素门禁 + 溢出统计
    checks = {'identical': 0, 'outside_px': 0, 'total_px': 0,
              'fully_inside': 0, 'frames': 0}
    for f in all_frames:
        old = raster(f, OLD_CANVAS)
        new = raster(f, wide)
        if ImageChops.difference(old, new.crop((L, T, L + OLD_W, T + OLD_H))).getbbox() is None:
            checks['identical'] += 1
        bb = alpha_bbox(new)
        if bb and bb[0] >= MARGIN and bb[1] >= MARGIN \
                and bb[2] <= wide_w - MARGIN and bb[3] <= wide_h - MARGIN:
            checks['fully_inside'] += 1
        m = new.split()[3].point(lambda v: 255 if v >= 8 else 0)
        hist = m.histogram()
        total = sum(hist[255:])
        inside = sum(m.crop((L, T, L + OLD_W, T + OLD_H)).histogram()[255:])
        checks['outside_px'] += total - inside
        checks['total_px'] += total
        checks['frames'] += 1
    gate = [
        ('old-region pixel-identical on every frame',
         checks['identical'] == checks['frames']),
        ('no frame touches wide-canvas edge',
         checks['fully_inside'] == checks['frames']),
        ('content restored outside old canvas', checks['outside_px'] > 0),
    ]
    for label, ok in gate:
        print('%-46s %s' % (label, 'PASS' if ok else 'FAIL'), flush=True)
    if not all(ok for _, ok in gate):
        raise SystemExit('gate failed, refusing to write')

    # 5) 落盘（4 帧一页，命名与运行时 png_sprite_page 一致）
    stage = out / 'plants_anim' / CHAR
    stage.mkdir(parents=True, exist_ok=True)
    manifest_out = {}
    for name, (lo, hi) in WIDE_CLIPS.items():
        n = hi - lo + 1
        made = []
        for first in range(0, n, 4):
            fs = [raster(lo + first + i, wide)
                  for i in range(min(4, n - first))]
            p = stage / ('%s__part%03d.png' % (name, first // 4))
            ax.make_strip(fs).save(p)
            made.append(p.name)
        manifest_out[name] = {'frames': n, 'pages': made}
        print('%-12s %2d frames -> %d pages (%dx%d per frame)'
              % (name, n, len(made), wide_w, wide_h), flush=True)

    info = {
        'character': CHAR,
        'old_canvas': list(OLD_CANVAS),
        'logical_canvas': list(logical),
        'wide_canvas': list(wide),
        'wide_w': wide_w, 'wide_h': wide_h,
        'base_h': OLD_H,
        'pad_l': L, 'pad_t': T, 'pad_r': R, 'pad_b': B,
        'margin': MARGIN,
        'clips': manifest_out,
        'gate': {k: v for k, v in checks.items()},
        'source_pck': str(args.pck),
    }
    (out / 'wide_canvas.json').write_text(
        json.dumps(info, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print('wide_canvas.json: L=%d T=%d R=%d B=%d, canvas %dx%d'
          % (L, T, R, B, wide_w, wide_h), flush=True)

    if not args.write:
        print('trial bake only (no --write); review %s' % stage, flush=True)
        return
    backup = out / 'backup' / CHAR
    backup.mkdir(parents=True, exist_ok=True)
    installed = 0
    for name in WIDE_CLIPS:
        for p in sorted(stage.glob('%s__part*.png' % name)):
            dst = ASSETS / CHAR / p.name
            if dst.is_file() and not (backup / p.name).exists():
                shutil.copy2(dst, backup / p.name)
            shutil.copy2(p, dst)
            installed += 1
    print('installed %d pages -> %s (backup %s)'
          % (installed, ASSETS / CHAR, backup), flush=True)


if __name__ == '__main__':
    main()
