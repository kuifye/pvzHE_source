#!/usr/bin/env python3
"""Compile the actual plant target eligibility predicate with small host stubs.

This is a targeted behavior test, NOT full battle or device validation.
Both ray and full-screen acquisition must call this same predicate.
"""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "native/src/battle/battle_plants.c"

def function(source, signature):
    at = source.find(signature)
    if at < 0:
        raise AssertionError("missing production function: " + signature)
    opening = source.find("{", at)
    depth = 0
    for i in range(opening, len(source)):
        if source[i] == "{":
            depth += 1
        elif source[i] == "}":
            depth -= 1
            if depth == 0:
                return source[at:i + 1]
    raise AssertionError("unbalanced function: " + signature)

def main():
    src = SOURCE.read_text(encoding="utf-8")
    predicate = function(src, "static int plant_target_eligible(")
    ray = function(src, "static int check_ray_hit(")
    anywhere = function(src, "static int zombie_anywhere(")
    needle = "plant_target_eligible(z, air_ok, air_only)"
    assert ray.count(needle) == 1, "ray must share target eligibility"
    assert anywhere.count(needle) == 1, "full-screen must share eligibility"
    assert anywhere.count("GROUND_RIGHT_S") >= 1, "full-screen range unchanged"
    assert "portal_route_build" in ray, "portal ray routing unchanged"
    assert "zombie_ray_rect" in ray, "ray geometry still applies"
    # Magnetic underground extraction and ash-area attacks retain their own policy.
    assert "comp_magnet_update(" in src
    tests = r"""
#include <assert.h>
#include <stdio.h>
#define TD_ZBF_POLE 1
typedef struct {
    int used,hypno,dying,air,underground,bungee,blown;
    int zbh,pole_state,boss_classic,boss_action; float boss_t;
} Zombie;
static int zombie_underground_hidden(const Zombie *z) { return z->underground; }
static int zombie_bungi_hidden(const Zombie *z) { return z->bungee; }
static int zombie_blown_hidden(const Zombie *z) { return z->blown; }
static int boss_classic_vulnerable(int state, float time) { (void)time; return state == 1; }
"""
    cases = r"""
int main(void) {
    Zombie z={0};
    z.used=1;
    assert(plant_target_eligible(&z,0,0));
    assert(!plant_target_eligible(NULL,0,0));
    z.dying=1;assert(!plant_target_eligible(&z,1,0));z.dying=0;
    z.hypno=1;assert(!plant_target_eligible(&z,1,0));z.hypno=0;
    z.air=1;
    assert(!plant_target_eligible(&z,0,0));
    assert(plant_target_eligible(&z,1,0));
    assert(plant_target_eligible(&z,1,1));
    z.air=0;assert(!plant_target_eligible(&z,1,1));
    z.underground=1;assert(!plant_target_eligible(&z,1,0));z.underground=0;
    z.bungee=1;assert(!plant_target_eligible(&z,1,0));z.bungee=0;
    z.blown=1;assert(!plant_target_eligible(&z,1,0));z.blown=0;
    z.zbh=TD_ZBF_POLE;z.pole_state=2;
    assert(!plant_target_eligible(&z,1,0));
    z.pole_state=1;assert(plant_target_eligible(&z,1,0));
    z.boss_classic=1;z.boss_action=0;
    assert(!plant_target_eligible(&z,1,0));
    z.boss_action=1;assert(plant_target_eligible(&z,1,0));
    z.used=0;assert(!plant_target_eligible(&z,1,0));
    puts("Plant shared target-eligibility PASS");
    return 0;
}
"""
    with tempfile.TemporaryDirectory(prefix="pvzh_target_") as td:
        root = Path(td)
        c = root / "target.c"
        exe = root / "target"
        c.write_text(tests + "\n" + predicate + "\n" + cases,encoding="utf-8")
        subprocess.run([os.environ.get("CC","cc"),"-std=c11","-O2",
                        "-Wall","-Wextra","-Werror","-pedantic",
                        str(c),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__ == "__main__":
    main()
