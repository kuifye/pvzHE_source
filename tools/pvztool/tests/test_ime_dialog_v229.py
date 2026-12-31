"""v229：接入 PSV 原生系统键盘（SceImeDialog）。

维护者 2026-11-12 追问：「我就是想让他弹psv原生的系统键盘。不行吗？」
—— 行。上一轮把「不弹键盘」理解成「连系统键盘也不弹」，还把
「common dialog 要挂每帧循环」说成「风险不小」，那是过保守的说法：
vita2d 自带 vita2d_common_dialog_update()，SceCommonDialog_stub 本来就在
链接表里，只差 SceIme_stub 一行。真正要注意的只有两点：
  ① main.c 每帧在 vita2d_end_drawing() 之后驱动一次；
  ② IME 弹开期间 input_update() 必须吃掉本帧手柄 / 触摸输入，
     否则在系统键盘上按 ✕/○ 会同时触发游戏里的确定 / 取消。
本测试锁住这两点 + PC 恒空桩 + UTF-16 字符集过滤，防止有人把顺序改回去。
"""
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from pvztool.paths import ROOT

INPUT_H    = ROOT / 'native/src/platform/input.h'
INPUT_C    = ROOT / 'native/src/platform/input.c'
MAIN_C     = ROOT / 'native/src/main.c'
PROFILES_C = ROOT / 'native/src/scenes/scene_profiles.c'
CMAKE      = ROOT / 'native/CMakeLists.txt'
PC_INPUT_C = ROOT.parent / 'pvzpsv-pc' / 'src' / 'pc_input.c'
PC_VITA2D_H = ROOT.parent / 'pvzpsv-pc' / 'include' / 'vita2d.h'
PC_VITA2D_C = ROOT.parent / 'pvzpsv-pc' / 'src' / 'vita2d_pc.c'
PROFILE_C  = ROOT / 'native/src/profile.c'

CC = shutil.which('cc') or shutil.which('gcc')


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


class ImeDialogV229(unittest.TestCase):

    def setUp(self):
        self.h = read(INPUT_H)
        self.vita = read(INPUT_C)
        self.main = read(MAIN_C)
        self.ui = read(PROFILES_C)
        self.pc = read(PC_INPUT_C)

    # ---- 1. 接口与平台分工 ----------------------------------------------
    def test_01_input_h_declares_ime_api(self):
        for decl in ('int  ime_active(void);',
                     'int  ime_open(const char *title, const char *initial, int cap);',
                     'int  ime_poll(char *out, int cap);',
                     'void ime_abort(void);'):
            self.assertIn(decl, self.h, 'input.h 缺声明 ' + decl)
        self.assertIn('SceImeDialog', self.h)
        # 返回码语义必须写在头文件里，场景层按它分流
        for code in ('0 = 键盘还开着', '1 = 用户按了确定', '-1 = 用户取消', '-2 = 本平台没有 IME'):
            self.assertIn(code, self.h, '返回码注释缺 ' + code)

    def test_02_vita_includes_ime_headers(self):
        for hdr in ('psp2/ime_dialog.h', 'psp2/common_dialog.h',
                    'psp2/libime.h', 'psp2/sysmodule.h'):
            self.assertIn('#include <' + hdr + '>', self.vita)

    def test_03_cmake_links_ime_stub(self):
        self.assertIn('SceIme_stub', read(CMAKE))
        self.assertIn('SceCommonDialog_stub', read(CMAKE),
                      'common dialog 的驱动库本来就在链接表里，别删')

    def test_04_pc_cmake_excludes_vita_platform(self):
        """PC 不能编进 ime_dialog.h（那是 Vita 专有头）。"""
        cmake = read(ROOT.parent / 'pvzpsv-pc' / 'CMakeLists.txt')
        self.assertIn('EXCLUDE REGEX', cmake)
        self.assertIn('/platform/', cmake, 'Vita 的 ime_dialog.h 不能进 PC 编译单元')

    def test_05_sysmodule_lazy_loaded(self):
        body = fn_body(self.vita, 'int ime_open(')
        self.assertIn('SCE_SYSMODULE_IME', body)
        self.assertIn('sceSysmoduleLoadModule', body)
        self.assertIn('s_ime_module_loaded', body, '必须只加载一次')

    # ---- 2. IME 参数与结果 ----------------------------------------------
    def test_06_ime_params_match_name_validator(self):
        body = fn_body(self.vita, 'int ime_open(')
        for token in ('sceImeDialogParamInit(&p)', 'SCE_IME_TYPE_BASIC_LATIN',
                      'SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL',
                      'p.maxTextLength = (SceUInt32)(cap - 1)',
                      'p.initialText = s_ime_initial',
                      'p.inputTextBuffer = s_ime_buf',
                      'sceImeDialogInit(&p)'):
            self.assertIn(token, body, 'IME 参数缺 ' + token)
        self.assertIn('SCE_IME_LANGUAGE_ENGLISH', body)
        # 名字校验只收 ASCII 32..126
        self.assertIn('(unsigned char)name[i]<32||(unsigned char)name[i]>126', read(PROFILE_C))

    def test_07_service_collects_result_and_terminates(self):
        body = fn_body(self.vita, 'static void ime_service(')
        for token in ('sceImeDialogGetStatus()', 'SCE_COMMON_DIALOG_STATUS_FINISHED',
                      'sceImeDialogGetResult(&r)', 'SCE_IME_DIALOG_BUTTON_ENTER',
                      'sceImeDialogTerm()', 's_ime_ready = 1'):
            self.assertIn(token, body, 'ime_service 缺 ' + token)

    def test_08_abort_is_async_not_inline_term(self):
        """Abort 后状态要等下一帧 service 收尾，不能在 Abort 当帧直接 Term。"""
        body = fn_body(self.vita, 'void ime_abort(')
        self.assertIn('sceImeDialogAbort()', body)
        self.assertIn('s_ime_aborting = 1', body)
        self.assertNotIn('sceImeDialogTerm()', body)
        self.assertIn('!s_ime_aborting', fn_body(self.vita, 'static void ime_service('),
                      '取消路径不能把 Abort 结果误当成确认')

    def test_09_poll_return_codes(self):
        body = fn_body(self.vita, 'int ime_poll(')
        self.assertIn('return s_ime_active ? 0 : -2;', body)
        self.assertIn('return s_ime_confirmed ? 1 : -1;', body)
        self.assertIn('s_ime_ready = 0;', body, '结果只能被取走一次')

    # ---- 3. 每帧驱动与输入屏蔽 ------------------------------------------
    def test_10_main_drives_common_dialog_in_right_order(self):
        self.assertIn('vita2d_common_dialog_update();', self.main)
        # main.c 里还有别处的 swap_buffers（性能基准等），只比对主循环这一段
        loop = self.main[self.main.index('while (app.scene != SCENE_COUNT)'):]
        i_end = loop.index('vita2d_end_drawing();')
        i_upd = loop.index('vita2d_common_dialog_update();')
        i_swap = loop.index('vita2d_swap_buffers();')
        self.assertLess(i_end, i_upd, '必须在 end_drawing() 之后')
        self.assertLess(i_upd, i_swap, '必须在 swap_buffers() 之前')

    def test_11_input_update_services_ime_first(self):
        body = fn_body(self.vita, 'void input_update(')
        self.assertIn('ime_service();', body)
        self.assertLess(body.index('ime_service();'),
                        body.index('sceCtrlPeekBufferPositive'))

    def test_12_game_input_muted_while_ime_open(self):
        body = fn_body(self.vita, 'void input_update(')
        self.assertIn('if (s_ime_active || s_ime_ready)', body)
        for token in ('inp.pressed = inp.released = inp.held = 0;',
                      'inp.tap = inp.tap_released = inp.touch_down = 0;',
                      'inp.pointer_valid = 0;',
                      's_pad.lx = s_pad.ly = 128;'):
            self.assertIn(token, body, 'IME 弹开时必须屏蔽 ' + token)
        # s_old_buttons 在屏蔽之前照常更新，关闭那一帧才不会冒出 released
        self.assertLess(body.index('s_old_buttons = s_pad.buttons;'),
                        body.index('if (s_ime_active || s_ime_ready)'))

    # ---- 4. 场景层接线 --------------------------------------------------
    def test_13_edit_start_opens_ime_with_chinese_title(self):
        body = fn_body(self.ui, 'static void edit_start(')
        self.assertIn('ime_open(creating?"新建玩家":"重命名玩家",create?NULL:name,(int)sizeof(name));',
                      body)
        self.assertIn('if(!create)snprintf(name,sizeof(name),"%s",profile_name(focus));', body,
                      '重命名要预填当前名字，新建要留空')

    def test_14_ime_poll_precedes_pc_text_channel(self):
        body = fn_body(self.ui, 'void profiles_update(')
        guard = 'if(inp.text_len||inp.key_backspace||inp.key_submit||inp.key_cancel)'
        self.assertLess(body.index('int r=ime_poll(name,(int)sizeof(name));'),
                        body.index(guard),
                        '系统键盘必须先消费，PC 物理键盘通道只能在 -2 降级时启用')
        for token in ('if(r==1){edit_finish();return;}',
                      'if(r==-1){editing=0;return;}',
                      'if(r==0)return;'):
            self.assertIn(token, body, '缺 IME 返回码分支 ' + token)

    def test_15_abort_on_scene_enter_and_edit_exit(self):
        self.assertIn('void profiles_enter(void){load_assets();focus=profile_active();editing=0;message_t=0;ime_abort();}',
                      self.ui)
        self.assertIn('if(!editing && ime_active()){ime_abort();}', self.ui)

    # ---- 5. PC 侧降级 ---------------------------------------------------
    def test_16_pc_stub_returns_minus_two(self):
        body = fn_body(self.pc, 'int  ime_poll(')
        self.assertIn('return -2;', body)
        self.assertIn('return 0;', fn_body(self.pc, 'int  ime_open('))
        self.assertIn('return 0;', fn_body(self.pc, 'int  ime_active('))
        # PC 上 v228 的 SDL 物理键盘通道必须原样保留
        self.assertIn('SDL_StartTextInput()', self.pc)
        self.assertIn('SDL_TEXTINPUT', self.pc)

    def test_17_pc_vita2d_tint_scale_shim(self):
        """并行实例在 scene_menu.c 用了整图 tint_scale，PC shim 必须补上。"""
        self.assertIn('vita2d_draw_texture_tint_scale', read(PC_VITA2D_H))
        body = fn_body(read(PC_VITA2D_C), 'void vita2d_draw_texture_tint_scale(')
        self.assertIn('draw_tinted(', body)
        self.assertIn('texture->w * xs', body)

    # ---- 6. 真编译运行探针：UTF-16 过滤 ----------------------------------
    @unittest.skipUnless(CC, 'C compiler unavailable')
    def test_18_utf16_filter_runtime_probe(self):
        """把两个转换函数原样抠出来编译运行，验证中文标题与非 ASCII 名字过滤。"""
        utf8 = fn_body(self.vita, 'static int utf8_to_wchar(')
        to_ascii = fn_body(self.vita, 'static int wchar_to_ascii(')
        c_src = r'''
#include <stdio.h>
#include <string.h>
typedef unsigned short SceWChar16;
#define IME_CAP 32
''' + utf8 + '\n' + to_ascii + r'''
int main(void) {
    SceWChar16 w[IME_CAP];
    char out[IME_CAP];
    const char *want = "Player4";
    utf8_to_wchar(want, w, IME_CAP);
    for (int i = 0; want[i]; i++) if (w[i] != (unsigned char)want[i]) return 1;
    if (w[7] != 0) return 2;
    wchar_to_ascii(out, sizeof(out), w);
    if (strcmp(out, "Player4")) return 3;
    /* 中文标题「新建玩家」必须转成 BMP 码点，供系统键盘标题栏显示 */
    utf8_to_wchar("\xE6\x96\xB0\xE5\xBB\xBA\xE7\x8E\xA9\xE5\xAE\xB6", w, IME_CAP);
    if (w[0] != 0x65B0 || w[1] != 0x5EFA || w[2] != 0x73A9 ||
        w[3] != 0x5BB6 || w[4] != 0) return 4;
    /* 结果里非 ASCII 与控制字符全部丢掉，只剩 ABC */
    { SceWChar16 mix[8] = { 'A', 0x4E2D, 'B', 9, 'C', 0 };
      wchar_to_ascii(out, sizeof(out), mix);
      if (strcmp(out, "ABC")) return 5; }
    printf("PASS v229 ime utf16 filter\n");
    return 0;
}
'''
        with tempfile.TemporaryDirectory(prefix='pvz-v229-') as tmp:
            c_path = Path(tmp) / 'probe.c'
            exe = Path(tmp) / 'probe'
            c_path.write_text(c_src, encoding='utf-8')
            cp = subprocess.run([CC, '-std=c11', '-O1', '-w', str(c_path), '-o', str(exe)],
                                capture_output=True, text=True)
            self.assertEqual(cp.returncode, 0, 'cc 编译失败:\n' + cp.stderr)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0,
                             '探针断言失败（退出码 %d）:\n%s%s' %
                             (run.returncode, run.stdout, run.stderr))
            self.assertIn('PASS v229 ime utf16 filter', run.stdout)


if __name__ == '__main__':
    unittest.main()
