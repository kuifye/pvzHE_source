#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""check_hammer.py —— v167「锤僵尸」静态校验（不依赖 VitaSDK / gcc）

校验四块，任何一块不合就 exit 1：

  A. 关卡数据
       A1 三关的关卡名 / 地图 / 波数 / 僵尸总数，逐条比对
          native/src/orig/td_hammer_levels.h 的 HAMMER_LEVELS[]
       A2 开局墓碑（EventInit / EventReady / EventStart 里的
          GravestoneCreateRandom）逐条比对 HAMMER_START_GRAVES[]
       A3 每波僵尸数：pck 的 GravestoneSpawnZombie 合计 vs
          td_minigame_levels.h 的 MINIGAME_DYNAMIC（mode=1 的 budget）
       A4 每波墓碑生成：pck 的 GravestoneCreateRandom vs
          MINIGAME_GRAVE_EVENTS
  B. 美术资源  work/vase_art_report.json 的 WhackZombie clip + 11 页 PNG
               的页数 / IHDR 尺寸 + vase_art_catalog.h 的 VASE_WHACK_* 宏
  C. 接线      源码里该有的调用 / 声明 / 构建项都在
  D. 括号平衡  本轮动过的 .c/.h 花括号 / 圆括号计数配平

用法：python3 tools/check_hammer.py [-v]
"""
import io
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

PCK_REL = ("resources/hybrid_game/"
           "植物大战僵尸杂交版发布版0.30.0.Csharp.pck")
HEADER = os.path.join(ROOT, "native", "src", "orig", "td_hammer_levels.h")
MINIGAME = os.path.join(ROOT, "native", "src", "orig", "td_minigame_levels.h")
ART_REPORT = os.path.join(ROOT, "work", "vase_art_report.json")
ART_CATALOG = os.path.join(ROOT, "native", "src", "animation",
                           "vase_art_catalog.h")
ART_DIR = os.path.join(ROOT, "native", "assets", "game", "vase")
SRC = os.path.join(ROOT, "native", "src")

LEVELS = ["MiniGames_Level14_1", "MiniGames_Level14_2", "MiniGames_Level14_3"]
INIT_PHASES = ("EventInit", "EventReady", "EventStart")
FRAMES_PER_PAGE = 4

VERBOSE = "-v" in sys.argv
fails = []
warns = []


def fail(msg):
    fails.append(msg)


def ok(msg):
    if VERBOSE:
        print("  ok   " + msg)


def read_text(path):
    return io.open(path, encoding="utf-8").read()


def rel(path):
    return os.path.relpath(path, ROOT).replace("\\", "/")


def png_size(path):
    with open(path, "rb") as f:
        head = f.read(24)
    if len(head) < 24 or head[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    if head[12:16] != b"IHDR":
        return None
    return int.from_bytes(head[16:20], "big"), int.from_bytes(head[20:24], "big")


# ------------------------------------------------------- A. 关卡数据比对 ----

def pck_levels():
    """从 pck 重算三关的真值。"""
    from pvztool.formats.pck_tool import Pck
    pck = Pck(os.path.join(ROOT, *PCK_REL.split("/")))
    out = []
    for name in LEVELS:
        rel_path = "Asset/Config/Level/TowerDefense/MiniGames/%s.json" % name
        e = pck.find(rel_path)
        if e is None:
            fail("pck 里找不到 %s" % rel_path)
            return []
        j = json.loads(pck.read(e).decode("utf-8-sig"))
        waves = ((j.get("WaveManager") or {}).get("Wave")) or []

        per_wave = []
        grave_events = []       # (wave, x0, y0, x1, y1, num)
        for wi, w in enumerate(waves):
            c = 0
            for ev in (w.get("Event") or []):
                en = ev.get("EventName")
                v = ev.get("Value") or {}
                if en == "GravestoneSpawnZombie":
                    c += int(v.get("ZombieNum") or 0)
                elif en == "GravestoneCreateRandom":
                    gp = v.get("GravestonePos") or {}
                    grave_events.append((wi, int(gp.get("x") or 0),
                                         int(gp.get("y") or 0),
                                         int(gp.get("z") or 0),
                                         int(gp.get("w") or 0),
                                         int(v.get("GravestoneNum") or 0)))
            per_wave.append(c)

        start = []
        ev_root = j.get("Event") or {}
        for phase in INIT_PHASES:
            for item in (ev_root.get(phase) or []):
                if item.get("EventName") != "GravestoneCreateRandom":
                    continue
                v = item.get("Value") or {}
                gp = v.get("GravestonePos") or {}
                start.append({
                    "phase": phase,
                    "num": int(v.get("GravestoneNum") or 0),
                    "x0": int(gp.get("x") or 0), "y0": int(gp.get("y") or 0),
                    "x1": int(gp.get("z") or 0), "y1": int(gp.get("w") or 0),
                })

        out.append({
            "name": name,
            "map": str(j.get("Map") or ""),
            "waves": len(waves),
            "zombies": sum(per_wave),
            "per_wave": per_wave,
            "grave_events": grave_events,
            "start": start,
        })
    return out


def read_header():
    src = read_text(HEADER)
    lv = []
    m = re.search(r"static const HammerLevelInfo HAMMER_LEVELS\[\] = \{(.*?)\n\};",
                  src, re.S)
    if not m:
        fail("td_hammer_levels.h 里找不到 HAMMER_LEVELS[]")
    else:
        for r in re.finditer(r'\{\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,\s*"([^"]*)"\s*,'
                             r'\s*(\d+)\s*,\s*(\d+)\s*\}', m.group(1)):
            lv.append({"name": r.group(1), "label": r.group(2),
                       "map": r.group(3), "waves": int(r.group(4)),
                       "zombies": int(r.group(5))})
    gr = []
    m = re.search(r"static const HammerStartGrave HAMMER_START_GRAVES\[\] = \{(.*?)\n\};",
                  src, re.S)
    if not m:
        fail("td_hammer_levels.h 里找不到 HAMMER_START_GRAVES[]")
    else:
        for r in re.finditer(r'\{\s*"([^"]*)"\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,'
                             r'\s*(\d+)\s*,\s*(\d+)\s*,\s*"([^"]*)"\s*\}', m.group(1)):
            gr.append({"level": r.group(1), "num": int(r.group(2)),
                       "x0": int(r.group(3)), "y0": int(r.group(4)),
                       "x1": int(r.group(5)), "y1": int(r.group(6)),
                       "names": [r.group(7)]})
    return lv, gr


def read_minigame_tables():
    """从小游戏表里取 (每关每波 budget 合计, 墓碑事件集合)。"""
    src = read_text(MINIGAME)
    dyn = {}
    m = re.search(r"static const MinigameDynamicWave MINIGAME_DYNAMIC\[\] = \{(.*?)\n\};",
                  src, re.S)
    if not m:
        fail("td_minigame_levels.h 里找不到 MINIGAME_DYNAMIC[]")
        m = None
    if m:
        for r in re.finditer(r'\{\s*"([^"]*)"\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,',
                             m.group(1)):
            level, wave, mode, budget = r.group(1), int(r.group(2)), int(r.group(3)), int(r.group(4))
            if level not in LEVELS or mode != 1:
                continue
            dyn.setdefault(level, {}).setdefault(wave, 0)
            dyn[level][wave] += budget
    gra = {}
    m = re.search(r"static const TDGraveEvent MINIGAME_GRAVE_EVENTS\[\] = \{(.*?)\n\};",
                  src, re.S)
    if not m:
        fail("td_minigame_levels.h 里找不到 MINIGAME_GRAVE_EVENTS[]")
        m = None
    if m:
        for r in re.finditer(r'\{\s*"([^"]*)"\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,'
                             r'\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,',
                             m.group(1)):
            level = r.group(1)
            if level not in LEVELS:
                continue
            gra.setdefault(level, []).append(
                (int(r.group(2)), int(r.group(3)), int(r.group(4)),
                 int(r.group(5)), int(r.group(6)), int(r.group(7))))
    return dyn, gra


def check_levels():
    print("[A] 关卡数据 vs pck")
    exp = pck_levels()
    if not exp:
        return
    lv, gr = read_header()

    # ---- A1 元信息 ----
    if len(lv) != 3:
        fail("HAMMER_LEVELS[] 应有 3 条，实际 %d" % len(lv))
    lm = {x["name"]: x for x in lv}
    for e in exp:
        h = lm.get(e["name"])
        if not h:
            fail("HAMMER_LEVELS[] 缺 %s" % e["name"])
            continue
        if h["map"] != e["map"]:
            fail("%s 地图 %r != pck %r" % (e["name"], h["map"], e["map"]))
        if h["waves"] != e["waves"]:
            fail("%s 波数 %d != pck %d" % (e["name"], h["waves"], e["waves"]))
        if h["zombies"] != e["zombies"]:
            fail("%s 僵尸数 %d != pck %d" % (e["name"], h["zombies"], e["zombies"]))
        ok("%s %s %d 波 / %d 只" % (e["name"], e["map"], e["waves"], e["zombies"]))

    # ---- A2 开局碑 ----
    gm = {}
    for g in gr:
        gm.setdefault(g["level"], []).append(g)
    for e in exp:
        got = gm.get(e["name"], [])
        want = e["start"]
        if len(got) != len(want):
            fail("%s 开局碑条数 %d != pck %d" % (e["name"], len(got), len(want)))
            continue
        for a, b in zip(got, want):
            if (a["num"], a["x0"], a["y0"], a["x1"], a["y1"]) != \
               (b["num"], b["x0"], b["y0"], b["x1"], b["y1"]):
                fail("%s 开局碑不一致：头文件 %r vs pck %r" % (e["name"], a, b))
                break
        if VERBOSE and want:
            ok("%s 开局碑 %d @(%d,%d)-(%d,%d) [%s]"
               % (e["name"], want[0]["num"], want[0]["x0"], want[0]["y0"],
                  want[0]["x1"], want[0]["y1"], want[0]["phase"]))

    # ---- A3 每波僵尸数 vs MINIGAME_DYNAMIC ----
    dyn, grave = read_minigame_tables()
    for e in exp:
        got = dyn.get(e["name"], {})
        bad = []
        for wi, want in enumerate(e["per_wave"]):
            have = got.get(wi, 0)
            if have != want:
                bad.append((wi, want, have))
        if bad:
            fail("%s 每波僵尸数与 MINIGAME_DYNAMIC 不一致（前 5 条）：%r"
                 % (e["name"], bad[:5]))
        else:
            ok("%s 每波僵尸数 %d 波全对（合计 %d）"
               % (e["name"], len(e["per_wave"]), e["zombies"]))
        if len(got) != len(e["per_wave"]):
            warns.append("%s MINIGAME_DYNAMIC 有 %d 个波次条目，pck 有 %d 波"
                         % (e["name"], len(got), len(e["per_wave"])))

    # ---- A4 每波墓碑事件 vs MINIGAME_GRAVE_EVENTS ----
    for e in exp:
        have = set(grave.get(e["name"], []))
        want = set(e["grave_events"])
        missing = want - have
        extra = have - want
        if missing:
            fail("%s MINIGAME_GRAVE_EVENTS 缺 %d 条墓碑事件：%r"
                 % (e["name"], len(missing), sorted(missing)[:3]))
        if extra:
            fail("%s MINIGAME_GRAVE_EVENTS 多出 %d 条不存在的墓碑事件：%r"
                 % (e["name"], len(extra), sorted(extra)[:3]))
        if not missing and not extra:
            ok("%s 波内墓碑事件 %d 条一致" % (e["name"], len(want)))


# ------------------------------------------------------- B. 美术资源校验 ----

def check_art():
    print("[B] WhackZombie 帧条")
    if not os.path.exists(ART_REPORT):
        fail("缺 %s（先跑 tools/bake_vase_art.py）" % rel(ART_REPORT))
        return
    rep = json.loads(io.open(ART_REPORT, encoding="utf-8").read())
    h = (rep.get("hammers") or {}).get("WhackZombie")
    if not h:
        fail("报告里缺 WhackZombie clip")
        return
    frames = h["frames"]
    cw, ch = h["canvas"][2], h["canvas"][3]
    if frames != 41:
        fail("WhackZombie 帧数应为 41（Hammer.res 的 [5,45]），实际 %d" % frames)

    stem = os.path.basename(h["path"])[:-4]
    got = sorted(p for p in os.listdir(ART_DIR) if p.startswith(stem + "__part"))
    want_pages = (frames + FRAMES_PER_PAGE - 1) // FRAMES_PER_PAGE
    if len(got) != want_pages:
        fail("%s 应有 %d 页，实际 %d 页" % (stem, want_pages, len(got)))
    for n, fn in enumerate(got):
        size = png_size(os.path.join(ART_DIR, fn))
        if size is None:
            fail("%s 不是合法 PNG" % fn)
            continue
        in_page = min(FRAMES_PER_PAGE, frames - n * FRAMES_PER_PAGE)
        exp = (cw * in_page, ch)
        if size != exp:
            fail("%s 尺寸 %r != 期望 %r（%d 帧 × %dx%d）"
                 % (fn, size, exp, in_page, cw, ch))

    cat = read_text(ART_CATALOG)

    def numdef(key):
        m = re.search(r"#define\s+%s\s+(-?[\d.]+)f?" % key, cat)
        return float(m.group(1)) if m else None

    checks = [("VASE_WHACK_W", cw), ("VASE_WHACK_H", ch),
              ("VASE_WHACK_FRAMES", frames),
              ("VASE_WHACK_OX", h["canvas"][0]),
              ("VASE_WHACK_OY", h["canvas"][1])]
    for key, want in checks:
        got_n = numdef(key)
        if got_n is None or int(got_n) != int(want):
            fail("vase_art_catalog.h 的 %s = %r，应为 %r" % (key, got_n, want))
        elif VERBOSE:
            ok("%s = %d" % (key, int(got_n)))
    if 'VASE_WHACK_PATH' not in cat:
        fail("vase_art_catalog.h 缺 VASE_WHACK_PATH")
    print("    %d 页 PNG（%d 帧 × %dx%d）；catalog 宏对齐" % (len(got), frames, cw, ch))


# ----------------------------------------------------------- C. 接线校验 ----

def has(path, needle, note):
    full = os.path.join(SRC, path.replace("/", os.sep))
    if not os.path.exists(full):
        fail("缺文件 %s" % path)
        return
    if needle not in read_text(full):
        fail("%s 里找不到 %r（%s）" % (path, needle, note))
    else:
        ok("%s ← %s" % (path, note))


def check_wiring():
    print("[C] 接线")
    has("battle/battle_hammer.h", "int hammer_is_mode(const char *name);", "模式判定声明")
    has("battle/battle_hammer.h", "void hammer_prepare(Game *world", "开局铺碑声明")
    has("battle/battle_hammer.h", "int hammer_strike(Game *world", "起锤声明")
    has("battle/battle_hammer.h", "void hammer_tick(Game *world", "每帧推进声明")
    has("battle/battle_hammer.h", "void hammer_pos(const Game *world", "位置查询声明")
    has("battle/battle_hammer.h", "HAMMER_DAMAGE     400.0f", "伤害 400")
    has("battle/battle_hammer.h", "HAMMER_BOX_W      S(40.0f)", "命中盒 40x80")

    has("battle/battle_hammer.c", "audio_sfx_play(\"Swing\")", "起锤播 Swing")
    has("battle/battle_hammer.c", "audio_sfx_play(\"Bonk\")", "命中播 Bonk")
    has("battle/battle_hammer.c", "HAMMER_SUN_CHANCE", "掉阳光 10%")
    has("battle/battle_hammer.c", "battle_world_spawn_grave_kind", "开局铺碑落地")

    has("battle/battle_internal.h", "int    hammer_mode;", "Game.hammer_mode")
    has("battle/battle_internal.h", "float  hammer_t;", "Game.hammer_t")

    has("battle/battle.c", "hammer_is_mode(g_level->name)", "battle_start 判模式")
    has("battle/battle.c", "hammer_prepare(&g, g_level->name, rnd)", "battle_start 铺碑")
    has("battle/battle.c", "hammer_tick(&g, dt, &hammer_effects)", "battle_tick 推进")
    has("battle/battle.c", "static int hammer_hurt(Zombie *z, float dmg)", "伤害回调")
    has("battle/battle.c", "static void hammer_kill(Zombie *z)", "秒杀回调")

    has("battle/battle_wave.c", "hammer_is_mode(level->name)", "波次识别锤僵尸关")
    has("battle/battle_wave.c", "grave_pick_any(world, &gr, &gc", "从墓碑挑位置")
    has("battle/battle_wave.c", "TD_DANCER_RISE_SEC", "复用出土演出")

    has("battle/battle_input.c", "hammer_aim(world, (float)frame->pointer_x", "锤子跟随指针")
    has("battle/battle_input.c", "hammer_strike(world, (float)sx", "触屏按下挥锤")
    has("battle/battle_actions.c", "hammer_pos(ctx->world, &hx, &hy)", "✕ 键挥锤")
    has("battle/battle_render.c", "static void draw_hammer_cursor(", "画锤子")
    has("battle/battle_render.c", "draw_hammer_cursor(world);", "锤子入绘制序列")
    has("battle/battle_render.c", "VASE_WHACK_OX", "锤子画布偏移")

    cm = read_text(os.path.join(ROOT, "native", "CMakeLists.txt"))
    if "src/battle/battle_hammer.c" not in cm:
        fail("native/CMakeLists.txt 缺 src/battle/battle_hammer.c")
    else:
        ok("CMakeLists ← 源文件")
    if "assets/game/vase/*.png" not in cm:
        fail("native/CMakeLists.txt 的 VASE_ARGS glob 不见了")
    else:
        ok("CMakeLists ← PNG glob（WhackZombie 自动进包）")


# --------------------------------------------------------- D. 括号平衡 ----

FILES = [
    "battle/battle_hammer.c", "battle/battle_hammer.h",
    "battle/battle.c", "battle/battle_internal.h",
    "battle/battle_wave.c", "battle/battle_input.c",
    "battle/battle_actions.c", "battle/battle_render.c",
    "orig/td_hammer_levels.h",
]


def strip_code(src):
    out, i, n = [], 0, len(src)
    while i < n:
        c = src[i]
        if c == "/" and i + 1 < n and src[i + 1] == "/":
            while i < n and src[i] != "\n":
                i += 1
        elif c == "/" and i + 1 < n and src[i + 1] == "*":
            i += 2
            while i + 1 < n and not (src[i] == "*" and src[i + 1] == "/"):
                i += 1
            i += 2
        elif c == '"' or c == "'":
            q = c
            i += 1
            while i < n and src[i] != q:
                if src[i] == "\\":
                    i += 1
                i += 1
            i += 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def check_braces():
    print("[D] 括号平衡")
    bad = 0
    for f in FILES:
        full = os.path.join(SRC, f.replace("/", os.sep))
        if not os.path.exists(full):
            fail("缺文件 %s" % f)
            bad += 1
            continue
        src = strip_code(read_text(full))
        for a, b, name in (("{", "}", "花括号"), ("(", ")", "圆括号")):
            if src.count(a) != src.count(b):
                fail("%s %s不平衡：%d 个 %s vs %d 个 %s"
                     % (f, name, src.count(a), a, src.count(b), b))
                bad += 1
    if not bad:
        print("    %d 个文件括号全部配平" % len(FILES))


def main():
    print("v167 锤僵尸静态校验 —— %s" % rel(ROOT))
    check_levels()
    check_art()
    check_wiring()
    check_braces()

    for w in warns:
        print("  warn  " + w)
    if fails:
        print("\nFAIL（%d 项）" % len(fails))
        for f in fails:
            print("  ✗ " + f)
        return 1
    print("\nPASS  关卡数据 / 美术资源 / 接线 / 括号 全部通过")
    return 0


if __name__ == "__main__":
    sys.exit(main())
