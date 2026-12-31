"""v141 钱袋 HUD 的「层次 + 归属」回归（2026-11-08 用户反馈）。

两个现象：
  1) 胜利后全场渐白，但右下角的钱袋「$数字」面板没被白遮罩盖住 —— 它以前
     由 app_draw() 画在所有场景之后，层次比战斗里的结算遮罩还高。
  2) 出现「下一关」按钮的奖励结算页上，钱袋还挂着不走 —— 它属于战斗内 HUD，
     结算页不该有。

契约：
  A. 钱袋在战斗里改由 battle_render 的 HUD 钩子绘制，调用点卡在
     「推车金币之后、终场白遮罩（失败是黑幕）之前」；
  B. app_draw() 只给非战斗场景补画，避免双画又跑到遮罩上面；
  C. 钱袋只属于有金币收入的场景（BATTLE / ZEN / SHOP），奖励结算页等由
     coin_hud_set_enabled(0) 关掉，且不把 5s 计时带回战斗。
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
RENDER = SRC / 'battle' / 'battle_render.c'
RENDER_H = SRC / 'battle' / 'battle_render.h'
AWARD = SRC / 'scenes' / 'scene_award.c'

VITA2D_STUB = r'''
#ifndef HOST_HUD_LAYER_V141_VITA2D_H
#define HOST_HUD_LAYER_V141_VITA2D_H
#include <stdint.h>
typedef struct { int id; } vita2d_texture;
#define RGBA8(r,g,b,a) (((uint32_t)(r)&255u)|(((uint32_t)(g)&255u)<<8)|(((uint32_t)(b)&255u)<<16)|(((uint32_t)(a)&255u)<<24))
vita2d_texture *vita2d_load_PNG_file(const char *p);
int vita2d_texture_get_width(const vita2d_texture *t);
int vita2d_texture_get_height(const vita2d_texture *t);
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,float tw,float th,float sx,float sy,unsigned int c);
void vita2d_draw_rectangle(float x,float y,float w,float h,unsigned int c);
#endif
'''

# 只关心「有没有画」，几何细节由 test_coin_hud_v118.py 覆盖。
LAYER_PROBE = r'''
#include <assert.h>
#include <stdio.h>
#include <vita2d.h>
#include "coin_hud.h"

static int g_draws;

void draw_text(float x,float y,float px,unsigned int c,const char *s){(void)x;(void)y;(void)px;(void)c;(void)s;g_draws++;}
vita2d_texture *vita2d_load_PNG_file(const char *p){(void)p;return (vita2d_texture*)1;}
int vita2d_texture_get_width(const vita2d_texture *t){(void)t;return 307;}
int vita2d_texture_get_height(const vita2d_texture *t){(void)t;return 72;}
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,float tw,float th,float sx,float sy,unsigned int c){
 (void)t;(void)x;(void)y;(void)tx;(void)ty;(void)tw;(void)th;(void)sx;(void)sy;(void)c;g_draws++;
}
void vita2d_draw_rectangle(float x,float y,float w,float h,unsigned int c){
 (void)x;(void)y;(void)w;(void)h;(void)c;g_draws++;
}

static void paint(int64_t bal){ int before=g_draws; coin_hud_draw(bal); assert(g_draws>before); }
static void no_paint(int64_t bal){ int before=g_draws; coin_hud_draw(bal); assert(g_draws==before); }

int main(void){
 coin_hud_init();
 /* 战斗中拾取：亮 */
 coin_hud_update(0.016f,500,1);
 assert(coin_hud_visible()); paint(500);
 printf("BATTLE_VISIBLE OK\n");

 /* 进奖励结算页：立刻收起，连这一帧的绘制都不该发生 */
 coin_hud_set_enabled(0);
 assert(!coin_hud_visible()); no_paint(500);
 printf("AWARD_HIDDEN OK\n");

 /* 关着的时候有收入（含拾取上升沿）也不许点亮 */
 coin_hud_update(0.016f,900,0);
 assert(!coin_hud_visible());
 coin_hud_update(0.016f,900,1);
 assert(!coin_hud_visible());
 printf("NO_SHOW_WHILE_OFF OK\n");

 /* 回到战斗：旧计时已清空，不会一进战斗就亮一下 */
 coin_hud_set_enabled(1);
 assert(!coin_hud_visible()); no_paint(900);
 /* 只有真实的新收入才亮 */
 coin_hud_update(0.016f,950,0);
 assert(coin_hud_visible()); paint(950);
 printf("REENABLE_CLEAN OK\n");

 /* 商店常驻同样受 enable 闸门约束（结算页不会被 persistent 顶穿） */
 coin_hud_set_persistent(1);
 assert(coin_hud_visible()); paint(950);
 coin_hud_set_enabled(0);
 assert(!coin_hud_visible()); no_paint(950);
 coin_hud_set_persistent(0);
 coin_hud_set_enabled(1);
 printf("PERSISTENT_GATED OK\nRESULT PASS\n");
 return 0;
}
'''


def _cc():
    return shutil.which('cc') or shutil.which('gcc')


def compile_run(code, sources):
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
        incs = [p] + [SRC / x for x in ('', 'platform', 'rendering', 'battle')]
        cmd = [cc, '-std=c11', '-ffunction-sections', '-fdata-sections']
        cmd += ['-I' + str(x) for x in incs]
        cmd += [str(f)] + [str(SRC / s) for s in sources]
        cmd += ['-Wl,--gc-sections', '-lm', '-o', str(p / 'probe')]
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=str(ROOT))
        assert r.returncode == 0, 'compile failed:\n' + r.stdout + r.stderr
        run = subprocess.run([str(p / 'probe')], capture_output=True, text=True)
        assert run.returncode == 0, 'probe failed:\n' + run.stdout + run.stderr
        return run.stdout


class CoinHudLayerBehaviourTest(unittest.TestCase):
    def test_enable_gate_hides_hud_outside_income_scenes(self):
        out = compile_run(LAYER_PROBE, ['rendering/coin_hud.c'])
        for tag in ('BATTLE_VISIBLE OK', 'AWARD_HIDDEN OK', 'NO_SHOW_WHILE_OFF OK',
                    'REENABLE_CLEAN OK', 'PERSISTENT_GATED OK', 'RESULT PASS'):
            self.assertIn(tag, out)


class CoinHudLayerSourceContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hud_h = HUD_H.read_text(encoding='utf-8')
        cls.hud_c = HUD_C.read_text(encoding='utf-8')
        cls.app = APP.read_text(encoding='utf-8')
        cls.render = RENDER.read_text(encoding='utf-8')
        cls.render_h = RENDER_H.read_text(encoding='utf-8')
        cls.award = AWARD.read_text(encoding='utf-8')

    def test_hook_declared_and_drawn_below_victory_veil(self):
        self.assertIn('typedef void (*BattleRenderHudHook)(void);', self.render_h)
        self.assertIn('void battle_render_set_hud_hook(BattleRenderHudHook hook);', self.render_h)
        self.assertIn('void battle_render_set_hud_hook(BattleRenderHudHook hook) { s_hud_hook = hook; }',
                      self.render)
        # 胜利分支：推车金币 -> 钱袋 -> 白遮罩
        win = self.render.split('if (world->state == ST_WIN) {', 1)[1]
        mower = win.index('draw_proj_at(137,73,45,45,px,py,30.0f);')
        hud = win.index('draw_battle_hud();')
        veil = win.index('RGBA8(255,255,255')
        self.assertLess(mower, hud, '钱袋必须画在推车金币之后（币飞进袋子要被挡住）')
        self.assertLess(hud, veil, '钱袋必须画在终场白遮罩之前（白屏要盖住它）')

    def test_play_and_lose_states_draw_hud_before_veil(self):
        # 非胜利状态（含 ST_PLAY / ST_LOSE）在提示条之后、失败黑幕之前画一次
        self.assertIn('if (world->state != ST_WIN) draw_battle_hud();', self.render)
        self.assertLess(self.render.index('if (world->state != ST_WIN) draw_battle_hud();'),
                        self.render.index('if (world->state == ST_LOSE) {'))
        # 钱袋压在铲子 / 加农炮提示条之上
        self.assertLess(self.render.index('"CANNON READY  tap target cell to fire  (O cancels)");'),
                        self.render.index('if (world->state != ST_WIN) draw_battle_hud();'))

    def test_not_drawn_at_end_of_battle_render_draw(self):
        tail = self.render.split('void battle_render_draw(', 1)[1]
        self.assertNotIn('s_hud_hook()', tail, '不允许再在 battle_render_draw 末尾直接画钱袋')
        self.assertIn('draw_overlays(world);', tail)

    def test_app_registers_hook_and_skips_battle(self):
        self.assertIn('battle_render_set_hud_hook(app_battle_hud_draw);', self.app)
        self.assertIn('static void app_battle_hud_draw(void) {', self.app)
        self.assertIn('if (app.scene != SCENE_BATTLE) coin_hud_draw(app_coin_balance());', self.app)
        # 注册发生在 app_init（coin_hud_init 之后）
        init = self.app.split('void app_init(void) {', 1)[1]
        self.assertLess(init.index('coin_hud_init();'),
                        init.index('battle_render_set_hud_hook(app_battle_hud_draw);'))

    def test_hud_scene_whitelist_excludes_award(self):
        self.assertIn('static int app_coin_hud_scene(void) {', self.app)
        body = self.app.split('static int app_coin_hud_scene(void) {', 1)[1].split('}', 1)[0]
        for scene in ('SCENE_BATTLE', 'SCENE_ZEN', 'SCENE_SHOP'):
            self.assertIn(scene, body)
        self.assertNotIn('SCENE_AWARD', body)
        self.assertIn('coin_hud_set_enabled(app_coin_hud_scene());', self.app)
        # 奖励结算页本身不画钱袋
        self.assertNotIn('coin_hud', self.award)

    def test_enabled_switch_semantics(self):
        self.assertIn('void coin_hud_set_enabled(int on);', self.hud_h)
        self.assertIn('static int s_enabled = 1;', self.hud_c)
        self.assertIn('if (s_enabled == on) return;', self.hud_c)
        self.assertIn('if (!s_enabled) {', self.hud_c)
        self.assertIn('return s_enabled && (s_persistent || s_alpha > COIN_HUD_HIDE_ALPHA_MIN);',
                      self.hud_c)
        # 关掉时必须把计时 / alpha 一起归零，否则回战斗会「白亮一下」
        body = self.hud_c.split('void coin_hud_set_enabled(int on) {', 1)[1].split('}', 1)[0]
        for line in ('s_show_timer = 0.0f;', 's_alpha = 0.0f;', 's_flight_grace = 0.0f;'):
            self.assertIn(line, body)
        # 关闭期间 update 同步余额基线，避免回到战斗比出一次假收入
        off = self.hud_c.split('if (!s_enabled) {', 1)[1].split('return;', 1)[0]
        self.assertIn('s_last_balance = balance;', off)
        self.assertIn('s_prev_pending = income_pending ? 1 : 0;', off)


if __name__ == '__main__':
    unittest.main()
