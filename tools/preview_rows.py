# -*- coding: utf-8 -*-
"""离线渲染 1-1 / 1-2 / 1-4 的战斗画面预览。
用与 battle.c 完全相同的公式：
  网格      GRID_X=260, GRID_Y=75, CELL_W=80, CELL_H=98
  画面映射  WORLD_SCALE=960/1059? -> 见下（与 battle.c 的 S()/W2SX() 一致）
  草坪      按原作三形态：1 行 / 3 行 / 5 行
  植物锚点  cell_bottom = 格底 - 6
"""
import os, json
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, 'native', 'assets', 'game')

# ---- 与 battle.c 一致的常量 ----
SCREEN_W, SCREEN_H = 960, 544
COLS, ROWS = 9, 5
GRID_X, GRID_Y = 260.0, 75.0
CELL_W, CELL_H = 80.0, 98.0
WORLD_H = 600.0
WORLD_SCALE = SCREEN_H / WORLD_H          # 0.90667
PLANT_OFFSET = 50.0

# battle_internal.h: LAWN_CENTER_X = GRID_X + COLS*CELL_W*0.5
LAWN_CENTER_X = GRID_X + COLS * CELL_W * 0.5
CAM_X = LAWN_CENTER_X - (SCREEN_W * 0.5) / WORLD_SCALE


def S(v):
    return v * WORLD_SCALE


def W2SX(x):
    return (x - CAM_X) * WORLD_SCALE


def W2SY(y):
    return y * WORLD_SCALE


def cell_cx(col):
    return GRID_X + col * CELL_W + CELL_W * 0.5


def cell_bottom(row):
    """battle.c: 格底 - 6"""
    return GRID_Y + (row + 1) * CELL_H - 6.0


# ---- 关卡行状态（来自 tools/level_rows.py）----
LEVEL_ROWS = {
    'Level1_1': (0x04, 0x04),
    'Level1_2': (0x0E, 0x0E),
    'Level1_4': (0x1F, 0x1F),
}


def sod_spec(line_mask):
    """返回 (贴图名, x, y, w, h)，照抄原作 tscn"""
    rows = [i for i in range(ROWS) if (line_mask >> i) & 1]
    if not rows:
        return None
    first, last = rows[0], rows[-1]
    if first == 2 and last == 2:
        return ('sod1.png', 240.5, 265.5, 770.0, 126.0)
    if first == 1 and last == 3:
        return ('sod3.png', 235.0, 150.0, 771.0, 354.0)
    if first == 0 and last == 4:
        return ('sod5.png', 230.25, 50.25, 770.0, 126.0 + 354.0 + 126.0)
    return None


def render(level, out_path):
    line_mask, plant_mask = LEVEL_ROWS[level]
    bg = Image.open(os.path.join(ASSETS, 'bg_frontlawn.png')).convert('RGBA')
    canvas = bg.resize((int(bg.width * WORLD_SCALE), int(bg.height * WORLD_SCALE)),
                       Image.LANCZOS)
    # 原作背景按高度等比缩放后水平居中裁切到 960 宽
    if canvas.width > SCREEN_W:
        off = (canvas.width - SCREEN_W) // 2
        canvas = canvas.crop((off, 0, off + SCREEN_W, SCREEN_H))
    elif canvas.width < SCREEN_W:
        c = Image.new('RGBA', (SCREEN_W, SCREEN_H), (0, 0, 0, 0))
        c.alpha_composite(canvas, ((SCREEN_W - canvas.width) // 2, 0))
        canvas = c
    d = ImageDraw.Draw(canvas)

    # 草坪
    spec = sod_spec(line_mask)
    if spec:
        fn, sx, sy, sw, sh = spec
        sod = Image.open(os.path.join(ASSETS, fn)).convert('RGBA')
        sod = sod.crop((0, 0, int(sw), int(sh)))
        sod = sod.resize((int(sw * WORLD_SCALE), int(sh * WORLD_SCALE)), Image.LANCZOS)
        canvas.alpha_composite(sod, (int(W2SX(sx)), int(W2SY(sy))))

    # 植物（示例：向日葵豌豆在可种行）
    plants = Image.open(os.path.join(ASSETS, 'plants_atlas.png')).convert('RGBA')
    # 从植物表读向日葵豌豆的图集区域
    import re
    src = open(os.path.join(ROOT, 'native', 'src', 'orig', 'td_plant.h'),
               encoding='utf-8').read()
    m = re.search(r'\{ "PlantSunflowerPea".*?,\s*(\d+), (\d+), (\d+), (\d+)\s*\}', src)
    ax, ay, aw, ah = (int(m.group(i)) for i in range(1, 5))
    tile = plants.crop((ax, ay, ax + aw, ay + ah))
    ph = 100.0
    sc = ph / tile.height
    tile = tile.resize((max(1, int(tile.width * sc)), int(ph)), Image.LANCZOS)

    for r in range(ROWS):
        if not ((plant_mask >> r) & 1):
            continue
        for c in (0, 3, 8):
            x = W2SX(cell_cx(c))
            y = W2SY(cell_bottom(r))
            canvas.alpha_composite(tile, (int(x - tile.width / 2), int(y - tile.height)))

    # 光标格高亮
    hx = W2SX(GRID_X + 4 * CELL_W)
    hy = W2SY(GRID_Y + 2 * CELL_H)
    ov = Image.new('RGBA', (int(CELL_W * WORLD_SCALE), int(CELL_H * WORLD_SCALE)),
                   (255, 255, 255, 26))
    canvas.alpha_composite(ov, (int(hx), int(hy)))

    # 标注行
    for r in range(ROWS):
        y = W2SY(GRID_Y + r * CELL_H)
        d.text((6, int(y + 6)), 'R%d%s' % (r + 1, '' if (line_mask >> r) & 1 else '(off)'),
               fill=(255, 255, 0, 255))

    canvas.save(out_path)
    print('%s -> %s  %s' % (level, out_path, canvas.size))


if __name__ == '__main__':
    outdir = os.path.join(ROOT, 'work', 'art_sample')
    os.makedirs(outdir, exist_ok=True)
    for lv in ('Level1_1', 'Level1_2', 'Level1_4'):
        render(lv, os.path.join(outdir, 'check_%s.png' % lv))
