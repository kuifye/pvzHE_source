#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v385 校验：磁力土豆雷「没就绪不能爆炸」的 armed 门 + 「吸引引爆」触发链路。
在仓库根目录运行：python3 tools/check_v385.py
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BP = os.path.join(ROOT, "native", "src", "battle")
FAIL = []


def rd(name):
    with open(os.path.join(BP, name), "r", encoding="utf-8") as f:
        return f.read()


def strip(text):
    """去掉块注释，便于做「位置在函数开头」类的断言。"""
    return re.sub(r"/\*.*?\*/", "", text, flags=re.S)


def expect(cond, msg):
    if not cond:
        FAIL.append(msg)


plants_c = rd("battle_plants.c")
magnet_c = rd("battle_plant_magnet.c")
magnet_h = rd("battle_plant_magnet.h")

# ---- 1. armed 门：battle_plants_magnet_mine_explode 开头必须拒绝未上膛 ----
m = re.search(r"int battle_plants_magnet_mine_explode\([^;]*?\)\s*\{", plants_c, re.S)
expect(m is not None, "缺少 battle_plants_magnet_mine_explode 函数定义")
if m:
    head = strip(plants_c[m.end():m.end() + 400])
    expect(re.search(r"if \(!p->armed\) return 0;", head) is not None,
           "battle_plants_magnet_mine_explode 开头缺少 if (!p->armed) return 0;")

# ---- 2. 判定口径收敛：eligible / in_range 声明、实现、共用 ----
expect("int battle_plant_magnet_mine_eligible(const Zombie *z);" in magnet_h,
       "battle_plant_magnet.h 缺少 mine_eligible 声明")
expect("int battle_plant_magnet_mine_in_range(const Zombie *z, int row, int col);" in magnet_h,
       "battle_plant_magnet.h 缺少 mine_in_range 声明")
expect(re.search(r"int battle_plant_magnet_mine_eligible\(const Zombie \*z\) \{", magnet_c) is not None,
       "battle_plant_magnet.c 缺少 mine_eligible 实现")
expect(re.search(r"int battle_plant_magnet_mine_in_range\(const Zombie \*z, int r, int c\) \{", magnet_c) is not None,
       "battle_plant_magnet.c 缺少 mine_in_range 实现")

# eligible 口径：护甲 / 载具 / 矿工钻地 / 撑杆
elig = re.search(r"int battle_plant_magnet_mine_eligible\(const Zombie \*z\) \{.*?\n\}", magnet_c, re.S)
expect(elig is not None, "mine_eligible 实现不完整")
if elig:
    body = elig.group(0)
    expect("z->armor" in body, "mine_eligible 未覆盖 armor")
    expect("td_zombie_is_vehicle" in body, "mine_eligible 未覆盖载具")
    expect("TD_ZBF_DIGGER" in body and "z->dig == 1" in body, "mine_eligible 未覆盖矿工钻地")
    expect("TD_ZBF_POGO" in body and "z->pogo" in body, "mine_eligible 未覆盖撑杆")

# in_range 口径：行差<=2、横向 <=2 格
rng = re.search(r"int battle_plant_magnet_mine_in_range\(const Zombie \*z, int r, int c\) \{.*?\n\}", magnet_c, re.S)
expect(rng is not None, "mine_in_range 实现不完整")
if rng:
    body = rng.group(0)
    expect("abs(z->row - r) > 2" in body, "mine_in_range 未限制行差 <=2")
    expect("2.0f * CELL_W" in body, "mine_in_range 横向范围不是 2 格")

# collect 必须复用两个函数（口径不漂移）
collect = re.search(r"void battle_plant_magnet_mine_collect\(Game \*world, int r, int c\) \{.*?\n\}", magnet_c, re.S)
expect(collect is not None, "battle_plant_magnet_mine_collect 实现不完整")
if collect:
    body = collect.group(0)
    expect("battle_plant_magnet_mine_eligible(z)" in body, "collect 未复用 mine_eligible")
    expect("battle_plant_magnet_mine_in_range(z, r, c)" in body, "collect 未复用 mine_in_range")

# ---- 3. 触发扫描：接触 或 磁力范围内有可吸目标 -> 1 秒引信 ----
scan = re.search(
    r"if \(battle_plant_is_magnet_mine\(p->type\)\) \{.*?battle_plants_magnet_mine_explode\(ctx->world",
    strip(plants_c), re.S)
expect(scan is not None, "battle_plants.c 缺少磁力土豆雷触发扫描分支")
if scan:
    body = scan.group(0)
    expect("explode_grid_hit(&ex, r, c, z)" in body, "触发扫描缺少接触判定 explode_grid_hit")
    expect("battle_plant_magnet_mine_eligible(z)" in body, "触发扫描未复用 mine_eligible")
    expect("battle_plant_magnet_mine_in_range(z, r, c)" in body, "触发扫描未复用 mine_in_range")
    expect(re.search(r"explode_grid_hit\(&ex, r, c, z\) \|\|\s*\(battle_plant_magnet_mine_eligible\(z\) &&\s*battle_plant_magnet_mine_in_range\(z, r, c\)\)", body) is not None,
           "触发条件不是 (接触 || eligible && in_range) 的组合")
    expect("p->explode_timer = 1.0f;" in body, "命中后未进入 1 秒引信")
    expect("p->explode_timer -= dt;" in body, "引信未做倒计时推进")
    # 扫描只应跑一次并 break
    expect("break;" in body, "触发扫描命中后未 break")
    # armed 门必须在爆炸函数里（未上膛被砸/碾不炸）
    expect("if (!p->armed) return 0;" in strip(plants_c), "armed 门丢失")

# ---- 4. 头文件引用：battle_plants.c 用到两个新函数，应能拿到声明 ----
expect('#include "battle_plant_magnet.h"' in plants_c, "battle_plants.c 未包含 battle_plant_magnet.h")

if FAIL:
    for f in FAIL:
        print("FAIL:", f)
    sys.exit(1)
print("check_v385: all %s assertions passed" % 24)
