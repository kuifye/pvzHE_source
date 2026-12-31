"""v250：向日葵女王 挑战2 改成固定卡组（含冰菇窝瓜 + 禁忌毁灭菇）。

维护者 2026-11-13 原话：「把向日葵女王挑战2，里面的寒光菇换成冰倭瓜，
再给卡加一个禁忌毁灭菇」。

事实核对（写在这里免得后人再被绕进去）：
  · 挑战页第 2 格 = `Challenge_Level1_2`（`CHALLENGE_LABELS[1]` = 向日葵女王 挑战 2）。
  · 这关原本是 **Choose（自选卡）**，卡组里只锁「必选卡」，v246 时是
    女王 + 普通向日葵两张；**从来没有寒光菇** —— 寒光菇只是可选池
    （`GeneralPlant` 分类）里的一张，玩家自己选进去才会出现在卡槽。
  · 所以本次不是「替换」而是改成固定卡组；维护者随后直接定死 5 张：
    向日葵 `PlantSunFlower` / 豌豆向日葵 `PlantSunflowerPea` /
    向日葵女王 `PlantQueenSunFlower` / 冰倭瓜 `PlantIceSquash`（冰菇窝瓜）/
    禁忌毁灭菇 `PlantTabooDoomShroom`。
  · 挑战3（`Challenge_Level1_3`）仍是自选卡，必须用**独立**数组
    （`CH_L002_CARDS`），否则改挑战2 会连带改掉挑战3 的必选卡。

本测试锁：关卡映射 / 模式 / 张数 / 卡面内容 / 每张卡都真在可种植表里
（少一张 `setup_preset()` 就会把整关判成 unsupported_preset、玩家进不去）。
"""
import re
import unittest
from pathlib import Path

from pvztool.paths import ROOT

CH_H = ROOT / 'native/src/orig/td_challenge_levels.h'
PLANT_H = ROOT / 'native/src/orig/td_plant.h'

CHALLENGE_2 = 'Challenge_Level1_2'
CHALLENGE_3 = 'Challenge_Level1_3'


def read(p):
    return Path(p).read_text(encoding='utf-8')


def card_array(src, name):
    m = re.search(r'static const char \*const %s\[\]\s*=\s*\{(.*?)\};' % name, src, re.S)
    assert m, '找不到卡组数组 ' + name
    return re.findall(r'"([^"]+)"', m.group(1))


def deck_row(src, level):
    m = re.search(r'\{\s*"%s"\s*,\s*"(\w+)"\s*,\s*(\w+)\s*,\s*(\d+)\s*\}' % level, src)
    assert m, '找不到关卡卡组行 ' + level
    return m.group(1), m.group(2), int(m.group(3))


def plant_names(src):
    return set(re.findall(r'^\s*\{\s*"(Plant\w+)"', src, re.M))


class ChallengeDeckV250(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        cls.src = read(CH_H)
        cls.plants = plant_names(read(PLANT_H))

    def test_label_index_matches_level(self):
        """挑战页第 2 格确实是「向日葵女王 挑战 2」，别改错关。"""
        m = re.search(r'CHALLENGE_LABELS\[\]\s*=\s*\{(.*?)\};', self.src, re.S)
        self.assertIsNotNone(m, '找不到 CHALLENGE_LABELS')
        labels = re.findall(r'"([^"]+)"', m.group(1))
        self.assertEqual(labels[1], '向日葵女王 挑战 2')
        self.assertEqual(labels[2], '向日葵女王 挑战 3')
        # 关卡表里 [1] 就是 Challenge_Level1_2
        self.assertIn('/* [1] 向日葵女王 挑战 2 */', self.src)
        self.assertIn('"Challenge_Level1_2"', self.src)

    def test_challenge2_is_preset_with_five_cards(self):
        method, arr, count = deck_row(self.src, CHALLENGE_2)
        self.assertEqual(method, 'Preset', '挑战2 应改成固定卡组')
        self.assertEqual(arr, 'CH_L001_CARDS')
        cards = card_array(self.src, 'CH_L001_CARDS')
        # v296：白天挑战关的固定卡组补 PlantCoffeebean，5 -> 6 张
        self.assertEqual(count, 6, '固定卡组应为 6 张（v250 五张 + v296 咖啡豆）')
        self.assertEqual(len(cards), count, '数组长度与声明的张数必须一致')
        self.assertEqual(len(set(cards)), len(cards), '固定卡组不应有重复卡')

    def test_challenge2_cards_content(self):
        """维护者 2026-11-13 定死的卡池：
        向日葵 / 豌豆向日葵 / 向日葵女王 / 冰倭瓜 / 禁忌毁灭菇。"""
        cards = card_array(self.src, 'CH_L001_CARDS')
        self.assertEqual(cards, [
            'PlantSunFlower',          # 向日葵
            'PlantSunflowerPea',       # 豌豆向日葵
            'PlantQueenSunFlower',     # 向日葵女王
            'PlantIceSquash',          # 冰倭瓜（冰菇窝瓜）
            'PlantTabooDoomShroom',    # 禁忌毁灭菇
            'PlantCoffeebean',         # 咖啡豆（v296 白天卡组补睡眠解）
        ], '卡组顺序与内容都要跟维护者给的一致（v296 追加咖啡豆）')
        # 寒光菇不该出现在卡组里
        self.assertNotIn('PlantIceSunShroom', cards, '寒光菇不应在固定卡组里')

    def test_every_card_is_plantable(self):
        """少一张卡的 saveName 对不上，setup_preset() 就整关判 unsupported。"""
        cards = card_array(self.src, 'CH_L001_CARDS')
        missing = [c for c in cards if c not in self.plants]
        self.assertEqual(missing, [], '这些卡不在 TD_PLANTS 里，整关会进不去：%s' % missing)

    def test_challenge3_keeps_choose_and_own_array(self):
        method, arr, count = deck_row(self.src, CHALLENGE_3)
        self.assertEqual(method, 'Choose', '挑战3 应仍是自选卡')
        self.assertEqual(arr, 'CH_L002_CARDS', '挑战3 必须用独立数组，别和挑战2 共用')
        cards = card_array(self.src, 'CH_L002_CARDS')
        self.assertEqual(count, 2)
        self.assertEqual(len(cards), 2)
        self.assertEqual(sorted(cards), ['PlantQueenSunFlower', 'PlantSunFlower'])
        self.assertNotIn('PlantIceSunShroom', cards)


if __name__ == '__main__':
    unittest.main()
