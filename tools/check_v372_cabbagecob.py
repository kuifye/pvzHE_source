# -*- coding: utf-8 -*-
"""v372 玉米卷迫击炮普通炮弹落点格 AOE + 0.3s 黄油纯定身自检。"""
import re, sys

ROOT = "/mnt/nas/project/pvzHE_psv"
H = open(ROOT + "/native/src/battle/battle_internal.h", encoding="utf-8").read()
C = open(ROOT + "/native/src/battle/battle.c", encoding="utf-8").read()

ok = 0
bad = 0
def chk(name, cond):
    global ok, bad
    if cond: ok += 1
    else: bad += 1; print("FAIL:", name)

m = re.search(r"#define\s+CABBAGE_COB_STUN_SEC\s+([0-9.]+)f", H)
chk("CABBAGE_COB_STUN_SEC=0.3", bool(m) and abs(float(m.group(1)) - 0.3) < 1e-6)
chk("不再有 CABBAGE_COB_FREEZE_SEC", "CABBAGE_COB_FREEZE_SEC" not in H and "CABBAGE_COB_FREEZE_SEC" not in C)
chk("黄油常量仍在", "#define CABBAGE_COB_BUTTER_CHANCE 0.10f" in H and "#define CABBAGE_COB_BUTTER_SEC    4.0f" in H)

i = C.find("if (b->land_cell_all && b->camp == BULLET_CAMP_PLANT)")
j = C.find("const char *name = TD_PROJECTILES", i)
blk = C[i:j] if i >= 0 and j > i else ""
chk("land_cell_all 分支存在", bool(blk))
chk("落点格 AOE 伤害", "damage_zombie(z, b->dmg);" in blk)
chk("黄油判定不变", "rndf(0.0f, 1.0f) < CABBAGE_COB_BUTTER_CHANCE" in blk)
chk("黄油定身不变", "z->butter_time = CABBAGE_COB_BUTTER_SEC;" in blk)
chk("else-if 走黄油通道", "else if (!z->air && z->butter_time < CABBAGE_COB_STUN_SEC)" in blk)
chk("普通弹挂 butter", "z->butter = 1;" in blk)
chk("普通弹 butter_time=0.3", "z->butter_time = CABBAGE_COB_STUN_SEC;" in blk)
chk("不写 z->freeze 赋值", not re.search(r"z->freeze\s*=", blk))
chk("冻结仅地面单位", blk.count("!z->air") >= 2)
chk("不额外消耗 rndf", blk.count("rndf(") == 1)

print("v372 check: %d passed, %d failed" % (ok, bad))
sys.exit(0 if bad == 0 else 1)
