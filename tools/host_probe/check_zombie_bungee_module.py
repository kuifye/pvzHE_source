#!/usr/bin/env python3
"""T35: Bungee exclusive phases and steal/wake hooks."""
from pathlib import Path
r=Path(__file__).resolve().parents[2]
read=lambda p:(r/p).read_text(encoding="utf-8")
s=read("native/src/battle/battle_zombies.c")
b=read("native/src/battle/battle_zombie_bungee.c")
h=read("native/src/battle/battle_zombie_bungee.h")
cm=read("native/CMakeLists.txt")
assert "src/battle/battle_zombie_bungee.c" in cm
assert "int battle_zombie_bungee_tick(" in b
assert "BUNGI_SLOT_ORDER" in b and "bungi_steal_plants(" in b
assert "bungi_sleep_plants(" in b and "bungi_wake_plants(" in b
assert "bungi_umbrella_blocks(" in b
assert all(("case "+str(k)+":") in b for k in (0,1,2,3,4))
assert all(("static void bungi_"+name+"(") in b for name in
           ("drop", "wait", "hypno_wait", "grab", "rise"))
assert "if (z->hypno && z->bungi_state != 3 && z->bungi_plant == 0)" in b
assert "z->bungi_grabbed = 1;" in b
assert "return battle_zombie_bungee_tick(&bungi, z, dt, control_held);" in s
assert "if (control_held) return 1;" in b
assert "int control_held);" in h
assert "static void bungi_steal_plants(" not in s
assert "BUNGI_TOP_Z" in h and "BUNGI_RISE_SEC" in h
print("T35 Bungee extraction contracts: PASS")
