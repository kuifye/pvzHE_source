#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
用与 native 完全相同的坐标公式，离线合成一张 960x544 预览图，
用于在装机前确认布局（网格/植物/小推车/阳光/僵尸）是否与原作一致。

公式来源（与 game.c 一致）：
  WORLD_SCALE = 544/600
  CAM_X = (260 + 9*80/2) - (960/2)/WORLD_SCALE
  W2SX(wx) = (wx - CAM_X) * WORLD_SCALE
  W2SY(wy) = wy * WORLD_SCALE
  植物脚底 = (260 + col*80 + 40, 75 + row*98 + 50)
  小推车   = (230, 同脚底线)
"""
import os
from PIL import Image, ImageDraw

ASSETS = 'native/assets/game'
OUT = 'work/art_sample/layout_preview.png'

WORLD_SCALE = 544.0 / 600.0
GRID_X, GRID_Y = 260.0, 75.0
CELL_W, CELL_H = 80.0, 98.0
PLANT_OFFSET = 50.0
COLS, ROWS = 9, 5
SCREEN_W, SCREEN_H = 960, 544
LAWN_CENTER_X = GRID_X + COLS * CELL_W * 0.5
CAM_X = LAWN_CENTER_X - (SCREEN_W * 0.5) / WORLD_SCALE


def w2sx(wx):
    return (wx - CAM_X) * WORLD_SCALE


def w2sy(wy):
    return wy * WORLD_SCALE


def cell_foot_x(col):
    return GRID_X + col * CELL_W + CELL_W * 0.5


def cell_foot_y(row):
    return GRID_Y + row * CELL_H + PLANT_OFFSET


def paste_center_bottom(canvas, img, cx, bottom, world_h):
    h = int(round(world_h * WORLD_SCALE))
    w = max(1, int(round(img.width * h / img.height)))
    im = img.resize((w, h), Image.LANCZOS)
    canvas.alpha_composite(im, (int(cx - w / 2), int(bottom - h)))


def main():
    canvas = Image.new('RGBA', (SCREEN_W, SCREEN_H), (0, 0, 0, 255))
    # 背景：1400x600 按 WORLD_SCALE 缩放，左上角在 W2SX(0)
    bg = Image.open(os.path.join(ASSETS, 'bg_frontlawn.png')).convert('RGBA')
    bw = int(round(bg.width * WORLD_SCALE))
    bh = int(round(bg.height * WORLD_SCALE))
    bg = bg.resize((bw, bh), Image.LANCZOS)
    canvas.alpha_composite(bg, (int(w2sx(0.0)), 0))

    # 原作不画网格线，只高亮光标格
    d = ImageDraw.Draw(canvas)
    hx = w2sx(GRID_X + 4 * CELL_W)
    hy = w2sy(GRID_Y + 2 * CELL_H)
    ov = Image.new('RGBA', (int(CELL_W * WORLD_SCALE), int(CELL_H * WORLD_SCALE)),
                   (255, 255, 255, 26))
    canvas.alpha_composite(ov, (int(hx), int(hy)))

    # 植物：第 1、2、4 行各放几株
    plants = ['plant_sunflowerpea', 'plant_recactus', 'plant_sunshroom',
              'plant_icenut', 'plant_firenut', 'plant_magnetnut',
              'plant_catflower', 'plant_seanut']
    layout = [(0, 0), (0, 1), (0, 2), (1, 0), (1, 2), (2, 4), (3, 3), (4, 1)]
    for (row, col), name in zip(layout, plants):
        im = Image.open(os.path.join(ASSETS, name + '.png')).convert('RGBA')
        paste_center_bottom(canvas, im, w2sx(cell_foot_x(col)),
                            w2sy(cell_foot_y(row)), 100.0)

    # 小推车
    mower = Image.open(os.path.join(ASSETS, 'mower.png')).convert('RGBA')
    for r in range(ROWS):
        paste_center_bottom(canvas, mower, w2sx(230.0),
                            w2sy(cell_foot_y(r)), 58.0)

    # 僵尸（第一行两个，第三行一个）
    zom = Image.open(os.path.join(ASSETS, 'zombie_walk.png')).convert('RGBA')
    fw = zom.width // 32
    for (row, wx, fr) in [(0, 880.0, 3), (2, 1000.0, 9), (4, 1120.0, 15)]:
        f = zom.crop((fr * fw, 0, (fr + 1) * fw, zom.height))
        paste_center_bottom(canvas, f, w2sx(wx), w2sy(cell_foot_y(row)), 118.0)

    # 阳光（sun.png 现在是 tools/export_sun_sprite.py 生成的多帧横条，取第 0 帧；
    # 尺寸与 battle_render.c 的 SUN_VIS_SIZE 保持同一套口径）
    sun_sheet = Image.open(os.path.join(ASSETS, 'sun.png')).convert('RGBA')
    sun = sun_sheet.crop((0, 0, sun_sheet.height, sun_sheet.height))
    for (wx, wy) in [(420.0, 200.0), (700.0, 330.0)]:
        side = int(round(80 * WORLD_SCALE))
        im = sun.resize((side, side), Image.LANCZOS)
        canvas.alpha_composite(im, (int(w2sx(wx) - side / 2),
                                    int(w2sy(wy) - side / 2)))

    # 顶部栏 + 卡片（与 draw_ui 一致）
    d.rectangle([0, 0, SCREEN_W, 46], fill=(20, 26, 18, 168))
    d.rectangle([0, 44, SCREEN_W, 46], fill=(90, 120, 70, 255))
    sun_icon = sun
    si = sun_icon.resize((40, 40), Image.LANCZOS)
    canvas.alpha_composite(si, (10, 3))
    costs = [125, 175, 50, 175, 150, 150, 150, 125]
    x0, cw, ch = 140.0, 96.0, 40.0
    for i, name in enumerate(plants):
        x = x0 + i * (cw + 4.0)
        d.rectangle([x, 4, x + cw, 4 + ch], fill=(58, 74, 46, 255))
        im = Image.open(os.path.join(ASSETS, name + '.png')).convert('RGBA')
        hh = 34
        ww = max(1, int(im.width * hh / im.height))
        canvas.alpha_composite(im.resize((ww, hh), Image.LANCZOS),
                               (int(x + 26 - ww / 2), 6))
    d.rectangle([0, 0, 0, 0], fill=None)
    canvas.convert('RGB').save(OUT)
    print('saved', OUT, canvas.size)
    print('CAM_X=%.3f  W2SX(0)=%.1f  草坪 x=%.1f..%.1f'
          % (CAM_X, w2sx(0), w2sx(GRID_X), w2sx(GRID_X + COLS * CELL_W)))
    print('脚底线 y:', [round(w2sy(cell_foot_y(r)), 1) for r in range(ROWS)])
    print('脚底 x:', [round(w2sx(cell_foot_x(c)), 1) for c in range(COLS)])


if __name__ == '__main__':
    main()
