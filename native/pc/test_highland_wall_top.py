"""v361 主机测试：高台墙顶阈值恒 100 的实际拦截行为。

用当前工作树的真实头文件编译一个探针，验证：
  A) 墙顶常量 = 100，逐行投影高度 = 43 / 35.45 / 27.9（不再当墙顶）；
  B) 花盆+24（eff=51.77）的弹在三行都被拦下（旧逐行阈值会三行全穿）；
  C) 裸豌豆（eff=27.77）在三行都被拦下；
  D) 台面出生、飞得高的弹（eff=80）仍能自由飞出（连续矩形起点豁免）。

这是 test_highland_wall.py 完全没有覆盖的一层：它只测 battle_segment_rect_entry
的几何与豁免结构，钉不住放行门槛这一行。

用法：python3 -B native/pc/test_highland_wall_top.py
"""
from pathlib import Path
import subprocess
import tempfile

R = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as d:
    p = Path(d) / "walltop.c"
    p.write_text(r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "battle_geometry.h"
#include "battle_projectile_wall.h"

const TowerDefenseLevelConfig *g_level = 0;
static TowerDefenseLevelConfig s_lv;
static Game g_game;
float GRID_X=248.0f, GRID_Y=70.0f, CELL_W=81.1f, CELL_H=99.45f, CAM_X=0.0f, CAM_Y=0.0f;
int battle_grid_cols(void){return 9;}

/* 让子弹从台面判定带内出发，水平飞入，只变 fly_z 看放行/拦截。 */
static int hit(int row, float eff, int born_inside) {
    const float body = 14.0f, fz = eff + body;
    const float row_offset = S(fz + 6.0f - 0.5f * CELL_H);
    const float top = W2SY(GRID_Y), cellh = S(CELL_H);
    const float oy = top + (row + 0.5f) * cellh - row_offset;
    const float left = W2SX(DAVE_HIGHLAND_X0);
    const float right = W2SX(DAVE_HIGHLAND_X0 + DAVE_HIGHLAND_COLS * DAVE_HIGHLAND_COL_W);
    const float ox = born_inside ? left + S(20.0f) : left - S(10.0f);
    const float nx = left + S(30.0f);
    Bullet b; memset(&b, 0, sizeof(b));
    b.used=1; b.row=row; b.fly_z=fz; b.hit_radius=S(body); b.dir=1;
    b.x=nx; b.y=oy;
    return battle_projectile_ground_hit(&g_game, &b, ox, oy);
}

int main(void) {
    memset(&s_lv,0,sizeof(s_lv)); s_lv.map="DaveHighlandDay"; g_level=&s_lv;
    memset(&g_game,0,sizeof(g_game));

    /* A) 常量墙顶与逐行投影确实不同 */
    assert(fabsf(-terrain_hl_wall_dy(0) - 100.0f) < 1e-3f);
    assert(fabsf(-terrain_hl_wall_dy(1) - 100.0f) < 1e-3f);
    assert(fabsf(-terrain_hl_wall_dy(2) - 100.0f) < 1e-3f);
    assert(fabsf(-terrain_hl_dy(0) - 43.0f) < 0.01f);
    assert(fabsf(-terrain_hl_dy(1) - 35.45f) < 0.01f);
    assert(fabsf(-terrain_hl_dy(2) - 27.9f) < 0.01f);

    /* B) 花盆+24（eff=51.77）：三行必须全拦。
     *    若墙顶被改回逐行 43/35.45/27.9，这里会全变成放行。 */
    assert(hit(0, 51.77f, 0));
    assert(hit(1, 51.77f, 0));
    assert(hit(2, 51.77f, 0));

    /* C) 裸豌豆（eff=27.77）：三行必须全拦。 */
    assert(hit(0, 27.77f, 0));
    assert(hit(1, 27.77f, 0));
    assert(hit(2, 27.77f, 0));

    /* D) 台面出生、飞得够高的弹：连续矩形起点豁免，三行都自由飞出。 */
    assert(!hit(0, 80.0f, 1));
    assert(!hit(1, 80.0f, 1));
    assert(!hit(2, 80.0f, 1));

    puts("PASS wall top constant=100; pot/plain pea blocked on all rows; deck-born bullets pass");
    return 0;
}
''')
    out = Path(d) / "walltop"
    inc = ["-I" + str(R / "native/src")]
    inc += ["-I" + str(x) for x in sorted((R / "native/src").rglob("*")) if x.is_dir()]
    subprocess.run(["gcc", "-std=c11", "-w"] + inc + [str(p), "-lm", "-o", str(out)], check=True)
    subprocess.run([str(out)], check=True)
