#!/usr/bin/env python3
"""Static guard for the PSV battle-render pre-draw PNG migration.

This checks architectural invariants without VitaSDK or packed game assets.
It does *not* replace the C compiler, visual screenshots or device benchmarks.
"""
from __future__ import annotations

from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]


def source(path: str) -> str:
    return (ROOT / path).read_text(encoding="utf-8")


def require(ok: bool, reason: str) -> None:
    if not ok:
        raise AssertionError(reason)


def strip_comments(src: str) -> str:
    src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
    src = re.sub(r"//[^\n]*", "", src)
    return src


def function_range(src: str, signature: str) -> str:
    pos = src.find(signature)
    require(pos >= 0, f"missing function: {signature}")
    start = src.find("{", pos)
    require(start >= 0, f"no opening brace: {signature}")
    depth = 0
    for at in range(start, len(src)):
        if src[at] == "{":
            depth += 1
        elif src[at] == "}":
            depth -= 1
            if depth == 0:
                return src[start : at + 1]
    raise AssertionError(f"unbalanced function body: {signature}")


def main() -> int:
    battle = strip_comments(source("native/src/battle/battle_render.c"))
    background = strip_comments(source("native/src/battle/battle_render_background.c"))
    registry = strip_comments(source("native/src/battle/battle_render_assets.c"))
    zombie_decision = strip_comments(source("native/src/battle/zombie_visual_decision.c"))
    zombie_clip_header = source("native/src/animation/zombie_sprite.h")
    zombie_sprite = strip_comments(source("native/src/animation/zombie_sprite.c"))
    atomic_pose_gate = source("native/src/animation/zombie_pose_atomic.h")
    png_cache_header = source("native/src/animation/png_sprite_cache.h")
    png_cache_source = source("native/src/animation/png_sprite_cache.c")
    png_workset_source = source("native/src/animation/png_workset.inc")
    special_policy = source("native/src/battle/zombie_special_interrupt.h")
    special_kernel = strip_comments(source("native/src/battle/zombie_special_action.c"))
    special_header = source("native/src/battle/zombie_special_action.h")
    zombie_sim = strip_comments(source("native/src/battle/battle_zombies.c"))
    zombie_damage = strip_comments(source("native/src/battle/battle_damage.c"))
    zombie_sprite_source = strip_comments(source("native/src/animation/zombie_sprite.c"))
    header = strip_comments(source("native/src/battle/battle_render_assets.h"))
    entry = strip_comments(source("native/src/main.c"))
    paths = source("native/CMakeLists.txt")
    sprite_quad = strip_comments(source("native/src/rendering/sprite_quad.c"))
    sprite_quad_header = source("native/src/rendering/sprite_quad.h")
    batch_probe = source("tools/host_probe/sprite_quad_batch_probe.c")

    require("src/battle/battle_render_assets.c" in paths,
            "new registry must be compiled into the Vita build")
    require("src/battle/battle_render_background.c" in paths,
            "background presenter must be compiled into the Vita build")
    require("src/battle/zombie_visual_decision.c" in paths,
            "visual decision must be compiled into the Vita build")
    require("src/battle/zombie_special_action.c" in paths,
            "actual special-action transition kernel must be compiled into Vita")
    require("src/rendering/sprite_quad.c" in paths,
            "sprite quad submitter must be compiled into the Vita build")
    require('#include "battle_render_assets.h"' in battle,
            "battle render must use the extracted art owner")
    require("battle_render_assets_prepare(&g);" in battle,
            "battle prepare must schedule fixed and conditional art")
    require("battle_render_background_prepare(level);" in battle,
            "battle prepare must handle the highland background")
    require("battle_render_background_draw(" in battle,
            "ordered battle draw must call extracted background presenter")
    require("battle_render_prepare_resources(app_level());" in entry,
            "app update must call battle prepare with the selected level")
    require("zombie_visual_decide(z)" in battle and
            "zombie_visual_state(z)" in battle,
            "zombie shadow/body/census must use the shared visual resolver")
    require(not re.search(r"\b(?:int|float)\s+zombie_(?:render_state|anim_time)\s*\(", battle),
            "obsolete zombie visual decision implementation remains in renderer")
    require("int zombie_visual_state(const Zombie *z)" in zombie_decision and
            "float zombie_visual_time(const Zombie *z" in zombie_decision and
            "ZombieVisualDecision zombie_visual_decide(" in zombie_decision,
            "zombie visual decision source lacks required entry points")

    # The original duplicate numeric ID caused necromancer casting to enter
    # the dolphin one-shot timeline. Keep clip IDs distinct.
    clip_ids = dict(re.findall(r"^#define\s+(ZS_[A-Z0-9_]+)\s+(\d+)\b",
                               zombie_clip_header, re.M))
    require(clip_ids.get("ZS_NECRO_SPAWN") is not None and
            clip_ids.get("ZS_NECRO_SPAWN") != clip_ids.get("ZS_DOLPHIN_JUMP_IN"),
            "necromancer cast and dolphin jump must have different visual IDs")

    # Real simulation must CALL the exact production transition functions.
    require("zombie_special_step_garg(" in zombie_sim and
            "zombie_special_step_necro(" in zombie_sim,
            "both Garg and Necro must execute production transition kernel")
    require("zombie_garg_release_imp(ctx, z)" in zombie_sim and
            "ZSPECIAL_EVENT_CAST_ENTRY" in zombie_sim and
            "ZSPECIAL_EVENT_RELEASE_IMP" in zombie_sim,
            "gameplay caller must execute exactly the emitted one-shot effects")
    require("zombie_special_abort(z);" in zombie_damage and
            "zombie_special_crossed_event(prev, z->throw_t, release_sec)" in special_kernel,
            "death must cancel specials and Garg release must be event-gated")
    require("ZSA_HOLD" in special_policy and "ZSA_ABORT" in special_policy,
            "shared interrupt policy is missing")
    require("zombie_special_visual(z)" in zombie_decision and
            "special_clip_at(" in zombie_decision,
            "special visual hints must use centralized clip registration")
    require("zombie_special_visual(" in special_kernel and
            "ZombieSpecialStep zombie_special_step_garg(" in special_kernel and
            "ZombieSpecialStep zombie_special_step_necro(" in special_kernel,
            "production transition entry points are missing")
    require("ZSPECIAL_EVENT_CAST_ENTRY" in special_header and
            "ZSPECIAL_EVENT_RELEASE_IMP" in special_header,
            "event contract must expose cast entry and release")
    # Neither the transition kernel nor its declarations may query page state.
    forbidden = ("png_sprite", "texture", "asset_load_png", "vita2d",
                 "zvs_slot", "sprite_quad", "g_zhold", "page_ready")
    for name in forbidden:
        require(name not in special_kernel,
                f"special gameplay transition kernel depends on render cache: {name}")
    # Authored clip metadata is allowed in battle_zombies.c, but it must not
    # access cache residency when deciding whether to emit a gameplay event.
    require("zombie_sprite_garg_throw_info(" in zombie_sim,
            "Garg event frame must still be read from authored clip metadata")
    authored_throw_info = function_range(
        zombie_sprite_source, "int zombie_sprite_garg_throw_info(")
    for forbidden_lookup in ("png_sprite_", "vita2d_", "asset_load_png",
                             "sprite_quad_", "cache_workset", "g_zvs"):
        require(forbidden_lookup not in authored_throw_info,
                f"Garg event timing must not query texture/page residency: {forbidden_lookup}")

    # T08: never submit a Garg or Balloon body before testing all expected
    # overlay page residency. Keep the pool identity contract identical in
    # both the ordinary ZVState and the special-strip hold history.
    require("zombie_pose_atomic_ready(" in zombie_sprite and
            "zombie_pose_same_identity(" in zombie_sprite,
            "atomic pose/slot-generation policy must be used by renderer")
    require("ZHold last_drawn;" in zombie_sprite and
            "g_zhold" not in zombie_sprite and
            "history->last_drawn" in zombie_sprite and
            "memset(g_zvs_states,0,sizeof(g_zvs_states))" in zombie_sprite,
            "exact layered state and whole-pose fallback must share one slot")
    garg_body = function_range(zombie_sprite, "static int draw_garg_throw_state(")
    balloon_body = function_range(zombie_sprite, "static int draw_balloon_state(")
    require("zombie_pose_atomic_ready(" in garg_body and
            "zombie_pose_atomic_ready(" in balloon_body,
            "multi-layer special strips must preflight atomic page readiness")
    require(garg_body.index("zombie_pose_atomic_ready(") <
            garg_body.index("zb_draw_strip(") and
            balloon_body.index("zombie_pose_atomic_ready(") <
            balloon_body.index("zb_draw_strip("),
            "special strip must not submit a quad before atomic preflight")
    require("int zombie_pose_atomic_ready(" in atomic_pose_gate and
            "int zombie_pose_same_identity(" in atomic_pose_gate,
            "device-free pose policy must have stable entry points")
    require("atomic_pose_waits" in png_cache_header and
            "atomic_overlay_waits" in png_cache_header and
            "atomic_pose_replays" in png_cache_header and
            "png_sprite_cache_note_atomic_wait(" in png_cache_source and
            "WS_ATOMIC group=" in png_workset_source and
            "WS_RELOAD group=" in png_workset_source,
            "atomic pose telemetry and per-page reload attribution are required")

    # T09: one status effect tick regardless of frozen/butter/dizzy action gate.
    require("static int zombie_tick_status_phase(" in zombie_sim and
            zombie_sim.count("zombie_tick_status_phase(ctx, z, dt, 1)") == 1 and
            zombie_sim.count("zombie_tick_status_phase(ctx, z, dt, 0)") == 1,
            "dizzy and normal updates must run the canonical status phase")
    require(zombie_sim.count("zombie_update_debuffs(ctx, z, dt);") == 1,
            "DoT must not have multiple competing per-update callsites")
    require("if (!z->used || z->dying) return;" in zombie_sim,
            "DoT death must stop subsequent damage callbacks")

    # T11: the explicit ordered backend can only batch adjacent commands
    # without changing tint or texture, and retains the unmodified legacy
    # immediate path for all ordinary zombie/plant render calls.
    require("size_t sprite_quad_submit_ordered(" in sprite_quad and
            "void sprite_quad_submit(" in sprite_quad and
            "size_t sprite_quad_submit_ordered(" in sprite_quad_header,
            "T11 opt-in API or original immediate draw path missing")
    require("q->texture!=first->texture" in sprite_quad and
            "q->tint!=first->tint" in sprite_quad and
            "SPRITE_QUAD_BATCH_MAX 32u" in sprite_quad and
            "SCE_GXM_PRIMITIVE_TRIANGLES" in sprite_quad and
            "sprite_quad_submit(&commands[i+j]);" in sprite_quad,
            "T11 must never reorder or group different texture/tint quads")
    require("sprite_quad_submit_ordered(" in batch_probe and
            "pool exhaustion" in batch_probe.lower(),
            "T11 host fallback and ordering probe is absent")

    # Deliberately strict: the main draw orchestration module must do no I/O.
    occurrences = list(re.finditer(r"\basset_load_png\s*\(", battle))
    highland = function_range(background, "void battle_render_background_prepare(")
    bg_draw = function_range(background, "int battle_render_background_draw(")
    require(len(occurrences) == 0,
            "battle_render.c must contain no direct synchronous PNG calls")
    require(len(re.findall(r"\basset_load_png\s*\(", background)) == 1 and
            len(re.findall(r"\basset_load_png\s*\(", highland)) == 1 and
            "asset_load_png" not in bg_draw,
            "highland background PNG loads must be exclusively in pre-draw prepare")

    # Keep rendering accessor free of I/O, including any future helpers.
    get_art = function_range(registry, "vita2d_texture *battle_render_assets_get(")
    require("asset_load_png" not in get_art and "sprite_pack" not in get_art,
            "draw-facing art accessor must only return existing texture pointers")

    ids = set(re.findall(r"\bBART_[A-Z0-9_]+\b", header)) - {"BART_COUNT"}
    initialized = set(re.findall(r"\[\s*(BART_[A-Z0-9_]+)\s*\]\s*=", registry)) - {"BART_COUNT"}
    require(ids == initialized,
            f"art registry mismatch, missing={sorted(ids - initialized)}, extra={sorted(initialized - ids)}")
    called = set(re.findall(r"battle_render_assets_get\(\s*(BART_[A-Z0-9_]+)", battle))
    require(called.issubset(ids), f"unknown art ids: {sorted(called - ids)}")

    begin = entry.find("asset_png_set_draw_phase(1);")
    draw = entry.find("app_draw();", begin)
    end = entry.find("asset_png_set_draw_phase(0);", draw)
    prepare = entry.find("battle_render_prepare_resources(app_level());")
    require(0 <= prepare < begin < draw < end,
            "draw-phase hooks must tightly bracket app_draw after resource preparation")
    require('draw_phase_png_sync_attempts=%u' in entry,
            "draw-phase load counter must be reported")

    # Ensure new quantile tracking remains part of the same PSV diagnostics.
    require("frame_interval_bins[513]" in entry and
            "approx_p95_us" in entry and "approx_p99_us" in entry,
            "frame interval histogram or quantile logging has been removed")

    print("render-phase guard PASS: prepared assets, no battle draw PNG loads, "
          f"{len(ids)} typed art IDs, frame logging intact")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except AssertionError as exc:
        print(f"render-phase guard FAIL: {exc}", file=sys.stderr)
        raise SystemExit(1)
