#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v99 飞卡动画回归：选卡从网格滑上候选栏，取消滑回原格位。

原作里点卡不是「瞬间出现在顶部候选栏」，卡是从网格格位移动上去的；取消时
再滑回原格位。还有一个 trick：在 A 分类选了卡、切到 B 分类再取消，原格位
已经不在屏幕上，这时卡不凭空消失，而是飞回右侧栏对应的分类格，然后迅速
缩小渐隐。
"""
import os
import re
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8') as f:
        return f.read()


def body_of(src, head, tail):
    start = src.index(head)
    return src[start:src.index(tail, start)]


SCENE = 'native/src/scenes/scene_pick.c'


class FlyCardTiming(unittest.TestCase):
    """A 动画参数与状态机。"""

    def test_timing_constants(self):
        src = read(SCENE)
        self.assertIn('#define FLY_UP_TIME 0.22f', src)
        self.assertIn('#define FLY_BACK_TIME 0.20f', src)
        self.assertIn('#define FLY_SHRINK_TIME 0.16f', src)
        self.assertIn('#define FLY_MAX 6', src)

    def test_state_machine_has_shrink_phase(self):
        """0=移动 1=缩小渐隐；只有 shrink 标记的轨迹才进第二阶段。"""
        src = read(SCENE)
        body = body_of(src, 'static void fly_update(float dt)', '\n}\n')
        self.assertIn('f->phase==0 && f->shrink', body)
        self.assertIn('f->phase=1', body)
        self.assertIn('FLY_SHRINK_TIME', body)

    def test_update_runs_before_phase_gate(self):
        """fly_update 必须在 `if (phase != 2) return;` 之前调用，否则
        面板滑入/滑出期间动画会僵住。"""
        src = read(SCENE)
        upd = src.index('fly_update(dt);')
        gate = src.index('if (phase != 2) return;')
        self.assertLess(upd, gate)

    def test_fly_draw_is_topmost(self):
        """飞卡要压过顶部候选栏落位，所以是 pick_draw 的最后一笔。"""
        src = read(SCENE)
        body = body_of(src, 'void pick_draw(void)', '\n}\n')
        tail = body.rstrip().splitlines()[-2:]
        self.assertTrue(any('fly_draw();' in ln for ln in tail), tail)

    def test_clear_on_enter_and_filter(self):
        src = read(SCENE)
        self.assertIn('fly_clear();', body_of(src, 'void pick_enter(void)', 'rebuild_category();'))
        self.assertIn('fly_clear();', body_of(src, 'static void filter_available(void)', 'int out=0'))


class FlyCardWiring(unittest.TestCase):
    """B 选中 / 取消 / 模仿者三条入口都接上了动画。"""

    def test_toggle_starts_both_directions(self):
        src = read(SCENE)
        body = body_of(src, 'static void toggle(int index)', '\n}\n')
        self.assertIn('fly_back(app.picked[j],j);', body)
        self.assertIn('fly_from_grid(type,slot);', body)
        # 取消必须在挪数组之前起动画，否则用到的槽位号已经是别人的
        self.assertLess(body.index('fly_back'), body.index('app.picked_count--'))

    def test_top_slot_tap_starts_back_animation(self):
        src = read(SCENE)
        body = body_of(src, 'for(int i=0;i<app.picked_count;i++) {', 'for(int k=0;k<6;k++)')
        self.assertIn('fly_back(app.picked[i],i);', body)

    def test_imitater_target_flies_from_gray_grid(self):
        src = read(SCENE)
        body = body_of(src, 'static void set_imitater_target(int type)', '\n}\n')
        self.assertIn('fly_from_imit_grid(PICK_MAKE_IMITATER(type),slot);', body)
        gray = body_of(src, 'static void fly_from_imit_grid(int raw,int slot)', '\n}\n')
        self.assertIn('imit_index_at(i)', gray)

    def test_slot_skipped_while_flying(self):
        """正飞向候选栏的卡先留空，否则原地一张 + 飞的一张 = 重影。"""
        src = read(SCENE)
        self.assertIn('if(i<app.picked_count && !fly_covers(app.picked[i])) {', src)
        covers = body_of(src, 'static int fly_covers(int raw)', '\n}\n')
        self.assertIn('fly[i].to_bar', covers)

    def test_same_card_keeps_single_track(self):
        """连点（选中后立刻取消）只保留一条轨迹，不出两个卡影。"""
        src = read(SCENE)
        body = body_of(src, 'static void fly_add(', 'PickFly *f=fly_alloc();')
        self.assertIn('fly[i].raw==raw', body)
        self.assertIn('fly[i].active=0', body)


class FlyCardFallback(unittest.TestCase):
    """C trick：原格位不在当前页时飞回侧栏分类格再缩小渐隐。"""

    def test_back_uses_grid_when_visible(self):
        src = read(SCENE)
        body = body_of(src, 'static void fly_back(int raw,int slot)', '\n}\n')
        self.assertIn('grid_slot_of(type,&gx,&gy)', body)
        self.assertIn('fly_add(raw,0,0,', body)     # to_bar=0, shrink=0

    def test_back_falls_back_to_sidebar_with_shrink(self):
        src = read(SCENE)
        body = body_of(src, 'static void fly_back(int raw,int slot)', '\n}\n')
        fallback = body[body.index('原格位不在当前页'):]
        self.assertIn('fly_add(raw,0,1,', fallback)   # shrink=1
        self.assertIn('SORT_SLOT_CY[tab]', fallback)
        self.assertIn('SORT_SLOT_CX-19.0f', fallback)

    def test_imitater_deselect_goes_to_sidebar_not_grid(self):
        """模仿卡的 raw 高 14 位是目标植物，直接查格位会飞错位置。"""
        src = read(SCENE)
        body = body_of(src, 'static void fly_back(int raw,int slot)', '\n}\n')
        self.assertIn('int type=PICK_TYPE(raw), gray=PICK_IS_IMITATER(raw);', body)
        self.assertIn('!gray && grid_slot_of', body)
        self.assertIn('gray?5:packet_tab_of(type)', body)

    def test_packet_tab_of_maps_categories(self):
        src = read(SCENE)
        body = body_of(src, 'static int packet_tab_of(int type)', '\n}\n')
        self.assertIn('category_matches(k,e->category)', body)
        self.assertIn('strcmp(e->bank,bank)', body)


class FlyCardGeometry(unittest.TestCase):
    """D 飞行终点必须和静态绘制逐像素重合，落位时不能跳一下。"""

    def test_end_rect_matches_slot_draw(self):
        src = read(SCENE)
        up = body_of(src, 'static void fly_to_bar(', '\n}\n')
        self.assertIn('sx,14.0f,38.0f,50.0f', up)
        # 槽位静态绘制：卡框 (x,14,slot_w=38,50)
        self.assertIn('texture(slot,x,14,slot_w,50);', src)
        self.assertIn('float slot_w=38.0f;', src)
        self.assertIn('draw_card_art(p,x+1.5f,19.0f,35.0f);', src)
        self.assertIn('draw_text(x+3.0f,54.0f,1.2f', src)

    def test_start_rect_matches_grid_draw(self):
        src = read(SCENE)
        self.assertIn('gx,gy,CW,CH,1.0f', src)
        self.assertIn('draw_card_art(p,x+(CW-37.0f)*0.5f,y+6.0f,37.0f);', src)
        self.assertIn('draw_text(x+3,y+45,1.2f', src)

    def test_insets_interpolate_to_both_ends(self):
        """ins=1 -> 网格卡 (卡面 37@+2,+6/费用 +45)；ins=0 -> 槽位卡 (35@+1.5,+5/+40)。"""
        src = read(SCENE)
        body = body_of(src, 'static void fly_draw(void)', '\n}\n')
        self.assertIn('float art=35.0f+2.0f*ins;', body)
        self.assertIn('x+1.5f+0.5f*ins,y+5.0f+1.0f*ins', body)
        self.assertIn('y+40.0f+5.0f*ins', body)

        def art_x(ins):
            return 1.5 + 0.5 * ins

        def art_y(ins):
            return 5.0 + 1.0 * ins

        def art_s(ins):
            return 35.0 + 2.0 * ins

        def cost_y(ins):
            return 40.0 + 5.0 * ins

        # 网格：卡框在 y，卡面 y+6、37 见方、水平内缩 (41-37)/2=2，费用 y+45
        self.assertAlmostEqual(art_x(1.0), 2.0)
        self.assertAlmostEqual(art_y(1.0), 6.0)
        self.assertAlmostEqual(art_s(1.0), 37.0)
        self.assertAlmostEqual(cost_y(1.0), 45.0)
        # 槽位：卡框在 14，卡面 19（=14+5）、35 见方、内缩 1.5，费用 54（=14+40）
        self.assertAlmostEqual(art_x(0.0), 1.5)
        self.assertAlmostEqual(art_y(0.0), 5.0)
        self.assertAlmostEqual(art_s(0.0), 35.0)
        self.assertAlmostEqual(14.0 + cost_y(0.0), 54.0)

    def test_ease_out_cubic(self):
        src = read(SCENE)
        body = body_of(src, 'static float fly_ease(float t)', '\n}\n')
        self.assertIn('u*u*u', body)
        self.assertIn('1.0f-u*u*u', body)


class FlyCardRender(unittest.TestCase):
    """E 渲染层：卡面要能随 alpha 淡出。"""

    def test_render_ex_api(self):
        h = read('native/src/rendering/render.h')
        self.assertIn('draw_original_plant_card_rect_ex', h)
        c = read('native/src/rendering/render.c')
        self.assertIn('vita2d_draw_texture_tint_part_scale', c)
        body = body_of(c, 'int draw_original_plant_card_rect_ex(', '\n}\n')
        self.assertIn('gray?&g_plant_card_art_gray:&g_plant_card_art', body)

    def test_existing_wrappers_uncolored(self):
        c = read('native/src/rendering/render.c')
        self.assertIn('return draw_original_plant_card_rect_ex(name,x,y,width,height,0,0xFFFFFFFFu);', c)
        self.assertIn('return draw_original_plant_card_rect_ex(name,x,y,width,height,1,0xFFFFFFFFu);', c)

    def test_fly_draw_uses_alpha(self):
        src = read(SCENE)
        body = body_of(src, 'static void fly_draw(void)', '\n}\n')
        self.assertIn('RGBA8(255,255,255,a)', body)
        self.assertIn('draw_original_plant_card_rect_ex', body)
        self.assertIn('if(a<=3) continue;', body)


if __name__ == '__main__':
    unittest.main(verbosity=2)
