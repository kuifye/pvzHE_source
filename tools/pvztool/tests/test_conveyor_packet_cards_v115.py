"""v115 传送带 / 卡片雨：整卡外观 + 带子钉在铲子右侧 + 雨卡放大 50%。

用户 2026-11-06 反馈三条：
  1. 传送带（如 2-10）传下来的植物只有立绘，要像选卡界面那样有卡牌；
  2. 传送带会一路把卡送到最左边、超过铲子（铲子 x=293..396），
     要求整条带子放在 x=405 右边；
  3. 卡片雨掉下来的植物也要有卡牌背景，并且这种植物卡放大 50%。

本测试真编译带子几何 helper 与 battle_world.c 的运行时更新，
再用源码契约锁住「绘制 / 命中 / 布局」必须共用同一套常量。
"""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / "native" / "src"


def _cc():
    return shutil.which("cc") or shutil.which("gcc")


def _includes(root=None):
    paths = [SRC, SRC / "battle", SRC / "gameplay", SRC / "animation",
             SRC / "rendering", SRC / "audio", SRC / "scenes", SRC / "platform",
             SRC / "debug"]
    if root:
        paths.insert(0, root)
    return ["-I" + str(p) for p in paths]


class ConveyorBeltGeometryTest(unittest.TestCase):
    """带子左边界 / 步长 / 命中几何，纯 inline helper，真编译真跑。"""

    def test_belt_stays_right_of_shovel_and_fits_max_count(self):
        cc = _cc()
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            probe = root / "belt_probe.c"
            probe.write_text(r'''#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "battle_render.h"
int main(void) {
    /* 铲子右缘 = 293 + 103 = 396，带子最左必须严格在其右侧 */
    assert((float)(SHOVEL_BTN_X + SHOVEL_BTN_W) < CONVEYOR_BELT_LEFT);
    assert(CONVEYOR_BELT_LEFT == 405.0f);
    assert(CONVEYOR_BELT_RIGHT == 910.0f);
    assert(PACKET_CARD_SIZE == 60.0f);        /* 40 * 1.5 */
    assert(fabsf(PACKET_CARD_HIT_RADIUS - 1.5f * S(52.0f)) < 0.001f);
    for (int n = 2; n <= 14; ++n) {
        float step = conveyor_belt_step(n);
        assert(step > 0.0f);
        assert(fabsf(conveyor_belt_target(1, n) - CONVEYOR_BELT_LEFT) < 0.001f);
        assert(fabsf(conveyor_belt_target(n, n) - CONVEYOR_BELT_RIGHT) < 0.001f);
        for (int i = 1; i <= n; ++i) {
            float x = conveyor_belt_target(i, n);
            assert(x >= CONVEYOR_BELT_LEFT - 0.001f);
            assert(x + CARD_CONVEYOR_W <= (float)SCREEN_W + 0.001f);
        }
    }
    printf("BELT left=%.1f right=%.1f step14=%.3f packet=%.1f radius=%.3f\n",
           CONVEYOR_BELT_LEFT, CONVEYOR_BELT_RIGHT,
           conveyor_belt_step(14), PACKET_CARD_SIZE, PACKET_CARD_HIT_RADIUS);
    return 0;
}
''')
            exe = root / "belt_probe"
            subprocess.run([cc, "-std=c11"] + _includes() +
                           [str(probe), "-lm", "-o", str(exe)],
                           check=True, capture_output=True)
            res = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(res.returncode, 0, res.stdout + res.stderr)
            self.assertIn("BELT left=405.0 right=910.0", res.stdout)

    def test_runtime_belt_never_crosses_405(self):
        cc = _cc()
        if not cc:
            self.skipTest("host C compiler unavailable")
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            probe = root / "runtime_probe.c"
            probe.write_text(r'''#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle_world.h"
#include "battle_render.h"
#include "conveyor_rules.h"
#include "orig/td_plant.h"
Game g;
float CELL_W=80.0f,CELL_H=98.0f,GRID_Y=75.0f,CAM_X=90.0f,MOWER_WORLD_X=230.0f;
static unsigned int zero(void){return 0;}
int main(void){
 const ConveyorLevelConfig *cfg=conveyor_level_config("Level2_10");
 assert(cfg && conveyor_level_supported(cfg) && cfg->max_count==14);
 memset(&g,0,sizeof(g));g.rows=5;
 g.conveyor_active=conveyor_state_init(&g.conveyor,cfg);
 battle_world_update_conveyor(&g,5.0f,zero);
 assert(g.seed_count>=1);
 assert(g.seeds[1].belt_x==CONVEYOR_BELT_RIGHT);
 /* 跑满带子，再跑很久：任何一张卡都不许越过 405 / 挤出屏幕 */
 for(int k=0;k<240;++k) battle_world_update_conveyor(&g,1.0f,zero);
 for(int i=1;i<=g.seed_count;++i){
   float x=g.seeds[i].belt_x;
   assert(x>=CONVEYOR_BELT_LEFT-0.01f);
   assert(x<=CONVEYOR_BELT_RIGHT+0.01f);
   assert(x+CARD_CONVEYOR_W<=(float)SCREEN_W+0.01f);
 }
 assert(g.seed_count==cfg->max_count);
 assert(fabsf(g.seeds[1].belt_x-conveyor_belt_target(1,cfg->max_count))<0.01f);
 printf("RUNTIME count=%d first=%.3f last=%.3f PASS\n",g.seed_count,
        g.seeds[1].belt_x,g.seeds[g.seed_count].belt_x);
 return 0;
}
''')
            exe = root / "runtime_probe"
            subprocess.run([cc, "-std=c11", "-ffunction-sections",
                            "-fdata-sections"] + _includes() +
                           [str(probe), str(SRC / "battle" / "battle_world.c"),
                            str(SRC / "gameplay" / "conveyor_rules.c"),
                            str(SRC / "gameplay" / "rain_rules.c"),
                            str(SRC / "gameplay" / "plant_sources.c"),
                            str(SRC / "gameplay" / "shop_rules.c"),
                            "-Wl,--gc-sections", "-lm", "-o", str(exe)],
                           check=True, capture_output=True)
            res = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(res.returncode, 0, res.stdout + res.stderr)
            self.assertIn("RUNTIME count=14", res.stdout)
            self.assertIn("PASS", res.stdout)


class ConveyorPacketVisualContractTest(unittest.TestCase):
    """源码契约：卡框共用、雨卡尺寸与命中半径同步、命中顺序与绘制一致。"""

    def test_conveyor_and_rain_share_one_card_renderer(self):
        render = (SRC / "battle" / "battle_render.c").read_text(
            encoding="utf-8", errors="replace")
        # 共用绘制函数必须存在且被两处调用
        self.assertIn("static void draw_plant_packet_card(", render)
        self.assertGreaterEqual(render.count("draw_plant_packet_card("), 3)
        self.assertIn("battle_packet_frame_texture()", render)
        self.assertIn("app0:assets/game/pick/PacketNormal.png", render)
        # 传送带不能再退化成「纯色底 + 立绘」：走整卡绘制分支
        self.assertIn("if(world->conveyor_active) {", render)
        self.assertIn("draw_plant_packet_card(sd->plant_type,x,y,card_w,card_h);", render)
        # 掉落卡必须走放大后的尺寸与共用绘制
        self.assertIn("float s = PACKET_CARD_SIZE;", render)
        self.assertNotIn("float s = 40.0f;", render)
        self.assertNotIn("plant_card_draw_type(pk->plant_type, x, y, s, s);", render)

    def test_layout_constants_are_shared_by_world_hit_and_render(self):
        hdr = (SRC / "battle" / "battle_render.h").read_text(
            encoding="utf-8", errors="replace")
        self.assertIn("#define CONVEYOR_BELT_LEFT  405.0f", hdr)
        self.assertIn("#define PACKET_CARD_SIZE       60.0f", hdr)
        self.assertIn("conveyor_belt_target(int index, int max_count)", hdr)
        world = (SRC / "battle" / "battle_world.c").read_text(
            encoding="utf-8", errors="replace")
        self.assertIn("conveyor_belt_target(i,belt_max)", world)
        self.assertIn("seed->belt_x=CONVEYOR_BELT_RIGHT;", world)
        self.assertNotIn("140.0f+(float)(i-1)*54.0f", world)
        actions = (SRC / "battle" / "battle_actions.c").read_text(
            encoding="utf-8", errors="replace")
        self.assertIn("PACKET_CARD_HIT_RADIUS", actions)
        # 别的拾取（阳光等）仍可能用 S(52)，只锁临时卡这一条
        self.assertNotIn("collect_packet_at(ctx, (float)sx, (float)sy, S(52.0f))", actions)
        inp = (SRC / "battle" / "battle_input.c").read_text(
            encoding="utf-8", errors="replace")
        self.assertIn("for (int i = world->seed_count; i >= 1; i--)", inp)


if __name__ == "__main__":
    unittest.main()
