#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Mote 三模块迁移的源码契约，不代表 PSV 编译或行为验收。"""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def rd(s):return (R/s).read_text(encoding="utf-8")
main=rd("native/src/battle/battle_plants.c")
pool=rd("native/src/battle/battle_plant_mote_pool.c")
target=rd("native/src/battle/battle_plant_mote_target.c")
beh=rd("native/src/battle/battle_plant_mote_behavior.c")
fog=rd("native/src/battle/battle_fog.c")
cm=rd("native/CMakeLists.txt")
wake=main[main.index("static void sunpea_wake_tick("):main.index("static int plant_update_visual_gate(")]
emit=beh[beh.index("static void mote_emit_collect("):beh.index("static void mote_advance_owned(")]
motion=beh[beh.index("static void mote_advance_owned("):beh.index("void battle_plant_mote_update(")]
selection=target[target.index("Zombie *battle_plant_mote_choose_target("):]
checks={
 "CMake 3 sources":all(cm.count("src/battle/"+s+".c")==1 for s in
    ("battle_plant_mote_pool","battle_plant_mote_target","battle_plant_mote_behavior")),
 "old component removed":"static void comp_mote_update(" not in main,
 "additive order":main.index("comp_sunpad_update(ctx,")<
    main.index("battle_plant_mote_update(ctx->world")<
    main.index("comp_sunpea_update(ctx,"),
 "sweep at original phase":main.index("battle_plant_motes_sweep(world);")<
    main.index("battle_plant_respawn_consume(world, dt);"),
 "claimed skip in all 3 owners":"if (battle_plant_mote_claimed(w, i)) continue;" in pool
    and "if (battle_plant_mote_claimed(w, i)) continue;" in motion
    and "if (battle_plant_mote_claimed(w, i)) continue;" in wake,
 "wake flight remains in host":"m->mote_ox + (tx - m->mote_ox) * u" in wake,
 "periods unchanged":"CAT_MOTE_SEC        15.0f" in beh and
    "HYPNO_SUN_CD         20.0f" in beh,
 "first free slot before RNG":pool.index("if (slot < 0) return;")<
    pool.index("b->mote_t = effects->rndf(0.0f, 6.28f);")<
    pool.index("b->mote_wait = effects->rndf(1.2f, 2.6f);")<
    pool.index("effects->rndf(-wander_r, wander_r)")<
    pool.index("effects->rndf(-12.0f, 8.0f)"),
 "mist densest cell":"if (v > best) { best = v; bc = cc2; br = rr2; }" in pool,
 "owner slot tracked":"b->mote_owner_slot = p->slot;" in pool and
    "b->mote_owner_slot != p->slot" in motion,
 "emit before motion":beh.index("mote_emit_collect(w, effects,")<
    beh.index("mote_advance_owned(w, effects,"),
 "inspiration excluded":"s->flying || s->sucked || s->insp" in emit,
 "locked nearest sun means defer":"best >= 0 && !battle_plant_mote_sun_claimed(w, best)" in emit,
 "target first max HP then rank":selection.index("float top_hp = -1.0f;")<
    selection.index("int tier = hypno_spore_tier(q, top_hp);"),
 "boss exclusion shared":target.count("battle_plant_kelp_is_undragable(q)") == 3,
 "hypno vs damage sun":motion.index("zombie_hypnotize(zt)")<
    motion.index("effects->damage_zombie(zt, CAT_MOTE_DMG)")<
    motion.index("battle_world_spawn_sun(w, b->x, b->y, CAT_MOTE_SUN);"),
 "fog follows active Motes after regrowth":fog.index("fog_clear_motes(w, cols, rows, dt);") >
    fog.index("float in_step = fog_fade_in_rate(w) * dt;") and
    "float cx = (b->x - x0)" in fog and "float cy = (b->y - y0)" in fog,
 "new Mote offered before first movement":"mote_offer_to_solar_plant(w, slot, r, c);" in pool,
}
for name,ok in checks.items():print(("PASS " if ok else "FAIL ")+name)
if not all(checks.values()):raise SystemExit(1)
print("PASS %d mote contracts"%len(checks))
