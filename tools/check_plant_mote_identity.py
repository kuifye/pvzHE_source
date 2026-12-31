#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Mote generation contracts. Static source tests only; not Vita execution."""
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
def rd(p):
    return (ROOT / p).read_text(encoding="utf-8")

types = rd("native/src/battle/battle_internal.h")
pool = rd("native/src/battle/battle_plant_mote_pool.c")
header = rd("native/src/battle/battle_plant_mote_pool.h")
behavior = rd("native/src/battle/battle_plant_mote_behavior.c")
plants = rd("native/src/battle/battle_plants.c")
life = rd("native/src/battle/battle_plant_life.c")
ckpt = rd("native/src/battle/battle_checkpoint.c")

def section(source, a, b):
    start = source.index(a)
    return source[start:source.index(b, start)]

claim = section(pool, "int battle_plant_mote_claimed(", "Bullet *battle_plant_mote_resolve_claim(")
resolve = section(pool, "Bullet *battle_plant_mote_resolve_claim(", "void battle_plant_mote_release_claim(")
release = section(pool, "void battle_plant_mote_release_claim(", "int battle_plant_mote_claim(")
sweep = section(pool, "void battle_plant_motes_sweep(", "/* v296：")
wake = section(plants, "static void sunpea_wake_tick(", "static int plant_update_visual_gate(")

checks = {
    "Plant, Bullet and Game identity fields": all(k in types for k in (
        "uint64_t mote_identity;", "uint64_t mote_owner_identity;",
        "uint64_t mote_claim_identity;", "uint64_t mote_sequence;",
        "uint64_t sunwake_mote_generation;")),
    "monotonic no-wrap identity": "w->mote_sequence == UINT64_MAX" in pool
        and "++w->mote_sequence" in pool,
    "Bullet stamped at creation": "b->mote_owner_identity = owner_id;" in pool
        and "b->mote_identity = bullet_id;" in pool,
    "slot checked before issuing bullet id": pool.index("if (slot < 0) return;") <
        pool.index("uint64_t bullet_id = mote_next_id(w);"),
    "old mote cannot belong to new same-slot Plant": (
        "o->mote_identity != b->mote_owner_identity" in sweep
        and "b->mote_owner_identity != p->mote_identity" in behavior),
    "constant-time direct claimant": "mote_claimant(w, b)" in claim
        and "for (" not in claim,
    "claim requires both generations": "p->mote_identity == b->mote_claim_identity" in claim
        and "p->sunwake_mote_generation == b->mote_identity" in claim,
    "claim checks slot bounds and address": "&w->plants[r][c][sl] != p" in resolve
        and "p->sunwake_mote > BULLET_COUNT" in resolve,
    "claim reset preserves living Bullet": "b->mote_claim_identity = 0;" in release
        and "b->used = 0" not in release,
    "winner claim stores both sides": "p->sunwake_mote_generation = b->mote_identity;" in pool
        and "b->mote_claim_identity = id;" in pool,
    "original producer can die while claim flies": sweep.index(
        "if (battle_plant_mote_claimed(w, i)) continue;") <
        sweep.index("o->mote_identity != b->mote_owner_identity"),
    "SunPea acquires via dedicated helper":
        "battle_plant_mote_begin_wake(w, p, r, c, best - 1)" in wake
        and "battle_plant_mote_claim(w, p, r, c, idx)" in pool,
    "SunPea verifies instance before position update":
        "Bullet *m = battle_plant_mote_resolve_claim(w, p);" in wake,
    "SunPea never consumes by naked index":
        "w->bullets[p->sunwake_mote - 1].used = 0" not in wake
        and "claimed->used = 0;" in wake,
    "SunPea aborts when claim is stale": "if (!claimed) {" in wake
        and "battle_plant_mote_release_claim(w, p);" in wake,
    "coffee/wake/reset release claims": "static void plant_wake_one(Game *w, Plant *p)" in plants
        and plants.count("battle_plant_mote_release_claim(w, p);") >= 2,
    "plant destroy release":"battle_plant_mote_release_claim(w, p);" in life,
    "magic restore clears generation and lock":all(k in plants for k in (
        "np->mote_identity = 0;", "np->sunwake_mote_generation = 0;",
        "np->sunwake_mote = 0;", "np->sunwake_t = 0.0f;")),
    "raw snapshot version refuses old Game layouts":
        re.search(r"^#define CKPT_VERSION\s+([5-9]|[1-9][0-9]+)u\b", ckpt, re.M) is not None
        and "h->version != CKPT_VERSION" in ckpt
        and "h->game_size != (uint32_t)sizeof(Game)" in ckpt,
    "public identity API exported":"battle_plant_mote_resolve_claim(" in header
        and "battle_plant_mote_claim(" in header,
}
for name, passed in checks.items():
    print(("PASS " if passed else "FAIL ") + name)
if not all(checks.values()):
    raise SystemExit(1)
print("PASS Mote generation contracts: %d" % len(checks))
