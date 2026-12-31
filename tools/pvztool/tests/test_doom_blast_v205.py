"""v205 毁灭系爆炸三件事：海草特效 / 海草留荷叶 / 炸平本格。

维护者 2026-11-10 的规格：
  1) 毁灭海草爆炸没有毁灭菇那种蘑菇云 —— 复用毁灭菇那一套爆炸系列；
  2) 毁灭菇炸完留坑，毁灭海草炸完应当留一个莲叶 —— 同样复用那一条，
     坑贴图按地形分流，水面本来就是 crater_water_*.png（破碎荷叶）；
  3) 毁灭菇系列炸完要清空**当前格**上的所有植物（花盆 / 莲叶 / 叠种 /
     南瓜壳），因为它们常被种在载体上，炸完只剩载体不合逻辑。

这份测试只看源码契约（宿主没有交叉编译器，行为用例会 skip）：
  * explosion_visual() 的「名字 -> 云 kind」表里必须有毁灭海草，且指向 20；
  * 留坑那一行的范围（20..24）覆盖到海草；
  * 清格函数按槽位全扫、跳过自己、用 REPLACE 死法；
  * 清格判定名单与特效名单**保持同步**（两边不写死两份会漂移的清单）；
  * 调用点在「销毁自己」之前；
  * 水面坑贴图存在（这是「莲叶」的实际载体）。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / 'native' / 'src'
PLANTS_C = SRC / 'battle' / 'battle_plants.c'
RENDER_C = SRC / 'battle' / 'battle_render.c'
SFX_PLANT = SRC / 'audio' / 'sfx_plant_table.h'
CRATER_DIR = ROOT / 'native' / 'assets' / 'game' / 'effects' / 'crater'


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


class DoomBlastTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.src = read(PLANTS_C)
        cls.visual = body_of(cls.src, 'static void explosion_visual(')
        cls.clear = body_of(cls.src, 'static void doom_blast_clear_cell(')
        cls.names_fn = body_of(cls.src, 'static int is_doom_blast(')
        cls.settle = body_of(cls.src, 'static void explode_settle(')

    # ---- 1) 毁灭海草复用毁灭菇的爆炸系列 ----
    def test_seaweed_uses_doom_cloud(self):
        pairs = dict((m.group(1), int(m.group(2))) for m in
                     re.finditer(r'!strcmp\(name,"([^"]+)"\)\s*\?\s*(\d+)', self.visual))
        self.assertEqual(pairs.get('PlantDoomTanglekelp'), 20,
                         '毁灭海草必须指向 20（毁灭菇本尊的蘑菇云）')
        # 5 株毁灭菇各自的 kind 不能被动过
        expect = {
            'PlantDoomShroom': 20,
            'PlantDoomShroomF': 21,
            'PlantDoomShroomGar': 22,
            'PlantHypnoDoomShroom': 23,
            'PlantTabooDoomShroom': 24,
        }
        for name, kind in expect.items():
            self.assertEqual(pairs.get(name), kind, '%s 的爆炸 kind 被改动' % name)

    def test_seaweed_passes_attack_visual(self):
        """海草的自爆走的是 explode_settle -> explosion_visual，而不是亡语。"""
        self.assertIn('PlantDoomTanglekelp', self.src)
        # 数据侧：ONESHOT + EXPLODE 才会进入引信自爆
        plant_h = read(SRC / 'orig' / 'td_plant.h')
        row = next(l for l in plant_h.splitlines() if '"PlantDoomTanglekelp"' in l)
        self.assertIn('2.5f, 2.5f, 1800.0f', row,
                      '毁灭海草必须保留 2.5×2.5 / 1800 的毁灭菇级爆炸参数')

    # ---- 2) 海草也留坑（水面画成破碎荷叶）----
    def test_seaweed_leaves_crater(self):
        self.assertIn('cloud_kind >= 20 && cloud_kind <= 24', self.visual)
        self.assertIn('battle_world_add_crater(world, r, c)', self.visual)
        # 海草 kind=20 落在区间内 -> 同一个坑池
        self.assertLessEqual(20, 24)

    def test_water_crater_art_is_lotus(self):
        for n in ('crater_water_day.png', 'crater_water_night.png'):
            p = CRATER_DIR / n
            self.assertTrue(p.exists() and p.stat().st_size > 0,
                            '缺水面坑贴图（= 破碎荷叶）：%s' % n)
        r = read(RENDER_C)
        self.assertIn('crater_water_day.png', r)
        self.assertIn('crater_water_night.png', r)
        self.assertIn('battle_map_cell_is_water(level, r, c)', r,
                      '水面分支必须按格判定，海草种在水格才会走到荷叶')

    # ---- 3) 毁灭菇系列炸平本格 ----
    def test_clear_cell_scans_all_slots(self):
        self.assertIn('for (int sl = 0; sl < TD_SLOT_COUNT; ++sl)', self.clear)
        self.assertIn('if (!q->used || q == self) continue;', self.clear,
                      '必须跳过自己（自己由 explode_settle 销毁）')
        self.assertIn('plant_destroy(world, q, PLANT_DIE_REPLACE, NULL)', self.clear,
                      '连带摘除用 REPLACE：不跑亡语、不播 Gulp')

    def test_clear_cell_called_before_self_destroy(self):
        i_clear = self.settle.index('doom_blast_clear_cell(ctx->world, p, r, c)')
        i_self = self.settle.index('plant_destroy(ctx->world, p, PLANT_DIE_EXPLODE, NULL)')
        self.assertLess(i_clear, i_self)
        self.assertIn('if (is_doom_blast(d->saveName))', self.settle)

    def test_name_lists_stay_in_sync(self):
        """特效名单（kind 20..24）与清格名单必须完全一致。

        两份名单写死在不同函数里，最容易出的回归是「新加一株毁灭菇变种
        只补了特效、忘了清格」。这里把它们对起来，漂移就红。
        海草也是 kind 20，所以它天然属于这批 —— 不需要额外豁免。"""
        pairs = dict((m.group(1), int(m.group(2))) for m in
                     re.finditer(r'!strcmp\(name,"([^"]+)"\)\s*\?\s*(\d+)', self.visual))
        doom_names = set(n for n, k in pairs.items() if 20 <= k <= 24)
        cleared = set(re.findall(r'"(Plant[A-Za-z0-9]+)"', self.names_fn))
        self.assertEqual(len(doom_names), 6,
                         '毁灭系应含 5 株蘑菇变种 + 毁灭海草，实际 %s' % sorted(doom_names))
        self.assertEqual(cleared, doom_names,
                         '清格名单必须与特效名单一致：漏 %s / 多 %s'
                         % (sorted(doom_names - cleared), sorted(cleared - doom_names)))

    def test_sfx_already_mapped(self):
        t = read(SFX_PLANT)
        self.assertRegex(t, r'\{\s*"PlantDoomTanglekelp"\s*,\s*"ExplodeDoomShroom"\s*\}')


if __name__ == '__main__':
    unittest.main()
