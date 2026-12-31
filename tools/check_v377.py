#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v377：铲除/失去支撑植物后，梯子随搭梯条件失效一起消失。"""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def read(p): return (ROOT / p).read_text(encoding="utf-8")
def fn(source, sig):
    start = source.index(sig)
    op = source.index("{", start)
    depth = 0
    for idx in range(op, len(source)):
        if source[idx] == "{": depth += 1
        elif source[idx] == "}":
            depth -= 1
            if depth == 0: return source[start:idx + 1]
    raise AssertionError(sig)

h = read("native/src/battle/battle_plant_life.h")
c = read("native/src/battle/battle_plant_life.c")
s = read("native/src/battle/battle_zombie_contact_special.c")
checks = []
def ok(name, cond):
    if not cond: raise AssertionError(name)
    checks.append(name)

ok("header_decl", "int plant_accepts_ladder(const Plant *p);" in h and
   "void plant_ladder_revalidate(Game *w, int row, int col);" in h)
accept = fn(c, "int plant_accepts_ladder(")
ok("predicate_reused", all(k in accept for k in
   ("pb_plant_height", "TD_SLOT_SURROUND", "p->shield", '"nut"', '"Nut"')))
reval = fn(c, "void plant_ladder_revalidate(")
ok("reval_checks_supported_and_ladder", "plant_accepts_ladder(p)" in reval and
   "p->ladder" in reval and "p->ladder = 0;" in reval)
destroy = fn(c, "void plant_destroy(")
ok("destroy_revalidates_after_clear",
   destroy.rfind("p->used = 0;") < destroy.rfind("plant_ladder_revalidate(w, row, col);"))
ok("contact_uses_helper", "plant_accepts_ladder(target)" in s)
ok("contact_old_predicate_removed", 'strstr(pdef(target->type)->saveName,"nut")' not in s)
ok("contact_marks_cell", 'p->ladder=1' in s)
print("v377 ladder cleanup: %d/%d" % (len(checks), len(checks)))
