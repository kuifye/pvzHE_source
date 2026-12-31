#!/usr/bin/env python3
"""T33: dancer helper owns Walk / Point / Dance branch; main owns callbacks."""
from pathlib import Path
r=Path(__file__).resolve().parents[2]
read=lambda p:(r/p).read_text(encoding="utf-8")
d=read("native/src/battle/battle_zombie_dancer.c")
h=read("native/src/battle/battle_zombie_dancer.h")
z=read("native/src/battle/battle_zombies.c")
cm=read("native/CMakeLists.txt")
assert "src/battle/battle_zombie_dancer.c" in cm
assert "BattleZombieDancerContext" in h
assert "int battle_zombie_dancer_tick(" in d
assert 'if (z->dance_state == 3 && !strcmp(zdef(z)->name, "ZombieDisco"))' in d
assert "static int dancer_moonwalk(" in d
assert "static int dancer_walk(" in d
assert "static int dancer_point(" in d
assert "static int dancer_dance(" in d
assert "if (z->dance_state == 0) return dancer_walk(" in d
assert "if (z->dance_state == 1) return dancer_point(" in d
assert "dd->spawn_sec" in d and "dd->point_sec" in d
assert "dd->dance_sec" in d and "dd->walk_sec" in d
assert "ctx->find_plant(ctx->opaque" in d
assert "ctx->has_vacancy(ctx->opaque, z)" in d
assert "ctx->spawn_backups(ctx->opaque, z, dd)" in d
assert "battle_zombie_dancer_tick(&dancer, z, dt)" in z
assert "spawn_backup_slots(" in z
assert "dancer_slot_available(" in z
assert "static const TowerDefenseDancerDef *dancer_def(" not in z
assert "static int zombie_try_dancer(" in z
print("T33 dancer extraction contracts: PASS")
