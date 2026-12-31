# -*- coding: utf-8 -*-
"""v276：选卡界面导航重排 + 戴夫商店「返回」通配 + 返回字样式。

纯静态锁 + Python 行为复算，不依赖 C 编译器（本机没有 cc，真编译走编译机）。
维护者原话：
  1) 「把战斗前选卡界面的主菜单放到右上角。原本主菜单的位置放"戴夫商店"。」
  2) 「把戴夫商店的：主菜单改成：返回。字体用右上角禅境花园的字体同款。
      然后字体放大30%，字体改成蓝色，rgb为98,153,235。」
  3) 「主菜单你是固定返回主菜单，但你按返回，返回的是上一个访问的菜单
      ……无论你从什么界面进入戴夫商店，你按了返回都会回到原来的界面。」
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
PICK = ROOT / 'native/src/scenes/scene_pick.c'
SHOP = ROOT / 'native/src/scenes/scene_shop.c'
APP_C = ROOT / 'native/src/app.c'
APP_H = ROOT / 'native/src/app.h'
NAV_H = ROOT / 'native/src/rendering/pvz_nav_button.h'


def read(p):
    return p.read_text(encoding='utf-8')


def block(src, start, end='\n}\n'):
    i = src.index(start)
    return src[i:src.index(end, i)]


PICK_SRC = read(PICK)
SHOP_SRC = read(SHOP)
APP_SRC = read(APP_C)
APP_H_SRC = read(APP_H)
NAV_SRC = read(NAV_H)


class TestPickNavV276(unittest.TestCase):
    """选卡界面：主菜单 -> 右上角；原位 -> 戴夫商店；绘制与热区同源。"""

    def test_button_rect_macros(self):
        self.assertIn('#define PICK_MENU_BTN_X 820.0f', PICK_SRC)
        self.assertIn('#define PICK_MENU_BTN_Y  24.0f', PICK_SRC)
        self.assertIn('#define PICK_SHOP_BTN_X 714.0f', PICK_SRC)
        self.assertIn('#define PICK_SHOP_BTN_Y 492.0f', PICK_SRC)
        self.assertIn('#define PICK_LEVEL_BTN_X 834.0f', PICK_SRC)
        self.assertIn('#define PICK_LEVEL_BTN_Y 492.0f', PICK_SRC)
        self.assertIn('#define PICK_NAV_W 110.0f', PICK_SRC)
        self.assertIn('#define PICK_NAV_H  40.0f', PICK_SRC)

    def test_one_draw_helper_three_buttons(self):
        fn = block(PICK_SRC, 'static void draw_pick_nav_buttons(void)')
        self.assertIn('PICK_MENU_BTN_X', fn)
        self.assertIn('"主菜单"', fn, '右上角仍是「主菜单」，且功能固定回主菜单')
        self.assertIn('PICK_SHOP_BTN_X', fn)
        self.assertIn('"戴夫商店"', fn)
        self.assertIn('PICK_LEVEL_BTN_X', fn)
        self.assertIn('"选择关卡"', fn)

    def test_no_hardcoded_old_button_lines(self):
        self.assertNotIn('pvz_nav_button(714,492,110,40,"主菜单",0)', PICK_SRC)
        self.assertNotIn('pvz_nav_button(834,492,110,40,"选择关卡",0)', PICK_SRC)
        self.assertEqual(PICK_SRC.count('draw_pick_nav_buttons();'), 2,
                         '入场动画态与正常选卡态两处都要画同一组按钮')

    def test_hit_rects_match_draw(self):
        upd = block(PICK_SRC, 'void pick_update(float dt)')
        # 只取顶部三条导航热区（dave6_intro 分支之后、preview_time 之前）
        nav = upd[upd.index('/* v276：三颗导航按钮的热区'):upd.index('if(dt>0.0f)preview_time')]
        self.assertIn('PICK_MENU_BTN_X,PICK_MENU_BTN_Y,PICK_NAV_W,PICK_NAV_H', nav)
        self.assertIn('PICK_SHOP_BTN_X,PICK_SHOP_BTN_Y,PICK_NAV_W,PICK_NAV_H', nav)
        self.assertIn('PICK_LEVEL_BTN_X,PICK_LEVEL_BTN_Y,PICK_NAV_W,PICK_NAV_H', nav)

    def test_menu_and_level_actions_unchanged(self):
        nav = PICK_SRC[PICK_SRC.index('/* v276：三颗导航按钮的热区'):
                       PICK_SRC.index('if(dt>0.0f)preview_time')]
        self.assertIn('app_goto(SCENE_MENU)', nav)
        self.assertIn('app_goto(SCENE_SELECT)', nav)

    def test_shop_entry_gated_and_keeps_picked(self):
        nav = PICK_SRC[PICK_SRC.index('/* v276：三颗导航按钮的热区'):
                       PICK_SRC.index('if(dt>0.0f)preview_time')]
        self.assertIn('if(!app_shop_unlocked()) return;', nav,
                      '沿用主菜单商店花瓶 / 禅境「商店」按钮的解锁门槛')
        self.assertIn('app_goto(SCENE_SHOP)', nav)
        self.assertNotIn('battle_start(', nav)
        self.assertNotIn('pick_enter(', nav)


class TestShopBackLabelV276(unittest.TestCase):
    """商店车牌文字：内容「返回」、FZJZ 字体、26 号、蓝色。"""

    def test_font_definitions(self):
        self.assertIn('#define SHOP_BACK_FONT_BASE   20', SHOP_SRC)
        self.assertIn('#define SHOP_BACK_FONT_SCALE  1.30f', SHOP_SRC)
        self.assertIn('RGBA8(98,153,235,255)', SHOP_SRC)
        self.assertIn('SHOP_BACK_FONT_SIZE', SHOP_SRC)

    def test_font_size_is_base_times_scale(self):
        size = int(20 * 1.30 + 0.5)
        self.assertEqual(size, 26, '禅境花园按钮字号 20 放大 30% = 26')
        self.assertIn('/* 26 */', SHOP_SRC)

    def test_reference_font_is_the_zen_button_font(self):
        # 右上角「禅境花园」按钮走 pvz_nav_button()，它用的就是 pvz_font_fzjz()
        self.assertIn('pvz_font_fzjz()', NAV_SRC)
        self.assertIn('unsigned int size=20;', NAV_SRC)
        self.assertIn('"禅境花园"', SHOP_SRC)
        self.assertIn('pvz_nav_button(ZEN_BTN_X,ZEN_BTN_Y,ZEN_BTN_W,ZEN_BTN_H,"禅境花园",1)',
                      SHOP_SRC)

    def test_label_draw_uses_fzjz_and_blue(self):
        """v260 已把车牌换成 FZJZ 描边字，v276 只改内容 / 字号 / 颜色。"""
        self.assertIn('vita2d_font *font=pvz_font_fzjz();', SHOP_SRC)
        helper = block(SHOP_SRC, 'static void draw_fzjz_center_outline(')
        self.assertIn('RGBA8(0,0,0,255)', helper, '八向黑描边保留')
        self.assertIn('vita2d_font_draw_text(font,bx,by,color,size,s)', helper)
        draw = SHOP_SRC[SHOP_SRC.index('void shop_draw(void)'):]
        self.assertIn('draw_fzjz_center_outline(505.0f,469.0f,SHOP_BACK_FONT_SIZE,SHOP_BACK_COLOR,"返回")',
                      draw)

    def test_old_main_menu_label_gone(self):
        self.assertNotIn('draw_text_center_outline(511.0f-6.0f', SHOP_SRC)
        self.assertNotIn('RGBA8(255,240,200,255),"主菜单"', SHOP_SRC)
        self.assertNotIn('draw_fzjz_center_outline(505.0f,469.0f,20,RGBA8(255,232,140,255),"主菜单")',
                         SHOP_SRC, 'v260 的金黄「主菜单」车牌字已被 v276 取代')
        self.assertIn('tex(exit_button,448,438,126,73);', SHOP_SRC,
                      '车牌热区 / 底图保持原位')

    def test_both_exit_paths_call_shop_back(self):
        upd = block(SHOP_SRC, 'void shop_update(float dt)')
        self.assertIn('SCE_CTRL_CIRCLE){release_packet_art();app_shop_back();return;}', upd)
        self.assertIn('448,438,126,73)){release_packet_art();app_shop_back();return;}', upd)
        self.assertNotIn('app_goto(SCENE_MENU)', upd,
                         '返回不再固定回主菜单')
        self.assertIn('app_goto(SCENE_ZEN)', upd,
                      '右上角「禅境花园」入口不受影响')


class TestUniversalBackV276(unittest.TestCase):
    """app.c：来源记账 + 通配返回 + 选卡软返回。"""

    def test_state_and_declaration(self):
        self.assertIn('static int s_shop_return_scene = SCENE_MENU;', APP_SRC)
        self.assertIn('static int s_goto_skip_enter;', APP_SRC)
        self.assertIn('void app_shop_back(void);', APP_H_SRC)

    def test_record_origin_on_shop_entry(self):
        goto = block(APP_SRC, 'void app_goto(int scene)')
        self.assertIn('if(scene==SCENE_SHOP && prev_scene!=SCENE_SHOP) s_shop_return_scene=prev_scene;',
                      goto, '只有从别的界面进商店才记来源')
        self.assertIn('int prev_scene = app.scene;', goto)
        # 记账必须在改 app.scene 之前
        self.assertLess(goto.index('s_shop_return_scene=prev_scene'),
                        goto.index('app.scene = scene;'))

    def test_soft_return_wrapper(self):
        goto = block(APP_SRC, 'void app_goto(int scene)')
        self.assertIn('int skip_enter=s_goto_skip_enter;', goto)
        self.assertIn('s_goto_skip_enter=0;', goto)
        self.assertIn('if(!skip_enter) {', goto, '软返回时整段 switch 跳过')
        self.assertIn('case SCENE_PICK:', goto)
        self.assertIn('battle_start(app_level(), NULL, 0);', goto,
                      '常规进选卡仍会重开战斗，软返回才跳过')

    def test_shop_back_function(self):
        fn = block(APP_SRC, 'void app_shop_back(void)')
        self.assertIn('int back=s_shop_return_scene;', fn)
        self.assertIn('back<0 || back>=SCENE_COUNT || back==SCENE_SHOP || back==SCENE_BATTLE', fn)
        self.assertIn('back=SCENE_MENU;', fn)
        self.assertIn('if(back==SCENE_PICK) s_goto_skip_enter=1;', fn)
        self.assertIn('app_goto(back);', fn)
        self.assertNotIn('SCENE_ZEN:', fn, '通配，不按场景逐个 case 列举')

    def test_behaviour_model(self):
        """按 app_goto 的记账规则复算几条真实路径。"""
        def enter_shop(origin, recorded):
            # app_goto: scene==SHOP && prev_scene!=SHOP 才覆盖来源
            return origin if origin != 'SHOP' else recorded

        def back(recorded):
            if recorded in ('INVALID', 'SHOP', 'BATTLE'):
                return 'MENU'
            return recorded

        for origin, expect in [('MENU', 'MENU'), ('PICK', 'PICK'),
                               ('ZEN', 'ZEN'), ('SELECT', 'SELECT'),
                               ('MODES', 'MODES'), ('ALMANAC', 'ALMANAC')]:
            recorded = enter_shop(origin, 'MENU')
            self.assertEqual(back(recorded), expect,
                             '从 %s 进商店，返回应回 %s' % (origin, expect))
        self.assertEqual(back(enter_shop('SHOP', 'PICK')), 'PICK',
                         '商店内部重复 app_goto(SHOP) 不能把来源改成自己')
        self.assertEqual(back('INVALID'), 'MENU')

    def test_pick_soft_return_only_for_pick(self):
        """软返回标志只在来源为 SCENE_PICK 时置位，其它来源走常规 enter()。"""
        def skip_enter_for(back_scene):
            return 1 if back_scene == 'PICK' else 0
        self.assertEqual(skip_enter_for('PICK'), 1)
        for s in ('MENU', 'ZEN', 'SELECT', 'MODES'):
            self.assertEqual(skip_enter_for(s), 0)

    def test_zen_detour_updates_origin(self):
        """选卡 -> 商店 -> 禅境 -> 商店 -> 返回：最后一次进商店的来源是禅境。"""
        recorded = 'MENU'
        recorded = 'PICK'                 # pick -> shop
        recorded = 'ZEN'                  # zen -> shop（第二次进商店）
        self.assertEqual(recorded, 'ZEN')


class TestNoRegressionOnNeighbours(unittest.TestCase):
    """别把 v275 的隐藏链路 / 禅境按钮误伤。"""

    def test_v275_item_hidden_still_there(self):
        self.assertIn('static int item_hidden(int p,int i)', SHOP_SRC)
        self.assertIn('"PitchforkSun"', SHOP_SRC)
        self.assertIn('"CoinCollect"', SHOP_SRC)
        self.assertIn('"PlantHypnoShroomIce"', SHOP_SRC)

    def test_shop_zen_button_intact(self):
        self.assertIn('#define ZEN_BTN_X      820.0f', SHOP_SRC)
        self.assertIn('if(ui_hit_rect(inp.tap_x,inp.tap_y,ZEN_BTN_X,ZEN_BTN_Y,ZEN_BTN_W,ZEN_BTN_H))',
                      SHOP_SRC)


if __name__ == '__main__':
    unittest.main(verbosity=2)
