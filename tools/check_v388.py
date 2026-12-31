#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v388：植物数值/玩法批次（v386 批）+ v388 增量回归校验。
 1) 海盗三线 PeaBomb/CaskPea 弹种贴图替换口径（复用 Pea/Chest 图元，不动数据包）
 2) 卡费/血量/攻速/产阳光：杨桃三线225 海盗三线225 宝藏树桩75/4000 玉米卷1.4s
    阳光南瓜掌25/25s+1.4s 仙人掌75 红眼菇50 地刺西瓜125
 3) 仙人掌对空：v386 的 +10 已被 v399 的 ×2（air_double）取代，机制字段保留
 4) 寒冰三叶草：吹飞 +1 格 / 减速 50% / 冰豌豆雨(rain=2)
 5) 寒冰磁力菇一次最多吸 3 个
 6) 磁力玉米投手：>500 血无铁器也触发高空磁吸 40 伤；普通磁铁 20 -> 35
 7) 极寒冰瓜：主 120 / 溅 60 / 50% 冻 1s / 15% 冻 3s（强减速沿用 frozen 通道）\n 8) v388：显存预算 218 -> 238 MiB（png_sprite_cache.h + main.c 白名单）"""
import re
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
rd = lambda rel: (ROOT / rel).read_text(encoding='utf-8', errors='replace')
PLANT = rd('native/src/orig/td_plant.h')
INT_H = rd('native/src/battle/battle_internal.h')
BATTLE = rd('native/src/battle/battle.c')
BP = rd('native/src/battle/battle_plants.c')
PROJ = rd('native/src/battle/battle_projectiles.c')
MAG = rd('native/src/battle/battle_plant_magnet.c')
BLOW = rd('native/src/battle/battle_plant_blower.c')
BEH = rd('native/src/gameplay/plant_behavior.c')

bad = 0
def chk(cond, msg):
    global bad
    if cond:
        print('PASS ' + msg)
    else:
        bad += 1
        print('FAIL ' + msg)

def prow(name):
    m = re.search(r'\{ "' + re.escape(name) + r'", "([^"]*)", (-?\d+), ([0-9.]+)f, ([0-9.]+)f, ([0-9.]+)f, (\d+), (\d+), ([0-9.]+)f, ([0-9.]+)f, (\d+),', PLANT)
    return m

# ---- 1. 海盗三线弹体图元 ----
# v388 口径：不改数据包 —— PeaBomb 兜底 Pea 图元，CaskPea 借用 Chest 木箱图元
chk('{ "PeaBomb", 20, 20, 24, 24, 24, 24 },' in PLANT, 'A1 PeaBomb 复用 Pea 图元（不动数据包）')
chk('{ "CaskPea", 256, 576, 50, 45, 50, 45 },' in PLANT, 'A2 CaskPea 借用 Chest 木箱图元（不动数据包）')
chk('tools/bake_pirate_projectiles.py' in str(list((ROOT / 'tools').glob('bake_pirate_projectiles.py'))) or (ROOT / 'tools/bake_pirate_projectiles.py').exists(),
    'A3 烘焙脚本 tools/bake_pirate_projectiles.py 在库')
atlas = ROOT / 'native/assets/game/proj_atlas.png'
bak = Path('/tmp/bak-v384/proj_atlas.png')
import hashlib
def _md5(pp):
    return hashlib.md5(Path(pp).read_bytes()).hexdigest()
chk(atlas.exists() and bak.exists() and _md5(atlas) == _md5(bak),
    'A4 proj_atlas.png 与发布版一致（数据包无需更新）')
chk('{ "PlantPiratePeater",' in BEH and '"PeaBomb", 17, 700' in BEH and '"CaskPea", 33, 300' in BEH,
    'A5 海盗三线 PB_SHOT_MIX 70/30 发射表保持')

# ---- 2. 卡费/血量/攻速/产阳光 ----
m = prow('PlantStarPeater'); chk(m and int(m.group(2)) == 225, 'B1 杨桃三线射手 225')
m = prow('PlantPiratePeater'); chk(m and int(m.group(2)) == 225, 'B2 海盗三线射手 225')
m = prow('PlantRichwood'); chk(m and int(m.group(2)) == 75 and float(m.group(4)) == 4000.0, 'B3 宝藏树桩 75 血 4000')
m = prow('PlantCabbageCob'); chk(m and abs(float(m.group(5)) - 1.4) < 1e-6, 'B4 玉米卷迫击炮 1.4s 一下')
m = prow('PlantPumpkinSun')
chk(m and abs(float(m.group(5)) - 1.4) < 1e-6 and abs(float(m.group(9)) - 25.0) < 1e-6 and int(m.group(10)) == 25,
    'B5 阳光南瓜掌 1.4s 攻速 / 25s 产 25 阳光')
m = prow('PlantCactus'); chk(m and int(m.group(2)) == 75, 'B6 仙人掌 75')
m = prow('PlantGargantuarShroom'); chk(m and int(m.group(2)) == 50, 'B7 红眼菇 50')
m = prow('PlantMelonpultSpike'); chk(m and int(m.group(2)) == 125, 'B8 地刺西瓜投手 125')
m = prow('PlantWinterMelonX'); chk(m and float(m.group(8)) == 120.0, 'B9 极寒冰瓜投手主目标 120')

# ---- 3. 仙人掌对空 +10 ----
chk('#define CACTUS_AIR_BONUS 10.0f' in INT_H, 'C1 CACTUS_AIR_BONUS 10')
chk(re.search(r'float\s+air_bonus;', INT_H) is not None, 'C2 Bullet.air_bonus 字段')
# v399：仙人掌系对空改走 air_double（×2），取代 v386 的 +10 置位。
chk(('if (shooter && (!strcmp(shooter, "PlantCactus") ||\n'
     '                        !strcmp(shooter, "PlantIceCactus"))) b->air_double = 1;') in BP,
    'C3 v399：PlantCactus/PlantIceCactus 置 air_double（取代 v386 对空 +10）')
chk('b->air_bonus > 0.0f && td_zombie_is_air(zdef(z))' in BATTLE, 'C4 命中按空中单位加伤')
chk('if (air_bonus_applied) b->dmg = air_bonus_dmg;' in BATTLE, 'C5 结算后还原 dmg（不污染穿透后续目标）')

# ---- 4. 寒冰三叶草 ----
row = re.search(r'\{ "PlantSnowBlover",\s*\{ ([^}]*) \} \},', BEH)
chk(row is not None, 'D1 PlantSnowBlover blover 行存在')
if row:
    vals = [v.strip() for v in row.group(1).split(',')]
    chk(vals[0].startswith('2.0f') and vals[1].startswith('1.5f') and vals[7] == '2',
        'D2 吹飞 1.0->2.0 巨人 0.5->1.5 / rain=2')
chk('static void fire_ice_pea(Game *world, int row)' in BLOW, 'D3 fire_ice_pea 冰豌豆雨')
chk('if (rain_kind == 2) fire_ice_pea(world, rr);' in BLOW, 'D4 blower_rain_tick 按 rain 选弹种')
chk('if (bl->rain != 1) zombie_blow_start(z);' in BLOW, 'D5 只有刺雨等首根命中带走；冰豌豆雨当场吹')
chk('z->slow = FREEZE_SLOW_SEC;' in BLOW and 'z->weak_freeze = 0.0f;' in BLOW,
    'D6 减速走强减速 50%（speed x0.5）')
chk('b->frozen = 1;' in BLOW and 'b->dmg = 20.0f;' in BLOW, 'D7 冰豌豆 20 伤 + frozen')

# ---- 5. 寒冰磁力菇 3 目标 ----
chk('"PlantMagnetShroomIce")) ? 3 : 1;' in MAG, 'E1 寒冰磁力菇 max_pick=3')
chk('Zombie *picks[3];' in MAG and 'for (int pi = 0; pi < npick; ++pi)' in MAG, 'E2 多目标挑选与结算循环')

# ---- 6. 磁力玉米 ----
chk('#define MAG_DMG_FLAT         35.0f' in INT_H, 'F1 普通磁铁 20 -> 35')
chk('#define MAG_DMG_HEAVY        40.0f' in INT_H and '#define MAG_HEAVY_HP        500.0f' in INT_H,
    'F2 高血量 40 伤 / 阈值 500')
chk(BP.count('if (!z->armor && z->hp <= MAG_HEAVY_HP) continue;') >= 2, 'F3 两处索敌放宽到高血量')
chk('b->mag_strip = 0;\n            b->dmg = MAG_DMG_HEAVY;' in BP, 'F4 无铁器高血量：不剥甲、40 伤')
chk('b->dmg = (z->hp > MAG_HEAVY_HP) ? MAG_DMG_HEAVY : MAG_DMG_FLAT;' in PROJ,
    'F5 顶点改锁后同样按高血量分档')

# ---- 7. 极寒冰瓜 ----
chk('#define WMX_SPLASH_DMG        60.0f' in INT_H, 'G1 溅射 60')
chk('#define WMX_FREEZE_CHANCE      0.50f' in INT_H and '#define WMX_FREEZE_LONG_CHANCE 0.15f' in INT_H
    and '#define WMX_FREEZE_LONG_SEC     3.0f' in INT_H and '#define WMX_FREEZE_SEC          1.0f' in INT_H,
    'G2 50% 冻 1s / 15% 冻 3s')
chk('if (r < WMX_FREEZE_LONG_CHANCE) fsec = WMX_FREEZE_LONG_SEC;' in BATTLE
    and 'else if (r < WMX_FREEZE_LONG_CHANCE + WMX_FREEZE_CHANCE) fsec = WMX_FREEZE_SEC;' in BATTLE,
    'G3 一次抽签互斥分档')
chk('splash.dmg = WMX_SPLASH_DMG;' in PROJ, 'G4 溅射走 WMX_SPLASH_DMG')
chk('pj_frozen' in BP and 'WinterMelon' in BP, 'G5 强减速沿用 pj_frozen(WinterMelon*) 通道')

print('BAD=%d' % bad)
raise SystemExit(1 if bad else 0)
