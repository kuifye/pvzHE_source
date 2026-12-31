#!/usr/bin/env python3
"""离线合成主菜单，用于在没有 PSV 的情况下核对布局。

逐行照抄 native/src/scenes/scene_menu.c 的 menu_draw() 绘制顺序与坐标
（含 draw_original 的 MENU_X + x*SX 换算），换行 4 种焦点状态各画一张。
不画文字（profile 名、提示气泡）—— 那些不影响素材对位。

v259：额外输出 menu_adventure_start.png，复现点「开始冒险」时伸出的
僵尸手 —— 手层 1.38 倍 / 泥土层 0.90 倍分开绘制，手画在全部 UI 之后，
只由 main_front_960x544.png 的两条草叶带子压住手根。
v260：手层再左移 42 屏幕像素；泥土层的位置与 0.90 倍缩放保持不动
（后续并行会话又给泥土层单独加了位移，预览已同步运行时参数）。
奖章预览扩展（只是离线核对工具，不占功能版本号）：新增 medal 参数
（None / "silver" / "gold"），照抄 scene_menu.c 的 v201 奖章画法
（成就台之后、前景草叶之前），用于离线核对银/金向日葵的位置与大小；
额外输出金/银奖章全屏图、改前改后并排图、三阶段局部放大对比图
（446 / 490 / 502）、「44 = 累计下移」历史备选口径图，以及带锚点
标注的诊断图。

用法：
    python tools/preview_main_menu.py <输出目录>
"""
import os
import sys
from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
MENU = os.path.join(ROOT, "native", "assets", "game", "menu")

ZEN_V2 = os.path.join(ROOT, "native", "assets", "game", "zen_v2")
HAND_BODY = os.path.join(ZEN_V2, "selector_hand_body__part004.png")
HAND_DIRT = os.path.join(ZEN_V2, "selector_hand_dirt__part004.png")

SCALE = 544.0 / 600.0
MENU_X = (960.0 - 800.0 * SCALE) * 0.5
WIDE_SX = 960.0 / 1066.0
WIDE_SY = 544.0 / 600.0

# v259/v260：与 scene_menu.c 的缩放常量 / 绘制锚点 / 草叶条带保持一致
HAND_SCALE = 1.38
HAND_DIRT_SCALE = 0.90
# v260：仅手层左移，单位 960x544 屏幕像素
HAND_BODY_SHIFT_X = 42.0
# 后续会话又给泥土层单独加了 -21 / -5 的位移，同步自 scene_menu.c 的
# HAND_DIRT_SHIFT_X / HAND_DIRT_SHIFT_Y（缩放仍 0.90 不变）
HAND_DIRT_SHIFT_X = 21.0
HAND_DIRT_SHIFT_Y = 5.0
HAND_X = MENU_X + 185.0 * SCALE
HAND_Y = 276.0 * SCALE
# (源/目标 x, y, w, h)：避开禅境水壶 (274,365)-(423,497)
FRONT_STRIPS = [(0, 410, 274, 134), (274, 498, 140, 46)]

WS_X, WS_Y = 42.3, 0.0
SIGN2_X, SIGN2_Y = WS_X, 119.0
SIGN3_X, SIGN3_Y = WS_X, 175.0
ALMANAC_X, ALMANAC_Y = 417.0, 390.0
ALMANAC_SCALE = 90.0 / 99.0
ZEN_X, ZEN_Y = 274.0, 365.0

MODE_TEX_X = [406.0, 410.0, 413.0]
MODE_TEX_Y = [173.1, 257.5, 328.0]

# 奖章预览：与 scene_menu.c 的奖章常量逐项一致
# 累计调整：v201 0.57 → ×1.58 = 0.9006（底边 424→446）→ ×1.10 = 0.99066
# （底边 446→490）→ 本次倍率不变、只再下移 12（490→502）。
# 金银共用同一组常量，绘制时只换纹理。
PEDE_X, PEDE_Y = 135.0, 369.0
MEDAL_SCALE = 0.99066
MEDAL_CX = PEDE_X + 68.0              # 203.0
MEDAL_BOTTOM = PEDE_Y + 133.0         # 502.0
MEDAL_HIT = (150.0, 268.0, 112.0, 245.0)
MEDAL_SCALE_STEP1 = 0.9006            # 1.58 倍那轮的倍率，用于三阶段对比
MEDAL_BOTTOM_STEP1 = PEDE_Y + 77.0    # 446.0
MEDAL_BOTTOM_STEP2 = PEDE_Y + 121.0   # 490.0，上一轮底边
MEDAL_SCALE_OLD = 0.57                # v201 初始基准
MEDAL_BOTTOM_OLD = PEDE_Y + 55.0      # 424.0
MEDAL_BOTTOM_ALT = PEDE_Y + 99.0      # 468.0：历史备选「44 = 相对 424 的累计下移」

_cache = {}


def tex(name):
    if name not in _cache:
        p = os.path.join(MENU, name)
        _cache[name] = Image.open(p).convert("RGBA") if os.path.exists(p) else None
    return _cache[name]


def paste(canvas, im, x, y, sx, sy):
    if im is None:
        return
    w = max(1, int(round(im.width * sx)))
    h = max(1, int(round(im.height * sy)))
    canvas.alpha_composite(im.resize((w, h), Image.LANCZOS), (int(round(x)), int(round(y))))


def draw_original(canvas, im, x, y):
    paste(canvas, im, MENU_X + x * SCALE, y * SCALE, SCALE, SCALE)


def medal_rect(name):
    """返回奖章的绘制框 (x, y, w, h)，与 scene_menu.c 的算式一致。"""
    im = tex("%s_sunflower.png" % name)
    if im is None:
        return None
    w, h = im.width * MEDAL_SCALE, im.height * MEDAL_SCALE
    return MEDAL_CX - w * 0.5, MEDAL_BOTTOM - h, w, h


def draw_medal(canvas, medal):
    """v201：银 / 金向日葵奖杯，坐在成就台顶。金替换银，同一位置只显示一座。

    scene_menu.c 用 get_width/get_height 乘 MEDAL_SCALE 求显示尺寸，再以
    「中心 x = MEDAL_CX、底边 y = MEDAL_BOTTOM」定位；画在成就台之后、
    前景草叶之前。预览里 medal 由调用方强制指定，不读存档解锁状态。
    """
    if not medal:
        return
    im = tex("gold_sunflower.png" if medal == "gold" else "silver_sunflower.png")
    if im is None:
        return
    x, y, w, h = medal_rect(medal)
    paste(canvas, im, x, y, MEDAL_SCALE, MEDAL_SCALE)


def draw_adventure_hand(canvas):
    """v259/v260：点开始冒险时伸出的僵尸手（part004 第 0 帧 = 动画第 16 帧）。

    手层与泥土层分别缩放（1.38 / 0.90），两层共用同一个 232x320 裁剪框，
    都以「中心 x / 底边 y 与原 1.0 倍框重合」为锚点。v260 手层叠 -42 横向
    偏移；后续会话又给泥土层叠 -21 / -5 的 x/y 偏移。画完后只重绘前景草叶
    的两条带子压住手根，避开禅境水壶，与 scene_menu.c 逐像素对齐。
    """
    for path, mul, dx, dy in ((HAND_BODY, HAND_SCALE, -HAND_BODY_SHIFT_X, 0.0),
                              (HAND_DIRT, HAND_DIRT_SCALE,
                               -HAND_DIRT_SHIFT_X, -HAND_DIRT_SHIFT_Y)):
        if not os.path.exists(path):
            continue
        sheet = Image.open(path).convert("RGBA")
        frame = sheet.crop((0, 0, sheet.width // 4, sheet.height))
        sx = sy = SCALE * mul
        w, h = frame.width * sx, frame.height * sy
        x = HAND_X - (w - frame.width * SCALE) * 0.5 + dx
        y = HAND_Y - (h - frame.height * SCALE) + dy
        paste(canvas, frame, x, y, sx, sy)
    front = tex("main_front_960x544.png")
    if front is None:
        return
    for fx, fy, fw, fh in FRONT_STRIPS:
        canvas.alpha_composite(front.crop((fx, fy, fx + fw, fy + fh)), (fx, fy))


def compose(focus, adventure_hand=False, medal=None):
    c = Image.new("RGBA", (960, 544), (0, 0, 0, 255))
    c.alpha_composite(tex("wide_background_960x544.png"), (0, 0))
    paste(c, tex("woodsign.png"), WS_X, WS_Y, WIDE_SX, WIDE_SY)
    paste(c, tex("woodsign2.png"), SIGN2_X, SIGN2_Y, WIDE_SX, WIDE_SY)
    paste(c, tex("woodsign3.png"), SIGN3_X, SIGN3_Y, WIDE_SX, WIDE_SY)
    paste(c, tex("achievements_pedestal.png"), PEDE_X, PEDE_Y, 1.0, 1.0)
    # v201 奖章必须在成就台之后、前景灌木之前（与 scene_menu.c 一致）
    draw_medal(c, medal)
    # 前景灌木丛：960x544 原图贴 (0,0)，压住底座下缘
    paste(c, tex("main_front_960x544.png"), 0.0, 0.0, 1.0, 1.0)

    # 禅境水壶：非焦点画底图，焦点叠高光（与 scene_menu.c 一致）
    paste(c, tex("zen_garden.png"), ZEN_X, ZEN_Y, WIDE_SX, WIDE_SY)
    if focus == "zen":
        paste(c, tex("zen_garden_highlight.png"), ZEN_X, ZEN_Y, WIDE_SX, WIDE_SY)

    # 三个模式入口：焦点换高光图（底图/高光同尺寸同坐标）
    names = ["mode_minigames", "mode_puzzle", "mode_survival"]
    for i, n in enumerate(names):
        on = (focus == n)
        f = (n + "_highlight.png") if on else (n + ".png")
        draw_original(c, tex(f), MODE_TEX_X[i], MODE_TEX_Y[i])

    draw_original(c, tex("classic_adventure.png"), 405.0, 65.0)
    if focus == "adventure":
        draw_original(c, tex("classic_adventure_highlight.png"), 405.0, 65.0)

    draw_original(c, tex("classic_store.png"), 405.0, 482.0)
    draw_original(c, tex("options.png"), 565.0, 490.0)
    draw_original(c, tex("help.png"), 647.0, 529.0)
    draw_original(c, tex("quit_0.png"), 720.0, 515.0)

    # 挑战石：屏幕最右侧，图片最下缘距屏幕下沿 93px
    paste(c, tex("challenge_rock.png"), 960.0 - 85.0, 544.0 - 93.0 - 123.0, 1.0, 1.0)
    f = "almanac_highlight.png" if focus == "almanac" else "almanac.png"
    paste(c, tex(f), ALMANAC_X, ALMANAC_Y, ALMANAC_SCALE, ALMANAC_SCALE)
    # v259：手在全部 UI 之后画，最后只让草叶条带压住手根
    if adventure_hand:
        draw_adventure_hand(c)
    return c


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    states = ["adventure", "mode_minigames", "mode_puzzle", "mode_survival"]
    shots = {}
    for s in states:
        im = compose(s)
        shots[s] = im
        im.save(os.path.join(out, "menu_%s.png" % s))
        print("wrote menu_%s.png" % s)

    # v259：开始冒险过场（手 1.38x / 泥土 0.90x，草叶只压手根）
    hand = compose("adventure", adventure_hand=True)
    hand.save(os.path.join(out, "menu_adventure_start.png"))
    print("wrote menu_adventure_start.png")

    # 2x2 联排：一眼看完四种焦点状态
    sheet = Image.new("RGBA", (1920, 1088), (0, 0, 0, 255))
    for i, s in enumerate(states):
        thumb = shots[s].resize((960, 544), Image.LANCZOS)
        sheet.alpha_composite(thumb, ((i % 2) * 960, (i // 2) * 544))
    sheet = sheet.resize((1200, 680), Image.LANCZOS)
    sheet.save(os.path.join(out, "menu_sheet.png"))
    print("wrote menu_sheet.png")

    # 金 / 银奖章核对图（强制显示，不读存档解锁状态）
    gold = compose("adventure", medal="gold")
    gold.convert("RGB").save(os.path.join(out, "menu_gold_sunflower.png"))
    print("wrote menu_gold_sunflower.png")
    silver = compose("adventure", medal="silver")
    silver.convert("RGB").save(os.path.join(out, "menu_silver_sunflower.png"))
    print("wrote menu_silver_sunflower.png")

    def with_medal(scale, bottom, medal):
        """临时换一组常量出对照图，画完立刻还原，不影响后续输出。"""
        saved = (MEDAL_SCALE, MEDAL_BOTTOM)
        globals()["MEDAL_SCALE"] = scale
        globals()["MEDAL_BOTTOM"] = bottom
        im = compose("adventure", medal=medal)
        globals()["MEDAL_SCALE"], globals()["MEDAL_BOTTOM"] = saved
        return im

    # 全屏改前 / 改后并排：上一轮 0.99066x/490 vs 本次 0.99066x/502
    prev = with_medal(MEDAL_SCALE, MEDAL_BOTTOM_STEP2, "gold")
    side = Image.new("RGB", (1920, 574), (24, 28, 22))
    side.paste(prev.convert("RGB"), (0, 30))
    side.paste(gold.convert("RGB"), (960, 30))
    ds = ImageDraw.Draw(side)
    ds.text((12, 9), "PREVIOUS  0.99066x / bottom 490", fill=(240, 230, 200))
    ds.text((972, 9), "NOW  0.99066x / bottom 502 (+12)", fill=(255, 215, 90))
    ds.line([(959, 0), (959, 574)], fill=(90, 90, 80), width=2)
    side.save(os.path.join(out, "menu_medal_prev_vs_now.png"))
    print("wrote menu_medal_prev_vs_now.png")

    # 局部放大范围要罩住三次迭代（最上 y≈209、本次底 y=502、x≈129..277）
    X0, Y0, X1, Y1, Z = 100, 185, 310, 544, 2
    box = (X0, Y0, X1, Y1)
    zw, zh = (X1 - X0) * Z, (Y1 - Y0) * Z

    def zoom(im):
        return im.crop(box).resize((zw, zh), Image.LANCZOS).convert("RGB")

    alt_img = with_medal(MEDAL_SCALE, MEDAL_BOTTOM_ALT, "gold")
    step1 = with_medal(MEDAL_SCALE_STEP1, MEDAL_BOTTOM_STEP1, "gold")
    tiles = ((zoom(step1), "STEP1  0.9006x / bottom 446"),
             (zoom(prev), "STEP2  0.99066x / bottom 490"),
             (zoom(gold), "NOW    0.99066x / bottom 502"))
    cmp_img = Image.new("RGB", (zw * 3 + 48, zh + 30), (24, 28, 22))
    dc = ImageDraw.Draw(cmp_img)
    for i, (im, label) in enumerate(tiles):
        x = i * (zw + 24)
        cmp_img.paste(im, (x, 30))
        dc.text((x + 8, 9), label,
                fill=(255, 215, 90) if i == 2 else (240, 230, 200))
    cmp_img.save(os.path.join(out, "menu_medal_resize_compare.png"))
    print("wrote menu_medal_resize_compare.png")

    # 历史备选口径保留输出：「下移 44」若指相对最初 424 的累计量 → 468
    alt_img.convert("RGB").save(os.path.join(out, "menu_medal_alt_total44.png"))
    print("wrote menu_medal_alt_total44.png")

    # 带锚点标注的诊断图：所有坐标都是 960x544 屏幕像素
    mr = medal_rect("gold")
    gold_im = tex("gold_sunflower.png")
    ab = gold_im.getchannel("A").point(lambda v: 255 if v > 16 else 0).getbbox()
    diag = Image.new("RGB", (zw, zh + 62), (20, 22, 20))
    diag.paste(zoom(gold), (0, 62))
    dd = ImageDraw.Draw(diag)

    def sc(vx, vy):
        return (int(round((vx - X0) * Z)), int(round((vy - Y0) * Z)) + 62)

    def rect(r, color, width=2):
        a, b = sc(r[0], r[1]), sc(r[2], r[3])
        dd.rectangle([a, b], outline=color, width=width)

    rect((PEDE_X, PEDE_Y, PEDE_X + 139, PEDE_Y + 165), (130, 130, 130), 2)   # 石台
    rect(MEDAL_HIT[0:2] + (MEDAL_HIT[0] + MEDAL_HIT[2], MEDAL_HIT[1] + MEDAL_HIT[3]),
         (90, 200, 90), 1)                                                     # 命中区
    rect((mr[0], mr[1], mr[0] + mr[2], mr[1] + mr[3]), (255, 215, 0), 2)     # 绘制框
    rect((mr[0] + ab[0] * MEDAL_SCALE, mr[1] + ab[1] * MEDAL_SCALE,
          mr[0] + ab[2] * MEDAL_SCALE, mr[1] + ab[3] * MEDAL_SCALE),
         (255, 130, 40), 1)                                                    # 不透明内容
    dd.line([sc(0, MEDAL_BOTTOM), sc(960, MEDAL_BOTTOM)], fill=(60, 210, 220), width=1)
    dd.line([sc(0, 410), sc(960, 410)], fill=(220, 80, 200), width=1)         # 草叶上沿
    dd.line([sc(MEDAL_CX, Y0), sc(MEDAL_CX, Y1)], fill=(230, 70, 70), width=1)
    dd.text((8, 6), "yellow=draw box  orange=opaque  gray=pedestal  green=hit",
            fill=(240, 230, 200))
    dd.text((8, 22), "cyan=bottom y=%.0f  magenta=front grass y=410  red=center x=%.0f"
            % (MEDAL_BOTTOM, MEDAL_CX), fill=(240, 230, 200))
    dd.text((8, 40), "gold 149x263 x %.4f = %.1fx%.1f  box=(%.1f,%.1f)-(%.1f,%.1f)"
            % (MEDAL_SCALE, mr[2], mr[3], mr[0], mr[1],
               mr[0] + mr[2], mr[1] + mr[3]), fill=(255, 215, 90))
    diag.save(os.path.join(out, "menu_gold_sunflower_diag.png"))
    print("wrote menu_gold_sunflower_diag.png")
    print("medal box x=%.2f y=%.2f w=%.2f h=%.2f cx=%.2f bottom=%.2f"
          % (mr[0], mr[1], mr[2], mr[3], mr[0] + mr[2] / 2, mr[1] + mr[3]))


if __name__ == "__main__":
    main()
