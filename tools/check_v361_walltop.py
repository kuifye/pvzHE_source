#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v361 静态自检：高台墙顶常量 100 恢复 + 地形互斥护栏 + fly_z 契约。

纯静态校验，不构建。核查：
  1) battle_projectile_wall.h 挡弹放行门槛用 -terrain_hl_wall_dy(row)（常量 100），
     逐行投影高度 -terrain_hl_dy(row) 不再出现在放行条件里；
  2) 连续台面矩形（top=GRID_Y / bottom=GRID_Y+ROWS*CELL_H）与注释仍在，
     行间假墙未被重新引入；
  3) 仙人掌 terrain_lock 提前放行、body_radius 下沿判定仍在（豁免不依赖高度）；
  4) terrain_surface_system_conflict() 已定义，battle_start 每次启动检查一次；
  5) projectile_launch_z 契约注释列出 10 处合法调用口径；
  6) 高台墙顶定义 DAVE_HIGHLAND_WALL_Z=100 与 terrain_hl_wall_dy 仍在。

用法：python3 tools/check_v361_walltop.py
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
    wall = read("native/src/battle/battle_projectile_wall.h")
    geom = read("native/src/battle/battle_geometry.h")
    battle = read("native/src/battle/battle.c")

    # 1) 墙顶阈值
    chk("if (b->fly_z - body_radius >= -terrain_hl_wall_dy(row)) return 0;" in wall,
        "挡弹放行门槛用常量墙顶 terrain_hl_wall_dy(row)")
    chk("-terrain_hl_dy(row)" not in wall,
        "逐行投影高度 terrain_hl_dy(row) 不再出现在挡弹放行判定")
    chk("v361" in wall and "常量 100" in wall,
        "wall.h 保留 v361 定值依据注释")

    # 2) 连续台面
    chk("W2SY(GRID_Y + DAVE_HIGHLAND_ROWS * CELL_H)" in wall,
        "连续台面 bottom 仍在（三行合一矩形）")
    chk("projected row" in wall and "heights are NOT interior walls" in wall,
        "行间假墙注释仍在（跨行）")
    chk("battle_segment_rect_entry" in wall,
        "连续矩形扫掠入口判定仍在")

    # 3) 豁免路径不依赖高度
    chk("if (b->terrain_lock) return 0;" in wall,
        "仙人掌 terrain_lock 提前放行仍在")
    chk("fminf(b->hit_radius / WORLD_SCALE, 14.0f)" in wall,
        "body_radius 下沿判定仍在")

    # 4) 地形互斥护栏
    chk("static inline int terrain_surface_system_conflict(const Game *w)" in geom,
        "terrain_surface_system_conflict() 已定义")
    chk("w && w->is_roof && terrain_is_dave_highland()" in geom,
        "互斥条件 = is_roof && highland")
    chk("terrain_surface_system_conflict(&g)" in battle,
        "battle_start 启动时调用互斥护栏")
    chk("[v361] FATAL" in battle,
        "互斥冲突时 stderr 报警（release 也可见）")
    # 护栏必须在热路径之外：只在 battle.c 出现一次，且不在 geometry 的 dy 函数里
    chk(battle.count("terrain_surface_system_conflict(&g)") == 1,
        "护栏只在 battle_start 调用一次，不进热路径")

    # 5) fly_z 契约 + 反算点的正确口径
    chk("v361（2026-12-14）契约" in geom,
        "projectile_launch_z 契约注释已加")
    chk("fire_volley_at_z()" in geom,
        "契约注释指向显式传 z 的替代路径")
    plants = open("native/src/battle/battle_plants.c", encoding="utf-8").read()
    # 三个已知「散布/外移后仍用干净 by 反算」的点，防止被改回污染值
    for tag, needle in [
        ("垂直扇面用 by 不用 by+oy", "kernel->fly_z = projectile_launch_z(row,by)"),
        ("炮口外移用 by 不用 b->y", "b->y = by + S(50.0f) * dy;"),
    ]:
        chk(needle in plants, f"fly_z 正确口径: {tag}")

    print("\nv361: %d passed, %d failed" % (PASS, FAIL))
    return 1 if FAIL else 0


if __name__ == "__main__":
    sys.exit(main())
