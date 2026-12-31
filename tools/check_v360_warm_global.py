#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v360 静态自检：热源供暖去第六章门控 + 十字四格扩为 3x3 九格。

纯静态校验，不构建。核查：
  1) battle_night_warm_cells 用 dr/dc ∈ [-1,1] 双层循环（九宫格含对角与自身）；
     旧的十字四格赋值不再存在；
  2) 植物侧调用点不再有 battle_is_dave_chapter_six 门控；
  3) 僵尸 / 驱雾两处门控仍保留（各自绑定第六章专属机制）；
  4) 玩家可见文案与源码注释已从"上下左右四格"改为九格；
  5) 九个方向的边界裁剪正确（行、列各自夹在 [0, rows/cols)）。

用法：python3 tools/check_v360_warm_global.py
"""
from __future__ import annotations

import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PASS = FAIL = 0


def chk(cond, msg):
    global PASS, FAIL
    if cond:
        PASS += 1
        print("  [ok] " + msg)
    else:
        FAIL += 1
        print("  [FAIL] " + msg)


def read(rel):
    with open(os.path.join(ROOT, rel), "rb") as f:
        return f.read().decode("utf-8")


def main():
    plants = read("native/src/battle/battle_plants.c")
    pheader = read("native/src/battle/battle_plants.h")
    nrules = read("native/src/battle/battle_night_rules.h")
    zombies = read("native/src/battle/battle_zombies.c")
    fog = read("native/src/battle/battle_fog.c")
    tplant = read("native/src/orig/td_plant.h")
    intro = read("native/src/orig/td_plant_intros.h")
    award = read("native/src/orig/td_award_descriptions.h")
    pick = read("native/src/scenes/scene_pick.c")

    print("--- 1 热源范围：3x3 九格 ---")
    i = plants.index("void battle_night_warm_cells(")
    blk = plants[i:i + 900]
    chk("for (int dr = -1; dr <= 1; ++dr)" in blk, "行方向 dr ∈ [-1,1] 双层循环")
    chk("for (int dc = -1; dc <= 1; ++dc)" in blk, "列方向 dc ∈ [-1,1] 双层循环")
    chk("cells[rr][cc] = 1;" in blk, "九宫格统一写 cells[rr][cc]")
    chk("rr < 0 || rr >= w->rows" in blk, "行边界裁剪")
    chk("cc < 0 || cc >= w->cols" in blk, "列边界裁剪")
    old4 = ("cells[r - 1][c] = 1" in blk or "cells[r][c - 1] = 1" in blk)
    chk(not old4, "旧的十字四格赋值已移除")

    print("--- 2 植物侧去第六章门控 ---")
    call_i = plants.index("battle_night_warm_cells(world, warm_cells);")
    ctx = plants[call_i - 320:call_i + 60]
    chk("if (battle_is_dave_chapter_six(g_level)) battle_night_warm_cells" not in plants,
        "植物侧调用点不再被六章门控包住")
    chk("battle_night_warm_cells(world, warm_cells);" in plants,
        "植物侧无条件调用仍在")
    chk("极寒投手的寒气光环全章节生效" in ctx, "调用点保留 v360 修复注释")

    print("--- 3 僵尸 / 驱雾门控保留 ---")
    # 僵尸侧：只在六章收集热源，避免给非六章的僵尸误挂保暖
    zblk = zombies[zombies.index("int battle_zombies_update("):]
    zblk = zblk[:zblk.index("battle_zombie_row_index_begin")] if "battle_zombie_row_index_begin" in zblk else zblk[:800]
    chk("if (battle_is_dave_chapter_six(level))" in zblk and
        "battle_night_warm_cells(world, ctx.night_plant_heat)" in zblk,
        "僵尸侧保暖仍限第六章（冰冻入场专属）")
    fblk = fog[fog.index("清雾：原版 UpdateFog"):]
    fblk = fblk[:600]
    chk("const int night_heat = battle_is_dave_chapter_six(g_level);" in fblk,
        "驱雾侧门控保留（雾只在第六章）")

    print("--- 4 文案同步 ---")
    chk("warms all 9 cells" in pheader, "battle_plants.h 注释改为九格")
    chk("周围九格" in nrules, "battle_night_rules.h 注释改为九格")
    chk("温暖周围九格（3x3）" in tplant, "td_plant.h 注释改为九格")
    chk("温暖周围九格（3x3）" in intro, "图鉴注释改为九格")
    chk("温暖周围九格（3x3）" in award, "奖励描述注释改为九格")
    chk("它能温暖周围九格。" in pick, "选卡台词改为九格")

    print("--- 5 非第六章对冲链路仍在 ---")
    lf = plants[plants.index("static void plant_update_local_frost("):]
    lf = lf[:lf.index("static void plant_update_one(")]
    chk("if (!exposed || warmed || plant_cold_guard_active(p))" in lf and
        "p->local_frost_t = 0.0f;" in lf,
        "warmed 时清 local_frost_t（非第六章抵消寒气光环的关键）")
    chk("int warmed = warm_cells[r][c];" in plants,
        "warm_cells 仍逐格传入 plant_update_one")

    print("\nv360: %d passed, %d failed" % (PASS, FAIL))
    return 1 if FAIL else 0


if __name__ == "__main__":
    sys.exit(main())
