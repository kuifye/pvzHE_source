# -*- coding: utf-8 -*-
"""v296：寒冰仙人掌调价降速 + 辣椒大炮菇火焰炮弹 + 弱冰冻免疫（维护者 2026-11-15）。

三条需求原文：
  ① 「把寒冰仙人掌的价格上调 25，攻击速度降低到 2 秒一下。」
  ② 「辣椒大炮菇，加上大喷菇的同款特效，然后子弹接触僵尸时，会造成一个
     3*3 的溅射，并用上一个火焰烧灼的特效。10% 概率对 3*3 格造成 100 点伤害，
     如果被这个伤害炸死，会触发那个化成灰的特效（相当于被灰烬烧死）。」
  ③ 「然后辣椒大炮菇和川菜投手一样免疫弱冰冻。」

实现落点（全部走既有通道，不新开机制）：
  · td_plant.h      PlantIceCactus  cost 300 -> 325、fireInterval 1.5 -> 2.0
  · battle_plants.c k_fume_family_names 加 PlantPowShroom（喷雾视觉，
                    近战 AOE 与投射两条路径共用同一份名单）
                    fire_bullet_proj() 按发射者置 Bullet.pow_blast
  · battle_internal.h  Bullet.pow_blast
  · battle.c        powshroom_after_hit()：3x3 溅射 + 灼烧 + 10% 100 点
                    （damage_zombie_ash 灰烬通道）
  · plant_behavior.c pb_deep_cold_immune() 按保存名显式列两株喷火炮台

本测试是静态锁 + Python 复算，不依赖 C 编译器（真编译走编译机）。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
TD_PLANT = ROOT / 'native/src/orig/td_plant.h'
PLANTS_C = ROOT / 'native/src/battle/battle_plants.c'
BATTLE_C = ROOT / 'native/src/battle/battle.c'
INTERNAL_H = ROOT / 'native/src/battle/battle_internal.h'
BEHAVIOR_C = ROOT / 'native/src/gameplay/plant_behavior.c'

P = TD_PLANT.read_text(encoding='utf-8')
PC = PLANTS_C.read_text(encoding='utf-8')
BC = BATTLE_C.read_text(encoding='utf-8')
IH = INTERNAL_H.read_text(encoding='utf-8')
BH = BEHAVIOR_C.read_text(encoding='utf-8')


def fn(src, sig):
    """按签名取函数体（到行首 } 为止）。"""
    i = src.index(sig)
    j = src.index('\n}', i)
    return src[i:j + 2]


def plant_row(src, save_name):
    """取 TD_PLANTS 里某一行，返回字段列表（已剥注释、去首尾大括号）。"""
    m = re.search(r'\{\s*"%s".*?\},' % re.escape(save_name), src, re.S)
    if not m:
        raise AssertionError('TD_PLANTS 里找不到 %s' % save_name)
    row = re.sub(r'/\*.*?\*/', '', m.group(0), flags=re.S).strip()
    row = row.lstrip('{').rstrip(',}').strip()
    return [f.strip() for f in row.split(',')]


# ---------------------------------------------------------------- ① 寒冰仙人掌
class TestIceCactus(unittest.TestCase):
    def test_cost_up_25(self):
        f = plant_row(P, 'PlantIceCactus')
        # saveName, cnName, cost
        self.assertEqual(f[2], '325', '费用应为 300 + 25 = 325')
        self.assertEqual(f[1], '"寒冰仙人掌"')

    def test_fire_interval_two_seconds(self):
        f = plant_row(P, 'PlantIceCactus')
        # cost, packetCooldown, hitpoints, fireInterval
        self.assertAlmostEqual(float(f[5].rstrip('f')), 2.0, places=3,
                               msg='攻击间隔应为 2 秒')

    def test_other_numbers_untouched(self):
        f = plant_row(P, 'PlantIceCactus')
        self.assertEqual(f[3], '15.0f', '卡牌冷却动不得')
        self.assertEqual(f[4], '300.0f', '血量动不得')
        self.assertEqual(f[8], '20.0f', '单发伤害动不得')

    def test_no_override_resurrects_old_interval(self):
        """覆盖表里不许出现寒冰仙人掌的 fire_interval —— 否则 td_plant.h 的
        2.0 会被 pb_fire_interval() 的覆盖值顶掉。"""
        ov = (ROOT / 'native/src/gameplay/plant_behavior_overrides.h').read_text(encoding='utf-8')
        self.assertNotIn('PlantIceCactus', ov)


# ---------------------------------------------------------------- ② 大喷菇特效
class TestFumeVisual(unittest.TestCase):
    def test_powshroom_in_fume_family(self):
        m = re.search(r'static const char \*const k_fume_family_names\[\] = \{(.*?)\n\};',
                      PC, re.S)
        self.assertIsNotNone(m, 'k_fume_family_names 名单不见了')
        self.assertIn('"PlantPowShroom"', m.group(1),
                      '辣椒大炮菇应复用大喷菇那段 1 秒雾团')

    def test_both_attack_paths_use_the_list(self):
        """近战 AOE 与投射两条路径都要调 is_fume_family_puff()，
        否则「同款特效」只出一半。"""
        code = re.sub(r'/\*.*?\*/', '', PC, flags=re.S)   # 注释里那处「原来这里是」不算
        self.assertEqual(code.count('is_fume_family_puff(d->saveName)'), 2,
                         '应正好两处：shooter 每轮开火 + 近战 ready')


# ---------------------------------------------------------------- ② 炮弹标记
class TestBulletFlag(unittest.TestCase):
    def test_bullet_has_flag(self):
        m = re.search(r'([^\n]*)\n\s*int\s+pow_blast;', IH)
        self.assertIsNotNone(m, 'Bullet 缺 pow_blast 字段')
        self.assertIn('v296', IH[max(0, m.start() - 900):m.start() + 40],
                      '字段旁应留下 v296 口径注释')

    def test_set_by_shooter_name(self):
        body = fn(PC, 'static void fire_bullet_proj(')
        self.assertRegex(body, r'PlantPowShroom"\)\)\s*b->pow_blast\s*=\s*1;',
                         '应由发射者 saveName 置位，别按弹种铺开')

    def test_flag_starts_zero(self):
        """memset 清零保证其它炮弹不带这个位。"""
        body = fn(PC, 'static void fire_bullet_proj(')
        self.assertIn('memset(b, 0, sizeof(*b));', body)


# ---------------------------------------------------------------- ② 命中结算
class TestPowshroomHit(unittest.TestCase):
    def body(self):
        return fn(BC, 'static void powshroom_after_hit(')

    def test_numbers(self):
        self.assertIn('#define POWSHROOM_BLAST_CHANCE 0.10f', BC)
        self.assertIn('#define POWSHROOM_BLAST_DMG    100.0f', BC)
        self.assertIn('#define POWSHROOM_BURN_DPS     10.0f', BC)
        self.assertIn('#define POWSHROOM_SPLASH_SCALE 0.5f', BC)
        # 3x3 = 中心格 ±1
        self.assertIn('POWSHROOM_BOX_CELLS    1', BC)

    def test_three_by_three_window(self):
        b = self.body()
        self.assertRegex(b, r'abs\(z->row - row\) > POWSHROOM_BOX_CELLS')
        self.assertRegex(b, r'abs\(zombie_grid_col\(z->x\) - col\) > POWSHROOM_BOX_CELLS')

    def test_burn_applied(self):
        b = self.body()
        self.assertIn('zombie_apply_burn_vals(hit, POWSHROOM_BURN_DPS, BURN_TIME_SEC)', b)
        self.assertIn('zombie_apply_red_heat(hit, RED_HEAT_ORIG_SEC)', b)
        self.assertGreaterEqual(b.count('zombie_apply_burn_vals(z'), 1,
                                '溅射目标同样要挂灼烧')

    def test_blast_uses_ash_channel(self):
        b = self.body()
        self.assertIn('damage_zombie_ash(z, POWSHROOM_BLAST_DMG)', b,
                      '被 100 点炸死的必须走灰烬通道才会化成灰')
        self.assertNotIn('damage_zombie(z, POWSHROOM_BLAST_DMG)', b)

    def test_blast_is_one_roll_per_bullet(self):
        b = self.body()
        self.assertEqual(b.count('rndf(0.0f, 1.0f)'), 1,
                         '每发弹只掷一次 10%，别在循环里掷')

    def test_splash_skips_friendly_and_dead(self):
        b = self.body()
        self.assertIn('!z->used || z->dying || z->hypno', b)
        self.assertIn('zombie_underground_hidden(z)', b)

    def test_shield_and_nut_filter(self):
        b = self.body()
        self.assertIn('zombie_absorbs_pea_fire(hit)', b)
        self.assertIn('zombie_is_wallnut_head(hit)', b)

    def test_blast_visual(self):
        b = self.body()
        self.assertIn('0.0f, 14, 57.0f / 60.0f', b, '复用火爆辣椒那团 57 帧火焰')
        self.assertIn('audio_sfx_play("ExplodeJalapeno")', b)

    def test_hooked_in_bullet_hit(self):
        body = fn(BC, 'static void bullet_hit(')
        self.assertIn('if (b->pow_blast) powshroom_after_hit(b, z);', body)


# ---------------------------------------------------------------- ③ 弱冰冻免疫
class TestWeakFreezeImmune(unittest.TestCase):
    def body(self):
        return fn(BH, 'int pb_deep_cold_immune(int type)')

    def test_both_fire_turrets_listed(self):
        b = self.body()
        self.assertIn('"PlantJalapult"', b, '川菜投手是参照物，必须留在名单里')
        self.assertIn('"PlantPowShroom"', b, '辣椒大炮菇要与川菜同口径')

    def test_state_only_not_damage(self):
        """这两株只免状态；伤害免疫仍只认「冰」字，别顺手给它们开伤害免疫。"""
        b = self.body()
        idx = b.index('"PlantPowShroom"')
        seg = b[idx:idx + 200]
        self.assertIn('return PB_DEEPCOLD_IMMUNE_STATE;', seg)
        self.assertNotIn('PB_DEEPCOLD_IMMUNE_DAMAGE', seg)

    def test_all_plant_cold_entries_use_the_guard(self):
        """植物侧挂冷冻状态的三条通路都必须先问免疫，否则「免疫」是空话。"""
        src = (ROOT / 'native/src/battle/battle_plants.c').read_text(encoding='utf-8')
        self.assertGreaterEqual(src.count('pb_deep_cold_immune'), 2,
                                '深寒结算 + 6号路灯花光环两处都要判')


# ---------------------------------------------------------------- 复算：3x3
def in_box(r0, c0, r, c):
    return abs(r - r0) <= 1 and abs(c - c0) <= 1


class TestBoxMath(unittest.TestCase):
    def test_window_is_nine_cells(self):
        cells = [(r, c) for r in range(-2, 5) for c in range(-2, 5) if in_box(1, 1, r, c)]
        self.assertEqual(len(cells), 9)

    def test_corners_in_far_corner_out(self):
        self.assertTrue(in_box(3, 4, 2, 3))
        self.assertTrue(in_box(3, 4, 4, 5))
        self.assertFalse(in_box(3, 4, 5, 4))
        self.assertFalse(in_box(3, 4, 3, 6))


if __name__ == '__main__':
    unittest.main(verbosity=2)
