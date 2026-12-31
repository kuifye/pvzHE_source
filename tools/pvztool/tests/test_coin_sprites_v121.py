"""v121 掉落钱币「先换素材」回归（2026-11-07 01:2x 维护者选择）。

这一轮只换外观：v74 的几何圆片/方块 → 原版 PvZ1 reanim 分件贴图
（金币 / 银币 / 钻石），并补上缺失的 COIN_KIND_SILVER。飞行 1.0s、
到达才入账、到账后 0.25s 淡出、拾取半径、账本一律不动。

覆盖三块：
  1) 真编译 rendering/coin_art.c：三类币的分层顺序、alpha、v133 原作
     41 帧翻转 / 103 帧 shine 交叉淡化、未知 kind 兜底、缺贴图返回 0；
  2) 真编译（缺贴图版）：ready=0、三类 draw 全部返回 0、零 draw 调用；
  3) 源码契约：接入点、SILVER kind、13 张资产打包 + 14 张权威源字节一致、
     飞行/到账逻辑未被改动。
"""
import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / 'native' / 'src'
ART_H = SRC / 'rendering' / 'coin_art.h'
ART_C = SRC / 'rendering' / 'coin_art.c'
RENDER = SRC / 'battle' / 'battle_render.c'
INTERNAL = SRC / 'battle' / 'battle_internal.h'
WORLD = SRC / 'battle' / 'battle_world.c'
ACTIONS = SRC / 'battle' / 'battle_actions.c'
CMAKE = ROOT / 'native' / 'CMakeLists.txt'
PARTS = ROOT / 'assets-src' / 'coin_parts'

PACKED = [
    'CoinGlow.png', 'coin_gold_dollar.png', 'coin_black_gold.png',
    'coin_gold2.png', 'coin_silver_dollar.png', 'coin_black.png',
    'coin_silver2.png', 'Diamond.png',
    'Diamond_shine1.png', 'Diamond_shine2.png', 'Diamond_shine3.png',
    'Diamond_shine4.png', 'Diamond_shine5.png',
]
# v228：coin_gold2 / coin_silver2 已进包（翻转中线那几帧的厚度断面），
# 只剩 coin_shading 一张还留档（第四层落地阴影，渲染没画）。
ARCHIVED_ONLY = ['coin_shading.png']

VITA2D_STUB = r'''
#ifndef HOST_COIN_ART_VITA2D_H
#define HOST_COIN_ART_VITA2D_H
#include <stdint.h>
typedef struct { int id; } vita2d_texture;
#define RGBA8(r,g,b,a) (((uint32_t)(r)&255u)|(((uint32_t)(g)&255u)<<8)|(((uint32_t)(b)&255u)<<16)|(((uint32_t)(a)&255u)<<24))
vita2d_texture *vita2d_load_PNG_file(const char *p);
int vita2d_texture_get_width(const vita2d_texture *t);
int vita2d_texture_get_height(const vita2d_texture *t);
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,float tw,float th,float sx,float sy,unsigned int c);
#endif
'''

STUB_IMPL = r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <vita2d.h>
#include "coin_art.h"

#define MAX_TEX 16
static vita2d_texture g_tex[MAX_TEX];
static char g_names[MAX_TEX][64];
static int g_loads, g_draws;
static char g_order[16][64];
static unsigned int g_colors[16];
static float g_last_sx, g_last_sy, g_last_x, g_last_y;
static float g_xs[16], g_txs[16], g_tws[16], g_sxs[16], g_sys[16];
static float g_ypos[16], g_thw[16];

static void base_name(const char *p,char *out){
 const char *s=strrchr(p,'/'); s=s?s+1:p;
 snprintf(out,64,"%s",s);
}
static void reset_draws(void){ g_draws=0; }
vita2d_texture *vita2d_load_PNG_file(const char *p){
 int i=g_loads++;
 base_name(p,g_names[i]);
 g_tex[i].id=i+1;
 return &g_tex[i];
}
/* 各分件真实尺寸：断面 4x41、金币面 45x45、银币面与两张 black 背面 43x40、
 * 辉光 80x80、钻石 45x45。宽度/高度断言靠这个区分。 */
static void tex_dims(const vita2d_texture *t,int *w,int *h){
 const char *n=g_names[t->id-1];
 if(strstr(n,"coin_gold2")||strstr(n,"coin_silver2")){*w=4;*h=41;return;}
 if(strstr(n,"CoinGlow")){*w=80;*h=80;return;}
 if(strstr(n,"coin_gold_dollar")||strstr(n,"Diamond")){*w=45;*h=45;return;}
 *w=43;*h=40;
}
int vita2d_texture_get_width(const vita2d_texture *t){int w,h;tex_dims(t,&w,&h);return w;}
int vita2d_texture_get_height(const vita2d_texture *t){int w,h;tex_dims(t,&w,&h);return h;}
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,
   float tx,float ty,float tw,float th,float sx,float sy,unsigned int c){
 (void)ty;
 snprintf(g_order[g_draws],64,"%s",g_names[t->id-1]);
 g_colors[g_draws]=c;
 g_xs[g_draws]=x; g_txs[g_draws]=tx; g_tws[g_draws]=tw;
 g_ypos[g_draws]=y; g_thw[g_draws]=th;
 g_sxs[g_draws]=sx; g_sys[g_draws]=sy; g_draws++;
 g_last_sx=sx; g_last_sy=sy; g_last_x=x; g_last_y=y;
}
'''

NORMAL_PROBE = STUB_IMPL + r'''
int main(void){
 /* 13 张贴图一次加载，顺序与 coin_art.c 的 kPaths 一致 */
 assert(coin_art_ready());
 assert(g_loads==13);
 assert(!strcmp(g_names[0],"CoinGlow.png"));
 assert(!strcmp(g_names[1],"coin_gold_dollar.png"));
 assert(!strcmp(g_names[2],"coin_black_gold.png"));
 assert(!strcmp(g_names[3],"coin_gold2.png"));
 assert(!strcmp(g_names[4],"coin_silver_dollar.png"));
 assert(!strcmp(g_names[5],"coin_black.png"));
 assert(!strcmp(g_names[6],"coin_silver2.png"));
 assert(!strcmp(g_names[7],"Diamond.png"));
 printf("LOAD OK\n");

 /* 金币：glow -> back -> face */
 reset_draws();
 assert(coin_art_draw(COIN_ART_GOLD,100.0f,200.0f,0.9f,1.0f,0.0f)==1);
 assert(g_draws==3);
 assert(!strcmp(g_order[0],"CoinGlow.png"));
 assert(!strcmp(g_order[1],"coin_black_gold.png"));
 assert(!strcmp(g_order[2],"coin_gold_dollar.png"));
 assert(g_colors[0]==RGBA8(255,255,255,255));   /* v228：辉光不打折 */
 assert(g_colors[2]==RGBA8(255,255,255,255));
 assert(fabsf(g_last_sx-0.9f)<0.001f);          /* scale 透传 WORLD_SCALE */
 /* 45x45 * 0.9 / 2 = 20.25，居中于 (100,200) */
 assert(fabsf(g_last_x-79.75f)<0.001f && fabsf(g_last_y-179.75f)<0.001f);
 /* v228e：暗面尺寸整体对齐币面墨迹 —— f0 属前半圈，从币心向右取右半边；
  * 源区域取暗面墨迹 22.5..43（宽 20.5），目标高 = 45px 币面高、
  * 目标半宽 = 22.5*0.9（正好半个金币宽） */
 assert(g_draws==3 && !strcmp(g_order[1],"coin_black_gold.png"));
 assert(fabsf(g_xs[1]-100.0f)<0.001f);              /* 右半边起点 = 币心 */
 assert(fabsf(g_ypos[1]-(200.0f-45.0f*0.9f*0.5f))<0.001f);  /* 与币面同高同心 */
 assert(fabsf(g_txs[1]-22.5f)<0.001f);              /* 源区域从墨迹中心起 */
 assert(fabsf(g_tws[1]-20.5f)<0.001f);              /* 取到墨迹右缘 43 */
 assert(fabsf(g_thw[1]*g_sys[1]-45.0f*0.9f)<0.001f);   /* 目标高 = 币面高 */
 assert(fabsf(g_tws[1]*g_sxs[1]-22.5f*0.9f)<0.001f);   /* 目标宽 = 半个币宽 */
 /* f30 已过中线：改画左半边，右边界正好落在币心 */
 reset_draws();
 assert(coin_art_draw(COIN_ART_GOLD,100.0f,200.0f,0.9f,1.0f,30.0f/COIN_ART_ANIM_FPS)==1);
 assert(g_draws==3 && !strcmp(g_order[1],"coin_black_gold.png"));
 assert(fabsf(g_txs[1]-2.0f)<0.001f);               /* 源区域从墨迹左缘 2 起 */
 assert(fabsf(g_tws[1]-20.5f)<0.001f);
 /* 后半圈：左半边的外缘也按币面尺寸算 —— 高度与币面逐像素相等，
  * 宽度不超过半个金币宽（f30 的暗面横向系数 0.749 已把厚度收窄） */
 assert(fabsf(g_thw[1]*g_sys[1]-g_thw[2]*g_sys[2])<0.001f);   /* == 币面高 */
 assert(fabsf(g_thw[1]*g_sys[1]-45.0f*0.9f)<0.001f);
 assert(g_tws[1]*g_sxs[1] > 0.0f);
 assert(g_tws[1]*g_sxs[1] < 22.5f*0.9f+0.001f);
 assert(fabsf(g_xs[1]+g_tws[1]*g_sxs[1]-100.0f)<0.001f);
 /* v228b：币面压到 COIN_ART_SPIN_SX(0.18) 以下时辉光/暗面/币面都不画，
  * 整枚币只剩一条竖直断面：宽固定 4px*scale，高与该币币面同高 */
 reset_draws();
 assert(coin_art_draw(COIN_ART_GOLD,100.0f,200.0f,0.9f,1.0f,20.0f/COIN_ART_ANIM_FPS)==1);
 assert(g_draws==1 && !strcmp(g_order[0],"coin_gold2.png"));
 assert(g_colors[0]==RGBA8(255,255,255,255));   /* 不再乘淡入系数 */
 assert(fabsf(g_last_sx-0.9f)<0.001f);          /* 宽度不跟币面一起压扁 */
 assert(fabsf(g_last_x-(100.0f-4.0f*0.9f*0.5f))<0.001f);
 assert(fabsf(g_last_y-(200.0f-45.0f*0.9f*0.5f))<0.001f);   /* 与 45px 金币面同高 */
 assert(fabsf(g_last_sy-45.0f*0.9f/41.0f)<0.001f);
 /* 阈值边界：f17 face=0.173 已进断面区间，f16 face=0.228 仍是完整三层 */
 reset_draws();
 assert(coin_art_draw(COIN_ART_GOLD,100.0f,200.0f,0.9f,1.0f,17.0f/COIN_ART_ANIM_FPS)==1);
 assert(g_draws==1 && !strcmp(g_order[0],"coin_gold2.png"));
 reset_draws();
 assert(coin_art_draw(COIN_ART_GOLD,100.0f,200.0f,0.9f,1.0f,16.0f/COIN_ART_ANIM_FPS)==1);
 assert(g_draws==3 && !strcmp(g_order[2],"coin_gold_dollar.png"));
 /* f40 回到 f0 的宽度，无缝循环 */
 reset_draws();
 assert(coin_art_draw(COIN_ART_GOLD,100.0f,200.0f,0.9f,1.0f,40.0f/COIN_ART_ANIM_FPS)==1);
 assert(fabsf(g_last_sx-0.9f)<0.001f);
 /* 全局时钟单调递增，飞行中的币也能拿到推进的相位 */
 coin_art_advance(0.5f);
 assert(fabsf(coin_art_time()-0.5f)<0.001f);
 coin_art_advance(0.25f);
 assert(fabsf(coin_art_time()-0.75f)<0.001f);
 printf("GOLD OK\n");

 /* 银币：共用 glow，背/面换成银色分件 */
 reset_draws();
 assert(coin_art_draw(COIN_ART_SILVER,100.0f,200.0f,0.9f,0.5f,0.0f)==1);
 assert(g_draws==3);
 assert(!strcmp(g_order[0],"CoinGlow.png"));
 assert(!strcmp(g_order[1],"coin_black.png"));
 assert(!strcmp(g_order[2],"coin_silver_dollar.png"));
 assert(g_colors[2]==RGBA8(255,255,255,128));   /* alpha=0.5 */
 /* 银币面墨迹 41x40（画布 43 但左侧 2px 透明），暗面同理：
  * 目标高 = 40*0.9，目标半宽 = 20.5*0.9 */
 assert(fabsf(g_xs[1]-100.0f)<0.001f);
 assert(fabsf(g_ypos[1]-(200.0f-40.0f*0.9f*0.5f))<0.001f);
 assert(fabsf(g_txs[1]-22.5f)<0.001f);
 assert(fabsf(g_tws[1]-20.5f)<0.001f);
 assert(fabsf(g_thw[1]*g_sys[1]-40.0f*0.9f)<0.001f);
 assert(fabsf(g_tws[1]*g_sxs[1]-20.5f*0.9f)<0.001f);
 /* 银币同款：过中线只剩银色断面，宽度同样固定 */
 reset_draws();
 assert(coin_art_draw(COIN_ART_SILVER,100.0f,200.0f,0.9f,0.5f,20.0f/COIN_ART_ANIM_FPS)==1);
 assert(g_draws==1 && !strcmp(g_order[0],"coin_silver2.png"));
 assert(fabsf(g_last_sx-0.9f)<0.001f);
 assert(fabsf(g_last_y-(200.0f-40.0f*0.9f*0.5f))<0.001f);   /* 与 43x40 银币面同高 */
 assert(fabsf(g_last_sy-40.0f*0.9f/41.0f)<0.001f);
 assert(g_colors[0]==RGBA8(255,255,255,128));
 printf("SILVER OK\n");

 /* v133 钻石：103 帧原作表，base 恒在 + shine 多层交叉淡化 */
 reset_draws();
 assert(coin_art_draw(COIN_ART_DIAMOND,100.0f,200.0f,0.9f,1.0f,0.0f)==1);
 assert(g_draws>=2 && !strcmp(g_order[0],"Diamond.png"));
 assert(!strcmp(g_order[1],"Diamond_shine1.png"));
 assert(coin_art_diamond_frame(0.0f)==0);
 /* f12 是多层同时叠加：shine2 半亮、shine3/4 全亮 */
 assert(coin_art_shine_alpha(12,0)==0);
 assert(coin_art_shine_alpha(12,1)>0 && coin_art_shine_alpha(12,1)<255);
 assert(coin_art_shine_alpha(12,2)==255);
 /* f60 落在原作的长暗间隔：只剩 base，一帧 shine 都不画 */
 assert(coin_art_diamond_frame(60.0f/COIN_ART_ANIM_FPS)==60);
 reset_draws();
 assert(coin_art_draw(COIN_ART_DIAMOND,100.0f,200.0f,0.9f,1.0f,60.0f/COIN_ART_ANIM_FPS)==1);
 assert(g_draws==1 && !strcmp(g_order[0],"Diamond.png"));
 /* 帧号按 103 循环 */
 assert(coin_art_diamond_frame(103.0f/COIN_ART_ANIM_FPS)==0);
 printf("DIAMOND OK\n");

 /* 未知 kind 按金币画，不会掉出一枚空白币 */
 reset_draws();
 assert(coin_art_draw(99,100.0f,200.0f,0.9f,1.0f,0.0f)==1);
 assert(g_draws==3 && !strcmp(g_order[2],"coin_gold_dollar.png"));
 /* 完全透明 / 零缩放不绘制 */
 reset_draws();
 assert(coin_art_draw(COIN_ART_GOLD,100,200,0.9f,0.0f,0)==0);
 assert(coin_art_draw(COIN_ART_GOLD,100,200,0.0f,1.0f,0)==0);
 assert(g_draws==0);
 printf("EDGE OK\nRESULT PASS\n");
 return 0;
}
'''

# 第二支探针：vita2d_load_PNG_file 永远返回 NULL，验证「缺贴图 -> 回退」契约。
MISSING_PROBE = r'''
#include <assert.h>
#include <stdio.h>
#include <vita2d.h>
#include "coin_art.h"
static int g_draws;
vita2d_texture *vita2d_load_PNG_file(const char *p){(void)p;return 0;}
int vita2d_texture_get_width(const vita2d_texture *t){(void)t;return 45;}
int vita2d_texture_get_height(const vita2d_texture *t){(void)t;return 45;}
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,
   float tx,float ty,float tw,float th,float sx,float sy,unsigned int c){
 (void)t;(void)x;(void)y;(void)tx;(void)ty;(void)tw;(void)th;(void)sx;(void)sy;(void)c;
 g_draws++;
}
int main(void){
 assert(!coin_art_ready());
 assert(coin_art_draw(COIN_ART_GOLD,100,200,0.9f,1.0f,0)==0);
 assert(coin_art_draw(COIN_ART_SILVER,100,200,0.9f,1.0f,0)==0);
 assert(coin_art_draw(COIN_ART_DIAMOND,100,200,0.9f,1.0f,0)==0);
 assert(g_draws==0);
 printf("FALLBACK OK\n");
 return 0;
}
'''


def compile_run(code, sources):
    cc = shutil.which('cc') or shutil.which('gcc')
    if not cc:
        raise unittest.SkipTest('host C compiler unavailable')
    with tempfile.TemporaryDirectory() as td:
        p = Path(td)
        (p / 'psp2').mkdir()
        (p / 'psp2' / 'ctrl.h').write_text('')
        (p / 'vita2d.h').write_text(VITA2D_STUB)
        f = p / 'probe.c'
        f.write_text(code)
        incs = [p] + [SRC / x for x in ('', 'rendering', 'battle')]
        cmd = [cc, '-std=c11', '-ffunction-sections', '-fdata-sections']
        cmd += ['-I' + str(x) for x in incs]
        cmd += [str(f)] + [str(SRC / s) for s in sources]
        cmd += ['-Wl,--gc-sections', '-lm', '-o', str(p / 'probe')]
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=str(ROOT))
        assert r.returncode == 0, 'compile failed:\n' + r.stdout + r.stderr
        run = subprocess.run([str(p / 'probe')], capture_output=True, text=True)
        assert run.returncode == 0, 'probe failed:\n' + run.stdout + run.stderr
        return run.stdout


class CoinArtBehaviourTest(unittest.TestCase):
    def test_layer_order_alpha_and_shine_cycle(self):
        out = compile_run(NORMAL_PROBE, ['rendering/coin_art.c'])
        for tag in ('LOAD OK', 'GOLD OK', 'SILVER OK', 'DIAMOND OK',
                    'EDGE OK', 'RESULT PASS'):
            self.assertIn(tag, out)

    def test_missing_textures_return_zero_for_fallback(self):
        out = compile_run(MISSING_PROBE, ['rendering/coin_art.c'])
        self.assertIn('FALLBACK OK', out)


class CoinArtSourceContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.art_h = ART_H.read_text(encoding='utf-8')
        cls.art_c = ART_C.read_text(encoding='utf-8')
        cls.render = RENDER.read_text(encoding='utf-8')
        cls.internal = INTERNAL.read_text(encoding='utf-8')
        cls.world = WORLD.read_text(encoding='utf-8')
        cls.actions = ACTIONS.read_text(encoding='utf-8')
        cls.cmake = CMAKE.read_text(encoding='utf-8')
        cls.app = (SRC / 'app.c').read_text(encoding='utf-8')
        cls.zen = (SRC / 'scenes' / 'scene_zen.c').read_text(encoding='utf-8')

    def test_silver_kind_added(self):
        self.assertIn('#define COIN_KIND_SILVER  2', self.internal)
        # v201 之后 Coin.kind 的注释改成 COIN_KIND_*，旧的
        # 「COIN_KIND_GOLD / COIN_KIND_DIAMOND / COIN_KIND_SILVER（v121）」不再存在，
        # 这里改成银币说明的稳定片段（#define 本身上面已单独断言过）。
        self.assertIn('v121：原作有银币', self.internal)

    def test_render_uses_real_sprites_before_geometry_fallback(self):
        self.assertIn('#include "coin_art.h"', self.render)
        self.assertIn('case COIN_KIND_DIAMOND: art = COIN_ART_DIAMOND; break;', self.render)
        self.assertIn('case COIN_KIND_SILVER:  art = COIN_ART_SILVER;  break;', self.render)
        call = 'coin_art_draw(art, c->x, c->y, WORLD_SCALE, k, coin_art_time())'
        self.assertIn(call, self.render)
        # 真贴图优先，几何占位只在 return 0 之后
        self.assertLess(self.render.index(call),
                        self.render.index('vita2d_draw_fill_circle', self.render.index(call)))
        self.assertIn('vita2d_draw_fill_circle', self.render)  # 兜底仍保留

    def test_original_animation_tables_are_wired(self):
        # v133：节奏与逐帧数值不再是移植自定，直接来自 pck 的 adobe_animate .res
        self.assertIn('COIN_ART_ANIM_FPS          30.0f', self.art_h)
        self.assertIn('COIN_ART_COIN_FRAMES       41', self.art_h)
        self.assertIn('COIN_ART_DIAMOND_FRAMES   103', self.art_h)
        self.assertIn('frameRate=60 / frameScale=2', self.art_h)
        for table in ('kGoldSX', 'kSilverSX', 'kShineA'):
            self.assertIn(table, self.art_c, table)
        self.assertIn('coin_art_advance(dt)', self.app)
        self.assertIn('coin_art_time()', self.render)
        self.assertIn('coin_art_time()', self.zen)

    def test_victory_mower_flies_to_coin_bank(self):
        # 胜利推车的终点必须与拾取金币一致；旧代码写死 x=35 会飞向左下角
        self.assertIn('(COIN_HUD_TARGET_X-world->mower_x[r])*q', self.render)
        self.assertIn('(COIN_HUD_TARGET_Y-py0)*q', self.render)
        self.assertNotIn('35.0f-world->mower_x[r]', self.render)
        self.assertIn('#include "coin_hud.h"', self.render)

    def test_cmake_registers_module_and_all_packed_parts(self):
        self.assertIn('src/rendering/coin_art.c', self.cmake)
        for name in PACKED:
            self.assertIn('assets/game/coin_parts/' + name, self.cmake, name)
        self.assertEqual(len(PACKED), 13)
        # 留档素材不能被误打进包
        for name in ARCHIVED_ONLY:
            self.assertNotIn('assets/game/coin_parts/' + name, self.cmake, name)

    def test_authoritative_parts_match_reference_repo_bytes(self):
        ref = next(ROOT.glob('pvz*/ports/native_ports/projects/PVZ-XPLAT-main/Resources/reanim'))
        all_names = PACKED + ARCHIVED_ONLY
        self.assertEqual(sorted(p.name for p in PARTS.glob('*.png')),
                         sorted(all_names))
        for name in all_names:
            local = (PARTS / name).read_bytes()
            self.assertEqual(local, (ref / name).read_bytes(), name)
            w, h = struct.unpack('>II', local[16:24])
            self.assertGreater(w, 0)
            self.assertGreater(h, 0)

    def test_flight_and_credit_logic_untouched(self):
        # 这一轮只换外观：飞行时长 / 到账时机 / 拾取半径一律不动
        self.assertIn('COIN_HUD_FLY_SEC', self.world)
        self.assertIn('COIN_HUD_FADE_SEC', self.world)
        self.assertIn('world->coin_credit += c->value;', self.world)
        self.assertIn('c->flying = 1;', self.actions)
        self.assertIn('return collect_coin_at(ctx, (float)sx, (float)sy, S(52.0f));',
                      self.actions)
        self.assertNotIn('coin_balance +=', self.actions)


if __name__ == '__main__':
    unittest.main()
