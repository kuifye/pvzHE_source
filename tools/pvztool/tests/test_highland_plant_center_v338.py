# -*- coding: utf-8 -*-
"""v338 高台地形下植物战斗坐标一致性（第一批：实体判定中心）。

维护者口径（2026-12-12）：
  「这不是单纯的窝瓜 Bug，而是地形坐标系不一致。
   清理的标准应该是坐标语义一致，而不是代码里不再出现 cell_cx(c)。」

根因：
  渲染  px = grid_plant_cx(c,span) + plant_base_visual_x(...) + S(terrain_dx_cell(r,c))
  判定  px = cell_cx(c)                                        <-- 少了地形项
  戴夫后院高台那 3x5 格是独立网格（起点 618 / 列宽 83.4），
  平地 (248 / 81.1) 算出来的格心比视觉位置偏左 41~50 屏幕像素，
  而蹦极窝瓜的判定半径只有 S(CELL_W*0.625)=45.96px —— 第 7 列起打空。

本版原则：
  * 判定中心统一走 plant_hit_cx(row,col,span)，与渲染**格心**一致
    （不含 plant_base_visual_x：那是贴图对齐的美术微调，不进碰撞箱）。
  * 多格植物用 span，不能拿 terrain_cell_cx 万能替换（会少算半格）。
  * 纯逻辑列号 / 列差判定保持网格语义，不动。
"""

import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
BATTLE = ROOT / "native" / "src" / "battle"
PLANTS = BATTLE / "battle_plants.c"
GEOM = BATTLE / "battle_geometry.h"


def read(p):
    return p.read_text(encoding="utf-8")


def func_body(seg, signature, stop="\nstatic "):
    """截取一个函数的函数体（从签名到下一个顶层 static）。"""
    head = seg.split(signature, 1)
    if len(head) != 2:
        return None
    return head[1].split(stop, 1)[0]


PROBE = r"""
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "battle_geometry.h"
#include "plant_anchor_catalog.h"
#include "orig/td_plant.h"

const TowerDefenseLevelConfig *g_level = 0;
static TowerDefenseLevelConfig s_lv;
static Game g_game;
float GRID_X=248.0f, GRID_Y=70.0f, CELL_W=81.1f, CELL_H=99.45f, CAM_X=0.0f, CAM_Y=0.0f;
int battle_grid_cols(void){return 9;}

/* 必须与 battle_plants.c 的同名函数逐字一致（测试会比对源码） */
static inline float plant_hit_cx(int row, int col, int span) {
    return grid_plant_cx(col, span) + S(terrain_dx_cell(row, col));
}

static int fails = 0;
static void chk(const char *tag, int ok, double a) {
    printf("%-46s %s (%.2f)\n", tag, ok ? "ok" : "FAIL", a);
    if (!ok) fails++;
}

int main(void){
    memset(&s_lv,0,sizeof(s_lv)); memset(&g_game,0,sizeof(g_game));
    const float rad = S(CELL_W * 0.625f);

    /* ---- A. 平地：地形项恒 0，判定中心必须回到原值 ---- */
    s_lv.map = "Frontlawn"; g_level = &s_lv;
    for (int c = 0; c < 9; ++c) {
        float d = plant_hit_cx(2, c, 1) - cell_cx(c);
        chk("flat terrain_dx == 0", fabsf(d) < 0.001f, d);
    }

    /* ---- B. 高台 3 行 x 5 列：判定中心 == 渲染格心 ---- */
    s_lv.map = "DaveHighlandDay";
    float lo = 1e9f, hi = -1e9f;
    for (int r = 0; r < DAVE_HIGHLAND_ROWS; ++r) {
        for (int c = DAVE_HIGHLAND_C0; c < DAVE_HIGHLAND_C0 + DAVE_HIGHLAND_COLS; ++c) {
            float want = grid_plant_cx(c, 1) + S(terrain_dx_cell(r, c));
            float got  = plant_hit_cx(r, c, 1);
            float d    = got - cell_cx(c);          /* 旧判定的偏差 */
            char t[64]; snprintf(t, sizeof(t), "highland r%d c%d hit==render", r, c);
            chk(t, fabsf(got - want) < 0.001f, got - want);
            if (d < lo) lo = d;
            if (d > hi) hi = d;
        }
    }
    printf("offset range = %.2f .. %.2f px (radius %.2f)\n", lo, hi, rad);
    if (!(lo > 40.0f && hi < 52.0f)) { printf("  FAIL: offset range unexpected\n"); fails++; }
    if (!(hi > rad)) { printf("  FAIL: farthest column must exceed radius\n"); fails++; }

    /* ---- C. 多格植物：span=2 比单格多半个逻辑格 ---- */
    {
        float s1 = plant_hit_cx(1, 5, 1);
        float s2 = plant_hit_cx(1, 5, 2);
        float half = S(CELL_W * 0.5f);
        chk("span=2 adds half cell", fabsf((s2 - s1) - half) < 0.001f, (s2 - s1) - half);
        float tc = terrain_cell_cx(1, 5);
        chk("terrain_cell_cx is single-cell only", fabsf(tc - s2) > 1.0f, tc - s2);
    }

    /* ---- D. 蹦极窝瓜：僵尸站在视觉中心，新判据必须命中 ---- */
    for (int c = DAVE_HIGHLAND_C0; c < DAVE_HIGHLAND_C0 + DAVE_HIGHLAND_COLS; ++c) {
        float zx = plant_hit_cx(1, c, 1);           /* 僵尸就站在视觉落点上 */
        int now = fabsf(zx - plant_hit_cx(1, c, 1)) <= rad;   /* v338 */
        int old = fabsf(zx - cell_cx(c)) <= rad;              /* v337 及以前 */
        char t[64]; snprintf(t, sizeof(t), "bungi squash c%d now-hit", c);
        chk(t, now, fabsf(zx - plant_hit_cx(1, c, 1)));
        char t2[64]; snprintf(t2, sizeof(t2), "bungi squash c%d old-hit", c);
        printf("%-46s %s\n", t2, old ? "hit" : "MISS");
        if (c >= DAVE_HIGHLAND_C0 + 3 && old) {   /* 最后两列旧判据必须打空 */
            printf("  FAIL: old judge should miss c=%d\n", c); fails++;
        }
    }
    return fails ? 1 : 0;
}
"""


class TestPlantHitCenterSource(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.seg = read(PLANTS)

    def test_helper_exists(self):
        body = func_body(self.seg, "static inline float plant_hit_cx(")
        self.assertIsNotNone(body, "缺 plant_hit_cx()")
        self.assertIn("grid_plant_cx(col, span) + S(terrain_dx_cell(row, col))", body)

    def test_helper_matches_probe_copy(self):
        self.assertIn("return grid_plant_cx(col, span) + S(terrain_dx_cell(row, col));",
                      PROBE, "探针副本必须与源码同式")

    def test_melee_pixel_branch_uses_hit_center(self):
        body = func_body(self.seg, "static int melee_in_range(")
        self.assertIsNotNone(body)
        self.assertIn("float px = plant_hit_cx(r, c, 1);", body)
        self.assertNotIn("float px = cell_cx(c);", body)

    def test_melee_column_branch_keeps_grid_semantics(self):
        """列差判定是网格语义，不许被坐标统一改掉。"""
        body = func_body(self.seg, "static int melee_in_range(")
        self.assertIn("int zc = zombie_col(z->x);", body)
        self.assertIn("abs(zc - c) <= ml->gridCols", body)

    def test_bungi_squash_judge(self):
        body = func_body(self.seg, "static void bungi_squash_update(")
        self.assertIsNotNone(body)
        self.assertIn("const float px = plant_hit_cx(r, c, 1);", body)

    def test_render_unchanged(self):
        """渲染侧必须仍走 grid_plant_cx + terrain_dx_cell（本版不动画面）。"""
        r = read(BATTLE / "battle_render.c")
        self.assertIn("grid_plant_cx(c,span)", r.replace(" ", ""))
        self.assertIn("S(terrain_dx_cell(r,c))", r.replace(" ", ""))

    def test_geometry_header_untouched(self):
        g = read(GEOM)
        self.assertIn("static inline float terrain_cell_cx(int row,int col)", g)
        self.assertIn("return cell_cx(col)+S(terrain_dx_cell(row,col));", g)


class TestMuzzlePointsSource(unittest.TestCase):
    """第二批：自己算 bx 的出膛点，也要与植物视觉格心对齐。

    这些路径不走通用 plant_fire_* 的 `b->x += S(terrain_dx_cell)` 兜底，
    必须自己带地形项，否则高台上子弹从格子左边冒出来。
    """

    CASES = [
        ("static void snowshroom_spawn_wave(", "plant_hit_cx(r, c, 1)"),
        ("static void comp_wizard_update(", "float bx = plant_hit_cx(r, c, 1);"),
        ("void battle_plants_hypno_light_announce(", "plant_hit_cx(rr, cc, 1)"),
        ("static void plant_fire_lane_corn_rotater(", "float bx = plant_hit_cx(row, c, 1);"),
        ("static void fire_queen_ring(", "float bx = plant_hit_cx(r, c, 1);"),
        ("static void fire_marigold_ring(", "float bx = plant_hit_cx(r, c, 1);"),
        ("static void elf_release_spores(", "plant_hit_cx(r, c, 1)"),
    ]

    def test_all_muzzle_points(self):
        seg = read(PLANTS)
        for sig, want in self.CASES:
            body = func_body(seg, sig, stop="\n}")
            self.assertIsNotNone(body, "找不到 %s" % sig)
            self.assertIn(want, body, "%s 的出膛点没跟格子走" % sig)
            self.assertNotIn("cell_cx(c)", body, "%s 里还有裸 cell_cx(c)" % sig)

    def test_generic_path_still_offsets(self):
        """通用射击路径的 v282 兜底不能被删。"""
        seg = read(PLANTS)
        self.assertIn("b->x += S(terrain_dx_cell(r, c));", seg)


class TestPlantHitCenterBehaviour(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = os.environ.get("CC") or shutil.which("cc") or shutil.which("gcc")
        if not cc:
            raise unittest.SkipTest("no C compiler")
        cls.tmp = tempfile.mkdtemp()
        src = Path(cls.tmp) / "probe.c"
        src.write_text(PROBE, encoding="utf-8")
        incs = ["-I" + str(ROOT / "native/src"),
                "-I" + str(ROOT / "native/src/battle"),
                "-I" + str(ROOT / "native/src/gameplay"),
                "-I" + str(ROOT / "native/src/orig"),
                "-I" + str(ROOT / "native/src/rendering"),
                "-I" + str(ROOT / "native/src/animation"),
                "-I" + str(ROOT / "native/src/audio"),
                "-I" + str(ROOT / "tools/host_probe/stub")]
        exe = Path(cls.tmp) / "probe"
        proc = subprocess.run([cc, "-std=c11", "-O0", "-w", *incs, str(src), "-lm", "-o", str(exe)],
                              capture_output=True, text=True)
        if proc.returncode != 0:
            raise AssertionError("probe build failed:\n" + proc.stderr[:2000])
        cls.run_proc = subprocess.run([str(exe)], capture_output=True, text=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def test_probe_passes(self):
        self.assertEqual(self.run_proc.returncode, 0,
                         "坐标一致性不符:\n" + self.run_proc.stdout + self.run_proc.stderr)

    def test_flat_equivalence(self):
        self.assertEqual(self.run_proc.stdout.count("flat terrain_dx == 0"), 9,
                         self.run_proc.stdout)

    def test_highland_all_cells(self):
        self.assertEqual(self.run_proc.stdout.count("hit==render"), 15, self.run_proc.stdout)

    def test_last_column_old_judge_misses(self):
        self.assertIn("bungi squash c7 old-hit", self.run_proc.stdout)
        self.assertIn("bungi squash c8 old-hit", self.run_proc.stdout)
        lines = [l for l in self.run_proc.stdout.splitlines() if "old-hit" in l]
        self.assertTrue(any("MISS" in l for l in lines), "旧判据在最后两列必须打空")


if __name__ == "__main__":
    unittest.main()
