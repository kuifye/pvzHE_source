#!/usr/bin/env python3
"""T32: source-only contracts for shared candidate-index users."""
from pathlib import Path
root=Path(__file__).resolve().parents[2]
read=lambda p:(root/p).read_text(encoding="utf-8")
idx=read("native/src/battle/battle_zombie_row_index.c")
head=read("native/src/battle/battle_zombie_row_index.h")
melee=read("native/src/battle/battle_zombie_melee_target.c")
fire=read("native/src/battle/battle_zombie_fire.c")
special=read("native/src/battle/battle_zombie_special.c")
main=read("native/src/battle/battle_zombies.c")
cmake=read("native/CMakeLists.txt")
assert "src/battle/battle_zombie_row_index.c" in cmake
assert "void battle_zombie_row_index_begin(" in head
assert "int battle_zombie_row_index_first(" in head
assert "int battle_zombie_row_index_next(" in head
assert "g_foe_rows.sequence != world->zombie_sequence" in idx
assert "z->row >= GRID_MAX_ROWS" in idx
assert "g_foe_rows.first[row]" in idx and "g_foe_rows.next[index]" in idx
assert "return 0;   /* outside the active pool" in idx
assert "battle_zombie_row_index_begin(world);" in main
assert "battle_zombie_row_index_moved(prior_row, z->row);" in main
assert "battle_zombie_row_index_end();" in main
assert "battle_zombie_row_index_first(world, z->row)" in melee
assert "battle_zombie_row_index_next(world, z->row, k)" in melee
assert "battle_zombie_row_index_first(world, row)" in fire
assert "battle_zombie_row_index_next(world, row, k)" in fire
assert "battle_zombie_row_index_first(ctx->world, z->row)" in special
assert "battle_zombie_row_index_next(ctx->world, z->row, i)" in special
# These scans do not cache camps or drop hidden/dying eligibility checks.
assert "zombie_are_hostile(z, t)" in melee
assert "t->hypno || t->dying || t->air" in fire
assert "o->hypno != z->hypno" in special
print("T32 shared row index source contracts: PASS")
