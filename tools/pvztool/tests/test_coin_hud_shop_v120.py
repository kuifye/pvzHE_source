"""v120 金币收集系统「第二种情况」回归（2026-11-07 00:4x 维护者规格）。

规格：商店里还是同一个钱袋 UI（横幅 + $千分位数字），整个 UI 右边缘距
屏幕右边线 93px、依然紧贴下屏幕，且只要在商店界面就始终显示。

覆盖两块：
  1) 真编译 coin_hud.c：商店布局几何、常驻不淡出、每帧驱动的幂等性、
     离开商店按原作 StartHide() 立刻淡出、再进入立刻复活；
  2) 源码契约：常量、app 按 scene 驱动、商店旧裸文本已撤、反编译源码依据。
"""
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / 'native' / 'src'
HUD_H = SRC / 'rendering' / 'coin_hud.h'
HUD_C = SRC / 'rendering' / 'coin_hud.c'
APP = SRC / 'app.c'
SHOP = SRC / 'scenes' / 'scene_shop.c'
DECOMP = ROOT / 'PVZ_Hybrid' / 'pvz_src_decompiled' / 'pvz_src'

VITA2D_STUB = r'''
#ifndef HOST_COIN_HUD_SHOP_VITA2D_H
#define HOST_COIN_HUD_SHOP_VITA2D_H
#include <stdint.h>
typedef struct { int id; } vita2d_texture;
#define RGBA8(r,g,b,a) (((uint32_t)(r)&255u)|(((uint32_t)(g)&255u)<<8)|(((uint32_t)(b)&255u)<<16)|(((uint32_t)(a)&255u)<<24))
vita2d_texture *vita2d_load_PNG_file(const char *p);
int vita2d_texture_get_width(const vita2d_texture *t);
int vita2d_texture_get_height(const vita2d_texture *t);
void vita2d_draw_texture_scale(const vita2d_texture *t,float x,float y,float sx,float sy);
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,float tw,float th,float sx,float sy,unsigned int c);
void vita2d_draw_rectangle(float x,float y,float w,float h,unsigned int c);
#endif
'''

SHOP_PROBE = r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vita2d.h>
#include "coin_hud.h"

static int g_text_calls, g_tex_calls;
static float g_text_x, g_text_y, g_text_px, g_tex_x, g_tex_y, g_tex_sy;
static unsigned int g_text_color, g_tex_color;
static char g_text_str[64];

void draw_text(float x,float y,float px,unsigned int color,const char *str){
 g_text_calls++;g_text_x=x;g_text_y=y;g_text_px=px;g_text_color=color;
 snprintf(g_text_str,sizeof(g_text_str),"%s",str?str:"");
}
vita2d_texture *vita2d_load_PNG_file(const char *p){(void)p;return (vita2d_texture*)1;}
int vita2d_texture_get_width(const vita2d_texture *t){(void)t;return 307;}
int vita2d_texture_get_height(const vita2d_texture *t){(void)t;return 72;}
void vita2d_draw_texture_scale(const vita2d_texture *t,float x,float y,float sx,float sy){
 (void)t;(void)x;(void)y;(void)sx;(void)sy;
}
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,float tw,float th,float sx,float sy,unsigned int c){
 (void)t;(void)tx;(void)ty;(void)tw;(void)th;(void)sx;
 g_tex_calls++;g_tex_x=x;g_tex_y=y;g_tex_sy=sy;g_tex_color=c;
}
void vita2d_draw_rectangle(float x,float y,float w,float h,unsigned int c){
 (void)x;(void)y;(void)w;(void)h;(void)c;
}
static void near(float a,float b){ assert(fabsf(a-b)<0.001f); }

int main(void){
 float shop_left = COIN_HUD_SHOP_LEFT;
 /* 「距离右边线 93 像素」= 横幅右边缘到屏幕右边线，仍贴屏幕底 */
 near(COIN_HUD_SHOP_RIGHT_GAP,93.0f);
 near(shop_left + COIN_HUD_DRAW_WIDTH + 93.0f, COIN_HUD_SCREEN_W);
 near(shop_left, 960.0f - 93.0f - 307.0f*37.0f/72.0f);
 printf("RIGHT GAP OK\n");

 coin_hud_init();
 near(coin_hud_left(),524.0f);        /* 非商店仍是第一种情况的布局 */
 assert(!coin_hud_visible());

 /* 进入商店：常驻 + 换布局 */
 coin_hud_set_persistent(1);
 near(coin_hud_left(),shop_left);
 assert(coin_hud_visible()); near(coin_hud_alpha(),1.0f);
 coin_hud_draw(12345);
 assert(g_tex_calls==1 && g_text_calls==1);
 near(g_tex_x,shop_left); near(g_tex_y,507.0f); near(g_tex_sy,37.0f/72.0f);
 near(g_text_x,shop_left+46.0f); near(g_text_y,517.0f); near(g_text_px,3.0f);
 assert(g_text_color==RGBA8(183,255,95,255));
 assert(g_tex_color==RGBA8(255,255,255,255));
 assert(!strcmp(g_text_str,"$12,345"));
 printf("SHOP GEOM OK\n");

 /* 模拟 app 每帧按 scene 驱动：60 秒后仍满显、位置不变。
    若 set_persistent 不幂等，这里每帧都会把 5s 计时重新拉满。 */
 for(int i=0;i<3600;i++){
   coin_hud_set_persistent(1);
   coin_hud_update(0.016f,12345,0);
 }
 assert(coin_hud_visible()); near(coin_hud_alpha(),1.0f);
 near(coin_hud_left(),shop_left);
 coin_hud_draw(12345);
 assert(g_tex_color==RGBA8(255,255,255,255));  /* 没有任何淡出 */
 printf("STILL OK\n");

 /* 商店里花钱：余额变小，数字跟着变，依旧常驻 */
 coin_hud_update(0.016f,12000,0);
 coin_hud_draw(12000);
 assert(!strcmp(g_text_str,"$12,000"));
 near(coin_hud_alpha(),1.0f);
 printf("SPEND OK\n");

 /* 离开商店：CoinBank.cs:202 StartHide() → timer=0，立刻开始淡出；
    布局回到默认 524。幂等保证这里不会白亮 5 秒。 */
 coin_hud_set_persistent(0);
 near(coin_hud_left(),524.0f);
 coin_hud_update(0.016f,12000,0);
 assert(coin_hud_alpha()<1.0f && coin_hud_alpha()>0.0f);
 for(int i=0;i<400;i++) coin_hud_update(0.016f,12000,0);
 assert(!coin_hud_visible());
 printf("LEAVE OK\n");

 /* 再进商店立刻复活 */
 coin_hud_set_persistent(1);
 assert(coin_hud_visible()); near(coin_hud_alpha(),1.0f);
 printf("REENTER OK\nRESULT PASS\n");
 return 0;
}
'''


def compile_run():
    cc = shutil.which('cc') or shutil.which('gcc')
    if not cc:
        raise unittest.SkipTest('host C compiler unavailable')
    with tempfile.TemporaryDirectory() as td:
        p = Path(td)
        (p / 'psp2').mkdir()
        (p / 'psp2' / 'ctrl.h').write_text('')
        (p / 'vita2d.h').write_text(VITA2D_STUB)
        f = p / 'probe.c'
        f.write_text(SHOP_PROBE)
        incs = [p] + [SRC / x for x in (
            '', 'platform', 'battle', 'animation', 'gameplay', 'debug',
            'rendering', 'scenes', 'audio', 'zen')]
        cmd = [cc, '-std=c11', '-ffunction-sections', '-fdata-sections']
        cmd += ['-I' + str(x) for x in incs]
        cmd += [str(f), str(HUD_C)]
        cmd += ['-Wl,--gc-sections', '-lm', '-o', str(p / 'probe')]
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=str(ROOT))
        assert r.returncode == 0, 'compile failed:\n' + r.stdout + r.stderr
        run = subprocess.run([str(p / 'probe')], capture_output=True, text=True)
        assert run.returncode == 0, 'probe failed:\n' + run.stdout + run.stderr
        return run.stdout


class CoinHudShopBehaviourTest(unittest.TestCase):
    def test_shop_layout_and_persistent_state_machine(self):
        out = compile_run()
        for tag in ('RIGHT GAP OK', 'SHOP GEOM OK', 'STILL OK', 'SPEND OK',
                    'LEAVE OK', 'REENTER OK', 'RESULT PASS'):
            self.assertIn(tag, out)


class CoinHudShopSourceContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hud_h = HUD_H.read_text(encoding='utf-8')
        cls.hud_c = HUD_C.read_text(encoding='utf-8')
        cls.app = APP.read_text(encoding='utf-8')
        cls.shop = SHOP.read_text(encoding='utf-8')

    def _define(self, name, value):
        self.assertRegex(self.hud_h, r'#define\s+' + re.escape(name) + r'\s+' + re.escape(value))

    def test_shop_geometry_constants(self):
        self._define('COIN_HUD_SHOP_RIGHT_GAP', '93.0f')
        self.assertIn('#define COIN_HUD_SHOP_LEFT        (COIN_HUD_SCREEN_W - COIN_HUD_SHOP_RIGHT_GAP - COIN_HUD_DRAW_WIDTH)', self.hud_h)
        self.assertIn('float coin_hud_left(void);', self.hud_h)
        self.assertIn('return s_persistent ? COIN_HUD_SHOP_LEFT : COIN_HUD_LEFT;', self.hud_c)
        # 贴底与数字偏移不随布局变化
        self.assertIn('float left = hud_left();', self.hud_c)
        self.assertIn('draw_text(left + COIN_HUD_TEXT_DX, COIN_HUD_TEXT_TOP, COIN_HUD_TEXT_PX,', self.hud_c)
        self.assertEqual(self.hud_c.count('draw_text('), 1)   # 无描边

    def test_app_drives_persistent_by_scene(self):
        self.assertIn('coin_hud_set_persistent(app.scene == SCENE_SHOP);', self.app)
        self.assertLess(self.app.index('coin_hud_set_persistent(app.scene'),
                        self.app.index('coin_hud_update(dt, app_coin_balance()'))
        # v141：钱袋在 app_draw() 里只给非战斗场景补画；战斗走 battle_render
        # 的 HUD 钩子（必须低于胜利白遮罩），见 test_coin_hud_layer_v141.py。
        self.assertIn('if (app.scene != SCENE_BATTLE) coin_hud_draw(app_coin_balance());', self.app)

    def test_persistent_state_machine_and_single_balance_source(self):
        # 幂等：app 每帧调用，不能反复重置 5s 计时
        self.assertIn('if (s_persistent == on) return;', self.hud_c)
        self.assertIn('s_show_timer = 0.0f;', self.hud_c)   # StartHide
        self.assertIn('if (s_persistent) { s_alpha = 1.0f; return; }', self.hud_c)
        self.assertIn('return s_enabled && (s_persistent || s_alpha > COIN_HUD_HIDE_ALPHA_MIN);', self.hud_c)
        # 商店余额只由钱袋显示，旧裸文本已撤但卡槽信息保留
        self.assertNotIn('金币 %lld', self.shop)
        self.assertIn('卡槽 %d', self.shop)
        self.assertIn('coin_hud_draw(app_coin_balance());', self.app)

    def test_backed_by_decompiled_shop_source(self):
        """商店常驻/位置/离开淡出都不是猜的，直接锁反编译源码字面量。"""
        shop = (DECOMP / 'Shop.cs').read_text(encoding='utf-8')
        bank = (DECOMP / 'CoinBank.cs').read_text(encoding='utf-8')
        self.assertIn('ShowCoinBank(new Vector2(900f, 557f), still: true)', shop)
        self.assertIn('CallDeferred(StringName.op_Implicit("StartHide")', shop)
        self.assertIn('((Control)this).Position = pos;', bank)
        self.assertIn('timer = 10000000000.0;', bank)   # still=true 常驻
        self.assertIn('timer = 0.0;', bank)              # StartHide
        self.assertIn('5.0 * delta', bank)               # 离开后仍走 Lerp 淡出
        for tag in ('Shop.cs:235/487', 'CoinBank.cs:188/197',
                    'Shop.cs:398/483', 'CoinBank.cs:202'):
            self.assertIn(tag, self.hud_h)


if __name__ == '__main__':
    unittest.main()
