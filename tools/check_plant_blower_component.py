#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""迁出三叶草组件的轻量源码契约：无需编译，不代替 Vita 真机验证。"""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
def read(path):
    return (root / path).read_text(encoding="utf-8")

main = read("native/src/battle/battle_plants.c")
blower = read("native/src/battle/battle_plant_blower.c")
rng = read("native/src/battle/battle_plant_effect_rng.c")
cmake = read("native/CMakeLists.txt")

checks = {
    "blower only owns one entry": main.count("battle_plant_blower_try(") == 1
        and "static int comp_blower_try(" not in main
        and blower.count("int battle_plant_blower_try(") == 1,
    "component order retained": main.index("battle_plant_blower_try(ctx->world") <
        main.index("comp_grave_try(ctx,") < main.index("comp_chomper_try(ctx,"),
    "wind before weak, rain before destroy": (
        blower.index("blower_apply_wind(world, r, &bl);") <
        blower.index("blower_apply_weak_freeze(world, d);") <
        blower.index("blower_rain_tick(world, p, r, dt, bl.rain);") <
        blower.index("blower_finish_if_expired(world, p, &bl, blow_profile);")),
    "trigger only once after 0.35s": "if (!p->act_done && p->act_timer >= 0.35f)" in blower
        and "p->act_done = 1;" in blower,
    "fog and sound at trigger": 'audio_sfx_play("Blover");' in blower
        and "battle_fog_blow(world);" in blower,
    "spike flight keeps original flags": "b->air_hit = 1;" in blower
        and "b->pierce = 1;" in blower
        and "b->spike_blow = 1;" in blower,
    "rain tick and offset": "p->rain_timer += BLOWER_WAVE_STEP;" in blower
        and "p->rain_seed = h;" in blower,
    # v386：rain==1 刺雨等首根命中带走，rain==2 冰豌豆雨当场吹（仍排除已强冻目标）
    "spike does not remove fliers before impact": (
        "if (bl->rain != 1) zombie_blow_start(z);" in blower
        and "if (rain_kind == 2) fire_ice_pea(world, rr);" in blower),
    # v386：寒冰三叶草减速 25% -> 50%（走强减速 z->slow = FREEZE_SLOW_SEC）
    "snow weak freeze excludes strong": (
        "if (!ZOMBIE_HAS_STRONG_FREEZE(z)) {" in blower
        and "if (z->slow < FREEZE_SLOW_SEC) z->slow = FREEZE_SLOW_SEC;" in blower),
    "timeout uses unified destroy": "plant_destroy(world, p, PLANT_DIE_TIMEOUT, NULL);" in blower,
    "only one shared LCG": "static unsigned s_spike_rng = 0x1B7F3D2Eu;" in rng
        and "s_spike_rng" not in main and "s_spike_rng" not in blower
        and rng.count("s_spike_rng * 1664525u + 1013904223u") == 1,
    "shared RNG used by both systems": "battle_plant_effect_rng_next();" in blower
        and "battle_plant_effect_randf(" in blower
        and "battle_plant_effect_randf(" in main,
    "Vita CMake registers both source files": "src/battle/battle_plant_blower.c" in cmake
        and "src/battle/battle_plant_effect_rng.c" in cmake,
}
for name, state in checks.items():
    print(("PASS" if state else "FAIL"), name)
if not all(checks.values()):
    raise SystemExit(1)
print("PASS blower refactor source contracts: %d" % len(checks))
