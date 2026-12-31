#!/usr/bin/env python3
"""T26: zombie special phase ownership and dispatch parity source contracts."""
from pathlib import Path
root=Path(__file__).resolve().parents[2]
read=lambda p:(root/p).read_text(encoding="utf-8")
z=read("native/src/battle/battle_zombies.c")
s=read("native/src/battle/battle_zombie_special.c")
h=read("native/src/battle/battle_zombie_special.h")
cm=read("native/CMakeLists.txt")
assert "src/battle/battle_zombie_special.c" in cm
assert "static int zombie_special_tick(BattleZombiesContext *ctx" in z
assert "return battle_zombie_special_tick(&special, z, spd, dt);" in z
assert "const char *nm = zdef(z)->name;" in s
assert "int battle_zombie_special_tick(" in s
assert "zability_row_has_normal_plant(" in s and "zability_row_has_normal_plant(" not in z
assert "ctx->find_plant(ctx->find_context" in s
assert "return zombie_find_plant((BattleZombiesContext *)opaque" in z
assert all(key in s for key in (
    "ZombieMagicYeti","ZombieSwanRider","ZombieMagnetron",
    "ZombieImpScaredy","ZombieChess","ZombieShark","ZombieWitch"))
assert "plant_destroy(ctx->world, victim, PLANT_DIE_EATEN" in s
assert "o->hp += 500.0f;" in s
assert "BattleZombieSpecialContext" in h
print("T26 autonomous zombie special tick: PASS (source only)")
