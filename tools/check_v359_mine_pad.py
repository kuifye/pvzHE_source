"""v371 土豆雷接触窗口与伤害窗口统一：只走 explode_grid_hit()，去掉
 * v359 的 0.25 格亚格容差（此前 0.5 格半径被 (int) 截断成单格，
 * 触发框宽于伤害框，导致「提前引爆却炸不到僵尸」）。

纯静态自检，不构建。
"""

import io
import sys

ROOT = "/mnt/nas/project/pvzHE_psv/"
fails = []
oks = 0


def chk(cond, msg):
    global oks
    if cond:
        oks += 1
        print("  PASS  " + msg)
    else:
        fails.append(msg)
        print("  FAIL  " + msg)


def read(p):
    return io.open(ROOT + p, encoding="utf-8", errors="replace").read()


plants = read("native/src/battle/battle_plants.c")
vehicle = read("native/src/battle/battle_zombie_vehicle.c")
geom = read("native/src/battle/battle_geometry.h")
common = read("native/src/battle/battle_common.h")
behavior = read("native/src/gameplay/plant_behavior.c")
ov = read("native/src/gameplay/plant_behavior_overrides.h")

print("[1] 0.25 格亚格容差已移除")
chk("MINE_CONTACT_PAD" not in plants, "MINE_CONTACT_PAD 宏已移除")
chk("battle_zombie_body_col_span(z, &zlo, &zhi);" not in plants,
    "接触判定不再使用连续身体框放宽")

print("[2] 连续格列换算 / 身体框仍保留（伤害侧与载具判定需要）")
chk("static inline float terrain_point_grid_col_f(int row, float x)" in geom,
    "地形连续格列换算存在")
chk("void battle_zombie_body_col_span(const Zombie *z, float *out_lo, float *out_hi) {" in vehicle,
    "连续身体框有实现")
chk("void battle_zombie_body_col_span(const Zombie *z, float *out_lo, float *out_hi);" in common,
    "连续身体框已对外声明")
chk("battle_zombie_body_cols(z, &zc0, &zc1);" in vehicle,
    "整数格列窗口仍由连续身体框推导")

print("[3] 地雷接触分流与伤害窗口严格统一")
mine_i = plants.find("if (pb_is_potato_mine(type)) {")
line_i = plants.find("if (ex->method == PB_EXP_LINE) {", mine_i + 1)
blk = plants[mine_i:line_i]
chk(mine_i > 0 and line_i > mine_i, "地雷分流仍在 LINE 兜底之前")
chk("if (z->row != r) continue;" in blk, "触发仍限本行")
chk("if (explode_grid_hit(ex, r, c, z)) { trigger = 1; break; }" in blk,
    "触发直接复用 explode_grid_hit（与 apply_explode 同源）")
chk("zc < c - 1 || zc > c + 1" not in blk, "没有旧版 c±1 列窗口")
chk("MINE_CONTACT_PAD" not in blk, "分流块内无容差公式")
chk("return trigger;" in blk, "命中后直接返回")

print("[4] 上膛/引信/伤害不动")
chk("if (pb_is_potato_mine(type)) return 0.0f;" in behavior, "土豆雷引信仍恒 0")
chk("return 15.0f;" in behavior, "火爆地雷仍 15s 上膛")
row = ""
for ln in ov.split("\n"):
    if "PlantPotatoMineR" in ln and "PB_EXP_LINE" in ln:
        row = ln
        break
chk("PB_EXP_LINE" in row and "1800" in row, "整行 1800 伤害不变")

print("\n%d 项通过，%d 项失败" % (oks, len(fails)))
if fails:
    for f in fails:
        print("  FAILED: " + f)
    sys.exit(1)
