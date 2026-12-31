# -*- coding: utf-8 -*-
"""v381/v382: 7-30 (Level6_15) 传送带调整
1) 卡池 CONVEYOR_PACKETS_14 去掉骄阳睡莲 PlantSunPad（15 -> 14），关卡行 packet_count 同步。
2) battle_world.c 新增 conveyor_gate_level6_15：
   - 火焰南瓜壳(PlantPumpkinFire)：带子 + 场上总数 < 场上极寒冰瓜投手(PlantWinterMelonX) 数量时补发一张
   - 第 5 波起：带子上的花盆数 = 空余瓦片格数、莲叶数 = 空余水面格数（缺额优先补，达标后不再多给）
"""
B = '/mnt/nas/project/pvzHE_psv/native/src/'

# ---------- 1. td_conveyor_config.h ----------
p = B + 'orig/td_conveyor_config.h'
s = open(p, encoding='utf-8').read()
lines = s.split('\n')
hit = 0
for i, ln in enumerate(lines):
    if ln.startswith('static const RainPacketConfig CONVEYOR_PACKETS_14[]'):
        assert ln.count('{"PlantSunPad",5,-1,0,-1,0},') == 1, ln.count('{"PlantSunPad",5,-1,0,-1,0},')
        lines[i] = ln.replace('{"PlantSunPad",5,-1,0,-1,0},', '')
        hit += 1
assert hit == 1, hit
s = '\n'.join(lines)
old = '"Level6_15","Default",3,6,0.5,10,CONVEYOR_PACKETS_14,15,CONVEYOR_PRIORITY_14,2,0,0'
new = '"Level6_15","Default",3,6,0.5,10,CONVEYOR_PACKETS_14,14,CONVEYOR_PRIORITY_14,2,0,0'
assert s.count(old) == 1, s.count(old)
s = s.replace(old, new)
open(p, 'w', encoding='utf-8', newline='').write(s)
print('patched td_conveyor_config.h')

# ---------- 2. battle_world.c ----------
p = B + 'battle/battle_world.c'
s = open(p, encoding='utf-8').read()
if 'conveyor_gate_level6_15' not in s:
    anchor = 'void battle_world_update_conveyor(Game *world, float dt, unsigned int (*random_uint)(void)) {'
    assert s.count(anchor) == 1, s.count(anchor)
    gate = r'''/* ---- v381（用户口径）：7-30（Level6_15，FrontlawnNightThreePart 三段式地图：
 * 左 3 列瓦片（要花盆）/ 中 3 列水面（要莲叶）/ 右 3 列草地）--------------
 * 1) 传送带多给一张火焰南瓜壳（PlantPumpkinFire）：带子上 + 场上已种下的
 *    火焰南瓜壳总数 < 场上极寒冰瓜投手（PlantWinterMelonX）数量时补发一张，
 *    按「总数跟场上极寒投手数量保持一致」收敛。南瓜壳不在本关卡池里，
 *    只能由本门禁补发。
 * 2) 从第 5 波起（world->wave_idx 是已发波数，第 5 波进行中 == 5）：
 *    带子上的花盆数尽量 = 空余瓦片格数（瓦片层且整格无植物），
 *    带子上的莲叶数尽量 = 空余水面格数（水面层且整格无植物）。
 *    缺额先补（缺得多的一类优先），达标后从随机池里临时剔除多出来的
 *    花盆/莲叶，避免越屯越多。骄阳睡莲已从本关卡池移除，见
 *    td_conveyor_config.h 的 CONVEYOR_PACKETS_14。
 * 只影响 Level6_15 这一关；池子本体与节奏参数不动。 */
static int conveyor_l615_cell_empty(const Game *world, int row, int col) {
    for (int slot = 0; slot < TD_SLOT_COUNT; ++slot)
        if (world->plants[row][col][slot].used) return 0;
    return 1;
}

static const char *conveyor_l615_pick_slot(Game *world, const int *counts, int want_slot,
                                           unsigned int (*random_uint)(void)) {
    RainPacketConfig filt[CONVEYOR_MAX_POOL];
    int fcounts[CONVEYOR_MAX_POOL], n = 0;
    for (int i = 0; i < world->conveyor.pool_count && i < CONVEYOR_MAX_POOL; ++i) {
        int code = packet_code_of_name(world->conveyor.pool[i].name);
        if (code <= 0 || pb_slot_of(code) != want_slot) continue;
        filt[n] = world->conveyor.pool[i];
        fcounts[n] = counts ? counts[i] : 0;
        ++n;
    }
    if (n <= 0) return 0;
    int idx = rain_select_packet(filt, fcounts, n, random_uint());
    return idx >= 0 ? filt[idx].name : 0;
}

static const char *conveyor_gate_level6_15(Game *world, const char *name,
                                           const int *counts,
                                           unsigned int (*random_uint)(void)) {
    if (!g_level || !g_level->name || strcmp(g_level->name, "Level6_15")) return name;
    if (!world || world->rows <= 0) return name;
    int belt_pk = 0, belt_pot = 0, belt_lily = 0, field_pk = 0, field_ice = 0;
    for (int j = 1; j <= world->seed_count; ++j) {
        int t = world->seeds[j].plant_type;
        if (t <= 0 || t > TD_PLANT_COUNT) continue;
        const char *sn = TD_PLANTS[t - 1].saveName;
        if (!strcmp(sn, "PlantPumpkinFire")) ++belt_pk;
        else if (pb_slot_of(t) == TD_SLOT_POT) ++belt_pot;
        else if (pb_slot_of(t) == TD_SLOT_LILYPAD) ++belt_lily;
    }
    for (int r = 0; r < world->rows && r < MAX_ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            for (int s = 0; s < TD_SLOT_COUNT; ++s) {
                const Plant *p = &world->plants[r][c][s];
                if (!p->used || p->type <= 0 || p->type > TD_PLANT_COUNT) continue;
                const char *sn = TD_PLANTS[p->type - 1].saveName;
                if (!strcmp(sn, "PlantPumpkinFire")) ++field_pk;
                else if (!strcmp(sn, "PlantWinterMelonX")) ++field_ice;
            }
    /* 1) 火焰南瓜壳：带子 + 场上总数追场上极寒冰瓜投手数量。 */
    if (belt_pk + field_pk < field_ice) return "PlantPumpkinFire";
    /* 2) 第 5 波起才做花盆/莲叶配平。 */
    if (world->wave_idx < 5) return name;
    int tgt_pot = 0, tgt_lily = 0;
    for (int r = 0; r < world->rows && r < MAX_ROWS; ++r)
        for (int c = 0; c < COLS; ++c) {
            unsigned layers = (unsigned)battle_map_cell_layers(g_level, r, c);
            if (layers & MAP_LAYER_BRICK) {
                if (conveyor_l615_cell_empty(world, r, c)) ++tgt_pot;
            } else if (layers & MAP_LAYER_WATER) {
                if (conveyor_l615_cell_empty(world, r, c)) ++tgt_lily;
            }
        }
    int d_pot = tgt_pot - belt_pot, d_lily = tgt_lily - belt_lily;
    if (d_pot > 0 || d_lily > 0) {
        int first = (d_pot >= d_lily) ? TD_SLOT_POT : TD_SLOT_LILYPAD;
        const char *pick = conveyor_l615_pick_slot(world, counts, first, random_uint);
        if (!pick)
            pick = conveyor_l615_pick_slot(world, counts,
                     first == TD_SLOT_POT ? TD_SLOT_LILYPAD : TD_SLOT_POT, random_uint);
        if (pick) return pick;
    } else {
        /* 达标后不多给：抽到已经囤满的花盆/莲叶时，从去掉它们后的池里重抽。 */
        int code = packet_code_of_name(name);
        int slot = code > 0 ? pb_slot_of(code) : -1;
        if ((slot == TD_SLOT_POT && belt_pot >= tgt_pot) ||
            (slot == TD_SLOT_LILYPAD && belt_lily >= tgt_lily)) {
            RainPacketConfig filt[CONVEYOR_MAX_POOL];
            int fcounts[CONVEYOR_MAX_POOL], n = 0;
            for (int i = 0; i < world->conveyor.pool_count && i < CONVEYOR_MAX_POOL; ++i) {
                int ci = packet_code_of_name(world->conveyor.pool[i].name);
                int si = ci > 0 ? pb_slot_of(ci) : -1;
                if (si == TD_SLOT_POT && belt_pot >= tgt_pot) continue;
                if (si == TD_SLOT_LILYPAD && belt_lily >= tgt_lily) continue;
                filt[n] = world->conveyor.pool[i];
                fcounts[n] = counts ? counts[i] : 0;
                ++n;
            }
            if (n > 0) {
                int idx = rain_select_packet(filt, fcounts, n, random_uint());
                if (idx >= 0) name = filt[idx].name;
            }
        }
    }
    return name;
}

'''
    s = s.replace(anchor, gate + anchor)
    call_anchor = ('    /* v371：7-10 地刺花盆动态权重（见 conveyor_gate_potspike）。 */\n'
                   '    name=conveyor_gate_potspike(world,name,counts,random_uint);\n'
                   '    if(!name)return;')
    assert s.count(call_anchor) == 1, s.count(call_anchor)
    s = s.replace(call_anchor,
                  call_anchor +
                  '\n    /* v381：7-30 火焰南瓜壳 / 花盆 / 莲叶配平（见 conveyor_gate_level6_15）。 */'
                  '\n    name=conveyor_gate_level6_15(world,name,counts,random_uint);'
                  '\n    if(!name)return;')
    open(p, 'w', encoding='utf-8', newline='').write(s)
    print('patched battle_world.c')
else:
    print('battle_world.c already has gate')
print('ALL OK')
