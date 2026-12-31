#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v371 批次静态自检：#91~#100 全部改动锚点。"""
import io, sys, re

ROOT = "/mnt/nas/project/pvzHE_psv/"
fails = []
oks = 0

def chk(cond, msg):
    global oks
    if cond:
        oks += 1
        print("  PASS  " + msg)
    else:
        fails.append(msg)
        print("  FAIL  " + msg)

def read(p):
    return io.open(ROOT + p, encoding="utf-8", errors="replace").read()

def row(text, name):
    for ln in text.split("\n"):
        if '"' + name + '"' in ln and ln.strip().startswith("{"):
            return ln
    return ""

conf = read("native/src/orig/td_conveyor_config.h")
world = read("native/src/battle/battle_world.c")
plant = read("native/src/orig/td_plant.h")
meta  = read("native/src/orig/td_plant_meta.h")
pchg  = read("native/src/battle/battle_projectile_change.c")
rend  = read("native/src/battle/battle_render.c")
shad  = read("native/src/battle/battle_shadow.h")
pbh   = read("native/src/gameplay/plant_behavior.h")
pbc   = read("native/src/gameplay/plant_behavior.c")
bps   = read("native/src/battle/battle_plants.c")
battle= read("native/src/battle/battle.c")
bdmg  = read("native/src/battle/battle_damage.c")
smash = read("native/src/orig/td_plant_smash.h")

print("[91] 7-10 传送带卡池 + 地刺花盆动态权重")
pack10 = conf[conf.find("CONVEYOR_PACKETS_10[]"):conf.find("CONVEYOR_PACKETS_11[]")]
chk('{"PlantIceCactus",10,5,2,-1,0}' in pack10, "仙人掌改寒冰仙人掌")
chk('"PlantCactus"' not in pack10, "不再有普通仙人掌")
chk('"PlantCornpult"' not in pack10, "玉米投手移除")
chk('{"Level5_10","Default",3,4,0.5,10,CONVEYOR_PACKETS_10,12,' in conf, "CONVEYOR_LEVELS count=12")
chk("conveyor_gate_potspike" in world and "rain_select_packet(filt" in world, "地刺花盆动态权重门禁存在")
chk('strcmp(g_level->name, "Level5_10")' in world, "仅对 Level5_10 生效")
chk('if (!strcmp(sn, "PlantJalaCherryBomb") || !strcmp(sn, "PlantCherryBomb")) continue;' in world,
    "排除樱桃辣椒与樱桃炸弹")
chk("filt[fcount].weight = unplanted;" in world, "权重 = 未种下卡数")
chk("filt[fcount].min_count = -1;" in world and "filt[fcount].max_count = -1;" in world,
    "清零 min/max 倍率，有效权重严格等于未种下卡数")
chk("name=conveyor_gate_potspike(world,name,counts,random_uint);" in world, "门禁接入主流程")

print("[92] 价格/生命")
cost_expect = {
    "PlantWildPea": 300, "PlantQueenSunFlower": 300, "PlantCatFlower": 50,   # v380 用户改 200 -> 300
    "PlantPuffShroom": 0, "PlantSunpult": 25, "PlantCatPumpkin": 245,   # v380 用户改 50 -> 25
    "PlantSquidGloomShroom": 325,
}
for name, want in cost_expect.items():
    r = row(plant, name)
    m = re.search(r",\s*(\d+)\s*,", r) if r else None
    chk(bool(m) and int(m.group(1)) == want, "%s cost=%d" % (name, want))

print("[93] 女王向日葵点燃子弹")
chk('{ "PlantQueenSunFlower", "Fire",    PC_GROUP_FIRE,    PC_RULES_FIRE' in pchg,
    "PC_PLANTS 新增女王向日葵 Fire 组")

print("[94] 高冰果四连发 + 下移 4 像素")
r = row(plant, "PlantIceTallnut")
chk(", 0x00000000, 4, 0x00000000, 0," in r, "td_plant.h shotCount=4")
r = row(meta, "PlantIceTallnut")
chk("0x00000000, 4, 0x00000000, 0," in r, "td_plant_meta.h shotCount=4")
chk('{ "PlantIceTallnut", 4.0f }' in rend, "渲染下移 4 像素")
chk('{ "PlantIceTallnut", 4.0f }' in shad, "影子同步下移 4 像素")

print("[95] 小喷菇发射逻辑/伤害对齐胆小菇")
chk('{ "PlantPuffShroom",     3.0f }' not in pbc, "射程表移除 3.0 格上限")
r1, r2 = row(plant, "PlantPuffShroom"), row(plant, "PlantScaredyShroom")
def shoot_fields(r):
    p = [x.strip() for x in r.split(",")]
    return p[3:9]  # fireInterval, fireNum, projectile, projectileDamage, produceInterval, sunNum
chk(shoot_fields(r1) == shoot_fields(r2), "射击数值与胆小菇完全一致")

print("[96] 章鱼忧郁菇 DOT + 累积减速")
chk("int   squid_dot;" in pbh, "PbMelee 新增 squid_dot 标志")
chk('if (!strcmp(r->saveName, "PlantSquidGloomShroom")) out->squid_dot = 1;' in pbc,
    "pb_melee 给章鱼忧郁菇置位")
chk("#define SQUID_DOT_DPS    2.0f" in bps and "#define SQUID_SLOW_STEP  0.99f" in bps,
    "2 DPS 与 ×0.99 常量")
chk("zombie_apply_frost_vals(z, SQUID_DOT_DPS, SQUID_DOT_SEC);" in bps,
    "每发挂 2 DPS DOT")
chk("z->walk_var = fmaxf(0.05f, wv * SQUID_SLOW_STEP);" in bps,
    "每发 ×0.99 累积减速（walk_var）")

print("[97] 大海菇同大喷菇 + 打水下僵尸")
chk("int   can_hit_aquatic;" in pbh, "PbMelee 新增 can_hit_aquatic")
chk('if (!strcmp(r->saveName, "PlantFumeSeaShroom")) out->can_hit_aquatic = 1;' in pbc,
    "大海菇置位，不再设 forward=4")
chk("if (ml->forward == 4)" not in bps, "移除 forward==4 独立 6.5 格分支")
chk(bps.count("!(ml->can_hit_aquatic && zombie_aquatic_submerged(z))") >= 3,
    "索敌/近战/十字三处放行水下潜水僵尸")
chk("void battle_damage_body_aquatic(" in bdmg and "void battle_damage_normal_aquatic(" in bdmg,
    "本体/普通伤害均有水下放行通道")
chk("damage_zombie_body_aquatic, damage_zombie_aquatic" in battle, "战斗回调表接入")

print("[98] 狂热星 20 烧灼 + 2 格内 5 AOE")
chk("#define FEVER_STAR_BURN_DMG  20.0f" in battle and "#define FEVER_STAR_AOE_DMG    5.0f" in battle,
    "常量 20 / 5")
chk('!strcmp(TD_PROJECTILES[b->ptype].name, "FeverStar")' in battle, "命中识别 FeverStar")
chk("zombie_apply_burn_vals(z, FEVER_STAR_BURN_DMG, 1.0f);" in battle, "20 点烧灼")
chk("#define FEVER_STAR_AOE_CELLS  2.0f" in battle and "damage_zombie(o, FEVER_STAR_AOE_DMG);" in battle,
    "2 格内 5 点 AOE")

print("[99] 冰菇窝瓜白天不睡 / 不被砸扁 / 血量 99999")
chk('"PlantIceSquash",' not in pbc[pbc.find("SLEEP_PLANTS"):pbc.find("SLEEP_PLANTS")+4000],
    "移出 SLEEP_PLANTS")
chk('{ "PlantIceSquash",                   0.0f,     -1.0f },' in smash, "td_plant_smash.h 免砸 0")
chk("99999.0f" in row(plant, "PlantIceSquash"), "血量 99999")

print("[100] 土豆雷触发/爆炸窗口一致")
blk = bps[bps.find("if (pb_is_potato_mine(type)) {"):bps.find("if (ex->method == PB_EXP_LINE) {", bps.find("if (pb_is_potato_mine(type)) {"))]
chk("MINE_CONTACT_PAD" not in bps, "0.25 格亚格容差已移除")
chk("if (explode_grid_hit(ex, r, c, z)) { trigger = 1; break; }" in blk,
    "触发直接复用 explode_grid_hit（与 apply_explode 同源）")

print("\n%d 项通过，%d 项失败" % (oks, len(fails)))
if fails:
    for f in fails:
        print("  FAILED: " + f)
    sys.exit(1)
