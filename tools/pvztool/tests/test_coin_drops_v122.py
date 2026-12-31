"""v122 金币掉落来源：吸金磁吸取 / 僵尸死亡概率掉币 / 禅境实体掉币。

维护者 2026-11-07 01:49 的规格：
  1) 吸金磁（GoldMagnet）发动吸收 -> 币飞到**她身上**（不是钱袋）-> 钱增加，
     其它逻辑（音效、发光、到账）与手动点一致；
  2) 战斗里僵尸按原版概率掉金币/银币/钻石；
  3) 禅境花园浇水后的银币/金币掉落表现一致，复用同一套机制；
  4) 拾取要有音效，钻石有独立音效。

覆盖：
  * 真编译 battle_world.c + battle_actions.c：吸金磁 5s 冷却、拉币到植物、
    到达才入账、钻石播 Diamond 音、没有吸金磁时不会自动吸；
  * 真编译 zen_model.c：浇水/施肥不再直接加钱，而是入队，settle 才入账；
  * 掉币权重穷举 0..599 的边界（银 50 / 金 10 / 钻 1 / 空 539）；
  * 源码契约：常量、接入点、音效表、反编译依据（MagnetCoinComponent.cs）。
"""
import json
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / 'native' / 'src'
INTERNAL = SRC / 'battle' / 'battle_internal.h'
WORLD = SRC / 'battle' / 'battle_world.c'
WORLD_H = SRC / 'battle' / 'battle_world.h'
BATTLE_C = SRC / 'battle' / 'battle.c'
ACTIONS = SRC / 'battle' / 'battle_actions.c'
ZEN_MODEL = SRC / 'zen' / 'zen_model.c'
ZEN_H = SRC / 'zen' / 'zen_garden.h'
SCENE_ZEN = SRC / 'scenes' / 'scene_zen.c'
SFX_H = SRC / 'audio' / 'sfx_pcm_table.h'
GEN_SFX = ROOT / 'tools' / 'gen_sfx_pcm.py'
DECOMP = ROOT / 'PVZ_Hybrid' / 'pvz_src_decompiled' / 'pvz_src'

VITA2D_STUB = r'''
#ifndef HOST_V122_VITA2D_H
#define HOST_V122_VITA2D_H
#include <stdint.h>
typedef struct { int id; } vita2d_texture;
#define RGBA8(r,g,b,a) (((uint32_t)(r)&255u)|(((uint32_t)(g)&255u)<<8)|(((uint32_t)(b)&255u)<<16)|(((uint32_t)(a)&255u)<<24))
#endif
'''

MAGNET_PROBE = r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "battle_world.h"
#include "orig/td_plant.h"

Game g;
float CELL_W=80.0f,CELL_H=98.0f,GRID_Y=75.0f,CAM_X=90.0f,MOWER_WORLD_X=230.0f,GRID_X=260.0f;

static char g_sfx[32];
void audio_sfx_play(const char*n){ snprintf(g_sfx,sizeof g_sfx,"%s",n?n:""); }
void audio_sfx_play_pick(const char*b,int c){(void)b;(void)c;}

static int plant_type(const char *name){
 for(int i=0;i<TD_PLANT_COUNT;i++) if(!strcmp(TD_PLANTS[i].saveName,name)) return i+1;
 return -1;
}

int main(void){
 int gold = plant_type("PlantGoldMagnet");
 int mari = plant_type("PlantMariGoldMagnet");
 assert(gold>0 && mari>0);
 /* 两株都挂 MagnetCoinComponentDefinition（见 .cs 依据），都算吸金磁 */
 assert(battle_world_is_coin_magnet(gold)==1);
 assert(battle_world_is_coin_magnet(mari)==1);
 assert(battle_world_is_coin_magnet(0)==0);

 memset(&g,0,sizeof g);
 g.state=ST_PLAY; g.rows=5;
 g.plants[2][3][0]=(Plant){.used=1,.type=gold,.hp=100,.max_hp=100};
 g.coin_balance=500; g.coin_credit=0;
 /* auto_collect_timer=-1 对齐 battle_world_spawn_coin 的默认：
  * 0 会被「自动收金币」分支当成立刻到期，币在 1 秒内自己飞走。 */
 g.coins[0]=(Coin){.used=1,.kind=COIN_KIND_GOLD,.value=10,.x=120,.y=200,.life=60,.auto_collect_timer=-1.0f};
 g.coins[1]=(Coin){.used=1,.kind=COIN_KIND_DIAMOND,.value=100,.x=300,.y=260,.life=60,.auto_collect_timer=-1.0f};

 /* 冷却不到 5 秒（magnetTime）不吸 */
 for(int i=0;i<290;i++) battle_world_update_pickups(&g,1.0f/60.0f);   /* 4.83s */
 assert(g.coins[0].flying==0 && g.coins[1].flying==0);
 /* 越过 5 秒：一次把场上所有币都拉过来（magnetNum=-1）。
  * 注意按帧累加 1/60 有 float 误差（290 帧只有 4.83s），
  * 这里逐帧推进到捕获为止，并断言确实发生在 5s~5.2s 之间。 */
 int wait = 0;
 while (wait < 40 && g.coins[0].flying == 0) {
  battle_world_update_pickups(&g, 1.0f/60.0f);
  wait++;
 }
 assert(wait >= 1 && wait <= 12);
 assert(g.coins[0].flying==3 && g.coins[1].flying==3);
 assert(g.coin_balance==500);                      /* 还在飞，不入账 */
 assert(g.plants[2][3][0].coin_magnet_timer < 1.0f);  /* CoinDraw 后 timer=0 */
 printf("MAGNET_CAPTURE OK\n");

 /* 拉到植物身上才算到手：位置收敛到植物格，余额才涨 */
 for(int i=0;i<300 && (g.coins[0].flying==3 || g.coins[1].flying==3); i++)
  battle_world_update_pickups(&g,1.0f/60.0f);
 assert(g.coin_balance==610);                      /* +10 金 +100 钻 */
 assert(g.coin_credit==110);
 assert(g.coins[0].flying==2 && g.coins[1].flying==2);  /* 原地淡出 */
 printf("MAGNET_CREDIT OK\n");

 /* 没有吸金磁的世界里，币不会自己飞走 */
 memset(&g,0,sizeof g);
 g.state=ST_PLAY; g.rows=5;
 g.coins[0]=(Coin){.used=1,.kind=COIN_KIND_GOLD,.value=10,.x=120,.y=200,.life=60,.auto_collect_timer=-1.0f};
 for(int i=0;i<400;i++) battle_world_update_pickups(&g,1.0f/60.0f);
 assert(g.coins[0].flying==0 && g.coin_balance==0);
 printf("NO_MAGNET OK\n");

 /* 钻石到手用独立音效，金币/银币用 CoinPick */
 memset(&g,0,sizeof g);
 g.state=ST_PLAY; g.rows=5;
 g.plants[0][0][0]=(Plant){.used=1,.type=gold,.hp=100,.max_hp=100};
 g.coins[0]=(Coin){.used=1,.kind=COIN_KIND_DIAMOND,.value=100,.x=400,.y=300,.life=60,.auto_collect_timer=-1.0f};
 for(int i=0;i<500 && g.coins[0].flying!=2; i++) battle_world_update_pickups(&g,1.0f/60.0f);
 assert(g.coins[0].flying==2);
 assert(!strcmp(g_sfx,"Diamond"));
 printf("DIAMOND_SFX OK\n");
 printf("RESULT PASS\n");
 return 0;
}
'''

DROP_PROBE = r'''
#include <assert.h>
#include <stdio.h>
#include "battle_world.h"

Game g;
float CELL_W=80.0f,CELL_H=98.0f,GRID_Y=75.0f,CAM_X=90.0f,MOWER_WORLD_X=230.0f,GRID_X=260.0f;
void audio_sfx_play(const char*n){(void)n;}
void audio_sfx_play_pick(const char*b,int c){(void)b;(void)c;}

int main(void){
 int empty=0,silver=0,gold=0,diamond=0;
 for(unsigned r=0;r<COIN_DROP_TOTAL_W;r++){
  int k=battle_world_coin_drop_kind(r);
  if(k<0) empty++;
  else if(k==COIN_KIND_SILVER) silver++;
  else if(k==COIN_KIND_GOLD) gold++;
  else if(k==COIN_KIND_DIAMOND) diamond++;
  else { printf("UNKNOWN kind %d at roll %u\n",k,r); return 1; }
 }
 printf("WEIGHTS empty=%d silver=%d gold=%d diamond=%d total=%u\n",
        empty,silver,gold,diamond,COIN_DROP_TOTAL_W);
 assert(empty==539 && silver==50 && gold==10 && diamond==1);
 /* 边界：前 539 空、接着 50 银、再 10 金、最后 1 钻 */
 assert(battle_world_coin_drop_kind(538)==-1);
 assert(battle_world_coin_drop_kind(539)==COIN_KIND_SILVER);
 assert(battle_world_coin_drop_kind(588)==COIN_KIND_SILVER);
 assert(battle_world_coin_drop_kind(589)==COIN_KIND_GOLD);
 assert(battle_world_coin_drop_kind(598)==COIN_KIND_GOLD);
 assert(battle_world_coin_drop_kind(599)==COIN_KIND_DIAMOND);
 /* 面值 */
 assert(battle_world_coin_value(COIN_KIND_SILVER)==COIN_VALUE_SILVER);
 assert(battle_world_coin_value(COIN_KIND_GOLD)==COIN_VALUE_GOLD);
 assert(battle_world_coin_value(COIN_KIND_DIAMOND)==COIN_VALUE_DIAMOND);
 printf("EDGES OK\nRESULT PASS\n");
 return 0;
}
'''

ZEN_PROBE = r'''
#include <assert.h>
#include <stdio.h>
#include "zen/zen_garden.h"

static int64_t T = 1000000;
static int64_t fake(void){ return T; }

int main(void){
 zen_set_time_source(fake);
 zen_init();
 int i = zen_place(0, ZEN_GARDEN_MAIN);
 assert(i >= 0);
 ZenPotted *p = &zen.plants[i];
 p->last_watered = T - 60;                 /* 早就该浇水了 */
 assert(zen_get_need(p) == ZEN_NEED_WATER);

 int before = zen.earned_coins;
 assert(zen_apply_tool(i, ZEN_TOOL_WATER) == 1);
 /* v122：浇水不再直接加钱，而是掉一枚银币在盆栽位置 */
 assert(zen.earned_coins == before);
 assert(zen_pending_coin_value() == ZEN_COIN_SILVER);
 int kind=-1, val=0, gx=-1, gy=-1;
 assert(zen_take_coin(&kind,&val,&gx,&gy) == 1);
 assert(kind == ZEN_COIN_KIND_SILVER);
 assert(val == ZEN_COIN_SILVER);
 assert(gx == p->x && gy == p->y);
 assert(zen_pending_coin_value() == 0);
 printf("WATER_DROP OK\n");

 /* 队列里没被取走的钱，离开场景时要能一次结清（不丢钱） */
 zen_push_coin(ZEN_COIN_KIND_GOLD, ZEN_COIN_GOLD, 1, 1);
 zen_push_coin(ZEN_COIN_KIND_DIAMOND, ZEN_COIN_DIAMOND, 2, 2);
 int pend = zen_pending_coin_value();
 assert(pend == ZEN_COIN_GOLD + ZEN_COIN_DIAMOND);
 int before2 = zen.earned_coins;
 zen_settle_pending();
 assert(zen.earned_coins == before2 + pend);
 assert(zen_pending_coin_value() == 0);
 printf("SETTLE OK\n");

 /* 成长升级掉币：SMALL -> MEDIUM 掉 2 金（原版 upgrade 掉币表） */
 zen_init();
 i = zen_place(0, ZEN_GARDEN_MAIN);
 p = &zen.plants[i];
 p->age = ZEN_AGE_SMALL;
 p->times_fed = p->feedings_per_grow;
 p->last_watered = T - 60;
 assert(zen_get_need(p) == ZEN_NEED_FERTILIZER);
 int c0 = zen.earned_coins;
 assert(zen_apply_tool(i, ZEN_TOOL_FERTILIZER) == 1);
 assert(p->age == ZEN_AGE_MEDIUM);
 assert(zen.earned_coins == c0);
 assert(zen_pending_coin_value() == 2 * ZEN_COIN_GOLD);
 printf("GROW_DROP OK\nRESULT PASS\n");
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


class CoinDropTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.internal = INTERNAL.read_text(encoding='utf-8')
        cls.world = WORLD.read_text(encoding='utf-8')
        cls.world_h = WORLD_H.read_text(encoding='utf-8')
        cls.battle_c = BATTLE_C.read_text(encoding='utf-8')
        cls.actions = ACTIONS.read_text(encoding='utf-8')
        cls.zen_model = ZEN_MODEL.read_text(encoding='utf-8')
        cls.zen_h = ZEN_H.read_text(encoding='utf-8')
        cls.scene_zen = SCENE_ZEN.read_text(encoding='utf-8')
        cls.sfx_h = SFX_H.read_text(encoding='utf-8')
        cls.gen_sfx = GEN_SFX.read_text(encoding='utf-8')

    # ---- 1. 吸金磁 ----
    def test_magnet_pulls_coins_to_plant(self):
        out = compile_run(MAGNET_PROBE, ['battle/battle_world.c', 'battle/battle_actions.c'])
        for token in ('MAGNET_CAPTURE OK', 'MAGNET_CREDIT OK', 'NO_MAGNET OK',
                      'DIAMOND_SFX OK', 'RESULT PASS'):
            self.assertIn(token, out)

    # ---- 2. 掉币权重 ----
    def test_zombie_drop_weights(self):
        out = compile_run(DROP_PROBE, ['battle/battle_world.c'])
        self.assertIn('WEIGHTS empty=539 silver=50 gold=10 diamond=1 total=600', out)
        self.assertIn('EDGES OK', out)
        self.assertIn('RESULT PASS', out)

    # ---- 3. 禅境掉币队列 ----
    def test_zen_drops_queue_then_settle(self):
        out = compile_run(ZEN_PROBE, ['zen/zen_model.c'])
        for token in ('WATER_DROP OK', 'SETTLE OK', 'GROW_DROP OK', 'RESULT PASS'):
            self.assertIn(token, out)

    # ---- 4. 常量与源码契约 ----
    def test_constants(self):
        for name, value in (('COIN_VALUE_SILVER', '2'), ('COIN_VALUE_GOLD', '10'),
                            ('COIN_VALUE_DIAMOND', '100'),
                            ('COIN_DROP_EMPTY_W', '539'), ('COIN_DROP_SILVER_W', '50'),
                            ('COIN_DROP_GOLD_W', '10'), ('COIN_DROP_DIAMOND_W', '1')):
            self.assertRegex(self.internal, r'#define\s+%s\s+%s\b' % (name, value))
        for name, value in (('COIN_MAGNET_TIME', '5.0f'),
                            ('COIN_MAGNET_PULL_SPEED', '5.0f'),
                            ('COIN_MAGNET_COLLECT_DIST', '10.0f')):
            self.assertRegex(self.internal, r'#define\s+%s\s+%s' % (name, value))

    def test_magnet_impl_points(self):
        self.assertIn('flying = 3', self.world)
        self.assertIn('COIN_MAGNET_PULL_SPEED * dt', self.world)
        self.assertIn('c->x += (tx - c->x) * k;', self.world)
        self.assertIn('world->coin_balance += c->value;', self.world)
        # v201：拾取音统一走 coin_pick_audio()（非币类播 Prize）
        self.assertIn('audio_sfx_play(coin_pick_audio(c->kind));', self.world)
        self.assertIn('!strcmp(name, "PlantGoldMagnet")', self.world)
        self.assertIn('!strcmp(name, "PlantMariGoldMagnet")', self.world)
        # 掉币生成时播 CoinFall（原作 :278）
        # v201：只有钱币播 CoinFall，巧克力/盆栽播 Prize
        self.assertIn('audio_sfx_play(coin_kind_is_money(kind) ? "CoinFall" : "Prize");', self.world)
        # 吸金磁在场时「自动收金币」让路（否则买了自动收就吸不到东西）
        self.assertIn('int magnet_active = 0;', self.world)
        self.assertIn('!magnet_active', self.world)

    def test_zombie_death_drop_hook(self):
        # v201：掷表下沉到 gameplay/loot_table.c，battle.c 只负责「在尸体位置掷一次」。
        # 权重表与边界仍由上面的 DROP_PROBE / test_zombie_drop_weights 校验
        # （那两个跑的是 battle_world_coin_drop_kind 的历史基准）。
        self.assertIn('battle_loot_drop(&g, &LOOT_TABLE_ZOMBIE_DEATH', self.battle_c)
        self.assertIn('zombie_drop_loot(z);', self.battle_c)
        self.assertIn('if (z->hypno) return;', self.battle_c)
        # 只在死亡入口掷一次，别在 tick 里重复
        self.assertEqual(self.battle_c.count('zombie_drop_loot('), 2)

    def test_loot_module_is_table_driven(self):
        """v201 掉落模块契约：概率只写在表里，调用点不许自己 if-else 分概率。"""
        table = (SRC / 'gameplay' / 'loot_table.c').read_text(encoding='utf-8')
        self.assertIn('LOOT_TABLE_ZOMBIE_DEATH', table)
        self.assertIn('LOOT_TABLE_GRAVE_EATEN', table)
        self.assertIn('{ LOOT_CHOCOLATE,', table)
        self.assertIn('{ LOOT_ZEN_PLANT,', table)
        # 墓碑吞噬必须"必掉"：表里不能有空手项
        grave = table.split('kGraveEaten[] = {', 1)[1].split('};', 1)[0]
        self.assertNotIn('LOOT_NONE', grave)

    def test_pickup_sounds_use_kind(self):
        self.assertIn('audio_sfx_play(coin_pick_audio(c->kind));', self.actions)
        self.assertIn('audio_sfx_play(any_diamond ? "Diamond" : "CoinPick");', self.actions)

    def test_sfx_table_has_coin_sounds(self):
        for name in ('CoinFall', 'CoinPick', 'Diamond'):
            self.assertRegex(self.sfx_h, r'\{\s*"%s",' % name)
        self.assertIn('CoinFall Diamond', self.gen_sfx)

    def test_zen_scene_wiring(self):
        self.assertIn('zen_coin_drain_queue();', self.scene_zen)
        self.assertIn('zen_coin_update(dt);', self.scene_zen)
        self.assertIn('zen_coin_draw();', self.scene_zen)
        self.assertIn('zen_coin_tap(inp.tap_x, inp.tap_y)', self.scene_zen)
        self.assertIn('zen_coin_settle_all();', self.scene_zen)
        self.assertIn('COIN_HUD_TARGET_X', self.scene_zen)
        # 模型层不许再直接加钱（除了 settle / 队列满兜底）
        self.assertNotIn('zen.earned_coins += ZEN_COIN_', self.zen_model)
        for name in ('zen_push_coin', 'zen_take_coin', 'zen_pending_coin_value',
                     'zen_settle_pending'):
            self.assertIn(name, self.zen_h)

    def test_backed_by_decompiled_source(self):
        """数值依据：吸金磁参数直接来自反编译字段默认值。"""
        mag = (DECOMP / 'MagnetCoinComponent.cs').read_text(encoding='utf-8')
        self.assertIn('magnetTime { get; set; } = 5f;', mag)
        self.assertIn('pullSpeed { get; set; } = 5f;', mag)
        self.assertIn('collectDistance { get; set; } = 10f;', mag)
        self.assertIn('GlobalPosition = ((Vector2)(ref globalPosition)).Lerp(logicalGlobalPosition, num2);',
                      mag)
        self.assertIn('AudioPlay(towerDefenseCoinBase.pickAudio)', mag)
        # 死亡掉币表由 ZombieDeathComponent 抽取，特性名默认 "Coins"
        zdc = (DECOMP / 'ZombieDeathComponent.cs').read_text(encoding='utf-8')
        self.assertIn('public string dropFeatureName = "Coins";', zdc)
        self.assertIn('TryPickZombieDeathFallingObject(out var id)', zdc)
        # 金币/钻石拾取音效文件确实存在（pck 的 Asset/Audio/Sfx/GUI/Coin/）
        coin_cfg = json.loads((ROOT / 'assets-src' / 'audio' / 'sfx_table.json')
                              .read_text(encoding='utf-8'))
        for name in ('CoinFall', 'CoinPick', 'Diamond'):
            self.assertIn(name, coin_cfg)


if __name__ == '__main__':
    unittest.main()
