#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v125 -> v130：挑战页全部 147 关 + 降级消除后的纯静态校验。

不编译、不构建、不写真机包、不落中间文件；只读源码与数据表做对账。
"""
import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def read(rel):
    return io.open(os.path.join(ROOT, rel), encoding="utf-8").read()

ok, fails = 0, []

def check(label, cond):
    global ok
    if cond:
        ok += 1
    else:
        fails.append(label)

h = read("native/src/orig/td_challenge_levels.h")
sp = read("native/src/orig/td_challenge_special.h")
ui = read("native/src/orig/td_mode_levels.h")
plant_h = read("native/src/orig/td_plant.h")
app = read("native/src/app.c")
pick = read("native/src/scenes/scene_pick.c")
modes = read("native/src/scenes/scene_modes.c")
award = read("native/src/scenes/scene_award.c")
ba = read("native/src/battle/battle_actions.c")
conv = read("native/src/gameplay/conveyor_rules.c")
rain = read("native/src/gameplay/rain_rules.c")
gen = read("tools/gen_challenge_level.py")

plants = set(re.findall(r'\{\s*"([A-Za-z][A-Za-z0-9_]*)"\s*,',
                        plant_h[plant_h.index("TD_PLANTS[] = {"):]))

def macro(name, text=h):
    m = re.search(r"#define\s+" + name + r"\s+(\d+)", text)
    return int(m.group(1)) if m else -1

def block(name, text=h):
    i = text.index(name + "[] = {")
    return text[i:text.index("\n};", i)]

def strings(text):
    return re.findall(r'"((?:[^"\\]|\\.)*)"', text)

# ---------------- 规模与顺序 ----------------
check("四张主表都是 147 条",
      [macro(x) for x in ("CHALLENGE_LEVEL_COUNT", "CHALLENGE_DECK_COUNT",
                          "CHALLENGE_REWARD_COUNT", "CHALLENGE_LABEL_COUNT")] == [147] * 4)
check("UI 挑战页 147 关", '{ "挑战", MODE_GROUPS_TAB3, 3, MODE_LEVELS_TAB3, 147 },' in ui)
check("UI 分组 Gold60 / Diamond84 / HybridPark3",
      all(x in ui for x in ('{ "黄金挑战", 0, 60 },', '{ "钻石挑战", 60, 84 },',
                            '{ "杂交公园", 144, 3 },')))
check("注释标出两种源格式 120/27",
      "旧格式顶层字段 120 关 + 新格式 Feature[] 27 关" in h)
spawn_defs = set(re.findall(r"static const TowerDefenseLevelSpawnConfig (CH_L\d{3}_W\d+)\[\]", h))
spawn_refs = re.findall(r"^\t\{ (CH_L\d{3}_W\d+), \d+, 0 \},$", h, re.M)
check("3346 条波次引用全部有定义（辅助数组去重后）",
      len(spawn_refs) == 3346 and set(spawn_refs) <= spawn_defs)
check("辅助只读数组已去重（小于 3346 个定义）",
      len(spawn_defs) < 3346 and "辅助数组去重：合并 " in h)
check("3346 条波次引用",
      len(re.findall(r"^\t\{ CH_L\d{3}_W\d+, \d+, 0 \},$", h, re.M)) == 3346)

lvl_blk = block("CHALLENGE_LEVELS")
level_names = re.findall(r'^\t\{ 0, 0x[0-9A-F]{2}, 0x[0-9A-F]{2}, "([^"]+)",', lvl_blk, re.M)
check("147 个关卡名且唯一", len(level_names) == 147 and len(set(level_names)) == 147)
check("index 0 = 向日葵女王挑战第 1 关", level_names[0] == "Challenge_Level1_1")
check("index 60 = 钻石挑战第 1 关", level_names[60].startswith("Challenge_Level_Diamond1_1"))
check("index 144 = 杂交公园第 1 关", level_names[144].startswith("HybridPark_Level1_1"))

labels = re.findall(r'^\t"((?:[^"\\]|\\.)*)",$', block("CHALLENGE_LABELS"), re.M)
check("147 条 UI 真名", len(labels) == 147)
check("前三格仍是向日葵女王挑战", labels[:3] == ["向日葵女王 挑战 1", "向日葵女王 挑战 2", "向日葵女王 挑战 3"])
check("第 4 格是狂野机枪射手挑战", labels[3].startswith("狂野机枪射手 挑战"))
check("钻石首关是魅惑菇射手挑战", labels[60].startswith("魅惑菇射手 挑战"))
check("真名不是占位「黄金挑战 N」", not any(x.startswith("黄金挑战 ") or x.startswith("钻石挑战 ") for x in labels))

# ---------------- 卡组 / 方法 ----------------
deck_blk = block("CHALLENGE_DECKS")
deck_rows = re.findall(r'^\t\{ "([^"]+)", "([^"]+)", (CH_L\d{3}_CARDS), (\d+) \},$', deck_blk, re.M)
check("147 条卡组记录", len(deck_rows) == 147)
methods = {}
for name, method, tag, count in deck_rows:
    methods[method] = methods.get(method, 0) + 1
check("方法分布 Preset51 / Choose79 / Conveyor16 / Rain1",
      methods == {"Preset": 51, "Choose": 79, "Conveyor": 16, "Rain": 1})
check("卡组方法与关卡同序", [r[0] for r in deck_rows] == level_names)

all_cards = []
preset_sizes = []
for name, method, tag, count in deck_rows:
    m = re.search(r"%s\[\] = \{ (.*?) \};" % tag, h, re.S)
    cs = [c for c in strings(m.group(1)) if c]
    all_cards += cs
    if method == "Preset":
        preset_sizes.append(len(cs))
zc_blk = block("CHALLENGE_ZOMBIE_CARDS")
zc_names = set(strings(zc_blk))
check("僵尸卡表 24 项", macro("CHALLENGE_ZOMBIE_CARD_COUNT") == 24 and len(zc_names) == 24)
check("所有卡都在 TD_PLANTS 或僵尸卡表",
      bool(all_cards) and all(c in plants or c in zc_names for c in all_cards))
check("Zombie* 卡全部可解码（不再被过滤）",
      any(c.startswith("Zombie") for c in all_cards) and
      all(c in zc_names for c in all_cards if c.startswith("Zombie")))
check("Preset 卡数不超过 picked[] 容量 16",
      bool(preset_sizes) and max(preset_sizes) <= 16 and min(preset_sizes) >= 1)

# ---------------- 奖励 ----------------
rw_blk = block("CHALLENGE_REWARDS")
rw_rows = re.findall(r'^\t\{ "([^"]+)", "(Coin|Packet)", (\d+), "([^"]*)" \},$', rw_blk, re.M)
check("147 条奖励", len(rw_rows) == 147)
check("奖励与关卡同序", [r[0] for r in rw_rows] == level_names)
check("110 金币 / 37 植物卡",
      sum(1 for r in rw_rows if r[1] == "Coin") == 110 and
      sum(1 for r in rw_rows if r[1] == "Packet") == 37)
check("金币奖励都是 2000", all(int(r[2]) == 2000 for r in rw_rows if r[1] == "Coin"))
check("Packet 植物都在 TD_PLANTS", all(r[3] in plants for r in rw_rows if r[1] == "Packet"))
check("第 3 关奖励是向日葵女王",
      any(r[0] == "Challenge_Level1_3" and r[1] == "Packet" and r[3] == "PlantQueenSunFlower" for r in rw_rows))

# ---------------- 预置植物 ----------------
pp_blk = block("CHALLENGE_PREPLANTS")
pp_rows = re.findall(r'^\t\{ "([^"]+)", (\d+), (\d+), "([^"]+)" \},$', pp_blk, re.M)
grav = read("native/src/orig/td_gravestone.h")
bw = read("native/src/battle/battle_world.c")
_g = grav.index("TD_GRAVESTONES[]")
_i = bw.index("CH_BLOCKER_ALIASES[]")
blockers = set(strings(grav[_g:grav.index("\n};", _g)]))
blockers |= set(strings(bw[_i:bw.index("\n};", _i)]))
check("435 条预置 + 1 条末尾哨兵",
      macro("CHALLENGE_PREPLANT_COUNT") == 435 and len(pp_rows) == 435
      and "\t{ 0, 0, 0, 0 }," in pp_blk)
check("预置都是植物或已登记占格障碍，且关卡名有效",
      all((r[3] in plants or r[3] in blockers) and r[0] in level_names for r in pp_rows))
check("146 个非植物预置已接入障碍系统",
      sum(1 for r in pp_rows if r[3] not in plants) == 146)
check("6 个挑战关特有占格障碍已登记",
      all(x in bw for x in ("CraterDayGround", "CraterG", "GraveStoneTargetQX",
                            "GraveStoneTargetSun", "Duckytube", "ItemSheild")))

# ---------------- 特殊玩法 ----------------
check("特殊表只 include 玩法头文件", '#include "gameplay/conveyor_rules.h"' in sp and '#include "gameplay/rain_rules.h"' in sp)
check("16 条传送带 / 1 条种子雨",
      macro("CHALLENGE_CONVEYOR_COUNT", sp) == 16 and macro("CHALLENGE_RAIN_COUNT", sp) == 1)
conv_levels = re.findall(r'^\t\{ "([^"]+)", "(?:Default|Sun)", ', block("CHALLENGE_CONVEYOR", sp), re.M)
rain_levels = re.findall(r'^\t\{ "([^"]+)", "Default", ', block("CHALLENGE_RAIN", sp), re.M)
check("保留 1 关 Sun 型传送带",
      len(re.findall(r'", "Sun", ', block("CHALLENGE_CONVEYOR", sp))) == 1)
check("传送带 16 关且名字有效", len(conv_levels) == 16 and all(x in level_names for x in conv_levels))
check("种子雨 1 关且名字有效", len(rain_levels) == 1 and rain_levels[0] in level_names)
check("deck 的 Conveyor 集合 == 特殊表",
      {r[0] for r in deck_rows if r[1] == "Conveyor"} == set(conv_levels))
check("deck 的 Rain 集合 == 特殊表",
      {r[0] for r in deck_rows if r[1] == "Rain"} == set(rain_levels))
pool_names = [c for c in strings(sp) if c.startswith("Plant")]
check("卡池植物都在 TD_PLANTS", bool(pool_names) and all(c in plants for c in pool_names))
conv_param_rows = re.findall(
    r'^\t\{ "([^"]+)", "(?:Default|Sun)", ([0-9.eE+-]+), (\d+), ([0-9.eE+-]+), 14,',
    block("CHALLENGE_CONVEYOR", sp), re.M)
check("传送带参数均为正且不塌零",
      len(conv_param_rows) == 16 and
      all(float(r[1]) > 0 and int(r[2]) >= 1 and float(r[3]) > 0 for r in conv_param_rows))

# ---------------- 接线 ----------------
check("app.c 卡槽不超过 APP_MAX_SEEDS", "if(cap>APP_MAX_SEEDS)cap=APP_MAX_SEEDS;" in app)
check("app.c 全槽作弊不再压掉挑战卡组", "if(cheat_full_slots())cap=APP_PLAYABLE_MAX_SEEDS;" in app)
check("app.c 首通奖励/重玩不发", "app_goto(first ? SCENE_AWARD : SCENE_MODES);" in app
      and "int first=!app_level_completed(app_level()->name);" in app)
check("app.c 结算回挑战页签 2 处", app.count("modes_request_tab(3)") == 2)
check("传送带模块查挑战表", "CHALLENGE_CONVEYOR_COUNT" in conv and "CHALLENGE_CONVEYOR[i].level" in conv)
check("种子雨模块查挑战表", "CHALLENGE_RAIN_COUNT" in rain and "CHALLENGE_RAIN[i].level" in rain)
check("模式页按 COUNT 全开 + 真名", modes.count("index<CHALLENGE_LEVEL_COUNT && app_enter_challenge(index)") == 2
      and "CHALLENGE_LABELS[index]" in modes)
check("选卡按数据表 method", "challenge.method=CHALLENGE_DECKS[i].method" in pick)
check("战斗应用挑战预置植物", "CHALLENGE_PREPLANTS[i]" in ba and "CHALLENGE_PREPLANT_COUNT" in ba)
check("奖励页回挑战页", "if(app_level_is_challenge()){modes_request_tab(3);app_goto(SCENE_MODES);return;}" in award)
check("其余页签仍是占位", '"暂未开放"' in modes)

# ---------------- 生成器 ----------------
check("生成器按 UI 顺序读三目录",
      all(x in gen for x in ("Challenge/Gold/", "Challenge/Diamond/", "HybridPark/", "natural_key")))
check("生成器解析两种格式", "feature_map" in gen and 'feat.get("SeedBank")' in gen)
check("生成器兼容三种传送带卡池位置",
      all(x in gen for x in ("ConveyorPreset", "ConveyorBelt", '"Packet" in raw_cards[0]')))
check("生成器只写两个产物", gen.count("open(OUT") == 2)
check("生成器展开动态池波", "dynamic_expanded" in gen and "ZombiePool" in gen)

# ---------------- v129/v130 运行时表与特殊地图接线 ----------------
check("动态波 572 / 墓碑事件 203 / 僵尸卡 24",
      [macro(x) for x in ("CHALLENGE_DYNAMIC_COUNT", "CHALLENGE_GRAVE_EVENT_COUNT",
                          "CHALLENGE_ZOMBIE_CARD_COUNT")] == [572, 203, 24])
cw = read("native/src/gameplay/challenge_wave.c")
cm = read("native/CMakeLists.txt")
check("challenge_wave.c 已进构建清单", "src/gameplay/challenge_wave.c" in cm)
check("动态波/墓碑事件/僵尸卡查询齐全",
      all(x in cw for x in ("challenge_wave_plan", "challenge_grave_events", "challenge_zombie_card")))
zal = read("native/src/orig/td_zombie_alias.h")
check("僵尸变体别名表不少于 28 条", zal.count("Zombie") >= 28)
zh = read("native/src/orig/td_zombie.h")
check("td_zombie_find 走别名解析",
      "td_zombie_alias.h" in zh and "td_zombie_alias(name)" in zh)
bm = read("native/src/battle/battle_map.c")
bmh = read("native/src/battle/battle_map.h")
check("特殊地图规则 API 齐备",
      all(x in bmh for x in ("battle_map_is_night", "battle_map_sun_fall", "battle_map_prevents_sleep",
                             "battle_map_ignores_cost_growth", "battle_map_character_visual_scale",
                             "battle_map_attack_dps_lifesteal")))
check("特殊地图规则实现齐备",
      all(x in bm for x in ("battle_map_cd_multiplier", "battle_map_character_hp_scale",
                            "CHESS_FAST_ZOMBIES", "MAP_VAMPIRE", "MAP_HEAVEN", "MAP_CHESS")))
bc = read("native/src/battle/battle.c")
bz = read("native/src/battle/battle_zombies.c")
bworld = read("native/src/battle/battle_world.c")
check("地图规则已接消费点（昼夜/天空/金卡CD/时间缩放/吸血）",
      "battle_map_is_night(g_level)" in bc and "battle_map_sun_fall(level)" in bworld
      and "battle_map_cd_multiplier(ctx->level" in ba and "z->time_scale" in bz
      and "map_lifesteal" in bz)
check("生成器含去重且只写两个产物",
      "def dedupe_const_arrays" in gen and gen.count("open(OUT") == 2)

# ---------------- v132 专属背景 + 全库波次事件 ----------------
we = read("native/src/orig/td_wave_events.h")
wegen = read("tools/gen_wave_events.py")
rh = read("native/src/rendering/render.h")
rc = read("native/src/rendering/render.c")
we_c = read("native/src/gameplay/wave_events.c")
bwr = read("native/src/battle/battle_wave.c")
brd = read("native/src/battle/battle_render.c")
bi = read("native/src/battle/battle_internal.h")
check("事件生成器只写一个产物", wegen.count("open(OUT") == 1 and "gen_wave_events" in wegen)
check("事件表 8 类齐全",
      all(("WAVE_EV_" + k) in we for k in
          ("MAP_CHANGE", "TIPS", "RUNE", "CORAL_TRIO", "CREATE_PORTAL",
           "PORTAL_CHANGE", "LINE_USE", "STRIPE")))
check("事件表覆盖全库 >= 200 条", we.count('", ') >= 200 and "WAVE_EVENT_COUNT" in we)
import re as _re
_evrows = _re.findall(r'\{\s*"([^"]+)",\s*(\d+),\s*(WAVE_EV_[A-Z_]+)', we)
_ch20 = [r for r in _evrows if r[0].startswith(("Challenge_", "HybridPark_"))]
check("挑战关 20 个被忽略事件已全部编表", len(_ch20) == 20)
check("符文风暴 109 条编表", sum(1 for r in _evrows if r[2] == "WAVE_EV_RUNE") == 109)
check("事件运行时模块进构建清单", "src/gameplay/wave_events.c" in cm)
check("事件 fire/tick/reset 三处接线",
      "wave_events_fire(world, level" in bwr and "wave_events_tick(&g" in bc
      and "wave_events_reset()" in bc)
check("事件效果落地（地图/行掩码/风暴/传送门/三人组）",
      all(x in we_c for x in ("battle_map_set_runtime_map", "wave_row_mask",
                              "rune_apply", "rune_guardian", "portal_teleport", "coral_spawn",
                              "plant_apply_damage")))
check("LineUseSet 行掩码接进 line_ok",
      "g.wave_row_mask" in read("native/src/battle/battle_common.c"))
check("MapChange 运行时覆盖接进 classify_map",
      "s_runtime_map[0] ? s_runtime_map" in bm and "battle_map_clear_runtime_map" in bmh)
check("事件表现层已绘制",
      all(x in brd for x in ("world->wave_tip", "world->rune_color",
                             "world->portal_active", "world->stripe_row")))
check("事件运行时字段已进 Game",
      all(x in bi for x in ("wave_tip[96]", "rune_color", "wave_row_mask", "coral_pending")))
NEWBG = ("S_BG_CHESS", "S_BG_VAMPIRE", "S_BG_HEAVEN", "S_BG_FRONTLAWN_BIG",
         "S_BG_FRONTLAWN_NIGHT_BIG", "S_BG_FRONTLAWN_NIGHT_EMPTY",
         "S_BG_OUTSIDE_FRONTLAWN", "S_BG_OUTSIDE_FRONTLAWN_NIGHT")
check("8 张专属背景：枚举/DEFS/VPK/MAP_DEFS 四处齐备",
      all(rh.count(k + ",") == 1 and rc.count("[" + k + "]") == 1 and bm.count(k) >= 1
          for k in NEWBG))
check("8 张专属背景都打进 VPK",
      all(cm.count(k.replace("S_BG_", "bg_").lower() + ".png") == 2 for k in NEWBG))
check("特殊地图不再复用通用背景",
      all(k in bm for k in NEWBG) and "S_BG_MAGIC_GARDEN,     0, 0, 0, 5, 0 }," not in bm)
check("背景导出脚本含 8 项且 basename 精确匹配",
      all(("'bg_" + k.replace("S_BG_", "").lower() + "'") in read("tools/extract_map_backgrounds.py")
          for k in NEWBG) and "os.path.basename(e['path'])" in read("tools/extract_map_backgrounds.py"))

# ---------------- v133 全库地图不可种区域 ----------------
mc = read("native/src/orig/td_map_cells.h")
bmap = read("native/src/battle/battle_map.c")
bmap_h = read("native/src/battle/battle_map.h")
brender = read("native/src/battle/battle_render.c")
gen_mc = read("tools/gen_map_cells.py")

_rect_block = mc[mc.index("TD_MAP_CELL_RECTS[] = {"):mc.index("TD_MAP_CELLS[] = {")]
_rects = [tuple(map(int, m)) for m in re.findall(
    r'\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+)\s*\},', _rect_block)]
_def_block = mc[mc.index("TD_MAP_CELLS[] = {"):]
_defs = [(m[0], int(m[1]), int(m[2], 16), int(m[3]), int(m[4])) for m in re.findall(
    r'\{\s*"([^"]+)",\s*(\d+),\s*0x([0-9A-Fa-f]+),\s*(\d+),\s*(\d+)\s*\},', _def_block)]

def _layers_of(mapname, row, col):
    """复刻 battle_map.c::map_cells_from_pck 的查表逻辑（1-based / 后写覆盖）。"""
    x, y = col + 1, row + 1
    for nm, rows, _mask, first, count in _defs:
        if nm != mapname:
            continue
        if y > rows:
            return 0
        lay = 5
        for k in range(first, first + count):
            x0, y0, x1, y1, L = _rects[k]
            if x0 <= x <= x1 and y0 <= y <= y1:
                lay = L
        return lay
    return None

check("格位表 51 张地图 / 129 矩形 / 54 别名",
      len(_rects) == 129 and len(_defs) == 54 and len(set(d[0] for d in _defs)) == 54)
check("生成器只产一个头文件且不落中间数据",
      gen_mc.count('open(OUT') == 1 and "td_map_cells.h" in gen_mc)
check("格位表定义默认层位与行数掩码",
      "TD_MAP_CELL_DEFAULT_LAYERS 5" in mc and "line_use" in mc)

_all_maps = set()
for _tbl in ("td_levels_data.h", "td_challenge_levels.h", "td_minigame_levels.h"):
    _all_maps.update(re.findall(
        r'\{\s*\d+,\s*0x[0-9A-Fa-f]+,\s*0x[0-9A-Fa-f]+,\s*"[^"]*",\s*"([^"]*)"',
        read("native/src/orig/" + _tbl)))
_defnames = set(d[0] for d in _defs)
_miss = sorted(m for m in _all_maps if m and m not in _defnames)
check("全部关卡表 map 名都能命中精确格位表", not _miss)

EXPECT = [
    ("Frontlawn", 0, 0, 5),
    ("TreasureIslandBackyard", 2, 0, 5),      # 第 3 行草地
    ("TreasureIslandBackyard", 3, 0, 6),      # 第 4 行水面（第七章）
    ("TreasureIslandBackyard", 4, 8, 6),      # 第 5 行末列水面
    ("TreasureIslandBackyard", 5, 0, 0),      # 原作只开 5 行
    ("UndeadVillageLawn", 2, 0, 12),          # 第 3 行整行瓦片
    ("UndeadVillageLawn", 0, 0, 5),
    ("UndeadVillageHalfLawn", 2, 0, 12),      # 第 3 行左 5 列瓦片
    ("UndeadVillageHalfLawn", 2, 6, 5),       # 右半裸土可种
    ("UndeadVillageEmpty", 2, 4, 12),
    ("UndeadVillageBroken", 0, 1, 4),         # 弹坑只剩空中层
    ("LaboratoryRuins", 0, 5, 4),
    ("LaboratoryRuins", 0, 0, 5),
    ("Roof", 4, 8, 12),
    ("OutsideBackyardNight", 0, 0, 6),
    ("OutsideBackyardNight", 1, 0, 12),
    ("OutsideBackyardNight", 3, 0, 6),
    ("MagicPool", 0, 0, 6),
    ("FrontlawnThreePart", 0, 0, 12),
    ("FrontlawnThreePart", 0, 3, 6),
    ("FrontlawnThreePart", 0, 6, 5),
    ("CreekLawnDay", 0, 0, 6),
    ("CreekLawnDay", 2, 0, 5),
    ("Backyard", 2, 0, 6),
    ("Backyard", 5, 0, 5),
]
_bad = [(m, r, c, want, _layers_of(m, r, c)) for m, r, c, want in EXPECT
        if _layers_of(m, r, c) != want]
check("关键地图逐格层位与 pck 一致（%d 个采样点）" % len(EXPECT), not _bad)

check("battle_map.c 优先查 pck 精确表",
      "orig/td_map_cells.h" in bmap and "map_cells_from_pck(map, row, col, &exact)" in bmap)
check("MapChange 运行时地图同步作用于格位",
      bmap.count("s_runtime_map[0] ? s_runtime_map") >= 2)
check("超出 lineUse 行数的格子按不可种处理", "if (y > d->rows)" in bmap)
check("不可种 / 需花盆查询 API 声明并实现",
      all(x in bmap_h for x in ("battle_map_cell_is_blocked", "battle_map_cell_needs_pot"))
      and all(x in bmap for x in ("int battle_map_cell_is_blocked(", "int battle_map_cell_needs_pot(")))
check("渲染层已画出不可种格提示",
      "draw_unplantable_hint(world, level)" in brender
      and "battle_map_cell_is_blocked(level, r, c)" in brender
      and "battle_map_cell_needs_pot(level, r, c)" in brender)
check("种植判定仍走 pb_can_place 地形条件（未被绕过）",
      "pb_can_place(sd->plant_type, &placement)" in ba
      and "battle_map_cell_condition" in ba)
check("第七章 17 个宝箱占格障碍已在预置表",
      read("native/src/orig/td_preplant.h").count('"ChestCoinGold"') >= 17
      and "ChestCoinGold" in read("native/src/orig/td_gravestone.h"))

# ---- v133 补：新格式关卡预置路障 ----
pe = read("native/src/orig/td_preplant_extra.h")
gen_pe = read("tools/gen_preplant_extra.py")
bw_c = read("native/src/battle/battle_world.c")
_pe_rows = re.findall(r'\{\s*"([^"]+)",\s*\d+,\s*\d+,\s*"([^"]+)"\s*\},', pe)
check("新格式预置表 8 关 / 110 条且只含已移植关卡",
      len(_pe_rows) == 110 and len(set(r[0] for r in _pe_rows)) == 8
      and all(n.startswith("Level9_") or n.startswith("Level10_") for n, _ in _pe_rows))
check("新格式预置生成器只产一个表且不重跑 gen_levels.py",
      gen_pe.count("open(OUT") == 1 and "gen_levels.py" in gen_pe
      and "ported" in gen_pe)
check("第 9 章路障 CloneTank / FloorQX / TargetQX 已进表",
      all(('"' + n + '"') in pe for n in
          ("CloneTank", "FloorQX", "GraveStoneTargetQX")))
check("新格式预置已接进 battle_actions_apply_preplants",
      "orig/td_preplant_extra.h" in ba and "TD_PREPLANT_EXTRA_COUNT" in ba
      and "TD_PREPLANTS_EXTRA[i]" in ba)
check("4 个新增占格障碍别名血量取自 .res",
      all(('"' + n + '"') in bw_c for n in
          ("CloneTank", "FloorQX", "GraveStoneTargetCoin", "MushroomMinis"))
      and "5000.0f" in bw_c and "3000.0f" in bw_c)
check("lineUse 仅为参考：种植仍以关卡 lineMask 为准",
      "g.wave_row_mask" in read("native/src/battle/battle_common.c")
      and "lineMask" in read("native/src/orig/td_level.h"))

# ---- v134：植物落位必须写 row/col，销毁按槽位真实位置定位 ----
bl = read("native/src/battle/battle_plant_life.c")
bp = read("native/src/battle/battle_plants.c")
check("玩家种植与预置植物落位都写入本体 row/col",
      ba.count("p->row = r; p->col = c;") >= 2)
check("销毁路径改用槽位反推并自愈，不再直接信 p->row",
      "static void plant_cell_locate(" in bl
      and "plant_cell_locate(w, p, &row, &col)" in bl
      and "p->row = r; p->col = c;" in bl
      and "int row  = p->row;" not in bl)
check("其它落位路径（球落格 / 模仿者变身 / 快照恢复）同样写 row/col",
      "p->row = r; p->col = c; p->slot = slot;" in bp
      and "p->row=r;p->col=c;" in bp
      and "np->row = m->row; np->col = m->col;" in bp)
check("亡语整行火仍按传入的行 r 展开，未写死第 0 行",
      "int rr = r + bit - PB_JALA_BIAS;" in bp
      and "battle_plants_explode(w, fx, &dx, row, col" in bl)

# ---- v135：僵尸啃食动画倍速与循环（植物僵尸不再被白名单漏掉）----
bz = read("native/src/battle/battle_zombies.c")
zs = read("native/src/animation/zombie_sprite.c")
check("啃食动画默认按原作 timeScale*2，不再用名字白名单漏掉植物僵尸",
      "return 2.0f;" in bz
      and 'if (!strcmp(name, "ZombieFootball")) return 3.0f;' in bz
      and "return z->paper_angry ? 3.0f : 1.0f;" not in bz)
_i = zs.find("effective_timing.loop = 1;")
_blk = zs[max(0, _i - 600):_i] if _i > 0 else ""
check("所有 Eat 态强制循环，不再只限 3 个 folder",
      _i > 0 and "strcmp(ZSPR[type].folder" not in _blk
      and "st == ZS_EAT || st == ZS_EAT_NOARM || st == ZS_ANGEREAT" in _blk)

# ---- v136：巨人互殴（魅惑阵营）砸击 ------------------------------------
bz = read("native/src/battle/battle_zombies.c")
check("互殴索敌按双方较大 reach 对称判定，砸击型覆盖前方一整格",
      "static float zombie_foe_reach(" in bz
      and "return (zdef(z)->behave & TD_ZBF_SMASH) ? S(CELL_W) : S(34.0f);" in bz
      and "if (tr > reach) reach = tr;" in bz
      and "float limit = (forward >= 0.0f) ? reach : reach * 0.5f;" in bz
      and "d < -S(8.0f) || d > S(34.0f)" not in bz)
check("砸击锁定僵尸时走原作单体分支，不再误砸同格植物",
      "const Zombie *foe, int hit_plants" in bz
      and "if (hit_plants && !z->hypno" in bz
      and "zombie_smash_resolve(ctx, z, hurt, foe->x, foe, 0)" in bz
      and "zombie_smash_resolve(ctx, z, hurt, cell_cx(tcol), foe, 1)" in bz)
check("砸击僵尸侧结算同时覆盖 foe 所在格",
      "int fcol = -1;" in bz
      and "float dz2 = fabsf(t->x - fcx);" in bz
      and "if (dz > S(CELL_W * 0.6f)) continue;" in bz)

# ---- v139：一次性引爆 / 倭瓜动作中不可被啃（原作 ProtectsFromBites）----
bz = read("native/src/battle/battle_zombies.c")
check("啃食索敌实现 Potato/Squash/Explode 三组件 ProtectsFromBites",
      "static int plant_bite_immune(" in bz
      and "if (pb_is_potato_mine(q->type) && q->armed) return 1;" in bz
      and "if (q->squash_phase) return 1;" in bz
      and "if (q->exploding || q->explode_timer > 0.0f) return 1;" in bz)
check("Eat 索敌三处改用 bite_immune，砸击/撑杆仍只用 blocks_bite",
      bz.count("plant_bite_immune(q)") >= 2
      and "!plant_bite_immune(cover)" in bz
      and bz.count("plant_blocks_bite(q)") >= 2)
check("旧的倭瓜 0.75s 保护门槛已移除，改成整个序列",
      "q->squash_elapsed>=0.75f" not in bz
      and "squash_elapsed >= 0.75f" not in bz)

# ---- v140：预览与真实植物共用绘制路径（松手无缝接续）--------------------
ps_h = read("native/src/animation/plant_sprite.h")
ps_c = read("native/src/animation/plant_sprite.c")
bren = read("native/src/battle/battle_render.c")
bact = read("native/src/battle/battle_actions.c")
binp = read("native/src/battle/battle_input.c")
check("精灵绘制有 tint 孪生且原接口是薄包装，两条路径不会漂移",
      "int plant_sprite_draw_ex_tint(" in ps_h
      and "int plant_sprite_draw_split_tint(" in ps_h
      and ps_c.count("0xFFFFFFFFu") >= 2
      and "vita2d_draw_texture_tint_part_scale" in ps_c
      and "plant_sprite_draw_idle_frame_tint" not in ps_c)
check("战场植物与预览共用同一份 plant_visual_pose 锚点计算",
      "static void plant_visual_pose(" in bren
      and bren.count("plant_visual_pose(w") >= 2
      and "grid_plant_cx(c,span)" in bren
      and "battle_plant_grow_scale(p)" in bren
      and "pb_floating_offset(p->type)" in bren)
check("预览构造刚种下状态并走同一条精灵路径（只多 alpha）",
      "Plant fake;" in bren
      and "fake.visual_time = 0.0f;" in bren
      and "fake.armed = (fake.arm_timer > 0.0f) ? 0 : 1;" in bren
      and "plant_sprite_draw_ex_tint(pd->saveName, px, fy, ph, 0.0, 0, 0.0," in bren
      and "draw_plant_at_tint_stretch(pd->ax" in bren)
check("预览复现落位入睡规则（白天名单内蘑菇，金卡例外）",
      "pb_sleeps_at_day(pt)" in bren
      and "&& !gold" in bren)
check("选中卡与草坪临时卡都预排待机首帧",
      "plant_sprite_prefetch(pdef(pt)->saveName, gray)" in bren
      and "world->selected_packet > 0 && world->selected_packet <= PACKET_POOL_MAX" in bren)
check("再点已选中的同一张卡可取消，且置灰时点得动",
      "world->selected == i - 1" in binp
      and "battle_actions_clear_focus(world);\n\t\t\t\treturn 2;" in binp
      and "(card_res = tap_card(world,sx,sy)) == 1" in binp
      and "} else if (card_res == 2) {" in binp)
check("○ 取消与所有取消路径都中断拖放",
      "services->buttons->circle" in binp
      and "w->drag_mode = 0;" in bact)
# ---- v141：6号路灯花伤害机制按逆向重做（EventHurt num=20 / damageFlags=2）----
tdp = read("native/src/orig/td_plant.h")
tdm = read("native/src/orig/td_plant_meta.h")
ovh = read("native/src/gameplay/plant_behavior_overrides.h")
pbh = read("native/src/gameplay/plant_behavior.h")
pbc = read("native/src/gameplay/plant_behavior.c")
bpl = read("native/src/battle/battle_plants.c")
_r = [l for l in tdp.splitlines() if '"PlantPlanternSix"' in l and '6号路灯花' in l]
check("6号路灯花 meleeDamage=20（EventHurt.num 默认），不再是灰烬 1800",
      len(_r) == 1 and "147.0f, 20.0f" in _r[0] and "1800.0f" not in _r[0])
check("并行元数据表同步为 20，避免数据分叉",
      any('"PlantPlanternSix"' in l and "147.0f, 20.0f" in l for l in tdm.splitlines()))
_o = [l.strip() for l in ovh.splitlines()
      if '"PlantPlanternSix"' in l and l.strip().startswith('{')]
check("覆盖表把伤害范围改成 3x3 格（gridCols/gridRows=1），hurt=20",
      len(_o) == 1 and '"PlantPlanternSix",       1,  1, -1, 0, 1.5f, 1.5f, 20,' in _o[0])
check("逆向依据写进覆盖表（EventHurt / damageFlags / IceSpeedDown / 误判根因）",
      "TowerDefenseCharacterEventHurt" in ovh
      and "damageFlags = 2" in ovh
      and "IceSpeedDown(time=0.5)" in ovh
      and "plant_attrs.py" in ovh
      and "TowerDefenseExplode.cs:684" in ovh)
check("PbMelee 新增 hit_body 且 pb_melee / melee_apply 成对消费",
      "int   hit_body;" in pbh
      and 'out->hit_body = !strcmp(r->saveName, "PlantPlanternSix");' in pbc
      and "ml->fume || ml->hit_body" in bpl
      and "if (ml->fume &&" not in bpl)
check("光环减速仍是 0.5s IceSpeedDown 语义，未被改成倍率",
      "AURA_SLOW = 0.5f" in bpl and "z->slow = AURA_SLOW" in bpl)

# ---- v143：铲子悬停高亮 / 拖选 / 音效 -----------------------------------
bren = read("native/src/battle/battle_render.c")
bact = read("native/src/battle/battle_actions.c")
binp = read("native/src/battle/battle_input.c")
binh = read("native/src/battle/battle_internal.h")
bah = read("native/src/battle/battle_actions.h")
check("高亮对象与真正被铲的植物共用唯一查询（含两格右半格）",
      "battle_actions_shovel_plant_at" in bah
      and "static Plant *shovel_plant_at(" in bact
      and "pb_plant_col_span(q->type) > 1" in bact
      and "return battle_actions_shovel_plant_at(w, r, c);" in bren)
check("高亮是植物精灵自身加光（1.5x），加法混合成对复位、无矩形遮罩",
      "#define SHOVEL_HI_TINT RGBA8(128, 128, 128, 255)" in bren
      and "static const Plant *shovel_highlight_plant(" in bren
      and bren.count("vita2d_set_blend_mode_add(1);") == 1
      and bren.count("vita2d_set_blend_mode_add(0);") == 1
      # v162：加光统一走 add_tint（铲子 0.5x / 开炮就绪呼吸光共用同一出口）
      and "add_tint = SHOVEL_HI_TINT;" in bren
      and bren.count("SHOVEL_HI_TINT") >= 2
      and "draw_rectangle" not in bren[bren.index("if (add_tint) {"):bren.index("vita2d_set_blend_mode_add(0);")])
check("高亮状态贯穿 draw_plants / split / 空中倭瓜三条绘制路径",
      "draw_plants(world, shovel_plant);" in bren
      # v162：draw_plant_visual 多了 slot 实参（开炮就绪判定要按槽位查）
      and "draw_plant_visual(world,p,r,c,-1,sl,highlight);" in bren
      and "draw_plant_visual(world,p,r,c,-1,sl,shovel_plant);" in bren
      # v162 起 split 壳层按行绘制（draw_split_plants_row 带 row 形参），
      # 旧的两参写法 draw_split_plants(world,0|1,highlight) 也一并兼容；
      # 断言目标始终是「highlight 贯穿 split 前/后壳两条路径」。
      and ("draw_split_plants(world,0,highlight);" in bren or
           "draw_split_plants_row(world,0,highlight,r);" in bren)
      and ("draw_split_plants(world,1,highlight);" in bren or
           "draw_split_plants_row(world,1,highlight,r);" in bren))
check("点击铲子有 Shovel / ShovelDeny，铲除仍有 ShovelDig",
      '#include "audio_sfx.h"' in binp
      and 'audio_sfx_play("Shovel")' in binp
      and 'audio_sfx_play("ShovelDeny")' in binp
      and 'audio_sfx_play("ShovelDig")' in bact)
check("所有收回铲子的路径统一走 shovel_drop（含 ○ / 选卡 / 点按钮）",
      "static void shovel_pickup(Game *w)" in binp
      and "static void shovel_drop(Game *w, int sound)" in binp
      and binp.count("shovel_drop(") >= 5
      and "shovel_drop(world, 1);   /* v143 ○ = 原作右键收铲子 */" in binp)
check("拖选手势：按下/划过/抬手三段，空格静默跳过",
      "int shovel_drag;" in binh
      and "int shovel_drag_dug;" in binh
      and "static void shovel_dig_cell(" in binp
      and "if (!battle_actions_shovel_plant_at(w, r, c)) return;" in binp
      and "frame->holding && (world->drag_mode" in binp
      and "if (world->shovel_drag) {" in binp)
check("拖选期间铲子不提前收回，抬手才按是否铲到收起",
      "world->shovel_drag_dug = 0;" in binp
      and "if (world->shovel_drag_dug) shovel_drop(world, 0);" in binp)

# ---- v144：种植虚影去掉脚下提示横条 ------------------------------------
check("v144 种植虚影只剩半透明植物本体，不再画脚下提示条",
      "110, 255, 140, 90" not in bren
      and "unsigned int foot" not in bren
      and "vita2d_draw_rectangle" not in
          bren[bren.index("static void draw_plant_ghost(const Game *w"):
               bren.index("static void draw_cursor(const Game *world) {")])

# ---- v145：睡眠 = 惰性（被啃反制 / 亡语 / 受伤能力）--------------------
bzom = read("native/src/battle/battle_zombies.c")
blif = read("native/src/battle/battle_plant_life.c")
_rz = bzom.index("static int zombie_try_plant_reaction(")
check("睡着的蘑菇被啃不产生反制（魅惑 / 红眼菇 / 本体大蒜），不早退以免吞掉蒜盆",
      "if (!target->asleep && pb_is_hypno(target->type)) {" in bzom
      and "(!target->asleep && pb_is_garlic_repeller(target->type))" in bzom
      and "if (target->asleep) return 0;" not in bzom)
check("睡着的植物不跑亡语（爆炸 / 死亡生成），唤醒类亡语仍照跑",
      "if (fx && cause_runs_deathrattle(cause) && !p->asleep) {" in blif
      and "battle_plants_wake_on_destroy(w, type, row, col, cause);" in blif
      and "battle_plants_death_wake_early(w, fx, p, row, col, cause);" in blif)
check("受伤触发能力也挡睡眠",
      "if (pb_is_haste(p->type) && !p->asleep) battle_plants_cast_haste(w);" in blif)

def qq(x):
    return chr(34) + x + chr(34)

# ---- v146：冰炬 / 阳光 / 荧光魅惑菇 --------------------------------------
pbt  = read("native/src/gameplay/plant_behavior.c")
bint = read("native/src/battle/battle_internal.h")
bpl  = read("native/src/orig/td_plant.h")

check("三株魅惑菇真的在植物表里（否则 pb_is_hypno 的名字比对是空转）",
      all(('"Plant%s"' % n) in bpl
          for n in ("HypnoShroomIce", "HypnoShroomSun", "HypnoShroomLight")))
check("pb_is_hypno 认这三株（此前只有 PlantHypnoShroom 带 PBOV_HYPNO，其余三株是纯摆设）",
      all(("plant_is(type, " + qq(n) + ")") in pbt
          for n in ("PlantHypnoShroomIce", "PlantHypnoShroomSun", "PlantHypnoShroomLight")))
check("Zombie 新增魅惑附魔位（hypno_buff / hypno_sun_t）",
      "int   hypno_buff;" in bint and "float hypno_sun_t;" in bint)
check("附魔宏定义在 zombie_try_hypno_reaction 之前（否则 undeclared）",
      bzom.index("#define HYPNO_BUFF_SUN")
      < bzom.index("static int zombie_try_hypno_reaction("))
check("附魔按「是哪一株咬的我」落位，且睡眠门仍在（v145 不回退）",
      "!target->asleep && pb_is_hypno(target->type)" in bzom
      and ('strcmp(pn, "PlantHypnoShroomSun")' in bzom)
      and ('strcmp(pn, "PlantHypnoShroomIce")' in bzom))
check("阳光魅惑菇：被魅惑者每 5s 掉 25 阳光（Hypnoses.SetupSunProduce）",
      "z->hypno_sun_t = 5.0f;" in bzom
      and "battle_world_spawn_sun(ctx->world, z->x, cell_cy(z->row) - 10.0f, 25);" in bzom
      and "zombie_try_hypno_sun_buff(ctx, z, dt);" in bzom)
check("冰炬魅惑菇：被魅惑者死亡时整行 IceFire（1800 + 冻 3s + 慢 15s，只打敌方）",
      "damage_zombie(t, 1800.0f);" in bzom
      and "t->freeze = 3.0f;" in bzom
      and "t->slow = 15.0f;" in bzom
      and "if (t->hypno) continue;" in bzom)
check("冰炬死亡结算排在死亡演出之前，且清位防重入",
      bzom.index("& HYPNO_BUFF_ICE_DEATH)) {")
      < bzom.index("if (zombie_try_death(ctx, z, dt)) return 0;")
      and "z->hypno_buff &= ~HYPNO_BUFF_ICE_DEATH;" in bzom)

# ---- v147：寒光菇冰冻时每只被冻住的僵尸各掉 15 阳光 ---------------------
pbt147 = read("native/src/gameplay/plant_behavior.c")
pbh147 = read("native/src/gameplay/plant_behavior.h")
bpl147 = read("native/src/battle/battle_plants.c")

check("寒光菇 / 寒光土豆雷的产阳光口径来自场景 eventList（SunCreate num=15）",
      "int pb_freeze_sun(int type)" in pbt147
      and 'if (!strcmp(r->saveName, "PlantIceSunShroom")) return 15;' in pbt147
      and 'if (!strcmp(r->saveName, "PlantIceSunMine")) return 15;' in pbt147
      and "int pb_freeze_sun(int type);" in pbh147)
check("冰冻结算拆出 sun_each 变体，旧的 cold_effect_all 仍是 0 阳光",
      "static void cold_effect_all_ex(BattlePlantsContext *ctx, int sun_each)" in bpl147
      and "cold_effect_all_ex(ctx, 0);" in bpl147)
check("只有真的被冻住的才掉阳光（mustForzen：气球免疫冰冻 -> 不给）",
      "int frozen = !z->air;" in bpl147 and "if (frozen && sun_each > 0)" in bpl147)
_ex147 = bpl147[bpl147.index("static void cold_effect_all_ex("):]
_ex147 = _ex147[:_ex147.index("static void cold_effect_all(")]
check("顺序照原作 [Forzen -> Hurt -> SunCreate]",
      _ex147.index("if (frozen) z->freeze = 3.0f;")
      < _ex147.index("ctx->effects->damage_zombie(z, 20.0f);")
      < _ex147.index("sun_each > 0"))
check("冰冻系收尾 + 寒光土豆雷引爆两处都带 pb_freeze_sun（冰菇王等仍为 0）",
      bpl147.count("cold_effect_all_ex(ctx, pb_freeze_sun(p->type));") == 2)
check("死亡演出中的僵尸不再吃冰冻/阳光（GetCampTarget !die && !nearDie）",
      "!z->used || z->dying || z->hypno" in bpl147)

# ---- v148：铲子拖选「只选不铲」，抬手那一格才落铲 ----------------------
_i_press = binp.index("} else if (world->shovel) {")
_i_cannon = binp.index("} else if (world->cannon_armed) {", _i_press)
_press = binp[_i_press:_i_cannon]
_i_hold = binp.index("if (frame->holding && (world->drag_mode")
_i_rel = binp.index("/* ---- 触摸：抬起 ---- */", _i_hold)
_hold = binp[_i_hold:_i_rel]

check("按下铲子不落铲（此前按下即铲，是「拖到哪铲到哪」的起点）",
      "battle_actions_dig" not in _press and "world->shovel_drag = 1;" in _press)
check("按住滑动只挪高亮，一次都不落铲",
      "shovel_dig_cell" not in _hold and "battle_actions_dig" not in _hold
      and "world->cursor_row = r;" in _hold)
check("整手只有一处落铲，且排在 released 之内",
      binp.count("shovel_dig_cell(&actions, world, r, c);") == 1
      and binp.index("if (world->shovel_drag) {") > binp.index("if (frame->released) {"))
check("抬手只结算落点那一格（on_field 才铲，铲到才收铲子）",
      "if (on_field && world->shovel)" in binp
      and "if (world->shovel_drag_dug) shovel_drop(world, 0);" in binp)
check("v143 的逐格去重字段随旧逻辑一起删除",
      "shovel_drag_row" not in binh and "shovel_drag_col" not in binh
      and "shovel_drag_row" not in binp)

print("v125/v165: %d PASS / %d FAIL" % (ok, len(fails)))
for f in fails:
    print("  FAIL:", f)
sys.exit(1 if fails else 0)
