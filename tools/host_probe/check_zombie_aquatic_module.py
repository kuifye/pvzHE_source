#!/usr/bin/env python3
"""T38 contracts for aquatic refactor / pole event staging (offline only).

Use alongside check_zombie_aquatic_host.py and check_zombie_pole_host.py.
Never launch a workflow just to run this check; GitHub Actions quota is
not required for a host-side source audit.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
def read(p):
    return (ROOT / p).read_text(encoding="utf-8")

main = read("native/src/battle/battle_zombies.c")
aquatic = read("native/src/battle/battle_zombie_aquatic.c")
header = read("native/src/battle/battle_zombie_aquatic.h")
common = read("native/src/battle/battle_common.h")
damage = read("native/src/battle/battle_damage.c")
pole = read("native/src/battle/battle_zombie_pole.c")
cmake = read("native/CMakeLists.txt")
zdefs = read("native/src/orig/td_zombie.h")
zclips = read("native/src/animation/zombie_sprites_data.h")
contact = read("tools/host_probe/check_zombie_contact_phases.py")

assert "src/battle/battle_zombie_aquatic.c" in cmake
assert "battle_zombie_aquatic_name_has_dolphin(" in main
assert "z->dolphin = battle_zombie_aquatic_name_has_dolphin(d->name);" in main
assert "battle_zombie_aquatic_update(ctx->world, ctx->level, z, dt);" in main
assert "battle_zombie_aquatic_snorkel_contact(z, target, dt)" in main
assert "battle_zombie_aquatic_dolphin_contact(ctx->world, z, dt, zscale, target)" in main
for old in ("zombie_try_dolphin(", "zombie_pool_update(",
            "zombie_snorkel_contact("):
    assert old not in main, old
for name in ("battle_zombie_aquatic_update", "battle_zombie_aquatic_snorkel_contact",
             "battle_zombie_aquatic_dolphin_contact"):
    assert name in aquatic and name in header

assert "z->x += direction * S(DOLPHIN_CLEAR) * scale;" in aquatic
assert "64.0f : -64.0f" in aquatic
assert "direction * S(16.0f) * elapsed * scale" in aquatic
assert "z->dolphin_in_t > 0.0f" in aquatic
assert "if (!z->dolphin)" in aquatic
assert "return aquatic_dolphisn_up_to_eat(z, target, dt);" in aquatic
assert "z->dolphin_eat_t = -1.0f;" in aquatic
assert "z->dolphin_eat_t = 0.0f;" in aquatic
assert "/* Completing the rise cannot bite on the same tick. */" in aquatic
assert 'audio_sfx_play("Bonk")' in aquatic
assert 'zombie_is_dolphi_sn(z)' in aquatic

# Both the projectile broad-phase and direct/ash damage must recognize
# post-mount DolphiSN, while mounted DolphinRun stays targetable.
assert "zombie_dolphisn_submerged" in common
assert "zombie_dolphin_vault_hidden" in common
assert "zombie_aquatic_untargetable(z)" in common
assert "zombie_aquatic_untargetable(z)" in damage
assert "zombie_underground_hidden(z)" in damage

# Pole variants cannot enter the vault if their ZSPR has no Jump clip;
# tall-plant collision is checked once on the timed 'check' event.
assert "jump_frames <= 0" in pole
assert "z->pole_done = 1;" in pole
assert "previous_jt < tev && z->pole_jt >= tev" in pole
assert "z->x -= S(POLE_JUMP_ADVANCE);" in pole
assert 'ZombieRaker/ZombieRaker_Run.png' in zclips
assert 'ZombieRaker/ZombieRaker_Jump.png' not in zclips
assert '"ZombieDolphiSN"' in zdefs
assert "battle_zombie_aquatic_dolphin_contact" in contact

print("T38 aquatic and pole module source contracts: PASS (not Vita build)")
