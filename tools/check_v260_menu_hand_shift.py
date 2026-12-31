#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v260 自检：主菜单僵尸手「只挪手层、泥土层原地不动」。

维护者要求：手的位置左移 42 像素，泥土不要变。
v259 已经把手与泥土拆成两层独立页、各自缩放（1.38 / 0.90），但两层共用
同一个「中心 x / 底边 y 不变」的锚点，所以位置天然重合。v260 给绘制辅助
函数 menu_draw_hand_layer() 增加 dx（960x544 屏幕像素），只有手层传
-HAND_BODY_SHIFT_X，泥土层传 0.0f —— 泥土的缩放与 xy 一律保持 v259 值。

改错了 C 照样能编译、只是画面不对，所以逐项钉死。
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


def macro(name):
    m = re.search(r'^\s*#define\s+%s\s+([0-9.]+)f\s*$' % name, src, re.M)
    return float(m.group(1)) if m else None


# ---- 1. 偏移常量与缩放常量 ----
shift = macro('HAND_BODY_SHIFT_X')
chk(shift is not None and abs(shift - 42.0) < 1e-6,
    'HAND_BODY_SHIFT_X 应为 42.0f（左移 42 屏幕像素），实际 %s' % shift)
chk(abs((macro('HAND_SCALE') or 0) - 1.38) < 1e-6,
    'v260 不应改动手层缩放，仍应为 1.38f')
chk(abs((macro('HAND_DIRT_SCALE') or 0) - 0.90) < 1e-6,
    'v260 不应改动泥土层缩放，仍应为 0.90f')

# ---- 2. 辅助函数：dx 只加在 x 上，不碰 y / 缩放 ----
fn = re.search(
    r'static void menu_draw_hand_layer\(const char \*rel,int frame,float mul,float dx(?:,float dy)?\)\s*\{(.*?)\n\}',
    src, re.S)
chk(fn is not None, '找不到带 dx 参数的 menu_draw_hand_layer()')
if fn:
    body = fn.group(1)
    chk(re.search(r'float sx=SX\*mul,\s*sy=SY\*mul;', body) is not None,
        '缩放不应掺入 dx')
    chk(re.search(r'float x=MENU_X\+185\.0f\*SX-\(w\*sx-w\*SX\)\*0\.5f\+dx;', body) is not None,
        'x 公式应只在锚点末尾 +dx')
    chk(re.search(r'float y=276\.0f\*SY-\(h\*sy-h\*SY\)(?:\+dy)?;', body) is not None,
        'y 公式异常（只允许末尾 +dy，后续会话用它抬泥土层）')
    chk('dx' not in re.sub(r'float x=[^;]+;', '', body),
        'dx 出现在 x 公式以外的地方（可能误加到 y 或尺寸）')

# ---- 3. 两次调用：只有手层带负偏移，泥土层 dx=0 ----
BODY = 'zen_v2/selector_hand_body.png'
DIRT = 'zen_v2/selector_hand_dirt.png'
calls = re.findall(
    r'menu_draw_hand_layer\("([^"]+)"\s*,\s*frame\s*,\s*([A-Z_]+)\s*,\s*([^,)]+)\s*,\s*([^)]*)\)', draw)
chk(len(calls) == 2, 'menu_draw() 里应正好两次分层绘制，实际 %d' % len(calls))
if len(calls) == 2:
    chk(calls[0][0] == BODY and calls[1][0] == DIRT,
        '绘制顺序应为先手后泥土：%s' % calls)
    chk(calls[0][1] == 'HAND_SCALE' and calls[1][1] == 'HAND_DIRT_SCALE',
        '两层缩放被改动：%s' % calls)
    chk(calls[0][2].strip() == '-HAND_BODY_SHIFT_X',
        '手层 dx 应为 -HAND_BODY_SHIFT_X，实际 %r' % calls[0][2].strip())
    chk(calls[0][3].strip() == '0.0f',
        '手层 dy 应为 0.0f，实际 %r' % calls[0][3].strip())
    # v260 时泥土层 dx/dy 都是 0；后续会话可给它独立位移，但不能误用手层宏
    dirt_sx = macro('HAND_DIRT_SHIFT_X') or 0.0
    dirt_sy = macro('HAND_DIRT_SHIFT_Y') or 0.0
    expect_dx = '-HAND_DIRT_SHIFT_X' if dirt_sx else '0.0f'
    expect_dy = '-HAND_DIRT_SHIFT_Y' if dirt_sy else '0.0f'
    chk(calls[1][2].strip() == expect_dx,
        '泥土层 dx 应为 %s（v260 为 0），实际 %r' % (expect_dx, calls[1][2].strip()))
    chk(calls[1][3].strip() == expect_dy,
        '泥土层 dy 应为 %s（v260 为 0），实际 %r' % (expect_dy, calls[1][3].strip()))
    chk('HAND_BODY_SHIFT_X' not in calls[1][2],
        '泥土层误用了手层偏移宏')

# ---- 4. 数值复核：手层左移恰好 42，泥土层与 v259 基准逐项相同 ----
SCALE = 544.0 / 600.0
MENU_X = (960.0 - 800.0 * SCALE) * 0.5
fw, fh = 232.0, 320.0
old_x = MENU_X + 185.0 * SCALE
old_y = 276.0 * SCALE
old_w, old_h = fw * SCALE, fh * SCALE
old_cx, old_bottom = old_x + old_w / 2, old_y + old_h


def rect(mul, dx, dy=0.0):
    sx = SCALE * mul
    w, h = fw * sx, fh * sx
    x = old_x - (w - old_w) * 0.5 + dx
    y = old_y - (h - old_h) + dy
    return x, y, w, h


# v260 时泥土层不动（两个宏不存在 → 0）；后续会话给它加了独立位移，
# 这里按源码当前值自适应，只复核「手层 -42」与「泥土只按自己的宏移动」。
dirt_sx = macro('HAND_DIRT_SHIFT_X') or 0.0
dirt_sy = macro('HAND_DIRT_SHIFT_Y') or 0.0
hb = rect(1.38, -(shift or 0))
hd = rect(0.90, -dirt_sx, -dirt_sy)
hb_cx, hd_cx = hb[0] + hb[2] / 2, hd[0] + hd[2] / 2
chk(abs(hb_cx - (old_cx - 42.0)) < 1e-6,
    '手层中心 x 应比原锚点少 42，实际 %.4f vs %.4f' % (hb_cx, old_cx - 42.0))
chk(abs((hb_cx - hd_cx) + (42.0 - dirt_sx)) < 1e-6,
    '手层与泥土层中心的横向差应为 42 - 泥土位移 %.1f' % dirt_sx)
chk(abs(hd_cx - (old_cx - dirt_sx)) < 1e-6,
    '泥土层中心 x 只应按 HAND_DIRT_SHIFT_X 移动')
chk(abs(hd[2] - fw * SCALE * 0.90) < 1e-6 and
    abs(hd[3] - fh * SCALE * 0.90) < 1e-6,
    '泥土层尺寸不许变（仍为 0.90 倍）')
chk(abs(hb[1] + hb[3] - old_bottom) < 1e-6,
    '手层底边仍应落在原锚点')
chk(abs(hd[1] + hd[3] - (old_bottom - dirt_sy)) < 1e-6,
    '泥土层底边只应按 HAND_DIRT_SHIFT_Y 上移')
chk(hb[0] >= 0.0 and hb[0] + hb[2] <= 960.0 and
    hb[1] + hb[3] <= 544.0,
    '左移后手层跑出屏幕')

# ---- 5. 前景草叶 / 层次 / 预热不回归 ----
for name, val in (('FRONT_STRIP_A_X', 0.0), ('FRONT_STRIP_A_W', 274.0),
                  ('FRONT_STRIP_A_Y', 410.0), ('FRONT_STRIP_B_X', 274.0),
                  ('FRONT_STRIP_B_Y', 498.0), ('FRONT_STRIP_B_H', 46.0)):
    chk(macro(name) == val, '%s 被改动（草叶带子应保持 v259 值）' % name)
chk('if(s_front) vita2d_draw_texture(s_front,0.0f,0.0f);' in draw,
    '前景原图绘制位置被改动')
hand_at = draw.find('if(s_adventure_starting)')
chk(hand_at > 0 and draw.find('FRONT_STRIP_A_X') > hand_at,
    '草叶带子必须在手之后重绘才能压住手根')
chk(src.count('png_sprite_page_request_ex("%s",25,frame,0)' % BODY) == 2 and
    src.count('png_sprite_page_request_ex("%s",25,frame,0)' % DIRT) == 2,
    '两层预热请求被改动')
chk('"SelectorZombieHand"' in src and 's_adventure_start_time>=4.5f' in src,
    '开始冒险的 BGM / 4.5s 过场被改动')

# ---- 6. 离线预览脚本同步 ----
PREVIEW = 'tools/preview_main_menu.py'
pv = rd(PREVIEW)
chk(re.search(r'^HAND_BODY_SHIFT_X\s*=\s*42\.0\s*$', pv, re.M) is not None,
    'preview_main_menu.py 未同步 42.0 偏移常量')
chk(re.search(r'\(HAND_BODY,\s*HAND_SCALE,\s*-HAND_BODY_SHIFT_X\s*,\s*0\.0\)', pv) is not None,
    '预览脚本手层未应用 -42 偏移')
chk(re.search(r'\(HAND_DIRT,\s*HAND_DIRT_SCALE,[^)]*\)', pv) is not None,
    '预览脚本泥土层绘制参数缺失')
chk(re.search(r'x\s*=\s*HAND_X\s*-\s*\(w\s*-\s*frame\.width\s*\*\s*SCALE\)\s*\*\s*0\.5\s*\+\s*dx', pv) is not None,
    '预览脚本 x 公式未叠加 dx')
chk(re.search(r'y\s*=\s*HAND_Y\s*-\s*\(h\s*-\s*frame\.height\s*\*\s*SCALE\)\s*\+\s*dy', pv) is not None,
    '预览脚本 y 公式未叠加 dy')

# ---- 7. 素材与括号 ----
for layer in ('body', 'dirt'):
    pages = [f for f in os.listdir('native/assets/game/zen_v2')
             if re.fullmatch(r'selector_hand_%s__part\d{3}\.png' % layer, f)]
    chk(len(pages) == 7, '%s 层应有 7 页，实际 %d' % (layer, len(pages)))
t = re.sub(r'/\*.*?\*/|//[^\n]*', '', src, flags=re.S)
t = re.sub(r'"(?:\\.|[^"\\])*"', '""', t)
chk(t.count('{') == t.count('}'), 'scene_menu.c 花括号不平衡')
chk(t.count('(') == t.count(')'), 'scene_menu.c 圆括号不平衡')

print('\n%d 项通过 / %d 项失败' % (ok, fail))
sys.exit(1 if fail else 0)
