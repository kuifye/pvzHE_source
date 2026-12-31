#!/usr/bin/env python3
"""T30: contact phase order, ownership and return contracts (source-only)."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def read(p): return (ROOT/p).read_text(encoding="utf-8")
s=read("native/src/battle/battle_zombies.c")
c=read("native/src/battle/battle_zombie_contact_special.c")
h=read("native/src/battle/battle_zombie_contact_special.h")
cm=read("native/CMakeLists.txt")
wf=read(".github/workflows/psv-render-guard.yml")
def fn(source,signature):
    start=source.index(signature)
    op=source.index("{",start)
    depth=0
    for idx in range(op,len(source)):
        if source[idx]=="{": depth+=1
        elif source[idx]=="}":
            depth-=1
            if depth==0: return source[start:idx+1]
    raise AssertionError(signature)
p=fn(s,"static ZombieContactOutcome zombie_contact_prepare(")
a=fn(s,"static ZombieContactOutcome zombie_contact_acquire(")
o=fn(s,"static ZombieContactOutcome zombie_contact_obstacle_actions(")
t=fn(s,"static ZombieContactOutcome zombie_contact_attack_choice(")
v=fn(s,"static ZombieContactOutcome zombie_contact_vehicle_move(")
assert "src/battle/battle_zombie_contact_special.c" in cm
assert "check_zombie_contact_phases.py" in wf
assert "BattleZombieContactSpecialContext" in h
assert "battle_zombie_contact_filter_holo(" in c
assert "battle_zombie_contact_sucked(" in c
assert "battle_zombie_contact_obstacles(" in c
assert "battle_zombie_contact_dancer(" in c
# Main no longer owns the separate gardener/ladder/dancer/sucked bodies.
assert 'strcmp(zdef(z)->name, "ZombieGardener")' not in p
assert 'strcmp(zdef(z)->name, "ZombieLadder")' not in p
for k in (
    "zombie_contact_acquire(ctx, z, dt, &state)",
    "battle_zombie_contact_filter_holo(z, state.col, &state.target)",
    "battle_zombie_contact_sucked(&special, z, state.target, dt)",
    "battle_zombie_contact_obstacles(&special, z, &state.target)",
    "zombie_contact_obstacle_actions(ctx, z, dt, zscale, &state, &special)",
    "zombie_contact_attack_choice(ctx, z, dt, &state)",
    "zombie_contact_vehicle_move(ctx, z, dt, zscale, &state)",
):
    assert k in p, k
order=[p.index(k) for k in (
    "zombie_contact_acquire(", "battle_zombie_contact_filter_holo(",
    "battle_zombie_contact_sucked(", "battle_zombie_contact_obstacles(",
    "zombie_contact_obstacle_actions(", "zombie_contact_attack_choice(",
    "zombie_contact_vehicle_move(")]
assert order==sorted(order)
assert a.index("zombie_update_air_landing(")<a.index("zombie_try_contact_gift(")
assert a.index("zombie_find_plant(")<a.index("battle_zombie_aquatic_snorkel_contact(")
assert a.index("battle_zombie_aquatic_snorkel_contact(")<a.index("zombie_update_crush(")
assert o.index("zombie_try_pole(")<o.index("zombie_try_pogo(")<o.index("battle_zombie_aquatic_dolphin_contact(")
assert o.index("battle_zombie_aquatic_dolphin_contact(")<o.index("battle_zombie_contact_dancer(")
assert t.index("zombie_find_foe_zombie(")<t.index("zombie_try_squash(")
assert t.index("zombie_try_squash(")<t.index("zombie_try_chomper(")<t.index("zombie_try_tanglekelp(")
assert v.index("zombie_update_ice(")<v.index("zombie_walk(")<v.index("zombie_update_push(")<v.index("zombie_check_house(")
assert "zombie_update_crush(ctx, z, &target)" in a
assert "if (!z->used || z->dying) return ZCONTACT_CONSUMED;" in a
assert 'PLANT_DIE_REPLACE' in c and 'p->ladder=1' in c and 'sl<TD_SLOT_COUNT' in c and '!p->floating' in c
assert 'target->bite_pending' in c and 'battle_zombie_resolve(' in c
assert "owner->speed * ctx->walk_var(owner)" in c
assert "return zombie_check_house(ctx, z) ? ZCONTACT_HOUSE : ZCONTACT_CONSUMED;" in v
assert "return zombie_check_house(ctx, z) ? ZCONTACT_HOUSE : ZCONTACT_CONSUMED;" in o
assert "out->speed = state.speed;" in p
assert "out->plant_col = state.tcol;" in p
assert "state->tcol" in t and "out->plant_col = state.tcol;" in p
assert "tstate->" not in s and "state->state->" not in s
# Check executable call order, not text from comment examples.
assert a.index("zombie_try_contact_gift(ctx,z)") < a.index("zombie_balloon_no_attack(z)")
assert a.index("zombie_balloon_no_attack(z)") < a.index("zombie_find_plant(ctx, z, col, &tcol)")
assert a.index("zombie_find_plant(ctx, z, col, &tcol)") < a.index("battle_zombie_aquatic_snorkel_contact(z, target, dt)")
assert "outcome != ZCONTACT_CONTINUE" in fn(s,"static int zombie_contact_tick(")
print("T30 contact phase contracts: PASS (not a Vita build)")
