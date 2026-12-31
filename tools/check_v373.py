#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v373 专项：高冰果死亡全图冰冻 + 冰冻坚果降价 150。"""
import io, os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def read(p): return io.open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read()

ok = bad = 0
def chk(c, m):
    global ok, bad
    ok += 1 if c else 0
    if not c: bad += 1; print("  FAIL  " + m)

ov = read("native/src/gameplay/plant_behavior_overrides.h")
bp = read("native/src/battle/battle_plants.c")
life = read("native/src/battle/battle_plant_life.c")
plant = read("native/src/orig/td_plant.h")

print("== A. 高冰果亡语 PB_EXP_COLD ==")
m = re.search(r'\{ "PlantIceTallnut",[^\n]*PB_EXP_COLD,[^\n]*PBOV_DEATH_EXPLODE', ov)
chk(bool(m), "覆盖表高冰果 method=PB_EXP_COLD 且 PBOV_DEATH_EXPLODE")
chk("PlantIceTallnut", "占位" if False else "PlantIceTallnut" in ov)
chk('"IceTallnut.cs DestroySet -> CreateColdEffect(camp,gridPos)"' in ov, "注释指向逆向 DestroySet")
chk(not re.search(r'\{ "PlantIceTallnut",[^\n]*PB_EXP_RANGE', ov), "旧的 1x1/1000 PB_EXP_RANGE 已移除")

print("== B. 亡语路径 cold_effect_all + 满强度屏闪 ==")
blk = bp[bp.find("void battle_plants_explode("):bp.find("void battle_plants_explode_visual(")]
chk("if (ex->method == PB_EXP_COLD)" in blk, "battle_plants_explode 处理 PB_EXP_COLD")
chk("cold_effect_all(&ctx);" in blk, "调用 cold_effect_all（全场冻 3s + 20 伤害 + Frozen 音）")
chk("cold_screen_flash(&ctx, 1.0f);" in blk, "满强度冰蓝屏闪（与寒冰菇/寒冰炸弹同套）")

print("== C. 亡语跳过爆炸音与爆炸云 ==")
blk2 = life[life.find("if (pb_death_explode(type, &dx)) {"):life.find("battle_plants_death_spawn(w, fx, p, row, col);")]
chk("if (dx.method != PB_EXP_COLD)" in blk2, "PB_EXP_COLD 跳过爆炸音")
chk(blk2.count("audio_sfx_play(audio_sfx_explode_for") == 1, "爆炸音只在非 cold 分支")
chk(blk2.count("battle_plants_explode_visual(") == 1, "爆炸云只在非 cold 分支")
chk("battle_plants_explode(w, fx, &dx, row, col, pb_can_hit_air(type));" in blk2,
    "cold 仍汇入 battle_plants_explode")

print("== D. 冰冻坚果价格 225 -> 150 ==")
r = re.search(r'\{ "PlantIcenut", "冰冻坚果", (\d+),', plant)
chk(r and int(r.group(1)) == 150, "PlantIcenut 价格 150（实际 %s）" % (r.group(1) if r else "-"))
chk("死亡冻结全场 3s（v319 已有）" in plant, "注释标明 v319 亡语冻结保留")

print("\nv373 check: %d PASS / %d FAIL" % (ok, bad))
sys.exit(1 if bad else 0)
