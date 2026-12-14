#!/usr/bin/env python3
"""Develop integration: real app scene / transaction contracts after .inc split.

Source checks, not a gameplay simulator or VitaSDK build. The extracted .inc
files use the current V9 checkpoint layout.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
app = (ROOT/"native/src/app.c").read_text(encoding="utf-8")
scene = (ROOT/"native/src/app_scene_flow.inc").read_text(encoding="utf-8")
battle = (ROOT/"native/src/app_battle_flow.inc").read_text(encoding="utf-8")
ckpt = (ROOT/"native/src/battle/battle_checkpoint.c").read_text(encoding="utf-8")
profile = (ROOT/"native/src/profile.c").read_text(encoding="utf-8")

assert '#include "app_scene_flow.inc"' in app
assert '#include "app_battle_flow.inc"' in app
assert "void app_goto(int scene) {" not in app
assert "static void app_update_battle(float dt) {" not in app
assert "void app_goto(int scene) {" in scene
assert "static void app_update_battle(float dt) {" in battle
assert "app_route_scene_request(scene)" in scene
assert "if (s_survival_resume)" in scene
assert scene.index("pick_enter_resume();") < scene.index("battle_start(app_level(), NULL, 0);")
assert "battle_survival_resume();" in scene
assert "app_checkpoint_reset_pending();" in scene
assert "app_checkpoint_reset_pending();" in app
assert "void app_reload_profile(void)" in app
assert "static void app_battle_finish_event(int ev)" in battle
assert "battle_checkpoint_save(0)" in battle
assert "battle_checkpoint_mark_saved();" in battle
assert "s_checkpoint_retry_active" in battle
assert "if (ev == BATTLE_RUNNING)" in battle
assert "Round-end is ONE-SHOT" in battle
assert "app_checkpoint_defer(ev);" in battle
assert "app_battle_completion_rollback" in battle
assert "app_battle_consume_credits();" in battle
assert "app_battle_record_first_clears();" in battle
assert battle.index("battle_update(dt)") < battle.index("battle_checkpoint_tick();")
assert battle.index("app_battle_consume_credits();") < battle.index("app_battle_record_first_clears();")
assert "CKPT_VERSION   9u" in ckpt
assert "h->version = CKPT_VERSION;" in ckpt
assert "h->version != CKPT_VERSION" in ckpt
assert "h->game_size != (uint32_t)sizeof(Game)" in ckpt
assert "ck_tombstone_create" in ckpt
assert "ck_read_verified" in ckpt
assert "profile_delete" in profile
print("Develop app scene/one-shot retry/persistence structural contracts: PASS")
