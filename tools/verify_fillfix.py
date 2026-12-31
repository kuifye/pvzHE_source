#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""verify_fillfix.py — 校验僵尸精灵条蓝色填充块修复效果。

扫描 work/anime_out 下所有 zombie 的精灵条 PNG，统计「Ground.png 纯蓝填充色
RGB(90,110,225)」的残留像素。修复前 ZombieNormal Walk1 有 53 万+ 蓝色像素，
修复后应为 0（或仅剩极少量因插值产生的边缘色）。

用法：在服务器 /mnt/misc/pvzHE_psv 下运行 python3 tools/verify_fillfix.py
"""
import os, sys, json
import numpy as np
from PIL import Image

HERE = '/mnt/misc/pvzHE_psv'
ANIME_OUT = HERE + '/work/anime_out'

def count_true_blue(path):
    try:
        arr = np.array(Image.open(path).convert('RGBA'))
    except Exception:
        return -1, None
    r = arr[:, :, 0].astype(int)
    g = arr[:, :, 1].astype(int)
    b = arr[:, :, 2].astype(int)
    a = arr[:, :, 3].astype(int)
    mask = (abs(r - 90) < 15) & (abs(g - 110) < 15) & (abs(b - 225) < 15) & (a > 200)
    return int(mask.sum()), arr.shape

def main():
    total_strips = 0
    blue_strips = 0
    total_blue = 0
    worst = []

    for d in sorted(os.listdir(ANIME_OUT)):
        mp = os.path.join(ANIME_OUT, d, 'manifest.json')
        if not os.path.isfile(mp):
            continue
        try:
            m = json.load(open(mp, encoding='utf-8'))
        except Exception:
            continue
        if m.get('type') != 'zombie':
            continue
        for f in os.listdir(os.path.join(ANIME_OUT, d)):
            if not f.endswith('.png'):
                continue
            p = os.path.join(ANIME_OUT, d, f)
            blue, shape = count_true_blue(p)
            total_strips += 1
            if blue > 0:
                blue_strips += 1
                total_blue += blue
                worst.append((blue, d, f))

    print('=== 蓝色填充块修复校验 ===')
    print('僵尸精灵条总数: %d' % total_strips)
    print('仍含蓝色像素的条数: %d' % blue_strips)
    print('蓝色像素总数: %d' % total_blue)
    worst.sort(reverse=True)
    print('\n残留蓝色最多的 10 条:')
    for blue, d, f in worst[:10]:
        print('  %s/%s  blue=%d' % (d, f, blue))

    if blue_strips == 0:
        print('\n[PASS] 所有僵尸精灵条已无蓝色填充块')
    else:
        print('\n[FAIL] 仍有 %d 条含蓝色，需排查' % blue_strips)

if __name__ == '__main__':
    main()
