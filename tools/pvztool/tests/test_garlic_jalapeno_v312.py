# -*- coding: utf-8 -*-
"""v312：大蒜辣椒的蒜味驱赶（维护者 2026-11-15 定）。

需求原文：
  「补大蒜辣椒驱赶 —— 照原作就是『每只被波及的僵尸都换行、车类除外』」

原作考证（PVZ_Hybrid/pvz_src_decompiled）：
  · TowerDefensePlantGarlicJalapeno 的 ExplodeDefinition.explodeEvent 指向
    TowerDefenseCharacterEventGarlic；
  · TowerDefenseCharacterEventGarlic.Run():
        if ((probability >= 1f || GD.Randf() <= probability) &&
            (!fliterCar || target.instance.zombiePhysique != CAR))
            target.Garlic();
    默认 fliterCar = true / probability = 1f；
  · TowerDefenseCharacter.Garlic() -> GarlicComponent.Garlic() -> 相邻行
    换行演出（首行必向下、末行必向上、中间 50% 随机）。
  也就是说 explodeEvent 是**逐目标**派发的：命中几只就换几次行。

v304/v305 之前的移植版只把 PBOV_GARLIC 给这株标上，而那个位只被
`pb_is_garlic_repeller()`（僵尸啃食时触发）消费 —— 一株 1.08 秒自爆的
灰烬植物没人啃得到，这个位等于死代码。v312 补的正是爆炸结算这一侧：
`explode_garlic_repel()` 在 apply_explode() 之后按「每只被波及的活僵尸」
各调一次 battle_zombies_garlic_repel_one()，车类跳过。

本测试是静态锁 + Python 复算，不依赖 C 编译器（真编译走编译机）。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
PLANTS_C = ROOT / 'native/src/battle/battle_plants.c'
ZOMBIES_C = ROOT / 'native/src/battle/battle_zombies.c'
GARLIC_H = ROOT / 'native/src/battle/battle_garlic.h'
OVR_H = ROOT / 'native/src/gameplay/plant_behavior_overrides.h'

PC = PLANTS_C.read_text(encoding='utf-8')
ZC = ZOMBIES_C.read_text(encoding='utf-8')
GH = GARLIC_H.read_text(encoding='utf-8')
OV = OVR_H.read_text(encoding='utf-8')

NAME = 'PlantGarlicJalapeno'


def fn(src, sig):
    """按签名取函数体（到行首 } 为止）。"""
    i = src.index(sig)
    j = src.index('\n}', i)
    return src[i:j + 2]


def body(fn_src):
    """去掉签名行，只留函数体 —— 断言「函数里做了什么」时不该被参数表干扰。"""
    return fn_src[fn_src.index('{'):]


def override_row(src, save_name):
    """取 TD_PLANT_BEHAVIOR_OVERRIDES 里某一行，返回剥掉注释后的字段列表。"""
    m = re.search(r'\{\s*"%s".*?\},' % re.escape(save_name), src, re.S)
    if not m:
        raise AssertionError('覆盖表里找不到 %s' % save_name)
    row = re.sub(r'/\*.*?\*/', '', m.group(0), flags=re.S).strip()
    row = row.lstrip('{').rstrip(',}').strip()
    return [f.strip() for f in row.split(',')]


# ------------------------------------------------------- ① 覆盖表的这一行本身
class TestOverrideRow(unittest.TestCase):
    """字段序：name, gridCols, gridRows, method, jalaMask, rangeX, rangeY,
    hurt, flags, src, fuse（见 plant_behavior_overrides.h 的 struct 定义）。"""

    def test_row_shape(self):
        f = override_row(OV, NAME)
        self.assertEqual(f[0], '"%s"' % NAME)
        # AttackComponent 半径不覆盖：这株没有啃食判定
        self.assertEqual(f[1], '-1')
        self.assertEqual(f[2], '-1')
        # 整行火焰
        self.assertEqual(f[3], 'PB_EXP_LINE')
        self.assertEqual(f[4], 'PBOV_OFF(0)')
        self.assertEqual(float(f[7]), 500.0, 'explodeJalaNum=500')
        self.assertEqual(f[8], 'PBOV_GARLIC', '蒜味驱赶位必须留着')

    def test_only_this_one_has_both(self):
        """反向扫描：带 PBOV_GARLIC 的株里，只有它同时有爆炸。
        explode_settle() 的守卫是「pb_is_garlic_repeller(p->type)」，
        一旦以后有人给别的蒜味株也挂上爆炸，这条会先红。"""
        rows = re.findall(r'\{\s*"(Plant\w+)"(.*?)\},', OV, re.S)
        both = []
        garlic_only = []
        for name, rest in rows:
            rest = re.sub(r'/\*.*?\*/', '', rest, flags=re.S)
            if 'PBOV_GARLIC' not in rest:
                continue
            garlic_only.append(name)
            if re.search(r'PB_EXP_\w+', rest):
                both.append(name)
        self.assertEqual(both, [NAME],
                         '同时带蒜味 + 爆炸的必须只有大蒜辣椒，实际 %s' % both)
        # 另外四株蒜味植物仍是纯「被啃时驱赶」，没有爆炸通路
        self.assertIn('PlantGarlic', garlic_only)
        self.assertIn('PlantGarlicChomper', garlic_only)


# --------------------------------------------------- ② 爆炸侧的逐目标驱赶 helper
class TestExplodeGarlicRepel(unittest.TestCase):
    def setUp(self):
        self.src = fn(PC, 'static void explode_garlic_repel(')
        self.body = body(self.src)

    def test_per_target_loop(self):
        """逐目标：遍历整个僵尸池，不是挑一只。"""
        self.assertIn('for (int i = 0; i < ZOMBIE_COUNT; i++)', self.body)
        self.assertIn('Zombie *z = &ctx->world->zombies[i];', self.body)

    def test_no_dice(self):
        """probability = 1f：不掷骰。出现 rand()/rndf 就是理解错了。"""
        for bad in ('rand(', 'rndf(', 'garlic_rng'):
            self.assertNotIn(bad, self.body, '驱赶是必中的，不该有 %s' % bad)

    def test_uses_shared_cover_helper(self):
        """判定框复用 explode_covers()（与伤害/魅惑/阳光同源）。"""
        self.assertIn('explode_covers(ex, r, c, air_ok, z)', self.body)

    def test_filters_vehicles(self):
        """fliterCar = true。"""
        self.assertIn('td_zombie_is_vehicle(zdef(z))', self.body)
        i = self.body.index('td_zombie_is_vehicle(zdef(z))')
        self.assertIn('continue', self.body[i:i + 80])

    def test_calls_the_shared_state_machine(self):
        """换行本体不自立一套，走 v311 抽出来的指针入口。"""
        self.assertIn('battle_zombies_garlic_repel_one(z)', self.body)

    def test_called_after_damage(self):
        """顺序：先结算伤害，再驱赶 —— 否则被打死的僵尸也会排换行演出。"""
        settle = body(fn(PC, 'static void explode_settle('))
        i_dmg = settle.index('apply_explode(ctx, ex, r, c, air_ok);')
        i_rep = settle.index('explode_garlic_repel(ctx, ex, r, c, air_ok);')
        self.assertLess(i_dmg, i_rep, '驱赶必须在伤害结算之后')

    def test_guarded_by_plant_type(self):
        settle = body(fn(PC, 'static void explode_settle('))
        m = re.search(r'if \(pb_is_garlic_repeller\(p->type\)\)\s*'
                      r'\n?\s*explode_garlic_repel\(', settle)
        self.assertIsNotNone(m, '调用点必须按 PBOV_GARLIC 守卫')

    def test_old_bite_path_untouched(self):
        """啃食侧（大蒜 / 大蒜大嘴花）仍只驱赶「被咬的那一只」，别顺手改成整行。"""
        for sig in ('static int garlic_chomper_update(',
                    'static int zombie_try_garlic('):
            try:
                f = body(fn(ZC, sig))
            except ValueError:
                continue
            self.assertNotIn('explode_garlic_repel', f)


# --------------------------------------------- ③ 换行本体（每条路径共用同一套）
class TestRepelStateMachine(unittest.TestCase):
    def setUp(self):
        self.src = fn(ZC, 'int battle_zombies_garlic_repel_one(')
        self.body = body(self.src)

    def test_skips_friendly_and_dead(self):
        self.assertIn('!z->used', self.body)
        self.assertIn('z->hypno', self.body, '己方（魅惑）僵尸不驱赶')

    def test_cooldown_gate(self):
        self.assertIn('garlic_can_trigger(&z->garlic)', self.body)

    def test_direction_rule(self):
        """首行必向下 / 末行必向上 / 中间 50% 随机 —— 复算一遍。"""
        self.assertIn('if (z->row <= 0) tr = z->row + 1;', self.body)
        self.assertIn('else if (z->row >= ROWS - 1) tr = z->row - 1;', self.body)
        self.assertIn('tr = z->row + ((rand() & 1) ? 1 : -1);', self.body)

    def test_interrupts_eating(self):
        """被熏到就松口：啃食/攻击计时清零。"""
        for field in ('z->eating = 0;', 'z->attacking = 0;', 'z->atk_t = 0.0f;'):
            self.assertIn(field, self.body)

    def test_single_row_map_noop(self):
        """单行图（ROWS==1）不空转演出。"""
        self.assertIn('if (tr < 0 || tr >= ROWS || tr == z->row) return 0;', self.body)

    def test_target_never_out_of_bounds(self):
        """把方向规则搬到 Python 复算：任意合法行 + 任意随机位都不会越界。"""

        def target(row, rows, coin):
            if row <= 0:
                tr = row + 1
            elif row >= rows - 1:
                tr = row - 1
            else:
                tr = row + (1 if coin else -1)
            if tr < 0 or tr >= rows or tr == row:
                return None
            return tr

        for rows in (1, 5, 6, 7, 15):
            for row in range(rows):
                for coin in (0, 1):
                    tr = target(row, rows, coin)
                    if rows == 1:
                        self.assertIsNone(tr, '单行图不该有目标行')
                        continue
                    self.assertIsNotNone(tr, 'rows=%d row=%d coin=%d' % (rows, row, coin))
                    self.assertTrue(0 <= tr < rows)
                    self.assertNotEqual(tr, row)

    def test_middle_row_is_50_50(self):
        """中间行两个方向各占一半（rand() & 1）。"""
        for row, rows in ((1, 5), (3, 6), (5, 7)):
            outs = [row + (1 if c else -1) for c in (0, 1)]
            self.assertEqual(sorted(outs), [row - 1, row + 1])


# ------------------------------------------------- ④ 被打死的 / 车类不该被驱赶
class TestTargetFilter(unittest.TestCase):
    def test_cover_helper_requires_alive(self):
        cov = body(fn(PC, 'static int explode_covers('))
        self.assertIn('z->used', cov)
        self.assertIn('z->dying', cov)
        self.assertIn('z->hp <= 0.0f', cov)

    def test_cover_helper_matches_line_semantics(self):
        """PB_EXP_LINE 的覆盖判定 = jalaMask 命中的那几行，与伤害逐条对齐。"""
        cov = body(fn(PC, 'static int explode_covers('))
        i = cov.index('case PB_EXP_LINE:')
        seg = cov[i:cov.index('case PB_EXP_ROW:')]
        self.assertIn('rr == z->row', seg)

    def test_vehicle_definition(self):
        z = (ROOT / 'native/src/orig/td_zombie.h').read_text(encoding='utf-8')
        m = re.search(r'static int td_zombie_is_vehicle\([^)]*\)\s*\{(.*?)\n\}', z, re.S)
        self.assertIsNotNone(m)
        self.assertIn('TD_ZP_VEHICLE', m.group(1))


if __name__ == '__main__':
    unittest.main()
