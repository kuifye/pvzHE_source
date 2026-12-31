"""v206 猫蒲（猫尾草）升级植物收口：只能种在莲叶 / 豌豆莲叶上，且种下替换掉。

维护者 2026-11-10 的规格：
  猫蒲（PlantCatTail，紫卡）只能种在莲叶（PlantLilyPad）或豌豆莲叶
  （PlantPeaLilyPad）上，且种下后**替换**掉那张莲叶 —— 不能直接落空地，
  只能种在特定类型的植物上，和原版紫卡（忧郁菇→大喷菇 / 机枪豌豆→双发 /
  吸金磁→磁力菇）同一套语义。

实现分两半：
  * 数据侧：猫蒲的 gridMask 从 0x0C 补成 0x6C（加 LILYPAD / POT 位），
    让 pb_can_place 在「莲叶格」上放行（它的变体传送/僵尸/魔法猫尾草本来
    就是 0x6C，只有本体漏了，导致本体反而种不进莲叶格）。
  * 逻辑侧：battle_actions_plant 里登记「升级植物 → 底座名单」，
    无对应底座直接拒绝（= 不能直接种），种下后把底座用 REPLACE 清掉。

这份测试只看源码契约（宿主没有交叉编译器，行为用例会 skip）：
  * 猫蒲 gridMask 必须是 0x6C（含 LILYPAD 位，能落莲叶格；含 WATER 位，
    被替换后仍能站在裸水面）；
  * 三个变体（TP/Z/Magic）保持 0x6C 不被改坏；
  * 升级表 s_upgrade_base[] 必须有 猫蒲 -> {莲叶, 豌豆莲叶} 这一行；
  * 两张底座植物都真实存在于数据表；
  * 种植动作里：先查底座（无则 return 0），种下后用 REPLACE 清底座。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / 'native' / 'src'
PLANT_H = SRC / 'orig' / 'td_plant.h'
BEHAVIOR_C = SRC / 'gameplay' / 'plant_behavior.c'
ACTIONS_C = SRC / 'battle' / 'battle_actions.c'


def read(p):
    return p.read_text(encoding='utf-8', errors='replace')


def body_of(text, signature):
    """取函数体：从 signature 起，按花括号配平截断。"""
    i = text.index(signature)
    j = text.index('{', i)
    depth = 0
    for k in range(j, len(text)):
        if text[k] == '{':
            depth += 1
        elif text[k] == '}':
            depth -= 1
            if depth == 0:
                return text[j:k + 1]
    raise AssertionError('unbalanced braces for ' + signature)


class CattailUpgradeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.plants = read(PLANT_H)
        cls.behavior = read(BEHAVIOR_C)
        cls.actions = read(ACTIONS_C)
        cls.plant_rows = cls.plants.splitlines()

    def _row(self, name):
        for line in self.plant_rows:
            if ('"%s"' % name) in line:
                return line
        self.fail('数据表缺植物 %s' % name)

    # ---- 数据侧：gridMask 必须含 LILYPAD / WATER ----
    def test_cattail_gridmask_is_6C(self):
        row = self._row('PlantCatTail')
        # gridMask 是该行第 20 个字段（见 TowerDefensePlantRow 定义），
        # 以前漏写成 0x0000000C（只有 GROUND|WATER），导致 pb_can_place 在
        # 莲叶格（cond=LILYPAD）上把它判掉。改成 0x6C = GROUND|WATER|LILYPAD|POT。
        self.assertIn('0x0000006C', row,
                      '猫蒲 gridMask 必须是 0x6C（含 LILYPAD 位才能落莲叶格）')
        self.assertNotIn('0x0000000C', row,
                         '猫蒲 gridMask 旧值 0x0C 没改干净')

    def test_cattail_variants_untouched(self):
        for v in ('PlantCatTailTP', 'PlantCatTailZ', 'PlantCattailMagic'):
            row = self._row(v)
            self.assertIn('0x0000006C', row,
                          '%s 的 gridMask 应保持 0x6C（与本体一致）' % v)

    # ---- 逻辑侧：升级表 ----
    def test_upgrade_table_has_cattail(self):
        self.assertIn('s_upgrade_base[]', self.behavior,
                      '升级植物 -> 底座 名单缺失')
        block = self.behavior[self.behavior.index('s_upgrade_base[]'):]
        block = block[:block.index('};') + 2]
        self.assertIn('"PlantCatTail"', block)
        self.assertIn('"PlantLilyPad"', block)
        self.assertIn('"PlantPeaLilyPad"', block)
        # 名单计数 = 2（一行内用整行正则，避免嵌套花括号干扰）
        line = next(l for l in block.splitlines() if 'PlantCatTail' in l)
        self.assertRegex(line,
                         r'\{\s*"PlantCatTail"\s*,\s*\{\s*"PlantLilyPad"\s*,\s*"PlantPeaLilyPad"\s*\}\s*,\s*2\s*\},',
                         '猫蒲底座应为 莲叶 + 豌豆莲叶 共 2 个')

    def test_bases_exist_in_data(self):
        for base in ('PlantLilyPad', 'PlantPeaLilyPad'):
            self._row(base)  # 不存在会 fail

    def test_api_exported(self):
        self.assertIn('const char *const *pb_upgrade_bases(int type, int *out_n)',
                      self.behavior)
        self.assertIn('int pb_is_upgrade_plant(int type)', self.behavior)

    # ---- 种植动作：查底座 + 替换 ----
    def test_actions_gate_and_replace(self):
        # 1) 进入种植流程后必须先查底座，没有对应底座直接拒绝
        self.assertIn('pb_upgrade_bases(sd->plant_type, &upg_n)', self.actions)
        self.assertIn('if (!has_base) return 0;', self.actions,
                      '升级植物没有对应底座时必须拒绝（= 不能直接种）')
        # 2) 种下后用 REPLACE 清掉底座（不跑亡语、不留残影）
        self.assertIn('plant_destroy(ctx->world, b, PLANT_DIE_REPLACE, NULL)',
                      self.actions)
        # 3) 清底座这整段必须被 if (upg_bases) 守卫，避免误删无关植物
        gate = self.actions[self.actions.index('/* v206：升级植物替换底座'):]
        gate = gate[:gate.index('plant_consume_card')]
        self.assertIn('if (upg_bases) {', gate,
                      '替换底座的循环必须被 if (upg_bases) 守卫')


if __name__ == '__main__':
    unittest.main()
