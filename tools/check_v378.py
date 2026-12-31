#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v378：触摸点一下即确认（玩家选择行直接切换，不再先选中再点确定）。"""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
def read(p): return (ROOT / p).read_text(encoding="utf-8")
def fn(source, sig):
    start = source.index(sig)
    op = source.index("{", start)
    depth = 0
    for idx in range(op, len(source)):
        if source[idx] == "{": depth += 1
        elif source[idx] == "}":
            depth -= 1
            if depth == 0: return source[start:idx + 1]
    raise AssertionError(sig)

uh = read("native/src/rendering/ui.h")
uc = read("native/src/rendering/ui.c")
up = read("native/src/scenes/scene_profiles.c")
m = read("native/src/scenes/scene_menu.c")
checks = []
def ok(name, cond):
    if not cond: raise AssertionError(name)
    checks.append(name)

ok("helper_decl", "int ui_tap_hit(float x, float y, float w, float h);" in uh)
tap = fn(uc, "int ui_tap_hit(")
ok("helper_impl", "inp.tap" in tap and "ui_hit_rect(inp.tap_x, inp.tap_y" in tap)
ok("confirm_helper", "static void confirm_focus(void)" in up)
ok("cross_reuses_confirm", "if (inp.pressed & SCE_CTRL_CROSS) { confirm_focus(); return; }" in up)
ok("row_tap_activates", "if(ui_tap_hit(319,y,308,19)){focus=i;confirm_focus();return;}" in up)
ok("no_focus_only_row", "if(ui_hit_rect(inp.tap_x,inp.tap_y,319,y,308,19)){focus=i;return;}" not in up)
ok("bottom_confirm_reuses", "if(ui_tap_hit(BTN_L,BTN_B,BTN_W,BTN_H)){confirm_focus();return;}" in up)
ok("menu_tap_direct", "if(hit>=0) { s_focus=hit; menu_activate(hit); }" in m)
# 其它入口场景：触摸分支保持「命中即进入」，不是只改 focus。
for path, needle in (
    ("native/src/scenes/scene_select.c", "focus=i;confirm=1;break;"),
    ("native/src/scenes/scene_modes.c", "if(tab==0 && app_enter_minigame(index)) return;"),
    ("native/src/scenes/scene_almanac.c", "ALM_IDX_PLANT_BTN_X,ALM_IDX_BTN_Y,ALM_IDX_BTN_W,ALM_IDX_BTN_H)){set_view(1);return;}"),
    ("native/src/scenes/scene_shop.c", "focus=vis[vi];shop_dave_say();activate();return;"),
    ("native/src/scenes/scene_settings.c", "focus=FOCUS_SWAP;toggle_face_swap();return;"),
    ("native/src/battle/battle.c", "if (labels[i] && ui_hit_rect(inp.tap_x, inp.tap_y, s_pause_btn_x[i], s_pause_btn_y[i],"),
):
    ok("entry_" + path.split('/')[-1], needle in read(path))
print("v378 one-tap UI: %d/%d" % (len(checks), len(checks)))
