#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v128：从 pck 生成挑战页「全部 147 关」的战斗数据表。

产物（只有两个头文件，不写任何中间文件）：
  native/src/orig/td_challenge_levels.h    关卡/波次/卡组/奖励/预置/真名
  native/src/orig/td_challenge_special.h   Conveyor / Rain 配置

数据源：0.30.0 pck 内
    Asset/Config/Level/TowerDefense/Challenge/Gold/      60
    Asset/Config/Level/TowerDefense/Challenge/Diamond/   84
    Asset/Config/Level/TowerDefense/HybridPark/           3
  work/trans-zh.bin                 本地化真名
  native/src/orig/td_mode_levels.h  UI 名录兜底（MODE_LEVELS_TAB3）
  native/src/orig/td_plant.h        已移植植物名（过滤未移植卡）

顺序与 MODE_LEVELS_TAB3 完全一致：Gold → Diamond → HybridPark，
目录内按文件名 natural_key 排序，故 UI index 可直接传给 app_enter_challenge(index)。

pck 里存在两套关卡配置格式，本生成器统一读取：
  旧格式(120)：顶层 Map / SunManager / PacketBank / WaveManager.Wave / PreSpawn
  新格式( 27)：Feature[] 里 Map / Sun / SeedBank / Wave.Wave / PreSpawn / ConveyorBelt
"""
import os
import sys
import json
import re

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pvztool.formats.pck_tool import Pck
from pvz_i18n import Translation

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PCK = os.path.join(ROOT, "PVZ_Hybrid", "植物大战僵尸杂交重制版",
                   "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
OUT_LEVELS = os.path.join(ROOT, "native", "src", "orig", "td_challenge_levels.h")
OUT_SPECIAL = os.path.join(ROOT, "native", "src", "orig", "td_challenge_special.h")
DIRS = [
    ("Asset/Config/Level/TowerDefense/Challenge/Gold/", 60),
    ("Asset/Config/Level/TowerDefense/Challenge/Diamond/", 84),
    ("Asset/Config/Level/TowerDefense/HybridPark/", 3),
]
METHOD_ALIAS = {"CHOOSE": "Choose", "PRESET": "Preset",
                "CONVEYOR": "Conveyor", "RAIN": "Rain"}
VALID_METHODS = {"Preset", "Choose", "Conveyor", "Rain"}


def natural_key(s):
    return [int(t) if t.isdigit() else t.lower() for t in re.split(r"(\d+)", s)]


def cstr(s):
    return '"%s"' % str(s if s is not None else "").replace("\\", "\\\\").replace('"', '\\"')


def num(v, cast=float, default=0):
    try:
        return cast(v)
    except Exception:
        return cast(default)


ZOMBIES, ZHP, PKT_BASE = set(), {}, {}

def load_zombie_tables(root):
    """读 td_zombie.h 的 (名字, hp) 与 td_packet.h 的变体->基础映射。"""
    t = open(os.path.join(root, "native/src/orig/td_zombie.h"), encoding="utf-8").read()
    for m in re.finditer(r'\{\s*"(Zombie[A-Za-z0-9_]*)"\s*,\s*([0-9.]+)f', t):
        ZOMBIES.add(m.group(1))
        ZHP[m.group(1)] = float(m.group(2))
    p = open(os.path.join(root, "native/src/orig/td_packet.h"), encoding="utf-8").read()
    for m in re.finditer(r'\{\s*"([A-Za-z0-9_]+)"\s*,\s*"([A-Za-z0-9_]+)"', p):
        PKT_BASE[m.group(1)] = m.group(2)

def zombie_hp(n):
    if n in ZHP: return ZHP[n]
    b = PKT_BASE.get(n, "")
    if b in ZHP: return ZHP[b]
    return 200.0

def card_tuning(n):
    """僵尸卡价格/冷却：pck 没有导出 cost，按僵尸 hp 分档近似。"""
    hp = zombie_hp(n)
    return min(300, max(50, int(50 + hp / 20.0))), min(30.0, max(5.0, 5.0 + hp / 200.0))

def card_ok(n, plants):
    """植物卡 / 魅惑僵尸卡都保留；后者交给 CHALLENGE_ZOMBIE_CARDS 解码。"""
    return bool(n) and (n in plants or n in ZOMBIES or n.startswith("Zombie"))

def plant_names():
    t = open(os.path.join(ROOT, "native/src/orig/td_plant.h"), encoding="utf-8").read()
    return set(re.findall(r'\{\s*"([A-Za-z][A-Za-z0-9_]*)"\s*,',
                          t[t.index("TD_PLANTS[] = {"):]))


def ui_labels():
    t = open(os.path.join(ROOT, "native/src/orig/td_mode_levels.h"), encoding="utf-8").read()
    blk = t[t.index("MODE_LEVELS_TAB3[] = {"):]
    blk = blk[:blk.index("};")]
    return re.findall(r'^\s*"((?:[^"\\]|\\.)*)"\s*,', blk, re.M)


def feature_map(j):
    return {f.get("Name"): (f.get("Data") or {}) for f in (j.get("Feature") or [])}


def card_name(x):
    if isinstance(x, dict):
        return x.get("PacketName") or x.get("Name") or ""
    return str(x or "")


def parse(j, unique_name, fallback, trans, plants, stats):
    feat = feature_map(j)
    new_format = bool(j.get("Feature"))
    if new_format:
        sun = feat.get("Sun") or {}
        wm = feat.get("Wave") or {}
        waves = wm.get("Wave") or []
        seed = feat.get("SeedBank") or {}
        method = seed.get("Method") or "Choose"
        raw_cards = seed.get("Packet") or []
        pb = feat.get("PacketBank") or {}
        bank_type = pb.get("PacketBankName") or "GeneralPlant"
        mp = (feat.get("Map") or {}).get("MapName") or ""
        bgm = (feat.get("BGM") or {}).get("BackgroundMusic") or ""
        pre = (feat.get("PreSpawn") or {}).get("Packet") or []
        conv = feat.get("ConveyorBelt") or {}
        rain = None
    else:
        sun = j.get("SunManager") or {}
        wm = j.get("WaveManager") or {}
        waves = wm.get("Wave") or []
        pb = j.get("PacketBank") or {}
        method = pb.get("Method") or "Choose"
        raw_cards = pb.get("Value") or []
        bank_type = pb.get("Type") or "GeneralPlant"
        mp = j.get("Map") or ""
        bgm = j.get("BGM") or ""
        pre = (j.get("PreSpawn") or {}).get("Packet") or []
        # 旧格式传送带卡池有两种放法：PacketBank.ConveyorPreset（12 关）
        # 或 Value[0] 内嵌（2 关）；新格式在 Feature["ConveyorBelt"]。
        conv = pb.get("ConveyorPreset") or (raw_cards[0] if raw_cards
                and isinstance(raw_cards[0], dict) and "Packet" in raw_cards[0] else {})
        rain = pb.get("RainPreset") or None

    method = METHOD_ALIAS.get(method, method)
    if method not in VALID_METHODS:
        method = "Choose"

    # 植物卡 + 魅惑僵尸卡都保留。僵尸卡由 CHALLENGE_ZOMBIE_CARDS 解码成
    # 友军僵尸（原作 Override.Hypnoses=true），不再被 setup_preset 拦住。
    cards, zcards = [], []
    for x in raw_cards:
        n = card_name(x)
        if card_ok(n, plants):
            cards.append(n)
            if n not in plants:
                zcards.append(n)
                stats["zombie_cards"] += 1
        elif n:
            stats["cards_dropped"] += 1

    # 传送带 / 种子雨卡池（同样保留僵尸卡）
    conv_packets, rain_packets = [], []
    if method == "Conveyor":
        for x in (conv.get("Packet") or []):
            n = x.get("Name") if isinstance(x, dict) else x
            if card_ok(n, plants):
                conv_packets.append(x)
                if n not in plants:
                    zcards.append(n)
                    stats["zombie_pool"] += 1
            elif n:
                stats["pool_dropped"] += 1
    if method == "Rain" and rain:
        for x in (rain.get("Packet") or []):
            n = x.get("Name") if isinstance(x, dict) else x
            if card_ok(n, plants):
                rain_packets.append(x)
                if n not in plants:
                    zcards.append(n)
                    stats["zombie_pool"] += 1
            elif n:
                stats["pool_dropped"] += 1

    # 波次：Spawn 原样保留；Dynamic.ZombiePool 与 Event 出怪改成运行时动态表，
    # 不再在生成期展开成固定出怪、也不再给空波塞一只普通僵尸。
    parsed_waves, dynamic, graves = [], [], []
    for wi, w in enumerate(waves):
        items = []
        for sp_ in (w.get("Spawn") or []):
            items.append((str(sp_.get("Zombie") or "ZombieNormal"),
                          num(sp_.get("Line", -1), int, -1),
                          max(1, num(sp_.get("Num", 1), int, 1))))
        D = w.get("Dynamic")
        if isinstance(D, dict) and (D.get("ZombiePool") or []):
            pool = [str(z) for z in D["ZombiePool"]]
            dynamic.append(dict(wave=wi, mode=0,
                                budget=max(1, num(D.get("Point", 0), int, 0)),
                                col0=0, row0=0, col1=0, row1=0,
                                hypno=0, names=pool,
                                costs=[max(1, int(zombie_hp(z) / 2.0)) for z in pool]))
            stats["dynamic_waves"] += 1
        for ev in (w.get("Event") or []):
            en = str(ev.get("EventName") or "")
            v = ev.get("Value") or {}
            if not isinstance(v, dict):
                continue
            if en in ("BungiSpawnZombie", "GridSpawnZombie", "GravestoneSpawnZombie"):
                names = [str(z) for z in (v.get("ZombieNames") or [])] or ["ZombieNormal"]
                pos = v.get("SpawnPos") or {}
                dynamic.append(dict(
                    wave=wi, mode=1,
                    budget=max(1, num(v.get("ZombieNum", 1), int, 1)),
                    col0=num(pos.get("x", 0), int, 0), row0=num(pos.get("y", 0), int, 0),
                    col1=num(pos.get("z", 0), int, 0), row1=num(pos.get("w", 0), int, 0),
                    hypno=1 if v.get("hypnoses") else 0,
                    names=names, costs=[]))
                stats["event_spawn_waves"] += 1
            elif en == "GravestoneCreateRandom":
                pos = v.get("GravestonePos") or {}
                graves.append((wi,
                    num(pos.get("x", 1), int, 1), num(pos.get("y", 1), int, 1),
                    num(pos.get("z", 9), int, 9), num(pos.get("w", 5), int, 5),
                    max(1, num(v.get("GravestoneNum", 1), int, 1)),
                    [str(z) for z in (v.get("GravestoneNames") or [])][:4]))
                stats["grave_events"] += 1
            else:
                stats["events_ignored"] += 1
        parsed_waves.append(items)
    if not parsed_waves:
        parsed_waves = [[]]

    # UI 真名：优先本地化（CHALLENGE_LEVEL_NAME_* / DIALMONDNAME_*），否则用 UI 名录
    key = str(j.get("LevelName") or "")
    # pck 的 LevelNumber 是浮点(1.0)，UI 上不能出现「挑战 - 1.0」。
    raw_num = j.get("LevelNumber")
    try:
        lvnum = str(int(float(raw_num)))
    except Exception:
        lvnum = str(raw_num or "")
    tr = trans.get(key)
    label = fallback
    if tr and tr != key:
        label = tr.replace("{LevelNumber}", lvnum).replace("{levelNumber}", lvnum)
        label = re.sub(r"\s*[-－]\s*\d+(?:\.\d+)?\s*$",
                       lambda m: " " + lvnum, label).strip() or fallback

    rw = j.get("Reward") or {}
    rtype = rw.get("RewardType") or "Coin"
    rvalue = str(rw.get("RewardFirst") or "")
    coin = num(rvalue, int) if rtype == "Coin" else 0
    rplant = rvalue if rtype == "Packet" and rvalue in plants else ""

    # 预置全部保留：植物走 battle_actions_preplant()，
    # 非植物（弹坑/墓碑/符文/宝箱/泳圈/护盾）走占格障碍分支。
    preplants = []
    for pp in pre:
        n = pp.get("Name") if isinstance(pp, dict) else pp
        if not n:
            continue
        pos = (pp.get("GridPos") or [1, 1]) if isinstance(pp, dict) else [1, 1]
        try:
            col, row = int(float(pos[0])) - 1, int(float(pos[1])) - 1
        except Exception:
            continue
        if n not in plants:
            stats["preplant_blockers"] += 1
        preplants.append((row, col, n))

    lm = 0x3F if "Backyard" in str(mp) else 0x1F
    # 内部名用唯一文件名：pck 里 6 个 *D.json 变体的 Name 字段与常规关重复，
    # 用 Name 会让奖励/卡组/预置按名字串关。
    return dict(name=unique_name, label=label, map=str(mp), bgm=str(bgm),
                bank=str(bank_type), sun=sun, wm=wm, waves=parsed_waves,
                method=method, cards=cards, conv=conv, conv_packets=conv_packets,
                rain=rain, rain_packets=rain_packets, coin=coin, rtype=rtype,
                rplant=rplant, preplants=preplants, line_mask=lm,
                dynamic=dynamic, graves=graves, zcards=zcards,
                new_format=new_format)


def dedupe_const_arrays(lines):
    """合并内容完全相同的 CH_* 辅助只读数组。

    生成器按关卡/波次逐个 emit 辅助数组，实测有 1413 个内容冗余：空波占位
    { "ZombieNormal", -1, 0 } 出现 223 次、单僵尸池 / cost 表也大量重复。
    GCC 不会把「名字不同、内容相同」的 const 数组合并，每个都会进 rodata，
    且各带一个符号与一组指针重定位。这里只处理**单行**辅助数组；多行的主表
    （CH_Lxxx_WAVES / CHALLENGE_*）保持原样，COUNT 宏与 sizeof 都不受影响。
    被合并的名字在所有引用行里替换成保留的那一个，运行时语义完全不变。
    """
    arr = re.compile(r"^(static const .+?) (CH_[A-Za-z0-9_]+)\[\] = \{(.*)\};\s*$")
    seen = {}
    rename = {}
    out = []
    for line in lines:
        m = arr.match(line)
        if m:
            key = (m.group(1), m.group(3).strip())
            name = m.group(2)
            if key in seen:
                rename[name] = seen[key]
                continue
            seen[key] = name
        out.append(line)
    if rename:
        pat = re.compile(r"\b(" + "|".join(
            re.escape(n) for n in sorted(rename, key=len, reverse=True)) + r")\b")
        out = pat.sub(lambda mm: rename[mm.group(1)], "\n".join(out)).split("\n")
    for i, line in enumerate(out):
        if "只写 td_challenge_levels.h" in line:
            out.insert(i, " * 辅助数组去重：合并 %d 个内容相同的只读数组（省 rodata，语义不变）。" % len(rename))
            break
    return out, len(rename)


def main():
    p = Pck(PCK)
    trans = Translation(os.path.join(ROOT, "work", "trans-zh.bin"))
    plants = plant_names()
    load_zombie_tables(ROOT)
    ui = ui_labels()
    entries = []
    for prefix, expect in DIRS:
        es = [e for e in p.entries if e["path"].startswith(prefix)
              and e["path"].endswith(".json") and not e["path"].endswith("_D.json")]
        es.sort(key=lambda e: natural_key(os.path.basename(e["path"])))
        if len(es) != expect:
            raise SystemExit("pck 关卡数不符 %s: %d != %d" % (prefix, len(es), expect))
        entries += es
    if len(entries) != len(ui):
        raise SystemExit("UI 名录与挑战关卡数不符: %d != %d" % (len(entries), len(ui)))

    stats = dict(cards_dropped=0, pool_dropped=0, preplant_dropped=0,
                 dynamic_expanded=0, empty_filled=0, downgraded=0,
                 zombie_cards=0, zombie_pool=0, preplant_blockers=0,
                 dynamic_waves=0, event_spawn_waves=0, grave_events=0,
                 events_ignored=0)
    levels = [parse(json.loads(p.read(e).decode("utf-8-sig")),
                    os.path.splitext(os.path.basename(e["path"]))[0],
                    ui[i], trans, plants, stats)
              for i, e in enumerate(entries)]

    # 特殊玩法若卡池全被过滤掉，就降级成 Choose，保证关卡仍能进战斗。
    conv_rows, rain_rows = [], []
    for lv in levels:
        if lv["method"] == "Conveyor":
            if lv["conv_packets"]:
                conv_rows.append(lv)
            else:
                lv["method"] = "Choose"
                stats["downgraded"] += 1
        elif lv["method"] == "Rain":
            if lv["rain_packets"]:
                rain_rows.append(lv)
            else:
                lv["method"] = "Choose"
                stats["downgraded"] += 1

    total_waves = sum(len(x["waves"]) for x in levels)
    methods = {}
    for lv in levels:
        methods[lv["method"]] = methods.get(lv["method"], 0) + 1
    formats = sum(1 for x in levels if x["new_format"])

    # ---------------- 主数据表 ----------------
    L = []
    a = L.append
    a("/* 自动生成，勿手改 —— 由 tools/gen_challenge_level.py 从 pck 挑战关卡 json 生成")
    a(" * 挑战页全部 147 关，顺序 = MODE_LEVELS_TAB3（Gold 60 / Diamond 84 / HybridPark 3）。")
    a(" * 数据源格式：旧格式顶层字段 %d 关 + 新格式 Feature[] %d 关。" % (len(levels) - formats, formats))
    a(" * 统计：%d 波 / 方法 %s / 动态池展开 %d 波 / 空波补默认 %d /" % (
        total_waves, json.dumps(methods, ensure_ascii=False, sort_keys=True),
        stats["dynamic_expanded"], stats["empty_filled"]))
    a(" *        僵尸卡 %d 张 / 僵尸卡池 %d 项 / 占格障碍预置 %d 个 / 降级 %d 关。" % (
        stats["zombie_cards"], stats["zombie_pool"], stats["preplant_blockers"], stats["downgraded"]))
    a(" *        动态池 %d 波 / 事件出怪 %d 波 / 墓碑事件 %d 条 / 其他事件 %d 条。" % (
        stats["dynamic_waves"], stats["event_spawn_waves"], stats["grave_events"], stats["events_ignored"]))
    a(" *        注：这里的「其他事件」v132 起由 tools/gen_wave_events.py 单独编成")
    a(" *        td_wave_events.h 并在运行时执行，不再是未实现的降级项。")
    a(" * 只写 td_challenge_levels.h + td_challenge_special.h，不产生中间文件。")
    a(" */")
    a("#ifndef TD_CHALLENGE_LEVELS_H")
    a("#define TD_CHALLENGE_LEVELS_H")
    a('#include "td_level.h"')
    a('#include "td_preplant.h"')
    a('#include "td_grave_events.h"')
    a("")
    a('/* 卡组：Preset 是整副固定卡；Choose 的 Value 是必选(locked)卡；')
    a(' * Conveyor / Rain 的卡池见 td_challenge_special.h，这里 cards 可为空。 */')
    a("typedef struct {")
    a("    const char *level;")
    a("    const char *method;")
    a("    const char *const *cards;")
    a("    int count;")
    a("} ChallengeDeck;")
    a("")
    a('/* 首次通关奖励（pck Reward.RewardFirst）：Coin=金币 / Packet=解锁植物卡 */')
    a("typedef struct {")
    a("    const char *level;")
    a("    const char *type;")
    a("    int coin;")
    a("    const char *plant;")
    a("} ChallengeReward;")
    a("")
    for i, lv in enumerate(levels):
        tag = "CH_L%03d" % i
        a("/* ---- [%d] %s | %s | %s | %s | %d 波 ---- */" % (
            i, lv["label"], lv["name"], lv["method"], lv["map"], len(lv["waves"])))
        refs = []
        for wi, items in enumerate(lv["waves"], 1):
            s = ", ".join("{ %s, %d, %d }" % (cstr(z), ln, n) for z, ln, n in items)
            if not s:
                s = '{ "ZombieNormal", -1, 0 }'  # 空波占位：spawnCount=0
            a("static const TowerDefenseLevelSpawnConfig %s_W%d[] = { %s };" % (tag, wi, s))
            refs.append("\t{ %s_W%d, %d, 0 }," % (tag, wi, len(items)))
        a("static const TowerDefenseLevelWaveConfig %s_WAVES[] = {" % tag)
        L.extend(refs)
        a("};")
        a("static const char *const %s_CARDS[] = { %s };" % (
            tag, ", ".join(cstr(c) for c in lv["cards"]) if lv["cards"] else '""'))
        a("")
    a("static const TowerDefenseLevelConfig CHALLENGE_LEVELS[] = {")
    for i, lv in enumerate(levels):
        tag = "CH_L%03d" % i
        sun, wm = lv["sun"], lv["wm"]
        lm = lv["line_mask"]
        a("\t/* [%d] %s */" % (i, lv["label"]))
        a("\t{ 0, 0x%02X, 0x%02X, %s, %s, %s, %s," % (
            lm, lm, cstr(lv["name"]), cstr(lv["map"]), cstr(lv["bgm"]), cstr(lv["bank"])))
        a("\t  { %d, %.4ff, %.4ff, %.4ff, %s }," % (
            1 if sun.get("Open", True) else 0,
            num(sun.get("Begin", 300)), num(sun.get("SpawnInterval", 6)),
            num(sun.get("SpawnNum", 50)), cstr(sun.get("MovingMethod", "Land"))))
        a("\t  { %s, %.4ff, %.4ff, %.4ff, %.4ff, %.4ff, %.4ff," % (
            cstr(wm.get("FlagZombie", "ZombieFlag")),
            num(wm.get("FlagWaveInterval", 5)),
            num(wm.get("MaxNextWaveHealthPercentage", 0.15)),
            num(wm.get("MinNextWaveHealthPercentage", 0.1)),
            num(wm.get("BeginCol", 6)), num(wm.get("SpawnColStart", 10)),
            num(wm.get("SpawnColEnd", 20))))
        a("\t    %s_WAVES, %d } }," % (tag, len(lv["waves"])))
    a("};")
    a("#define CHALLENGE_LEVEL_COUNT %d" % len(levels))
    a("")
    a("static const ChallengeDeck CHALLENGE_DECKS[] = {")
    for i, lv in enumerate(levels):
        a("\t{ %s, %s, CH_L%03d_CARDS, %d }," % (
            cstr(lv["name"]), cstr(lv["method"]), i, len(lv["cards"])))
    a("};")
    a("#define CHALLENGE_DECK_COUNT %d" % len(levels))
    a("/* v125 兼容名：app_seed_capacity() 仍用这个名字取卡表数量 */")
    a("#define CHALLENGE_PRESET_DECKS CHALLENGE_DECKS")
    a("#define CHALLENGE_PRESET_DECK_COUNT CHALLENGE_DECK_COUNT")
    a("")
    a("static const ChallengeReward CHALLENGE_REWARDS[] = {")
    for lv in levels:
        a("\t{ %s, %s, %d, %s }," % (
            cstr(lv["name"]), cstr(lv["rtype"]), lv["coin"], cstr(lv["rplant"])))
    a("};")
    a("#define CHALLENGE_REWARD_COUNT %d" % len(levels))
    a("")
    a("/* 与 CHALLENGE_LEVELS 同序的 UI 真名（本地化优先，缺失回退 MODE_LEVELS_TAB3） */")
    a("static const char *const CHALLENGE_LABELS[] = {")
    for lv in levels:
        a("\t%s," % cstr(lv["label"]))
    a("};")
    a("#define CHALLENGE_LABEL_COUNT %d" % len(levels))
    a("")
    pre_items = []
    for lv in levels:
        for row, col, n in lv["preplants"]:
            pre_items.append("\t{ %s, %d, %d, %s }," % (cstr(lv["name"]), row, col, cstr(n)))
    a("/* 开局预置植物（屋顶花盆 / 挑战关预置炮台等），按关卡名查表 */")
    a("static const TDPreplant CHALLENGE_PREPLANTS[] = {")
    L.extend(pre_items)
    a("\t{ 0, 0, 0, 0 },")   # 末尾哨兵：COUNT 只数有效条目，别放开头
    a("};")
    a("#define CHALLENGE_PREPLANT_COUNT %d" % len(pre_items))
    a("")
    a("/* ---- 运行时动态出怪：Wave.Dynamic 点数池 + Event 空投/墓碑出怪 ---- */")
    a("typedef struct {")
    a("    const char *zombie;")
    a("    int line;   /* 1-based，-1 = 随机行 */")
    a("    int col;    /* 1-based 落点列，0 = 常规右侧入场 */")
    a("    int hypno;  /* 1 = 友军（原作 Override.Hypnoses） */")
    a("} ChallengeWaveSpawn;")
    a("typedef struct {")
    a("    const char *level;")
    a("    int wave;        /* 0-based */")
    a("    int mode;        /* 0 = 按 Point 预算抽，1 = 固定 ZombieNum 抽 */")
    a("    int budget;")
    a("    int col0, row0, col1, row1;  /* SpawnPos 矩形（1-based，0=未指定） */")
    a("    int hypno;")
    a("    const char *const *pool;")
    a("    int pool_count;")
    a("    const int *costs;   /* mode=0 时每种僵尸的点数成本 */")
    a("} ChallengeDynamicWave;")
    a("")
    dyn_rows = []
    for li, lv in enumerate(levels):
        for di, d in enumerate(lv["dynamic"]):
            tag2 = "CH_D%d_%d" % (li, di)
            a("static const char *const %s_POOL[] = { %s };" % (
                tag2, ", ".join(cstr(z) for z in d["names"])))
            if d["mode"] == 0:
                a("static const int %s_COST[] = { %s };" % (
                    tag2, ", ".join(str(c) for c in d["costs"])))
                costs = tag2 + "_COST"
            else:
                costs = "0"
            dyn_rows.append("\t{ %s, %d, %d, %d, %d, %d, %d, %d, %d, %s_POOL, %d, %s }," % (
                cstr(lv["name"]), d["wave"], d["mode"], d["budget"],
                d["col0"], d["row0"], d["col1"], d["row1"], d["hypno"],
                tag2, len(d["names"]), costs))
            a("")
    a("static const ChallengeDynamicWave CHALLENGE_DYNAMIC[] = {")
    L.extend(dyn_rows)
    a("};")
    a("#define CHALLENGE_DYNAMIC_COUNT %d" % len(dyn_rows))
    a("")
    a("/* ---- 魅惑僵尸卡：卡名 -> 运行时僵尸类型 + 费用/冷却（近似） ---- */")
    a("typedef struct {")
    a("    const char *card;")
    a("    const char *zombie;")
    a("    int cost;")
    a("    float cd;")
    a("} ChallengeZombieCard;")
    all_zcards = sorted({n for lv in levels for n in lv["zcards"]})
    a("static const ChallengeZombieCard CHALLENGE_ZOMBIE_CARDS[] = {")
    for n in all_zcards:
        cost, cd = card_tuning(n)
        a("\t{ %s, %s, %d, %.2ff }," % (cstr(n), cstr(n), cost, cd))
    a("};")
    a("#define CHALLENGE_ZOMBIE_CARD_COUNT %d" % len(all_zcards))
    a("")
    a("/* ---- 波次墓碑生成事件（挑战关，结构复用 TDGraveEvent） ---- */")
    grave_rows = []
    for lv in levels:
        for wi, x0, y0, x1, y1, cnt, names in lv["graves"]:
            cells = [cstr(x) for x in names] + ["0"] * (4 - len(names))
            grave_rows.append("\t{ %s, %d, %d, %d, %d, %d, %d, %d, { %s } }," % (
                cstr(lv["name"]), wi, x0, y0, x1, y1, cnt, len(names), ", ".join(cells)))
    a("static const TDGraveEvent CHALLENGE_GRAVE_EVENTS[] = {")
    L.extend(grave_rows)
    a("};")
    a("#define CHALLENGE_GRAVE_EVENT_COUNT %d" % len(grave_rows))
    a("")
    a("#endif /* TD_CHALLENGE_LEVELS_H */")
    L, deduped = dedupe_const_arrays(L)
    with open(OUT_LEVELS, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(L) + "\n")

    # ---------------- 特殊玩法表 ----------------
    S = []
    b = S.append
    b("/* 自动生成，勿手改 —— 由 tools/gen_challenge_level.py 产出。")
    b(" * 挑战关的传送带 / 种子雨配置（复用 gameplay/conveyor_rules.c、rain_rules.c）。")
    b(" * 卡池里的植物均已过滤为 td_plant.h 中存在的名字，保证 *_level_supported() 通过。")
    b(" */")
    b("#ifndef TD_CHALLENGE_SPECIAL_H")
    b("#define TD_CHALLENGE_SPECIAL_H")
    b('#include "gameplay/conveyor_rules.h"')
    b('#include "gameplay/rain_rules.h"')
    b("")
    conv_entries, rain_entries = [], []
    for k, lv in enumerate(conv_rows):
        tag = "CH_CONV_P%d" % k
        cells = []
        for x in lv["conv_packets"]:
            cells.append("{ %s, %d, %d, %g, %d, %g }" % (
                cstr(x.get("Name")), num(x.get("Weight", 1), int, 1),
                num(x.get("MinNum", -1), int, -1),
                num(x.get("MinMagnification", 0)),
                num(x.get("MaxNum", -1), int, -1),
                num(x.get("MaxMagnification", 0))))
        b("static const RainPacketConfig %s[] = { %s };" % (tag, ", ".join(cells)))
        c = lv["conv"]
        # 源数据里有 IntervalIncreaseEvery=1 / Magnification=0 的组合，
        # 直接给 conveyor_spawn_interval 会造成间隔塌成 0，这里钳到安全值。
        interval = num(c.get("Interval", 4))
        if interval <= 0: interval = 4.0
        inc = num(c.get("IntervalIncreaseEvery", 2), int, 2)
        if inc < 1: inc = 1
        mag = num(c.get("IntervalMagnification", 0.5))
        if mag <= 0: mag = 1.0
        # 原作 ConveyorBelt.Type 有 Default / Sun 两种（Sun 会保留阳光 HUD）。
        ctype = c.get("Type")
        if ctype not in ("Default", "Sun"):
            ctype = "Default"
        conv_entries.append("\t{ %s, \"%s\", %g, %d, %g, 14, %s, %d, 0, 0, 0, 0 }," % (
            cstr(lv["name"]), ctype, interval, inc, mag, tag, len(cells)))
    b("static const ConveyorLevelConfig CHALLENGE_CONVEYOR[] = {")
    S.extend(conv_entries)
    b("\t{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },")
    b("};")
    b("#define CHALLENGE_CONVEYOR_COUNT %d" % len(conv_entries))
    b("")
    for k, lv in enumerate(rain_rows):
        tag = "CH_RAIN_P%d" % k
        cells = []
        for x in lv["rain_packets"]:
            cells.append("{ %s, %d, -1, 0, -1, 0 }" % (
                cstr(x.get("Name")), num(x.get("Weight", 1), int, 1)))
        b("static const RainPacketConfig %s[] = { %s };" % (tag, ", ".join(cells)))
        r = lv["rain"]
        rain_entries.append("\t{ %s, \"Default\", %.4ff, %.4ff, %s, %d }," % (
            cstr(lv["name"]), num(r.get("AliveTime", 30)),
            num(r.get("Interval", 6)), tag, len(cells)))
    b("static const RainLevelConfig CHALLENGE_RAIN[] = {")
    S.extend(rain_entries)
    b("\t{ 0, 0, 0, 0, 0, 0 },")
    b("};")
    b("#define CHALLENGE_RAIN_COUNT %d" % len(rain_entries))
    b("")
    b("#endif /* TD_CHALLENGE_SPECIAL_H */")
    with open(OUT_SPECIAL, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(S) + "\n")

    print("levels=%d waves=%d formats(old/new)=%d/%d methods=%s" % (
        len(levels), total_waves, len(levels) - formats, formats, methods))
    print("stats:", stats)
    print("dynamic=%d grave_events=%d zombie_cards=%d blockers=%d" % (
        sum(len(x["dynamic"]) for x in levels),
        sum(len(x["graves"]) for x in levels),
        len({n for x in levels for n in x["zcards"]}),
        stats["preplant_blockers"]))
    print("conveyor=%d rain=%d preplants=%d lines(levels/special)=%d/%d" % (
        len(conv_entries), len(rain_entries), len(pre_items), len(L), len(S)))
    print("deduped_arrays=%d" % deduped)


if __name__ == "__main__":
    main()
