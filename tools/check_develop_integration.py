#!/usr/bin/env python3
"""Offline integration contract for the unified PS Vita main Alpha baseline (legacy script filename retained).

Static source-structure and path checks only. NOT a C11/VitaSDK build.
No GitHub Actions, network, tests, or device access required.
"""
from pathlib import Path
import re

ROOT=Path(__file__).resolve().parents[1]
def read(path):
    return (ROOT/path).read_text(encoding="utf-8")

cmake=read("native/CMakeLists.txt")
sources=re.findall(r"^\s+(src/[A-Za-z0-9_/]+\.c)\s*$",cmake,re.M)
assert len(sources)==len(set(sources)), "Duplicate Vita source"
missing=[p for p in sources if not (ROOT/"native"/p).is_file()]
assert not missing, "Missing Vita C files: "+repr(missing)

app=read("native/src/app.c")
scene=read("native/src/app_scene_flow.inc")
battle=read("native/src/app_battle_flow.inc")
ckpt=read("native/src/battle/battle_checkpoint.c")
internal=read("native/src/battle/battle_internal.h")
zombies=read("native/src/battle/battle_zombies.c")
aquatic=read("native/src/battle/battle_zombie_aquatic.c")
sprite=read("native/src/animation/zombie_sprite.c")
sprh=read("native/src/animation/zombie_sprite.h")
cache=read("native/src/animation/png_sprite_cache.c")
plants=read("native/src/battle/battle_plants.c")
wf=read(".github/workflows/psv-render-guard.yml")

checks={
    "one owner for app scene": '#include "app_scene_flow.inc"' in app and
        "void app_goto(int scene) {" in scene and
        "void app_goto(int scene) {" not in app,
    "one owner for battle handoff": '#include "app_battle_flow.inc"' in app and
        "static void app_update_battle(float dt)" in battle and
        "static void app_update_battle(float dt)" not in app,
    "no reconsume of one-shot round event": "Round-end is ONE-SHOT" in battle and
        "if (ev == BATTLE_RUNNING)" in battle and
        "battle_checkpoint_save(0)" in battle,
    "clear retries on profile/forced exit": "app_checkpoint_reset_pending();" in app and
        "app_checkpoint_reset_pending();" in scene,
    "checkpoint version header / verified recovery": re.search(r"#define\s+CKPT_VERSION\s+\d+u", ckpt) is not None and
        "ck_read_verified(" in ckpt and "ck_tombstone_create(" in ckpt,
    "raw Game generation identity": all(x in internal for x in
        ("mote_identity", "mote_owner_identity", "mote_claim_identity",
         "sunwake_mote_generation", "mote_sequence")),
    "plant Mote components": all(x in cmake for x in
        ("battle_plant_mote_pool.c","battle_plant_mote_behavior.c",
         "battle_plant_magnet.c")) and "battle_plant_mote" in plants,
    "dolphin state-machine wiring": "battle_zombie_aquatic.c" in cmake and
        "battle_zombie_aquatic_dolphin_contact(" in zombies and
        "battle_zombie_aquatic_snorkel_contact(" in zombies,
    "Dolphin jump / rise explicit": "aquatic_dolphisn_up_to_eat" in aquatic and
        "z->x += direction * S(DOLPHIN_CLEAR) * scale" in aquatic,
    "PNG warm + atomic sprite": "zombie_sprite_prefetch_spawn(" in sprite and
        "zombie_sprite_prefetch_spawn(" in sprh and
        "g_zs_pose_complete" in sprite and
        "zs_pose_layer_drawable" in sprite,
    "cache request hooks": "png_sprite_cache_prefetch_page" in cache and
        "png_sprite_cache_prepare" in cache,
    "union host regression paths": "check_zombie_pole_host.py" in wf and
        "check_t21_t22_contracts.py" in wf,
}
for name,ok in checks.items():
    print(("PASS " if ok else "FAIL ")+name)
if not all(checks.values()): raise SystemExit(1)
print(f"PASS {len(checks)} source integration contracts; {len(sources)} C sources registered")
