#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""生成「关卡 -> 给哪些植物」清单（docs/关卡-植物卡池清单.md）。

口径（2026-11-26 修正：按实际表现，不按内容库）：
  - 冒险模式：只列 TD_MAIN_ORDER[] 的 161 关 —— 这才是选关界面实际出现的
    关卡/顺序。LEVEL_SEEDBANK_META 的 171 关是「内容库」，其中 44 关不在
    顺序表里，玩家看不到（有意为之，见 td_level_order.h 的 v238 注释）。
    Dave3_/Dave6_ 新 ID 在 scene_pick.c 特判为 Choose + 空必选卡。
  - 挑战：td_challenge_levels.h 的 CHALLENGE_DECKS 全 147 关（含 3 关
    HybridPark），按 v245 补卡展开，并标注 challenge_level_hidden() 的
    54 关隐藏名单（app.c v288/v313/v314）——隐藏关模式页连格子都不画。
  - 小游戏：td_minigame_levels.h 的 MINIGAME_DECKS。
  - 生存 / 砸罐子 / 我是僵尸：没有植物卡表，单独列出并说明。

只读源码，不改游戏数据。重跑即刷新。
"""
import io
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))


def rd(rel):
    return io.open(os.path.join(ROOT, rel), encoding="utf-8", errors="replace").read()


def arr_map(text, decl_re):
    """解析 `static const char *const NAME[] = {...};` -> {NAME: [items]}"""
    out = {}
    for m in re.finditer(decl_re, text, re.S):
        out[m.group(1)] = [x for x in re.findall(r'"([^"]*)"', m.group(2)) if x]
    return out


# ---- 植物中文名 ----
plant_h = rd("native/src/orig/td_plant.h")
p0 = plant_h.find("TD_PLANTS[]")
plant_block = plant_h[p0:plant_h.find("};", p0)]
cn = {}
for m in re.finditer(r'^\s*\{\s*"([^"]+)",\s*"([^"]*)"', plant_block, re.M):
    cn[m.group(1)] = m.group(2)


def pname(key):
    if not key:
        return "(空)"
    c = cn.get(key, "")
    return "%s / %s" % (c, key) if c else key


# ---- v245 底座依赖表（challenge_balance.h 镜像）----
bal_h = rd("native/src/gameplay/challenge_balance.h")
deps = {}
for m in re.finditer(r'\{\s*"(Plant\w+)"\s*,\s*\{([^}]*)\}\s*,\s*(\d+)\s*\}', bal_h):
    deps[m.group(1)] = re.findall(r'"([^"]+)"', m.group(2))
APP_MAX_SEEDS = 16


def augment(src):
    """v245 chb_augment_cards 的 Python 复刻：按依赖表给升级植物补底座。"""
    out = list(src[:APP_MAX_SEEDS])
    i = 0
    while i < len(out) and len(out) < APP_MAX_SEEDS:
        d = deps.get(out[i])
        if d and not any(b in out for b in d):
            for b in d:
                if len(out) >= APP_MAX_SEEDS:
                    break
                if b not in out:
                    out.append(b)
                break
        i += 1
    return out


# ---- app.c::challenge_level_hidden() 的 Python 复刻 ----
HIDDEN_EXACT = {
    "HybridPark_Level1_1",   # [144] 魅惑花盆      v288
    "HybridPark_Level1_2",   # [145] 海叶伞        v313
    "HybridPark_Level1_3",   # [146] 大蒜火炬树桩  v313
}
HIDDEN_PREFIX = (
    "Challenge_Level12_", "Challenge_Level13_", "Challenge_Level17_",
    "Challenge_Level_Diamond4_", "Challenge_Level_Diamond5_",
    "Challenge_Level_Diamond6_", "Challenge_Level_Diamond10_",
    "Challenge_Level_Diamond11_", "Challenge_Level_Diamond13_",
    "Challenge_Level_Diamond14_",
)
# 隐藏关独占的植物奖励（app.c v288/v313/v314 注释逐一点名）
HIDDEN_REWARD_PLANTS = (
    "PlantHypnoPot", "PlantSealeaf", "PlantGarlicWood",
    "PlantThreePeaterU", "PlantCatGatlingPea", "PlantSunCactus",
    "PlantSunGodBean", "PlantGravebusterG", "PlantPinata",
    "PlantCoffeeSheild", "PlantMoonGodBean", "PlantIceShroomGene",
    "PlantCubeBox",
)


def is_hidden(name):
    return name in HIDDEN_EXACT or name.startswith(HIDDEN_PREFIX)


# ---- 通关奖励植物：app.c::app_level_reward_plants() 的 Python 复刻 ----
def strip_comments(s):
    return re.sub(r"//[^\n]*", "", re.sub(r"/\*.*?\*/", "", s, flags=re.S))


def table_block(rel, key):
    s = strip_comments(rd(rel))
    i = s.find(key)
    return s[i:s.find("};", i)] if i >= 0 else ""


dave_rewards = re.findall(
    r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\}',
    table_block("native/src/gameplay/plant_sources.c", "DAVE_REWARDS[]"))
challenge_rewards = [
    (lv, plant) for lv, typ, plant in re.findall(
        r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*\d+\s*,\s*"([^"]*)"\s*\}',
        table_block("native/src/orig/td_challenge_levels.h", "CHALLENGE_REWARDS[]"))
    if plant
]
main_rewards = re.findall(
    r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*\}',
    table_block("native/src/orig/td_plant_unlocks.h", "PLANT_UNLOCK_REWARDS[]"))

ITEM_CN = {"@CARKEY": "车钥匙（道具）", "@SHOVEL": "铲子（道具）", "@NOTE1": "僵尸便条（道具）"}


def reward_label(x):
    return ITEM_CN.get(x, pname(x))


def level_rewards(name):
    """按 app_level_reward_plants() 顺序合并：@CARKEY -> Dave -> 挑战 -> 主线。"""
    out = []
    if name == "Level2_15":
        out.append("@CARKEY")
    for lv, p in dave_rewards:
        if lv == name:
            out.append(p)
    for lv, p in challenge_rewards:
        if lv == name:
            out.append(p)
    for lv, p in main_rewards:
        if lv == name:
            out.append(p)
    uniq = []
    for p in out:                      # AWARD_PUSH 同株去重，保留首次
        if p not in uniq:
            uniq.append(p)
    return uniq


METHOD_CN = {
    "Choose": "自选（cards=必带/预选，其余从全卡池选）",
    "Preset": "预设整副卡（cards=全部固定卡）",
    "Conveyor": "传送带（无植物卡，随机发牌）",
    "Rain": "卡片雨（随机掉落）",
    "Unknown": "未知/无卡",
}

lines = []
w = lines.append

w("# 关卡 → 植物卡池清单")
w("")
w("> 由 `tools/gen_level_card_list.py` 从源码生成，**只读不写游戏数据**。")
w("> 按**实际游戏表现**列：冒险模式只列选关界面真正出现的关卡，挑战关标注隐藏状态。")
w("> 植物名格式：`中文名 / 英文 saveName`。方法说明：")
for k, v in METHOD_CN.items():
    w("> - `%s` = %s" % (k, v))
w(">")
w("> 「补卡」一栏只对挑战关有意义：按 `chb_augment_cards()` 把升级植物的")
w("> 底座补进卡池（上限 16 张），与进游戏时实际看到的卡一致；无变化则省略。")
w("> 「通关奖励」= `app_level_reward_plants()` 首次通关发放的植物/道具，按")
w("> @CARKEY → Dave → 挑战 Packet → 主线奖励表 四段合并、同株去重；二周目不再发。")
w("")

# ---------------- 主线：按 TD_MAIN_ORDER ----------------
order_h = rd("native/src/orig/td_level_order.h")
ob = order_h[order_h.find("TD_MAIN_ORDER[]"):order_h.find("};", order_h.find("TD_MAIN_ORDER[]"))]
order = re.findall(r'"([^"]+)"', ob)

sb = rd("native/src/orig/td_level_seedbank.h")
seeds = arr_map(sb, r'static const char \*const (LEVEL_SEED_\w+)\[\]\s*=\s*\{(.*?)\}\s*;')
main_meta = {}
for n, m, a, c in re.findall(
        r'\{\s*"([^"]+)"\s*,\s*"([^"]+)"\s*,\s*(\w+|0)\s*,\s*(\d+)\s*\}',
        sb[sb.find("LEVEL_SEEDBANK_META[]"):]):
    main_meta[n] = (m, seeds.get(a, []), int(c))
unused = sorted(set(main_meta) - set(order))

w("## 一、冒险模式（%d 关，按 TD_MAIN_ORDER 实际顺序）" % len(order))
w("")
w("| # | 关卡 | 方法 | 给哪些植物（选卡） | 通关奖励 |")
w("|---|---|---|---|---|")
for i, n in enumerate(order, 1):
    if n != "Dave3_02" and (n.startswith("Dave3_") or n.startswith("Dave6_")):
        # scene_pick.c::level_seedbank() 特判：新冒险 ID = Choose + 无必选卡
        m, cards = "Choose", []
    else:
        m, cards, count = main_meta.get(n, ("Unknown", [], 0))
        if count and len(cards) > count:
            cards = cards[:count]
    deck = ("（无必选植物，自由选卡/传送带）"
            if m in ("Conveyor", "Rain", "Unknown") or not cards
            else "、".join(pname(c) for c in cards))
    rwd = level_rewards(n)
    rwd_col = "、".join(reward_label(p) for p in rwd) if rwd else "—"
    w("| %d | %s | %s | %s | %s |" % (i, n, m, deck, rwd_col))
w("")
w("### 内容库保留、但不在冒险模式里的 %d 关" % len(unused))
w("")
w("> `LEVEL_SEEDBANK_META` 有 %d 条，但冒险模式顺序表只有 %d 关。"
  "下列关卡在内容库里（波次/奖励等按稳定 ID 挂靠），选关界面不显示——"
  "这是 `td_level_order.h` v238 的有意设计，不是数据缺失。" % (len(main_meta), len(order)))
w("")
w("| 关卡（不在冒险模式） | 通关奖励（若打过） |")
w("|---|---|")
for n in unused:
    rwd = level_rewards(n)
    w("| %s | %s |" % (n, "、".join(reward_label(p) for p in rwd) if rwd else "—"))
w("")

# ---------------- 挑战 ----------------
ch = rd("native/src/orig/td_challenge_levels.h")
ch_cards = arr_map(ch, r'static const char \*const (CH_L\d+_CARDS)\[\]\s*=\s*\{(.*?)\}\s*;')
# 关卡名不限 Challenge_ 前缀：还有 3 个 HybridPark_Level1_1/2/3 = 147 关
ch_rows = re.findall(
    r'\{\s*"((?:Challenge_|HybridPark_)[^"]+)"\s*,\s*"(\w+)"\s*,\s*(\w+|0|NULL)\s*,\s*(\d+)\s*\}',
    ch[ch.find("CHALLENGE_DECKS[]"):],
)
ch_labels = re.findall(r'"([^"]+)"', ch[ch.find("CHALLENGE_LABELS[]"):ch.find("};", ch.find("CHALLENGE_LABELS[]"))])
ch_rows = [(n, m, ch_cards.get(a, []), int(c)) for n, m, a, c in ch_rows]
hidden_rows = [n for n, _, _, _ in ch_rows if is_hidden(n)]
w("## 二、挑战关卡（CHALLENGE_DECKS，%d 关，其中隐藏 %d 关）" % (len(ch_rows), len(hidden_rows)))
w("")
w("> 「隐藏」= `app.c::challenge_level_hidden()`（v288/v313/v314）：模式页连格子都不画、"
  "直接进关被拒、不计入解锁链与全模式通关分母。可见槽位 = %d。" % (len(ch_rows) - len(hidden_rows)))
w("")
w("| 关卡 | 中文名 | 隐藏 | 方法 | 给哪些植物（原始卡表） | 补卡后 | 通关奖励 |")
w("|---|---|---|---|---|---|---|")
for i, (n, m, cards, count) in enumerate(ch_rows):
    label = ch_labels[i] if i < len(ch_labels) else ""
    shown = cards[:count] if count and len(cards) > count else cards
    col = "、".join(pname(c) for c in shown) if shown else "（无植物卡池）"
    aug = augment(cards)
    aug_col = "、".join(pname(c) for c in aug) if aug and aug != shown else "（同左）"
    rwd = level_rewards(n)
    rwd_col = "、".join(reward_label(p) for p in rwd) if rwd else "—"
    w("| %s | %s | %s | %s | %s | %s | %s |"
      % (n, label, "**是**" if is_hidden(n) else "否", m, col, aug_col, rwd_col))
w("")
w("### 隐藏关独占、当前无获取路径的植物（%d 张）" % len(HIDDEN_REWARD_PLANTS))
w("")
w("> 这些植物原本由隐藏挑战关的 `CHALLENGE_REWARDS` 发放。隐藏后没有其他来源；"
  "要发必须挪到主线奖励或商店，不能在隐藏名单里静默加回。")
w("")
w("、".join(pname(x) for x in HIDDEN_REWARD_PLANTS))
w("")

# ---------------- 小游戏 ----------------
mg = rd("native/src/orig/td_minigame_levels.h")
mg_cards = arr_map(mg, r'static const char \*const (MG_L\d+_CARDS)\[\]\s*=\s*\{(.*?)\}\s*;')
mg_rows = re.findall(
    r'\{\s*"(MiniGames_[^"]+)"\s*,\s*"(\w+)"\s*,\s*(\w+|0|NULL)\s*,\s*(\d+)\s*\}',
    mg[mg.find("MINIGAME_DECKS[]"):],
)
mg_labels = re.findall(r'"([^"]+)"', mg[mg.find("MINIGAME_LABELS[]"):mg.find("};", mg.find("MINIGAME_LABELS[]"))])
mg_rows = [(n, m, mg_cards.get(a, []), int(c)) for n, m, a, c in mg_rows]
w("## 三、小游戏关卡（MINIGAME_DECKS，%d 关）" % len(mg_rows))
w("")
w("| 关卡 | 中文名 | 方法 | 给哪些植物（选卡） | 通关奖励 |")
w("|---|---|---|---|---|")
for i, (n, m, cards, count) in enumerate(mg_rows):
    label = mg_labels[i] if i < len(mg_labels) else ""
    shown = cards[:count] if count and len(cards) > count else cards
    col = "、".join(pname(c) for c in shown) if shown else "（无植物卡池；传送带/卡片雨走 separate 池）"
    rwd = level_rewards(n)
    rwd_col = "、".join(reward_label(p) for p in rwd) if rwd else "—"
    w("| %s | %s | %s | %s | %s |" % (n, label, m, col, rwd_col))
w("")

# ---------------- 无植物卡池的关卡 ----------------
w("## 四、其余关卡（无植物卡表）")
w("")
w("- **生存模式** 60 关：`td_survival_levels.h`，只定义波次，选卡走通用自选池，无独立植物卡表。")
w("- **砸罐子** 40 关：`td_vase_levels.h`，场景内预置植物，无选卡阶段。")
w("- **我是僵尸** 40 关：`td_izm_levels.h`，给的是**僵尸卡**（`IZM_L*_CARDS`），不是植物卡。")
w("")

out_path = os.path.join(ROOT, "docs", "关卡-植物卡池清单.md")
io.open(out_path, "w", encoding="utf-8").write("\n".join(lines) + "\n")
print("written:", out_path)
print("冒险 %d 关(内容库多余 %d) / 挑战 %d 关(隐藏 %d) / 小游戏 %d 关"
      % (len(order), len(unused), len(ch_rows), len(hidden_rows), len(mg_rows)))
