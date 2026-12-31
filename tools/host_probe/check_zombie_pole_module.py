#!/usr/bin/env python3
"""T34: pole Run/Jump behavior and exact early-return order are standalone."""
from pathlib import Path
r=Path(__file__).resolve().parents[2]
read=lambda p:(r/p).read_text(encoding="utf-8")
z=read("native/src/battle/battle_zombies.c")
p=read("native/src/battle/battle_zombie_pole.c")
h=read("native/src/battle/battle_zombie_pole.h")
cm=read("native/CMakeLists.txt")
assert "src/battle/battle_zombie_pole.c" in cm
assert "BattleZombiePoleContext" in h
assert "static int pole_jump_tick(" in p
assert "static int pole_run_tick(" in p
assert "int battle_zombie_pole_tick(" in p
assert "if (z->pole_state == 2)" in p
assert "return pole_jump_tick(ctx, z, dt, col);" in p
assert "return pole_run_tick(ctx, z, dt, col, target);" in p
assert 'zombie_sprite_native_event_time(z->type,ZS_JUMP,0,"check"' in p
assert "z->pole_jt >= tev" in p
assert "pb_is_tall(blk->type)" in p
assert "audio_sfx_play(\"Bonk\")" in p
assert "z->x -= S(POLE_JUMP_ADVANCE);" in p
assert "ctx->lookahead(ctx->opaque, z, col" in p
assert "pole_lookahead((BattleZombiesContext *)opaque, z, col, out_col)" in z
assert "battle_zombie_pole_tick(&pole, z, dt, col, target)" in z
assert "if (zombie_try_pole(ctx, z, dt, col, &target))" in z
print("T34 pole extraction contracts: PASS")
