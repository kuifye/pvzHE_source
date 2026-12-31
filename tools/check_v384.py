#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v384：大嘴花盆管道 / 狂野机枪手 1.5s / 巨型南瓜壳套两格炮 /
普通卡槽扩到 11 / 原版卡槽（0..2 格）/ 商店货架紧凑排序。"""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
read = lambda rel: (ROOT / rel).read_text(encoding='utf-8')
PLANT = read('native/src/orig/td_plant.h')
BP = read('native/src/battle/battle_plants.c')
BA = read('native/src/battle/battle_actions.c')
BZ = read('native/src/battle/battle_zombie_melee_target.c')
APPH = read('native/src/app.h')
APPC = read('native/src/app.c')
FLOW = read('native/src/app_scene_flow.inc')
PICK = read('native/src/scenes/scene_pick.c')
SHOP = read('native/src/scenes/scene_shop.c')
ORIG = read('native/src/orig/td_shop_original.h')
RULES = read('native/src/gameplay/shop_rules.c')
RULH = read('native/src/gameplay/shop_rules.h')
SRC = read('native/src/gameplay/plant_sources.c')
SRCH = read('native/src/gameplay/plant_sources.h')
DLG = read('native/src/gameplay/shop_dialogue.h')

def chk(cond, msg):
    print(('PASS ' if cond else 'FAIL ') + msg)
    assert cond, msg

# ---- 1. 狂野机枪射手攻速 +1/3 ----
chk('{ "PlantWildPea", "狂野机枪射手", 300, 30.0f, 1000.0f, 1.5f,' in PLANT,
    'A1 狂野机枪射手 fireInterval 2.0 -> 1.5s')

# ---- 2. 大嘴花盆管道 ----
chk('static void chomperpot_relay(' in BP, 'B1 chomperpot_relay 实现')
chk('strcmp(pdef(p->type)->saveName, "PlantChomperPot")' in BP, 'B2 仅大嘴花盆调用')
chk('chomperpot_relay(ctx, p, p->row, p->col);' in BP, 'B3 咀嚼期间每帧驱动管道')
chk('q->chew_timer <= 0.0f) continue;' in BP, 'B4 只传送到正在咀嚼的其它盆')
chk('z->row = nr;' in BP and 'z->x = nx + dx;' in BP, 'B5 传送到目标盆所在行并保留偏移')

# ---- 3. 巨型南瓜壳套两格宿主 ----
chk('int span_overlay_host = slot == TD_SLOT_SURROUND && span > 1 &&' in BA,
    'C1 两格壳可罩同跨度的两格宿主')
chk('if (pb_plant_col_span(sd->plant_type) <= 1) return 0;' in BA,
    'C2 一格壳与加农炮仍互斥')
chk('Plant *cover = &world->plants[z->row][col - 1][TD_SLOT_SURROUND];' in BZ,
    'C3 僵尸站右半格也先啃罩子')
chk('{ "PlantPumpkinBig", 1, 0 }' in read('native/src/orig/td_plant_extend_grid.h'),
    'C4 巨型南瓜壳本身是两格壳')

# ---- 4. 普通卡槽扩到 11 ----
chk('#define APP_PLAYABLE_MAX_SEEDS 11' in APPH, 'D1 普通卡槽上限 11')
chk('capacity>=11' in RULES, 'D2 shop_next_slot_stage 11 格封顶')

# ---- 5. 原版卡槽 ----
chk('APP_ORIG_SEEDS_MAX 2' in APPH, 'E1 原版卡槽上限 2 格')
chk('int orig_picked[APP_ORIG_SEEDS_MAX];' in APPH, 'E2 App 新增 orig_picked')
chk('SHOP_ORIG_ORIGSLOT' in ORIG, 'E3 原版商品类型 OrigSlot')
chk('"OrigSlot"' in ORIG and '"原版卡槽"' in ORIG, 'E4 货架新增原版卡槽商品')
chk('shop_orig_is_origslot' in RULH and 'shop_orig_is_origslot' in RULES, 'E5 规则接口')
chk('int app_orig_slot_capacity(void)' in APPC, 'E6 app_orig_slot_capacity')
chk('int app_pick_all(int *out)' in APPC, 'E7 app_pick_all 合并两槽')
chk('return n<=0?1000:2000;' in APPC, 'E8 原版卡槽 1000/2000 阶梯')
chk('int n = app_pick_all(all);' in FLOW and 'battle_set_seeds(all, n);' in FLOW,
    'E9 战斗卡组 = 普通 + 原版合并')
chk('plant_is_narrow_original' in SRCH and 'plant_is_narrow_original' in SRC,
    'E10 狭义原版判定统一到 plant_sources')
chk('if(is_narrow_original(name) && app.orig_picked_count<ocap)' in PICK,
    'E11 选卡：原版植物优先进原版卡槽')
chk('pick_orig_bar_x(capacity)' in PICK and 'pick_orig_slot_x' in PICK,
    'E12 原版卡槽紧贴普通卡槽右侧绘制')
chk('texture(slot_bar,obx,0,obw,75);' in PICK, 'E13 原版卡槽复用普通卡槽底图')
chk('"原版卡槽：选卡时右侧多出一格专属卡槽，只放原版植物！"' in DLG,
    'E14 戴夫台词登记原版卡槽（行宽仍为 8）')
chk('app_shop_orig_sold_out' in APPC and 'app_shop_orig_owned(page,slot)>=shop_orig_max_owned(page,slot)' in APPC,
    'E15 最多卖两份后售罄')

# ---- 6. 商店货架紧凑排序 ----
chk('static void item_pos(int vis_idx,int vis_n,float *ox,float *oy)' in SHOP,
    'F1 可见商品按 4 列网格居中排布')
chk('static int visible_slots(int p,int out[8])' in SHOP, 'F2 按可见商品压紧')
chk('if(p<SHOP_ORIG_PAGE_COUNT) return p==1 && i==5;' in SHOP,
    'F3 隐藏页 1 重复的 FirstAid 并留出原版卡槽位置')
chk('item_pos(vi,vn,&vx,&vy);' in SHOP and 'item_pos(vi,vn,&x,&y);' in SHOP,
    'F4 点击热区与绘制共用同一套紧凑坐标')
chk('else if(shop_orig_is_origslot(p,focus))notice="原版卡槽已买满";' in SHOP,
    'F5 原版卡槽售罄提示')

print('v384 batch: PASS')
