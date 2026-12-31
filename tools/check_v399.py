# -*- coding: utf-8 -*-
"""v399：普通仙人掌 / 寒冰仙人掌对飞行单位 2 倍伤害（air_double 通道）。
断言：
  A1 发射侧两株同时置 air_double
  A2 旧的 air_bonus=CACTUS_AIR_BONUS 置位已移除
  B1 命中侧 ×2 通道仍在（battle.c::bullet_hit）
  C1 Bullet.air_double 字段声明仍在
  D1 两株植物数据行存在（sanity）"""
import io, re, sys

R = '/mnt/nas/project/pvzHE_psv/'
BP   = io.open(R + 'native/src/battle/battle_plants.c', encoding='utf-8', newline='').read()
BTL  = io.open(R + 'native/src/battle/battle.c', encoding='utf-8', newline='').read()
INT  = io.open(R + 'native/src/battle/battle_internal.h', encoding='utf-8', newline='').read()
TDP  = io.open(R + 'native/src/orig/td_plant.h', encoding='utf-8', newline='').read()

fails = []
def chk(cond, msg):
    print(('PASS ' if cond else 'FAIL ') + msg)
    if not cond:
        fails.append(msg)

new_setter = ('if (shooter && (!strcmp(shooter, "PlantCactus") ||\n'
              '                        !strcmp(shooter, "PlantIceCactus"))) b->air_double = 1;')
chk(new_setter in BP, 'A1 PlantCactus/PlantIceCactus 置 air_double（v399）')
chk('b->air_bonus = CACTUS_AIR_BONUS;' not in BP, 'A2 旧 air_bonus=+10 置位已移除')
chk('if (b->air_double && td_zombie_is_air(zdef(z))) b->dmg *= 2.0f;' in BTL,
    'B1 命中侧 air_double ×2 通道保持')
chk('int   air_double;' in INT, 'C1 Bullet.air_double 字段声明保持')
chk('float air_bonus;' in INT and '#define CACTUS_AIR_BONUS 10.0f' in INT,
    'C2 加伤通道字段保留（当前无置位者）')
chk(re.search(r'\{ "PlantCactus",', TDP) is not None and
    re.search(r'\{ "PlantIceCactus",', TDP) is not None, 'D1 两株植物数据行存在')

print('%d/%d' % (6 - len(fails), 6))
sys.exit(1 if fails else 0)
