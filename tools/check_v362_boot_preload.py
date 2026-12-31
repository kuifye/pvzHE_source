#!/usr/bin/env python3
"""v362 启动预加载 / LOGO 时长 校验

用户需求（2026-12-14）：
  1. 预加载提前到两个 LOGO 出现的时候，而不是等 LOGO 放完再开始；
  2. 授权页与宝开 LOGO 各延长 1 秒显示时间。

本脚本做两层校验：
  A. 静态：时序契约（LOGO 时长、加载在 start_drawing 之前、阶段顺序、
     进度映射、缓存预算先于 init、app_goto 在预加载之后）；
  B. 动态：把 render.c 里真实的 render_init_begin / render_init_step
     连同 load_sprite 一起抽出来，用桩替换 vita2d 资产接口后编译运行，
     验证游标语义 —— 单调推进、跳过 deferred、幂等、不重复 acquire。

用法：python3 tools/check_v362_boot_preload.py
退出码 0 = 全过。
"""
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAIN_C = os.path.join(ROOT, "native", "src", "main.c")
RENDER_C = os.path.join(ROOT, "native", "src", "rendering", "render.c")
RENDER_H = os.path.join(ROOT, "native", "src", "rendering", "render.h")
BOOT_C = os.path.join(ROOT, "native", "src", "scenes", "scene_boot.c")

_passed = 0
_failed = []


def _ok(tag, cond, detail=""):
    global _passed
    if cond:
        _passed += 1
    else:
        _failed.append("%s %s" % (tag, detail))


def read(path):
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        return f.read()


def body_of(src, signature):
    """返回包含 signature 的函数体文本（大括号配对）。找不到返回 ''。"""
    i = src.find(signature)
    if i < 0:
        return ""
    j = src.find("{", i)
    if j < 0:
        return ""
    depth = 0
    k = j
    while k < len(src):
        if src[k] == "{":
            depth += 1
        elif src[k] == "}":
            depth -= 1
            if depth == 0:
                return src[j:k + 1]
        k += 1
    return ""


# ---------------------------------------------------------------- 静态：LOGO 时长
boot = read(BOOT_C)


def define_float(src, name):
    m = re.search(r"#define\s+%s\s+([0-9.]+)f" % re.escape(name), src)
    return float(m.group(1)) if m else None


fade_in = define_float(boot, "BOOT_FADE_IN")
hold = define_float(boot, "BOOT_HOLD")
fade_out = define_float(boot, "BOOT_FADE_OUT")
_ok("boot.hold", hold == 1.3, "BOOT_HOLD=%r 期望 1.30f（v362 各页 2s，v364 再收 0.2s → 1.8s）" % (hold,))
_ok("boot.slide_sec",
    fade_in is not None and hold is not None and fade_out is not None
    and abs((fade_in + hold + fade_out) - 1.8) < 1e-6,
    "fade_in+hold+fade_out 应为 1.80s，实际 %r" % (
        None if None in (fade_in, hold, fade_out) else fade_in + hold + fade_out,))
_ok("boot.fade_unchanged", fade_in == 0.25 and fade_out == 0.25,
    "淡入淡出节奏应保持 0.25s，实际 %r/%r" % (fade_in, fade_out))

# ---------------------------------------------------------------- 静态：main.c 时序
main = read(MAIN_C)

intro_idx = main.find("while (!boot_title_ready())")
_ok("main.intro_loop", intro_idx > 0, "找不到 LOGO 播放循环")

if intro_idx > 0:
    # 该循环体到下一个顶格 '}' 截止
    end = main.find("\n    }\n", intro_idx)
    loop = main[intro_idx:end if end > 0 else intro_idx + 4000]
    slice_at = loop.find("boot_preload_slice(")
    draw_at = loop.find("vita2d_start_drawing()")
    _ok("main.slice_in_intro", slice_at > 0, "LOGO 循环里没有 boot_preload_slice")
    _ok("main.slice_before_draw",
        slice_at > 0 and draw_at > 0 and slice_at < draw_at,
        "时间片必须在 vita2d_start_drawing() 之前（纹理创建不能与绘制帧交错）")
    # v365「LOGO 不卡优先」：装载只在全亮段做，淡入淡出一张都不装
    _ok("main.slice_only_in_window",
        "if (boot_static_window())" in loop and "if (slice_us) boot_preload_slice(slice_us, 1);" in loop,
        "LOGO 循环必须在 boot_static_window() 为真时才切时间片（淡入淡出一张都不装）")
    _ok("main.slice_remaining",
        "boot_static_window_remaining()" in loop,
        "时间片必须用全亮段剩余时长来算（否则最后一张会拖进淡出段）")
    _ok("main.slice_tail_margin",
        "render_init_heavy_pending() ? 300000ULL : 80000ULL" in loop,
        "全亮段末尾必须留余量：重图集未装留 300ms，只剩轻量项留 80ms")
    _ok("main.slice_cap",
        "16000ULL" in loop,
        "单帧时间片必须封顶（进程不能整秒僵住，淡出计时靠墙钟推进）")
    _ok("main.slice_blocked_yields",
        "RENDER_INIT_BLOCKED) return;" in main,
        "BLOCKED 必须整帧让出（否则只剩重图集时会在时间片里空转）")
    _ok("main.tail_allows_heavy",
        "boot_preload_slice(20000ULL, 1)" in main,
        "收尾循环必须无条件放行重图集（该处 s_t 不推进，判窗口会死等）")
_ok("main.worst_item_logged",
    "worst_item_ms" in main and "s_preload_worst_us" in main,
    "boot.log 必须记单张最长解码耗时（掉帧上限，也是预算调参依据）")

# v365：每个阶段独占一次 slice，禁止同帧连做（会把几段耗时叠成一个尖峰）
slice_body = body_of(main, "static void boot_preload_slice(")
stage_incs = [m for m in re.finditer(r"\+\+s_preload_stage;", slice_body)]
_ok("main.stages_one_per_slice",
    len(stage_incs) == 5
    and all("return" in slice_body[m.end():m.end() + 24] for m in stage_incs),
    "每个阶段推进后必须立刻 return（同帧连做 render/zsprite/app/audio 会叠成尖峰）")

_ok("main.begin_before_intro",
    0 < main.find("render_init_begin()") < intro_idx,
    "render_init_begin() 应在 LOGO 循环之前")
_ok("main.no_old_progress_hook",
    "boot_render_progress" not in main,
    "旧的 boot_render_progress 应已删除（否则进度会被 logo 覆盖）")

# 阶段顺序：render → zsprite → app → audio
enum_m = re.search(r"enum\s*\{([^}]*BOOT_PRE_DONE[^}]*)\}", main)
if enum_m:
    names = re.findall(r"BOOT_PRE_[A-Z_]+", enum_m.group(1))
    _ok("main.stage_order",
        names == ["BOOT_PRE_RENDER", "BOOT_PRE_ZSPRITE", "BOOT_PRE_APP",
                  "BOOT_PRE_AUDIO", "BOOT_PRE_UI_SHELL", "BOOT_PRE_DONE"],
        "阶段顺序应与原启动顺序一致，实际 %r" % (names,))
else:
    _ok("main.stage_order", False, "找不到 BOOT_PRE_* 枚举")

# 缓存预算必须在 render_init_begin 之前（原顺序是 set_budget 先于 init）
budget_at = main.find("png_sprite_cache_set_budget(")
_ok("main.budget_before_begin",
    0 < budget_at < main.find("render_init_begin()"),
    "png_sprite_cache_set_budget() 应在 render_init_begin() 之前")

# 预加载收尾（含 v364 的加载条演出）必须在 app_goto 之前
done_loop = main.find("boot_sweep_start = sceKernelGetProcessTimeWide();")
goto_at = main.find("app_goto(SCENE_MENU)")
_ok("main.preload_before_goto",
    done_loop > 0 and goto_at > done_loop,
    "app_goto 必须在预加载收尾之后（否则菜单用到未初始化的 app）")

# v364：加载条改成从 0 走满的时间驱动演出，真实进度只当闸门（不再是分段映射）
_ok("main.no_dead_progress_fn",
    "boot_preload_progress" not in main,
    "分段映射的 boot_preload_progress 应已删除（否则两套进度会打架）")
sweep_m = re.search(r"#define\s+BOOT_SWEEP_US\s+(\d+)ULL", main)
_ok("main.sweep_duration",
    bool(sweep_m) and int(sweep_m.group(1)) >= 1000000,
    "加载条演出时长应显式定义且不少于 1s，实际 %r" % (sweep_m.group(1) if sweep_m else None,))
_ok("main.sweep_starts_at_zero",
    "boot_loading_draw(0.0f, 1)" in main,
    "进入标题页的第一帧必须画 0%，否则会「一出现就快满」")
_ok("main.sweep_time_driven",
    "sceKernelGetProcessTimeWide() - boot_sweep_start" in main,
    "演出必须墙面时钟驱动，不能接真实装载进度")
_ok("main.sweep_cap_honest",
    "boot_preload_done() ? 1.0f : 0.96f" in main,
    "没装完时必须封顶 96%（演出可以跑完，但不能谎称 100%）")
_ok("main.sweep_loop_waits_both",
    "while (!boot_preload_done() || boot_sweep_progress() < 1.0f)" in main,
    "演出与真实装载必须都完成才放行")
_ok("main.sweep_yields",
    "sceKernelDelayThread(" in main,
    "只剩演出时必须让出 CPU（否则在 25ms 重绘间隔里空转）")
_ok("main.sweep_redraws_each_frame",
    "boot_loading_draw(boot_sweep_progress(), 1)" in main,
    "演出必须逐帧重画（force=1）；25 ms 节流会让匀速滚动看出台阶")

# ---------------------------------------------------------------- 静态：render.c 契约
render = read(RENDER_C)
begin_body = body_of(render, "void render_init_begin(void)")
step_body = body_of(render, "int render_init_step_ex(")
wrap_body = body_of(render, "int render_init_step(int")
sync_body = body_of(render, "void render_init_with_progress(")

_ok("render.begin_exists", bool(begin_body), "找不到 render_init_begin")
_ok("render.begin_idempotent",
    "s_init_cursor >= 0" in begin_body and "return" in begin_body,
    "begin 必须幂等（重复调用不能重置游标）")
_ok("render.begin_frames_all",
    "DEFS[i].frames" in begin_body,
    "begin 必须对所有 i 设 frames（延迟项也要有帧数）")
_ok("render.begin_resets_heavy",
    all(s in begin_body for s in ("s_init_heavy = 0", "s_init_light_done = 0",
                                 "s_init_heavy_done = 0")),
    "begin 必须同时重置重图集通道的游标与计数")

_ok("render.step_exists", bool(step_body), "找不到 render_init_step_ex")
_ok("render.step_min_one",
    "max_items < 1" in step_body,
    "step 必须把 max_items 兜到 1，否则超大单图会让循环原地踏步")
_ok("render.step_skip_deferred",
    "render_sprite_is_background" in step_body and "render_sprite_is_beghouled" in step_body,
    "step 必须跳过背景/宝石迷阵那几张（留给 render_prepare_deferred）")
_ok("render.step_returns_done",
    "return render_init_finished() ? RENDER_INIT_DONE" in step_body
    and "if (s_init_cursor < S_COUNT) return RENDER_INIT_MORE;" in step_body,
    "step 返回值必须表示『已全部完成』，且轻量通道没跑完时先报 MORE")

# v363 重图集通道
heavy_m = re.search(r"static const int HEAVY_SPRITES\[\]\s*=\s*\{([^}]*)\}", render)
_ok("render.heavy_list_exists", bool(heavy_m), "找不到 HEAVY_SPRITES 清单")
if heavy_m:
    heavy_ids = [x.strip() for x in heavy_m.group(1).split(",") if x.strip()]
    _ok("render.heavy_has_atlas", "S_PLANTS_ATLAS" in heavy_ids,
        "植物图集 1440x1728 必须在重图集清单里，实际 %r" % (heavy_ids,))
    _ok("render.heavy_no_dup", len(heavy_ids) == len(set(heavy_ids)),
        "重图集清单有重复项 %r" % (heavy_ids,))
_ok("render.step_skip_heavy_in_light_pass",
    "render_init_is_heavy(i)" in step_body
    and step_body.find("render_init_is_heavy(i)") < step_body.find("load_sprite(i)"),
    "轻量通道必须先剔除重图集，再 decide 是否 load_sprite")
_ok("render.step_heavy_not_counted_as_done",
    "continue" in step_body,
    "跳过的重图集必须 continue（不能计进度、不能占预算）")
_ok("render.step_blocked_before_heavy",
    "RENDER_INIT_BLOCKED" in step_body
    and "allow_heavy" in step_body
    and step_body.find("RENDER_INIT_BLOCKED") < step_body.find("HEAVY_SPRITES[s_init_heavy"),
    "allow_heavy 的 BLOCKED 判定必须在重图集装载循环之前")
_ok("render.wrapper_keeps_compat",
    "render_init_step_ex(max_items, progress, 1)" in wrap_body,
    "render_init_step 必须转发 step_ex(..., 1)（同步路径不受窗口约束）")
_ok("render.sync_waits_done",
    "RENDER_INIT_DONE" in sync_body,
    "render_init_with_progress 必须循环到 DONE，不能被 BLOCKED 提前放走")

header = read(RENDER_H)
_ok("render.header_api",
    all(s in header for s in ("render_init_begin", "render_init_step",
                              "render_init_step_ex", "RENDER_INIT_BLOCKED",
                              "render_init_done_count", "render_init_total")),
    "render.h 缺分片加载声明")

# ---------------------------------------------------------------- 静态：画面静止窗口
_ok("boot.static_window_decl", "boot_static_window" in read(
    os.path.join(ROOT, "native", "src", "scenes", "scene.h")),
    "scene.h 缺 boot_static_window() 声明")
win_body = body_of(boot, "int boot_static_window(void)")
_ok("boot.static_window_body",
    "BOOT_FADE_IN" in win_body and "BOOT_HOLD" in win_body
    and "BOOT_LICENSE" in win_body and "BOOT_LOGO" in win_body,
    "窗口应 = [BOOT_FADE_IN, BOOT_FADE_IN+BOOT_HOLD)，且只对两页过场生效")

# v365：全亮段剩余时长（时间片末尾留余量的依据）
_ok("boot.remaining_decl", "boot_static_window_remaining" in read(
    os.path.join(ROOT, "native", "src", "scenes", "scene.h")),
    "scene.h 缺 boot_static_window_remaining() 声明")
rem_body = body_of(boot, "float boot_static_window_remaining(void)")
_ok("boot.remaining_body",
    "BOOT_FADE_IN" in rem_body and "BOOT_HOLD" in rem_body and "s_t" in rem_body,
    "剩余时长必须是 (FADE_IN+HOLD)-s_t，且不在窗口内返回 0")
_ok("render.heavy_pending",
    "render_init_heavy_pending" in read(os.path.join(ROOT, "native", "src", "rendering", "render.c"))
    and "render_init_heavy_pending" in read(os.path.join(ROOT, "native", "src", "rendering", "render.h")),
    "render.h/.c 缺 render_init_heavy_pending()（留余量要靠它判）")

# ---------------------------------------------------------------- 动态：抽真实函数体跑一遍
def extract(src, signature, prefix=""):
    i = src.find(signature)
    if i < 0:
        return ""
    j = src.find("{", i)
    depth = 0
    k = j
    while k < len(src):
        if src[k] == "{":
            depth += 1
        elif src[k] == "}":
            depth -= 1
            if depth == 0:
                return src[i:k + 1]
        k += 1
    return ""


harness = r'''
#include <stdio.h>

#define S_COUNT 8
#define SHARED_TEXTURE_COLOR 0
/* v363：探针里把第 3 项当作「重图集」（非 deferred、非背景），
 * 这里手写一份与 render.c 同形的清单，静态检查另钉 render.c 的真实内容。 */
#define S_PLANTS_ATLAS 3
#define HEAVY_SPRITE_COUNT 1
static const int HEAVY_SPRITES[HEAVY_SPRITE_COUNT] = { S_PLANTS_ATLAS };
/* render.h 的返回值枚举 */
enum { RENDER_INIT_MORE = 0, RENDER_INIT_DONE = 1, RENDER_INIT_BLOCKED = 2 };

typedef struct { void *tex; int w, h; int frames; } Sprite;
typedef void vita2d_texture;
typedef void vita2d_font;
typedef struct { const char *path; int frames; } SpriteDef;

static Sprite g_spr[S_COUNT];
static const SpriteDef DEFS[S_COUNT] = {
    {"a.png", 1}, {"b.png", 1}, {"bg.png", 1}, {"c.png", 3},
    {"d.png", 1}, {"e.png", 1}, {"f.png", 1}, {"g.png", 2}
};
static void *g_font, *g_impact_font;
static int g_loads, g_font_loads;

static void *asset_load_font(const char *p) { (void)p; ++g_font_loads; return (void *)1; }
static void *shared_texture_acquire(const char *p, int v) {
    (void)v; if (!p || !*p) return NULL; ++g_loads; return (void *)1;
}
static int vita2d_texture_get_width(void *t) { (void)t; return 10; }
static int vita2d_texture_get_height(void *t) { (void)t; return 20; }
static int render_sprite_is_background(int id) { return id == 2; }
static int render_sprite_is_beghouled(int id) { return id == 5; }
static int render_sprite_is_deferred(int id) {
    return render_sprite_is_background(id) || render_sprite_is_beghouled(id);
}
/* render.c 里在函数外定义的游标/计数，一并带进来 */
static int s_init_cursor = -1;
static int s_init_heavy;
static int s_init_light_done;
static int s_init_heavy_done;

/* ---- 以下函数体从 render.c 原样抽取 ---- */
__LOAD_SPRITE__
__IS_HEAVY__
__BEGIN__
__TOTAL__
__DONE_COUNT__
__FINISHED__
__STEP_EX__
__STEP__
/* ---- 抽取结束 ---- */

static int g_cb_last, g_cb_count, g_cb_monotonic;
static void cb(int done, int total) {
    (void)total;
    if (done <= g_cb_last) g_cb_monotonic = 0;
    g_cb_last = done; ++g_cb_count;
}

static int fails;
static void chk(int cond, const char *what) {
    if (!cond) { printf("FAIL %s\n", what); ++fails; }
}

int main(void) {
    g_cb_monotonic = 1;
    /* 1. begin 计数归零、字体只装一次 */
    render_init_begin();
    chk(render_init_done_count() == 0, "begin 后 done_count 应为 0");
    chk(render_init_total() == S_COUNT, "total 应等于 S_COUNT");
    chk(render_init_finished() == 0, "begin 后不应 finished");
    chk(g_font_loads == 2, "begin 应装两套字体");
    /* 2. begin 幂等 */
    render_init_begin();
    chk(render_init_done_count() == 0, "重复 begin 不能推进游标");
    chk(g_font_loads == 2, "重复 begin 不能重复装字体");

    /* 3. step_ex(1) 单调推进 */
    chk(render_init_step_ex(1, cb, 0) == RENDER_INIT_MORE, "8 项时 step(1) 不应完成");
    chk(render_init_done_count() == 1, "step(1) 应只推进 1 项");
    chk(g_loads == 1, "第 0 项应加载");

    /* 4. 第 2 项是 background：推进但不加载、w/h 保持 0 */
    chk(render_init_step_ex(2, cb, 0) == RENDER_INIT_MORE, "step(2) 后仍不应完成");
    chk(render_init_done_count() == 3, "step(2) 应推进到 3");
    chk(g_loads == 2, "background 项不应发起加载");
    chk(g_spr[2].tex == NULL && g_spr[2].w == 0 && g_spr[2].h == 0,
        "deferred 项 w/h 应保持 0");
    chk(g_spr[1].w == 10 && g_spr[1].h == 20, "普通项应拿到真实尺寸");

    /* 5. 轻量通道跑完：重图集被跳过，通道报告 BLOCKED */
    chk(render_init_step_ex(99, cb, 0) == RENDER_INIT_BLOCKED,
        "只剩重图集且未获窗口时应返回 BLOCKED");
    chk(render_init_done_count() == S_COUNT - HEAVY_SPRITE_COUNT,
        "重图集未装时进度不能算满");
    chk(g_loads == S_COUNT - 2 - HEAVY_SPRITE_COUNT,
        "轻量通道只应加载非 deferred 且非重图集的项");
    chk(g_spr[S_PLANTS_ATLAS].tex == NULL && g_spr[S_PLANTS_ATLAS].w == 0,
        "未获窗口前重图集不能装（w/h 保持 0）");
    chk(render_init_finished() == 0, "重图集未装不能报告 finished");

    /* 6. BLOCKED 期间再调用：不加载、不推进 —— main.c 靠这个整帧让出不空转 */
    int loads_before = g_loads, done_before = render_init_done_count();
    chk(render_init_step_ex(1, cb, 0) == RENDER_INIT_BLOCKED, "BLOCKED 应可重复返回");
    chk(g_loads == loads_before && render_init_done_count() == done_before,
        "BLOCKED 期间不能有副作用");

    /* 7. 获准（静止窗口）后装重图集并收尾 */
    chk(render_init_step_ex(1, cb, 1) == RENDER_INIT_DONE, "获准后应报告完成");
    chk(render_init_done_count() == S_COUNT, "进度应收敛到 S_COUNT");
    chk(render_init_finished() == 1, "finished 应为真");
    chk(g_spr[S_PLANTS_ATLAS].w == 10, "重图集应拿到真实尺寸");
    chk(g_loads == S_COUNT - 2, "总共只应加载非 deferred 的 6 项");

    /* 8. 完成后再次 step：幂等，不再 acquire */
    loads_before = g_loads;
    chk(render_init_step_ex(1, cb, 1) == RENDER_INIT_DONE, "已完成后再 step 仍应返回完成");
    chk(render_init_step(1, cb) == RENDER_INIT_DONE, "render_init_step 包装也应报告完成");
    chk(g_loads == loads_before, "已完成后再 step 不能重复 acquire（引用计数会涨）");

    /* 9. 回调单调、次数等于项数（重图集只报一次真实增量） */
    chk(g_cb_monotonic == 1, "progress 回调的 done 必须单调递增");
    chk(g_cb_count == S_COUNT, "progress 回调应每项一次");

    printf("RESULT fails=%d loads=%d cb=%d\n", fails, g_loads, g_cb_count);
    return fails ? 1 : 0;
}
'''

if not (begin_body and step_body):
    _ok("dyn.build", False, "抽取函数体失败，无法做动态校验")
else:
    src = harness
    src = src.replace("__LOAD_SPRITE__", extract(render, "static void load_sprite(int id)"))
    src = src.replace("__IS_HEAVY__", extract(render, "static int render_init_is_heavy(int id)"))
    src = src.replace("__BEGIN__", extract(render, "void render_init_begin(void)"))
    src = src.replace("__TOTAL__", extract(render, "int render_init_total(void)"))
    src = src.replace("__DONE_COUNT__", extract(render, "int render_init_done_count(void)"))
    src = src.replace("__FINISHED__", extract(render, "int render_init_finished(void)"))
    src = src.replace("__STEP_EX__", extract(render, "int render_init_step_ex("))
    # 包装函数按签名精确取，避免被 step_ex 抢到
    src = src.replace("__STEP__", extract(render, "int render_init_step(int max_items"))
    _ok("dyn.extract_all", "__" not in src, "函数体抽取失败，探针里仍残留占位符")

    with tempfile.TemporaryDirectory() as td:
        cpath = os.path.join(td, "probe.c")
        bpath = os.path.join(td, "probe")
        with open(cpath, "w", encoding="utf-8") as f:
            f.write(src)
        cc = subprocess.run(["gcc", "-O0", "-std=gnu11", "-o", bpath, cpath],
                            capture_output=True, text=True)
        if cc.returncode != 0:
            _ok("dyn.compile", False, "探针编译失败: " + cc.stderr.strip()[:400])
        else:
            _ok("dyn.compile", True)
            run = subprocess.run([bpath], capture_output=True, text=True)
            out = run.stdout.strip()
            _ok("dyn.run", run.returncode == 0,
                "探针失败:\n" + out + ("\n" + run.stderr.strip() if run.stderr.strip() else ""))
            if run.returncode == 0:
                m = re.search(r"RESULT fails=(\d+) loads=(\d+) cb=(\d+)", out)
                _ok("dyn.result", bool(m), "探针输出缺少 RESULT")
                if m:
                    _ok("dyn.loads", int(m.group(2)) == 6, "加载次数应为 6，实际 %s" % m.group(2))
                    _ok("dyn.callbacks", int(m.group(3)) == 8, "回调次数应为 8，实际 %s" % m.group(3))

# ---------------------------------------------------------------- 汇总
if _failed:
    print("v362 boot preload: %d passed / %d failed" % (_passed, len(_failed)))
    for f in _failed:
        print("  FAIL " + f)
    sys.exit(1)
print("v362 boot preload: %d passed / 0 failed" % _passed)
sys.exit(0)
