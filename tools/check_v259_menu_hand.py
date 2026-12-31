#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v259 自检：主菜单僵尸手「手 / 泥土分层 + 层次收回 + 各自缩放」。

v258 把手整块沉到前景之前，结果商店、图鉴书、禅境水壶都比手高。
v259 改为：
  · 手与泥土从 Zombie_hand.reanim 重新烘焙成两层独立页，运行时分开画；
  · 手层 1.38 倍（v258 1.20 × 再大 15%），泥土层 0.90 倍（反而缩小 10%）；
  · 手回到 menu_draw 末尾，盖住所有 UI；只有前景草叶的两条带子随后
    压住手根，且带子刻意避开禅境水壶矩形。

这些都只体现在 native/src/scenes/scene_menu.c 与 zen_v2 素材里，
改错了 C 照样能编译、只是画面不对，所以逐项钉死。

v260 在此基础上只给手层加了 -42 屏幕像素的横向偏移（泥土层不动），
menu_draw_hand_layer() 因此多了一个 dx 参数；本脚本的断言已相应放宽，
偏移本身由 check_v260_menu_hand_shift.py 单独校验。
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)

ok = 0
fail = 0


def chk(cond, msg):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print('FAIL: ' + msg)


def rd(p):
    with open(p, encoding='utf-8') as f:
        return f.read()


MENU = 'native/src/scenes/scene_menu.c'
src = rd(MENU)
draw_start = src.find('void menu_draw(void)')
draw = src[draw_start:] if draw_start > 0 else ''
chk(draw_start > 0, '找不到 menu_draw()')

# ---- 1. 两个缩放常量 ----
def macro(name):
    m = re.search(r'^\s*#define\s+%s\s+([0-9.]+)f\s*$' % name, src, re.M)
    return float(m.group(1)) if m else None

hand_mul = macro('HAND_SCALE')
dirt_mul = macro('HAND_DIRT_SCALE')
chk(hand_mul is not None and abs(hand_mul - 1.38) < 1e-6,
    'HAND_SCALE 应为 1.38f（1.20 x 1.15），实际 %s' % hand_mul)
chk(dirt_mul is not None and abs(dirt_mul - 0.90) < 1e-6,
    'HAND_DIRT_SCALE 应为 0.90f（原尺寸缩 10%%），实际 %s' % dirt_mul)

# ---- 2. 分层绘制：辅助函数 + 末尾两次调用 ----
chk(re.search(r'static void menu_draw_hand_layer\(const char \*rel,int frame,float mul,float dx(?:,float dy)?\)', src) is not None,
    '找不到 menu_draw_hand_layer() 辅助函数（v260 起带 dx，后续可带 dy）')
chk('float sx=SX*mul, sy=SY*mul;' in src, '辅助函数没有把 mul 乘进 sx/sy')
chk(re.search(r'float x=MENU_X\+185\.0f\*SX-\(w\*sx-w\*SX\)\*0\.5f\+dx;', src) is not None,
    '中心 x 锚定公式被改动（应保留 +dx 偏移口）')
chk(re.search(r'float y=276\.0f\*SY-\(h\*sy-h\*SY\)(?:\+dy)?;', src) is not None,
    '底边 y 锚定公式被改动（只允许末尾 +dy）')

BODY = 'zen_v2/selector_hand_body.png'
DIRT = 'zen_v2/selector_hand_dirt.png'
draw_calls = re.findall(
    r'menu_draw_hand_layer\("([^"]+)"\s*,\s*frame\s*,\s*([A-Z_]+)\s*,\s*([^)]*)\)', draw)
chk(len(draw_calls) == 2, 'menu_draw() 里应正好两次分层绘制，实际 %d' % len(draw_calls))
if draw_calls:
    chk(draw_calls[0][:2] == (BODY, 'HAND_SCALE') and
        draw_calls[1][:2] == (DIRT, 'HAND_DIRT_SCALE'),
        '分层绘制顺序/素材/缩放不对：%s' % draw_calls)
    chk(draw.index('menu_draw_hand_layer("%s"' % BODY) <
        draw.index('menu_draw_hand_layer("%s"' % DIRT),
        '泥土层必须画在手层之后（rock 轨道原本就压在手上）')

# 旧的合成页不再在运行时使用（页文件保留作回滚）
chk(src.count('png_sprite_page("zen_v2/selector_hand.png"') == 0,
    '还在用旧合成页绘制，手和泥土无法分开缩放')
chk(src.count('png_sprite_page_request_ex("%s",25,frame,0)' % BODY) == 2 and
    src.count('png_sprite_page_request_ex("%s",25,frame,0)' % DIRT) == 2,
    'menu_enter / menu_activate 应各预热两层，共 2+2 处')

# ---- 3. 层次：手在末尾，前景原位置仍在，草叶条带在手之后 ----
front_m = re.search(r'if\(s_front\)\s*vita2d_draw_texture\(s_front\s*,\s*0\.0f\s*,\s*0\.0f\)', draw)
chk(front_m is not None, '找不到前景灌木原位置的整图绘制')
hand_at = draw.find('if(s_adventure_starting)')
chk(hand_at > 0, '找不到开始冒险的手绘制块')
if front_m and hand_at > 0:
    chk(front_m.start() < hand_at,
        '手必须画在前景原图之后（前景整图仍按菜单原顺序压成就台）')

strips = re.findall(
    r'vita2d_draw_texture_part_scale\(s_front,\s*\n?\s*'
    r'FRONT_STRIP_([AB])_X,\s*FRONT_STRIP_\1_Y,\s*\n?\s*'
    r'FRONT_STRIP_\1_X,\s*FRONT_STRIP_\1_Y,\s*\n?\s*'
    r'FRONT_STRIP_\1_W,\s*FRONT_STRIP_\1_H,\s*1\.0f,\s*1\.0f\)', draw)
chk(len(strips) == 2 and sorted(strips) == ['A', 'B'],
    '应有 A/B 两条草叶带子重绘，实际 %s' % strips)
if hand_at > 0 and strips:
    chk(draw.index('vita2d_draw_texture_part_scale(s_front,') > hand_at,
        '草叶带子必须画在手之后才能压住手')

# 条带必须避开禅境水壶：素材 191x163 按 WIDE_SX/SY 画在 (274,365)，
# alpha bbox (0,0,166,146) -> 屏幕 (274,365)-(423.5,497.4)
def smacro(name):
    m = re.search(r'^\s*#define\s+%s\s+([0-9.]+)f\s*$' % name, src, re.M)
    return float(m.group(1)) if m else None

ax, aw = smacro('FRONT_STRIP_A_X'), smacro('FRONT_STRIP_A_W')
by = smacro('FRONT_STRIP_B_Y')
chk(ax is not None and aw is not None and ax + aw <= 274.0 + 1e-6,
    'A 带右缘越过禅境水壶左边界 274，会盖住水壶')
chk(by is not None and by >= 497.4,
    'B 带上缘高于禅境水壶底 497.4，会盖住水壶')
chk(smacro('FRONT_STRIP_A_Y') == 410.0 and smacro('FRONT_STRIP_A_H') == 134.0,
    'A 带范围应与前景草叶 bbox 的 y 段一致')
chk(smacro('FRONT_STRIP_B_X') == 274.0 and smacro('FRONT_STRIP_B_W') == 140.0 and
    smacro('FRONT_STRIP_B_H') == 46.0, 'B 带范围被改动')
chk('png_sprite_cache_begin_draw()' in draw and 'png_sprite_cache_end_draw()' in draw,
    '分层绘制缺少纹理缓存 begin/end 包裹')
chk('if(frame>24) frame=24;' in draw, '25 帧上限被改动')

# ---- 4. 数值复核：dx=0 时两层共用锚点，缩放各自生效 ----
# v260 起手层实际 x 另有 -42 偏移，由 check_v260_menu_hand_shift.py 校验；
# 这里复核的是锚点公式本身（偏移前）仍满足「中心 x / 底边 y 不动」。
SCALE = 544.0 / 600.0
MENU_X = (960.0 - 800.0 * SCALE) * 0.5
fw, fh = 232.0, 320.0
old_x = MENU_X + 185.0 * SCALE
old_y = 276.0 * SCALE
old_w, old_h = fw * SCALE, fh * SCALE
old_cx, old_bottom = old_x + old_w / 2, old_y + old_h
for name, mul in (('手层', hand_mul or 0), ('泥土层', dirt_mul or 0)):
    sx = SCALE * mul
    w, h = fw * sx, fh * sx
    x = old_x - (w - old_w) * 0.5
    y = old_y - (h - old_h)
    chk(abs((x + w / 2) - old_cx) < 1e-6, '%s 放大/缩小后中心 x 偏移了' % name)
    chk(abs((y + h) - old_bottom) < 1e-6, '%s 放大/缩小后底边 y 偏移了' % name)
    chk(abs(w / old_w - mul) < 1e-6 and abs(h / old_h - mul) < 1e-6,
        '%s 宽高没有按 %.2f 倍缩放' % (name, mul))
    chk(0.0 <= y + h <= 544.0, '%s 根部跑出屏幕' % name)
if hand_mul and dirt_mul:
    chk(hand_mul > 1.0 > dirt_mul, '手应放大、泥土应缩小，两者不能同向')

# ---- 5. 分层素材 ----
ZEN = 'native/assets/game/zen_v2'
for layer in ('body', 'dirt'):
    pages = sorted(f for f in os.listdir(ZEN)
                   if re.fullmatch(r'selector_hand_%s__part\d{3}\.png' % layer, f)) \
        if os.path.isdir(ZEN) else []
    chk(len(pages) == 7, '%s 层应有 7 页（25 帧 / 4），实际 %d' % (layer, len(pages)))
    if len(pages) == 7:
        try:
            from PIL import Image
            for pg in pages:
                with Image.open(os.path.join(ZEN, pg)) as im:
                    expected_w = 232 if pg.endswith('006.png') else 928
                    chk(im.size == (expected_w, 320),
                        '%s 尺寸应为 %dx320，实际 %s' % (pg, expected_w, im.size))
        except ImportError:
            pass
chk(os.path.exists('tools/pvztool/menu_hand_export_layers.py'),
    '分层烘焙脚本缺失，素材无法重建')
chk(os.path.exists('native/assets/game/menu/main_front_960x544.png'),
    '前景灌木素材缺失')

# ---- 6. 不回归 ----
chk('"SelectorZombieHand"' in src, '开始冒险的僵尸手 BGM 被改动')
chk('s_adventure_start_time>=4.5f' in src, '开始冒险过场时长被改动')
chk(src.count('void menu_draw(void)') == 1, 'menu_draw() 出现多次')

# ---- 7. 括号平衡 ----
t = re.sub(r'/\*.*?\*/|//[^\n]*', '', src, flags=re.S)
t = re.sub(r'"(?:\\.|[^"\\])*"', '""', t)
chk(t.count('{') == t.count('}'),
    'scene_menu.c 花括号不平衡 { %d / } %d' % (t.count('{'), t.count('}')))
chk(t.count('(') == t.count(')'),
    'scene_menu.c 圆括号不平衡 ( %d / ) %d' % (t.count('('), t.count(')')))

print('\n%d 项通过 / %d 项失败' % (ok, fail))
sys.exit(1 if fail else 0)
