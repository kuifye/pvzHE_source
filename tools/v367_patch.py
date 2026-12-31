#!/usr/bin/env python3
"""v367 补丁：把 UI 壳 RAM 常驻层接进启动链。

只做定点替换/插入，每处都断言锚点命中一次，锚点漂移就直接失败，
不会静默写坏文件。保留每份文件原有的换行风格（CRLF 的文件写回 CRLF）。
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read_lines(rel):
    path = os.path.join(ROOT, rel)
    text = open(path, "rb").read().decode("utf-8")
    return path, ("\r\n" in text), text.split("\n")


def write_lines(path, crlf, lines):
    text = "\n".join(lines)
    if crlf:
        text = text.replace("\r\n", "\n").replace("\n", "\r\n")
    with open(path, "wb") as f:
        f.write(text.encode("utf-8"))


def block(payload, crlf):
    out = payload.split("\n")
    if crlf:
        out = [p + "\r" for p in out]
    return out


def apply(rel, edits):
    path, crlf, lines = read_lines(rel)
    for kind, anchor, payload in edits:
        hits = [i for i, line in enumerate(lines) if anchor in line]
        if len(hits) != 1:
            raise SystemExit("FAIL %s: anchor %r matched %d times" % (rel, anchor, len(hits)))
        i = hits[0]
        body = block(payload, crlf)
        if kind == "after":
            lines[i + 1:i + 1] = body
        elif kind == "before":
            lines[i:i] = body
        elif kind == "replace":
            lines[i:i + 1] = body
        else:
            raise SystemExit("bad kind " + kind)
    write_lines(path, crlf, lines)
    print("patched", rel)


# ---------------------------------------------------------------- asset_path.c
# 清单内的 UI 壳先问 RAM 副本；命中就不再读 ux0、不再 inflate。
apply("native/src/rendering/asset_path.c", [
    ("after", '#include "asset_diagnostics.h"', '#include "ui_shell_cache.h"'),
    ("after", "static vita2d_texture *asset_load_png_impl(const char *path,AssetLoadSample *sample){",
     ''' /* v367：清单内的 UI 壳在启动加载阶段就解好像素存进 RAM，这里命中只需
  * create_texture + memcpy 上传。没命中（不在清单 / 预算或空闲 RAM 让它
  * 退场）就照旧走下面的文件解码，所以装不完也不会坏。 */
 {
  vita2d_texture *ram=ui_shell_restore(path);
  if(ram){
   asset_diag_source(sample,"ui_shell_ram");
   asset_diag_read_done(sample,asset_diag_now(sample));
   return ram;
  }
 }'''),
])

# ------------------------------------------------------------- png_workset.inc
# decoded_page_cache 的淘汰优先级：数字越小越先被挤掉。UI 壳是启动阶段刻意
# 预热的，必须在 dynamic 打开和关闭两种策略下都不被动画页挤走，所以放在
# 策略短路之前 —— 这是对 LRU A/B 基线唯一的例外，且只影响 "ui:" 新命名空间。
apply("native/src/animation/png_workset.inc", [
    ("after", "static int ws_priority_for(const char *key,int dynamic,int warm){",
     ''' /* v367：UI 壳的 RAM 副本（ui_shell_cache）不是投机缓存，是启动阶段的
  * 预载目标 —— 被挤掉就等于把卡顿还给玩家。放在 dynamic 短路之前，
  * 两种策略下都保持最高保留级。 */
 if(!strncmp(key,"ui:",3))return 4;'''),
])

# ----------------------------------------------------------------- CMakeLists
apply("native/CMakeLists.txt", [
    ("after", "    src/rendering/asset_path.c", "    src/rendering/ui_shell_cache.c"),
])

# ---------------------------------------------------------------------- main.c
apply("native/src/main.c", [
    ("after", '#include "texture_memory.h"', '#include "ui_shell_cache.h"'),
    ("replace",
     "enum { BOOT_PRE_RENDER = 0, BOOT_PRE_ZSPRITE, BOOT_PRE_APP, BOOT_PRE_AUDIO, BOOT_PRE_DONE };",
     "enum { BOOT_PRE_RENDER = 0, BOOT_PRE_ZSPRITE, BOOT_PRE_APP, BOOT_PRE_AUDIO,\n"
     "       BOOT_PRE_UI_SHELL, BOOT_PRE_DONE };"),
    ("before", "\t\tdefault:", '''\t\t/* v367：UI 壳进 RAM。这一步之后，主菜单 / 图鉴 / 商店 / 禅境 / 成就 /
\t\t * 档案 / 奖品页的固定图都不再当场解 PNG —— 进场景只做上传。
\t\t *
\t\t * 排在这里而不是 LOGO 段：LOGO 只有两个全亮窗口（合计不到 1 秒），
\t\t * 119 张装不下；标题页加载条本来就在显示「正在加载」，让进度条封顶
\t\t * 96% 等一会儿，比在 LOGO 里掉帧诚实。
\t\t *
\t\t * 单张解码不可中断，所以这里按张推进：一张一返回，由调用方的时间片
\t\t * 决定这一帧还要不要继续。 */
\t\tcase BOOT_PRE_UI_SHELL: {
\t\t\tif (!ui_shell_preload_step()) {
\t\t\t\tui_shell_log_summary();
\t\t\t\t++s_preload_stage;
\t\t\t\treturn;
\t\t\t}
\t\t\tif (sceKernelGetProcessTimeWide() - start >= slice_us) return;
\t\t\tbreak;
\t\t}'''),
    ("after", "    render_init_begin();", "    ui_shell_preload_begin();"),
    ("replace", "    unsigned ui_prewarm_turn = 0;", ""),
])

# 主循环里那段三路轮转整体换掉（区间替换，单独处理）。
path, crlf, lines = read_lines("native/src/main.c")
start = [i for i, l in enumerate(lines) if l.strip() == "int ui_prewarm_loaded = 0;"]
end = [i for i, l in enumerate(lines) if "fixed_prepare_us=update_asset_us+" in l]
if len(start) != 1 or len(end) != 1 or end[0] <= start[0]:
    raise SystemExit("FAIL main.c: prewarm block anchors (%d,%d)" % (len(start), len(end)))
new_block = block('''        int ui_prewarm_loaded = 0;
        /* v367：商店 / 图鉴不再在菜单里盲轮转预热。
         * 它们的固定 UI 已经在启动阶段解进 RAM（ui_shell_cache.c），进场景
         * 只是上传。这里只剩「冒险目标关」的战斗美术：背景与僵尸预览页是
         * 关卡数据相关的动态资源，进不了 UI 壳清单，只能点冒险之后装 ——
         * 而那段正好有 4.5 秒手部动画在等。 */
        int warm_hand = app.scene == SCENE_MENU && menu_adventure_hand_held();
        int warm_adventure = app.scene == SCENE_MENU && menu_can_prewarm();
        if ((warm_adventure || warm_hand) && !boot_active() && now >= next_ui_prewarm &&
            !png_sprite_cache_pending_requests() && (warm_hand || quiet_ok) &&
            sceKernelGetProcessTimeWide() - work_start < 3000ULL) {
            uint64_t warm_started = sceKernelGetProcessTimeWide();
            ui_prewarm_loaded = menu_prewarm_adventure();
            uint64_t warm_finished = sceKernelGetProcessTimeWide();
            /* v366：冷却时间跟「这一步实际花了多久」成正比，不再只有两档。
             * 一张整屏背景 60ms 就换来 400ms 静默，避免「50ms 一次、连打
             * 三下」——那种节奏在菜单里就是一串可感的顿挫。 */
            uint64_t spent = warm_finished - warm_started;
            uint64_t cooldown = spent > 5000ULL ? spent * 6ULL : 50000ULL;
            if (cooldown > 800000ULL) cooldown = 800000ULL;
            next_ui_prewarm = warm_finished + cooldown;
        }
''', crlf)
lines[start[0]:end[0]] = new_block
write_lines(path, crlf, lines)
print("patched native/src/main.c (prewarm block)")
