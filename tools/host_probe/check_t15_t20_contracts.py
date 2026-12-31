#!/usr/bin/env python3
"""T15–T20 source-boundary guard. Cheap static contract; does NOT run Vita game."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
def source(path: str) -> str:
    return (ROOT / path).read_text(encoding="utf-8")

battle = source("native/src/battle/battle.c")
projectiles = source("native/src/battle/battle_projectiles.c")
policy = source("native/src/battle/battle_projectile_policy.c")
zombies = source("native/src/battle/battle_zombies.c")
png = source("native/src/animation/png_sprite_cache.c")
workset = source("native/src/animation/png_workset.inc")
cold = source("native/src/battle/battle_highland_cold.c")
rules = source("native/src/battle/highland_cold_rules.h")
render = source("native/src/battle/battle_render.c")

hit = battle.split("static void bullet_hit(Bullet *b, Zombie *z) {", 1)[1]
assert hit.index("battle_projectile_absorbed_by_portal(z, b)") < hit.index("battle_richwood_on_hit(&g, b, z)")
assert "if (absorbed) return;" in projectiles
assert "battle_projectile_absorbed_by_portal(hit, b)" in projectiles
assert "!strcmp(zdef(z)->name, \"ZombiePortal\")" in policy
assert "(!b->pierce && !b->nutpult && b->pierce_left <= 0)" in projectiles

melee = source("native/src/battle/battle_zombie_melee_target.c")
row_index = source("native/src/battle/battle_zombie_row_index.c")
foe = melee.split("Zombie *battle_zombie_melee_find_foe(", 1)[1].split("\n}\n", 1)[0]
assert "battle_zombie_row_index_first(world, z->row)" in foe
assert "g_foe_rows.next[i]" in row_index and "i > index" in row_index
assert "g_foe_rows.sequence != world->zombie_sequence" in row_index
assert "g_foe_rows.dirty = 1;" in row_index and "g_foe_rows.active = 0;" in row_index

assert "ws_predict_request_us(next.key)" in png
assert "if(pages>0)" in png and "predicted_prepare_stops" in png
assert "p->last_us=us" in workset

assert "highland_heat_coverage(w, covered)" in cold
assert "highland_cold_immune_type(p->type)" in cold
assert "TD_PLANTS[i - 1].saveName" in rules
assert 'strstr(n,"火")' not in cold

assert render.index("draw_battle_portal_visuals(world);") < render.index("draw_battle_wave_tip(world);")
assert render.index("draw_battle_wave_tip(world);") < render.index("draw_battle_slot_overlay(world);")
assert "if (draw_special_impact(v, i)) continue;" in render
assert "draw_generic_impact(v);" in render
print("T15–T20 static contracts: PASS (source only; no compilation or gameplay executed)")
