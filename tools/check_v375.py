# -*- coding: utf-8 -*-
"""v375 专项检查：#101~#106 全部落地点。"""
import os, sys

ROOT = "/mnt/nas/project/pvzHE_psv/"
ok = 0
fail = 0

def chk(name, cond):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print("FAIL:", name)

def rd(rel):
    return open(ROOT + rel, encoding="utf-8").read()

td = rd("native/src/orig/td_plant.h")
intro = rd("native/src/orig/td_plant_intros.h")
chal = rd("native/src/orig/td_challenge_levels.h")
src = rd("native/src/gameplay/plant_sources.c")
grow = rd("native/src/gameplay/plant_behavior_overrides.h")
pb = rd("native/src/gameplay/plant_behavior.c")
bi = rd("native/src/battle/battle_internal.h")
bp = rd("native/src/battle/battle_plants.c")
bd = rd("native/src/battle/battle_damage.c")
bde = rd("native/src/battle/battle_plant_death_events.c")
pva = rd("native/src/animation/plant_visual_action.c")
ps = rd("native/src/animation/plant_sprite.c")

# #101
chk("#101 海冰菇 0 元", '{ "PlantIceSeaShroom", "海冰菇", 0, 15.0f,' in td)
chk("#101 增压大喷菇 85 元", '{ "PlantStressShroom", "增压大喷菇", 85, 7.5f,' in td)

# #102
s = "只有被天降阳光才能唤醒，小猫向日葵好像很喜欢他哦。"
chk("#102 骄阳仙人掌简介", ('{ "PlantSunCactus", "赞美太阳！' + s + '" },') in intro)
chk("#102 骄阳豌豆射手简介", ('{ "PlantSunPeashooter", "骄阳豌豆射手可以发射骄阳火球。' + s + '" },') in intro)

# #103
chk("#103 挑战3卡池加阳光向日葵", '"PlantJalaCherryBomb", "PlantSunShroom" };' in chal)
chk("#103 挑战3卡数 7", '{ "Challenge_Level2_3", "Preset", CH_L005_CARDS, 7 },' in chal)

# #104
chk("#104 Dave3_01 奖阳光豆", '{"Dave3_01","PlantSunBean"}' in src)
chk("#104 阳光豆 produceInterval=25", '{ "PlantSunBean", "阳光豆", 50, 30.0f, 300.0f, 0.0f, 0, 0, 20.0f, 25.0f, 15,' in td)
chk("#104 阳光豆 sunNum=15", '20.0f, 25.0f, 15, 298, 1300' in td)
chk("#104 阳光豆成长后 25", '{ "PlantSunBean",          60.0f, 25,' in grow)

# #105
chk("#105 Dave3_01 奖寒冰投射手", '{"Dave3_01","PlantSnowCornpult"}' in src)
chk("#105 寒冰投射手 125/3.0f", '{ "PlantSnowCornpult", "寒冰投射手", 125, 7.5f, 300.0f, 3.0f,' in td)
chk("#105 PB_SHOT_MIX 两头恒定黄油40", pb.count('{ "Butter", 40, 1000 }') == 2)
chk("#105 Bullet.snow_butter 字段", "int snow_butter;" in bi)
chk("#105 发射者置位", 'if (shooter && !strcmp(shooter, "PlantSnowCornpult")) b->snow_butter = 1;' in bp)
chk("#105 命中 1s 定身", "z->butter_time = 1.0f;" in bd)
chk("#105 命中 4s slow（1+3）", "if (z->slow < 4.0f) z->slow = 4.0f;" in bd)
chk("#105 其余黄油仍 2.5s", "z->butter_time = BUTTER_STUN_SEC;" in bd)

# #106
chk("#106 Dave3_02 奖魅惑咖啡豆", '{"Dave3_02","PlantHypnoBean"}' in src)
chk("#106 魅惑咖啡豆 75 元", '{ "PlantHypnoBean", "魅惑咖啡豆", 75, 30.0f,' in td)
chk("#106 化灰时长 0.625f", "#define PB_HYPNO_CRUMBLE_TIME 0.625f" in bp)
chk("#106 hypno_once_type", 'pb_type_of_name("PlantHypnoBean")' in bp)
chk("#106 once_bean_crumble_time 分支", "if (type == hypno_once_type()) return PB_HYPNO_CRUMBLE_TIME;" in bp)
chk("#106 化灰结束魅惑", "case PB_DEATH_HYPNO_CELL:" in bp and "if (cause == PLANT_DIE_TIMEOUT)" in bp)
chk("#106 death_events 允许 NULL fx", "if (!effects && ev->kind != PB_DEATH_HYPNO_CELL) return 0;" in bde)
chk("#106 动画表 Crumble 条目", '{"PlantHypnoBean", "plants_anim/HypnoBean/Crumble.png", PLANT_VISUAL_CRUMBLE, 15, 0, 24.0f},' in pva)
chk('#106 Crumble 预加载', '"plants_anim/HypnoBean/Crumble.png", 15, 0' in ps)
crumble = [f for f in os.listdir(ROOT + "native/assets/game/plants_anim/HypnoBean") if f.startswith("Crumble__part")]
chk("#106 Crumble 4 页资源", len(crumble) == 4, )

timing = rd("native/src/animation/plant_anim_timing.h")
chk("#105/#anim 寒冰投射手动作倍率 3.0", '{"PlantSnowCornpult", 1.000000f, 3.000000f},' in timing)
chk("#anim 狂野机枪动作倍率 3.0", '{"PlantWildPea", 1.000000f, 3.000000f},' in timing)
chk("#anim fan 分支触发 Fire 动作",
    'plant_visual_prepare(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE, 0.0f);\n            fire_fan(' in bp)
chk("#anim 生成器白名单含两者",
    "'PlantSnowCornpult', 'PlantWildPea'" in rd("tools/pvztool/animation/gen_plant_anim_timing.py"))

print("v375 batch: %d/%d" % (ok, fail))
sys.exit(1 if fail else 0)
