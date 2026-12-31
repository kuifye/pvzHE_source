#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""App scene/update order contracts after extracting lifecycle helpers.

These static checks are NOT gameplay simulation, persistence fault injection
or proof of successful PSV compilation. Run real scene flows before merging.
"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "native/src/app.c").read_text(encoding="utf-8")
for _part in ("app_scene_flow.inc", "app_battle_flow.inc"):
    source = source.replace('#include "' + _part + '"',
        (ROOT / "native/src" / _part).read_text(encoding="utf-8"))

def section(first, next_):
    start = re.search(re.escape(first) + r"\s*\{", source).start()
    end = re.search(re.escape(next_) + r"\s*\{", source[start + len(first):])
    return source[start:start + len(first) + end.start()]

route = section("static int app_route_scene_request(int scene)",
                "static void app_scene_enter(int scene)")
enter = section("static void app_scene_enter(int scene)", "void app_goto(int scene)")
goto = section("void app_goto(int scene)", "void app_shop_back(void)")
credits = section("static int app_battle_consume_credits(void)",
                  "static int app_battle_record_first_clears(void)")
firsts = section("static int app_battle_record_first_clears(void)",
                 "static void app_battle_on_restart(void)")
outcome = section("static void app_battle_finish_event(int ev)",
                  "static void app_update_battle(float dt)")
battle = section("static void app_update_battle(float dt)", "void app_update(float dt)")
update = section("void app_update(float dt)", "void app_draw(void)")

checks = {
    "scene request before old-scene lookup":
        goto.index("scene = app_route_scene_request(scene);") <
        goto.index("int prev_scene = app.scene;"),
    "redirect for challenge/vase/IZM and survival":
        "modes_request_tab(tab);" in route and
        "modes_request_tab(2);" in route and
        "battle_survival_reset();" in route,
    "map override cleared before routing completes":
        "battle_map_clear_runtime_map();" in route and
        "return scene;" in route,
    "scene leave cleanup precedes transition notification":
        goto.index("settings_scene_leave();") <
        goto.index("pvz_log_scene_transition(scene, 0);"),
    "scene assigned before enter":goto.index("app.scene = scene;") <
        goto.index("app_scene_enter(scene);"),
    "skip-enter is consumed before recursive enter":
        goto.index("s_goto_skip_enter=0;") <
        goto.index("app_scene_enter(scene);"),
    "PICK has survival resume before battle_start":
        enter.index("if (s_survival_resume)") <
        enter.index("battle_start(app_level(), NULL, 0);"),
    "PICK preserves no-deck preset routes":
        "app_level_is_vase()" in enter and "app_level_is_izm()" in enter,
    "battle restores seeds then survival resume":
        enter.index("battle_set_seeds(all, n)") <
        enter.index("battle_survival_resume();"),
    "audio stop after enter":goto.index("app_scene_enter(scene);") <
        goto.index("audio_sfx_stop_all();"),
    "shop sounds after audio stop":goto.index("audio_sfx_stop_all();") <
        goto.index('audio_sfx_play("ShopOpen")'),
    "battle update before survival checkpoint":
        battle.index("battle_update(dt);") <
        battle.index("battle_checkpoint_tick();"),
    "credit then first clear then result":
        battle.index("app_battle_consume_credits();") <
        battle.index("app_battle_record_first_clears();") <
        battle.index("app_battle_finish_event(ev);", battle.index("int ev = battle_update(dt);")),
    "rake, coins, chocolate, pots consumed in original order":
        credits.index("battle_take_rake_credit()") <
        credits.index("battle_take_coin_credit()") <
        credits.index("battle_take_chocolate_credit()") <
        credits.index("battle_take_zen_pot_credit()"),
    "challenge reward recorded after first-clear check":
        "app_mark_level_completed(" in source and
        "app_challenge_grant_coins(" in source and
        "battle_survival_first_clear()" in firsts,
    "result dispatch includes all outcomes":all(
        token in outcome for token in (
            "battle_survival_round_end()", "BATTLE_RESTARTED", "BATTLE_WIN",
            "BATTLE_PICK_CARDS", "BATTLE_SELECT_LEVEL", "BATTLE_MAIN_MENU",
            "BATTLE_LOSE", "BATTLE_QUIT")),
    "no early switch break inside outcome handler":
        "break;" not in outcome and "return;" in outcome,
    "shared HUD epilogue remains after scene dispatch":
        update.index("case SCENE_BATTLE:") <
        update.index("achievements_batch_begin();") <
        update.index("app_update_battle(dt);") <
        update.index("achievements_batch_end();") <
        update.index("break;", update.index("app_update_battle(dt);")) <
        update.index("achievements_update(dt);") <
        update.index("coin_hud_update(dt, app_coin_balance()"),
    "boot and cheat still gate scene dispatch":
        update.index("if (boot_active())") <
        update.index("if (debug_cheat_update())") <
        update.index("switch (app.scene)"),
}
for name, result in checks.items():
    print(("PASS " if result else "FAIL ") + name)
if not all(checks.values()):
    raise SystemExit(1)
print("PASS %d app scene flow static contracts" % len(checks))
