#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""校验 zen_v2 条带与 scene_zen.c 里的硬编码常量是否一致。

检查项：
  1. 每个 partNNN.png 存在、宽高 = canvas 宽 × 本页帧数、高 = canvas 高；
  2. 页数 = ceil(frames/4)；
  3. scene_zen.c 的 FR_* 与 spec.json 的 frames 一致；
  4. s_tool_art 里每个工具条带的 (frames, ox, oy) 与 spec.json 一致。
任一项不符就非零退出 —— 重烘之后忘了改 C、或改了 C 忘了重烘，都会在这里被挡住。
"""
import json, os, re, sys
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'native', 'assets', 'game', 'zen_v2')
SCENE = os.path.join(ROOT, 'native', 'src', 'scenes', 'scene_zen.c')

# C 常量 -> spec key
FR_MAP = {
    'FR_WATERINGCAN': 'wateringcan',
    'FR_WATERINGCAN_AREA': 'wateringcan_area',
    'FR_FERTILIZER': 'fertilizer',
    'FR_BUGSPRAY': 'bugspray',
    'FR_PHONOGRAPH': 'phonograph',
    'FR_SPROUT_GROW': 'sprout_grow',
    'FR_SPROUT_FLOWER': 'sprout_flower',
    'FR_SPROUT_IDLE': 'sprout_idle',
    'FR_SPROUT_IDLE_NF': 'sprout_idle_noflower',
}


def main():
    spec = json.load(open(os.path.join(OUT, 'spec.json'), encoding='utf-8'))
    strips = spec['strips']
    errs = []

    for key, s in strips.items():
        w, h = s['canvas']
        parts = s['parts']
        want = (s['frames'] + 3) // 4
        if parts != want:
            errs.append(f'{key}: parts={parts}，应为 ceil({s["frames"]}/4)={want}')
        for p in range(parts):
            fn = os.path.join(OUT, f'{key}__part{p:03d}.png')
            if not os.path.exists(fn):
                errs.append(f'{key}: 缺页 {os.path.basename(fn)}')
                continue
            ww, hh = Image.open(fn).size
            n = min(4, s['frames'] - p * 4)
            if hh != h:
                errs.append(f'{key} p{p}: 高 {hh} ≠ canvas {h}')
            if ww != w * n:
                errs.append(f'{key} p{p}: 宽 {ww} ≠ {w}×{n}')

    src = open(SCENE, encoding='utf-8').read()
    for macro, key in FR_MAP.items():
        m = re.search(r'#define\s+%s\s+(\d+)' % macro, src)
        if not m:
            errs.append(f'scene_zen.c: 缺 #define {macro}')
        elif int(m.group(1)) != strips[key]['frames']:
            errs.append(f'{macro}={m.group(1)} 与 spec {key}.frames={strips[key]["frames"]} 不符')

    # s_tool_art：{ "zen_v2/xxx.png", FR_..., 20.0f, 32, 0, 8, 71 },
    for m in re.finditer(r'\{\s*"(zen_v2/[a-z_]+\.png)",\s*(\w+),\s*[\d.]+f,\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\s*\}', src):
        path, macro, dx, dy, ox, oy = m.groups()
        key = FR_MAP.get(macro)
        if key is None:
            errs.append(f's_tool_art: {path} 的帧数宏 {macro} 不在映射表')
            continue
        s = strips[key]
        if [int(ox), int(oy)] != s['origin']:
            errs.append(f'{path}: origin=({ox},{oy}) 与 spec {s["origin"]} 不符（重烘后要同步 C）')
        if path != f'zen_v2/{key}.png':
            errs.append(f'{path}: 文件名与 key {key} 不对应')

    # v266 水盆：scene_zen.c 直接按 (宽, 高, 帧数) 贴这一条，没有走 FR_* 宏表，
    # 所以单独对一次账 —— 重烘后忘了同步 C 会被这里挡住。
    if 'pot_water' in strips:
        pw = strips['pot_water']
        for macro, want, label in (('ZEN_WATER_POT_W', pw['canvas'][0], 'canvas[0]'),
                                   ('ZEN_WATER_POT_H', pw['canvas'][1], 'canvas[1]'),
                                   ('ZEN_WATER_POT_FRAMES', pw['frames'], 'frames')):
            m = re.search(r'#define\s+%s\s+([\d.]+)f?' % macro, src)
            if not m:
                errs.append(f'scene_zen.c: 缺 #define {macro}')
            elif float(m.group(1)) != float(want):
                errs.append(f'{macro}={m.group(1)} 与 spec pot_water.{label}={want} 不符')

    if errs:
        print('FAIL')
        for e in errs:
            print('  -', e)
        return 1
    total = sum(s['parts'] for s in strips.values())
    print(f'OK  {len(strips)} 条 / {total} 页，canvas 与 scene_zen.c 常量一致')
    return 0


if __name__ == '__main__':
    sys.exit(main())
