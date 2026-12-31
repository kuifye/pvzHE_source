"""v230：玩家面板改用维护者给的「整张完整底图」+ 编辑态几何微调。

维护者 2026-11-12 审查预览后要求：
  ① 下面那个 UI 的底图直接用附带的干净整图，别再九宫格拼来拼去；
  ② 输入框收 3px 后文字偏了，按框中心居中；
  ③ 显示 Player4 的框上移 10px、高度改 34px；
  ④ 自绘虚拟键盘整体上移 53px。
本测试锁住整图来源/打包/加载链路 + 四个几何旋钮 + v232 面板中心对齐，防止有人退回拼接或写死 480。
"""
import re
import struct
import unittest
import zlib
from pathlib import Path

from pvztool.paths import ROOT

PROFILES_C = ROOT / 'native/src/scenes/scene_profiles.c'
CMAKE      = ROOT / 'native/CMakeLists.txt'
BUILD_SH   = ROOT / 'native/build.sh'
SRC_PNG    = ROOT / 'assets-src/menu/profile_dialog_full.png'
DST_PNG    = ROOT / 'native/assets/game/menu/profile_dialog_full.png'


def read(path):
    return Path(path).read_text(encoding='utf-8')


def macro(text, name):
    m = re.search(r'#define\s+' + name + r'\s+([0-9.]+)f', text)
    assert m, 'macro missing: ' + name
    return float(m.group(1))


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


def png_rgba(path):
    """纯标准库解 RGBA8 PNG，供底图像素级对账（不依赖 Pillow）。"""
    d = Path(path).read_bytes()
    pos, idat = 8, b''
    while pos < len(d):
        ln = struct.unpack('>I', d[pos:pos + 4])[0]
        typ, data = d[pos + 4:pos + 8], d[pos + 8:pos + 8 + ln]
        pos += 12 + ln
        if typ == b'IHDR':
            w, h, bd, ct = struct.unpack('>IIBB', data[:10])
            assert (bd, ct) == (8, 6), '底图必须是 RGBA8'
        elif typ == b'IDAT':
            idat += data
        elif typ == b'IEND':
            break
    raw = zlib.decompress(idat)
    stride, out, prev, o = w * 4, bytearray(w * h * 4), bytearray(w * 4), 0
    for y in range(h):
        ft = raw[o]
        o += 1
        line = bytearray(raw[o:o + stride])
        o += stride
        for x in range(stride):
            a = line[x - 4] if x >= 4 else 0
            b = prev[x]
            c = prev[x - 4] if x >= 4 else 0
            if ft == 1:
                line[x] = (line[x] + a) & 255
            elif ft == 2:
                line[x] = (line[x] + b) & 255
            elif ft == 3:
                line[x] = (line[x] + ((a + b) >> 1)) & 255
            elif ft == 4:
                pp = a + b - c
                pa, pb, pc = abs(pp - a), abs(pp - b), abs(pp - c)
                pr = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
                line[x] = (line[x] + pr) & 255
        out[y * stride:(y + 1) * stride] = line
        prev = line
    return w, h, out


class ProfilePanelV230(unittest.TestCase):

    def setUp(self):
        self.ui = read(PROFILES_C)

    # ---- 1. 整图资产与打包链路 ------------------------------------------
    def test_01_source_asset_is_full_screen_rgba(self):
        self.assertTrue(SRC_PNG.is_file(), '入库源图缺失 ' + str(SRC_PNG))
        w, h, _ = png_rgba(SRC_PNG)
        self.assertEqual((w, h), (960, 544), '底图必须整屏 960x544，运行时按 (0,0) 原尺寸贴')

    def test_02_runtime_asset_matches_source(self):
        self.assertTrue(DST_PNG.is_file(), 'native/assets 里的运行图缺失，出包会失败')
        self.assertEqual(SRC_PNG.read_bytes(), DST_PNG.read_bytes(),
                         '源图改了要同步到 native/assets（build.sh 会自动拷）')

    def test_03_cmake_packs_full_image(self):
        self.assertIn('FILE assets/game/menu/profile_dialog_full.png '
                      'assets/game/menu/profile_dialog_full.png', read(CMAKE))

    def test_04_build_sh_restores_asset_from_tracked_source(self):
        sh = read(BUILD_SH)
        self.assertIn("PROFILE_FULL_SRC=\"$PROJECT_ROOT/assets-src/menu/profile_dialog_full.png\"", sh)
        self.assertIn('cp "$PROFILE_FULL_SRC" "$PROFILE_FULL_DST"', sh)
        self.assertIn('[ ! -s "$PROFILE_FULL_DST" ] || [ "$PROFILE_FULL_SRC" -nt "$PROFILE_FULL_DST" ]', sh)
        self.assertNotIn('\r\n', sh, 'build.sh 必须保持 LF')

    def test_05_bottom_bar_artifact_removed(self):
        """预览图底部那条选区细框（alpha 156~174）不能进正式贴图。"""
        w, h, px = png_rgba(SRC_PNG)
        bad = 0
        for y in range(500, h):
            for x in range(w):
                i = (y * w + x) * 4
                if tuple(px[i:i + 4]) != (0, 0, 0, 155):
                    bad += 1
        self.assertEqual(bad, 0, '底图下半部应只剩均匀的 alpha=155 压暗遮罩')

    # ---- 2. 运行时单张贴图，不再拼九宫格 --------------------------------
    def test_06_full_texture_loaded_first(self):
        self.assertIn('static vita2d_texture *dialog_full', self.ui)
        body = fn_body(self.ui, 'static void load_assets(')
        self.assertIn('vita2d_load_PNG_file("app0:assets/game/menu/profile_dialog_full.png")', body)
        self.assertLess(body.index('dialog_full=vita2d_load_PNG_file'),
                        body.index('if(!dialog_full)'), '整图必须先加载再决定要不要兜底')

    def test_07_nine_pieces_only_in_fallback(self):
        body = fn_body(self.ui, 'static void load_assets(')
        self.assertIn('if(!dialog_full){', body)
        self.assertLess(body.index('if(!dialog_full){'),
                        body.index('stone[i]=vita2d_load_PNG_file(path)'),
                        '九宫格只能在整图缺失时才加载')

    def test_08_draw_dialog_uses_one_texture(self):
        body = fn_body(self.ui, 'static void draw_dialog(')
        self.assertIn('if(dialog_full){vita2d_draw_texture(dialog_full,0.0f,0.0f);return;}', body)
        self.assertLess(body.index('vita2d_draw_texture(dialog_full,0.0f,0.0f);return;'),
                        body.index('draw_piece(0,'),
                        '主路径必须在九宫格之前 return')
        self.assertLess(body.index('vita2d_draw_texture(dialog_full,0.0f,0.0f);return;'),
                        body.index('vita2d_draw_rectangle(0,0,960,544'),
                        '整图自带压暗遮罩，别再叠一层黑矩形')

    # ---- 3. 四个几何旋钮 ------------------------------------------------
    def test_09_name_box_moved_up_and_shortened(self):
        self.assertEqual(macro(self.ui, 'NAME_BOX_Y'), 130.0)   # 140 - 10
        self.assertEqual(macro(self.ui, 'NAME_BOX_H'), 34.0)    # 52 -> 34
        self.assertEqual(macro(self.ui, 'NAME_BOX_W'), 337.0)   # v228 的收 3px 保留
        self.assertEqual(macro(self.ui, 'NAME_BOX_X'), 303.0)    # 310 - 7，对齐面板中心 473

    def test_10_keyboard_moved_up_53(self):
        self.assertEqual(macro(self.ui, 'KB_Y'), 169.0)         # 222 - 53
        self.assertEqual(macro(self.ui, 'KB_X'), 329.8)         # 336.8 - 7，对齐面板中心 473
        self.assertEqual(macro(self.ui, 'KB_STEP_Y'), 33.6)
        self.assertEqual(macro(self.ui, 'KB_CELL_H'), 28.0)

    def test_11_name_text_is_centered_in_box(self):
        draw = fn_body(self.ui, 'void profiles_draw(')
        self.assertIn('NAME_BOX_X+NAME_BOX_W*0.5f', draw, '文字要按框中心，别写死 480')
        self.assertIn('NAME_BOX_Y+(NAME_BOX_H-NAME_TEXT_PX)*0.5f', draw,
                      '34px 的新高度里要垂直居中')
        self.assertIn('NAME_TEXT_PX/7.0f', draw)
        self.assertNotIn('draw_text_center(480,153', draw, '旧的固定坐标不能留')

    def test_12_keyboard_hit_rect_uses_kb_rc(self):
        upd = fn_body(self.ui, 'void profiles_update(')
        draw = fn_body(self.ui, 'void profiles_draw(')
        self.assertIn('kb_rc(i,&kr,&kc)', upd, '触摸命中必须走 kb_rc 映射')
        self.assertIn('KB_Y+kr*KB_STEP_Y', upd)
        self.assertIn('kb_rc(i,&ky_,&kx_)', draw, '绘制必须走同一个 kb_rc 映射')
        self.assertIn('KB_Y+ky_*KB_STEP_Y', draw)
        self.assertNotIn('i/10)*KB_STEP_Y', upd, 'v231 后键盘不再走默认 i/10 网格')
        self.assertIn('ui_hit_rect(inp.tap_x,inp.tap_y,x,y,KB_CELL_W,KB_CELL_H)', upd)

    # ---- 4. 版面算术探针：新几何必须都落在石牌深色内框里 ----------------
    def test_13_layout_arithmetic(self):
        nx, ny = macro(self.ui, 'NAME_BOX_X'), macro(self.ui, 'NAME_BOX_Y')
        nw, nh = macro(self.ui, 'NAME_BOX_W'), macro(self.ui, 'NAME_BOX_H')
        kx, ky = macro(self.ui, 'KB_X'), macro(self.ui, 'KB_Y')
        cw, sx = macro(self.ui, 'KB_CELL_W'), macro(self.ui, 'KB_STEP_X')
        ch, sy = macro(self.ui, 'KB_CELL_H'), macro(self.ui, 'KB_STEP_Y')
        dx, dy, dt, dh, db = [macro(self.ui, n) for n in ('DX', 'DY', 'DT', 'DH', 'DB')]
        inset_bottom = dy + dh - db - 0.0   # 深色内框下沿（九宫格中间行结束处）
        kb_bottom = ky + 4 * sy + ch
        box_center = nx + nw * 0.5
        kb_center = kx + (9 * sx + cw) * 0.5
        self.assertAlmostEqual(box_center, 471.5, places=3, msg='输入框中心 = 303 + 337/2')
        self.assertAlmostEqual(kb_center, 473.0, places=3, msg='键盘中心对齐 PANEL_CX')
        self.assertLess(ny + nh, ky, '输入框底边不能压到键盘第一行')
        self.assertLess(kb_bottom, inset_bottom,
                        '键盘末行 y=%.1f 必须收进深色内框下沿 %.1f' % (kb_bottom, inset_bottom))
        self.assertGreater(ky, ny, '键盘在框下方')
        self.assertAlmostEqual(ny + (nh - macro(self.ui, 'NAME_TEXT_PX')) * 0.5,
                               138.5, places=3, msg='文字垂直居中后的顶部 y')

    # ---- 5. v231：CANCEL→退出，a/A 移到 OK 正下方（靠右对齐）------------
    def test_14_cancel_relabeled_and_a_a_below_ok(self):
        self.assertIn('i==40?"退出"', self.ui, 'CANCEL 必须改名为 退出')
        self.assertNotIn('i==40?"CANCEL"', self.ui, '旧的 CANCEL 标签应删除')
        self.assertNotIn('"CANCEL"', self.ui, '全文不应再出现 CANCEL 字样')
        # kb_rc 特殊键映射表：_ SP DEL OK 退出 a/A 的列/行；
        # OK=39→(r3,c9)，退出=40→(r4,c8)，a/A=41→(r4,c9) 正好在 OK 正下方。
        self.assertIn('sc[6]={6,7,8,9,8,9}', self.ui, '特殊键列：OK/退出/a/A 在最右两列')
        self.assertIn('sr[6]={3,3,3,3,4,4}', self.ui,
                      'a/A(41) 在第4行第9列，正好在 OK(39,第3行第9列) 正下方')

    # ---- 6. v232：整簇内容对齐到底图面板真实中心 PANEL_CX(473) ------------
    def test_15_panel_cluster_centered_on_panel_cx(self):
        cx = macro(self.ui, 'PANEL_CX')
        self.assertAlmostEqual(cx, 473.0, places=3,
                               msg='PANEL_CX 必须量自底图不透明像素 bbox 265..681 的中心')
        draw = fn_body(self.ui, 'void profiles_draw(')
        # 标题 / 玩家名 / （新建玩家） 都按 PANEL_CX 居中
        self.assertIn('draw_text_center(PANEL_CX,96,', draw, '标题要按面板中心')
        self.assertIn('draw_text_center(PANEL_CX,y+2,', draw, '玩家名要按面板中心')
        self.assertIn('draw_text_center(PANEL_CX,147+profile_count', draw, '新建玩家要按面板中心')
        # 列表框 / 高亮框 / 命中框 的水平中心也必须是 473
        self.assertIn('vita2d_draw_rectangle(312,137,322,192', draw, '外层列表框左移 7px')
        self.assertIn('vita2d_draw_rectangle(316,141,314,184', draw, '内层列表框左移 7px')
        self.assertIn('vita2d_draw_rectangle(319,y,308,19', draw, '高亮框左移 7px')
        upd = fn_body(self.ui, 'void profiles_update(')
        self.assertIn('ui_hit_rect(inp.tap_x,inp.tap_y,319,y,308,19)', upd, '命中框与高亮框一致')
        # 四个石牌按钮左右两列关于 PANEL_CX 对称
        bl, br = macro(self.ui, 'BTN_L'), macro(self.ui, 'BTN_R')
        bw = macro(self.ui, 'BTN_W')
        self.assertAlmostEqual((bl + bw * 0.5 + br + bw * 0.5) * 0.5, cx, places=3,
                              msg='左右两列按钮中心必须关于 PANEL_CX 对称')


if __name__ == '__main__':
    unittest.main()
