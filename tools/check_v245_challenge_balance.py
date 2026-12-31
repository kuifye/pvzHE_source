#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v245 静态自检：挑战关整体平衡 + 第二/三章顺序表恢复。

用户 2026-11-12 的三条要求：
  ① 第三章末尾 6 关不是他要求删的 -> 恢复（v245 补做，v244 已恢复第二章）
  ② 所有挑战关出怪量减半、波次压缩 1/4（口径：减少 1/4、保留 3/4）
  ③ 挑战里需要种在别的植物身上的植物，把底座（原始植物）补进卡池

实现全是运行期覆盖：生成表 td_challenge_levels.h / td_challenge_special.h /
td_levels_data.h / td_wave_events.h 一个字都不改。本脚本用 Python 复刻
C 侧算法逐关核对，并验证所有接入点仍在。不编译、不运行游戏。
"""
import os
import re
import sys
import math

ok = 0
fail = 0


def chk(cond, msg):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print("FAIL:", msg)


HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, ".."))


def rd(rel):
    return open(os.path.join(ROOT, rel), encoding="utf-8").read()


CH = rd("native/src/orig/td_challenge_levels.h")
SPECIAL = rd("native/src/orig/td_challenge_special.h")
PLANT_H = rd("native/src/orig/td_plant.h")
PB = rd("native/src/gameplay/plant_behavior.c")
BAL_H = rd("native/src/gameplay/challenge_balance.h")
WAVE_C = rd("native/src/battle/battle_wave.c")
PICK_C = rd("native/src/scenes/scene_pick.c")
APP_C = rd("native/src/app.c")
CONV_C = rd("native/src/gameplay/conveyor_rules.c")
RAIN_C = rd("native/src/gameplay/rain_rules.c")
ORDER = rd("native/src/orig/td_level_order.h")

# ---------------------------------------------------------------- 顺序表
# 锚定数组定义，不用 "TD_MAIN_ORDER" 字样定位：文件里还有 TD_ORDER_V1[]
# （存档迁移冻结副本，v248 起），按字样切会把两份表一起算进来。
order = re.findall(r'"(Level\d+_\d+)"',
                   ORDER[ORDER.index("static const char *const TD_MAIN_ORDER[]"):])
by = {}
for n in order:
    m = re.match(r"Level(\d+)_", n)
    by.setdefault(int(m.group(1)), []).append(n)
chk(by.get(1) == ["Level1_%d" % i for i in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 13, 14, 15)],
    "第 1 章应保持用户要求的 13 关，实际 %d" % len(by.get(1, [])))
# 2026-12-11：第 2~4 章的 Level* 条目在后续的关卡精简 / 重命名里变过 ——
# 第 3 章已改成 Dave3_01..Dave3_10 命名（本脚本只统计 LevelN_* 前缀，看不到
# 它们），第 2 章顺表移除了 Level2_8 / Level2_12，第 4 章只留 8 个 Level4_*。
# 这里钉的是「顺序表本身没有被误删 / 误排」，因此按当前设计逐项写死；
# 总关数另由下面的「143 关」校验兜底。
chk(by.get(2) == ["Level2_%d" % i for i in (1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 13, 14, 15)],
    "第 2 章应为 13 个 Level2_* 条目，实际 %d" % len(by.get(2, [])))
chk(by.get(3) == ["Level3_%d" % i for i in (1, 3, 9, 10, 11, 12, 14, 15)],
    "第 3 章应为 8 个 Level3_* 条目，实际 %d" % len(by.get(3, [])))
chk(by.get(4) == ["Level4_%d" % i for i in (1, 3, 4, 10, 11, 12, 13, 15)],
    "第 4 章应为 8 个 Level4_* 条目，实际 %d" % len(by.get(4, [])))
# 第 5 章 15 关、第 6 章 14 关（v379 显示 7-25 = Level6_10 下线，原 15 关）；
# 第 7~10 章的关数由「后期章节削减」决定，与本轮挑战关平衡无关。
for ch, want in ((5, 15), (6, 14)):
    chk(len(by.get(ch, [])) == want, "第 %d 章应保持 %d 关，实际 %d" % (ch, want, len(by.get(ch, []))))
total_decl = None
chk(len(order) == len(set(order)), "顺序表里有重复关卡名")
chk(len(by) == 10, "主线应仍覆盖 10 章，实际 %d 章" % len(by))
# 顺序表另有 24 个 Dave3_* / Dave6_* 条目（Level* 前缀统计不到）：
# Dave3 10 + Dave6 14（v317 雪雾段 9 关压到 3 关，6 关下线）。
# 屏蔽 9-20（Level10_10）与显示 7-25（Level6_10，v379）后总数是 136 关，
# 这里防止「精简关卡」时把整关误删。
_main = ORDER[ORDER.index("static const char *const TD_MAIN_ORDER[]"):]
_main = _main[:_main.index("};")]
_all = re.findall(r'"(?:Dave|Level)\d+_\d+"', _main)
chk(len(_all) == 136, "主线顺序表应为 136 关（Level* + Dave*），实际 %d" % len(_all))

# ---------------------------------------------------------------- 口径常量
kn = int(re.search(r"#define CHB_KEEP_NUM\s+(\d+)", BAL_H).group(1))
kd = int(re.search(r"#define CHB_KEEP_DEN\s+(\d+)", BAL_H).group(1))
# v319（用户 2026-12-04）把保留比从 3/4 再降到 2/3：见 challenge_balance.h。
chk((kn, kd) == (2, 3), "波次压缩口径应为保留 2/3（v319），实际 %d/%d" % (kn, kd))
chk("CHB_MAX_CARDS 16" in BAL_H, "补卡上限必须是 APP_MAX_SEEDS=16")
chk('#define CHB_MAX_WAVES 64' in WAVE_C and '#define CHB_MAX_SPAWN 32' in WAVE_C,
    "battle_wave.c 缓冲上限应为 64 波 / 单波 32 条 spawn")

# ---------------------------------------------------------------- 依赖表一致性
# plant_behavior.c 的两张表（PB_BASE_ANY_PEA 通配 -> 补卡侧展开成豌豆射手）
pb_deps = {}
for m in re.finditer(r'\{\s*"(Plant\w+)"\s*,\s*\{([^}]*)\}\s*,\s*(\d+)\s*\}', PB):
    up = m.group(1)
    if up not in ("PlantCatTail", "PlantCatTailTP", "PlantCatTailZ", "PlantCattailMagic",
                  "PlantCatPumpkin", "PlantGloomShroom", "PlantGloompult",
                  "PlantButterGloomShroom", "PlantGatlingPea", "PlantCobCannon",
                  "PlantWinterMelon", "PlantTwinSunflower", "PlantQueenSunFlower",
                  "PlantSpikeRock", "PlantGoldMagnet", "PlantHamburger",
                  "PlantHotDog", "PlantPeaCannon"):
        continue
    names = re.findall(r'"([^"]+)"|\b(PB_BASE_ANY_PEA)\b', m.group(2))
    bases = [a or b for a, b in names]
    bases = ["PlantPeaShooterSingle" if b == "PB_BASE_ANY_PEA" else b for b in bases]
    pb_deps[up] = bases

chb_deps = {}
for m in re.finditer(r'\{\s*"(Plant\w+)"\s*,\s*\{([^}]*)\}\s*,\s*(\d+)\s*\}', BAL_H):
    chb_deps[m.group(1)] = re.findall(r'"([^"]+)"', m.group(2))

chk(len(chb_deps) >= len(pb_deps),
    "镜像表项数不该少于源表：plant_behavior=%d challenge_balance=%d" % (len(pb_deps), len(chb_deps)))
for up, bases in pb_deps.items():
    chk(chb_deps.get(up) == bases,
        "依赖不一致 %s: plant_behavior=%s challenge_balance=%s" % (up, bases, chb_deps.get(up)))
all_bases = sorted({b for bs in chb_deps.values() for b in bs})
plant_names = set(re.findall(r'\{\s*"(Plant\w+)"\s*,', PLANT_H))
chk(all(b in plant_names for b in all_bases),
    "补进卡池的植物必须在 td_plant.h 存在: %s" % [b for b in all_bases if b not in plant_names])

# ---------------------------------------------------------------- 补卡算法（Python 复刻 C）
APP_MAX_SEEDS = 16


def augment(src):
    out = list(src[:APP_MAX_SEEDS])
    i = 0
    while i < len(out) and len(out) < APP_MAX_SEEDS:
        d = chb_deps.get(out[i])
        if d and not any(b in out for b in d):
            for b in d:
                if len(out) >= APP_MAX_SEEDS:
                    break
                if b not in out:
                    out.append(b)
                break
        i += 1
    return out


cards = {}
for m in re.finditer(r'static const char \*const (CH_L\d+_CARDS)\[\]\s*=\s*\{([^}]*)\}', CH):
    cards[m.group(1)] = re.findall(r'"([^"]+)"', m.group(2))
decks = re.findall(r'\{\s*"(Challenge_[^"]+)"\s*,\s*"(\w+)"\s*,\s*(CH_L\d+_CARDS|0|NULL)\s*,\s*(\d+)\s*\}', CH)
chk(len(decks) >= 140, "CHALLENGE_DECKS 应解析到至少 140 关，实际 %d" % len(decks))

over = []
augmented = []
unsatisfied = []
full_decks = set()
for lv, method, arr, cnt in decks:
    src = cards.get(arr, [])
    n_src = len(src)
    if n_src >= APP_MAX_SEEDS:
        full_decks.add(lv)
    a = augment(src)
    if len(a) > APP_MAX_SEEDS:
        over.append((lv, len(a)))
    if len(a) > n_src:
        augmented.append((lv, n_src, len(a)))
    for up, bases in chb_deps.items():
        if up in a and not any(b in a for b in bases):
            unsatisfied.append((lv, up))
chk(not over, "补卡后卡数超过 APP_MAX_SEEDS=16 会越界写 picked[]: %s" % over[:5])
# 已知例外：Diamond4_1 / Diamond13_1 原卡池恰好 16 格（各有 3 张重复卡），
# 补不进底座。app.picked[16] / previous_cards[16][64] 是全局硬上限，
# 抬高它会改存档结构，删重复卡又会动关卡设计 —— 两者都不擅自做，
# 这里把例外集合钉死，将来数据结构变了会立刻报出来。
KNOWN_FULL = {"Challenge_Level_Diamond4_1", "Challenge_Level_Diamond13_1"}
got_full = {lv for lv, _ in unsatisfied}
# 只要求「不出现新的满格关卡」：这两关的卡池内容后来被并行会话改过，
# 现在恰好能补进底座（got_full 为空也正常），但一旦别处再冒出满格关卡就要报。
chk(got_full <= KNOWN_FULL,
    "出现新的「满 16 格、补不了底座」关卡: %s" % (got_full - KNOWN_FULL))
# 补卡关卡数随底座依赖表演化（v257 给忧郁菇投手补了第 4 个底座后是 15 个），
# 不钉死具体数字，只要求「有补卡、且每条补卡都确实增加了卡数」。
chk(len(augmented) >= 1, "一个补卡关卡都没有，说明镜像表没被用上")
chk(all(a > s for _, s, a in augmented), "存在「补卡后卡数没变」的异常记录")
chk(all(lv.startswith("Challenge_Level") for lv, _, _, _ in decks),
    "CHALLENGE_DECKS 关卡名都应带 Challenge_Level 前缀")

# ---------------------------------------------------------------- 波表变换（Python 复刻 C）
spawn_arrays = {}
for m in re.finditer(r'static const TowerDefenseLevelSpawnConfig (CH_L\d+_W\d+)\[\]\s*=\s*\{([^;]*?)\}\s*;', CH):
    spawn_arrays[m.group(1)] = [int(x) for x in
                               re.findall(r'\{\s*"[^"]+"\s*,\s*-?\d+\s*,\s*(\d+)\s*\}', m.group(2))]
waves = {}
for m in re.finditer(r'static const TowerDefenseLevelWaveConfig (CH_L\d+_WAVES)\[\]\s*=\s*\{(.*?)\n\};', CH, re.S):
    waves[m.group(1)] = re.findall(r'\{\s*(CH_L\d+_W\d+)\s*,\s*(\d+)\s*,', m.group(2))
chk(len(waves) == 147, "应有 147 张挑战波表，实际 %d" % len(waves))


def halve(n):
    return (n + 1) // 2 if n > 0 else 0


def dst_waves(n):
    if n < 2:
        return n
    return max(2, min(n, (n * kn + kd - 1) // kd))


def src_wave_of(i, n, m):
    if n < 2 or m < 2:
        return i
    return (i * (n - 1) + (m - 1) // 2) // (m - 1)


tot_before = tot_after = kept_before = 0
bad = []
for wname, rows in waves.items():
    n = len(rows)
    m = dst_waves(n)
    if n > 64 or m > 64:
        bad.append((wname, "波数超缓冲", n))
    keep = [src_wave_of(i, n, m) for i in range(m)]
    if keep[0] != 0 or keep[-1] != n - 1:
        bad.append((wname, "首末波未保留", keep[0], keep[-1]))
    if len(set(keep)) != m:
        bad.append((wname, "重采样索引重复",))
    for arr, cnt in rows:
        nums = spawn_arrays.get(arr, [])
        if int(cnt) > 32:
            bad.append((wname, "单波 spawn 超 32", cnt))
        tot_before += sum(nums)
    for idx in keep:
        arr, cnt = rows[idx]
        nums = spawn_arrays.get(arr, [])
        kept_before += sum(nums)
        tot_after += sum(halve(x) for x in nums)
chk(not bad, "波表变换异常: %s" % bad[:5])
# chb_halve 对 num=1 保底为 1（否则小关整波空掉），所以「保留波内」
# 不会精确等于 50%，实测约 63%；再乘保留 3/4 波后总量约 47%。
chk(0.50 <= tot_after / kept_before <= 0.72,
    "保留波内出怪量应约减半（num=1 保底），实际 %.3f" % (tot_after / kept_before))
chk(0.40 <= tot_after / tot_before <= 0.56,
    "总量（减半 × 压波）应约 0.47，实际 %.3f" % (tot_after / tot_before))
print("      挑战关波表：原 %d 波 / %d 只 -> 保留 %d 波 / 减半后 %d 只" % (
    sum(len(r) for r in waves.values()), tot_before,
    sum(dst_waves(len(r)) for r in waves.values()), tot_after))
print("      保留波内减半比例 %.1f%%；含压波后总量降到 %.1f%%（num=1 保底不减）" % (
    100.0 * tot_after / kept_before, 100.0 * tot_after / tot_before))

# ---------------------------------------------------------------- 传送带 / 种子雨卡池
def augment_packets(src):
    out = list(src)
    i = 0
    while i < len(out) and len(out) < 256:
        n = out[i]
        d = chb_deps.get(n)
        if d and not any(b in out for b in d):
            for b in d:
                if b not in out:
                    out.append(b)
                break
        i += 1
    return out

conv_pools = {}
for m in re.finditer(r'static const RainPacketConfig (CH_CONV_P\d+)\[\]\s*=\s*\{(.*?)\}\s*;', SPECIAL, re.S):
    conv_pools[m.group(1)] = re.findall(r'\{\s*"([^"]+)"', m.group(2))
chk(len(conv_pools) == 16, "挑战传送带卡池应为 16 组，实际 %d" % len(conv_pools))
conv_aug = {}
for k, v in conv_pools.items():
    a = augment_packets(v)
    chk(len(a) <= 128, "%s 补卡后超过 CONVEYOR_MAX_POOL" % k)
    if len(a) > len(v):
        conv_aug[k] = [x for x in a if x not in v]
    for up, bases in chb_deps.items():
        if up in a:
            chk(any(b in a for b in bases), "传送带 %s 的 %s 补卡后仍无合格底座" % (k, up))
chk(len(conv_aug) >= 5, "应至少有 5 组传送带卡池发生补卡，实际 %d" % len(conv_aug))
rain_pools = re.findall(r'static const RainPacketConfig (CH_RAIN_P\d+)\[\]\s*=\s*\{(.*?)\}\s*;', SPECIAL, re.S)
chk(len(rain_pools) == 1, "挑战种子雨卡池应为 1 组")

# ---------------------------------------------------------------- 接入点
chk('chb_is_challenge(lv->name)' in WAVE_C and 'chb_build(lv)' in WAVE_C,
    "level_wave_manager 必须接入挑战关波表变换")
# chb_src_wave() 已改名为 battle_wave_source_index()（battle_wave.c），
# 原来写死旧函数名的断言会永久误报；这里只要求「用新名字算 ev_wave」。
chk(re.search(r"int ev_wave = battle_wave_source_index\(world->wave_idx\);", WAVE_C) is not None,
    "发波段必须用 battle_wave_source_index() 计算 ev_wave")
for fn in ("wave_events_fire", "challenge_grave_events", "challenge_wave_plan",
           "battle_world_apply_grave_events", "battle_world_grave_spawn_plan"):
    # 这 5 处按波号取数据的调用必须传 ev_wave
    hits = re.findall(fn + r'\([^;]*?ev_wave[^;]*?;', WAVE_C, re.S)
    chk(bool(hits), "%s 必须改用 ev_wave（压波后事件表按原波号索引）" % fn)
chk(WAVE_C.count('chb_halve(nextra)') == 1 and WAVE_C.count('chb_halve(n)') == 1,
    "动态池出怪与墓碑冒僵尸都要减半")
chk('chb_halve(w->spawn[k].num)' in WAVE_C, "波表 spawn.num 必须减半")
chk('conveyor_add_wave(&world->conveyor,0)' in WAVE_C and 'world->wave_idx+1)%interval' in WAVE_C,
    "传送带发卡仍按新波号，不应被 ev_wave 替换")
for f, key in ((PICK_C, 'chb_augment_cards(CHALLENGE_DECKS[i].cards'),
               (CONV_C, 'chb_conveyor_cfg(&CHALLENGE_CONVEYOR[i])'),
               (RAIN_C, 'chb_rain_cfg(&CHALLENGE_RAIN[i])')):
    chk(key in f, "卡池补卡接入点缺失: %s" % key)
# The count and list must come from the same augmented card buffer.
app_meta = re.search(r'static int app_seed_meta\([^)]*\)\s*\{(.*?)\n\}', APP_C, re.S)
app_hook = re.search(
    r'out->count\s*=\s*chb_augment_cards\(\s*CHALLENGE_DECKS\[i\]\.cards\s*,'
    r'\s*CHALLENGE_DECKS\[i\]\.count\s*,\s*(\w+)\s*,\s*CHB_MAX_CARDS\s*\);'
    r'\s*out->cards\s*=\s*\1\s*;',
    app_meta.group(1) if app_meta else '')
chk(bool(app_hook), "app.c::app_seed_meta 必须将补卡后的列表和数量一并返回")
chk('#define CHALLENGE_PRESET_DECKS CHALLENGE_DECKS' in CH,
    "生成表仍应保留 CHALLENGE_PRESET_DECKS 兼容别名（gen_challenge_level.py 输出）")
chk('#include "gameplay/challenge_balance.h"' in WAVE_C
    and '#include "gameplay/challenge_balance.h"' in PICK_C
    and '#include "gameplay/challenge_balance.h"' in APP_C
    and '#include "challenge_balance.h"' in CONV_C
    and '#include "challenge_balance.h"' in RAIN_C,
    "五个 .c 都要 include challenge_balance.h")

# ---------------------------------------------------------------- 生成表未改
chk("v245" not in CH and "v245" not in SPECIAL,
    "生成表 td_challenge_levels.h / td_challenge_special.h 不应含 v245 手改标记")
chk(len(re.findall(r'static const TowerDefenseLevelWaveConfig CH_L\d+_WAVES\[\]', CH)) == 147,
    "生成表仍应有 147 张波表")
chk(len(re.findall(r'\{\s*"ZombieFlag"[^}]*?CH_L\d+_WAVES,\s*\d+\s*\}', CH, re.S)) >= 140,
    "生成表关卡项数不应变化")

# ---------------------------------------------------------------- pycparser 语法
try:
    from pycparser import c_parser
    h = re.sub(r'/\*.*?\*/|//[^\n]*', '', BAL_H, flags=re.S)
    h = '\n'.join(l for l in h.splitlines() if not l.strip().startswith('#'))
    stub = ('typedef struct { const char *name; int weight, min_count; '
            'double min_multiplier; int max_count; double max_multiplier; } RainPacketConfig;\n')
    c_parser.CParser().parse(stub + h, filename="<challenge_balance.h>")
    chk(True, "")
except Exception as e:
    chk(False, "challenge_balance.h C99 语法解析失败: %s" % e)

for rel in ("native/src/battle/battle_wave.c", "native/src/scenes/scene_pick.c",
            "native/src/app.c", "native/src/gameplay/conveyor_rules.c",
            "native/src/gameplay/rain_rules.c"):
    t = re.sub(r'/\*.*?\*/|//[^\n]*', '', rd(rel), flags=re.S)
    chk(t.count("{") == t.count("}"), "%s 花括号不平衡" % rel)

print("\n%d 项通过 / %d 项失败" % (ok, fail))
sys.exit(1 if fail else 0)
