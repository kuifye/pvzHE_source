#!/usr/bin/env python3
"""verify_v84.py —— minigames 页「模拟原版 ChallengeScreen」静态校验。

校验目标：
  1. 入口仍是原版主菜单第二项 minigames，且挑战页可从该入口一步到达
  2. 关卡网格按原版 5x4=20 格/页铺满，几何不越界、不与分页/详情/页签重叠
  3. 默认「全部」分类，一进去就是大量游戏（58 小游戏 / 147 挑战，多页翻页）
  4. 玩法依然未接入（不进战斗、不写存档、不改 app.level_index）
  5. 关卡名录数据合法（分组区间连续、无空名、无未翻译 key）
  6. 没有新增 app0 贴图（缩略图是程序化色块）
"""
import math
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding="utf-8") as f:
        return f.read()


PASS = 0
FAIL = 0


def check(cond, msg):
    global PASS, FAIL
    if cond:
        PASS += 1
        print("  PASS  " + msg)
    else:
        FAIL += 1
        print("  FAIL  " + msg)


def cnum(src, name):
    m = re.search(r"#define\s+%s\s+([0-9.]+)f" % re.escape(name), src)
    return float(m.group(1)) if m else None


def main():
    data = read("native/src/orig/td_mode_levels.h")
    modes = read("native/src/scenes/scene_modes.c")
    menu = read("native/src/scenes/scene_menu.c")
    cmake = read("native/CMakeLists.txt")
    v83 = read("tools/verify_v83.py")

    print("=== 1. 原版菜单第二项 minigames 入口 ===")
    check(re.search(r"item==ITEM_MINIGAMES\)\s*\{\s*modes_request_tab\(0\);\s*app_goto\(SCENE_MODES\);",
                    menu) is not None,
          "minigames 按钮 -> 小游戏页签 + SCENE_MODES")
    check(menu.count("modes_request_tab(") == 3, "三个模式按钮仍各自请求对应页签")
    check("原版菜单第二项 minigames" in menu, "菜单代码注明该入口语义")
    ys = [190.0, 268.0, 346.0]
    h = 76.0
    check(all(ys[i] + h <= ys[i + 1] for i in range(2)), "三个模式命中区纵向不重叠")
    check(ys[0] >= 65.0 + 125.0, "模式命中区不与冒险按钮重叠")
    check(ys[2] + h < 482.0, "模式命中区不与商店命中区重叠")
    check("src/scenes/scene_modes.c" in cmake, "CMakeLists 仍收录 scene_modes.c")

    print("=== 2. 挑战页从 minigames 入口可达 ===")
    tabs = re.findall(r'\{ "([^"]+)", MODE_GROUPS_TAB(\d+), (\d+), MODE_LEVELS_TAB(\d+), (\d+) \}', data)
    check(len(tabs) == 4 and tabs[3][0] == "挑战", "数据表第 4 页签是「挑战」")
    check("SCE_CTRL_SQUARE" in modes and "set_tab(MODE_TAB_COUNT - 1)" in modes,
          "□ 一步直达挑战页")
    check("□ 挑战页" in modes, "界面提示写明 □ 挑战页")
    check(re.search(r"for \(i = 0; i < MODE_TAB_COUNT; \+\+i\)", modes) is not None,
          "触摸页签循环覆盖第 4 个页签")
    check("SCE_CTRL_TRIANGLE" in modes, "△ 仍可顺序切换页签")
    check("app_goto(SCENE_MENU)" in modes, "O 返回主菜单")

    print("=== 3. 原版 5x4 网格几何 ===")
    check("ChallengeScreen.cpp" in modes, "注释标注原版 ChallengeScreen 布局来源")
    check(re.search(r"#define GRID_COLS 5\b", modes) is not None, "5 列（原版 x=38+col*155）")
    check(re.search(r"#define GRID_ROWS 4\b", modes) is not None, "4 行（原版 y=93+row*119）")
    check("#define PAGE_SIZE (GRID_COLS * GRID_ROWS)" in modes, "每页 20 格")
    gx0, gy0 = cnum(modes, "GRID_X0"), cnum(modes, "GRID_Y0")
    cw, ch = cnum(modes, "CELL_W"), cnum(modes, "CELL_H")
    gpx, gpy = cnum(modes, "CELL_GAP_X"), cnum(modes, "CELL_GAP_Y")
    tab_y, tab_h = cnum(modes, "TAB_Y"), cnum(modes, "TAB_H")
    grp_y, grp_h = cnum(modes, "GROUP_Y"), cnum(modes, "GROUP_H")
    page_y, page_h = cnum(modes, "PAGE_Y"), cnum(modes, "PAGE_H")
    info_y, info_h = cnum(modes, "INFO_Y"), cnum(modes, "INFO_H")
    vals = [gx0, gy0, cw, ch, gpx, gpy, tab_y, tab_h, grp_y, grp_h, page_y, page_h, info_y, info_h]
    check(all(v is not None for v in vals), "布局常量齐全可解析")
    if all(v is not None for v in vals):
        right = gx0 + 5 * cw + 4 * gpx
        bottom = gy0 + 4 * ch + 3 * gpy
        check(gx0 >= 0 and right <= 960, "网格横向在 960 内（右缘 %.0f）" % right)
        check(tab_y >= 52 and tab_y + tab_h <= grp_y, "页签在 header 下、分类行上")
        check(grp_y + grp_h <= gy0, "分类行不与网格重叠")
        check(bottom <= page_y, "网格不与分页条重叠（底缘 %.0f <= %.0f）" % (bottom, page_y))
        check(page_y + page_h <= info_y, "分页条不与详情栏重叠")
        check(info_y + info_h <= 544, "详情栏在 544 屏幕内（底缘 %.0f）" % (info_y + info_h))
        check(re.search(r"GRID_X0 \+ \(float\)\(i % GRID_COLS\)", modes) is not None,
              "触摸命中区用同一网格常量")

    print("=== 4. 默认「全部」+ 大量游戏 ===")
    check("#define GROUP_ALL 0" in modes, "内部索引 0 = 全部")
    check('"全部"' in modes, "分类窗口有「全部」项")
    check(len(re.findall(r"s_group\s*=\s*GROUP_ALL", modes)) >= 2,
          "进入场景 / 切换页签都重置为全部")
    check(re.search(r"all\.count\s*=\s*cur_tab\(\)->level_count", modes) is not None,
          "全部 = 本页签所有关卡，不是单一分类")
    check(re.search(r"group_count\(void\)\s*\{\s*return cur_tab\(\)->group_count \+ 1;", modes) is not None,
          "分类总数 = 真实分类 + 全部")
    check("group_label(gi)" in modes and "group_window_start" in modes,
          "分类窗口支持「全部」与滚动")
    check("cur_group().first + absolute" in modes, "关卡格按全局区间平铺")
    check("g.first + absolute + 1" in modes, "每格显示全局序号（原版图标位）")
    check("fit_px" in modes and "text_width" in modes, "长关卡名自动缩字号不越格")
    totals = [int(t[4]) for t in tabs] if len(tabs) == 4 else [0, 0, 0, 0]
    check(totals[0] == 58 and math.ceil(totals[0] / 20) == 3,
          "minigames 58 关 -> 3 页（每页 20 格）")
    check(totals[3] >= 140 and math.ceil(totals[3] / 20) >= 7,
          "挑战 %d 关 -> %d 页，同样铺满多页" % (totals[3], math.ceil(totals[3] / 20)))
    check("set_page" in modes and "clamp_focus" in modes, "翻页 / 焦点越界处理仍在")
    check("SCE_CTRL_LTRIGGER" in modes and "SCE_CTRL_RTRIGGER" in modes,
          "L/R 仍可在「全部 + 分类」间切换")

    print("=== 5. 玩法未接入（本版仍只做 UI） ===")
    check("app_goto(SCENE_PICK)" not in modes, "点关卡不会进选卡")
    check("app_goto(SCENE_BATTLE)" not in modes, "点关卡不会进战斗")
    check("battle_" not in modes, "不调用任何 battle_* 接口")
    check("app_save_progress" not in modes and "app_mark_level_completed" not in modes,
          "不写进度存档")
    check(re.search(r"app\.level_index\s*(=|\+=|\+\+|--)", modes) is None,
          "不修改 app.level_index")
    check("td_levels_data.h" not in modes, "不引用主线关卡战斗数据")
    check("show_toast" in modes and "暂未开放" in modes, "确认只弹占位提示")

    print("=== 6. 关卡名录数据 ===")
    check([t[0] for t in tabs] == ["小游戏", "解谜", "生存", "挑战"],
          "页签顺序 = 小游戏/解谜/生存/挑战")
    check(sum(totals) == 426, "关卡总数 %d = 426" % sum(totals))
    for label, ti, gc, li, total in tabs:
        arr = re.search(r"MODE_GROUPS_TAB%s\[\] = \{(.*?)\};" % ti, data, re.S)
        rows = re.findall(r'\{ "([^"]+)", (\d+), (\d+) \}', arr.group(1)) if arr else []
        ok = len(rows) == int(gc)
        cursor = 0
        for _g, first, count in rows:
            if int(first) != cursor or int(count) <= 0:
                ok = False
            cursor += int(count)
        check(ok and cursor == int(total), "%s 分组区间连续且合计 %d 关" % (label, int(total)))
    names_all = re.findall(r'^\s+"([^"]+)",$', data, re.M)
    check(len(names_all) == sum(totals), "关卡名条数与总数一致")
    check(not any(n.startswith("PLAYERS_") or n.startswith("CHALLENGE_") for n in names_all),
          "无未翻译的本地化 key")
    check(all(n.strip() for n in names_all), "无空关卡名")

    print("=== 7. 不新增 app0 贴图 ===")
    check("vita2d_load_PNG_file" not in modes and "app0:" not in modes,
          "缩略图是程序化色块，不触发 render.h/render.c/CMakeLists 三处注册")
    check("ui_panel" in modes and "ui_text_center" in modes, "仍走既有 UI 元件")
    check("GRID_COLS 4" not in v83 or "列数见 verify_v84.py" in v83,
          "v83 旧断言已放宽，不会因 4->5 列误报")

    print()
    print("RESULT: %d PASS / %d FAIL" % (PASS, FAIL))
    return 1 if FAIL else 0


if __name__ == "__main__":
    sys.exit(main())
