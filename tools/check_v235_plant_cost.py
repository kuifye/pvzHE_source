#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v235 静态自检：火焰坚果(PlantFirenut)与火炬树桩(PlantTorchwood)价格调整。

需求：火焰坚果价格 -> 200，火炬树桩价格 -> 165。
v319（2026-12-12，用户调价）：火焰坚果 200 -> 125；火炬树桩不动。
价格(cost)是 td_plant.h 每行植物定义的第 3 个字段（name, 中文名, cost, ...）。
本脚本只验证数值与表结构完整性，不编译、不运行游戏。
"""
import re
import sys
import os

ok = 0
fail = 0


def chk(cond, msg):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print("FAIL:", msg)


HERE = os.path.dirname(os.path.abspath(__file__))
PLANT_H = os.path.normpath(os.path.join(HERE, "..", "native", "src", "orig", "td_plant.h"))

src = open(PLANT_H, encoding="utf-8").read()

# 解析每行 { "Name", "中文名", cost, ... } 的第 3 个字段（cost）。
row_pat = re.compile(r'\{\s*"([^"]+)"\s*,\s*"[^"]*"\s*,\s*([0-9]+)')
costs = {}
broken = []
for m in row_pat.finditer(src):
    name = m.group(1)
    try:
        costs[name] = int(m.group(2))
    except ValueError:
        broken.append(name)

chk(not broken, "td_plant.h 中存在无法解析 cost 的行: %s" % broken)

# 全文件花括号平衡（数据表完整性兜底）。
# 注释里会出现转义写法 `\}`（第 427 行讲 check_v138 正则的那句），
# 直接对全文 count 会凭空多出一个右括号 —— 先剥掉 C 注释再数。
code_only = re.sub(r'/\*.*?\*/', '', src, flags=re.S)
code_only = re.sub(r'//[^\n]*', '', code_only)
opens = code_only.count("{")
closes = code_only.count("}")
chk(opens == closes, "td_plant.h 花括号不平衡: {=%d }=%d" % (opens, closes))

# 目标断言。
chk(costs.get("PlantFirenut") == 125,
    "PlantFirenut(火炬坚果) 价格应为 125（v235 200 -> v319 125），实际 %s" % costs.get("PlantFirenut"))
# v395（用户）：火炬树桩 165 -> 125。
chk(costs.get("PlantTorchwood") == 125,
    "PlantTorchwood(火炬树桩) 价格应为 125，实际 %s" % costs.get("PlantTorchwood"))

# 不该被误伤的相邻植物：杨桃树桩/僵尸火炬树桩/坑洞坚果保持不变（仅核对存在）。
for n in ("PlantTorchwoodStar", "PlantTorchwoodZ", "PlantFirenutBowling"):
    chk(n in costs, "td_plant.h 缺少相邻植物定义: %s" % n)

print("\n%d 项通过 / %d 项失败" % (ok, fail))
sys.exit(1 if fail else 0)
