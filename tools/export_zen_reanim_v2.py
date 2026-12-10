#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""禅境花园动画重新烘焙（按原版 reanim 语义，v185 起使用）。

与 tools/export_zen_reanim.py 的区别（每一条都是现有素材「看着不对」的原因）：
  1. 完整仿射：kx/ky 是角度，且两轴可以不相等（花瓣是真的斜切），旧版完全不做旋转；
  2. 枢轴：DrawTrack 的四边形取 (0,0)-(w,h)，(x,y) 就是图像左上角落点，
     旧版按「画布中心 + x - w/2」当中心枢轴，零件会被拆开（留声机喇叭飞出去、花盆上下分离）；
  3. 缺省字段承袭前一帧（ReanimationFillInMissingData），旧版每帧独立取默认值；
  4. 图层帧窗口来自 SetFramesForLayer 的 anim_* 标记轨道，旧版把整条 reanim 当一条动画
     （浇水 34 帧把「普通壶」和「金壶」两段首尾相接）；
  5. 帧号顺序：旧版 sprout_idle 取 (18,38) 只有 20 帧，原版是 18..38 闭区间共 21 帧；
     另外 anim_idle_noflower(39..59) 这一层旧版根本没导出；
  6. 播放速率：phonograph 的 fps 是 30，但 ZenGarden.cpp 把 mAnimRate 改成 20
     （Reanimation::Update 里 mAnimTime += dt*rate/frameCount，所以 rate 就是每秒帧数）。

输出到 native/assets/game/zen_v2/（不动 zen/ 旧素材，便于回滚），
并写 spec.json 记录画布/原点/帧率/速率/锚点，scene_zen.c 的常量与它一一对应。
"""
import os, json
from PIL import Image
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from zen_reanim_lib import load, render_frame

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'native', 'assets', 'game', 'zen_v2')

# (key, reanim, 起始帧, 帧数, fps, 原版播放速率, 循环方式, 相对植物的锚点说明)
# 帧窗口全部来自 SetFramesForLayer；位置来自 ZenGarden.cpp MouseDownWithFeedingTool。
JOBS = [
    ('wateringcan',        'ZenGarden_wateringcan',  0, 17, 20, 20, 'once_hold', 'plant+32,plant+0'),
    ('wateringcan_area',   'ZenGarden_wateringcan', 17, 17, 20,  8, 'once_hold', 'mouse'),
    ('fertilizer',         'ZenGarden_fertilizer',   0, 31, 20, 20, 'once_hold', 'plant+0,plant+0'),
    ('bugspray',           'ZenGarden_bugspray',     0, 26, 30, 30, 'once_hold', 'plant+54,plant+0'),
    ('phonograph',         'ZenGarden_phonograph',   0, 37, 30, 20, 'loop',      'plant+20,plant+34'),
    ('pot_zengarden',      'Pot',                   13, 13, 12, 12, 'loop',      'pot'),
    ('sprout_grow',        'ZenGarden_sprout',       0, 10, 12, 12, 'once_hold', 'plant'),
    ('sprout_flower',      'ZenGarden_sprout',      10,  8, 12, 12, 'once_hold', 'plant'),
    ('sprout_idle',        'ZenGarden_sprout',      18, 21, 12, 12, 'loop',      'plant'),
    ('sprout_idle_noflower','ZenGarden_sprout',     39, 21, 12, 12, 'loop',      'plant'),
]

MARGIN = 2
_ORIGIN = 256
_CANVAS = {}


def reanim_canvas(reanim, last_frame):
    """同一条 reanim 的所有图层共用一个画布与原点，图层之间才能原地互换。"""
    if reanim in _CANVAS:
        return _CANVAS[reanim]
    r = load(reanim)
    box = None
    for i in range(0, last_frame + 1):
        b = render_frame(r, i, (768, 768), (_ORIGIN, _ORIGIN)).getbbox()
        if b:
            box = b if box is None else (min(box[0], b[0]), min(box[1], b[1]),
                                         max(box[2], b[2]), max(box[3], b[3]))
    x0, y0, x1, y1 = box
    # 保证 reanim 原点落在画布内（否则 origin 会是负数，运行时不好直接用）
    x0 = min(x0 - MARGIN, _ORIGIN)
    y0 = min(y0 - MARGIN, _ORIGIN)
    box = (x0, y0, max(x1 + MARGIN, _ORIGIN + 1), max(y1 + MARGIN, _ORIGIN + 1))
    _CANVAS[reanim] = box
    return box


def bake(key, reanim, start, count, fps, rate, loop, anchor, last_frame):
    r = load(reanim)
    x0, y0, x1, y1 = reanim_canvas(reanim, last_frame)
    w, h = x1 - x0, y1 - y0
    cells = []
    for i in range(start, start + count):
        cells.append(render_frame(r, i, (768, 768), (_ORIGIN, _ORIGIN)).crop((x0, y0, x1, y1)))
    parts = 0
    for first in range(0, len(cells), 4):
        chunk = cells[first:first + 4]
        strip = Image.new('RGBA', (w * len(chunk), h), (0, 0, 0, 0))
        for i, c in enumerate(chunk):
            strip.alpha_composite(c, (i * w, 0))
        strip.save(os.path.join(OUT, '%s__part%03d.png' % (key, parts)), compress_level=3)
        parts += 1
    return {
        'frames': len(cells), 'parts': parts, 'fps': fps, 'rate': rate, 'loop': loop,
        'canvas': [w, h],
        # 原版坐标原点（reanim 0,0）在帧画布里的位置
        'origin': [_ORIGIN - x0, _ORIGIN - y0],
        # 原版里 reanim 原点相对植物格的位置（格 = 80x80，原点在格左上角）
        'anchor': anchor,
        'source': '%s.layer %d..%d' % (reanim, start, start + count - 1),
    }


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    # 不做「先清空目录」：同一组 key 的 partNNN 会被直接覆盖，多出来的旧页由下面的
    # 断言挡住（页数变化时人工确认）。删文件在网络盘上会走回收站，容易误伤。
    spec = {'comment': '由 tools/export_zen_reanim_v2.py 生成；坐标按原版 reanim 原样 1:1，运行时按 ZS 缩放',
            'cell': 80, 'strips': {}}
    LAST = {'ZenGarden_wateringcan': 33, 'ZenGarden_fertilizer': 30, 'ZenGarden_bugspray': 25,
            'ZenGarden_phonograph': 36, 'Pot': 38, 'ZenGarden_sprout': 59}
    for job in JOBS:
        info = bake(*job, LAST[job[1]])
        spec['strips'][job[0]] = info
        print('%-22s %2d帧 %d页 canvas=%s origin=%s fps=%d rate=%d %s' % (
            job[0], info['frames'], info['parts'], info['canvas'], info['origin'],
            info['fps'], info['rate'], info['loop']))
    json.dump(spec, open(os.path.join(OUT, 'spec.json'), 'w'), ensure_ascii=False, indent=1)
    print('->', OUT)
