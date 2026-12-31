#!/usr/bin/env python3
"""T29: melee acquisition, foe row index and smash delivery owners."""
from pathlib import Path
r=Path(__file__).resolve().parents[2]
read=lambda p:(r/p).read_text(encoding="utf-8")
z=read("native/src/battle/battle_zombies.c")
t=read("native/src/battle/battle_zombie_melee_target.c")
h=read("native/src/battle/battle_zombie_melee_target.h")
cm=read("native/CMakeLists.txt")
assert "src/battle/battle_zombie_melee_target.c" in cm
assert "battle_zombie_melee_find_plant(ctx->world, z, col, out_col)" in z
assert "battle_zombie_melee_find_foe(ctx->world, z, dir)" in z
assert "battle_zombie_row_index_begin(world)" in z
assert "battle_zombie_row_index_moved(prior_row, z->row)" in z
assert "battle_zombie_row_index_end()" in z
assert "g_foe_rows" not in z and "g_foe_rows" not in t
assert "battle_zombie_row_index_first(world, z->row)" in t
assert "battle_zombie_melee_find_foe(Game *world" in t
assert "battle_zombie_melee_plant_target_for(" in t
assert "battle_zombie_melee_find_plant(Game *world" in t
assert "td_zombie_is_vehicle(" not in t
assert "grid_extended_into(world, z->row, col)" in t
assert "pb_is_elf(q->type)" in t
assert "if (q->ladder) continue" in t
assert "Plant *cover = &world->plants[z->row][col][TD_SLOT_SURROUND]" in t
assert "battle_zombie_melee_smash_damage(z) > 0.0f" in t
assert "int battle_zombie_melee_plant_target_for(" in h
a=read("native/src/battle/battle_zombie_melee_attack.c")
ah=read("native/src/battle/battle_zombie_melee_attack.h")
assert "src/battle/battle_zombie_melee_attack.c" in cm
assert "float battle_zombie_melee_smash_damage(" in a
assert "int battle_zombie_melee_bite_plant(" in a
assert "void battle_zombie_melee_bite_foe(" in a
assert "void battle_zombie_melee_smash_impact(" in a
assert "ctx->contact_reaction(ctx->reaction_ctx, z, target)" in a
assert "ctx->holo_grossout(ctx->reaction_ctx, z, target)" in a
assert "ctx->hypno_reaction(ctx->reaction_ctx, z, target)" in a
assert "ctx->plant_immune(q)" in a
assert "plant_apply_damage(w, q, pdmg, PLANT_HURT_SMASH" in a
assert "battle_squash_submit(w, hk->type, hk->row, &hk->snap)" in a
assert "ctx->effects->plants->damage_zombie(t, hurt)" in a
assert "zombie_sprite_native_events(" in a and 'anim_step_events(&step, "smash"' in a
assert "battle_zombie_melee_bite_plant(&melee, z, target, tcol, foe, dt)" in z
assert "battle_zombie_melee_bite_foe(&melee, z, foe, dt)" in z
assert ".smash_impact = battle_zombie_melee_smash_impact" in z
assert "BattleZombieMeleeContext" in ah
print("T29 melee targeting source contracts: PASS (source-only)")
