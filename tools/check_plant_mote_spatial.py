#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Mote spatial-index source contracts + independent algorithm oracle.

Does not execute the C source or measure PSV frame time. Differential model
detects tie/priority/bin-pruning drift; VitaSDK build and host C integration
remain necessary for code-level certification.
"""
import math
import random
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
def rd(name):
    return (ROOT / name).read_text(encoding="utf-8")

target = rd("native/src/battle/battle_plant_mote_target.c")
header = rd("native/src/battle/battle_plant_mote_target.h")
behavior = rd("native/src/battle/battle_plant_mote_behavior.c")
assert "#define MOTE_TARGET_BINS 40" in header
assert "#define MOTE_TARGET_TIERS 4" in header
assert "battle_plant_mote_choose_target(Game *world" in target
assert "static int mote_target_eligible(" in target
assert "hypno_spore_tier(q, top_hp)" in target
assert "if (q->max_hp > top_hp) top_hp = q->max_hp;" in target
assert "if (best_slot >= 0 && x_min_d2 > best_d2) continue;" in target
assert "d2 == best_d2 && k < best_slot" in target
assert "mote_bin_min_dx2" in target
assert "battle_plant_mote_target_index_invalidate(&target_index)" in behavior
assert "w->zombie_alive_count >= 80" in behavior
assert "battle_plant_mote_count(w, r, c) >= 2" in behavior
assert "battle_plant_mote_choose_target(w, b, is_hypno)" in behavior
assert behavior.index("battle_plant_mote_target_index_invalidate(&target_index)") > behavior.index("zombie_hypnotize(zt)")
assert behavior.index("battle_plant_mote_target_index_invalidate(&target_index)") > behavior.index("effects->damage_zombie(zt, CAT_MOTE_DMG)")
assert "static MoteTargetIndex " not in target  # no global/static per-frame cache

BINS, OFFSET, WIDTH = 40, 5, 80.0
def eligible(z, hypno):
    return z["used"] and not (z["hypno"] or z["dying"] or z["hidden"]) and (
        not hypno or not (z["immune"] or z["boss"]))
def rank(z, highest):
    if z["air"] and z["x"] < WIDTH * 5: return 0
    if highest > 0.0 and z["hp"] >= highest - .01: return 1
    if z["air"]: return 2
    return 3
def distance(z, m):
    return (z["x"] - m[0]) ** 2 + (z["row"] * 75.0 + 20.0 - m[1]) ** 2
def legacy(zombies, mote, hypno):
    top = max((z["hp"] for z in zombies if eligible(z, True)), default=-1.0) if hypno else -1.0
    best, best_d, best_tier = None, 1e9, 99
    for k, z in enumerate(zombies):
        if not eligible(z, hypno): continue
        d = distance(z, mote)
        if not hypno:
            if d < best_d: best, best_d = k, d
            continue
        tier = rank(z, top)
        if tier > best_tier or (tier == best_tier and d >= best_d): continue
        best, best_d, best_tier = k, d, tier
    return best
def indexed(zombies, mote, hypno):
    highest = max((z["hp"] for z in zombies if eligible(z, True)), default=-1.0) if hypno else -1.0
    buckets = [[[] for _ in range(BINS)] for _ in range(4)]
    for k, z in enumerate(zombies):
        if not eligible(z, hypno): continue
        bucket = max(0, min(BINS - 1, int(math.floor(z["x"] / WIDTH) + OFFSET)))
        buckets[rank(z, highest) if hypno else 0][bucket].append(k)
    scanned = 0
    for t in range(4 if hypno else 1):
        best, best_d = None, 1e9
        for bi in range(BINS):
            delta = 0.0
            if bi > 0 and mote[0] < (bi - OFFSET) * WIDTH:
                delta = (bi - OFFSET) * WIDTH - mote[0]
            if bi < BINS-1 and mote[0] > (bi+1-OFFSET)*WIDTH:
                delta = mote[0] - (bi+1-OFFSET)*WIDTH
            # Source adds a 1px conservative margin to pruning.
            delta = max(0.0, delta-1.0)
            if delta * delta > best_d and (not hypno or best is not None):
                continue
            for k in buckets[t][bi]:
                scanned += 1
                d = distance(zombies[k], mote)
                if hypno:
                    if best is None or d < best_d or (d == best_d and k < best):
                        best, best_d = k, d
                elif d < best_d or (best is not None and d == best_d and k < best):
                    best, best_d = k, d
        if best is not None: return best, scanned
    return None, scanned

rng = random.Random(20261121)
scans = 0
cases = 0
for scene in range(160):
    zombies = []
    for k in range(320):
        zombies.append({
            "used": rng.random() < .9,
            "hypno": rng.random() < .04,
            "dying": rng.random() < .03,
            "hidden": rng.random() < .03,
            "immune": rng.random() < .1,
            "boss": rng.random() < .05,
            "air": rng.random() < .18,
            "row": rng.randrange(15),
            "x": rng.uniform(-7 * WIDTH, 39 * WIDTH),
            "hp": rng.randrange(1, 50) * 100.0,
        })
    for j in range(10):
        mote = (rng.uniform(-8 * WIDTH, 40 * WIDTH), rng.uniform(0, 16 * 75.0))
        for hypno in (False, True):
            expected = legacy(zombies, mote, hypno)
            actual, visits = indexed(zombies, mote, hypno)
            assert actual == expected, (scene, j, hypno, expected, actual)
            cases += 1
            scans += visits

# Two equidistant zombies in different bins; older/earlier slot must win.
ties = [dict(used=False, hypno=False, dying=False, hidden=False,
             immune=False, boss=False, air=False, row=2, hp=300.0, x=0.0)
        for _ in range(320)]
ties[23] = dict(ties[23], used=True, x=320.0)
ties[6] = dict(ties[6], used=True, x=480.0)
for hypno in (False, True):
    assert legacy(ties, (400.0, 170.0), hypno) == 6
    assert indexed(ties, (400.0, 170.0), hypno)[0] == 6

# Mutate after a simulated hit; rebuilt index must agree with fresh oracle.
ties[6]["hypno"] = True
assert indexed(ties, (400.0, 170.0), True)[0] == legacy(ties, (400.0, 170.0), True) == 23

print("PASS spatial source contracts + %d seeded differential comparisons" % cases)
print("Simulated indexed candidate evaluations: %d (not a Vita benchmark)" % scans)
