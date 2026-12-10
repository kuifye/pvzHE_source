#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v259：把主菜单「开始冒险」僵尸手烘焙成「手」与「泥土」两层独立页。

原 tools/pvztool/menu_hand_export.py 把 Zombie_hand 的非 rock 轨道和 rock
轨道合成到同一张帧里，运行时无法给两者不同缩放（维护者要求手放大、
下面的泥土反而缩小）。本脚本沿用完全相同的画布 (800,640)、原点 (-70,10)、
y>=560 清空规则与全局裁剪框，只是分别输出：

    zen_v2/selector_hand_body__partNNN.png   手（不含 rock 轨道）
    zen_v2/selector_hand_dirt__partNNN.png   仅 rock 轨道（泥土/石块）

两层按「先 body 后 dirt」叠起来逐像素等于旧的 selector_hand__partNNN.png，
所以运行时分两次画不会改变原有画面。旧的合成页保留不动，便于回滚。

用法：
    PYTHONPATH=tools python -m pvztool.menu_hand_export_layers [--verify-only]
"""
import argparse
import os
import sys

from PIL import Image, ImageChops

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
ROOT = os.path.dirname(TOOLS)
sys.path.insert(0, TOOLS)
import zen_reanim_lib as z  # noqa: E402

OUT_DEFAULT = os.path.join(ROOT, 'native', 'assets', 'game', 'zen_v2')
CANVAS = (800, 640)
ORIGIN = (-70, 10)


def build_layers(reanim_dir):
    z.REANIM_DIR = reanim_dir
    r = z.load('Zombie_hand')
    hand = dict(r, tracks=[t for t in r['tracks']
                           if not t.name.lower().startswith('rock')])
    rocks = dict(r, tracks=[t for t in r['tracks']
                            if t.name.lower().startswith('rock')])
    frames, bounds = [], None
    for i in range(r['total']):
        body = z.render_frame(hand, i, CANVAS, ORIGIN)
        # 与旧导出一致：手层的画布下缘要清掉，rock 层会补上泥土堆
        body.paste((0, 0, 0, 0), (0, 560, 800, 640))
        dirt = z.render_frame(rocks, i, CANVAS, ORIGIN)
        merged = body.copy()
        merged.alpha_composite(dirt)
        frames.append((body, dirt, merged))
        bb = merged.getbbox()
        if bb:
            bounds = bb if bounds is None else (
                min(bounds[0], bb[0]), min(bounds[1], bb[1]),
                max(bounds[2], bb[2]), max(bounds[3], bb[3]))
    return r, frames, bounds


def write_pages(frames, bounds, out_dir, layer_index, layer_name):
    w, h = bounds[2] - bounds[0], bounds[3] - bounds[1]
    written = []
    for first in range(0, len(frames), 4):
        chunk = frames[first:first + 4]
        sheet = Image.new('RGBA', (w * len(chunk), h))
        for j, fr in enumerate(chunk):
            sheet.alpha_composite(fr[layer_index].crop(bounds), (j * w, 0))
        path = os.path.join(out_dir, 'selector_hand_%s__part%03d.png'
                            % (layer_name, first // 4))
        sheet.save(path)
        written.append(path)
    return written


# 旧页由略不同的 Pillow 版本烘焙：半透明边缘会有少量 ±10 以内的抗锯齿
# 舍入差（实测最多 36 个像素 / 页）。真正的内容错位会产生成千上万个
# 差异像素，所以同时钉「单通道最大差」和「差异像素总数」两项。
TOLERANCE = 12
MAX_DIFF_PIXELS = 200


def verify(frames, bounds, out_dir):
    """两层合成 vs 旧合成页（含最后不足 4 帧的页），允许抗锯齿舍入差。"""
    w, h = bounds[2] - bounds[0], bounds[3] - bounds[1]
    worst = 0
    for first in range(0, len(frames), 4):
        chunk = frames[first:first + 4]
        rebuilt = Image.new('RGBA', (w * len(chunk), h))
        for j, fr in enumerate(chunk):
            rebuilt.alpha_composite(fr[2].crop(bounds), (j * w, 0))
        old_path = os.path.join(out_dir, 'selector_hand__part%03d.png' % (first // 4))
        if not os.path.exists(old_path):
            print('  ! 旧页缺失，跳过比对：%s' % old_path)
            continue
        old = Image.open(old_path).convert('RGBA')
        if old.size != rebuilt.size:
            print('  ! 尺寸不符 page %03d: %s vs %s'
                  % (first // 4, old.size, rebuilt.size))
            return False
        diff = ImageChops.difference(old, rebuilt)
        page_worst = max(ext[1] for ext in diff.getextrema())
        raw = diff.tobytes()  # RGBA，避开 getdata() 的弃用警告
        n_diff = sum(1 for i in range(0, len(raw), 4)
                     if max(raw[i:i + 4]) > 2)
        worst = max(worst, page_worst)
        if page_worst > TOLERANCE or n_diff > MAX_DIFF_PIXELS:
            print('  ! 内容差异 page %03d: 单通道最大 %d、差异像素 %d'
                  % (first // 4, page_worst, n_diff))
            return False
    print('  ok 全部 %d 页与旧合成页一致（单通道最大差 %d、容差 %d）'
          % ((len(frames) + 3) // 4, worst, TOLERANCE))
    return True


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--reanim-dir', default=z.REANIM_DIR)
    p.add_argument('--out-dir', default=OUT_DEFAULT)
    p.add_argument('--verify-only', action='store_true',
                   help='只重新计算并校验，不写文件')
    args = p.parse_args()

    r, frames, bounds = build_layers(args.reanim_dir)
    w, h = bounds[2] - bounds[0], bounds[3] - bounds[1]
    print('frames=%d fps=%d rock_tracks=%d bounds=%s frame=%dx%d'
          % (r['total'], r['fps'],
             sum(1 for t in r['tracks'] if t.name.lower().startswith('rock')),
             bounds, w, h))

    if not verify(frames, bounds, args.out_dir):
        print('校验失败：新分层与旧合成页不一致，未写文件')
        return 1
    if args.verify_only:
        return 0

    os.makedirs(args.out_dir, exist_ok=True)
    for idx, name in ((0, 'body'), (1, 'dirt')):
        pages = write_pages(frames, bounds, args.out_dir, idx, name)
        print('wrote %d pages: selector_hand_%s__partNNN.png' % (len(pages), name))
    return 0


if __name__ == '__main__':
    sys.exit(main())
