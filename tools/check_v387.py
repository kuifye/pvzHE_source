#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v387 校验：消消乐糖果（PlantPinata）爆炸机制移植。
在仓库根目录运行：python3 tools/check_v387.py
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "native", "src")
FAIL = []


def rd(path):
    with open(os.path.join(SRC, path), "r", encoding="utf-8") as f:
        return f.read()


def expect(cond, msg):
    if not cond:
        FAIL.append(msg)


ov_h = rd("gameplay/plant_behavior_overrides.h")
bplants_c = rd("battle/battle_plants.c")
conv_c = rd("gameplay/conveyor_rules.c")
belt_cfg = rd("orig/td_conveyor_config.h")

# ---- 1. 覆盖表：Pinata 获得 3x3 无伤害爆炸（否则 pb_explode 恒 0）----
row = re.search(r'\{ "PlantPinata",\s*1, 1, PB_EXP_RANGE, 0, 1\.5, 1\.5, 0, 0,', ov_h)
expect(row is not None, "overrides 缺少 PlantPinata 的 PB_EXP_RANGE/1.5x1.5 爆炸行")

# ---- 2. pinata_settle 实现 ----
ps = re.search(r"static void pinata_settle\(BattlePlantsContext \*ctx, Plant \*p, int r, int c,"
               r"\s*\n\s*const TowerDefensePlantRow \*d\) \{(.*?)\n\}", bplants_c, re.S)
expect(ps is not None, "battle_plants.c 缺少 pinata_settle")
if ps:
    body = ps.group(1)
    expect("ex3.method = PB_EXP_RANGE" in body, "pinata_settle 未构造 3x3 爆炸窗口")
    expect("ex3.rangeX = 1.5f" in body and "ex3.rangeY = 1.5f" in body,
           "pinata_settle 爆炸窗口不是 3x3")
    expect("ex3.hurt   = 0.0f" in body, "pinata_settle 必须零伤害")
    expect("explosion_visual(" in body, "pinata_settle 缺少爆炸演出")
    expect("explode_grid_hit(&ex3, r, c, z)" in body, "pinata_settle 未按 3x3 窗口筛选僵尸")
    expect("z->hypno" in body, "pinata_settle 未跳过魅惑僵尸（原作 hypnoses 检查）")
    expect("z->armor_hp" in body and "z->armor = 0" in body,
           "pinata_settle 未按磁力口径剥离护甲")
    expect("battle_world_clear_grave(ctx->world, rr, cc)" in body,
           "pinata_settle 未摧毁 3x3 墓碑")
    expect("cr->row == rr && cr->col == cc" in body and "cr->used = 0" in body,
           "pinata_settle 未清除 3x3 弹坑")
    expect("m->ladder = 0" in body, "pinata_settle 未拆除 3x3 梯子架")
    expect("plant_destroy(ctx->world, p, PLANT_DIE_EXPLODE, NULL)" in body,
           "pinata_settle 结算后未自毁")
# pinata_settle 必须定义在 explode_settle 之前
pdef_i = bplants_c.find("static void pinata_settle")
es_i = bplants_c.find("static void explode_settle")
expect(0 < pdef_i < es_i, "pinata_settle 定义在 explode_settle 之后")

# ---- 3. explode_settle 入口拦截（必须先于磁力樱桃/其它分派）----
hook = re.search(r'if \(!strcmp\(d->saveName, "PlantPinata"\)\) \{\s*\n\s*pinata_settle\(ctx, p, r, c, d\);',
                 bplants_c)
expect(hook is not None, "explode_settle 缺少 PlantPinata 拦截")
if hook:
    expect(hook.start() > es_i, "拦截不在 explode_settle 内")
    mag_i = bplants_c.find("ex_bonus = *ex;")
    expect(0 < hook.end() < mag_i, "PlantPinata 拦截必须先于磁力樱桃/伤害分派")

# ---- 4. Level7_5 卡池恢复：v386 禁卡覆盖已撤 ----
expect("NO_PINATA" not in conv_c, "conveyor_rules.c 仍残留 NO_PINATA 覆盖")
pk18 = re.search(r"CONVEYOR_PACKETS_18\[\] = \{(.*?)\};", belt_cfg, re.S)
expect(pk18 is not None, "生成表缺少 CONVEYOR_PACKETS_18")
if pk18:
    expect("PlantPinata" in pk18.group(1), "Level7_5 原池缺少 PlantPinata")

if FAIL:
    for f in FAIL:
        print("FAIL:", f)
    sys.exit(1)
print("check_v387: all assertions passed")
