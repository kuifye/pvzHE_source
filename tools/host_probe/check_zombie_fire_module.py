#!/usr/bin/env python3
"""T28: generic FireComponent ownership, phase and short-circuit invariants.
This check is intentionally source-only; it cannot replace device integration.
"""
from pathlib import Path

R = Path(__file__).resolve().parents[2]
def read(file): return (R / file).read_text(encoding="utf-8")
z = read("native/src/battle/battle_zombies.c")
fire = read("native/src/battle/battle_zombie_fire.c")
h = read("native/src/battle/battle_zombie_fire.h")
cm = read("native/CMakeLists.txt")
wf = read(".github/workflows/psv-render-guard.yml")
assert "src/battle/battle_zombie_fire.c" in cm
assert "battle_zombie_fire_tick(&fire, z, dt);" in z
assert ".plant_target = plant_is_zombie_target" in z
assert ".ally_row_target = battle_zombie_fire_ally_row_target" in z
assert "static void zombie_fume_attack(" not in z
assert "static void zombie_gloom_attack(" not in z
assert "static int zombie_fire_row_target(" not in z
assert "static void zombie_fire_volley(" not in z
assert "static int zombie_ally_row_target(" not in z
assert "static int zombie_fire_prepare(" in fire
assert "static void zombie_fire_emit(" in fire
assert "void battle_zombie_fire_tick(" in fire
assert "int battle_zombie_fire_ally_row_target(" in fire
assert "int battle_zombie_fire_ally_row_target(" in h
assert "BattleZombieFireContext" in h
assert "ctx->plant_target(q->type)" in fire
assert "zombie_underground_hidden(t) || zombie_bungi_hidden(t)" in fire
assert "battle_zombie_fire_bullet(world, z, d, r, z->row, tx, ally);" in fire
assert 'audio_sfx_play("Fume");' in fire
assert "if (!zombie_fire_prepare(ctx, z, d, ally, dt)) return;" in fire
assert "z->fire_cd -= dt;" in fire
assert "if (!any) { z->fire_cd = 0.0f; return 0; }" in fire
assert "if (z->fire_burst_t > 0.0f) return;" in fire
assert "zombie_fire_emit(ctx, z, d, ally);" in fire
assert "z->fire_burst--;" in fire and "z->fire_burst_t = ZOMBIE_FIRE_BURST_GAP;" in fire
assert "if (d->ammo > 0) return;" in fire
assert "plant_apply_damage(w, q, d->damage, PLANT_HURT_BULLET" in fire
assert "src/battle/battle_zombie_vehicle_fire.c" in cm
assert "check_zombie_fire_module.py" in wf
# Vehicle owns its special action; generic ranged fire remains after it.
assert z.index("if(zombie_try_vehicle_fire(ctx,z,dt))return 0;") < z.index("zombie_try_fire(ctx, z, dt);") < z.index("zombie_try_produce(ctx, z, dt);")
print("T28 ordinary zombie FireComponent source contracts: PASS (not a Vita build)")
