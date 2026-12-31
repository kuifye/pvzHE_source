#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v353 静态自检：猫尾草族定价 + 玉米卷香蒲攻速。

需求（用户 2026-11-27）：
  · 传送猫尾草   175 -> 235
  · 魔法猫尾草   225 -> 255
  · 玉米卷香蒲   225 -> 245，fireInterval 1.5 -> 1.3 秒
其余植物、其余字段一律不得变动。

价格(cost) 与射速(fireInterval) 都只存在于 native/src/orig/td_plant.h：
卡片费用运行时读 pdef(t)->cost，射速读 d->fireInterval（经 pb_fire_interval，
这三株都不在 plant_behavior_overrides.h 的覆盖表里，所以表值就是最终值）。
"""
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, ".."))
PLANT_H = os.path.join(ROOT, "native", "src", "orig", "td_plant.h")
BAK = "/tmp/td_plant.h.bak-v353"

ok = fail = 0


def chk(cond, msg):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print("FAIL:", msg)


ROW = re.compile(
    r'\{\s*"([A-Za-z0-9_]+)",\s*"([^"]*)",\s*(\d+),\s*([0-9.]+)f,\s*([0-9.]+)f,\s*([0-9.]+)f,')


def parse(path):
    src = io.open(path, encoding="utf-8").read()
    out = {}
    for m in ROW.finditer(src):
        out[m.group(1)] = {
            "cn": m.group(2),
            "cost": int(m.group(3)),
            "cooldown": float(m.group(4)),
            "hp": float(m.group(5)),
            "interval": float(m.group(6)),
        }
    return out


cur = parse(PLANT_H)
chk(len(cur) > 300, "植物表解析条数异常：%d" % len(cur))

# ---- 1. 目标值 ----
chk(cur["PlantCatTailTP"]["cost"] == 235,
    "传送猫尾草 cost 应为 235，实为 %s" % cur["PlantCatTailTP"]["cost"])
chk(cur["PlantCattailMagic"]["cost"] == 255,
    "魔法猫尾草 cost 应为 255，实为 %s" % cur["PlantCattailMagic"]["cost"])
chk(cur["PlantKabbageTail"]["cost"] == 225,   # v380 用户再改 245 -> 225
    "玉米卷香蒲 cost 应为 225，实为 %s" % cur["PlantKabbageTail"]["cost"])

# ---- 2. 射速 ----
chk(abs(cur["PlantKabbageTail"]["interval"] - 1.3) < 1e-6,
    "玉米卷香蒲 fireInterval 应为 1.3，实为 %s" % cur["PlantKabbageTail"]["interval"])
# 另外两株没让改攻速，钉住防止顺手改错
chk(abs(cur["PlantCatTailTP"]["interval"] - 1.43) < 1e-6,
    "传送猫尾草 fireInterval 应保持 1.43，实为 %s" % cur["PlantCatTailTP"]["interval"])
chk(abs(cur["PlantCattailMagic"]["interval"] - 3.0) < 1e-6,
    "魔法猫尾草 fireInterval 应保持 3.0，实为 %s" % cur["PlantCattailMagic"]["interval"])

# ---- 3. 三株的其它字段未动（血量 / 卡片 CD / 弹种索引照旧）----
chk(cur["PlantCatTailTP"]["hp"] == 300 and cur["PlantCatTailTP"]["cooldown"] == 30.0,
    "传送猫尾草 血量/卡片CD 被误改")
chk(cur["PlantCattailMagic"]["hp"] == 300 and cur["PlantCattailMagic"]["cooldown"] == 30.0,
    "魔法猫尾草 血量/卡片CD 被误改")
chk(cur["PlantKabbageTail"]["hp"] == 300 and cur["PlantKabbageTail"]["cooldown"] == 30.0,
    "玉米卷香蒲 血量/卡片CD 被误改")

# ---- 4. 全表对照备份：只允许这三株的价格/射速变化 ----
if os.path.exists(BAK):
    old = parse(BAK)
    chk(set(old) == set(cur), "植物集合发生变化（新增/删除行）")
    diffs = []
    for name in old:
        if name not in cur:
            continue
        for f in ("cost", "interval", "hp", "cooldown"):
            if old[name][f] != cur[name][f]:
                diffs.append((name, f, old[name][f], cur[name][f]))
    allowed = {
        ("PlantCatTailTP", "cost"),
        ("PlantCattailMagic", "cost"),
        ("PlantKabbageTail", "cost"),
        ("PlantKabbageTail", "interval"),
    }
    unexpected = [d for d in diffs if (d[0], d[1]) not in allowed]
    chk(not unexpected, "出现预期外的数值改动：%s" % (unexpected,))
    chk(len(diffs) == 4, "改动字段数应为 4，实为 %d：%s" % (len(diffs), diffs))
else:
    print("WARN: 找不到 %s，跳过全表对照" % BAK)

# ---- 5. 价格阶梯 235 / 245 / 255 ----
chk(cur["PlantKabbageTail"]["cost"] < cur["PlantCatTailTP"]["cost"] <
    cur["PlantCattailMagic"]["cost"],
    "三株价格不再是 225 < 235 < 255 的阶梯")

print("检查项：%d 通过 / %d 失败" % (ok, fail))
print("  传送猫尾草   cost=%d  cd=%.2fs" %
      (cur["PlantCatTailTP"]["cost"], cur["PlantCatTailTP"]["interval"]))
print("  玉米卷香蒲   cost=%d  cd=%.2fs" %
      (cur["PlantKabbageTail"]["cost"], cur["PlantKabbageTail"]["interval"]))
print("  魔法猫尾草   cost=%d  cd=%.2fs" %
      (cur["PlantCattailMagic"]["cost"], cur["PlantCattailMagic"]["interval"]))
sys.exit(1 if fail else 0)
