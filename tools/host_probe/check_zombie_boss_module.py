#!/usr/bin/env python3
"""Source contracts for T23 Boss TU extraction (no Vita runtime assumed)."""
from pathlib import Path
root=Path(__file__).resolve().parents[2]
z=(root/"native/src/battle/battle_zombies.c").read_text(encoding="utf-8")
b=(root/"native/src/battle/battle_zombie_boss.c").read_text(encoding="utf-8")
h=(root/"native/src/battle/battle_zombie_boss.h").read_text(encoding="utf-8")
cm=(root/"native/CMakeLists.txt").read_text(encoding="utf-8")
assert "src/battle/battle_zombie_boss.c" in cm
assert "static int zombie_try_boss(BattleZombiesContext *ctx" in z
assert "return battle_zombie_boss_try(&boss, z, dt);" in z
assert "battle_zombie_boss_is_boss(z)" in z
assert "static int zombie_try_classic_boss(" not in z
assert "static int zombie_try_classic_boss(" in b
assert "int battle_zombie_boss_try(" in b
assert b.count("case BOSS_CLASSIC_") >= 13
assert "case 7:" in b and "case 0:" in b
assert "ctx->smash_impact(" in b
assert "ctx->projectile_index(" in b
assert "ctx->plant_target(" in b
assert "int (*projectile_index)(" in h
assert "int (*plant_target)(" in h
assert "void (*smash_impact)(" in h
print("Boss module source contracts: PASS (not gameplay validation)")
