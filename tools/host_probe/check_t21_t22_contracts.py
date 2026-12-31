#!/usr/bin/env python3
"""T21/T22 source boundary checks plus *portable* C probes (not a Vita build)."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

def read(path):
    return (ROOT / path).read_text(encoding="utf-8")

projectiles = read("native/src/battle/battle_projectiles.c")
projectile_h = read("native/src/battle/battle_projectiles.h")
battle = read("native/src/battle/battle.c")
png_cache = read("native/src/animation/png_sprite_cache.c")
workset = read("native/src/animation/png_workset.inc")
main = read("native/src/main.c")

assert projectiles.count("projectile_query(world,") == 6
assert projectiles.count("projectile_pool_query(world,") == 5
assert "projectile_row_candidates_pool_query" in projectiles
assert "p->all_used[slot >> 6] |= bit;" in read("native/src/battle/battle_projectile_row_candidates.h")
assert "p->all_airborne[slot >> 6] |= bit;" in read("native/src/battle/battle_projectile_row_candidates.h")
assert projectiles.count("projectile_air_query(world,") == 2
assert "projectile_row_candidates_add_airborne" in projectiles
assert "g_projectile_seen != *w->zombie_sequence" in projectiles
assert "projectile_candidates_changed();" in projectiles
assert "g_projectile_active = 0;" in projectiles
assert "projectile_world.zombie_sequence = &g.zombie_sequence;" in battle
assert "const uint64_t *zombie_sequence;" in projectile_h
assert "ProjectileRowCandidateQuery" in read("native/src/battle/battle_projectile_row_candidates.h")
metadata_stage = workset.split("static void ws_metadata_prepare(", 1)[1].split(
    "static void ws_warm_prepare(", 1)[0]
assert "n<scan_window && probes<2" in metadata_stage
assert "ws_page_count<64u?ws_page_count:64u" in metadata_stage
assert "!(ws_warm&&ws_dynamic&&ws_lookahead)" in metadata_stage
assert "ws_warm_prepare();" in png_cache
assert "g_prefetch_issued<2" in workset
assert "++accepted;++g_prefetch_issued;++ws_warm_enqueued;" in workset
assert "png_warm_can_admit(g_metrics.resident_bytes" in png_cache
assert "png_sprite_cache_prefetch_room" in png_cache
assert "png_warm_can_admit(" in workset
assert "!ws_warm||!ws_dynamic||!ws_lookahead" in workset
assert "WS_WARM group=" in workset
assert 'png_sprite_cache_set_warm(strstr(mode,"warm")!=NULL)' in main
assert "zombie_sprite_prefetch_spawn(z->type, z->in_pool, z->dolphin, z->zvar);" in battle
assert "void zombie_sprite_prefetch_spawn" in read("native/src/animation/zombie_sprite.c")
assert "png_sprite_cache_prefetch_page(clip->file, clip->frames, 0, 0);" in read("native/src/animation/zombie_sprite.c")

for probe in ("probe_projectile_row_candidates.c", "probe_png_warm_budget.c"):
    with tempfile.TemporaryDirectory() as d:
        executable = str(Path(d) / "probe")
        source = ROOT / "tools" / "host_probe" / probe
        subprocess.run(["cc", "-std=c11", "-O2", "-Wall", "-Wextra", "-Werror",
                        str(source), "-o", executable], check=True)
        subprocess.run([executable], check=True)
print("T21/T22 source contracts and portable probes: PASS (no Vita runtime)")
