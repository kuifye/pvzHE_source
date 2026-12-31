#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v389 校验：戴夫商店「底座卡槽」（3000 金币一份 -> 1 格，只收花盆/莲叶/盛水陶盆家族）。
在仓库根目录运行：python3 tools/check_v389.py
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "native", "src")
FAIL = []


def rd(path):
    with open(os.path.join(SRC, path), "r", encoding="utf-8") as f:
        return f.read()


def expect(cond, msg):
    if not cond:
        FAIL.append(msg)


shop_h = rd("orig/td_shop_original.h")
rules_c = rd("gameplay/shop_rules.c")
rules_h = rd("gameplay/shop_rules.h")
app_h = rd("app.h")
app_c = rd("app.c")
ps_c = rd("gameplay/plant_sources.c")
ps_h = rd("gameplay/plant_sources.h")
pick_c = rd("scenes/scene_pick.c")
shop_c = rd("scenes/scene_shop.c")
dlg_h = rd("gameplay/shop_dialogue.h")

# ---- 1. 商店表：底座卡槽商品行（3000 金币，max 1，第 2 页第 7 格）----
expect("SHOP_ORIG_BASESLOT = 5" in shop_h, "td_shop_original.h 缺少 SHOP_ORIG_BASESLOT = 5")
expect(re.search(r'\{1,7,SHOP_ORIG_BASESLOT,"BaseSlot"\s*,"底座卡槽"\s*,""\s*,3000,\s*1,1,', shop_h) is not None,
       "td_shop_original.h 缺少底座卡槽商品行（3000/max1）")

# ---- 2. shop_rules 判定 ----
expect("int shop_orig_is_baseslot(int page,int slot);" in rules_h, "shop_rules.h 缺少 is_baseslot 声明")
expect("it->kind==SHOP_ORIG_BASESLOT" in rules_c, "shop_rules.c 缺少 is_baseslot 实现")

# ---- 3. app.h / app.c 容量与卡组 ----
expect("#define APP_BASE_SEEDS_MAX 1" in app_h, "app.h 缺少 APP_BASE_SEEDS_MAX")
expect("int base_picked[APP_BASE_SEEDS_MAX];" in app_h, "app.h 缺少 base_picked 字段")
expect("int app_base_slot_capacity(void);" in app_h, "app.h 缺少 app_base_slot_capacity 声明")
fn = re.search(r"int app_base_slot_capacity\(void\) \{.*?\n\}", app_c, re.S)
expect(fn is not None, "app.c 缺少 app_base_slot_capacity 实现")
if fn:
    expect('shop_orig_key_index("BaseSlot")' in fn.group(0), "底座卡槽容量未按 BaseSlot 商品键取已购份数")
    expect("APP_BASE_SEEDS_MAX" in fn.group(0), "底座卡槽容量未按 APP_BASE_SEEDS_MAX 截断")
pickall = re.search(r"int app_pick_all\(int \*out\) \{.*?\n\}", app_c, re.S)
expect(pickall is not None, "app.c 缺少 app_pick_all")
if pickall:
    expect("app.base_picked_count" in pickall.group(0), "app_pick_all 未合并底座卡槽")
add = re.search(r"static int app_card_add_type\(int type\) \{.*?\n\}", app_c, re.S)
expect(add is not None, "app.c 缺少 app_card_add_type")
if add:
    body = add.group(0)
    expect("plant_is_base(name)" in body, "卡组放入规则未把底座植物路由进底座卡槽")
    expect("app.base_picked_count < app_base_slot_capacity()" in body, "底座卡槽未按已购份数限流")
    expect("for (int i=0;i<app.base_picked_count;++i) if (app.base_picked[i]==type) return 0;" in body,
           "卡组放入规则未对底座卡槽查重")
purch = re.search(r"int app_purchase_shop_orig\(int page,int slot\) \{.*?\n\}", app_c, re.S)
expect(purch is not None, "app.c 缺少 app_purchase_shop_orig")
if purch:
    expect("shop_orig_is_baseslot(page,slot)" in purch.group(0), "底座卡槽购买分支缺失")
sold = re.search(r"int app_shop_orig_sold_out\(int page,int slot\) \{.*?\n\}", app_c, re.S)
expect(sold is not None, "app.c 缺少 app_shop_orig_sold_out")
if sold:
    expect("shop_orig_is_baseslot(page,slot)" in sold.group(0), "底座卡槽售罄分支缺失")

# ---- 4. 底座植物家族判定 ----
expect("int plant_is_base(const char *name);" in ps_h, "plant_sources.h 缺少 plant_is_base 声明")
expect("int plant_is_base(const char *name) {" in ps_c, "plant_sources.c 缺少 plant_is_base 实现")
for n in ("PlantPot", "PlantWaterPot", "PlantPotQX", "PlantLilyPad",
          "PlantLilyPadMagic", "PlantPeaLilyPad", "PlantSunPad", "PlantChomperPot",
          "PlantPotGarlic", "PlantSunPot", "PlantLilyPot", "PlantPeaPot"):
    expect(('"%s"' % n) in ps_c, "底座家族名单缺少 %s" % n)
expect("PlantPotatoMine" not in ps_c.split("PLANT_BASE_NAMES")[1].split("};")[0],
       "底座家族名单误收了 Potato 系")

# ---- 5. 选卡界面：底座卡槽栏 ----
for sym in ("pick_base_bar_width", "pick_base_bar_x", "pick_base_slot_x"):
    expect(("static float %s" % sym) in pick_c, "scene_pick.c 缺少 %s" % sym)
expect("static int base_has(int type) {" in pick_c, "scene_pick.c 缺少 base_has")
expect("plant_is_base(name) && app.base_picked_count<bcap" in pick_c,
       "toggle 未把底座植物路由进底座卡槽")
expect("fly_back(app.base_picked[j],j,2);" in pick_c, "toggle 取消未带底座回程动画")
expect("picked_has(type) || orig_has(type) || base_has(type)" in pick_c,
       "selected() 未计入底座卡槽")
expect("pick_base_slot_x(app_seed_capacity(), app_orig_slot_capacity(), app_base_slot_capacity(), i), 14, 38, 50" in pick_c,
       "底座卡槽缺少触摸命中判定")
expect("card_hold.tray_orig == 2" in pick_c, "松手移除未处理底座卡槽分支")
expect("fly_back(app.base_picked[i],i,2);" in pick_c, "点击移除未带底座回程动画")
expect("(app.picked_count||app.orig_picked_count||app.base_picked_count)" in pick_c,
       "开始战斗按钮未计入底座卡槽")
draw = re.search(r"int bcap=app_base_slot_capacity\(\);", pick_c)
expect(draw is not None, "绘制层缺少底座卡槽条")
if draw:
    expect(pick_c.find("int ocap=app_orig_slot_capacity();") < pick_c.find("int bcap=app_base_slot_capacity();"),
           "底座卡槽条必须画在原版卡槽条之后（紧邻其右）")

# ---- 6. 商店场景与台词 ----
expect('shop_orig_is_baseslot(p,focus))notice="底座卡槽已买满"' in shop_c, "商店售罄提示缺底座卡槽分支")
expect("底座卡槽：原版卡槽再右边的一格专属卡槽" in dlg_h, "商店台词缺底座卡槽条目")

# ---- 7. 总卡组容量装得下 11+2+1 ----
m = re.search(r"#define APP_MAX_SEEDS (\d+)", app_h)
expect(m is not None and int(m.group(1)) >= 14, "APP_MAX_SEEDS 装不下普通 11 + 原版 2 + 底座 1")

if FAIL:
    for f in FAIL:
        print("FAIL:", f)
    sys.exit(1)
print("check_v389: all assertions passed")
