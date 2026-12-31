# -*- coding: utf-8 -*-
import sys

ROOT = "/mnt/nas/project/pvzHE_psv/"
ok = 0
fail = 0

def chk(name, cond):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print("FAIL:", name)

d = open(ROOT + "native/src/battle/battle_damage.c", encoding="utf-8").read()
z = open(ROOT + "native/src/battle/battle_zombies.c", encoding="utf-8").read()

# 半血门禁镜像
chk("throw_edge 镜像三元", "float throw_edge = z->hypno" in d)
chk("魅惑阈值 COLS-5", "? W2SX(GRID_X + (COLS - 5.0f) * CELL_W)" in d)
chk("普通阈值 5", ": W2SX(GRID_X + 5.0f * CELL_W);" in d)
chk("魅惑向左边界判定", "(z->hypno ? (z->x < throw_edge) : (z->x > throw_edge))" in d)

# 起飞点 / 落点镜像
chk("起飞点按 hypno 镜像", "float x0 = z->x + (z->hypno ? S(CELL_W) * 0.35f : -S(CELL_W) * 0.35f);" in z)
chk("land_ref 独立", "float land_ref = W2SX(GRID_X + (col - 1.0f) * CELL_W);" in z)
chk("魅惑向右投", "if (z->hypno) {\n        x1 = x0 + fabsf(land_ref - x0);" in z)
chk("普通落点夹左缘", "float floor_x = W2SX(GRID_X + 0.5f * CELL_W);" in z and "if (x1 < floor_x) x1 = floor_x;" in z)
chk("RNG 流不变", "float col = GARG_IMP_LAND_MIN + rf * (GARG_IMP_LAND_MAX - GARG_IMP_LAND_MIN);" in z)
chk("阵营继承不变", "if (z->hypno) zombie_hypnotize(imp);" in z)

print("v374 hypno giant imp: %d/%d" % (ok, fail))
sys.exit(1 if fail else 0)
