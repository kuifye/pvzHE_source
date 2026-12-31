#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""弹射组件源代码约束，非实际 Vita 编译/真机行为测试。"""
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[1]
def rd(s): return (ROOT/s).read_text(encoding="utf-8")
def bare(s): return re.sub(r'//[^\n]*','',re.sub(r'/\*.*?\*/','',s,flags=re.S))
bp=rd("native/src/battle/battle_plants.c")
sp=bare(rd("native/src/battle/battle_plant_spring.c"))
hd=rd("native/src/battle/battle_plant_spring.h")
cm=rd("native/CMakeLists.txt")
checks={
  "one Vita build source":cm.count("src/battle/battle_plant_spring.c")==1,
  "one exported spring":sp.count("int battle_plant_spring_try(")==1 and
     "int battle_plant_spring_try(" in hd and "static int comp_spring_try(" not in bp,
  "exclusive post-timed stage":bp.index("battle_plant_spring_try(ctx->world")>
     bp.index("plant_components_update_timed(ctx,"),
  "PBOV gate preserved":"if (pb_is_spring(p->type))" in sp,
  "ground and spring cooldown":"if (z->air) continue;" in sp and
     "if (z->spring_cd > 0.0f) continue;" in sp,
  "full immunity retained":"td_zombie_buff_flags(zdef(z)->name) == TD_BUF_ALL" in sp,
  "reach window":"fabsf(z->x - px) > S(CELL_W * 0.7f)" in sp,
  "two-cell launch":"z->launch_dx = S(CELL_W * 2.0f);" in sp and
     "z->launch_t  = 2.0f;" in sp,
  "0.5 second cooldown":"z->spring_cd = 0.5f;" in sp,
  "ice variant freeze":'strcmp(d->saveName, "PlantSpringFumeShroomIceCold")' in sp and
     "z->freeze = 3.0f;" in sp,
  "no zombie damage":"effects->damage_zombie(" not in sp,
  "one-quarter plant loss":"plant_apply_damage(world, p, p->max_hp / 4.0f," in sp and
     "PLANT_HURT_BITE, effects);" in sp,
  "stop on fourth hit":"if (!p->used) break;" in sp,
  "exclusive return":"return 1;" in sp and
     "if (battle_plant_spring_try(ctx->world, ctx->effects" in bp,
}
for name, ok in checks.items(): print(("PASS " if ok else "FAIL ")+name)
if not all(checks.values()):raise SystemExit(1)
print("PASS spring contracts (%d)"%len(checks))
