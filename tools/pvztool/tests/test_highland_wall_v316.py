# -*- coding: utf-8 -*-
"""v316 戴夫后院高台：挡子弹用的「判定墙顶」从逐行投影差改成单值常量 100。

维护者口径（2026-12-12）：
  「高度最好是 100。（渲染和实际效果不要变，这个高度只和挡子弹有关）」

背景（上一轮定位到的根因）：
  高台贴图行高 107、平地网格 99.45，同一个物理高度 Z 投影到屏幕上变成
  43 / 35.45 / 27.9 三个差。判定若直接跟着 `terrain_hl_dy(row)` 走，同一道
  挡墙沿纵深倾斜 15 世界单位 —— 于是普通豌豆（fly_z 58.1）三行全穿，
  豌豆炸弹（51.77）只在 row0 被吃、row1/2 照穿。

本版：
  * 新增 `DAVE_HIGHLAND_WALL_Z 100.0f` 与 `terrain_hl_wall_dy()`，仅供判定
  * `terrain_hl_dy` / `terrain_dy_cell` 一个字不动（绘制 / 落位 / 出膛零变化）
  * 起点落在平台矩形内 → 跳过该行（台面自射不再被自己的台子吃掉）
  * 真读 `Bullet.terrain_lock`（仙人掌直穿，这个位过去是死的）
"""

import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
BATTLE = ROOT / "native" / "src" / "battle"
GEOM = BATTLE / "battle_geometry.h"
WALL = BATTLE / "battle_projectile_wall.h"
INTERNAL = BATTLE / "battle_internal.h"


def read(p):
    return p.read_text(encoding="utf-8")


PROBE = r"""
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "battle_geometry.h"
#include "battle_projectile_wall.h"
#include "plant_anchor_catalog.h"
#include "orig/td_plant.h"

const TowerDefenseLevelConfig *g_level = 0;
static TowerDefenseLevelConfig s_lv;
static Game g_game;
float GRID_X=248.0f, GRID_Y=70.0f, CELL_W=81.1f, CELL_H=99.45f, CAM_X=0.0f, CAM_Y=0.0f;
int battle_grid_cols(void){return 9;}

static int fails = 0;
static void expect(const char *tag, int hit, int want) {
    printf("%-40s got=%s want=%s\n", tag, hit?"BLOCKED":"pass", want?"BLOCKED":"pass");
    if (hit != want) { printf("  FAIL\n"); fails++; }
}

static int step(float x, float y, float dx, float dy, float fly_z, int lock) {
    Bullet b; memset(&b,0,sizeof(b));
    b.used=1; b.row=0; b.ptype=1; b.dmg=20; b.dir=1;
    b.hit_radius=S(24.0f); b.speed=300.0f; b.terrain_lock=lock;
    b.x=x; b.y=y; b.fly_z=fly_z;
    float ox=x, oy=y;
    b.x+=dx; b.y+=dy;
    return battle_projectile_ground_hit(&g_game, &b, ox, oy);
}

int main(void){
    memset(&s_lv,0,sizeof(s_lv)); s_lv.map="DaveHighlandDay"; g_level=&s_lv;
    memset(&g_game,0,sizeof(g_game));
    const float left=W2SX(DAVE_HIGHLAND_X0);
    const float right=W2SX(DAVE_HIGHLAND_X0 + DAVE_HIGHLAND_COLS*DAVE_HIGHLAND_COL_W);

    if (DAVE_HIGHLAND_WALL_Z != 100.0f) { printf("FAIL wall_z=%.2f\n", DAVE_HIGHLAND_WALL_Z); fails++; }
    if (terrain_hl_wall_dy(0) != -100.0f || terrain_hl_wall_dy(1) != -100.0f
        || terrain_hl_wall_dy(2) != -100.0f) { printf("FAIL wall_dy not constant\n"); fails++; }
    if (terrain_hl_dy(0) != -43.0f) { printf("FAIL render hl_dy changed: %.2f\n", terrain_hl_dy(0)); fails++; }
    if (fabsf(terrain_hl_dy(2) + 27.9f) > 0.01f) { printf("FAIL render hl_dy changed: %.2f\n", terrain_hl_dy(2)); fails++; }

    for (int row=0; row<3; ++row) {
        char t[80]; snprintf(t,sizeof(t),"lowground row%d fly_z=58.1",row);
        expect(t, step(left-2.0f, cell_shot_y(row), 28.0f, 0.0f, 58.12f, 0), 1);
    }
    for (int row=0; row<3; ++row) {
        float x=W2SX(DAVE_HIGHLAND_X0+2*DAVE_HIGHLAND_COL_W);
        float y=cell_shot_y(row)+S(terrain_dy_cell(row,6));
        float fz=projectile_launch_z(row,y);
        char t[80]; snprintf(t,sizeof(t),"from platform row%d fly_z=%.1f",row,fz);
        expect(t, step(x,y,28.0f,0.0f,fz,0), 0);
    }
    expect("cactus terrain_lock on lowground",
           step(left-2.0f, cell_shot_y(0), 28.0f, 0.0f, 58.12f, 1), 0);
    expect("y-in from above (top edge)",
           step(left+40.0f, W2SY(GRID_Y)-40.0f, 0.0f, 80.0f, 58.12f, 0), 1);
    expect("x-in from right edge",
           step(right+2.0f, cell_shot_y(1), -28.0f, 0.0f, 58.12f, 0), 1);
    /* 从下沿往上冲（y 轴负向，任意角径向弹的下半圈）：x 在台面内、
       y 从 row2 底边以下起步，向上跨过 bottom 边。 */
    {
        float bottom = W2SY(GRID_Y + DAVE_HIGHLAND_ROWS * CELL_H);
        expect("y-in from below (bottom edge, upward)",
               step(left+40.0f, bottom+40.0f, 0.0f, -80.0f, 51.77f, 0), 1);
    }
    /* 斜向：左下往右上，跨过 bottom + 右缘两个面，仍应被挡。 */
    {
        float bottom = W2SY(GRID_Y + DAVE_HIGHLAND_ROWS * CELL_H);
        expect("diagonal in from lower-right",
               step(right+40.0f, bottom+40.0f, -60.0f, -60.0f, 51.77f, 0), 1);
    }
    expect("fly_z=120 above wall",
           step(left-2.0f, cell_shot_y(0), 28.0f, 0.0f, 120.0f, 0), 0);
    return fails ? 1 : 0;
}
"""


class TestWallConstantSource(unittest.TestCase):
    def test_constant_is_100(self):
        seg = read(GEOM)
        self.assertIn("#define DAVE_HIGHLAND_WALL_Z 100.0f", seg)

    def test_wall_dy_is_flat(self):
        seg = read(GEOM)
        m = seg.split("static inline float terrain_hl_wall_dy", 1)
        self.assertEqual(len(m), 2, "缺 terrain_hl_wall_dy()")
        body = m[1].split("\n}", 1)[0]
        self.assertIn("(void)row", body, "三行必须同一个值，row 不参与")
        self.assertIn("return -DAVE_HIGHLAND_WALL_Z;", body)

    def test_render_height_untouched(self):
        seg = read(GEOM)
        body = seg.split("static inline float terrain_hl_dy(int row)", 1)[1].split("\n}", 1)[0]
        self.assertIn("DAVE_HIGHLAND_Y0 + (float)row * DAVE_HIGHLAND_ROW_H", body)
        self.assertIn("(GRID_Y + (float)row * CELL_H)", body, "绘制/落位仍走逐行投影")
        body2 = seg.split("static inline float terrain_dy_cell(int row, int col)", 1)[1].split("\n}", 1)[0]
        self.assertIn("DAVE_HIGHLAND_Y0 + (float)row * DAVE_HIGHLAND_ROW_H", body2)

    def test_judgement_uses_wall_dy(self):
        seg = read(WALL)
        self.assertIn("-terrain_hl_wall_dy(row)", seg)
        self.assertNotIn(">= -terrain_hl_dy(row)", seg, "判据不能再跟逐行投影走")

    def test_cactus_lock_is_read(self):
        seg = read(WALL)
        self.assertIn("if (b->terrain_lock) return 0;", seg)
        head = seg.split("if (!terrain_is_dave_highland()) return 0;", 1)[1]
        self.assertLess(head.index("b->terrain_lock"), head.index("battle_segment_rect_entry"),
                        "豁免必须在求交之前")

    def test_platform_self_shot_skips_row(self):
        seg = read(WALL)
        self.assertNotIn("first = 0.0f;", seg, "旧的「起点在内即销毁」必须去掉")
        body = seg.split("if (old_x > left && old_x < right", 1)[1].split("}", 1)[0]
        self.assertIn("continue;", body)


class TestWallBehaviour(unittest.TestCase):
    """编译一个只含头文件的探针，跑真实判据。"""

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
        cmd = [cc, "-std=c11", "-O0", "-w", *incs, str(src), "-lm", "-o", str(exe)]
        proc = subprocess.run(cmd, capture_output=True, text=True)
        if proc.returncode != 0:
            raise AssertionError("probe build failed:\n" + proc.stderr[:2000])
        cls.run_proc = subprocess.run([str(exe)], capture_output=True, text=True)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def test_probe_all_scenarios(self):
        r = self.run_proc
        self.assertEqual(r.returncode, 0,
                         "场景不符预期:\n" + r.stdout + r.stderr)
        self.assertEqual(r.stdout.count("got="), 12, r.stdout)

    def test_lowground_blocked_all_three_rows(self):
        for row in range(3):
            self.assertIn("lowground row%d fly_z=58.1" % row, self.run_proc.stdout)
        self.assertEqual(self.run_proc.stdout.count("got=BLOCKED want=BLOCKED"), 7,
                         "3 行低地 + 上沿 + 右缘 + 下沿 + 斜向共 7 条")

    def test_platform_shots_pass(self):
        for row in range(3):
            self.assertIn("from platform row%d" % row, self.run_proc.stdout)


if __name__ == "__main__":
    unittest.main()
