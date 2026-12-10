#!/usr/bin/env python3
"""把「挑战」二字竖排刻到主菜单右下角那块石头上。

背景
----
用户给的 `挑战.png`（85x123）只是一块光石头的贴图，没有字。主菜单需要能一眼看出
这是挑战入口，所以在烘焙阶段用工程自带的 `native/assets/font.ttf` 把字画上去，
而不是运行时用 vita2d 描字（那还得逐帧算字宽、跟缩放耦合）。

为什么竖排
--------
石头是竖长条（85 宽 / 123 高），横排两个字要 40px 宽、两侧留给石纹的余量太少，
容易压到石头轮廓外。竖排每字 20px，上下居中后四周都还有 15px 以上的余量。

产出
----
`native/assets/game/menu/challenge_rock.png`（构建产物，gitignored）
源图 `assets-src/menu_challenge_rock/challenge_rock_src.png` 是不带字的原图，必须入库。

用法：
    python3 tools/gen_challenge_rock.py
"""
import os

try:
    from PIL import Image, ImageDraw, ImageFont
except ImportError:
    raise SystemExit("需要 Pillow：pip install pillow")

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
SRC = os.path.join(ROOT, "assets-src", "menu_challenge_rock", "challenge_rock_src.png")
FONT_PATH = os.path.join(ROOT, "native", "assets", "font.ttf")
DST = os.path.join(ROOT, "native", "assets", "game", "menu", "challenge_rock.png")

TEXT = "挑战"
FONT_SIZE = 30      # 石头面约 55x70，30 号两字竖排共 63px，刚好顶上/底下各留 3~5px
GAP = 4             # 两字间距
CENTER_X = 54.0     # 石头平面的视觉中心（不是画布中心：右侧石面更宽）
CENTER_Y = 57.0
INK = (26, 24, 32, 255)         # 深灰近黑，像刻进去的阴文
HIGHLIGHT = (150, 156, 168, 255)  # 字形下沿一道浅边，模拟凿刻的高光面


def main():
    if not os.path.exists(SRC):
        raise SystemExit("缺少源图：" + SRC)

    im = Image.open(SRC).convert("RGBA")
    draw = ImageDraw.Draw(im)
    font = ImageFont.truetype(FONT_PATH, FONT_SIZE)

    boxes = [draw.textbbox((0, 0), ch, font=font) for ch in TEXT]
    heights = [b[3] - b[1] for b in boxes]
    total = sum(heights) + GAP * (len(TEXT) - 1)

    y = CENTER_Y - total / 2.0
    for ch, box, h in zip(TEXT, boxes, heights):
        w = box[2] - box[0]
        x = CENTER_X - w / 2.0 - box[0]
        top = y - box[1]
        draw.text((x, top + 1), ch, font=font, fill=HIGHLIGHT)   # 先浅色下沿
        draw.text((x, top), ch, font=font, fill=INK)             # 再压深色字面
        y += h + GAP

    im.save(DST)
    print("写出 %s  %s  字=%s 字号=%d 竖排中心=(%.0f,%.0f)"
          % (os.path.relpath(DST, ROOT), im.size, TEXT, FONT_SIZE, CENTER_X, CENTER_Y))


if __name__ == "__main__":
    main()
