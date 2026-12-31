#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""自检：全库「开局就立着的占格障碍」链路（td_start_graves.h）。

用户口径（第七章）：「有一些石头和预定的地形之类的，本来应该不让种的，
但是能种；不是墓碑和过程里长出来的东西。」

根因：原作 GravestoneCreateRandom 有两个时机，
  · WaveManager.Wave[].Event[]  -> 某一波才长出来（td_grave_events.h / v81）
  · EventInit/EventReady/Start  -> 进关时就铺好（v190）
之前几次只补过「固定预置金箱」(v79)、「波次事件」(v81/v129) 与
「锤僵尸 3 关开局碑」(v167)。v190 先接了第七章 28 条，随后发现同一个
缺口在第二章（夜晚开局墓碑）、第八章（亡灵村打靶墓碑）、挑战关与小
游戏里同样存在，于是把表扩到全部可达关卡。

注意障碍种类按章节不同：第七章是符文石/宝箱，第二章/第八章本来就是
墓碑（GraveStone*），所以 B 项不能断言「表里没有普通墓碑」。

检查项：
  A. td_start_graves.h 与 pck 三阶段事件逐条一致（动态条数 / 关数）。
  B. 候选名全部登记在 td_gravestone.h，运行时 grave_info 不会静默丢弃。
  C. 接线齐全：include / 函数定义 / 头文件声明 / battle_start 调用点。
  D. 波次事件表未受波及（同关同矩形在两表并存是原作正常配置）。
  E. 排除项正确：锤僵尸 3 关、Survival/Shooting 不可达关卡不在表内；
     表内关卡名都能在移植版关卡表里查到。
  F. 边界：候选名数 <= MAX_NAMES，num <= GRAVE_POOL_MAX，矩形在网格内。

用法：python3 tools/check_start_graves.py [--root <项目根>]
"""
import argparse
import collections
import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gen_start_graves import collect, HAMMER_LEVELS  # noqa: E402

HEADER = os.path.join("native", "src", "orig", "td_start_graves.h")
GRAVESTONE_H = os.path.join("native", "src", "orig", "td_gravestone.h")
WORLD_C = os.path.join("native", "src", "battle", "battle_world.c")
WORLD_H = os.path.join("native", "src", "battle", "battle_world.h")
BATTLE_C = os.path.join("native", "src", "battle", "battle.c")
LEVEL_TABLES = [
    os.path.join("native", "src", "orig", "td_levels_data.h"),
    os.path.join("native", "src", "orig", "td_challenge_levels.h"),
    os.path.join("native", "src", "orig", "td_minigame_levels.h"),
]

ROW_RE = re.compile(
    r'\{\s*"([^"]+)"\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,'
    r'\s*(\d+)\s*,\s*(\d+)\s*,\s*\{([^}]*)\}\s*\}')


def read(root, rel):
    with io.open(os.path.join(root, rel), "r", encoding="utf-8") as f:
        return f.read()


def parse_header(txt):
    rows = []
    for m in ROW_RE.finditer(txt):
        level = m.group(1)
        x0, y0, x1, y1, num, ncnt = (int(m.group(i)) for i in range(2, 8))
        names = re.findall(r'"([^"]+)"', m.group(8))
        rows.append(dict(level=level, x0=x0, y0=y0, x1=x1, y1=y1,
                         num=num, name_count=ncnt, names=names))
    cnt = re.search(r"#define TD_START_GRAVE_COUNT\s+(\d+)", txt)
    mx = re.search(r"#define TD_START_GRAVE_MAX_NAMES\s+(\d+)", txt)
    return rows, (int(cnt.group(1)) if cnt else -1), (int(mx.group(1)) if mx else -1)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=os.path.dirname(HERE))
    root = os.path.abspath(ap.parse_args().root)
    ok = []

    expected = collect(root)
    actual, declared, max_names = parse_header(read(root, HEADER))

    # A. 表与 pck 逐条一致
    key = lambda r: (r["level"], r["x0"], r["y0"], r["x1"], r["y1"],
                     r["num"], tuple(r["names"]))  # noqa: E731
    assert sorted(map(key, expected)) == sorted(map(key, actual)), \
        "td_start_graves.h 与 pck 不一致，请重跑 gen_start_graves.py"
    assert declared == len(actual) == len(expected), \
        "TD_START_GRAVE_COUNT=%d, 表行数=%d, pck=%d" % (
            declared, len(actual), len(expected))
    levels = sorted(set(r["level"] for r in actual))
    by_sub = collections.Counter(r["sub"] for r in expected)
    assert {"Chapter2", "Chapter7", "Chapter8", "MiniGames"} <= set(by_sub), \
        "主线章节缺失：%s" % sorted(by_sub)
    assert any(s.startswith("Challenge") for s in by_sub), "挑战关条目缺失"
    ok.append("A 表与 pck 一致：%d 条 / %d 关 / COUNT=%d；分组 %s"
              % (declared, len(levels), declared, dict(sorted(by_sub.items()))))

    # B. 候选名全部能在障碍总表查到（各章节障碍种类不同，不排除墓碑）
    gh = read(root, GRAVESTONE_H)
    known = set(re.findall(r'\{\s*"([^"]+)"\s*,\s*[\d.]+f\s*,\s*TD_GRAVE_LOOK_', gh))
    used = set(n for r in actual for n in r["names"])
    assert used and used <= known, "未登记的障碍名：%s" % sorted(used - known)
    ok.append("B 候选名 %d 种全部登记：%s" % (len(used), sorted(used)))

    # C. 接线
    wc, wh, bc = read(root, WORLD_C), read(root, WORLD_H), read(root, BATTLE_C)
    assert '#include "orig/td_start_graves.h"' in wc
    assert "void battle_world_apply_start_graves(" in wc
    assert "battle_world_apply_start_graves(" in wh
    call = bc.find("battle_world_apply_start_graves(&g")
    assert call > 0, "battle_start 没调用开局障碍生成"
    pre = bc.find("battle_actions_apply_preplants(&g")
    assert 0 < pre < call, "调用点必须排在预置植物之后"
    assert bc.count("battle_world_apply_start_graves(&g") == 1, "调用点重复"
    ok.append("C 接线齐全（include / 定义 / 声明 / battle_start 单点调用）")

    # D. 波次事件表（Wave[].Event[]）未被本次改动波及。
    #    同一关、同样矩形与 num 在两张表里同时出现是**正常**的 ——
    #    原作好些关既配了开局障碍，又在后续波次再补一批。
    ge = read(root, os.path.join("native", "src", "orig", "td_grave_events.h"))
    wave_rows = re.findall(r'\{\s*"([^"]+)"\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,'
                           r'\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)', ge)
    ch7_wave = [w for w in wave_rows if w[0].startswith("Level7_")]
    assert len(wave_rows) >= 200, "波次事件表条目异常：%d" % len(wave_rows)
    assert len(ch7_wave) > 0, "波次事件表里第七章条目不见了"
    ok.append("D 波次事件表未受波及：共 %d 条，其中第七章 %d 条（与开局表互补）"
              % (len(wave_rows), len(ch7_wave)))

    # E. 排除项 & 可达性
    for lv in HAMMER_LEVELS:
        assert lv not in levels, "锤僵尸关卡 %s 不应进表（已有 hammer_prepare）" % lv
    bad_unreachable = [lv for lv in levels
                       if lv.startswith("Survival_") or lv.startswith("Shooting_")]
    assert not bad_unreachable, "收进了移植版不可达关卡：%s" % bad_unreachable
    tables = "".join(read(root, p) for p in LEVEL_TABLES)
    not_found = [lv for lv in levels if ('"%s"' % lv) not in tables]
    assert not not_found, "表内关卡名在移植版关卡表查不到：%s" % not_found
    ok.append("E 排除正确（锤僵尸 3 关 / Survival / Shooting 均不在表）；"
              "%d 个关卡名全部可在移植版关卡表命中" % len(levels))

    # F. 边界
    assert max_names >= 1
    for r in actual:
        assert 0 < r["name_count"] <= max_names, "候选名数越界：%s" % r
        assert 0 < r["num"] <= 64, "num 越界（GRAVE_POOL_MAX=64）：%s" % r
        assert 0 < r["x0"] <= r["x1"] <= 27 and 0 < r["y0"] <= r["y1"] <= 15, \
            "矩形越界：%s" % r
    ok.append("F 边界正常：MAX_NAMES=%d，num<=64，矩形在 27x15 网格内" % max_names)

    for line in ok:
        print("PASS", line)
    print("开局障碍全库自检全部通过；覆盖关卡：", ", ".join(levels))


if __name__ == "__main__":
    main()
