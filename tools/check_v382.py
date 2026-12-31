#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v382 校验：用户 2026-12-31 的四组需求。

A. 禁忌咖啡豆「完整按原作实现」：
   Crumble 崩解 0.625s -> 同格唤醒 + BuffTabooBean（攻速×5 / 产速×3 /
   35 秒整帧深灰 + 末尾 5 秒闪烁）-> 到期自毁 + 软弹坑（不拦种植）
B. 向日葵女王范围 AOE 灼烧可叠加（层数线性相加，10dps × 层数）
C. 迪斯科舞王巨人僵尸死亡不抛头
D. 7-30（Level6_15）传送带：去掉骄阳睡莲；火焰南瓜壳跟极寒投手数量；
   第 5 波起花盆/莲叶跟空余裸地/水面配平
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
S = os.path.join(ROOT, 'native', 'src')

ok = 0
fail = 0


def rd(rel):
    with open(os.path.join(S, rel), encoding='utf-8') as f:
        return f.read()


def chk(cond, msg):
    global ok, fail
    if cond:
        ok += 1
    else:
        fail += 1
        print('  FAIL  ' + msg)


H = rd('battle/battle_internal.h')
BU = rd('battle/battle_burn.h')
C = rd('battle/battle.c')
D = rd('battle/battle_damage.c')
PL = rd('battle/battle_plants.c')
W = rd('battle/battle_world.c')
WH = rd('battle/battle_world.h')
Z = rd('battle/battle_zombies.c')
R = rd('battle/battle_render.c')
PBH = rd('gameplay/plant_behavior.h')
PBC = rd('gameplay/plant_behavior.c')
PVA = rd('animation/plant_visual_action.c')
TC = rd('orig/td_conveyor_config.h')

# ---------------- A. 禁忌咖啡豆 ----------------
chk('#define PLANT_TABOO_SEC          35.0f' in H, 'A1 PLANT_TABOO_SEC 35s')
chk('#define PLANT_TABOO_ATTACK_MULT   5.0f' in H, 'A2 攻速 ×5')
chk('#define PLANT_TABOO_PRODUCE_MULT  3.0f' in H, 'A3 产速 ×3')
chk('#define PLANT_TABOO_BLINK_SEC     5.0f' in H, 'A4 末尾 5 秒闪烁')
chk('#define PLANT_TABOO_TINT_R        0.359f' in H, 'A5 深灰 0.359')
chk('float taboo_t;' in H, 'A6 Plant 有 taboo_t 字段')
chk('#define PB_DEATH_TABOO_CELL' in PBH, 'A7 PB_DEATH_TABOO_CELL 枚举')
chk('{ "PlantTabooBean",        { PB_DEATH_TABOO_CELL,' in PBC, 'A8 亡语表登记 PlantTabooBean')
chk('#define PB_TABOO_CRUMBLE_TIME 0.625f' in PL, 'A10 崩解时长 0.625s')
chk('static int taboo_once_type(void)' in PL, 'A11 taboo_once_type')
chk('if (type == taboo_once_type()) return PB_TABOO_CRUMBLE_TIME;' in PL,
    'A12 once_bean_crumble_time 含禁忌')
chk('case PB_DEATH_TABOO_CELL:' in PL, 'A13 wake_early 分支')
chk('q->taboo_t = PLANT_TABOO_SEC;' in PL, 'A14 施加 BuffTabooBean')
chk('ev.kind != PB_DEATH_TABOO_CELL' in PL, 'A15 death_event_run 不重复结算')
chk('if (p->taboo_t > 0.0f) m *= PLANT_TABOO_ATTACK_MULT;' in PL, 'A16 攻速倍率接入')
chk('(p->taboo_t > 0.0f ? PLANT_TABOO_PRODUCE_MULT : 1.0f)' in PL, 'A17 产速倍率接入')
chk('battle_world_add_crater_soft(ctx->world, tr, tc);' in PL, 'A18 到期生成软弹坑')
chk('int battle_world_add_crater_soft(' in W, 'A19 add_crater_soft 实现')
chk('int battle_world_add_crater_soft(' in WH, 'A20 add_crater_soft 声明')
chk('*cr = (Crater){1, row, col, 0.0f, soft ? 1 : 0};' in W, 'A21 soft 标记 no_block')
chk('if (!soft) cr->no_block = 0;' in W, 'A21b 硬坑落下仍拦种')
chk('!cr->no_block && cr->age < CRATER_LIFE_SEC' in W, 'A22 软坑不拦种植')
chk('int no_block;' in H, 'A23 Crater.no_block 字段')
chk('p->taboo_t <= PLANT_TABOO_BLINK_SEC' in R, 'A24 渲染闪烁')
chk('PLANT_TABOO_TINT_R * 255.0f' in R, 'A25 渲染深灰乘色')
chk('"PlantTabooBean", "plants_anim/TabooBean/Crumble.png", PLANT_VISUAL_CRUMBLE, 15, 0, 24.0f' in PVA,
    'A26 动作档案 Crumble 15帧@24')
d = os.path.join(ROOT, 'native', 'assets', 'game', 'plants_anim', 'TabooBean')
pages = [f for f in os.listdir(d) if f.startswith('Crumble__part')] if os.path.isdir(d) else []
chk(len(pages) == 4, 'A27 TabooBean Crumble 4 页烘焙产物')

# ---------------- B. 女王灼烧叠层 ----------------
chk('int   burn_layers;' in H, 'B1 Zombie.burn_layers')
chk('static inline void zombie_apply_burn_stack(' in BU, 'B2 zombie_apply_burn_stack 定义')
chk('z->burn_layers += 1;' in BU, 'B3 每次命中 +1 层')
chk('dmg = dps * (float)layers * used;' in BU, 'B4 伤害按层数线性乘算')
chk('z->burn_layers = 1;' in BU, 'B5 非叠层火源重置层数为 1')
chk('z->burn_layers = 0;' in BU and 'z->burn_layers = 0;' in Z, 'B6 燃烧清零含 layers')
chk('zombie_apply_burn_stack(hit, FIREPEA_BURN_DPS, BURN_TIME_SEC);' in C, 'B7 女王直击叠层')
chk('if (queen && !b->no_burn)' in C and 'zombie_apply_burn_stack(z, FIREPEA_BURN_DPS, BURN_TIME_SEC);' in C,
    'B8 女王溅射叠层（no_burn 豁免）')

# ---------------- C. 迪斯科巨人掉头排除 ----------------
chk('int disco_garg_headless = !strcmp(death_name, "ZombieDiscoGargantuar");' in D,
    'C1 识别 ZombieDiscoGargantuar')
chk('if (!edgar_boss && !disco_garg_headless && !td_zombie_is_vehicle(zdef(z)))' in D,
    'C2 不抛头')

# ---------------- D. 7-30 传送带 ----------------
line = [l for l in TC.split('\n') if l.startswith('static const RainPacketConfig CONVEYOR_PACKETS_14[]')]
chk(len(line) == 1, 'D1 pack14 存在')
chk('PlantSunPad' not in line[0], 'D2 骄阳睡莲已从 pack14 移除')
lvl = [l for l in TC.split('\n') if '"Level6_15"' in l]
chk(len(lvl) == 1 and 'CONVEYOR_PACKETS_14,14,' in lvl[0], 'D3 Level6_15 数量 14')
chk('static const char *conveyor_gate_level6_15(' in W, 'D4 门禁函数存在')
chk('if (belt_pk + field_pk < field_ice) return "PlantPumpkinFire";' in W, 'D5 火焰南瓜壳跟极寒投手')
chk('if (world->wave_idx < 5) return name;' in W, 'D6 第 5 波起配平')
chk('layers & MAP_LAYER_BRICK' in W and 'layers & MAP_LAYER_WATER' in W, 'D7 花盆<->砖地 / 莲叶<->水面')
chk('name=conveyor_gate_level6_15(world,name,counts,random_uint);' in W, 'D8 接入更新流程')

print('check_v382: %d ok, %d fail' % (ok, fail))
sys.exit(1 if fail else 0)
