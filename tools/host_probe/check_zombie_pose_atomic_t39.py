#!/usr/bin/env python3
"""T39: rendering atomicity and screendoor animation-source contract.

Source-only; this does NOT compile the game or inspect rendered Vita frames.
"""
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
SRC=(ROOT/"native/src/animation/zombie_sprite.c").read_text(encoding="utf-8")
CACHE=(ROOT/"native/src/animation/png_sprite_cache.c").read_text(encoding="utf-8")
HDR=(ROOT/"native/src/animation/zombie_sprite.h").read_text(encoding="utf-8")

def function(name):
    # Locate a true function definition, not an earlier comment/call.
    import re
    m = re.search(r"(?m)^\s*static\s+int\s+" +
                  re.escape(name) + r"\s*\([^;]*?\)\s*\{", SRC, re.S)
    assert m, "missing definition: " + name
    start = m.end() - 1
    depth = 0
    state = "code"
    i = start
    while i < len(SRC):
        ch = SRC[i]
        nx = SRC[i+1] if i+1 < len(SRC) else ""
        if state == "line":
            if ch == "\n": state = "code"
        elif state == "block":
            if ch == "*" and nx == "/":
                state = "code"
                i += 1
        elif state in ("string", "char"):
            if ch == "\\":
                i += 1
            elif ch == ('"' if state == "string" else "'"):
                state = "code"
        elif ch == "/" and nx == "/":
            state = "line"
            i += 1
        elif ch == "/" and nx == "*":
            state = "block"
            i += 1
        elif ch == '"':
            state = "string"
        elif ch == "'":
            state = "char"
        elif ch == "{":
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0: return SRC[start:i+1]
        i += 1
    raise AssertionError("unclosed function: " + name)

strip=function("zb_draw_strip")
assert "&lf, &pf, &disp, 0" in strip
assert "&lf, &pf, &disp, 1" not in strip
assert "allow_nearest" in CACHE and "nearest resident page" in CACHE
assert "if (g_drawing || g_preparing) return;" in CACHE
assert "png_sprite_cache_begin_draw" in CACHE

legacy=function("draw_zombie_legacy")
layered=function("draw_zombie_layered")
impl=function("draw_zombie_sprite_impl")
profile=function("draw_zombie_sprite_profiled")
balloon=function("draw_balloon_state")
garg=function("draw_garg_throw_state")
dolphin=function("draw_dolphin_state")
bungi=function("draw_bungi_state")

assert "static int zs_pose_layer_drawable(" in SRC
assert "zs_pose_layer_drawable(tex, page_frames, local_frame)" in legacy
assert "zs_pose_layer_drawable(at, armor_frames, af)" in legacy
assert "zs_pose_layer_drawable(front, front_frames, sf)" in legacy
assert legacy.index("zs_pose_layer_drawable(at, armor_frames, af)") < \
       legacy.index("sprite_draw_stats_record(tex,0)")
assert "zs_pose_layer_drawable(pg[i].tex, pg[i].count, pg[i].local)" in layered
assert "zs_pose_layer_drawable(ft, fc, ff)" in layered
assert "zs_pose_layer_drawable(at, ac, af)" in layered
assert layered.index("zs_pose_layer_drawable(at, ac, af)") < \
       layered.index("sprite_draw_stats_record(pg[i].tex, 0)")
assert "static int zb_strip_ready(" in SRC
assert "zb_strip_ready(c, frame)" in balloon
assert "zb_strip_ready(&set->burst, burst_frame)" in balloon
assert "zb_strip_ready(&set->prop, prop_frame)" in balloon
assert balloon.index("zb_strip_ready(c, frame)") < balloon.index("zb_draw_strip(c, frame")
assert "g_zs_pose_complete = all_drawn;" in balloon
assert "zb_strip_ready(&tmp, draw_frame)" in garg
assert "zb_strip_ready(&at, draw_frame)" in garg
assert "g_zs_pose_complete = drawn;" in garg
assert "g_zs_pose_complete = zb_draw_strip" in dolphin
assert "g_zs_pose_complete = zb_draw_strip" in bungi
assert "g_zs_pose_complete = (drawn == 1);" in impl
assert "g_zs_pose_complete = 1;" in impl
assert "if(last && g_zs_pose_complete && !g_zs_no_commit && !g_draw_replayed)" in profile
assert "g_zs_pose_complete=0;" in profile
assert "if (family)" in profile
assert "zs_special_family(last->st) == family" in profile

# Replay restores ALL clip environment, not just the last frame number.
assert "int in_pool, dolphin;" in SRC
assert "sn->in_pool = g_zs_in_pool; sn->dolphin = g_zs_dolphin" in impl
assert "g_zs_in_pool = sn->in_pool;" in impl
assert "g_zs_dolphin = sn->dolphin;" in impl
assert ".in_pool = g_zs_in_pool, .dolphin = g_zs_dolphin" in profile
assert "g_zs_in_pool = last->in_pool;" in profile
assert "g_zs_dolphin = last->dolphin;" in profile

# Screendoor body -> door -> foreground hand use one exact mirror anchor;
# former code dropped the horizontal squash multiplier only for overlays.
assert "float mirrored_x = cx + ZSPR[type].ref_cx * scale * g_zs_sx;" in legacy
assert legacy.count("float draw_x = mirrored ? mirrored_x : x;") == 2
assert "mirrored ? cx + ZSPR[type].ref_cx * scale : x" not in legacy
assert "zs_clip_land(type," in legacy
assert "st == ZS_EAT_NOARM ? ZS_EAT : st" in legacy
assert "MULTI-PASS callers must rebind" in HDR
print("T39 zombie atomic replay and screendoor anchor contracts: PASS (source only)")
