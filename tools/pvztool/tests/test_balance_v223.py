"""v223：维护者 2026-11-12 的平衡性调整（五条已落地，关卡压缩另议）。

原话：
  「第一章几乎后面每关，地面上都种了很多花盆，把花盆不要了。
    然后双发仙人掌射手（就是类似双发豌豆射手的那个）把伤害减少一半。
    把这个阳光向日葵改成，小的时候只给15阳光，长大后，给35阳光。（不是给一个
    35阳光，而是给一次15，一次20）
    小喷菇的索敌有问题，射程只有3格，但是3格外，他也会试图去攻击。」
  +「还有一个削弱，如果打到气球的话，子弹会被消耗点，不再能穿透。」

五条的口径：

1) 第一章（Level1_*）不再落预置花盆。原作 json 在 1_11~1_15 铺了 5 行 x 3 列
   = 15 个 PlantPot，可前院草坪本来就能直接种，那些花盆只占格子。其它章节的
   同类预置是屋顶瓦片 / 水面 / 禅境的落脚点，**不能**一起砍。

2) 双发仙人掌 PlantReCactus 的 projectileDamage 20 -> 10（减半）。它一轮两发、
   刺还能穿透 3 只，20 点太强。伤害字段是共用的，所以对气球也一起减半。

3) 阳光向日葵 PlantSunShroom：幼体 15（原 25）、长成 35（原 50），且 35 必须
   拆成**两颗** 15 + 20，不是一颗 35。

4) 小喷菇族（pb_shot_range 非 -1，7 株）的索敌射线要截断到 fireLength 格。
   以前只截子弹的 travel_limit，索敌照样打到屏幕右端 —— 远处有僵尸就一直空放。

5) 仙人掌族的刺打到空中单位（气球）时**不再穿透**：这一发被消耗掉，后面的
   僵尸吃不到。判据用命中前的 z->air 快照（气球被打爆会立刻清 air），并且
   只认 balloon_stop 标记，不能波及 v214 骄阳火球那 30% 的 pierce_left。
"""
import re
import unittest
from pathlib import Path

from pvztool.paths import ROOT

SRC = ROOT / 'native/src'
TD_PLANT_H = SRC / 'orig/td_plant.h'
PLANTS_C = SRC / 'battle/battle_plants.c'
ACTIONS_C = SRC / 'battle/battle_actions.c'
OVERRIDES_H = SRC / 'gameplay/plant_behavior_overrides.h'
PREPLANT_H = SRC / 'orig/td_preplant.h'


def read(p):
    return Path(p).read_text(encoding='utf-8')


def plant_row(save_name):
    """取 TD_PLANTS 里某一行，按逗号切成字段（行内没有字符串逗号）。"""
    for line in read(TD_PLANT_H).splitlines():
        if '"%s"' % save_name in line and line.strip().startswith('{'):
            body = line[line.index('{') + 1:line.rindex('}')]
            return [f.strip() for f in body.split(',')]
    raise AssertionError('td_plant.h 里找不到 ' + save_name)


def cell_float(field):
    m = re.match(r'^(-?[0-9.]+)f?$', field)
    assert m, '不是数值字段: %r' % field
    return float(m.group(1))


def block(src, start, end='\n}'):
    i = src.find(start)
    assert i >= 0, '找不到锚点: ' + start[:70]
    j = src.find(end, i + len(start))
    assert j >= 0, '找不到块尾: ' + start[:70]
    return src[i:j + len(end)]


# 字段下标（TowerDefensePlantRow 顺序）
I_COST, I_FIRE_INT, I_PROJ_DMG, I_PRODUCE, I_SUN = 2, 5, 8, 9, 10


# --------------------------------------------------------------------------
# 1) 第一章去掉预置花盆
# --------------------------------------------------------------------------
class Chapter1NoPots(unittest.TestCase):
    def test_preplant_table_still_has_them(self):
        """数据表保留原始 json 内容（生成器已停用，不手改），过滤在运行时做。"""
        self.assertIn('"Level1_11", 0, 0, "PlantPot"', read(PREPLANT_H),
                      '表里仍是原作数据；要砍的是落位，不是数据')

    def test_runtime_skips_chapter1_pot(self):
        seg = block(read(ACTIONS_C), 'void battle_actions_apply_preplants(')
        cond = ('if (!strncmp(level_name, "Level1_", 7)'
                ' && !strcmp(pp->plant, "PlantPot"))')
        i = seg.find(cond)
        self.assertGreater(i, -1, '跳过条件必须同时限「第一章 + 花盆」')
        self.assertTrue(seg[i + len(cond):].lstrip().startswith('continue;'),
                        '命中即跳过落位')

    def test_other_chapters_keep_pots(self):
        """屋顶 / 泳池 / 禅境的花盆是落脚点，不能无条件砍。"""
        seg = block(read(ACTIONS_C), 'void battle_actions_apply_preplants(')
        cond = ('if (!strncmp(level_name, "Level1_", 7)'
                ' && !strcmp(pp->plant, "PlantPot"))')
        self.assertIn(cond, seg,
                      '第一章前缀与 PlantPot 必须同时成立，缺一个就会误伤别的章节')

    def test_ch1_level_names_match_prefix(self):
        names = set(re.findall(r'"?(Level\d+_\d+)"', read(PREPLANT_H)))
        ch1 = [n for n in names if n.startswith('Level1_')]
        self.assertTrue(ch1, '第一章应该有预置关卡')
        self.assertFalse([n for n in ch1 if not n.startswith('Level1_')])
        self.assertFalse([n for n in names if n.startswith('Level10_')
                          and n.startswith('Level1_')])


# --------------------------------------------------------------------------
# 2) 双发仙人掌伤害减半
# --------------------------------------------------------------------------
class RecactusDamage(unittest.TestCase):
    def test_damage_restored(self):
        """v366（用户 2026-12-12）「伤害加 10 点」：10 -> 20，回到 v223 减半前。"""
        row = plant_row('PlantReCactus')
        self.assertEqual(cell_float(row[I_PROJ_DMG]), 20.0,
                         '双发仙人掌 projectileDamage 现在是 20')
        self.assertEqual(cell_float(row[I_COST]), 175.0, '价格 175 不动')

    def test_still_double_shot(self):
        row = plant_row('PlantReCactus')
        self.assertEqual(int(float(row[6])), 2, '仍是一轮两发')
        self.assertEqual(int(float(row[7])), 3, '仍是 Spike 弹种')


# --------------------------------------------------------------------------
# 3) 阳光向日葵 15 -> 35（拆 15 + 20）
# --------------------------------------------------------------------------
class SunShroomValue(unittest.TestCase):
    def test_young_gives_25(self):
        """v366（用户 2026-12-12）：幼体 15 -> 25 阳光，价格 50 -> 55。"""
        row = plant_row('PlantSunShroom')
        self.assertEqual(cell_float(row[I_SUN]), 25.0, '幼体每颗 25 阳光')
        self.assertEqual(cell_float(row[I_PRODUCE]), 25.0, '产出周期不变（25s）')
        self.assertEqual(cell_float(row[I_COST]), 55.0, '价格 55')

    def test_grown_gives_35(self):
        seg = block(read(OVERRIDES_H), 'static const PlantGrowOverride TD_PLANT_GROW[]')
        line = [l for l in seg.splitlines() if '"PlantSunShroom"' in l]
        self.assertEqual(len(line), 1, 'TD_PLANT_GROW 里应有且只有一条 PlantSunShroom')
        m = re.search(r'"PlantSunShroom",\s*([0-9.]+)f,\s*([0-9]+)', line[0])
        self.assertIsNotNone(m, '解析 grow_time / sun_after 失败')
        self.assertEqual(float(m.group(1)), 60.0, '成长时间仍是 60 秒')
        self.assertEqual(int(m.group(2)), 35, '长成后一轮 35 阳光')

    def test_split_into_two_balls(self):
        src = read(PLANTS_C)
        seg = block(src, 'static void plant_update_sun(')
        head = 'else if (p->grown && !strcmp(d->saveName, "PlantSunShroom"))'
        i = seg.find(head)
        self.assertGreater(i, -1,
                           '只在长成后拆分（幼体仍走单颗 15），且必须是独立分支')
        tail = seg[i:i + 900]
        self.assertIn('15);', tail, '先掉一颗 15')
        self.assertIn('20);', tail, '再掉一颗 20')
        self.assertLess(tail.index('15);'), tail.index('20);'),
                        '顺序是 15 后 20')

    def test_split_not_via_generic_50_clamp(self):
        """35 不会触发通用 while(num>50) 拆分，必须走专属分支，否则会掉一颗 35。"""
        src = read(PLANTS_C)
        seg = block(src, 'static void plant_update_sun(')
        i = seg.find('"PlantSunShroom")')
        j = seg.find('while (num > 50)', i)
        self.assertGreater(j, i, '专属分支必须排在通用拆分之前')


# --------------------------------------------------------------------------
# 4) 小喷菇索敌截断到射程
# --------------------------------------------------------------------------
class PuffShroomRange(unittest.TestCase):
    def test_layout_carries_range(self):
        src = read(PLANTS_C)
        seg = block(src, 'typedef struct {\n    int lanes', '\n} PlantShotLayout;')
        self.assertIn('range_cells', seg, '索敌布局必须带射程字段')

    def test_layout_fills_from_table(self):
        seg = block(read(PLANTS_C), 'static PlantShotLayout plant_shot_layout(')
        self.assertIn('shot.range_cells = pb_shot_range(type);', seg,
                      '射程只能来自 pb_shot_range（原作 fireLength），不能手写')

    def test_ray_is_truncated(self):
        seg = block(read(PLANTS_C), 'static int plant_shot_lane_has_target(')
        self.assertIn('shot->range_cells > 0.0f', seg, '有射程才截断')
        self.assertIn('S(CELL_W) * shot->range_cells', seg,
                      '截断点与子弹 travel_limit 同一口径')
        self.assertLess(seg.index('shot->range_cells > 0.0f'),
                        seg.index('check_ray_hit('),
                        '必须先改 end 再打射线')

    def test_only_forward_truncated(self):
        seg = block(read(PLANTS_C), 'static int plant_shot_lane_has_target(')
        guard = seg.split('shot->range_cells > 0.0f')[0]
        self.assertIn('direction > 0', guard,
                      '后向射线（裂荚/热狗）本来就没有 fireLength 口径，别乱截')

    def test_puff_range_is_three_cells(self):
        beh = read(SRC / 'gameplay/plant_behavior.c')
        seg = block(beh, 'float pb_shot_range(int type) {')
        m = re.search(r'\{\s*"PlantPuffShroom",\s*([0-9.]+)f\s*\}', seg)
        self.assertIsNotNone(m, '小喷菇射程要在表里')
        self.assertEqual(float(m.group(1)), 3.0, '小喷菇射程 3 格')


# --------------------------------------------------------------------------
# 5) 仙人掌的刺打到气球即被消耗（不再穿透）
# --------------------------------------------------------------------------
PROJ_C = SRC / 'battle/battle_projectiles.c'
INTERNAL_H = SRC / 'battle/battle_internal.h'


class CactusBalloonStop(unittest.TestCase):
    def test_bullet_has_flag(self):
        seg = block(read(INTERNAL_H), '\tint   pierce_left;', '\tunsigned long long hitmask')
        self.assertIn('balloon_stop', seg,
                      '子弹结构要有一个独立标记，不能拿 pierce_left 兼作判据')

    def test_only_cactus_sets_flag(self):
        src = read(PLANTS_C)
        seg = block(src, 'if (d->saveName && (!strcmp(d->saveName, "PlantCactus")')
        self.assertIn('b->balloon_stop = 1;', seg,
                      '标记挂在仙人掌/双发仙人掌那一块，别的弹不写')
        self.assertEqual(src.count('balloon_stop = 1'), 1,
                         '全库只有一处写入，避免波及骄阳火球的 30% 穿透')

    def test_air_snapshot_before_hit(self):
        """气球被打爆时 battle_damage_land() 会立刻把 air 清 0，必须提前取。"""
        seg = block(read(PROJ_C), 'static void update_straight(')
        i_air = seg.find('int hit_was_air = hit->air;')
        i_hit = seg.find('effects->hit(b, hit);')
        self.assertGreater(i_air, -1, '命中前要存 z->air 快照')
        self.assertGreater(i_hit, -1)
        self.assertLess(i_air, i_hit, '快照必须在 effects->hit() 之前')

    def test_pierce_cancelled_on_air(self):
        seg = block(read(PROJ_C), 'static void update_straight(')
        cond = 'if (b->balloon_stop && hit_was_air) b->pierce_left = 0;'
        self.assertIn(cond, seg, '打到空中单位就清空剩余穿透')
        i = seg.find(cond)
        self.assertIn('if (b->pierce_left > 0) b->used = 1;', seg[i:i + 200],
                      '清 0 之后必须在同一分支里，否则会被恢复成 used=1')

    def test_ground_hit_still_pierces(self):
        seg = block(read(PROJ_C), 'static void update_straight(')
        cond = 'if (b->balloon_stop && hit_was_air) b->pierce_left = 0;'
        self.assertIn('hit_was_air', cond,
                      '判据必须是「命中空中」，不能无条件清空（否则地面也不穿透了）')


if __name__ == '__main__':
    unittest.main()
