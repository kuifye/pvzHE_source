# -*- coding: utf-8 -*-
"""v376 专项检查：#107~#111 全部落地点。"""
import os, sys

ROOT = "/mnt/nas/project/pvzHE_psv/"
ok = 0
fail = 0

def chk(name, cond):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print("FAIL:", name)

def rd(rel):
    return open(ROOT + rel, encoding="utf-8").read()

pva = rd("native/src/animation/plant_visual_action.c")
ps = rd("native/src/animation/plant_sprite.c")
cache_h = rd("native/src/animation/png_sprite_cache.h")
main_c = rd("native/src/main.c")
menu = rd("native/src/scenes/scene_menu.c")
bi = rd("native/src/battle/battle_input.c")
inp_h = rd("native/src/platform/input.h")
inp_c = rd("native/src/platform/input.c")
pc_inp = rd("native/pc/perf/platform/pc_input.c")
as_h = rd("native/src/audio/audio_settings.h")
as_c = rd("native/src/audio/audio_settings.c")
st = rd("native/src/scenes/scene_settings.c")

# #107 豌豆向日葵攻击结束不再闪回待机首帧
chk("#107 无 profile 分支不归零 idle_time",
    "if (!p) { s->kind=0; s->elapsed=0; return; }" in pva)
chk("#107 动作结束不再把 idle_time 归零",
    "*idle_time = 0" not in pva and "*idle_time=0" not in pva)
chk("#107 豌豆向日葵 Fire 在第 18 帧收尾",
    'int sfp_fire = s->kind == PLANT_VISUAL_FIRE && !strcmp(name, "PlantSunflowerPea");' in pva and
    "float frames = sfp_fire ? 18.0f : (float)p->frames;" in pva)
chk("#107 豌豆向日葵待机衔接到 Idle 第 17 帧",
    "*idle_time = 17.0f / (12.0f * plant_anim_idle_scale(name));" in pva)
chk("#107 FireSnowPea 衔接点保留",
    'if (s->kind == PLANT_VISUAL_FIRE && !strcmp(name, "PlantFireSnowPea") && idle_time)' in pva)
chk("#107 24fps 动作也预取下一页",
    "if (clip.fps >= 24.0f && action_frame + 4 < action_profile->frames)" in ps)

# #108 战斗动画预算（198 -> 238 -> 268，v390 再 +30）
chk("#108 页缓存上限 268 MiB（v390）",
    "#define PNG_SPRITE_BUDGET_MAX_BYTES (268ULL * 1024 * 1024)" in cache_h)
chk("#108 cache_gpu_mb.txt 允许 268",
    "configured==268u" in main_c)

# #109 主菜单触摸一下进入（方向导航挪到 tap 之后）
i_tap = menu.find("if(inp.tap) {")
i_nav = menu.find("if(mx||my) { menu_nav_move(mx,my); return; }")
i_act = menu.find("if(hit>=0) { s_focus=hit; menu_activate(hit); }")
chk("#109 触摸处理在方向导航之前", i_tap > 0 and i_nav > i_act > i_tap)
chk("#109 手柄仍需选中后 × 确认",
    "if(inp.pressed&SCE_CTRL_CROSS) { if(s_focus>=0) { menu_activate(s_focus); return; } }" in menu)

# #110 通关奖励卡确认键拾取（复用 accept 分支）
chk("#110 cross 走同一 accept 分支",
    "if(frame->pressed & services->buttons->cross) accept=1;" in bi)
chk("#110 点击卡片分支仍在",
    "if(frame->tap && frame->tap_x>=v->spawn_x-VICTORY_REWARD_W*0.5f &&" in bi)

# #111 设置「交换 A、B 键」
chk("#111 输入层接口声明", "void input_set_face_swap(int enabled);" in inp_h)
chk("#111 Vita 输入层对调 held/pressed/released",
    "inp.held = face_swap_mask(inp.held);" in inp_c and
    "inp.pressed = face_swap_mask(inp.pressed);" in inp_c and
    "inp.released = face_swap_mask(inp.released);" in inp_c)
chk("#111 PC 输入层同样对调", "if (s_face_swap) mask = face_swap_mask(mask);" in pc_inp)
chk("#111 设置接口声明",
    "int audio_settings_face_swap(void);" in as_h and
    "void audio_settings_set_face_swap(int enabled);" in as_h)
chk("#111 持久化 bit18 写入",
    "((difficulty^1)<<16)|(face_swap<<18)" in as_c)
chk("#111 持久化校验掩码放行 bit18",
    "!(r.volumes&0xfff80000u)" in as_c and "face_swap=(r.volumes>>18)&1;" in as_c)
chk("#111 apply 同步到输入层",
    "input_set_face_swap(face_swap);" in as_c.split("static void apply(void)")[1].split("}")[0])
chk("#111 设置界面新增 FOCUS_SWAP",
    "FOCUS_DIFFICULTY, FOCUS_SWAP, FOCUS_BACK, FOCUS_COUNT" in st)
chk("#111 设置界面切换与落盘",
    "static void toggle_face_swap(void)" in st and
    'text(331,313,18,"交换 A、B 键",swap_color);' in st and
    "if(ui_hit_rect(inp.tap_x,inp.tap_y,324,312,300,24)){focus=FOCUS_SWAP;toggle_face_swap();return;}" in st)

print("v376 batch: %d/%d" % (ok, fail))
sys.exit(1 if fail else 0)
