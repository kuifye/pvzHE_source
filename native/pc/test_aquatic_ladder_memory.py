#!/usr/bin/env python3
"""Contract-only regression for aquatic position and memory caps.
Run: python3 native/pc/test_aquatic_ladder_memory.py
Does not replace VitaSDK or real PSV visual verification.
"""
from pathlib import Path
root=Path(__file__).resolve().parents[2]
def source(path): return (root/path).read_text(encoding="utf-8")
a=source("native/src/battle/battle_zombie_aquatic.c")
c=source("native/src/battle/battle_zombie_contact_special.c")
r=source("native/src/battle/battle_render.c")
m=source("native/src/main.c")
d=source("native/src/animation/decoded_page_cache.c")
assert "zombie_is_dolphi_sn(z) ? 40.0f : 48.0f" in a
assert a.count("dolphin_dismount_sink(z)") == 3
assert "zombie_ladder_placed(z);" in c
assert "z->x -= S(CELL_W);" not in c
assert "zombie_is_dolphi_sn(z) && !z->dolphin" in r
foam = r.split("static float zombie_pool_overlay_dx(",1)[1].split("\n}",1)[0]
assert "zombie_is_snorkel(z)" in foam and "zombie_is_dolphi_sn" not in foam
assert "PVZ_VITA_PNG_BUDGET_BYTES PNG_SPRITE_BUDGET_MAX_BYTES" in m
assert "PNG_SPRITE_BUDGET_MAX_BYTES (198ULL * 1024 * 1024)" in source("native/src/animation/png_sprite_cache.h")
assert "PVZ_VITA_DECODED_BUDGET_BYTES (164ULL * 1024 * 1024)" in m
assert "CPU_PAGE_MAX_BUDGET (164ULL*1024*1024)" in d
assert "CPU_PAGE_FREE_RESERVE (48ULL*1024*1024)" in d
print("PASS position/sink/overlay/memory source contracts")
