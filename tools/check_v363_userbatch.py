#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v363 用户批量调整回归校验。"""
import io, os, re, sys

ROOT = "/mnt/nas/project/pvzHE_psv"
def read(p):
    return io.open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read()

ok = 0; bad = 0
def chk(cond, msg):
    global ok, bad
    if cond: ok += 1
    else: bad += 1; print("  FAIL  " + msg)

plant = read("native/src/orig/td_plant.h")
grow = read("native/src/gameplay/plant_behavior_overrides.h")
unlock = read("native/src/orig/td_plant_unlocks.h")
hue_c = read("native/src/rendering/sprite_hue.c")
hue_h = read("native/src/rendering/sprite_hue.h")
app = read("native/src/app.c")

def row(name):
    m = re.search(r'\{ "' + re.escape(name) + r'", "([^"]*)", (-?\d+), ([0-9.]+)f, ([0-9.]+)f, ([0-9.]+)f', plant)
    return m if m else None

# 1) 卡费 cost / 攻速 fireInterval
def field(name, idx):
    m = row(name)
    return None if not m else m.group(idx)

# group: 1=cnName 2=cost 3=packetCooldown 4=hitpoints 5=fireInterval
cost_expect = {
    "PlantPeaPot": 50, "PlantPeaLilyPad": 50, "PlantJalaPuffShroom": 10,  # v380 用户改 15 -> 10
    "PlantMagnetMine": 0, "PlantNutpult": 200, "PlantCatFlower": 50,
    "PlantSunShroom": 50, "PlantMelonnut": 75,  # v380 用户改 100 -> 75 "PlantNutFlower": 150,
    "PlantThreeHybirdPeater": 225, "PlantCactus": 75, "PlantSunPot": 50,  # v386 用户改 85 -> 75
}
for name, want in cost_expect.items():
    got = field(name, 2)
    chk(got is not None and int(got) == want, f"{name} cost={got} want {want}")

# 攻速 1.6s
for name in ("PlantPeaPot", "PlantPeaLilyPad"):
    got = field(name, 5)
    chk(got is not None and abs(float(got) - 1.6) < 1e-6, f"{name} fireInterval={got} want 1.6")

# 阳光花盆产阳光 25/25s：解析 produceInterval 与 sunNum
m = re.search(r'\{ "PlantSunPot".*?20\.0f, ([0-9.]+)f, (\d+),', plant)
chk(m is not None, "PlantSunPot 产阳光字段解析")
if m:
    chk(abs(float(m.group(1)) - 25.0) < 1e-6, f"PlantSunPot produceInterval={m.group(1)} want 25")
    chk(int(m.group(2)) == 25, f"PlantSunPot sunNum={m.group(2)} want 25")

# 2) 坚果向日葵成体血 2000 = 幼体 400 + hp_add 1600
hp = field("PlantNutFlower", 4)
chk(hp is not None and float(hp) == 400.0, f"PlantNutFlower 幼体血={hp} want 400")
chk('{ "PlantNutFlower",        40.0f, -1,    0.0f,  1600, 1.25f,' in grow,
    "TD_PLANT_GROW PlantNutFlower hp_add=1600")
chk(float(hp) + 1600.0 == 2000.0, "坚果向日葵成体血 400+1600=2000")

# 3) 6-14 = Dave6_20 增加阳光花盆奖励（必须为该关第一条 → 进奖励画面）
idx = unlock.find('{"Dave6_20", "PlantSunPot"}')
chk(idx >= 0, "Dave6_20 含 PlantSunPot 奖励")
# 确认它是 Dave6_20 组第一条（紧邻的前一条 Dave6_20 不存在）
chunk = unlock[idx-200:idx+50] if idx >= 0 else ""
first_2060 = re.findall(r'\{"Dave6_20", "[^"]+"\}', unlock)
chk(bool(first_2060) and first_2060[0] == '{"Dave6_20", "PlantSunPot"}',
    f"PlantSunPot 应为 Dave6_20 第一条，实际 {first_2060[:2]}")

# 4) 辣椒小喷菇饱和度增益
chk("#define SPRITE_HUE_SAT_GAIN 1.35f" in hue_h, "SPRITE_HUE_SAT_GAIN 定义")
chk("s = s * SPRITE_HUE_SAT_GAIN;" in hue_c, "饱和度增益应用于旋转链")
chk("if (s > 1.0f) s = 1.0f;" in hue_c, "饱和度上限截断")
chk("#define SPRITE_HUE_RED_DEG 50" in hue_h, "色相角 50 未被改动")

# 5) 选卡顺序纳入 DAVE_REWARDS
chk("plant_dave_rewards(&dave_count)" in app, "app_plant_unlock_rank 纳入 DAVE_REWARDS")
chk("dave[dr].plant, name" in app and "dave[dr].level, lv" in app, "DAVE_REWARDS 关卡位次匹配写入")

# 6) 关键植物来源存在（仙人掌 Dave3_01 / 骄阳豌豆 Dave3_04）
psrc = read("native/src/gameplay/plant_sources.c")
chk('{"Dave3_01","PlantCactus"}' in psrc, "仙人掌来源 Dave3_01")
chk('{"Dave3_04","PlantSunPeashooter"}' in psrc, "骄阳豌豆来源 Dave3_04")

print(f"\nv363 check: {ok} passed, {bad} failed")
sys.exit(1 if bad else 0)
