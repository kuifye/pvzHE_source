#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v386 校验：宝藏岛 8-5（游戏里 8-5 = Level7_5，Sun 型传送带）系列改动。
在仓库根目录运行：python3 tools/check_v386.py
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


battle_c = rd("battle/battle.c")
conv_c = rd("gameplay/conveyor_rules.c")
plant_h = rd("orig/td_plant.h")
ps_h = rd("gameplay/plant_sources.h")
ps_c = rd("gameplay/plant_sources.c")
bplants_c = rd("battle/battle_plants.c")
behavior_c = rd("gameplay/plant_behavior.c")
bworld_c = rd("battle/battle_world.c")

# ---- 1. 开局 +900 阳光 ----
expect(re.search(r'g\.sun = g_level->sunManager\.begin;.*?Level7_5.*?g\.sun \+= 900\.0f;', battle_c, re.S) is not None,
       "battle.c 缺少 Level7_5 开局 +900 阳光")

# ---- 2. 坚果模仿者价格 100 -> 50 ----
m = re.search(r'\{ "PlantImitaterW", "坚果模仿者", (\d+),', plant_h)
expect(m is not None, "td_plant.h 找不到 PlantImitaterW 行")
if m:
    expect(m.group(1) == "50", "PlantImitaterW cost 不是 50（现 %s）" % m.group(1))

# ---- 3. 消消乐糖果回归原卡池（v386 曾禁出；v387 已实现其爆炸机制）----
expect("NO_PINATA" not in conv_c, "conveyor_rules.c 仍残留 v386 禁卡覆盖")
belt_cfg = rd("orig/td_conveyor_config.h")
pk18 = re.search(r"CONVEYOR_PACKETS_18\[\] = \{(.*?)\};", belt_cfg, re.S)
expect(pk18 is not None, "生成表缺少 CONVEYOR_PACKETS_18")
if pk18:
    expect("PlantPinata" in pk18.group(1), "生成表 CONVEYOR_PACKETS_18 缺少 PlantPinata")

# ---- 4. 冒险/挑战渠道判定 ----
expect("int plant_has_advchallenge_source(const char *name);" in ps_h,
       "plant_sources.h 缺少 plant_has_advchallenge_source 声明")
fn = re.search(r"int plant_has_advchallenge_source\(const char \*name\) \{.*?\n\}", ps_c, re.S)
expect(fn is not None, "plant_sources.c 缺少 plant_has_advchallenge_source 实现")
if fn:
    body = fn.group(0)
    for table in ("PLANT_UNLOCK_INITIAL", "PLANT_UNLOCK_REWARDS", "CHALLENGE_REWARDS",
                  "DAVE_REWARDS", "DAVE_ORIGINAL_PLANTS"):
        expect(table in body, "advchallenge 判定缺少渠道 %s" % table)
    expect("shop_orig_plant_index" not in body and "shop_packet_plant_index" not in body,
           "advchallenge 判定不应包含商店渠道")

# ---- 5. 变身池过滤 ----
pick = re.search(r"static int imitater_wallnut_pick\(BattlePlantsContext \*ctx, int slot\) \{.*?\n\}", bplants_c, re.S)
expect(pick is not None, "battle_plants.c 缺少 imitater_wallnut_pick")
if pick:
    body = pick.group(0)
    expect("plant_has_advchallenge_source(e->name)" in body, "变身池未按冒险/挑战渠道过滤")
expect('#include "gameplay/plant_sources.h"' in bplants_c, "battle_plants.c 未包含 plant_sources.h")

# ---- 6. 财神伤害降 1/3 ----
pool = re.search(r'pb_marigold_pick.*?\{\s*.*?CoinSilver.*?\};', behavior_c, re.S)
expect(pool is not None, "pb_marigold_pick 弹种表缺失")
if pool:
    body = pool.group(0)
    expect('{ "CoinSilver",   66.7f,  600 }' in body, "CoinSilver 伤害不是 66.7")
    expect('{ "CoinGold",    333.3f,  350 }' in body, "CoinGold 伤害不是 333.3")
    expect('{ "CoinDiamond", 333.3f,  50 }' in body, "CoinDiamond 伤害不是 333.3")
    expect('600 }' in body and '350 }' in body and '50 }' in body, "权重被误改")

# ---- 7. 墓碑吞噬者出卡门禁 ----
gate = re.search(r"static const char \*conveyor_gate_gravebuster\(Game \*world.*?\n\}", bworld_c, re.S)
expect(gate is not None, "battle_world.c 缺少 conveyor_gate_gravebuster")
if gate:
    body = gate.group(0)
    expect('strcmp(g_level->name, "Level7_5")' in body, "gravebuster 门禁未限定 Level7_5")
    expect('world->graves[i].used' in body, "gravebuster 门禁未统计活墓碑")
    # v396b：门禁改用 is_gravebuster_name() 前缀匹配两种吞噬者变体
    expect('is_gravebuster_name(TD_PLANTS[t - 1].saveName)' in body, "gravebuster 门禁未统计带子上的吞噬者")
    expect('if (belt < graves) return name;' in body, "gravebuster 门禁放行条件不对")
    expect('is_gravebuster_name(world->conveyor.pool[i].name)) continue;' in body, "重抽时未剔除吞噬者")
expect("name=conveyor_gate_gravebuster(world,name,counts,random_uint);" in bworld_c,
       "gravebuster 门禁未接入调用链")
# 门禁定义必须在调用点之前
gdef = bworld_c.find("static const char *conveyor_gate_gravebuster")
gcall = bworld_c.find("name=conveyor_gate_gravebuster(world,name,counts,random_uint);")
expect(0 < gdef < gcall, "gravebuster 门禁定义在调用点之后")

if FAIL:
    for f in FAIL:
        print("FAIL:", f)
    sys.exit(1)
print("check_v386: all assertions passed")
