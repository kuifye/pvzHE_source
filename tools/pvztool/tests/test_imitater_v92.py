#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v92 模仿者（原版 PvZ1 机制）静态契约回归。

覆盖四层：
  A 选卡：只在右侧栏出现、带卡框、灰色选择层、灰卡进顶部槽位
  B 编码：picked[] 用高位标记，战斗层能原样解回
  C 战斗：独立 Seed、种下先模仿者、到点变身、变身后走目标逻辑
  D 渲染：v135 起走运行时降饱和滤镜（战场 / 选卡共用一套数学），不再依赖预烘焙灰页
"""
import os
import re
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8') as f:
        return f.read()


class ImitateV92(unittest.TestCase):

    # ---------- A 选卡 ----------
    def test_lmitater_excluded_from_grid(self):
        """左侧网格必须跳过模仿者，否则它会在原版页里出现两次。"""
        src = read('native/src/scenes/scene_pick.c')
        body = src[src.index('static void rebuild_category'):]
        body = body[:body.index('\n}')]
        self.assertIn('"PlantLmitater"', body)
        self.assertRegex(body, r'continue')

    def test_sidebar_entry_has_card_frame(self):
        """右侧栏入口要画 PacketNormal 卡底 + 37x37 卡面，不再画裸卡面。

        v97 起位置由侧栏凹槽中心推导（见 test_pick_slots_v97.py）：
        卡面中心压在 SORT_SLOT_CY[5] 上，卡框相对卡面 -2/-6。
        """
        src = read('native/src/scenes/scene_pick.c')
        self.assertIn('float cy=SORT_SLOT_CY[5], bx=SORT_SLOT_CX-CW*0.5f, by=cy-18.5f-6.0f;', src)
        self.assertIn('texture(card,bx,by+slide,CW,CH)', src)
        self.assertIn('draw_original_plant_card("PlantLmitater",bx+2.0f,by+6.0f+slide,37.0f)', src)
        self.assertNotIn('draw_original_plant_card_rect("PlantLmitater",564.5f', src)

    def test_gray_layer_is_desaturation(self):
        """v97 灰层是「只去掉植物卡的颜色」，不是整屏压暗。"""
        src = read('native/src/scenes/scene_pick.c')
        self.assertIn('static void draw_imitater_layer', src)
        self.assertIn('imit_picking', src)
        self.assertRegex(src, r'if\(imit_picking\) draw_imitater_layer\(\);')
        # 整屏压暗 + 面板压灰 + 逐卡半透明灰罩：三种降亮度的做法都要消失
        self.assertNotIn('RGBA8(18,18,18,130)', src)
        self.assertNotIn('RGBA8(86,90,86,172)', src)
        self.assertNotIn('RGBA8(104,108,104,172)', src)
        # 只换卡贴图
        self.assertIn('texture(gray_card?gray_card:card,x,y,CW,CH)', src)
        self.assertIn('draw_card_art_gray(p,', src)

    def test_gray_layer_hides_action_buttons(self):
        """灰层里不出现查看场地/恢复上次/开始战斗——只有植物卡。"""
        src = read('native/src/scenes/scene_pick.c')
        body = src[src.index('/* 灰层里不出现'):]
        head = body[:body.index('char group_label[80];')]
        self.assertIn('if(!imit_picking)', head)
        for label in ('查看场地', '恢复上次', '开始战斗'):
            self.assertIn(label, head)
        # 灰层函数体内不能再画按钮
        layer = src[src.index('static void draw_imitater_layer'):]
        layer = layer[:layer.index('\n}\n')]
        self.assertNotIn('texture(button', layer)
        self.assertNotIn('查看场地', layer)

    def test_imitater_pool_is_original_only(self):
        src = read('native/src/scenes/scene_pick.c')
        body = src[src.index('static void rebuild_imitater_pool'):]
        body = body[:body.index('\n}')]
        self.assertIn('"Original"', body)
        self.assertIn('"PlantLmitater"', body)   # 不能模仿自己

    # ---------- B 编码 ----------
    def test_pick_encoding_macros(self):
        h = read('native/src/app.h')
        self.assertIn('#define PICK_IMITATER_FLAG 0x4000', h)
        self.assertIn('#define PICK_TYPE(v)', h)
        self.assertIn('#define PICK_IS_IMITATER(v)', h)
        self.assertIn('#define PICK_MAKE_IMITATER(t)', h)

    def test_selected_ignores_imitater_card(self):
        """普通卡的去重/选中判定不能把模仿卡当成同一株。"""
        src = read('native/src/scenes/scene_pick.c')
        body = src[src.index('static int selected'):]
        body = body[:body.index('\n}')]
        self.assertIn('PICK_IS_IMITATER', body)

    def test_filter_keeps_imitater(self):
        """关卡卡池过滤时，模仿卡不能被 available_in_bank(type) 直接丢掉。"""
        src = read('native/src/scenes/scene_pick.c')
        body = src[src.index('static void filter_available'):]
        body = body[:body.index('\n}\nstatic void restore_available')]
        self.assertIn('PICK_TYPE(raw)', body)
        self.assertIn('PICK_IS_IMITATER(raw)', body)

    def test_battle_set_seeds_decodes(self):
        src = read('native/src/battle/battle.c')
        body = src[src.index('void battle_set_seeds'):]
        body = body[:body.index('g.seed_count = s_seed_n;')]
        self.assertIn('PICK_TYPE(raw)', body)
        self.assertIn('PICK_IS_IMITATER(raw)', body)
        self.assertIn('.imitater =', body)

    # ---------- C 战斗 ----------
    def test_seed_has_imitater_flag(self):
        h = read('native/src/battle/battle_internal.h')
        seed = h[h.index('} Seed;') - 600:h.index('} Seed;')]
        self.assertIn('int imitater;', seed)

    def test_plant_has_transform_fields(self):
        h = read('native/src/battle/battle_internal.h')
        # 窗口要覆盖整个 Plant 结构体：v128 之后新增的 asleep/wake_t 等字段
        # 与注释早已超过原来的 700 字符，旧窗口会漏检 imitater_* 三个字段。
        plant = h[h.index('} Plant;') - 4000:h.index('} Plant;')]
        for f in ('imitater_target', 'imitater_timer', 'imitater_gray'):
            self.assertIn(f, plant)

    def test_transform_switches_type(self):
        src = read('native/src/battle/battle_plants.c')
        body = src[src.index('static void plant_update_one'):]
        body = body[:body.index('const TowerDefensePlantRow *d = pdef(p->type);')]
        self.assertIn('p->imitater_target > 0', body)
        self.assertIn('p->type = p->imitater_target;', body)
        self.assertIn('p->imitater_gray = 1;', body)
        # 变身前必须直接 return，不能带着模仿者的身份去打人/产阳光
        self.assertRegex(body, r'return;')

    def test_plant_keeps_target_hp(self):
        """血量按目标植物算：变身后就是那株植物，中途被打掉要按目标耐久结算。"""
        src = read('native/src/battle/battle_actions.c')
        self.assertIn('pdef(sd->plant_type)->hitpoints', src)
        self.assertIn('imitater_base_type()', src)

    # ---------- D 渲染 ----------
    def test_sprite_draw_supports_gray(self):
        """v135：灰态走 png_sprite_page_ex 的运行时降饱和变体，不再换路径。"""
        src = read('native/src/animation/plant_sprite.c')
        self.assertIn('int plant_sprite_draw_ex', src)
        self.assertIn('png_sprite_page_ex(', src)
        self.assertNotIn('gray_rel(', src)
        self.assertNotIn('"plants_anim_gray/', src)  # 不能再出现预烘焙路径字面量
        self.assertIn('int plant_sprite_draw(const char *plant_name', src)
        # 老接口必须仍然存在并转调 ex(gray=0)，否则 zen/预览等调用点会断
        self.assertRegex(src, r'return plant_sprite_draw_ex\([^;]*,\s*0\);')

    def test_battle_uses_gray_when_transformed(self):
        src = read('native/src/battle/battle_render.c')
        self.assertIn('p->imitater_gray', src)
        # 战斗种子栏的模仿卡要压灰
        self.assertIn('sd->imitater', src)

    def test_single_desaturate_implementation(self):
        """v135：只有一套 HSL 保 L 的数学，四条链路都调它。

        之前 bake_imitater_gray.py（BT.601 亮度）与 bake_pick_gray.py
        （HSL L 保持）算法互相矛盾，同一株植物在战场和选卡灰得不一样。
        """
        c = read('native/src/rendering/sprite_desaturate.c')
        self.assertIn('sprite_desaturate_rgba', c)
        self.assertIn('(hi + lo) >> 1', c)
        self.assertIn('p[0] = (unsigned char)', c)
        cache = read('native/src/animation/png_sprite_cache.c')
        self.assertIn('sprite_desaturate_texture(t, SPRITE_DESATURATE_FULL)', cache)
        self.assertIn('PNG_DESAT_SUFFIX', cache)
        card = read('native/src/rendering/render.c')
        self.assertIn('sprite_desaturate_texture(*tex', card)
        pick = read('native/src/scenes/scene_pick.c')
        self.assertIn('sprite_desaturate_texture(gray_card', pick)

    def test_package_excludes_baked_gray(self):
        """v135：预烘焙灰页不再进包（约 13 MB 死资源）。"""
        py = read('native/package_data.py')
        self.assertNotIn("'PVZH/assets/game/plants_anim_gray'", py)
        self.assertNotIn("'PVZH/assets/game/pick_gray'", py)
        cmake = read('native/CMakeLists.txt')
        self.assertNotIn('FILE assets/game/pick_gray/', cmake)
        self.assertIn('src/rendering/sprite_desaturate.c', cmake)

    def test_imitater_w_is_untouched(self):
        """坚果模仿者是另一株植物，不该被这轮的过滤/机制改到。"""
        cats = read('native/src/orig/td_packet_categories.h')
        self.assertIn('"PlantImitaterW"', cats)
        src = read('native/src/scenes/scene_pick.c')
        grid = src[src.index('static void rebuild_category'):]
        grid = grid[:grid.index('\n}')]
        self.assertNotIn('PlantImitaterW', grid)


if __name__ == '__main__':
    unittest.main()
