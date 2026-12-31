# -*- coding: utf-8 -*-
"""v379 自检：复仇只留一关、Boss 球降速 70%、7-25 下线及奖励迁移。"""
import re

APP = open("native/src/app.c", encoding="utf-8").read()
BOSS = open("native/src/battle/battle_zombie_boss.c", encoding="utf-8").read()
ORDER = open("native/src/orig/td_level_order.h", encoding="utf-8").read()
UNLOCKS = open("native/src/orig/td_plant_unlocks.h", encoding="utf-8").read()
MINI = open("native/src/orig/td_minigame_levels.h", encoding="utf-8").read()

n = 0
def chk(cond, msg):
    global n
    assert cond, msg
    n += 1

# 1) 小游戏复仇只留一关
chk("static int minigame_level_hidden(int index)" in APP, "app.c 缺少 minigame_level_hidden")
chk("return index == 55 || index == 56 || index == 57;" in APP, "隐藏下标应为 55/56/57")
chk("if(tab==0)ok=!minigame_level_hidden(index) &&" in APP, "app_mode_level_available 未接入隐藏判定")
chk("if (tab == 0 && minigame_level_hidden(index)) return 1;" in APP, "mode_level_locked 未接入隐藏判定")
chk('"MiniGames_Level17_1"' in MINI and MINI.count('"MiniGames_Level17_') >= 4, "数据表中复仇关保持完整")

# 2) 火球/冰球降速 70%
chk("b->speed=S(33.0f);b->hit_radius=S(36.0f);" in BOSS, "Boss 球速度应为 33（110*0.3）")
chk("S(110.0f)" not in BOSS, "Boss 球旧速度 110 仍残留")
chk("boss_classic_ball=z->boss_classic_ball_fire?BOSS_BALL_FIRE:BOSS_BALL_ICE;" in BOSS, "火/冰球分支完好")

# 3) 7-25 下线 + 版本迁移
chk("#define TD_ORDER_VERSION 13" in ORDER, "TD_ORDER_VERSION 应为 13（v393 存档迁移后 bump）")
main = ORDER.split("static const char *const TD_MAIN_ORDER[] = {")[1].split("};")[0]
order = re.findall(r'"((?:Level|Dave)\d+_\d+)"', main)
chk(len(order) == 136, "主线顺序表应为 136 关，实际 %d" % len(order))
chk(len(order) == len(set(order)), "主线顺序表有重复")
chk("Level6_10" not in order, "Level6_10 仍在主线顺序表")
chk("Level6_9" in order and "Level6_11" in order, "前后关应相邻衔接")
chk("static const int TD_ORDER_V11_REMOVED[] = {90};" in ORDER, "迁移表 V11 应记 90")
chk("if (s->order_version == 11)" in APP and "s->order_version = 12;" in APP, "app.c 缺少 v11->v12 迁移层")
chk(APP.count("TD_ORDER_V11_REMOVED_COUNT") == 7, "历史迁移上界未全部补齐")

# 4) 奖励迁移
unlock_rows = re.findall(r'\{"([^"]+)",\s*"([^"]+)"\}', UNLOCKS)
chk('"Level6_10", "PlantMariGoldMagnet"' not in UNLOCKS, "Level6_10 仍持有奖励")
chk(("Level6_9", "PlantMariGoldMagnet") in unlock_rows, "金盏吸金磁未移到 Level6_9")
chk(sum(1 for _, p in unlock_rows if p == "PlantMariGoldMagnet") == 1, "金盏吸金磁解锁点不唯一")

print("v379 OK: %d assertions" % n)
