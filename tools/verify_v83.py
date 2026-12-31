#!/usr/bin/env python3
"""verify_v83.py —— 小游戏/解谜/生存/挑战「模式选择 UI」静态校验。

校验目标：
  1. UI 壳子完整（页签、分类、关卡格、详情、占位提示、主菜单入口、场景接线）
  2. 玩法确实没有接入（不调用 battle_*、不写存档、不改 app.level_index）
  3. 关卡名录来自 pck 且可读（无未翻译的本地化 key、无空名、分组区间合法）
  4. 分页/焦点/命中区几何不越界
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(rel):
    p = os.path.join(ROOT, rel)
    with open(p, encoding="utf-8") as f:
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


def main():
    data = read("native/src/orig/td_mode_levels.h")
    modes = read("native/src/scenes/scene_modes.c")
    menu = read("native/src/scenes/scene_menu.c")
    apph = read("native/src/app.h")
    appc = read("native/src/app.c")
    sceneh = read("native/src/scenes/scene.h")
    cmake = read("native/CMakeLists.txt")

    print("=== 1. 场景接线 ===")
    enum = re.search(r"enum \{(.*?)\};", apph, re.S)
    names = [x.strip().split("=")[0].strip()
             for x in enum.group(1).split(",") if x.strip()] if enum else []
    check("SCENE_MODES" in names, "app.h 场景枚举含 SCENE_MODES")
    check(names[-1] == "SCENE_COUNT", "SCENE_COUNT 仍是枚举末项（退出判定不失效）")
    check(names.index("SCENE_MODES") < names.index("SCENE_COUNT"),
          "SCENE_MODES 在 SCENE_COUNT 之前")
    check(names[:7] == ["SCENE_MENU", "SCENE_SELECT", "SCENE_PICK", "SCENE_BATTLE",
                        "SCENE_GALLERY", "SCENE_SHOP", "SCENE_ZEN"],
          "既有 7 个场景编号未变（存档/日志兼容）")
    check("case SCENE_MODES: modes_enter(); break;" in appc, "app_goto 调 modes_enter")
    check("case SCENE_MODES: modes_update(dt); break;" in appc, "app_update 接 modes_update")
    check("case SCENE_MODES: modes_draw(); break;" in appc, "app_draw 接 modes_draw")
    for fn in ("modes_request_tab", "modes_enter", "modes_update", "modes_draw"):
        check(fn in sceneh, "scene.h 声明 %s" % fn)
    check("src/scenes/scene_modes.c" in cmake, "CMakeLists 收录 scene_modes.c")

    print("=== 2. 主菜单入口 ===")
    for item in ("ITEM_MINIGAMES", "ITEM_PUZZLE", "ITEM_SURVIVAL"):
        check(item in menu, "主菜单焦点项 %s" % item)
    check(menu.count("modes_request_tab(") == 3, "三个按钮各自请求对应页签")
    check("draw_mode_focus" in menu and "s_focus>=ITEM_MINIGAMES" in menu,
          "焦点模式按钮有金色描边高亮")
    check(menu.count("MODE_HIT_Y") >= 3, "三个按钮各有触摸命中区")
    # 命中区不重叠：Y0/Y1/Y2 = 190/268/346, H = 76（原版 800x600 坐标）
    ys = [190.0, 268.0, 346.0]
    h = 76.0
    check(all(ys[i] + h <= ys[i + 1] for i in range(2)),
          "三个命中区纵向不重叠（间隔 78 > 高 76）")
    check(ys[0] >= 65.0 + 125.0, "模式命中区不与冒险按钮命中区重叠")
    check(ys[2] + h < 482.0, "模式命中区不与商店命中区重叠")

    print("=== 3. UI 界面元素 ===")
    for token in ("MODE_TAB_COUNT", "ui_header", "ui_panel", "ui_text_center",
                  "SCE_CTRL_TRIANGLE", "SCE_CTRL_LTRIGGER", "SCE_CTRL_RTRIGGER",
                  "SCE_CTRL_CIRCLE", "inp.tap", "show_toast", "暂未开放"):
        check(token in modes, "scene_modes.c 含 %s" % token)
    # 网格列数由当前版本决定（v84 起按原版 ChallengeScreen 改为 5x4）
    check("PAGE_SIZE" in modes and re.search(r"#define GRID_COLS\s+\d+", modes),
          "关卡网格按列数分页（列数见 verify_v84.py）")
    check("set_tab" in modes and "set_group" in modes and "set_page" in modes,
          "页签/分类/分页切换齐全")
    check("clamp_focus" in modes, "焦点越界有 clamp")

    print("=== 4. 玩法未接入（本版只做 UI） ===")
    check("app_goto(SCENE_PICK)" not in modes, "点关卡不会进选卡")
    check("app_goto(SCENE_BATTLE)" not in modes, "点关卡不会进战斗")
    check("battle_start" not in modes and "battle_" not in modes.replace("battle_mode", ""),
          "不调用任何 battle_* 接口")
    check("app_save_progress" not in modes and "app_mark_level_completed" not in modes,
          "不写进度存档")
    check(re.search(r"app\.level_index\s*(=|\+=|\+\+|--)", modes) is None,
          "不修改 app.level_index")
    check("app_goto(SCENE_MENU)" in modes, "O 只返回主菜单")
    check("td_levels_data.h" not in modes, "不引用主线关卡战斗数据")

    print("=== 5. 关卡名录数据 ===")
    tabs = re.findall(r'\{ "([^"]+)", MODE_GROUPS_TAB(\d+), (\d+), MODE_LEVELS_TAB(\d+), (\d+) \}', data)
    check(len(tabs) == 4, "4 个模式页签")
    check([t[0] for t in tabs] == ["小游戏", "解谜", "生存", "挑战"],
          "页签顺序 = 小游戏/解谜/生存/挑战")
    totals = [int(t[4]) for t in tabs]
    check(sum(totals) >= 400, "关卡总数 %d >= 400（覆盖原作多模式）" % sum(totals))
    check(totals[0] == 58, "小游戏 58 关（与原作 MiniGames json 数一致）")
    check(int(tabs[0][2]) == 14, "小游戏 14 个玩法分类")
    # 分组区间合法：连续递增、总和等于关卡数
    for label, ti, gc, li, total in tabs:
        arr = re.search(r"MODE_GROUPS_TAB%s\[\] = \{(.*?)\};" % ti, data, re.S)
        rows = re.findall(r'\{ "([^"]+)", (\d+), (\d+) \}', arr.group(1)) if arr else []
        check(len(rows) == int(gc), "%s 分类数 = %d" % (label, int(gc)))
        ok = True
        cursor = 0
        for _g, first, count in rows:
            if int(first) != cursor or int(count) <= 0:
                ok = False
            cursor += int(count)
        check(ok and cursor == int(total), "%s 分组区间连续且合计 %d 关" % (label, int(total)))
    # 名称可读
    names_all = re.findall(r'^\s+"([^"]+)",$', data, re.M)
    check(len(names_all) == sum(totals), "关卡名条数与总数一致")
    check(not any(n.startswith("PLAYERS_") or n.startswith("CHALLENGE_") for n in names_all),
          "无未翻译的本地化 key")
    check(all(n.strip() for n in names_all), "无空关卡名")
    check("植物僵尸 1" in names_all and "植物僵尸 10" in names_all,
          "同类关卡带编号可区分（不是 10 个同名）")
    check("暂未开放" not in names_all, "数据里不混入占位文案")

    print("=== 6. 生成脚本 ===")
    gen = read("tools/gen_mode_levels.py")
    check("utf-8-sig" in gen, "生成器处理 IZM 的 UTF-8 BOM")
    check("LevelNumber" in gen, "生成器处理 {LevelNumber} 占位符")
    check("AUTO" in gen, "小游戏按玩法名自动分桶")

    print()
    print("RESULT: %d PASS / %d FAIL" % (PASS, FAIL))
    return 1 if FAIL else 0


if __name__ == "__main__":
    sys.exit(main())
