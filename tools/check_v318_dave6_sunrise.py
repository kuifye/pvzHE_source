#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v318 第六章收尾天亮（6-14 = Dave6_20）回归校验。

断言分三组：
  A. 数据：事件表两条 + 波号是最后一波 + 关卡位置/波表来源
  B. 几何：DaveHighlandDay 与 DaveHighlandSnow 的 MAP_GEOM 完全一致
  C. 门控：暗度 / 深夜入睡 / 搬运 都以运行期地图为准，且 2-15 未被破坏
"""
import io
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def read(p):
    return io.open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read()

ok = 0
bad = 0
def chk(cond, msg):
    global ok, bad
    if cond:
        ok += 1
        print("  PASS  " + msg)
    else:
        bad += 1
        print("  FAIL  " + msg)

ev = read("native/src/orig/td_wave_events.h")
lv = read("native/src/orig/td_levels_data.h")
mp = read("native/src/battle/battle_map.c")
rn = read("native/src/battle/battle_render_night.c")
pl = read("native/src/battle/battle_plants.c")
ac = read("native/src/battle/battle_actions.c")
order = read("native/src/orig/td_level_order.h")

print("== A. 事件与波号 ==")

# 1) 两条事件：wave 均为 20
m_map = re.search(
    r'\{\s*"Dave6_20"\s*,\s*(-?\d+)\s*,\s*WAVE_EV_MAP_CHANGE\s*,\s*"([^"]+)"', ev)
m_tip = re.search(
    r'\{\s*"Dave6_20"\s*,\s*(-?\d+)\s*,\s*WAVE_EV_TIPS\s*,\s*"([^"]+)"', ev)
chk(bool(m_map), "Dave6_20 有 WAVE_EV_MAP_CHANGE 事件")
chk(bool(m_tip), "Dave6_20 有 WAVE_EV_TIPS 事件")
chk(m_map and m_map.group(2) == "DaveHighlandDay",
    "换图目标是 DaveHighlandDay（实际 %s）" % (m_map.group(2) if m_map else "-"))
chk(m_tip and m_tip.group(2) == "天亮了！",
    "提示文案是「天亮了！」（实际 %s）" % (m_tip.group(2) if m_tip else "-"))

# 2) Dave6_20 的波表来源 = Level5_10，共 21 波；事件 wave 应为 20（0-based 末波）
src_idx = (20 - 1) % 10 + 1
chk(src_idx == 10, "Dave6_20 的波表来源算得 Level5_%d" % src_idx)
m_cnt = re.search(r"L5_10_WAVES\s*,\s*(\d+)\s*\}", lv)
chk(m_cnt and int(m_cnt.group(1)) == 21,
    "Level5_10 声明波数为 21（实际 %s）" % (m_cnt.group(1) if m_cnt else "-"))
wcnt = int(m_cnt.group(1)) if m_cnt else 0
chk(m_map and int(m_map.group(1)) == wcnt - 1,
    "事件波号 %s == 末波索引 %d" % (m_map.group(1) if m_map else "-", wcnt - 1))
chk(m_tip and m_map and m_tip.group(1) == m_map.group(1),
    "换图与提示落在同一波")

# 3) 6-14 是第六章最后一关（不是整条主线末关）
mo = re.search(r"TD_MAIN_ORDER\[\]\s*=\s*\{(.*?)\};", order, re.S)
ids = re.findall(r'"([^"]+)"', mo.group(1)) if mo else []
d6 = [x for x in ids if x.startswith("Dave6_")]
chk(d6 and d6[-1] == "Dave6_20",
    "第六章末位是 Dave6_20（实际 %s，章内 %d 关）" % (d6[-1] if d6 else "-", len(d6)))
chk(len(d6) == 14, "第六章共 14 关（实际 %d）" % len(d6))
chk("Dave6_20" in ids, "Dave6_20 仍在主线顺序中")

# 4) 2-15 原天亮未被破坏
m215 = re.search(r'\{\s*"Level2_15"\s*,\s*(-?\d+)\s*,\s*WAVE_EV_TIPS\s*,\s*"([^"]+)"', ev)
chk(m215 and m215.group(2) == "天亮了！", "2-15 的「天亮了！」仍在")
m215c = re.search(r'\{\s*"Level2_15"\s*,\s*(-?\d+)\s*,\s*WAVE_EV_MAP_CHANGE\s*,\s*"([^"]+)"', ev)
chk(m215c and m215c.group(2) == "Frontlawn", "2-15 仍切 Frontlawn")

print("== B. 地图几何一致性 ==")

def geom(name):
    # 只在 MAP_GEOM 表体内找，避免命中前面的 MapDef 表（同名键）
    body = re.search(r"static const MapGeom MAP_GEOM\[MAP_COUNT\]\s*=\s*\{(.*?)\n\};", mp, re.S)
    if not body:
        return None
    m = re.search(r"\[%s\]\s*=\s*\{([^}]*)\}" % name, body.group(1))
    return [x.strip() for x in m.group(1).split(",")] if m else None

g_day = geom("MAP_DAVE_HIGHLAND_DAY")
g_snow = geom("MAP_DAVE_HIGHLAND_SNOW")
g_night = geom("MAP_DAVE_HIGHLAND_NIGHT")
chk(g_day is not None and g_snow is not None, "MAP_GEOM 中找到 Day 与 Snow 条目")
chk(g_day == g_snow, "Day 与 Snow 几何完全一致（切图不会错位）")
chk(g_day == g_night, "Day 与 Night 几何完全一致")
chk(g_day and g_day[0] == "5", "高台行数为 5（实际 %s）" % (g_day[0] if g_day else "-"))

# 白天地图必须被判为白天
chk("if (!strcmp(map, \"DaveHighlandDay\")) return MAP_DAVE_HIGHLAND_DAY;" in mp,
    "运行时地图名 DaveHighlandDay 可被归类")
chk(re.search(r"if \(k == MAP_DAVE_HIGHLAND_DAY\) return 0;", mp) is not None,
    "battle_map_is_night 对 Day 地图返回 0")

print("== C. 门控与不回归 ==")

chk('#include "battle_map.h"' in rn, "battle_render_night.c 已引入 battle_map.h")
chk("battle_map_is_night(level)?battle_night_darkness(level):0.0f" in rn,
    "暗度以运行期地图为准（天亮即刻归零）")
chk("float darkness=battle_night_darkness(level);" not in rn,
    "旧的「直接取暗度」写法已移除")

chk("if (!battle_map_is_night(level)) return 0;" in pl,
    "深夜入睡已加天亮早退")
chk("if(battle_map_is_night(g_level) && battle_night_darkness(g_level)>0" in ac,
    "搬运判定已与入睡同口径")

# 雪粒子：天亮后停雪（寒冰光环地面霜保留）
chk("if (battle_is_dave_chapter_six(level) && battle_map_is_night(level))" in rn,
    "雪粒子以运行期地图为准（天亮停雪）")
chk("if (battle_is_dave_chapter_six(level))\n        draw_snow(" not in rn,
    "旧的「只看关卡名」飘雪写法已移除")
chk("battle_plant_has_cold_aura" in rn, "寒冰光环地面霜绘制保留")

# 天亮了不能把「白天睡」也一起关掉：深夜入睡与白天睡是两套规则
chk("battle_plants_dark_sleep" in pl, "白天睡（pb_sleeps_at_day）独立函数仍在")

print("\nv318 sunrise check: %d PASS / %d FAIL" % (ok, bad))
sys.exit(1 if bad else 0)
