#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_izm_levels.py —— 【已停用】旧版：从杂交版 pck 导出「我是僵尸」40 关。

⚠️ v274 起 native/src/orig/td_izm_levels.h 已改成手写的**原版 PVZ1 数据**
（9 关 + 无尽，数据源见该文件头注释）。本脚本再跑会把那 10 关覆盖回杂交版
40 关，只在需要回溯 v193 数据时才用，改完记得从
backup-izm-original-20261114/td_izm_levels_v193_hybrid40.h 恢复。

数据来源：resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck
  Asset/Config/Level/TowerDefense/IZM/IZMLevel1.json .. IZMLevel40.json
（work/pck_extract 早已清空，直接走 Pck.find，不依赖解压目录、不落临时数据。）

产物：native/src/orig/td_izm_levels.h

【IZM 关卡 json 里本模式需要的字段】
  Name                         -> level（"IZM_LevelN"）
  LevelName                    -> label（中文展示名）
  Process.Data.Shuffle         -> shuffle（开局预置阵是否洗牌换行）
  Feature[Map].MapName         -> map
  Feature[BGM].BackgroundMusic -> bgm
  Feature[Event].EventInit[CurrentMapUseStripe].Row -> stripe（分界列，1-based）
  Feature[Sun].Begin           -> begin（初始脑子，Open 恒 false = 无天降）
  Feature[PreSpawn].Packet[]   -> pre（{Name, GridPos:[col,row]} 1-based）
  Feature[SeedBank].Packet[]   -> cards（僵尸卡 PacketName，Preset 预设卡组）
  Feature[SeedBank].ColdDownUse -> cd_use（放完是否冷却；IZM 多为 false）

【移植口径】
  · 植物 / 僵尸卡在头文件里保留**配置名字符串**，运行时用 TD_PLANTS[].saveName
    与 td_zombie_find() 查下标 —— 不把两套大表的下标烘死在生成物里，
    免得 td_plant.h / td_zombie.h 增删条目后整张表错位。
  · waveCount = 0：IZM 没有波次，胜负由 battle_izm.c 独立判定。
  · sunManager.open = 0：原作 40 关 Sun.Open 全 false，脑子只靠开局值 + 吃植物。

用法：python3 tools/gen_izm_levels.py
"""
import glob
import io
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

from pvztool.formats.pck_tool import Pck  # noqa: E402

OUT = os.path.join(ROOT, "native", "src", "orig", "td_izm_levels.h")
LEVEL_COUNT = 40

# 与 tools/gen_mode_levels.py 的 KEYMAP 保持一致（第 1 关本地化 key）。
KEYMAP = {"PLAYERS_MORDEN_LEVEL_NAME": "我是僵尸"}
# 6 行地图给 0x3F，其余 0x1F；IZM 无波次 / 无推车，lineMask 只作占位。
SIX_ROW_MAPS = ("Backyard", "Pool", "Full")
# pck 里有 9 条「反向豌豆射手」配置名，TD_PLANTS 没有同名词条；
# 与 td_vase_levels.h 的 SEED_LEFTPEATER 同一近似：裂荚射手。
PLANT_ALIAS = {"PlantPeaShooterBack": "PlantSplitPea"}


def cstr(s):
    return '"' + str(s).replace("\\", "\\\\").replace('"', '\\"') + '"'


def find_pck():
    hits = glob.glob(os.path.join(ROOT, "resources", "hybrid_game", "*.pck"))
    if not hits:
        raise RuntimeError("找不到 hybrid_game/*.pck")
    return hits[0]


def read_level(pck, n):
    rel = "Asset/Config/Level/TowerDefense/IZM/IZMLevel%d.json" % n
    e = pck.find(rel)
    if e is None:
        raise RuntimeError("pck 里找不到 %s" % rel)
    return json.loads(pck.read(e).decode("utf-8-sig"))


def features(j):
    return {f.get("Name"): (f.get("Data") or {}) for f in (j.get("Feature") or [])}


def collect(pck):
    rows = []
    for n in range(1, LEVEL_COUNT + 1):
        j = read_level(pck, n)
        f = features(j)
        ev = (f.get("Event") or {}).get("EventInit") or []
        stripe = next(
            (int((x.get("Value") or {}).get("Row") or 0)
             for x in ev if x.get("EventName") == "CurrentMapUseStripe"),
            0,
        )
        sun = f.get("Sun") or {}
        seed = f.get("SeedBank") or {}
        pre = f.get("PreSpawn") or {}
        raw_name = str(j.get("LevelName") or "")
        label = KEYMAP.get(raw_name, raw_name)
        if not label or label == "我是僵尸":
            label = "我是僵尸 %d" % n
        cards = [str(x.get("PacketName") or "") for x in (seed.get("Packet") or [])]
        cards = [c for c in cards if c]
        plants = []
        for item in (pre.get("Packet") or []):
            nm = PLANT_ALIAS.get(str(item.get("Name") or ""), str(item.get("Name") or ""))
            gp = item.get("GridPos") or [0, 0]
            col = int(gp[0]) - 1   # json 是 1-based，Game 里是 0-based
            row = int(gp[1]) - 1
            if nm and col >= 0 and row >= 0:
                plants.append((nm, col, row))
        rows.append({
            "n": n,
            "level": str(j.get("Name") or "IZM_Level%d" % n),
            "label": label,
            "map": str((f.get("Map") or {}).get("MapName") or "FrontlawnNight"),
            "bgm": str((f.get("BGM") or {}).get("BackgroundMusic") or "Cerebraw"),
            "begin": int(float(sun.get("Begin") or 0)),
            "stripe": stripe,
            "shuffle": 1 if (j.get("Process") or {}).get("Data", {}).get("Shuffle", True) else 0,
            "cd_use": 1 if seed.get("ColdDownUse") else 0,
            "cards": cards,
            "pre": plants,
        })
    return rows


def emit(rows):
    L = []
    L.append("/* td_izm_levels.h —— 自动生成，勿手改（tools/gen_izm_levels.py）")
    L.append(" *")
    L.append(" * v193「我是僵尸」40 关（解谜页第 2 组，MODE_GROUPS_TAB1[1]）。")
    L.append(" * 数据源：pck 内 Asset/Config/Level/TowerDefense/IZM/IZMLevelN.json。")
    L.append(" * 本表只含开局数据；玩法与胜负判定见 battle/battle_izm.c。")
    L.append(" *")
    L.append(" * 原作 TowerDefenseBattleProcessIZM：玩家扮演僵尸方，用脑子（同一套")
    L.append(" * sun 账户）买预设僵尸卡，把僵尸放在 CurrentMapUseStripe 分界列的右侧，")
    L.append(" * 向左吃掉关卡预置的植物阵，走到最左端吃掉该行脑子；吃光每行脑子即胜。")
    L.append(" * 判负 = 买不起任何一张卡 + 场上僵尸全灭（原作 CheckFail，见 .c 注释）。")
    L.append(" */")
    L.append("#ifndef TD_IZM_LEVELS_H")
    L.append("#define TD_IZM_LEVELS_H")
    L.append("")
    L.append('#include "td_level.h"')
    L.append("")
    L.append("/* 开局预置植物：配置名（运行时查 TD_PLANTS[].saveName）+ 0-based 格位。 */")
    L.append("typedef struct { const char *plant; int col, row; } IzmPreplant;")
    L.append("typedef struct {")
    L.append("\tconst char *level;            /* 关卡内部名 IZM_LevelN */")
    L.append("\tconst char *label;            /* 解谜页展示名 */")
    L.append("\tconst char *map;")
    L.append("\tconst char *bgm;")
    L.append("\tint begin;                    /* 初始脑子（Sun.Begin） */")
    L.append("\tint stripe;                   /* 分界列，1-based；可放条件 col+1 > stripe */")
    L.append("\tint shuffle;                  /* 原作开局阵随机换行，首版保留字段未启用 */")
    L.append("\tint cd_use;                   /* SeedBank.ColdDownUse：放完是否上冷却 */")
    L.append("\tint card_count;")
    L.append("\tconst char *const *cards;     /* 预设僵尸卡配置名 */")
    L.append("\tint pre_count;")
    L.append("\tconst IzmPreplant *pre;")
    L.append("} IzmLevel;")
    L.append("")
    for r in rows:
        n = r["n"]
        L.append("/* ---- 我是僵尸 %d：%s ---- */" % (n, r["label"]))
        L.append("static const char *const IZM_L%d_CARDS[] = { %s };"
                 % (n, ", ".join(cstr(c) for c in r["cards"]) or "0"))
        L.append("static const IzmPreplant IZM_L%d_PRE[] = {" % n)
        for nm, col, row in r["pre"]:
            L.append("\t{ %s, %d, %d }," % (cstr(nm), col, row))
        if not r["pre"]:
            L.append("\t{ 0, 0, 0 },")
        L.append("};")
        L.append("")
    L.append("static const IzmLevel IZM_LEVELS[] = {")
    for r in rows:
        n = r["n"]
        L.append("\t{ %s, %s, %s, %s, %d, %d, %d, %d, %d, IZM_L%d_CARDS, %d, IZM_L%d_PRE },"
                 % (cstr(r["level"]), cstr(r["label"]), cstr(r["map"]), cstr(r["bgm"]),
                    r["begin"], r["stripe"], r["shuffle"], r["cd_use"],
                    len(r["cards"]), n, len(r["pre"]), n))
    L.append("};")
    L.append("#define IZM_LEVEL_COUNT ((int)(sizeof(IZM_LEVELS)/sizeof(IZM_LEVELS[0])))")
    L.append("")
    L.append("/* 关卡配置：waveCount = 0，胜负由 izm_win / izm_check_fail 接管。")
    L.append(" * sunManager.open = 0（IZM 无天降脑子），begin 取各关 Sun.Begin。 */")
    L.append("static const TowerDefenseLevelConfig IZM_LEVEL_CONFIGS[] = {")
    for r in rows:
        mask = "0x3F" if any(k in r["map"] for k in SIX_ROW_MAPS) else "0x1F"
        L.append("\t{ 0, %s, %s, %s, %s, %s, \"GeneralPlant\","
                 % (mask, mask, cstr(r["level"]), cstr(r["map"]), cstr(r["bgm"])))
        L.append("\t  { 0, %d.0000f, 12.0000f, 50.0000f, \"Land\" }," % r["begin"])
        L.append("\t  { \"ZombieFlag\", 5.0f, 0.1500f, 0.2000f, 6.0f, 10.0f, 20.0f, 0, 0 } },")
    L.append("};")
    L.append("#define IZM_LEVEL_CONFIG_COUNT \\")
    L.append("    ((int)(sizeof(IZM_LEVEL_CONFIGS)/sizeof(IZM_LEVEL_CONFIGS[0])))")
    L.append("")
    L.append("#endif /* TD_IZM_LEVELS_H */")
    L.append("")
    with io.open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L))
    return OUT


def main():
    pck = Pck(find_pck())
    rows = collect(pck)
    out = emit(rows)
    print("wrote", os.path.relpath(out, ROOT))
    for r in rows:
        print("  %2d %-22s %-22s begin=%-5d stripe=%d cards=%-2d pre=%d"
              % (r["n"], r["level"], r["label"], r["begin"], r["stripe"],
                 len(r["cards"]), len(r["pre"])))


if __name__ == "__main__":
    main()
