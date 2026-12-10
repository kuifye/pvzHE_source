#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""烘焙模仿者「灰色选择层」用的去饱和植物卡贴图。

【v135 起已弃用，不要再跑】灰卡改由
`native/src/rendering/render.c` 与 `native/src/scenes/scene_pick.c`
加载原图后调用 `sprite_desaturate_texture()` 实时生成，运行时不再读
`pick_gray/`。本脚本的 HSL 公式是正确的，但和战场那套 BT.601 灰度
对不上，而且「同一套数学」不该落成 N 份落盘贴图；现在统一到 C 侧
一个函数。产物留在磁盘上作回归对照，不再打进 VPK。

v92 第一版灰层的做法是「整屏压暗 + 每张卡盖一层半透明灰」，两处都不对：

  1. 压暗 ≠ 去饱和。要的是**纯度（饱和度）拉到最低**，亮度和色相不动；
  2. 不是整张界面都去饱和，**只有网格里那些待模仿的植物卡**变灰，
     背景 / 面板 / 侧栏 / 顶部栏保持原色。

vita2d 是固定管线（PS Vita 没有可编程 shader），tint 只能做乘法混合，
运行时无法逐像素去饱和。所以这里离线把「卡框 + 卡面图集」烘成
「HSL 中 S=0、L 保持原值」的版本，运行时直接换贴图：

    L = (max(R,G,B) + min(R,G,B)) / 2      # 保留原明度
    R' = G' = B' = L
    A' = A

不是 BT.601 亮度加权（那会压暗黄色、提亮蓝色，等于改了亮度）。

用法：
    python tools/bake_pick_gray.py            # 增量（已存在则跳过）
    python tools/bake_pick_gray.py --force    # 全量重烘
"""
import argparse
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

from pvztool.image.png_mini import Image, write_png  # noqa: E402

ASSETS = os.path.join(ROOT, 'native', 'assets', 'game')
SRC_PICK = os.path.join(ASSETS, 'pick')
OUT_DIR = os.path.join(ASSETS, 'pick_gray')

# 只有这两张需要：卡框（PacketNormal）和卡面图集。
# 界面底板/侧栏/顶部栏/背景都保持原色，不进灰层。
JOBS = [
    (os.path.join(SRC_PICK, 'PacketNormal.png'), 'PacketNormal.png'),
    (os.path.join(SRC_PICK, 'plant_cards_original.png'), 'plant_cards_original.png'),
]


def desaturate(im):
    """返回去饱和后的 RGBA bytearray（S=0，L 不变）。"""
    src = im.data
    n = im.width * im.height
    out = bytearray(src)
    for i in range(n):
        d = i * 4
        r, g, b = src[d], src[d + 1], src[d + 2]
        if r == g == b:
            continue                      # 已经是灰的，省掉一次极值运算
        hi = r if r > g else g
        if b > hi:
            hi = b
        lo = r if r < g else g
        if b < lo:
            lo = b
        l = (hi + lo) >> 1
        out[d] = out[d + 1] = out[d + 2] = l
    return out


def verify(dst, src_im, expect, samples=3000):
    """写后自检：读回来的图必须真的是 S=0 且 L 没变。

    实测碰到过一次「写完立刻读，内容却是上一版」的时序问题（Windows 文件
    缓存 / 并发进程），产物看着正常、其实是半灰的。这里直接读回比对，
    不一致就重写一次，还不行就报错，避免把坏图打进数据包。
    """
    n = src_im.width * src_im.height
    step = max(1, n // samples)
    for attempt in (0, 1):
        im = Image.open(dst)
        if (im.width, im.height) != (src_im.width, src_im.height):
            raise SystemExit('bake: size mismatch %s' % dst)
        for i in range(0, n, step):
            d = i * 4
            if im.data[d] != im.data[d + 1] or im.data[d + 1] != im.data[d + 2]:
                break
            if abs(im.data[d] - expect[d]) > 1:
                break
            if im.data[d + 3] != src_im.data[d + 3]:
                break
        else:
            return True
        if attempt == 0:
            write_png(dst, src_im.width, src_im.height, expect)
    raise SystemExit('bake: verification failed for %s' % dst)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--force', action='store_true', help='已存在也重烘')
    args = ap.parse_args()

    os.makedirs(OUT_DIR, exist_ok=True)
    total = 0
    for src, name in JOBS:
        dst = os.path.join(OUT_DIR, name)
        if not args.force and os.path.exists(dst):
            print('skip %-28s (exists)' % name)
            continue
        if not os.path.exists(src):
            print('MISS %-28s %s' % (name, src))
            continue
        im = Image.open(src)
        data = desaturate(im)
        write_png(dst, im.width, im.height, data)
        verify(dst, im, data)
        size = os.path.getsize(dst)
        total += size
        print('ok   %-28s %4dx%-4d %7.1f KB' % (name, im.width, im.height, size / 1024.0))
    print('total %.1f MB -> %s' % (total / 1048576.0, OUT_DIR))


if __name__ == '__main__':
    main()
