#!/usr/bin/env python3
"""T25: ordered spawn initialization stages and RNG callsite invariants."""
from pathlib import Path
root=Path(__file__).resolve().parents[2]
z=(root/"native/src/battle/battle_zombies.c").read_text(encoding="utf-8")
names=("zombie_spawn_base","zombie_spawn_components",
       "zombie_spawn_bungee","zombie_spawn_final")
def function(name):
    marker="static void "+name+"("
    start=z.index(marker)
    end=z.index("\n}\n", start)+3
    return z[start:end]
parts=[function(name) for name in names]
spawn_start=z.index("static int zombie_spawn(Game *world,")
spawn=z[spawn_start:z.index("\n}\n",spawn_start)+3]
calls=("zombie_spawn_base(z, d, type, row, x, random_float);",
       "zombie_spawn_components(z, d, random_float);",
       "zombie_spawn_bungee(world, z, d, random_float);",
       "zombie_spawn_final(world, z, type, random_float);")
assert all(c in spawn for c in calls)
assert all(spawn.index(calls[i]) < spawn.index(calls[i+1]) for i in range(3))
assert spawn.index("battle_zombie_begin_lifetime(") < spawn.index("battle_projectiles_forget_zombie(") < spawn.index(calls[0])
assert parts[0].index("zombie_pick_walk_var(") < parts[0].index("z->anim = random_float(")
assert parts[1].index("z->fire_id =") < parts[1].index("z->ability_t =") < parts[1].index("z->produce_id =")
assert "zombie_produce_interval(" in parts[1]
assert parts[2].index("if (z->zbh & TD_ZBF_BUNGEE)") < parts[2].index("audio_sfx_play_names(")
assert parts[3].index("z->self_t = random_float(") < parts[3].index("z->gene_t =")
assert "z->gene_t = z->self_t > 0.0f ? z->self_t" in parts[3]
assert "z->zvar = (world->frames + type) & 1;" in parts[3]
print("T25 spawn stage and RNG ordering contracts: PASS (source only)")
