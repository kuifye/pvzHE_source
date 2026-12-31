"""v358 火爆地雷接触窗口修正（v359 起本格外再加 0.25 格微容差）：整行伤害保留。

纯静态自检，不构建。核查：
  1) 接触判定按 pb_is_potato_mine 提前分流，仍走 explode_grid_hit 本格窗口；
  2) v316 的 c±1 列窗口不再作用于地雷；
  3) 上膛时长/引信不变（15s / 0），LINE 伤害形状仍为整行 1800；
  4) 调用点把 type 传进判定。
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
behavior = read("native/src/gameplay/plant_behavior.c")
ov = read("native/src/gameplay/plant_behavior_overrides.h")

print("[1] 本格接触分流")
chk("static int plant_explode_contact_trigger(BattlePlantsContext *ctx,\n        int type, const PbExplode *ex, int r, int c, int air_ok)" in plants,
    "接触判定函数接收植物 type")
mine_i = plants.find("if (pb_is_potato_mine(type)) {")
line_i = plants.find("if (ex->method == PB_EXP_LINE) {", mine_i + 1)
chk(mine_i > 0 and line_i > mine_i, "地雷分流出现在 LINE 分支之前")
blk = plants[mine_i:mine_i + 900]  # v359 起分支内多了一段亚格容差判定
chk("explode_grid_hit(ex, r, c, z)" in blk, "地雷保留 explode_grid_hit 本格窗口")
chk("return trigger;" in blk, "地雷命中后立即返回，不再落入 LINE 分支")
chk("zc < c - 1 || zc > c + 1" not in blk, "地雷分支没有 c±1 列旧窗口")
chk("土豆雷家族的**接触框**一律是自身所在格" in plants, "改动注释留存（原作依据）")

print("[2] 上膛与引信不变")
chk("if (ex.method == PB_EXP_LINE) return 1;" in behavior,
    "v316 的 LINE 地雷识别保留（会上膛）")
chk('if (r && r->saveName && !strcmp(r->saveName, "PlantPotatoMine")) return 13.0f;' in behavior,
    "普通土豆雷仍为 13s")
chk("return 15.0f;" in behavior, "其它土豆雷（含火爆）仍为 15s")
chk("if (pb_is_potato_mine(type)) return 0.0f;" in behavior,
    "土豆雷引信恒 0（不靠引信自爆）")
chk('v316：火爆地雷 PlantPotatoMineR 是「上膛后整行接触引爆」的土豆雷' in behavior,
    "v316 行为注释保留")

print("[3] 伤害形状不变")
chk('{ "PlantPotatoMineR",         -1, -1, PB_EXP_LINE,' in ov,
    "火爆地雷仍是 PB_EXP_LINE（整行伤害）")
row = ""
for ln in ov.split("\n"):
    if "PlantPotatoMineR" in ln and "PB_EXP_LINE" in ln:
        row = ln
        break
chk("1800" in row, "整行伤害仍是 1800")

print("[4] 调用点")
chk("trigger = plant_explode_contact_trigger(ctx, p->type, &ex, r, c, air_ok);" in plants,
    "调用点传入 p->type")
chk("trigger = plant_explode_contact_trigger(ctx, &ex, r, c, air_ok);" not in plants,
    "旧四参数调用已移除")

print("\n%d 项通过，%d 项失败" % (oks, len(fails)))
if fails:
    for f in fails:
        print("  FAILED: " + f)
    sys.exit(1)
