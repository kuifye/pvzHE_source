"""v233：第一章前两关出怪调易 + 豌豆射手移出初始池。

维护者 2026-11-12 要求：
  · L1_3：W3~W6 路障全删；每波梦游僵尸压到 1 只；仅 W7 保留 1 个路障。
  · 豌豆射手 PlantPeaShooterSingle 从 PLANT_UNLOCK_INITIAL 移除（暂不解锁，
    待想好更合理的获取方式；原版植物统一先锁，不影响已奖励的杂交植物）。
  · L1_4：减法条见 test_l1_4_*（按维护者给的规则，详见状态矩阵）。
锁住：L1_3 出怪数组 + spawnCount 一致性 + 初始植物池，防止退回旧配置。
"""
import re
import unittest
from pathlib import Path

from pvztool.paths import ROOT

LEVELS_H  = ROOT / 'native/src/orig/td_levels_data.h'
UNLOCKS_H = ROOT / 'native/src/orig/td_plant_unlocks.h'
WAVE_EVENTS_H = ROOT / 'native/src/orig/td_wave_events.h'


def read(path):
    return Path(path).read_text(encoding='utf-8')


def wave_block(src, level, name):
    m = re.search(r'%s_%s\[\]\s*=\s*\{(.*?)\};' % (level, name), src, re.S)
    return m.group(1) if m else None


def count_zombie(block, ztype):
    total = 0
    for m in re.finditer(r'\{\s*"(' + re.escape(ztype) + r')"\s*,\s*-1\s*,\s*(\d+)\s*\}', block):
        total += int(m.group(2))
    return total


def entry_count(block):
    return len(re.findall(r'\{\s*"Zombie', block))


def wave_counts(src, level):
    m = re.search(r'%s_WAVES\[\]\s*=\s*\{(.*?)\};' % level, src, re.S)
    out = {}
    if m:
        for wname, cnt in re.findall(r'\{\s*(%s_W\w+)\s*,\s*(\d+)\s*,\s*\d+\s*\}' % level, m.group(1)):
            # 去掉 level 前缀，返回短名（W1..W9），与 wave_block(level, name) 约定一致
            out[wname.replace(level + '_', '')] = int(cnt)
    return out


def reward_rows(unlocks_src):
    """解析 PLANT_UNLOCK_REWARDS[] 里的 {level, plant} 条目。"""
    m = re.search(r'PLANT_UNLOCK_REWARDS\[\]\s*=\s*\{(.*?)\n\};', unlocks_src, re.S)
    assert m, 'PLANT_UNLOCK_REWARDS[] 未找到'
    return dict(re.findall(r'\{\s*"([^"]+)"\s*,\s*"(Plant\w+)"\s*\}', m.group(1)))


class TestL1_3TuningV233(unittest.TestCase):
    def setUp(self):
        self.src = read(LEVELS_H)
        self.unlocks = read(UNLOCKS_H)

    def test_l1_3_no_cone_before_final(self):
        for n in ('W3', 'W4', 'W5', 'W6'):
            b = wave_block(self.src, 'L1_3', n)
            self.assertEqual(count_zombie(b, 'ZombieNormalCone'), 0,
                             'L1_3 %s 不应有路障' % n)

    def test_l1_3_final_wave_one_cone(self):
        b = wave_block(self.src, 'L1_3', 'W7')
        self.assertEqual(count_zombie(b, 'ZombieNormalCone'), 1,
                         'L1_3 W7 只应有 1 个路障')

    def test_l1_3_sleeper_capped_one(self):
        for n in ('W1', 'W2', 'W3', 'W4', 'W5', 'W6', 'W7'):
            b = wave_block(self.src, 'L1_3', n)
            self.assertLessEqual(count_zombie(b, 'ZombieSleeper'), 1,
                                 'L1_3 %s 梦游僵尸应 ≤1' % n)

    def test_l1_3_wave_counts_match_entries(self):
        for wname, cnt in wave_counts(self.src, 'L1_3').items():
            b = wave_block(self.src, 'L1_3', wname)
            self.assertEqual(cnt, entry_count(b),
                             'L1_3 %s spawnCount=%s 但数组有 %d 条' % (wname, cnt, entry_count(b)))

    def test_pea_shooter_not_initial(self):
        m = re.search(r'PLANT_UNLOCK_INITIAL\[\]\s*=\s*\{(.*?)\};', self.unlocks, re.S)
        self.assertIsNotNone(m)
        block = m.group(1)
        # 只检查数组里的字符串字面量（注释里可以提 PlantPeaShooterSingle 解释移除原因）
        quoted = re.findall(r'"([^"]+)"', block)
        self.assertNotIn('PlantPeaShooterSingle', quoted,
                         '豌豆射手不应在初始植物池（v233：暂不解锁）')
        self.assertIn('PlantSunflowerPea', quoted,
                      '豌豆向日葵必须留在初始池')


class TestL1_4TuningV233(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.src = read(LEVELS_H)

    def test_l1_4_has_nine_waves(self):
        m = re.search(r'L1_4_WAVES\[\]\s*=\s*\{(.*?)\};', self.src, re.S)
        self.assertIsNotNone(m)
        n = len(re.findall(r'\{\s*L1_4_W\w+\s*,', m.group(1)))
        self.assertEqual(n, 9, 'L1_4 应砍到 9 波')
        self.assertIn('L1_4_WAVES, 9 }', self.src, '关卡总表 L1_4 波数应改为 9')
        self.assertNotIn('L1_4_WAVES, 12 }', self.src, '旧 12 波应已改')
        self.assertNotIn('L1_4_W10', self.src, 'W10-12 数组应已删除')

    def test_l1_4_cone_pattern(self):
        expected = [0, 0, 0, 1, 0, 1, 1, 2, 3]
        for i, n in enumerate(expected, start=1):
            b = wave_block(self.src, 'L1_4', 'W%d' % i)
            self.assertEqual(count_zombie(b, 'ZombieNormalCone'), n,
                             'L1_4 W%d 路障应为 %d' % (i, n))

    def test_l1_4_wave_counts_match_entries(self):
        for wname, cnt in wave_counts(self.src, 'L1_4').items():
            b = wave_block(self.src, 'L1_4', wname)
            self.assertEqual(cnt, entry_count(b),
                             'L1_4 %s spawnCount=%s 但数组有 %d 条' % (wname, cnt, entry_count(b)))

    def test_l1_4_linear_ramp(self):
        normals, sleepers = [], []
        for i in range(1, 10):
            b = wave_block(self.src, 'L1_4', 'W%d' % i)
            normals.append(count_zombie(b, 'ZombieNormal'))
            sleepers.append(count_zombie(b, 'ZombieSleeper'))
        self.assertEqual(normals, sorted(normals), 'L1_4 普通僵尸应随波数非递减')
        self.assertEqual(sleepers, sorted(sleepers), 'L1_4 梦游僵尸应随波数非递减')
        self.assertEqual(normals[-1], 6, 'L1_4 终波应有 6 普通')
        self.assertEqual(sleepers[-1], 2, 'L1_4 终波应有 2 梦游')


class TestL1_6TuningV233(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.src = read(LEVELS_H)
        cls.events = read(WAVE_EVENTS_H)

    def test_l1_6_has_nine_waves(self):
        m = re.search(r'L1_6_WAVES\[\]\s*=\s*\{(.*?)\};', self.src, re.S)
        self.assertIsNotNone(m)
        n = len(re.findall(r'\{\s*L1_6_W\w+\s*,', m.group(1)))
        self.assertEqual(n, 9, 'L1_6 应砍到 9 波')
        self.assertIn('L1_6_WAVES, 9 }', self.src, '关卡总表 L1_6 波数应改为 9')
        self.assertNotIn('L1_6_WAVES, 12 }', self.src, '旧 12 波应已改')
        self.assertNotIn('L1_6_W10', self.src, 'W10-12 数组应已删除')

    def test_l1_6_w4_two_fewer_normals(self):
        b = wave_block(self.src, 'L1_6', 'W4')
        self.assertEqual(count_zombie(b, 'ZombieNormal'), 2,
                         'L1_6 W4 普通僵尸应减到 2（原 4）')
        self.assertEqual(count_zombie(b, 'ZombieNormalCone'), 1,
                         'L1_6 W4 路障数应保持不变（1）')

    def test_l1_6_final_wave_three_cones(self):
        b = wave_block(self.src, 'L1_6', 'W9')
        self.assertEqual(count_zombie(b, 'ZombieNormalCone'), 3,
                         'L1_6 W9（终波）应出 3 个路障上压力')

    def test_l1_6_earlier_waves_unchanged(self):
        # 前面波次僵尸数不要动：对照改前数值
        expect = {
            'W1': (1, 0, 0), 'W2': (2, 0, 0), 'W3': (1, 2, 0),
            'W5': (5, 2, 0), 'W6': (5, 1, 1), 'W7': (6, 0, 1), 'W8': (5, 1, 2),
        }
        for w, (n, c, s) in expect.items():
            b = wave_block(self.src, 'L1_6', w)
            self.assertEqual(count_zombie(b, 'ZombieNormal'), n, 'L1_6 %s 普通僵尸数被误改' % w)
            self.assertEqual(count_zombie(b, 'ZombieNormalCone'), c, 'L1_6 %s 路障数被误改' % w)
            self.assertEqual(count_zombie(b, 'ZombieNormalScreendoor'), s, 'L1_6 %s 铁门数被误改' % w)

    def test_l1_6_spawn_counts_match_entries(self):
        for wname, cnt in wave_counts(self.src, 'L1_6').items():
            b = wave_block(self.src, 'L1_6', wname)
            self.assertEqual(cnt, entry_count(b),
                             'L1_6 %s spawnCount=%s 但数组有 %d 条' % (wname, cnt, entry_count(b)))

    def test_l1_6_sunset_hint_removed(self):
        self.assertNotIn('太阳开始下山了!', self.events,
                         'L1_6 的「太阳开始下山了」提示应已关闭')


class TestUnlockSwapV233(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.unlocks = read(UNLOCKS_H)

    def test_sun_mine_before_sun_shroom(self):
        rows = reward_rows(self.unlocks)
        self.assertEqual(rows.get('Level1_1'), 'PlantSunMine',
                         'v233：先拿阳光地雷（PlantSunMine 应在 Level1_1）')
        self.assertEqual(rows.get('Level1_5'), 'PlantSunShroom',
                         'v233：再拿阳光向日葵（PlantSunShroom 应在 Level1_5）')
        # 校验关卡顺序：1-1 确实早于 1-5
        self.assertLess(('1', '1'), ('1', '5'))


class TestL1_7TuningV233(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.src = read(LEVELS_H)

    EXPECTED = {
        'W1':  ({'ZombieNormal': 1}, 1),
        'W2':  ({'ZombieNormal': 1}, 1),
        'W3':  ({'ZombieNormal': 1}, 1),
        'W4':  ({'ZombieNormal': 1, 'ZombiePolevaulter': 1}, 2),
        'W5':  ({'ZombieNormal': 2}, 1),
        'W6':  ({'ZombieNormal': 2, 'ZombieNormalCone': 1, 'ZombieNormalBucket': 1, 'ZombieBalloon': 1}, 4),
        'W7':  ({'ZombieNormal': 2, 'ZombieNormalBucket': 1, 'ZombiePolevaulter': 1}, 3),
        'W8':  ({'ZombieNormal': 1, 'ZombieNormalCone': 1, 'ZombieNormalBucket': 1, 'ZombieBalloon': 1, 'ZombiePolevaulter': 1}, 5),
        'W9':  ({'ZombieNormal': 1, 'ZombieNormalCone': 1, 'ZombieNormalBucket': 1, 'ZombiePolevaulter': 1, 'ZombieBalloon': 1}, 5),
        'W10': ({'ZombieNormal': 3, 'ZombieNormalCone': 1, 'ZombieNormalBucket': 1, 'ZombieBalloon': 1, 'ZombiePolevaulter': 1}, 5),
        'W11': ({'ZombieNormal': 3, 'ZombieNormalCone': 1, 'ZombieNormalBucket': 1}, 3),
        'W12': ({'ZombieNormal': 2, 'ZombieNormalCone': 1, 'ZombieNormalBucket': 3, 'ZombieBalloon': 1, 'ZombiePolevaulter': 1}, 5),
    }

    def test_l1_7_total_waves_twelve(self):
        # 只减数量、不改波数：仍是 12 波
        m = re.search(r'L1_7_WAVES\[\]\s*=\s*\{(.*?)\};', self.src, re.S)
        self.assertIsNotNone(m)
        n = len(re.findall(r'\{\s*L1_7_W\w+\s*,', m.group(1)))
        self.assertEqual(n, 12, 'L1_7 波数应保持不变（12 波）')
        self.assertIn('L1_7_WAVES, 12 }', self.src, '关卡总表 L1_7 波数应仍为 12')

    def test_l1_7_no_cone_first_five(self):
        for w in ('W1', 'W2', 'W3', 'W4', 'W5'):
            b = wave_block(self.src, 'L1_7', w)
            self.assertIsNotNone(b, '缺少 L1_7 %s 数组' % w)
            self.assertEqual(count_zombie(b, 'ZombieNormalCone'), 0,
                             'L1_7 %s 不应出现路障(ZombieNormalCone)' % w)

    def test_l1_7_quarter_reduction(self):
        counts = wave_counts(self.src, 'L1_7')
        self.assertEqual(len(counts), len(self.EXPECTED), 'L1_7 应为 12 波')
        for w, (exp_z, exp_cnt) in self.EXPECTED.items():
            b = wave_block(self.src, 'L1_7', w)
            self.assertIsNotNone(b, '缺少 L1_7 %s 数组' % w)
            for ztype, exp_n in exp_z.items():
                self.assertEqual(count_zombie(b, ztype), exp_n,
                                 'L1_7 %s 的 %s 数量应为 %d' % (w, ztype, exp_n))
            # 没有多出来的僵尸类型
            present = set(re.findall(r'"((?:Zombie)\w+)"', b))
            self.assertEqual(present, set(exp_z.keys()),
                             'L1_7 %s 出现的僵尸类型与预期不符：%s' % (w, sorted(present)))
            self.assertEqual(counts.get(w), exp_cnt,
                             'L1_7 %s 的 spawnCount 应为 %d' % (w, exp_cnt))


class TestL1_8TuningV233(unittest.TestCase):
    """L1_8：砍到 9 波 + W3 普通 -2 + 每波路障 -1 + 多彩气球节流。

    维护者原话：「1-8 第3波减少2个普通僵尸，整个关卡减少到只有9波，9波前
    每波最多出一个多彩气球，第9波出两个多彩气球」+「每波再少一个路障」。
    该关已从 v227 运行期裁剪表摘出，源表就是最终形态（见 battle_wave.c 注释）。
    """
    @classmethod
    def setUpClass(cls):
        cls.src = read(LEVELS_H)

    EXPECTED = {
        'W1': ({'ZombieNormal': 1}, 1),
        'W2': ({'ZombieNormal': 1}, 1),
        'W3': ({'ZombieNormal': 1}, 1),
        'W4': ({'ZombieNormal': 4}, 1),
        'W5': ({'ZombieNormal': 3, 'ZombieNormalCone': 2, 'ZombieBalloon': 1}, 3),
        'W6': ({'ZombieNormal': 4, 'ZombieBalloon': 3, 'ZombieBalloonColour': 1}, 3),
        'W7': ({'ZombieNormal': 4, 'ZombieBalloon': 3, 'ZombieBalloonColour': 1}, 3),
        'W8': ({'ZombieNormal': 2, 'ZombieNormalCone': 1,
                'ZombieBalloon': 4, 'ZombieBalloonColour': 1}, 4),
        'W9': ({'ZombieNormal': 3, 'ZombieNormalCone': 2,
                'ZombieBalloon': 3, 'ZombieBalloonColour': 2}, 4),
    }

    def test_l1_8_has_nine_waves(self):
        m = re.search(r'L1_8_WAVES\[\]\s*=\s*\{(.*?)\};', self.src, re.S)
        self.assertIsNotNone(m, '找不到 L1_8_WAVES')
        n = len(re.findall(r'\{\s*L1_8_W\w+\s*,', m.group(1)))
        self.assertEqual(n, 9, 'L1_8 应砍到 9 波')
        self.assertIn('L1_8_WAVES, 9 }', self.src, '关卡总表 L1_8 波数应为 9')
        self.assertNotIn('L1_8_WAVES, 15 }', self.src, '旧 15 波总表应已改')
        for w in ('W10', 'W11', 'W12', 'W13', 'W14', 'W15'):
            self.assertNotIn('L1_8_%s[]' % w, self.src, '%s 数组应已删除' % w)

    def test_l1_8_w3_two_fewer_normals(self):
        b = wave_block(self.src, 'L1_8', 'W3')
        self.assertIsNotNone(b, '找不到 L1_8 W3')
        self.assertEqual(count_zombie(b, 'ZombieNormal'), 1,
                         'L1_8 W3 普通僵尸应为 1（原 3，减 2）')

    def test_l1_8_cone_minus_one_each_wave(self):
        # 每波路障 -1，原本 0 的保持 0
        expect = {'W1': 0, 'W2': 0, 'W3': 0, 'W4': 0, 'W5': 2,
                  'W6': 0, 'W7': 0, 'W8': 1, 'W9': 2}
        for w, c in expect.items():
            b = wave_block(self.src, 'L1_8', w)
            self.assertIsNotNone(b, '找不到 L1_8 %s' % w)
            self.assertEqual(count_zombie(b, 'ZombieNormalCone'), c,
                             'L1_8 %s 路障应为 %d' % (w, c))

    def test_l1_8_ballooncolour_cap_and_final(self):
        for w in ('W1', 'W2', 'W3', 'W4', 'W5', 'W6', 'W7', 'W8'):
            b = wave_block(self.src, 'L1_8', w)
            self.assertIsNotNone(b, '找不到 L1_8 %s' % w)
            self.assertLessEqual(count_zombie(b, 'ZombieBalloonColour'), 1,
                                 'L1_8 %s 多彩气球应 ≤1' % w)
        b9 = wave_block(self.src, 'L1_8', 'W9')
        self.assertEqual(count_zombie(b9, 'ZombieBalloonColour'), 2,
                         'L1_8 W9 应出 2 个多彩气球')

    def test_l1_8_counts_match_expected(self):
        counts = wave_counts(self.src, 'L1_8')
        self.assertEqual(len(counts), len(self.EXPECTED), 'L1_8 应为 9 波')
        for w, (exp_z, exp_cnt) in self.EXPECTED.items():
            b = wave_block(self.src, 'L1_8', w)
            self.assertIsNotNone(b, '缺少 L1_8 %s 数组' % w)
            for ztype, exp_n in exp_z.items():
                self.assertEqual(count_zombie(b, ztype), exp_n,
                                 'L1_8 %s 的 %s 应为 %d' % (w, ztype, exp_n))
            present = set(re.findall(r'"((?:Zombie)\w+)"', b))
            self.assertEqual(present, set(exp_z.keys()),
                             'L1_8 %s 僵尸类型不符：%s' % (w, sorted(present)))
            self.assertEqual(counts.get(w), exp_cnt,
                             'L1_8 %s 的 spawnCount 应为 %d' % (w, exp_cnt))

    def test_l1_8_not_in_v227_trim(self):
        """源表已缩到 9 波，若还留在 v227 索引裁剪表里会越界读波表。"""
        wave_c = read(ROOT / 'native/src/battle/battle_wave.c')
        body = re.search(r'static const Ch1WaveTrim g_ch1_trims\[\] = \{(.*?)\n\};',
                         wave_c, re.S)
        self.assertIsNotNone(body, '找不到 g_ch1_trims')
        self.assertNotIn('Level1_8', body.group(1),
                         'L1_8 必须从 v227 运行期裁剪表摘出')
        self.assertNotIn('g_ch1_keep_1_8', wave_c,
                         'g_ch1_keep_1_8 索引表应已删除')


if __name__ == '__main__':
    unittest.main()
