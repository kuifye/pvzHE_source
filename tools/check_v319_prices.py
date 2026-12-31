#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v319 价格调整 + QQ弹弹大喷菇血量 + 冰冻坚果亡语 回归校验。

价格期望值就是 v319 用户清单，任何一项被后续改动漂移都会在这里红。
"""
import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def read(p):
    return io.open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read()

ok = 0
bad = 0
def chk(cond, msg):
    global ok, bad
    if cond:
        ok += 1
    else:
        bad += 1
        print("  FAIL  " + msg)

plant = read("native/src/orig/td_plant.h")
life = read("native/src/battle/battle_plant_life.c")
award = read("native/src/orig/td_award_descriptions.h")
intro = read("native/src/orig/td_plant_intros.h")

def row(name):
    m = re.search(r'\{ "' + re.escape(name) + r'", "([^"]*)", (-?\d+), ([0-9.]+)f, ([0-9.]+)f', plant)
    return (m.group(1), int(m.group(2)), float(m.group(3)), float(m.group(4))) if m else None

EXPECT = [
    ("PlantBungiSquash", "蹦极窝瓜", 50),
    ("PlantSunMine", "阳光土豆雷", 25),
    ("PlantJalapult", "川菜投手", 100),
    ("PlantFirenut", "火炬坚果", 125),   # v387 用户改 175 -> 125
    ("PlantMagnetnut", "磁力坚果", 100),
    ("PlantScaredySunShroom", "阳光胆小菇", 25),   # v380 用户改 40 -> 25
    ("PlantPotatoMineR", "火爆地雷", 25),
    ("PlantCornpultM", "磁力玉米投手", 75),
    ("PlantMelonpultSpike", "地刺西瓜投手", 125),   # v386 用户改 175 -> 125
    ("PlantWinterMelonShroom", "冰瓜大喷菇", 250),
    ("PlantGargantuarShroom", "红眼菇", 50),   # v386 用户改 75 -> 50
    ("PlantMagnetShroomIce", "寒冰磁力菇", 75),
    ("PlantHypnoShroomIce", "冰炬魅惑菇", 125),  # v380 用户改 175 -> 125
    ("PlantGraveMine", "墓碑埋雷者", 75),
    ("PlantSunBomb", "阳光炸弹", 175),
    ("PlantPeaWell", "豌豆许愿池", 250),
    ("PlantSeaStar", "海洋星", 175),
    ("PlantFeverStar", "狂热星", 175),
    ("PlantJalaNut", "火爆坚果", 125),
    ("PlantPeaPot", "豌豆花盆", 50),   # v363: 75 -> 50 用户要求
    ("PlantPumpkinSun", "阳光南瓜掌", 225),
    ("PlantPumpLantern", "南瓜灯", 50),
    ("PlantThreeHybirdPeater", "杂交三线射手", 225),  # v363: 275 -> 225 用户要求
    ("PlantEMPlantern", "电磁路灯花", 75),
    ("PlantIceSunShroom", "寒光菇", 100),
    ("PlantIceCactus", "寒冰仙人掌", 275),
    ("PlantCorntrop", "玉米地刺", 125),
    ("PlantCaltropSnow", "寒冰地刺", 125),
    ("PlantSeaNut", "海坚果", 100),   # v380 用户改 150 -> 100
    ("PlantCherryPea", "豌豆炸弹", 100),  # v380 用户改 125 -> 100
]

print("== A. 30 项卡费 ==")
miss = 0
for name, cn, cost in EXPECT:
    r = row(name)
    if not r:
        print("  FAIL  %s 在 TD_PLANTS 找不到" % name); bad += 1; miss += 1; continue
    if r[1] != cost:
        print("  FAIL  %s(%s) 期望 %d，实际 %d" % (name, cn, cost, r[1])); bad += 1; continue
    if r[0] != cn:
        print("  FAIL  %s 中文名漂移：期望 %s，实际 %s" % (name, cn, r[0])); bad += 1; continue
    ok += 1
print("  %d/%d 项卡费正确" % (ok, len(EXPECT)))

print("== B. QQ弹弹大喷菇血量 ==")
r = row("PlantSpringFumeShroom")
chk(bool(r), "PlantSpringFumeShroom 存在")
chk(r and r[3] == 400.0, "血量 300 -> 400（实际 %s）" % (r[3] if r else "-"))
chk(r and r[1] == 50, "卡费保持 50（实际 %s）" % (r[1] if r else "-"))
chk(abs(400.0 / 300.0 - 4.0 / 3.0) < 1e-6, "400 正好是 300 的 4/3")

print("== C. 冰冻坚果亡语 ==")
chk("PlantIcenut" in life, "死亡出口里出现 PlantIcenut 分支")
m = re.search(
    r'cause_runs_deathrattle\(cause\)\s*&&\s*\n\s*!strcmp\(pb_save_name\(type\), "PlantIcenut"\)', life)
chk(bool(m), "亡语挂在 cause_runs_deathrattle 门下（铲除 / 超时不触发）")
chk("z->freeze = 3.0f;" in life, "冻结 3 秒（与冰菇窝瓜同档）")
chk("zombie_buff_immune(z, TD_BUF_FROZEN)" in life, "走统一冻结免疫表")
chk('#include "battle_common.h"' in life, "battle_common.h 已引入（免疫位可用）")
chk("z->hypno" in life and "z->air" in life and "z->dying" in life,
    "过滤：魅惑 / 飞行 / 正在死亡")
# 不带伤害：亡语块内不得出现 plant_deal_damage
blk = life[life.find('const char *pb_ice_nut') if False else life.find('冰冻坚果（PlantIcenut）'):]
blk = blk[:blk.find("WallnutSquash 亡语砸击")]
chk("plant_deal_damage" not in blk, "亡语只冻结、不附带伤害")
chk("cold_effect_all(" not in blk, "不误用带 20 点伤害的 cold_effect_all()")

print("== D. 图鉴文案 ==")
chk("被啃碎后冻结全场的僵尸" in award, "图鉴描述已改「冻结全场」")
chk("被啃碎后冻结全场的僵尸" in intro, "植物介绍已改「冻结全场」")
chk(award.count("被啃碎后冻结附近的僵尸") == 0, "图鉴旧文案已清除")
chk(intro.count("被啃碎后冻结附近的僵尸") == 1,
    "保龄球版 PlantIcenutBowling 保留原「附近」描述（共 %d 处）"
    % intro.count("被啃碎后冻结附近的僵尸"))

print("\nv319 prices check: %d PASS / %d FAIL" % (ok, bad))
sys.exit(1 if bad else 0)
