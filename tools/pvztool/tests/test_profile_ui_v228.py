"""v228：玩家选择面板 UI 拼合 / 落位 / 软键盘 + PC 物理键盘直输。

维护者 2026-11-12 的原话（四条需求）：
  1. 「四个按钮……是两个图片拼合的，目前没有完全拼上，中间有一个很小的缝。
      帮我彻底拼上。」
  2. 「把确定、取消这两个按钮往上调整9像素，新建、重命名这两个按钮则向下4像素。」
  3. 「可以不弹键盘，而是捕获psv的输入或者电脑的键盘输入吗？当然下面这个键盘
      可以保留，但是要缩小20%，并且左右和新建玩家居中（注意只是左右居中。）」
  4. 「拼合的位置有点不齐……键盘输入右边的框线，那个组件右侧可以要缩小3像素。」

关于第 3 条的 PSV 侧：v228 当时只做了 PC 物理键盘直输，Vita 仍用屏幕软键盘。
维护者随后明确要的是「弹 PSV 原生系统键盘」，已在 **v229** 用 SceImeDialog
接上（见 test_ime_dialog_v229.py）；「PSV 上做不到」是当时的误判，勿再引用。
本测试保留 v228 的几何契约 + PC 文本通道，以及「Vita input.c 每帧清零文本
通道」这条不变量（IME 的结果走独立的 ime_poll()，不挤进逐字符通道）。

v230 追加：维护者审查预览后把面板底图换成整张完整图（不再九宫格拼接），
并把输入框上移 10px / 改高 34px、软键盘上移 53px、名字按框中心绘制。
KB_Y 的旧值 222 已在 v230 被覆盖，本测试随 v230 更新为 169；其余 v228
契约（按钮拼合、缩 80%、只左右居中、收 3px、文本通道）全部保持不变。
详见 test_profile_panel_v230.py。
"""
import re
import unittest
from pathlib import Path

from pvztool.paths import ROOT

PROFILES_C = ROOT / 'native/src/scenes/scene_profiles.c'
INPUT_H    = ROOT / 'native/src/platform/input.h'
INPUT_C    = ROOT / 'native/src/platform/input.c'
# PC 补丁工程在 pvzHE_psv 的同级目录（PC 构建机 / 编译机都挂在同一棵 NAS 树下）
PC_INPUT_C = ROOT.parent / 'pvzpsv-pc' / 'src' / 'pc_input.c'
PROFILE_C  = ROOT / 'native/src/profile.c'


def read(path):
    return Path(path).read_text(encoding='utf-8')


def fn_body(text, signature):
    """从签名起按花括号配平切出函数体。"""
    i = text.find(signature)
    assert i >= 0, '找不到 ' + signature
    open_at = text.index('{', i)
    depth = 0
    for j in range(open_at, len(text)):
        if text[j] == '{':
            depth += 1
        elif text[j] == '}':
            depth -= 1
            if depth == 0:
                return text[i:j + 1]
    raise AssertionError(signature + ' 花括号没有配平')


def macro(text, name):
    m = re.search(r'^#define\s+' + name + r'\s+([0-9.]+)f', text, re.M)
    assert m, '找不到宏 ' + name
    return float(m.group(1))


class ProfileUiV228(unittest.TestCase):

    def setUp(self):
        self.src = read(PROFILES_C)

    # ---- 1. 按钮拼合缝 --------------------------------------------------
    def test_01_button_seam_uses_integer_boundaries(self):
        """四条边界必须 floorf 吸附到整数像素，否则亚像素处必然漏缝。"""
        self.assertIn('#include <math.h>', self.src)
        body = fn_body(self.src, 'static void draw_stone_button(')
        self.assertEqual(body.count('floorf('), 4, '四条接缝边界都要吸附')
        for name in ('x0', 'x1', 'x2', 'x3'):
            self.assertIn(name, body)

    def test_02_button_seam_has_overlap(self):
        """整数边界之外还要 1px 重叠，压掉 GL_LINEAR 的半透明采样边。"""
        body = fn_body(self.src, 'static void draw_stone_button(')
        self.assertIn('const float ov=1.0f', body)
        self.assertIn('x1-ov', body)
        self.assertIn('x2-ov', body)
        self.assertIn('2.0f*ov', body)

    def test_03_button_width_unchanged_by_overlap(self):
        """右块右边界仍是 x3，重叠不能把按钮撑宽。"""
        body = fn_body(self.src, 'static void draw_stone_button(')
        self.assertIn('draw_button_piece(button[2],x2-ov,y,(x3-x2)+ov,h)', body)
        self.assertEqual(body.count('draw_button_piece('), 3)

    def test_04_no_raw_float_seam_left(self):
        """旧的 x+left / x+w-right 直给写法必须彻底消失。"""
        body = fn_body(self.src, 'static void draw_stone_button(')
        self.assertNotIn('x+left,y', body)
        self.assertNotIn('x+w-right,y', body)

    # ---- 2. 按钮落位 ----------------------------------------------------
    def test_05_button_positions(self):
        """上排下移 4px、下排上移 9px；命中框共用同一组宏。"""
        self.assertAlmostEqual(macro(self.src, 'BTN_T'), 369.1, places=3)
        self.assertAlmostEqual(macro(self.src, 'BTN_B'), 407.1, places=3)
        self.assertAlmostEqual(macro(self.src, 'BTN_T') - 365.1, 4.0, places=3)
        self.assertAlmostEqual(macro(self.src, 'BTN_B') - 416.1, -9.0, places=3)
        hits = self.src.count('ui_hit_rect(inp.tap_x,inp.tap_y,BTN_')
        self.assertEqual(hits, 4, '四个按钮命中框都要走 BTN_* 宏')

    # ---- 3. 软键盘缩 20% + 只做左右居中 ---------------------------------
    def test_06_keyboard_scale_is_exactly_80_percent(self):
        pairs = {'KB_CELL_W': 34.0, 'KB_CELL_H': 35.0,
                 'KB_STEP_X': 36.0, 'KB_STEP_Y': 42.0,
                 'KB_FONT': 14.0, 'KB_TEXT_DY': 8.0}
        for name, old in pairs.items():
            self.assertAlmostEqual(macro(self.src, name), old * 0.8, places=3,
                                   msg=name + ' 必须是原值的 80%')

    def test_07_keyboard_horizontally_centered_only(self):
        """总宽 9*step+cell，中心必须落在 PANEL_CX(473)；v230 把 y 从 222 上移 53 到 169。"""
        x = macro(self.src, 'KB_X')
        width = 9 * macro(self.src, 'KB_STEP_X') + macro(self.src, 'KB_CELL_W')
        self.assertAlmostEqual(x + width * 0.5, macro(self.src, 'PANEL_CX'), places=3)
        self.assertAlmostEqual(macro(self.src, 'KB_Y'), 169.0, places=3)
        self.assertAlmostEqual(222.0 - macro(self.src, 'KB_Y'), 53.0, places=3)

    def test_08_keyboard_draw_and_hit_share_constants(self):
        """绘制与命中框必须用同一组 KB_*（v231 起封装进 kb_rc），不能各算各的。"""
        for old in ('302+(i%10)*36', '222+(i/10)*42', 'x,y,34,35', 'x+17,y+8'):
            self.assertNotIn(old, self.src, '还留着旧的硬编码键盘坐标 ' + old)
        self.assertNotIn('KB_X+(i%10)*KB_STEP_X', self.src,
                         'v231 后键盘不再走默认 i/10 网格')
        self.assertGreaterEqual(self.src.count('kb_rc(i,&'), 2,
                                '绘制 / 命中框都要走同一个 kb_rc 映射')
        self.assertGreaterEqual(self.src.count('KB_CELL_W,KB_CELL_H'), 2)

    # ---- 4. 输入框右侧收 3px -------------------------------------------
    def test_09_name_box_right_trim_3px(self):
        self.assertAlmostEqual(macro(self.src, 'NAME_BOX_W'), 337.0, places=3)
        self.assertIn('NAME_BOX_X,NAME_BOX_Y,NAME_BOX_W,NAME_BOX_H', self.src)
        self.assertNotIn('vita2d_draw_rectangle(310,140,340,52', self.src)

    def test_10_trim_location_is_single_constant(self):
        """右侧收边只允许一个旋钮，方便维护者实机微调。"""
        self.assertEqual(self.src.count('#define NAME_BOX_W'), 1)
        self.assertEqual(self.src.count('NAME_BOX_W'), 3, '定义 + 注释 + 使用')

    # ---- 5. 物理键盘直输通道 --------------------------------------------
    def test_11_input_state_has_text_channel(self):
        h = read(INPUT_H)
        for field in ('char  text[32]', 'int   text_len', 'int   key_backspace',
                      'int   key_submit', 'int   key_cancel'):
            self.assertIn(field, h, 'InputState 缺字段 ' + field)

    def test_12_vita_clears_channel_every_frame(self):
        """Vita 无物理键盘：必须每帧清零，否则场景层会重复消费上一帧字符。"""
        body = fn_body(read(INPUT_C), 'void input_update(')
        self.assertIn('inp.text_len = 0; inp.text[0] = 0;', body)
        self.assertIn('inp.key_backspace = inp.key_submit = inp.key_cancel = 0;', body)

    def test_13_pc_feeds_sdl_textinput(self):
        p = read(PC_INPUT_C)
        self.assertIn('SDL_StartTextInput()', p)
        self.assertIn('SDL_TEXTINPUT', p)
        self.assertIn('SDL_KEYDOWN', p)
        self.assertIn('if (c < 32 || c > 126) continue;', p,
                      '非 ASCII 必须丢掉，否则会写出字体显示不出来的名字')
        self.assertIn('inp.text_len = 0; inp.text[0] = 0;', p)
        for sym in ('SDLK_BACKSPACE', 'SDLK_RETURN', 'SDLK_KP_ENTER', 'SDLK_ESCAPE'):
            self.assertIn(sym, p)

    def test_14_charset_matches_profile_validator(self):
        """通道字符集要和 profile.c::valid_name 一致（ASCII 32..126）。"""
        self.assertIn("(unsigned char)name[i]<32||(unsigned char)name[i]>126",
                      read(PROFILE_C))

    def test_15_editing_consumes_text_first(self):
        """编辑态优先吃文本通道并 return，挡掉 z/x/a 被映射成的手柄键。"""
        body = fn_body(self.src, 'void profiles_update(')
        guard = 'if(inp.text_len||inp.key_backspace||inp.key_submit||inp.key_cancel)'
        self.assertEqual(body.count(guard), 1)
        self.assertIn('if(inp.key_cancel){editing=0;return;}', body)
        self.assertIn('if(inp.key_submit){edit_finish();return;}', body)
        self.assertIn('if(inp.key_backspace)', body)
        self.assertIn('name[n]=inp.text[i]', body)
        # 文本分支必须早于手柄方向键 / CROSS / CIRCLE 分支
        self.assertLess(body.index(guard), body.index('input_repeat(SCE_CTRL_LEFT)'))
        self.assertLess(body.index(guard), body.index('SCE_CTRL_CROSS'))


if __name__ == '__main__':
    unittest.main()
