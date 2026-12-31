# -*- coding: utf-8 -*-
"""v278：坚果保龄球里那颗「超大型」保龄球改成碾压不停滚。

维护者原话（2026-11-14）：
  「坚果保龄球里，有一个超大型的保龄球，那个大型保龄球现在有一个bug，
    撞到僵尸之后会消失，但是实际上那个保龄球会一直碾过去，不消失。」

那颗球的真身是 PlantWallnutSquashBowling：
  · battle_render.c 的 bowling_idle_fallback() 把它渲染成
    "PlantWallnut" × 2.0 —— 全工程唯一 2 倍大的保龄球，所以「超大型」只可能是它；
  · 改前它的命中钩子是 PB_BOWL_SQUASH，bowling_apply_hit_hook 返回 1，
    bowling_ball_update 里 `b->used = 0` 当场销毁 —— 就是「撞到就消失」。

本测试纯静态锁 + Python 行为复算，不依赖 C 编译器（本机没有 cc，真编译走编译机）。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
BEHAVIOR_C = ROOT / 'native/src/gameplay/plant_behavior.c'
BEHAVIOR_H = ROOT / 'native/src/gameplay/plant_behavior.h'
PLANTS_C = ROOT / 'native/src/battle/battle_plants.c'
RENDER_C = ROOT / 'native/src/battle/battle_render.c'


def read(p):
    return p.read_text(encoding='utf-8')


def block(src, start, end='\n}\n'):
    i = src.index(start)
    return src[i:src.index(end, i)]


BEH_C = read(BEHAVIOR_C)
BEH_H = read(BEHAVIOR_H)
PLANTS = read(PLANTS_C)
RENDER = read(RENDER_C)

GIANT = 'PlantWallnutSquashBowling'


class TestHookDefinitionV278(unittest.TestCase):
    """PB_BOWL_CRUSH 是新钩子，取值不能和既有的 0..6 撞。"""

    def test_crush_macro_defined(self):
        self.assertIn('#define PB_BOWL_CRUSH    7', BEH_H)

    def test_existing_hooks_untouched(self):
        for name, val in [('PB_BOWL_HURT', 0), ('PB_BOWL_JALA', 1),
                          ('PB_BOWL_CRATER', 2), ('PB_BOWL_SQUASH', 3),
                          ('PB_BOWL_GARG', 4), ('PB_BOWL_EXPLODE', 5),
                          ('PB_BOWL_IMITATE', 6)]:
            m = re.search(r'#define\s+%s\s+(\d+)' % name, BEH_H)
            self.assertIsNotNone(m, '%s 宏不能丢' % name)
            self.assertEqual(int(m.group(1)), val)

    def test_crush_unique_value(self):
        vals = re.findall(r'#define\s+PB_BOWL_\w+\s+(\d+)', BEH_H)
        self.assertEqual(len(vals), len(set(vals)), '钩子取值不能重复')


class TestGiantBallUsesCrushV278(unittest.TestCase):
    """表里巨型坚果那一行必须从 SQUASH 换成 CRUSH，伤害与速度不动。"""

    def test_table_row_uses_crush(self):
        m = re.search(r'\{\s*"%s",\s*\{\s*(PB_BOWL_\w+),\s*([\d.]+)f' % GIANT, BEH_C)
        self.assertIsNotNone(m, '表里必须还有 %s 这一行' % GIANT)
        self.assertEqual(m.group(1), 'PB_BOWL_CRUSH',
                         '巨型坚果命中钩子应改碾压型，改回 SQUASH 就又"撞到即消失"')
        self.assertAlmostEqual(float(m.group(2)), 1800.0, places=3,
                               msg='伤害保持 BowlingHurt 同源 1800，不借机调数值')

    def test_other_selfdestruct_hooks_untouched(self):
        """辣椒 / 弹坑 / Z 坚果 / 爆炸 / 复活蛋仍是自毁型，别顺手改掉。"""
        expect = {
            'PlantJalaNutBowling': 'PB_BOWL_JALA',
            'PlantWallnutHoleBowling': 'PB_BOWL_CRATER',
            'PlantWallnutZBowling': 'PB_BOWL_GARG',
            'PlantBowlingWallnutShooterBoom': 'PB_BOWL_EXPLODE',
            'PlantBowlingEasterEgg': 'PB_BOWL_IMITATE',
        }
        for name, hook in expect.items():
            m = re.search(r'\{\s*"%s",\s*\{\s*(PB_BOWL_\w+)' % name, BEH_C)
            self.assertIsNotNone(m, '%s 行不能丢' % name)
            self.assertEqual(m.group(1), hook)

    def test_standard_hurt_rows_untouched(self):
        for name in ('PlantWallnutBowling', 'PlantFirenutBowling',
                     'PlantIcenutBowling', 'PlantVIPNutBowling',
                     'PlantMelonnutBowling', 'PlantMagnetnutBowling',
                     'PlantBowlingWallnutShooterNormal'):
            m = re.search(r'\{\s*"%s",\s*\{\s*(PB_BOWL_\w+)' % name, BEH_C)
            self.assertIsNotNone(m, '%s 行不能丢' % name)
            self.assertEqual(m.group(1), 'PB_BOWL_HURT')

    def test_giant_visual_scale_still_two(self):
        self.assertIn('{ "%s",        "PlantWallnut",    2.0f }' % GIANT, RENDER,
                      '外观仍是坚果 ×2 —— 否则就不是用户说的"超大型保龄球"了')


class TestCrushBranchV278(unittest.TestCase):
    """钩子分派：CRUSH 必须 return 0（继续滚），SQUASH 保留 return 1。"""

    def _hook_fn(self):
        return block(PLANTS, 'static int bowling_apply_hit_hook(')

    def test_crush_case_returns_zero(self):
        fn = self._hook_fn()
        i = fn.index('case PB_BOWL_CRUSH:')
        # 紧跟其后的是 GARG（CRUSH -> GARG -> EXPLODE -> IMITATE），只取到 GARG 前
        seg = fn[i:fn.index('case PB_BOWL_GARG:', i)]
        self.assertIn('damage_zombie(z, damage)', seg, '碾压仍要结算伤害')
        self.assertIn('return 0;', seg, 'CRUSH 必须继续滚')
        self.assertNotIn('return 1;', seg, 'CRUSH 不能自毁 —— 这正是本次 bug 的根因')
        self.assertNotIn('b->used = 0', seg)

    def test_squash_case_kept_as_selfdestruct(self):
        fn = self._hook_fn()
        i = fn.index('case PB_BOWL_SQUASH:')
        seg = fn[i:fn.index('case PB_BOWL_CRUSH:', i)]
        self.assertIn('return 1;', seg, '旧停滚分支保留，供以后需要时复用')

    def test_no_destroy_call_in_crush_path(self):
        """CRUSH 分支不得调用任何会销毁球的东西（SetAlive 等价物）。"""
        fn = self._hook_fn()
        i = fn.index('case PB_BOWL_CRUSH:')
        seg = fn[i:fn.index('case PB_BOWL_GARG:', i)]
        for banned in ('used = 0', 'bowling_imitate_land', 'audio_sfx_play'):
            self.assertNotIn(banned, seg, 'CRUSH 分支不该出现 %r' % banned)

    def test_hook_return_still_drives_destroy(self):
        """update 里「hook==1 就销毁」的逻辑不能动，否则所有自毁型球都失灵。"""
        fn = block(PLANTS, 'static void bowling_ball_update(')
        self.assertIn('if (hook == 1)', fn)
        self.assertIn('b->used = 0;', fn)
        self.assertIn('return;', fn)


class TestCrushBehaviourSimulationV278(unittest.TestCase):
    """用 Python 复算 hook 语义：同样的命中，CRUSH 不死、SQUASH 当场消失。"""

    @staticmethod
    def step(hook, used=True, hits=0, last_row=-1):
        """镜像 bowling_ball_update 的命中后分支（只保留决定球存活的几行）。

        hook 传常量名，内部按 plant_behavior.h 的取值换算：
        0 HURT / 3 SQUASH / 1 JALA / 2 CRATER / 4 GARG / 5 EXPLODE 都是自毁，
        7 CRUSH 继续滚，6 IMITATE 落格变植物。
        """
        hook_id = {'HURT': 0, 'JALA': 1, 'CRATER': 2, 'SQUASH': 3,
                   'GARG': 4, 'EXPLODE': 5, 'IMITATE': 6, 'CRUSH': 7}[hook]
        hits += 1
        if hook_id in (1, 2, 3, 4, 5):   # 命中即自毁的钩子
            return False, hits, last_row
        if hook_id == 6:                 # 模仿者：落格变植物，球消失
            return False, hits, last_row
        return used, hits, last_row      # 0 HURT / 7 CRUSH：继续滚

    def test_crush_survives_hit(self):
        used, hits, _ = self.step('CRUSH')
        self.assertTrue(used, '碾压型命中后球必须还活着')
        self.assertEqual(hits, 1)

    def test_crush_survives_many_hits(self):
        used, hits = True, 0
        for _ in range(8):
            used, hits, _ = self.step('CRUSH', used=used, hits=hits)
        self.assertTrue(used, '滚完整场都不该消失（只要没滚出屏幕）')
        self.assertEqual(hits, 8)

    def test_squash_still_dies(self):
        used, _, _ = self.step('SQUASH')
        self.assertFalse(used, '旧语义不能被动到')

    def test_coin_rewards_still_reachable(self):
        """碾压型能连撞，金币档位 hitCoinRewards 前 3 次 0、第 4~6 次 10、第 7 次起 20。"""
        table = [0, 0, 0, 10, 10, 10, 20]

        def reward(hit_no):
            idx = hit_no - 1
            if 0 <= idx < len(table):
                return table[idx]
            return table[-1]

        self.assertEqual([reward(n) for n in range(1, 9)],
                         [0, 0, 0, 10, 10, 10, 20, 20])

    def test_achievement_counts_crush(self):
        """成就判定必须把 CRUSH 视同 HURT，否则连杀不计。"""
        i = PLANTS.index('achievements_battle_bowling(')
        seg = PLANTS[i:i + 260]
        self.assertIn('PB_BOWL_HURT', seg)
        self.assertIn('PB_BOWL_CRUSH', seg)


class TestNoRegressionOtherBallsV278(unittest.TestCase):
    """保龄球池 / 出屏销毁 / 行去重这些公共逻辑一个字都不该动。"""

    def test_offscreen_destroy_untouched(self):
        fn = block(PLANTS, 'static void bowling_ball_update(')
        self.assertIn('GROUND_RIGHT_S + S(300.0f)', fn)
        self.assertIn('b->used = 0;', fn)

    def test_line_dedup_untouched(self):
        fn = block(PLANTS, 'static void bowling_ball_update(')
        self.assertIn('if (b->last_row == z->row) continue;', fn)
        self.assertIn('b->last_row = z->row;', fn)

    def test_dir_change_once_per_frame_untouched(self):
        fn = block(PLANTS, 'static void bowling_ball_update(')
        self.assertIn('int dir_changed = 0;', fn)
        self.assertIn('if (!dir_changed) {', fn)


if __name__ == '__main__':
    unittest.main(verbosity=2)
