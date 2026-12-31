#!/usr/bin/env python3
"""T37 zombie rendering + complete-pose replay source contract (offline).

No VitaSDK, graphics mocks or GitHub Actions required. This is a static
invariant check, not a compiled or on-device behavioral test.
"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
BATTLE = (ROOT / "native/src/battle/battle_render.c").read_text(encoding="utf-8")
SPRITE = (ROOT / "native/src/animation/zombie_sprite.c").read_text(encoding="utf-8")
HEADER = (ROOT / "native/src/animation/zombie_sprite.h").read_text(encoding="utf-8")


def body(source, name):
    # Find a definition, not a forward declaration; track nested braces
    # outside C comments and string/character literals.
    pattern = r"(?:static\s+)?(?:(?:void|int|ZombiePoolClip)\s+|ZVState\s*\*\s*)" + re.escape(name) + r"\s*\([^;]*?\)\s*\{"
    match = re.search(pattern, source, re.S)
    assert match, f"missing function definition: {name}"
    opening = match.end() - 1
    pos = opening
    depth = 0
    state = "code"
    while pos < len(source):
        char = source[pos]
        nxt = source[pos + 1] if pos + 1 < len(source) else ""
        if state == "line":
            if char == "\n":
                state = "code"
        elif state == "block":
            if char == "*" and nxt == "/":
                state = "code"
                pos += 1
        elif state in ("string", "char"):
            if char == "\\":
                pos += 1
            elif char == ('"' if state == "string" else "'"):
                state = "code"
        elif char == "/" and nxt == "/":
            state = "line"
            pos += 1
        elif char == "/" and nxt == "*":
            state = "block"
            pos += 1
        elif char == '"':
            state = "string"
        elif char == "'":
            state = "char"
        elif char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:pos]
        pos += 1
    raise AssertionError(f"unclosed function: {name}")


def in_order(source, *parts):
    indices = [source.find(part) for part in parts]
    assert all(index >= 0 for index in indices), (
        "missing expected sequence entry", parts, indices)
    assert indices == sorted(indices), ("wrong draw order", parts, indices)


draw_body = body(BATTLE, "draw_zombie_body")
in_order(
    draw_body,
    "zombie_sprite_set_pool(battle_zombie_touches_water(z));",
    "zombie_sprite_set_dolphin(z->dolphin);",
    "zombie_sprite_set_entity(z, slot, z->generation);",
    "draw_zombie_sprite(z->type,",
    "zombie_sprite_set_entity(NULL, -1, 0);",
)
assert "zombie_sprite_set_pool(" not in body(BATTLE, "draw_one_zombie")
assert "zombie_sprite_set_dolphin(z->dolphin);" not in body(BATTLE, "draw_one_zombie")
assert "g_zs_in_pool = 0;" in body(SPRITE, "zombie_sprite_set_entity")
assert "g_zs_dolphin = 0;" in body(SPRITE, "zombie_sprite_set_entity")

aux = body(BATTLE, "draw_zombie_body_aux")
in_order(aux, "zombie_sprite_set_no_commit(1);",
         "draw_zombie_body(z,", "zombie_sprite_set_no_commit(0);")
normal = body(BATTLE, "draw_one_zombie")
assert normal.count("draw_zombie_body_aux(z,") == 2
assert normal.count("draw_zombie_body(z, frame, h, foot, &pose, dx, slot, 0);") == 1
in_order(normal, "draw_zombie_bungee_cargo(z, foot);",
         "if (z->rise_t > 0.0f)",
         "if (z->ash_die && z->ash_t >= ASH_BLACK_SEC)",
         "zombie_pool_clip_begin(w, z, row, h, foot);",
         "draw_zombie_body_aux(z, frame, gh, gf,",
         "draw_zombie_body(z, frame, h, foot, &pose, dx, slot, 0);",
         "draw_zombie_body_aux(z, frame, h, foot,",
         "draw_icetrap(z, foot, dx, h,",
         "draw_burn_flame(z, foot, dx);",
         "zombie_pool_clip_end(z, dx, &pool_clip);",
         "draw_zombie_buffs(z, zd, h, foot, dx);",
         "draw_zombie_health(z, zd, h, foot, dx);",
         "draw_zombie_parts(z);")

clip_start = body(BATTLE, "zombie_pool_clip_begin")
clip_end = body(BATTLE, "zombie_pool_clip_end")
in_order(clip_start,
         "vita2d_get_clipping_enabled();",
         "vita2d_enable_clipping();",
         "vita2d_set_clip_rectangle(0, top, SCREEN_W, bot);")
in_order(clip_end, "if (clip->was_on)", "vita2d_set_clip_rectangle(",
         "vita2d_disable_clipping();", "draw_water_line(")
assert "if (!clip->active) return;" in clip_end

# Cross-generation/transform compatibility remains the cache identity key.
assert "zombie_pose_same_identity(" in body(SPRITE, "zvs_slot")
assert "zombie_sprite_reset_history(void)" in SPRITE
assert "int facing_right;" in SPRITE
assert "sn->facing_right = facing_right;" in SPRITE
assert "sn->facing_right, sn->imp_thrown" in SPRITE
profiled = body(SPRITE, "draw_zombie_sprite_profiled")
assert ".facing_right = facing_right," in profiled
assert "last->arm_off,last->facing_right,last->imp_thrown" in profiled
assert "if(last && g_zs_pose_complete && !g_zs_no_commit && !g_draw_replayed)" in profiled
assert "if(last && last->valid &&" in profiled
assert "zs_special_family(last->st) == family" in profiled
assert "type>=0 && type<ZS_COUNT && ZSPR[type].folder!=NULL" in profiled
assert "MULTI-PASS callers must rebind" in HEADER

print("T37 zombie body-pass/context/pose-history source contracts PASS")
