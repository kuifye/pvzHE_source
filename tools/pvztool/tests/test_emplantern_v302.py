# -*- coding: utf-8 -*-
"""v302：缠绕灯草真伤光环 + 亡语拖拽 / 电磁路灯花三件套 / 南瓜灯简化（维护者 2026-11-15）。

需求原文：
  ① 「缠绕灯草（最省事，两个组件都在现成的 plant_try_components / comp_* 框架里，
     3×3 炸 + 亡语拖拽）」
  ② 「电磁路灯花（三件套可以照 comp_planternsix_update() / comp_sunpad_update()
     的样子写一个 comp_emplantern_*，成对放电要新加一个「电流线段」表现层）」
  ③ 「南瓜灯改成，自身血量 4000，可以和普通路灯花一样驱散黑暗就行了。
     价格 75（刚好等于一个坚果 + 一个路灯花。）」

原作依据（resources/pvz_src/）：
  TowerDefensePlantPlanternTanglekelp.cs
    :103 BatchUpdate  -> attackComponent2.CanAttack() 时
                         CreateExplode(pos, (1.5,1.5), eventList, ...)
    :126 DestroySet   -> 水里 DragTargetIntoWaterOnDestroy / 陆地 Hitrack
    :242 Hitrack      -> 2s Tween 推到 groundRight-60 + 3s Dizziness（车类不吃）
  TowerDefensePlantEMPlantern.cs
    :112 PulseInterval 3.0 / AuraDamage 80 / CurrentDamage 200 /
         CurrentDuration 1.6667 / EMPDuration 1.0 / ImmobilizeChance 0.2
    :213 ApplyAuraSlow -> EMSpeedDown time=0.35，timeScale *= 0.5
    :227 DoAuraDamage  -> 3x3，电磁目标 160 / 其它 80
    :407 HitCurrentTargets -> 线段命中 200/400 + 20%/40% EMP（BOSS 免疫）
  ⚠️ v303 维护者把四档伤害全压到 40（光环 80/160 → 40/40，电流 200/400 → 40/40），
     节拍 / 电流时长 / 麻痹概率沿用原作。下面断言钉的是**下调后**的值。
  南瓜灯：维护者明确砍掉原作 8 格 500 点护盾，只保留驱雾。

本测试是静态锁 + Python 复算，不依赖 C 编译器（真编译走编译机）。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TD_PLANT = ROOT / 'native/src/orig/td_plant.h'
PLANTS_C = ROOT / 'native/src/battle/battle_plants.c'
INTERNAL_H = ROOT / 'native/src/battle/battle_internal.h'
RENDER_C = ROOT / 'native/src/battle/battle_render.c'
FOG_C = ROOT / 'native/src/battle/battle_fog.c'

P = TD_PLANT.read_text(encoding='utf-8')
PC = (PLANTS_C.read_text(encoding='utf-8') + '\n' +
      PLANTS_C.with_name('battle_plant_lantern.c').read_text(encoding='utf-8'))
IH = INTERNAL_H.read_text(encoding='utf-8')
RC = RENDER_C.read_text(encoding='utf-8')
FG = FOG_C.read_text(encoding='utf-8')


def fn(src, sig):
    """按签名取函数体（到行首 } 为止）。

    跳过前置声明（`...);`）—— 有些函数在调用点前有一行原型声明，
    按 index(sig) 会先命中那一行，取出来的其实是别的函数体。"""
    m = re.search(re.escape(sig) + r'[^;]{0,220}?\{', src)
    if not m:
        raise AssertionError('找不到函数定义：%s' % sig)
    j = src.index('\n}', m.end())
    return src[m.start():j + 2]


def plant_row(src, save_name):
    """取 TD_PLANTS 里某一行，返回字段列表（已剥注释、去首尾大括号）。"""
    m = re.search(r'\{\s*"%s".*?\},' % re.escape(save_name), src, re.S)
    if not m:
        raise AssertionError('TD_PLANTS 里找不到 %s' % save_name)
    row = re.sub(r'/\*.*?\*/', '', m.group(0), flags=re.S).strip()
    row = row.lstrip('{').rstrip(',}').strip()
    return [f.strip() for f in row.split(',')]


# ---------------------------------------------------------------- ③ 南瓜灯
class TestPumpLantern(unittest.TestCase):
    def test_cost_is_75(self):
        f = plant_row(P, 'PlantPumpLantern')
        self.assertEqual(f[2], '75', '维护者：75 = 一个坚果 50 + 一个路灯花 25')

    def test_hp_is_4000(self):
        f = plant_row(P, 'PlantPumpLantern')
        self.assertEqual(f[4], '4000.0f')

    def test_fog_list_has_it(self):
        """只保留普通路灯花那套驱雾（半径 4），别再给护盾。"""
        m = re.search(r'static const char \*const s_fog_planterns\[\] = \{(.*?)\n\};', FG, re.S)
        self.assertIsNotNone(m, 's_fog_planterns 名单不见了')
        self.assertIn('"PlantPumpLantern"', m.group(1))

    def test_no_shield_mechanic(self):
        """维护者砍掉了原作 8 格 500 点护盾 + 50 秒刷新，代码里不许出现这株的护盾分支。"""
        self.assertNotIn('PlantPumpLantern', PC,
                         'battle_plants.c 里不该有南瓜灯的行为分支')

    def test_plain_plantern_untouched(self):
        f = plant_row(P, 'PlantPlantern')
        self.assertEqual(f[2], '25', '普通路灯花价格不能跟着改')


# ---------------------------------------------------------------- ① 缠绕灯草
class TestPlanternTanglekelp(unittest.TestCase):
    def body(self):
        return fn(PC, 'void battle_plant_lantern_tangle_update(')

    def test_constants(self):
        self.assertIn('#define TLKELP_AURA_SEC   1.5f', PC)
        self.assertIn('#define TLKELP_AURA_DMG  6.6667f', PC)  # v324: 1/3 of 20

    def test_only_this_plant(self):
        self.assertIn('strcmp(d->saveName, "PlantPlanternTanglekelp") != 0', self.body())

    def test_three_by_three_window(self):
        b = self.body()
        self.assertRegex(b, r'abs\(z->row - r\) > 1')
        self.assertRegex(b, r'fabsf\(z->x - px\) > S\(CELL_W \* 1\.5f\)')

    def test_true_damage_skips_armor(self):
        """「真伤」= 直打本体，不能走先扣护甲的 damage_zombie。"""
        b = self.body()
        self.assertIn('damage_zombie_body(z, TLKELP_AURA_DMG)', b)
        self.assertNotIn('damage_zombie(z, TLKELP_AURA_DMG)', b)

    def test_timer_is_own_field_not_melee(self):
        """两个 AttackComponent 计时器独立，光环不能借用 melee_timer。"""
        b = self.body()
        self.assertIn('p->aura_timer', b)
        self.assertNotIn('melee_timer', b)

    def test_registered_in_dispatch(self):
        self.assertIn('battle_plant_lantern_tangle_update(ctx->world, ctx->effects, p, r, c, d, dt);', PC)

    def test_does_not_take_over_melee(self):
        """组件不 return 1：本行 3 列的普通近战仍由 plant_update_melee 跑。"""
        body = fn(PC, 'static void plant_components_update_additive(')
        idx = body.index('battle_plant_lantern_tangle_update(')
        seg = body[idx:idx + 120]
        self.assertNotIn('return 1', seg.split(';')[0])


class TestPlanternTanglekelpDeath(unittest.TestCase):
    def body(self):
        return fn(PC, 'void battle_plant_lantern_tangle_death(')

    def test_hooked_before_used_cleared(self):
        """亡语挂在 plant_death_spawn()：它在 plant_destroy 里、used 归零之前。"""
        body = fn(PC, 'static void plant_death_spawn(')
        self.assertIn('"PlantPlanternTanglekelp"', body)
        self.assertIn('battle_plant_lantern_tangle_death(ctx->world, ctx->effects, g_level, p, r, c);', body)

    def test_targets_are_row_three_cells(self):
        """原作 attackComponent 检查框 (1,0)：只本行、左右各一格。"""
        b = self.body()
        self.assertIn('z->row != r', b)
        self.assertRegex(b, r'fabsf\(z->x - px\) > S\(CELL_W \* 1\.5f\)')

    def test_water_drowns_land_knocks_back(self):
        b = self.body()
        self.assertIn('battle_map_cell_is_water(level, r, c)', b)
        self.assertIn('damage_zombie(z, 100000.0f)', b, '水里直接淹死')
        self.assertIn('z->push_v', b, '陆地走击退通道')
        self.assertIn('TLKELP_DEATH_DIZZY_SEC', b)

    def test_boss_and_vehicle_rules(self):
        b = self.body()
        self.assertIn('TD_ZP_BOSS', b, '原作 BOSS 拽不动')
        self.assertIn('td_zombie_is_vehicle(zdef(z))', b, '车类不吃眩晕')

    def test_knock_landing_is_right_edge_minus_60(self):
        b = self.body()
        self.assertIn('TLKELP_DEATH_KNOCK_PAD', b)
        self.assertIn('terrain_cell_cx(r, COLS - 1)', b)


# ---------------------------------------------------------------- ② 电磁路灯花
class TestEMPlantern(unittest.TestCase):
    def body(self):
        return fn(PC, 'void battle_plant_lantern_em_update(')

    def test_constants_match_source(self):
        self.assertIn('#define EMP_AURA_SEC        3.0f', PC)
        self.assertIn('#define EMP_AURA_DMG       40.0f', PC)
        self.assertIn('#define EMP_AURA_DMG_EM     40.0f', PC)
        self.assertIn('#define EMP_PULSE_SEC       3.0f', PC)
        self.assertIn('#define EMP_BEAM_SEC        1.6666667f', PC)
        self.assertIn('#define EMP_BEAM_DMG       40.0f', PC)
        self.assertIn('#define EMP_BEAM_DMG_EM    40.0f', PC)
        self.assertIn('#define EMP_SLOW_SEC        0.35f', PC)
        self.assertIn('#define EMP_STUN_SEC        1.0f', PC)
        self.assertIn('#define EMP_STUN_CHANCE     0.20f', PC)
        self.assertIn('#define EMP_STUN_CHANCE_EM  0.40f', PC)

    def test_only_this_plant(self):
        self.assertIn('strcmp(d->saveName, "PlantEMPlantern") != 0', self.body())

    def test_aura_slow_guards(self):
        b = self.body()
        self.assertIn('em_is_em_target(z)', b, '只对电磁目标减速')
        self.assertIn('z->freeze > 0.0f', b, '冻结/冰减速期间不上电磁减速')
        self.assertIn('z->slow < EMP_SLOW_SEC', b, '不缩短已有的长减速')
        self.assertIn('TD_ZP_BOSS', b)

    def test_aura_damage_picks_em_variant_for_em_target(self):
        """v303 起两档同值，但判分支必须留着：以后要单独调电磁档不用改结构。"""
        b = self.body()
        self.assertIn('em_is_em_target(z) ? EMP_AURA_DMG_EM : EMP_AURA_DMG', b)

    def test_pairs_are_right_and_down_only(self):
        b = self.body()
        self.assertIn('dir < 2', b)
        self.assertIn('EMP_PAIR_DOWN', b)
        self.assertIn('EMP_PAIR_RIGHT', b)
        body = fn(PC, 'static Plant *em_find_partner(')
        self.assertIn('rr += dr; cc += dc;', body, '隔格也要继续找（原作逐格扫到边界）')

    def test_beam_hits_once_per_pulse(self):
        b = fn(PC, 'static void em_beam_apply(')
        self.assertIn('z->em_pulse == tok', b)
        self.assertIn('z->em_pulse = tok;', b)

    def test_beam_stun_chance_by_target(self):
        b = fn(PC, 'static void em_beam_apply(')
        self.assertIn('em ? EMP_STUN_CHANCE_EM : EMP_STUN_CHANCE', b)
        self.assertIn('z->dizziness_t = EMP_STUN_SEC', b)

    def test_beam_visual_spawned(self):
        b = fn(PC, 'static void em_spawn_beam(')
        self.assertIn('IMPACT_EMP_CURRENT', b)
        self.assertIn('v.life = EMP_BEAM_SEC', b)
        self.assertIn('v.x  = terrain_cell_cx(r, c);', b)
        self.assertIn('v.y  = em_node_y(w, r, c);', b)
        self.assertIn('v.x2 = terrain_cell_cx(pr, pc);', b)
        self.assertIn('v.y2 = em_node_y(w, pr, pc);', b)

    def test_registered_in_dispatch(self):
        self.assertIn('battle_plant_lantern_em_update(ctx->world, ctx->effects, p, r, c, d, dt);', PC)

    def test_hp_and_cost_untouched(self):
        f = plant_row(P, 'PlantEMPlantern')
        self.assertEqual(f[2], '250')
        self.assertEqual(f[4], '1000.0f')


# ---------------------------------------------------------------- 数据结构
class TestDataStructures(unittest.TestCase):
    def test_plant_fields(self):
        self.assertIn('float aura_timer;', IH)
        self.assertIn('float em_next[2];', IH)
        self.assertIn('float em_active[2];', IH)
        self.assertIn('unsigned em_token[2];', IH)

    def test_zombie_token(self):
        self.assertIn('unsigned em_pulse;', IH)

    def test_impact_has_two_endpoints(self):
        self.assertIn('float x2, y2; } ImpactVisual;', IH)
        self.assertIn('#define IMPACT_EMP_CURRENT 42', IH)

    def test_renderer_handles_kind(self):
        self.assertIn('v->kind == IMPACT_EMP_CURRENT', RC)
        self.assertIn('draw_impact_em_current(v);', RC)
        body = fn(RC, 'static void draw_impact_em_current(')
        self.assertIn('vita2d_draw_rectangle', body, '没有电流素材，用亮条拼锯齿')

    def test_other_init_uses_auto_zero_tail(self):
        """老初始化器只给 4~6 个字段，x2/y2 必须靠聚合初始化自动补 0。"""
        self.assertRegex(PC, r'\(ImpactVisual\)\{[^}]*\}', )
        self.assertIn('ImpactVisual v = {0};', PC)


# ---------------------------------------------------------------- 复算
class TestGeometryMath(unittest.TestCase):
    def test_horizontal_beam_window(self):
        """水平电流：同一行 + x 落在两端之间（含 24 世界单位余量）。"""
        def hit(zx, zrow, r, x1, x2):
            lo, hi = min(x1, x2), max(x1, x2)
            return zrow == r and lo - 24 <= zx <= hi + 24
        self.assertTrue(hit(100.0, 2, 2, 80.0, 250.0))
        self.assertFalse(hit(40.0, 2, 2, 80.0, 250.0))
        self.assertFalse(hit(150.0, 3, 2, 80.0, 250.0))

    def test_vertical_beam_window(self):
        """垂直电流：列中心带 ±(半格 + 24) 内，行号落在两端之间。"""
        def hit(zx, zrow, r1, r2, xc, half_cell=36.0):
            return min(r1, r2) <= zrow <= max(r1, r2) and abs(zx - xc) <= half_cell + 24
        self.assertTrue(hit(120.0, 3, 1, 4, 120.0))
        self.assertFalse(hit(200.0, 3, 1, 4, 120.0))
        self.assertFalse(hit(120.0, 5, 1, 4, 120.0))

    def test_pulse_cadence(self):
        """3 秒一发、电流 1.667 秒 -> 一轮里电流占空比约 55%，不会两轮重叠。"""
        self.assertLess(1.6666667, 3.0)
        beams = int(60.0 / 3.0)
        self.assertEqual(beams, 20, '一分钟 20 发')


class TestEMPlanternNumbersV303(unittest.TestCase):
    """v303 数值下调：光环 3s/40（两档同伤）、电流 40（两档同伤）、价格 250。"""

    def test_aura_40_every_3s(self):
        self.assertIn('#define EMP_AURA_SEC        3.0f', PC)
        self.assertIn('#define EMP_AURA_DMG       40.0f', PC)
        self.assertIn('#define EMP_AURA_DMG_EM     40.0f', PC)

    def test_beam_40(self):
        self.assertIn('#define EMP_BEAM_DMG       40.0f', PC)
        self.assertIn('#define EMP_BEAM_DMG_EM    40.0f', PC)

    def test_price_is_250(self):
        row = [l for l in P.splitlines() if '"PlantEMPlantern"' in l][0]
        f = [x.strip() for x in row.strip().strip('{},').split(',')]
        self.assertEqual(f[2], '250', '费用 250（原作值，本轮未动）')

    def test_beat_and_duration_unchanged(self):
        """只降伤害，节拍不动：仍是 3s 一次、电流 1.6667s、麻痹 20%/40%/1s。"""
        self.assertIn('#define EMP_PULSE_SEC       3.0f', PC)
        self.assertIn('#define EMP_BEAM_SEC        1.6666667f', PC)
        self.assertIn('#define EMP_STUN_SEC        1.0f', PC)
        self.assertIn('#define EMP_STUN_CHANCE     0.20f', PC)
        self.assertIn('#define EMP_STUN_CHANCE_EM  0.40f', PC)

    def test_dps_arithmetic(self):
        """复算：光环 40/3s = 13.33 DPS/只（9 格全中才 120 DPS）；
        两条电流各 40/3s，一只僵尸最多同时吃 2 条 = 26.67 DPS。
        单只僵尸上限 ≈ 40 DPS，低于双发豌豆两发对着同一只的 57.2。
        旧值（80/160 + 200/400）单只上限 ≈ 200 DPS，确实过强。"""
        aura = 40.0 / 3.0
        self.assertAlmostEqual(aura, 13.3333, places=3)
        beam = 2 * 40.0 / 3.0
        self.assertAlmostEqual(beam, 26.6667, places=3)
        self.assertLess(aura + beam, 2 * 28.6)  # < 双发豌豆两发对着同一只

    def test_four_damage_macros_differ_only_in_name(self):
        """两档同值后，光环/电流各只剩一个「有效伤害数」，避免以后改一处漏一处。"""
        vals = re.findall(r'#define (EMP_(?:AURA|BEAM)_DMG(?:_EM)?)\s+([0-9.]+)f', PC)
        self.assertEqual(dict(vals), {
            'EMP_AURA_DMG': '40.0', 'EMP_AURA_DMG_EM': '40.0',
            'EMP_BEAM_DMG': '40.0', 'EMP_BEAM_DMG_EM': '40.0',
        })


if __name__ == '__main__':
    unittest.main(verbosity=2)
