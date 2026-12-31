"""v118 金币收集系统「第一种情况」回归（2026-11-06 23:3x 维护者规格）。

覆盖三块：
  1) 钱袋 HUD 的几何 / 颜色 / $千分位 / 显示状态机（真编译 coin_hud.c）；
  2) 点击拾取 → 飞向 (554,524) → 到达才入账（真编译 battle_world.c + battle_actions.c）；
  3) 源码契约：接入点、资产打包、旧裸文本 HUD 已撤。
     商店常驻（第二种情况）由 test_coin_hud_shop_v120.py 覆盖，本文件只锁
     第一种情况的默认 524 布局与收入触发显示。
"""
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / 'native' / 'src'
HUD_H = SRC / 'rendering' / 'coin_hud.h'
HUD_C = SRC / 'rendering' / 'coin_hud.c'
APP = SRC / 'app.c'
WORLD = SRC / 'battle' / 'battle_world.c'
BATTLE_C = SRC / 'battle' / 'battle.c'
ACTIONS = SRC / 'battle' / 'battle_actions.c'
RENDER = SRC / 'battle' / 'battle_render.c'
INTERNAL = SRC / 'battle' / 'battle_internal.h'
CMAKE = ROOT / 'native' / 'CMakeLists.txt'
ASSET = ROOT / 'native' / 'assets' / 'game' / 'coin_bank.png'
# v119：数值不再靠猜，直接锁到杂交版反编译源码
DECOMP = ROOT / 'PVZ_Hybrid' / 'pvz_src_decompiled' / 'pvz_src'

VITA2D_STUB = r'''
#ifndef HOST_COIN_HUD_VITA2D_H
#define HOST_COIN_HUD_VITA2D_H
#include <stdint.h>
typedef struct { int id; } vita2d_texture;
typedef struct { int id; } vita2d_font;
#define RGBA8(r,g,b,a) (((uint32_t)(r)&255u)|(((uint32_t)(g)&255u)<<8)|(((uint32_t)(b)&255u)<<16)|(((uint32_t)(a)&255u)<<24))
vita2d_texture *vita2d_load_PNG_file(const char *p);
int vita2d_texture_get_width(const vita2d_texture *t);
int vita2d_texture_get_height(const vita2d_texture *t);
void vita2d_draw_texture_scale(const vita2d_texture *t,float x,float y,float sx,float sy);
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,float tw,float th,float sx,float sy,unsigned int c);
void vita2d_draw_rectangle(float x,float y,float w,float h,unsigned int c);
#endif
'''

HUD_PROBE = r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vita2d.h>
#include "coin_hud.h"

static int g_text_calls, g_tex_calls, g_rect_calls;
static float g_text_x, g_text_y, g_text_px;
static unsigned int g_text_color;
static char g_text_str[64];
static float g_tex_x, g_tex_y, g_tex_sy;
static unsigned int g_tex_color;

void draw_text(float x,float y,float px,unsigned int color,const char *str){
 g_text_calls++;g_text_x=x;g_text_y=y;g_text_px=px;g_text_color=color;
 snprintf(g_text_str,sizeof(g_text_str),"%s",str?str:"");
}
vita2d_texture *vita2d_load_PNG_file(const char *p){(void)p;return (vita2d_texture*)1;}
int vita2d_texture_get_width(const vita2d_texture *t){(void)t;return 307;}
int vita2d_texture_get_height(const vita2d_texture *t){(void)t;return 72;}
void vita2d_draw_texture_scale(const vita2d_texture *t,float x,float y,float sx,float sy){
 (void)t;g_tex_calls++;g_tex_x=x;g_tex_y=y;g_tex_sy=sy;(void)sx;
}
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,float tw,float th,float sx,float sy,unsigned int c){
 (void)t;(void)tx;(void)ty;(void)tw;(void)th;(void)sx;
 g_tex_calls++;g_tex_x=x;g_tex_y=y;g_tex_sy=sy;g_tex_color=c;
}
void vita2d_draw_rectangle(float x,float y,float w,float h,unsigned int c){
 (void)x;(void)y;(void)w;(void)h;(void)c;g_rect_calls++;
}
static void near(float a,float b){ assert(fabsf(a-b)<0.001f); }

int main(void){
 char b[64];
 coin_hud_format(b,sizeof b,0);            assert(!strcmp(b,"$0"));
 coin_hud_format(b,sizeof b,999);          assert(!strcmp(b,"$999"));
 coin_hud_format(b,sizeof b,1000);         assert(!strcmp(b,"$1,000"));
 coin_hud_format(b,sizeof b,1234567);      assert(!strcmp(b,"$1,234,567"));
 coin_hud_format(b,sizeof b,1000000000LL); assert(!strcmp(b,"$1,000,000,000"));
 coin_hud_format(b,sizeof b,-7);           assert(!strcmp(b,"$0"));
 printf("FMT OK\n");

 coin_hud_init();
 assert(!coin_hud_visible());
 /* 点击拾取的瞬间：钱还在飞，余额没有到账 */
 coin_hud_update(0.016f,12345,1);
 assert(coin_hud_visible());
 coin_hud_draw(12345);
 assert(g_text_calls==1 && g_tex_calls==1 && g_rect_calls==0);
 near(g_text_x,570.0f);                 /* 524 + 46 */
 near(g_text_y,517.0f);                 /* 544 - 6 - 21 */
 near(g_text_px,3.0f);                  /* px*7 = 21px 字高 */
 assert(g_text_color==RGBA8(183,255,95,255));
 assert(!strcmp(g_text_str,"$12,345"));  /* 显示「已有的钱」，不含刚点的币 */
 near(g_tex_x,524.0f); near(g_tex_y,507.0f); near(g_tex_sy,37.0f/72.0f);
 assert(g_tex_color==RGBA8(255,255,255,255));  /* 满显时不透明 */
 printf("GEOM OK\n");

 /* 到账：余额变大、数字更新；原作 AddCoin 不碰 timer，所以不刷新显示 */
 coin_hud_update(0.016f,12395,1);
 coin_hud_draw(12395);
 assert(!strcmp(g_text_str,"$12,395"));
 /* v119 / CoinBank.cs:192,164：5s 满显，之后按 5/s Lerp 淡出而不是硬切 */
 coin_hud_update(4.9f,12395,0);
 assert(coin_hud_visible()); near(coin_hud_alpha(),1.0f);
 coin_hud_update(0.2f,12395,0);          /* 越过 5s 的那一帧仍保持满显 */
 near(coin_hud_alpha(),1.0f);
 coin_hud_update(0.016f,12395,0);        /* 下一帧才开始淡出 */
 assert(coin_hud_visible());
 assert(coin_hud_alpha()<1.0f && coin_hud_alpha()>0.0f);
 coin_hud_draw(12395);
 assert(g_text_color!=RGBA8(183,255,95,255));  /* 文字跟着一起淡 */
 printf("FADE OK\n");
 /* 计时 + 淡出全部耗尽后不再绘制 */
 for(int i=0;i<400;i++) coin_hud_update(0.016f,12395,0);
 assert(!coin_hud_visible());
 int before=g_text_calls; coin_hud_draw(12395); assert(g_text_calls==before);
 /* 胜利结算 / 禅境产币这类没有实体飞行的收入，也靠余额增量触发 */
 coin_hud_update(0.016f,12445,0);
 assert(coin_hud_visible());
 printf("STATE OK\n");
 /* v119：income_pending 是每帧状态，只在上升沿亮一次；飞行的 1 秒内
    不能反复把 5s 计时拉满（原作 Collection() 只调一次 ShowCoinBank） */
 coin_hud_init();
 coin_hud_update(0.016f,100,1);
 for(int i=0;i<62;i++) coin_hud_update(0.016f,100,1);
 coin_hud_update(4.0f,100,1);
 coin_hud_update(0.1f,100,0);
 assert(coin_hud_alpha()<1.0f);
 printf("EDGE OK\nRESULT PASS\n");
 return 0;
}
'''

FLIGHT_PROBE = r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "battle_actions.h"
#include "battle_world.h"
#include "coin_hud.h"
#include "shop_rules.h"

Game g;
float CELL_W=80.0f,CELL_H=98.0f,GRID_Y=75.0f,CAM_X=90.0f,MOWER_WORLD_X=230.0f,GRID_X=260.0f;
void audio_sfx_play(const char*n){(void)n;}
void audio_sfx_play_pick(const char*b,int c){(void)b;(void)c;}

int main(void){
 BattleActions ctx={.world=&g};
 g.state=ST_PLAY;g.sun=100;g.coin_balance=50;
 g.coins[0]=(Coin){.used=1,.kind=COIN_KIND_GOLD,.value=10,.x=300,.y=200};
 assert(battle_actions_collect_coin_point(&ctx,300,200));
 /* 点击瞬间：币还在，只是起飞；余额一分未动 */
 assert(g.coins[0].used && g.coins[0].flying);
 assert(g.sun==100 && g.coin_balance==50 && g.coin_credit==0);
 assert(!battle_actions_collect_coin_point(&ctx,300,200));  /* 飞行中不再命中 */

 /* v119：飞行 1.0 秒（TowerDefenseCoinBase.cs:504），不是阳光的 0.25 秒 */
 battle_world_update_pickups(&g,0.1f);
 assert(g.coins[0].used && g.coins[0].flying==1);
 assert(g.coin_balance==50 && g.coin_credit==0);
 assert(fabsf(g.coins[0].x-300.0f)>1.0f);                  /* 真的在飞 */
 assert(g.coin_pick_events==1);   /* v125：点击事件已记录 */
 for(int i=0;i<5;i++) battle_world_update_pickups(&g,0.1f); /* 累计 0.6s */
 assert(g.coins[0].used && g.coins[0].flying==1 && g.coin_balance==50);
 battle_world_update_pickups(&g,0.2f);                     /* t=0.8：进钱袋即入账 */
 assert(g.coins[0].used && g.coins[0].flying==2);          /* 仍在，转入淡出 */
 assert(fabsf(g.coins[0].x-554.0f)<0.001f);                 /* 终点 (554,524) */
 assert(fabsf(g.coins[0].y-524.0f)<0.001f);
 assert(g.coin_balance==60 && g.coin_credit==10);
 /* 到达后 0.25s 淡出（:575），淡出期间不再入账 */
 battle_world_update_pickups(&g,0.1f);
 assert(g.coins[0].used && g.coins[0].flying==2 && g.coin_balance==60);
 battle_world_update_pickups(&g,0.2f);
 assert(!g.coins[0].used && g.coin_balance==60 && g.coin_credit==10);
 printf("TAP_FLY_CREDIT OK\n");

 /* 圈键全收与商店自动收币同样只触发飞行 */
 memset(&g,0,sizeof(g));g.state=ST_PLAY;g.coin_balance=500;
 g.coins[0]=(Coin){.used=1,.value=50,.x=100,.y=100};
 battle_actions_collect_all(&ctx);
 assert(g.coins[0].used && g.coins[0].flying==1 && g.coin_balance==500);
 battle_world_update_pickups(&g,1.1f);
 assert(g.coins[0].used && g.coins[0].flying==2);
 assert(g.coin_balance==550 && g.coin_credit==50);
 battle_world_update_pickups(&g,0.3f);
 assert(!g.coins[0].used);
 memset(&g,0,sizeof(g));g.state=ST_PLAY;g.rows=5;g.shop_features=SHOP_COIN_COLLECT;
 battle_world_spawn_coin(&g,120,120,COIN_KIND_DIAMOND,100);
 battle_world_update_pickups(&g,0.6f);
 assert(g.coins[0].used && g.coins[0].flying==1 && g.coin_balance==0);
 battle_world_update_pickups(&g,1.1f);
 assert(g.coins[0].used && g.coins[0].flying==2);
 assert(g.coin_balance==100 && g.coin_credit==100);
 battle_world_update_pickups(&g,0.3f);
 assert(!g.coins[0].used);
 printf("ALL_AUTO_CREDIT OK\nRESULT PASS\n");
 return 0;
}
'''


def _cc():
    return shutil.which('cc') or shutil.which('gcc')


def compile_run(code, sources, extra_stub=''):
    cc = _cc()
    if not cc:
        raise unittest.SkipTest('host C compiler unavailable')
    with tempfile.TemporaryDirectory() as td:
        p = Path(td)
        (p / 'psp2').mkdir()
        (p / 'psp2' / 'ctrl.h').write_text('')
        (p / 'vita2d.h').write_text(VITA2D_STUB)
        f = p / 'probe.c'
        f.write_text(code)
        incs = [p] + [SRC / x for x in (
            '', 'platform', 'battle', 'animation', 'gameplay', 'debug',
            'rendering', 'scenes', 'audio', 'zen')]
        cmd = [cc, '-std=c11', '-ffunction-sections', '-fdata-sections']
        cmd += ['-I' + str(x) for x in incs]
        cmd += [str(f)] + [str(SRC / s) for s in sources]
        cmd += ['-Wl,--gc-sections', '-lm', '-o', str(p / 'probe')]
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=str(ROOT))
        assert r.returncode == 0, 'compile failed:\n' + r.stdout + r.stderr
        run = subprocess.run([str(p / 'probe')], capture_output=True, text=True)
        assert run.returncode == 0, 'probe failed:\n' + run.stdout + run.stderr
        return run.stdout


class CoinHudBehaviourTest(unittest.TestCase):
    def test_format_geometry_and_show_state_machine(self):
        out = compile_run(HUD_PROBE, ['rendering/coin_hud.c'])
        self.assertIn('FMT OK', out)
        self.assertIn('GEOM OK', out)
        self.assertIn('FADE OK', out)
        self.assertIn('STATE OK', out)
        self.assertIn('EDGE OK', out)
        self.assertIn('RESULT PASS', out)

    def test_click_flight_then_credit_on_arrival(self):
        out = compile_run(FLIGHT_PROBE,
                          ['battle/battle_world.c', 'battle/battle_actions.c'])
        self.assertIn('TAP_FLY_CREDIT OK', out)
        self.assertIn('ALL_AUTO_CREDIT OK', out)
        self.assertIn('RESULT PASS', out)


class CoinHudSourceContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hud_h = HUD_H.read_text(encoding='utf-8')
        cls.hud_c = HUD_C.read_text(encoding='utf-8')
        cls.app = APP.read_text(encoding='utf-8')
        cls.battle_c = BATTLE_C.read_text(encoding='utf-8')
        cls.world = WORLD.read_text(encoding='utf-8')
        cls.actions = ACTIONS.read_text(encoding='utf-8')
        cls.render = RENDER.read_text(encoding='utf-8')
        cls.internal = INTERNAL.read_text(encoding='utf-8')
        cls.cmake = CMAKE.read_text(encoding='utf-8')

    def _define(self, name, value):
        self.assertRegex(self.hud_h, r'#define\s+' + re.escape(name) + r'\s+' + re.escape(value))

    def test_icon_and_number_geometry(self):
        for name, value in (
                ('COIN_HUD_LEFT', '524.0f'), ('COIN_HUD_HEIGHT', '37.0f'),
                ('COIN_HUD_TEXT_DX', '46.0f'), ('COIN_HUD_TEXT_CENTER_Y', '17.0f'),
                ('COIN_HUD_TEXT_HEIGHT', '21.0f'), ('COIN_HUD_TEXT_BOTTOM_GAP', '6.0f'),
                ('COIN_HUD_TARGET_X', '554.0f'), ('COIN_HUD_TARGET_Y', '524.0f'),
                ('COIN_HUD_TEXT_R', '183'), ('COIN_HUD_TEXT_G', '255'),
                ('COIN_HUD_TEXT_B', '95'), ('COIN_HUD_FLY_SEC', '1.0f'),
                ('COIN_HUD_FADE_SEC', '0.25f'), ('COIN_HUD_SHOW_SEC', '5.0f'),
                ('COIN_HUD_HIDE_LERP', '5.0f')):
            self._define(name, value)
        self.assertNotIn('COIN_HUD_FLY_RATE', self.hud_h)  # 0.25s 飞行是误读
        # 字高 21 / render.c 的 px*7 → px=3；基线距屏幕底 6 → 顶部 517
        self.assertIn('#define COIN_HUD_TEXT_PX            (COIN_HUD_TEXT_HEIGHT / 7.0f)', self.hud_h)
        self.assertIn('#define COIN_HUD_SCREEN_H        544.0f', self.hud_h)
        # v120 起两种布局共用绘制，原点由 hud_left() 决定（默认仍是 524）
        self.assertIn('float left = hud_left();', self.hud_c)
        self.assertIn('vita2d_draw_texture_tint_part_scale(tex, left, COIN_HUD_TOP,', self.hud_c)
        self.assertIn('draw_text(left + COIN_HUD_TEXT_DX, COIN_HUD_TEXT_TOP, COIN_HUD_TEXT_PX,', self.hud_c)
        # 无描边：不能有多次 draw_text 叠字
        self.assertEqual(self.hud_c.count('draw_text('), 1)

    def test_dollar_and_thousand_separator(self):
        self.assertIn("out[k++] = '$';", self.hud_c)
        self.assertIn("out[k++] = ',';", self.hud_c)
        self.assertIn('(n - i) % 3 == 0', self.hud_c)

    def test_show_triggers(self):
        self.assertIn('int rising = income_pending && !s_prev_pending;', self.hud_c)
        self.assertIn('if (rising)', self.hud_c)
        self.assertIn('s_flight_grace', self.hud_c)   # 到账不重置 5s 计时
        self.assertIn('if (s_have_last && balance > s_last_balance)', self.hud_c)
        self.assertIn('coin_hud_set_persistent', self.hud_c)
        # v120：商店常驻已由 app 按 scene 启用，具体契约见 test_coin_hud_shop_v120.py
        self.assertIn('coin_hud_set_persistent(app.scene == SCENE_SHOP);', self.app)

    def test_app_drives_the_hud_and_uses_one_balance_source(self):
        self.assertIn('coin_hud_init();', self.app)
        self.assertIn('coin_hud_update(dt, app_coin_balance(),', self.app)
        self.assertIn('battle_coin_flying()', self.app)
        self.assertIn('coin_hud_draw(app_coin_balance());', self.app)
        self.assertIn('zen.earned_coins', self.app)
        # v141：战斗里钱袋改由 battle_render 的 HUD 钩子绘制（层次必须低于
        # 胜利白遮罩），app_draw() 只给非战斗场景补画。
        # 具体层次契约见 test_coin_hud_layer_v141.py。
        self.assertIn('battle_render_set_hud_hook(app_battle_hud_draw);', self.app)
        self.assertIn('if (app.scene != SCENE_BATTLE) coin_hud_draw(app_coin_balance());', self.app)

    def test_pickup_no_longer_credits_immediately(self):
        body = self.actions.split('static int collect_coin_at(', 1)[1].split('int battle_actions_collect_coin_point', 1)[0]
        self.assertIn('c->flying = 1;', body)
        self.assertIn('if (!c->used || c->flying) continue;', body)
        self.assertNotIn('coin_balance+=', body)
        self.assertNotIn('coin_credit+=', body)
        self.assertNotIn('c->used = 0;', body)
        # 旧裸文本 HUD 已撤，钱袋是唯一余额显示
        self.assertNotIn('金币 %lld', self.render)
        self.assertIn('c->flying == 2', self.render)   # 到达后按 0.25s 淡出

    def test_flight_target_and_coin_struct(self):
        self.assertIn('COIN_HUD_TARGET_X - c->fly_x0', self.world)
        self.assertIn('COIN_HUD_TARGET_Y - c->fly_y0', self.world)
        self.assertIn('dt / COIN_HUD_FLY_SEC', self.world)     # 1 秒飞行
        self.assertIn('dt / COIN_HUD_FADE_SEC', self.world)    # 0.25 秒淡出
        self.assertIn('1.0f - u * u * u', self.world)          # cubic ease-out
        self.assertIn('world->coin_credit += c->value;', self.world)
        self.assertIn('.flying==1', self.battle_c)             # 淡出币不算待收入
        self.assertIn('int flying;', self.internal)
        self.assertIn('float fly_x0, fly_y0;', self.internal)

    def test_asset_and_cmake_wiring(self):
        self.assertIn('src/rendering/coin_hud.c', self.cmake)
        self.assertIn('FILE ../assets-src/coin_bank.png', self.cmake)
        self.assertIn('assets/game/coin_bank.png', self.cmake)
        self.assertTrue(ASSET.exists(), 'coin_bank.png missing')
        head = ASSET.read_bytes()[:26]
        self.assertEqual(head[:8], b'\x89PNG\r\n\x1a\n')
        w, h = struct.unpack('>II', head[16:24])
        self.assertEqual((w, h), (307, 72))   # 维护者给的 2x 图，运行时缩到高 37
        self.assertIn('app0:assets/game/coin_bank.png', self.hud_h)

    def test_authoritative_art_is_versionable(self):
        # native/assets/ 整体不入库（.gitignore /native/* + *.png），而这张图是
        # 维护者给的不可重建人工素材；按工程约定在 assets-src/ 留一份权威源，
        # 两份必须永远一致，否则下次清 work/ 或换机器就会永久丢图。
        src = ROOT / 'assets-src' / 'coin_bank.png'
        self.assertTrue(src.exists(), 'assets-src/coin_bank.png missing')
        self.assertEqual(src.read_bytes(), ASSET.read_bytes(),
                         'coin_bank.png drifted between assets-src/ and native/assets/')

    def test_v125_pick_event_and_arrival_sync(self):
        """点击事件驱动钱袋显示；入账与钱飞进钱袋同帧。"""
        zen = (SRC / 'scenes' / 'scene_zen.c').read_text(encoding='utf-8')
        zen_h = (SRC / 'zen' / 'zen_garden.h').read_text(encoding='utf-8')
        hud_h = HUD_H.read_text(encoding='utf-8')
        internal = INTERNAL.read_text(encoding='utf-8')
        battle_h = (SRC / 'battle' / 'battle.h').read_text(encoding='utf-8')
        # 拾取事件脉冲：战斗 / 禅境各自计数，app 取「本帧计数变了」
        self.assertIn('int coin_pick_events;', internal)
        self.assertIn('coin_pick_events++', self.actions)
        self.assertIn('s_coin_pick_events++', zen)
        self.assertIn('int battle_coin_pick_events(void)', battle_h)
        self.assertIn('int battle_coin_pick_events(void)', BATTLE_C.read_text(encoding='utf-8'))
        self.assertIn('unsigned int zen_coin_pick_events(void)', zen_h)
        self.assertIn('battle_coin_pick_events()', self.app)
        self.assertIn('zen_coin_pick_events()', self.app)
        self.assertIn('picked_now', self.app)
        self.assertIn('s_prev_battle_picks', self.app)
        # battle_start 会 memset(&g,0,...)，计数必须跨局保留
        self.assertIn('g.coin_pick_events = coin_pick_events;',
                    BATTLE_C.read_text(encoding='utf-8'))
        # 入账与「钱飞进钱袋」同帧：位置判据 + 吸附终点
        self.assertIn('#define COIN_HUD_ARRIVE_R', hud_h)
        self.assertIn('COIN_HUD_ARRIVE_R * COIN_HUD_ARRIVE_R', self.world)
        self.assertIn('COIN_HUD_ARRIVE_R * COIN_HUD_ARRIVE_R', zen)
        self.assertIn('c->x = COIN_HUD_TARGET_X;', self.world)

    def test_timings_are_backed_by_decompiled_source(self):
        """v119：5s / 1.0s / 0.25s / 淡出速率都不是猜的，直接锁源码字面量。"""
        bank = (DECOMP / 'CoinBank.cs').read_text(encoding='utf-8')
        base = (DECOMP / 'TowerDefenseCoinBase.cs').read_text(encoding='utf-8')
        # 钱袋：5 秒满显 → 5/s Lerp 淡出到 0.001；商店 still=true 用 1e10 常驻
        self.assertIn('timer = 5.0;', bank)
        self.assertIn('5.0 * delta', bank)
        self.assertIn('0.001f', bank)
        self.assertIn('timer = 10000000000.0;', bank)
        # 钱币：点击先显示钱袋、1.0 秒 Tween 飞行、EASE_OUT+CUBIC、到达后 0.25s 淡出
        self.assertIn('ShowCoinBank()', base)
        self.assertIn('Variant.op_Implicit(1f), 1.0)', base)
        self.assertIn('Variant.op_Implicit(0.0), 0.25)', base)
        self.assertIn('SetEase((EaseType)1)', base)
        self.assertIn('SetTrans((TransitionType)7)', base)
        # 头文件必须写明依据，避免以后再把数字改回「凭感觉」
        for tag in ('CoinBank.cs:192', 'CoinBank.cs:164/57',
                    'TowerDefenseCoinBase.cs:504', 'TowerDefenseCoinBase.cs:575'):
            self.assertIn(tag, self.hud_h)


if __name__ == '__main__':
    unittest.main()
