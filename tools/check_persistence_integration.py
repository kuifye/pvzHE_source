#!/usr/bin/env python3
"""Static contracts for profile, progress transaction and checkpoint lifetime.

Run with: python3 tools/check_persistence_integration.py
This is NOT compiled gameplay, VitaSDK linking, or filesystem fault injection.
"""
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
app = (root / "native/src/app.c").read_text(encoding="utf-8")
for _part in ("app_scene_flow.inc", "app_battle_flow.inc"):
    app = app.replace('#include "' + _part + '"',
        (root / "native/src" / _part).read_text(encoding="utf-8"))
profile = (root / "native/src/profile.c").read_text(encoding="utf-8")
checkpoint = (root / "native/src/battle/battle_checkpoint.c").read_text(encoding="utf-8")
scene = (root / "native/src/scenes/scene_profiles.c").read_text(encoding="utf-8")
save = (root / "native/src/save_record.h").read_text(encoding="utf-8")


def body(text, name):
    pattern = r"\b" + re.escape(name) + r"\s*\([^;]*?\)\s*\{"
    match = re.search(pattern, text, re.S)
    assert match, "missing " + name
    depth = 1
    for i in range(match.end(), len(text)):
        if text[i] == "{":
            depth += 1
        if text[i] == "}":
            depth -= 1
            if depth == 0:
                return text[match.end():i]
    raise AssertionError("unclosed " + name)


cp_clear = body(checkpoint, "battle_checkpoint_clear")
cp_read = body(checkpoint, "ck_read_available")
cp_save = body(checkpoint, "battle_checkpoint_save")
app_enter = body(app, "app_enter_survival")
app_resume = body(app, "app_resume_survival")
app_win_survival = body(app, "app_battle_win_survival")
app_outcome = body(app, "app_battle_finish_event")
app_battle = body(app, "app_update_battle")
app_leave = body(app, "app_battle_on_back")
app_loss = body(app, "app_battle_on_loss")

checks = {
    "V2 stable physical slots": "PROFILE_MAGIC_V2" in profile
        and "catalog.slots[catalog.active]" in profile,
    "no destructive slot shifts": "profile_move_slots_left" not in profile
        and "profile_move_slots_back" not in profile,
    "all record/journal/checkpoint/tombstone variants": "k < 18 + PROFILE_CHECKPOINT_FILE_COUNT" in profile
        and "purchase.txn" in profile
        and '".dat.tmp"' in profile and '".deleted"' in profile
        and '%02u_survival_ckpt%s' in profile,
    "delete exact slot only after mirrored catalog": "catalogs_both_unreference(removed_slot)" in profile
        and "delete_slot_files(removed_slot)" in profile,
    "no sweeping unknown orphan records": "cleanup_orphans" not in profile,
    "checkpoint clear marker written first": cp_clear.index("ck_tombstone_create()")
        < cp_clear.index("remove(path)") < cp_clear.index("remove(marker)"),
    "tombstone blocks stale resume": "ck_tombstone_status() != 0" in cp_read,
    "backup promoted only from validated tmp": cp_save.index("ck_read_verified(tmp")
        < cp_save.index("rename(path, backup)") < cp_save.index("rename(tmp, path)"),
    "start must clear before entering survival": app_enter.index("battle_checkpoint_clear()")
        < app_enter.index("battle_survival_begin("),
    "resume rejects unsafe clear": "if (!battle_checkpoint_clear())" in app_resume,
    "round-end failure deferred": "app_checkpoint_defer(BATTLE_RUNNING)" in app_outcome,
    "victory checkpoint removal gated": "if (!battle_checkpoint_clear()) return 0;" in app_win_survival,
    "victory reward rollback": "app_battle_completion_rollback" in app
        and "app_checkpoint_defer(BATTLE_WIN)" in app,
    "pause event save failure is blocked": "if (!battle_checkpoint_save(1))" in app_leave
        and "app_checkpoint_defer(ev)" in app_leave,
    "loss/quit deletion/save blocked": "app_checkpoint_defer(ev)" in app_loss,
    "no battle simulation during failed-commit retry": app_battle.index("if (s_checkpoint_retry_active)")
        < app_battle.index("battle_update(dt)") and
        "return;" in app_battle.split("battle_update(dt)")[0],
    "one progress save per frame for credits": "progress_changed |= app_battle_record_first_clears();" in app_battle,
    "failed purchases roll back": "app.shop_orig_owned[index]=old_owned" in app
        and "app.shop_packet_owned[index]=0" in app,
    "atomic record read": "if(ok&&n)memcpy(data,candidate,n);" in save,
    "no account mutation with dirty progress": scene.count("app_flush_pending_progress()") >= 3
        and "if(app_flush_pending_progress()&&profile_select(focus))" in body(scene, "confirm_focus"),
}
for name, result in checks.items():
    print(("PASS " if result else "FAIL ") + name)
if not all(checks.values()):
    raise SystemExit("Persistence integration contracts failed")
print("PASS persistence integration static contracts; execution remains unverified")
