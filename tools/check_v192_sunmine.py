#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v192 阳光土豆雷：引爆产 75 阳光（3 颗 × 25）。纯静态自检，不构建。

v319（2026-12-12，用户调价）：PlantSunMine 费用 45 -> 25；引爆产 75 不变。

背景（用户 2026-11-10）：
  「阳光土豆雷费用改成 45。炸了给 75 阳光（25*3）」

覆盖的落点：
  native/src/orig/td_plant.h                PlantSunMine 的 cost 100 -> 45（v319 再 -> 25）
  native/src/battle/battle_plants.c         新增 mine_sun_drop_spec()，
                                            explode_settle 按它决定颗数 / 面值，
                                            原来是写死的「两颗各 50」
  plant_behavior.h/.c & overrides           注释口径同步（3x25 / 2x50）

只改了阳光土豆雷；寒光土豆雷维持 2026-11-07 定的 2 × 50 = 100。

用法：
  PVZ_ROOT=N:/project/pvzHE_psv python tools/check_v192_sunmine.py
"""
import os
import re
import sys

ROOT = os.environ.get("PVZ_ROOT") or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8", errors="replace") as f:
        return f.read()


def strip_comments(s):
    s = re.sub(r"/\*.*?\*/", "", s, flags=re.S)
    s = re.sub(r"//[^\n]*", "", s)
    return s


ok = 0
bad = 0


def chk(cond, msg):
    global ok, bad
    if cond:
        ok += 1
    else:
        bad += 1
        print("  FAIL: %s" % msg)


plant_h = read("native/src/orig/td_plant.h")
plants = read("native/src/battle/battle_plants.c")
plants_code = strip_comments(plants)
pb_h = read("native/src/gameplay/plant_behavior.h")
pb_c = read("native/src/gameplay/plant_behavior.c")
ov_h = read("native/src/gameplay/plant_behavior_overrides.h")


def plant_row(name):
    """按 TowerDefensePlantRow 的字段顺序解析一行。"""
    m = re.search(r'\{\s*"%s"\s*,\s*"([^"]*)"(.*?)\},' % re.escape(name),
                  plant_h, re.S)
    if not m:
        return None
    cn = m.group(1)
    parts = [p.strip() for p in m.group(2).split(",")]
    parts = [p for p in parts if p]
    return {"cn": cn, "cost": int(parts[0]), "cd": float(parts[1].rstrip("f")),
            "hp": float(parts[2].rstrip("f")), "raw": parts}


print("[1] 植物表：阳光土豆雷费用 25（v192 曾定 45）")
row = plant_row("PlantSunMine")
chk(row is not None, "td_plant.h 里能解析到 PlantSunMine 行")
chk(row and row["cost"] == 25, "PlantSunMine.cost == 25（v192 45 -> v319 25），实际 %s"
    % (row["cost"] if row else "?"))
chk(row and row["cn"] == "阳光土豆雷", "中文名仍是「阳光土豆雷」")
chk(row and abs(row["cd"] - 30.0) < 1e-6, "冷却仍 30 秒（本次不动冷却）")
chk(row and abs(row["hp"] - 300.0) < 1e-6, "血量仍 300（本次不动血量）")
chk(row and len(row["raw"]) == 33,
    "字段数仍为 33（没多列/少列导致整行错位），实际 %d" % (len(row["raw"]) if row else 0))

ice = plant_row("PlantIceSunMine")
chk(ice is not None, "寒光土豆雷行仍可解析")
chk(ice and ice["cost"] == 50, "寒光土豆雷费用保持原值 50 不动（用户只点了阳光土豆雷）")


print("[2] 引爆产阳光：阳光土豆雷 3x25=75，寒光土豆雷 2x50=100")
chk("static void mine_sun_drop_spec(const char *name, int *count, int *value)" in plants,
    "mine_sun_drop_spec() 已定义")
seg = plants[plants.index("static void mine_sun_drop_spec"):]
seg = seg[:seg.index("\n}")]
chk('"PlantSunMine"' in seg, "阳光土豆雷分支按 saveName 判定")
chk("*count = 3;" in seg and "*value = 25;" in seg,
    "阳光土豆雷给 3 颗 × 25")
chk("*count = 2;" in seg and "*value = 50;" in seg,
    "默认分支（寒光土豆雷）仍是 2 颗 × 50")

# explode_settle 尾部必须用规格表，不能再写死
settle = plants_code[plants_code.index("static void explode_settle"):]
settle = settle[:settle.index("\n}")]
chk("mine_sun_drop_spec(d->saveName, &cnt, &val);" in settle,
    "explode_settle 调 mine_sun_drop_spec(d->saveName, ...)")
chk("for (int i = 0; i < cnt; ++i)" in settle,
    "按颗数循环生成，不再固定两次")
chk("battle_world_spawn_sun" in settle, "仍然走 battle_world_spawn_sun 落池")
chk(settle.count("battle_world_spawn_sun") == 1,
    "只有一处生成调用（在循环里），实际 %d" % settle.count("battle_world_spawn_sun"))
chk(", 50);" not in settle, "不再残留写死的 50 面值")
chk("pb_explode_mine_sun(p->type)" in settle, "仍由 PBOV_MINE_SUN 门控")
chk("cold_effect_all_ex" in settle and "cold_screen_flash(ctx, 1.0f)" in settle,
    "寒光土豆雷的全屏冰冻 + 冰蓝闪屏未被改动")

print("[3] 注释口径同步")
chk("3 × 25 = 75" in ov_h or "3x25=75" in ov_h, "overrides 的 PBOV_MINE_SUN 注释写了 3x25")
chk("2 × 50 = 100" in ov_h or "2x50=100" in ov_h, "overrides 注释写了 2x50=100")
chk("3x25=75" in ov_h, "PlantSunMine 表项的 src 标注了 v192 数值")
chk("3x25=75" in pb_h, "plant_behavior.h 的接口注释同步")
chk("3×25=75" in pb_c or "3x25=75" in pb_c, "plant_behavior.c 的标记注释同步")

print("[4] 语法健全性（剥注释后括号平衡）")
for rel in ("native/src/battle/battle_plants.c",
            "native/src/orig/td_plant.h",
            "native/src/gameplay/plant_behavior_overrides.h",
            "native/src/gameplay/plant_behavior.h"):
    s = strip_comments(read(rel))
    s = re.sub(r'"(\\.|[^"\\])*"', '""', s)
    s = re.sub(r"'(\\.|[^'\\])*'", "''", s)
    chk(s.count("{") == s.count("}"), "%s 花括号平衡" % rel)
    chk(s.count("(") == s.count(")"), "%s 圆括号平衡" % rel)

print()
print("v192 阳光土豆雷自检：%d 项通过，%d 项失败" % (ok, bad))
sys.exit(1 if bad else 0)
