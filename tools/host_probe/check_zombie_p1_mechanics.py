#!/usr/bin/env python3
"""T31 P1 regression: transformation cache, Witch nonstack and ally Gloom.

Source-only checks complement (do not replace) host/Vita compilation.
"""
from pathlib import Path
root=Path(__file__).resolve().parents[2]
read=lambda p:(root/p).read_text(encoding="utf-8")
z=read("native/src/battle/battle_zombies.c")
sp=read("native/src/battle/battle_zombie_special.c")
fire=read("native/src/battle/battle_zombie_fire.c")
common=read("native/src/battle/battle_common.h")
assert 'battle_zombie_transform_type(ctx->world, t, "ZombieNormal")' in z
assert 'zombie_reset_hp_for_level(t, nd)' in z
assert 'z->fire_burst = 0;' in z and 'z->fire_burst_t = 0.0f;' in z
# T36 moved the single periodic-ability table and initial-delay query.
ability=read("native/src/battle/battle_zombie_ability.c")
ability_header=read("native/src/battle/battle_zombie_ability.h")
assert 'z->ability_t = battle_zombie_ability_first_delay(d->name);' in z
assert 'float battle_zombie_ability_first_delay(const char *name)' in ability
assert 'float battle_zombie_ability_first_delay(const char *name);' in ability_header
assert 'z->produce_id = zombie_produce_index(d->name) + 1;' in z
assert 'z->walk_var = 1.0f;' in z
assert 'z->hypno_buff &= ~ZOMBIE_EFFECT_WITCH_SPEED;' in z
assert '#define ZOMBIE_EFFECT_WITCH_SPEED (1 << 3)' in common
assert 'if (!(o->hypno_buff & ZOMBIE_EFFECT_WITCH_SPEED))' in sp
assert 'o->hypno_buff |= ZOMBIE_EFFECT_WITCH_SPEED;' in sp
assert 'if (d->gloom && !ally)' in fire
assert 'battle_zombie_fire_ally_row_target(ctx->world, r, z->x, NULL)' in fire
assert 'else zombie_fire_volley(ctx, z, d, ally);' in fire
print("T31 P1 mechanics source contracts: PASS")
