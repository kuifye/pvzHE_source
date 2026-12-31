"""v90 原作（PvZ1）植物行为层补全 —— 静态契约回归。

对应交接文档 docs-开发日志/交接-原版植物补全-v89.md 的 §4.1 / §4.2 / §4.3。
这些检查刻意做成**纯文本静态解析**，因为 v89 的 59 株是数据层增量，
而 v90 补的是「覆盖表条目 + 解锁关卡 + 组件接线」三处契约，
全部可以在不编译 VitaSDK 的前提下核对；运行时表现仍需在真机验收。

不写死文件数/行数等统计量（那些由 status_snapshot 自动采集）；
这里只断言**结构契约**。
"""
import json
import re
import unittest
from pathlib import Path

from pvztool.paths import ROOT

PLANT_H = ROOT / 'native/src/orig/td_plant.h'
META_H = ROOT / 'native/src/orig/td_plant_meta.h'
LEVELS_H = ROOT / 'native/src/orig/td_levels_data.h'
UNLOCK_H = ROOT / 'native/src/orig/td_plant_unlocks.h'
OVERRIDES_H = ROOT / 'native/src/gameplay/plant_behavior_overrides.h'
PROJ_CHANGE_C = ROOT / 'native/src/battle/battle_projectile_change.c'
ACTIONS_C = ROOT / 'native/src/battle/battle_actions.c'
PLANTS_C = ROOT / 'native/src/battle/battle_plants.c'
GEN_PLANTS_PY = ROOT / 'tools/gen_original_plants.py'
HANDMADE_PY = ROOT / 'tools/pvztool/animation/zombie_handmade.py'


def original_names():
    return json.loads((ROOT / 'work/original_plants.json').read_text(encoding='utf-8'))


def main_table_names():
    body = PLANT_H.read_text(encoding='utf-8')
    m = re.search(r'TD_PLANTS\[\] = \{(.*?)\n\};', body, re.S)
    assert m, 'TD_PLANTS[] 未找到'
    return set(re.findall(r'\{\s*"(Plant\w+)"\s*,', m.group(1)))


def meta_names():
    body = META_H.read_text(encoding='utf-8')
    m = re.search(r'TD_PLANT_META\[\] = \{(.*?)\n\};', body, re.S)
    assert m, 'TD_PLANT_META[] 未找到'
    return set(re.findall(r'\{\s*"(Plant\w+)"\s*,', m.group(1)))


def unlock_rows():
    body = UNLOCK_H.read_text(encoding='utf-8')
    m = re.search(r'PLANT_UNLOCK_REWARDS\[\] = \{(.*?)\n\};', body, re.S)
    assert m, 'PLANT_UNLOCK_REWARDS[] 未找到'
    return re.findall(r'\{\s*"([^"]+)",\s*"(Plant\w+)"\s*\}', m.group(1))


def level_keys():
    return set(re.findall(r'"((?:Level|Challenge_Level)[0-9_]+)"',
                          LEVELS_H.read_text(encoding='utf-8')))


def override_entries():
    """解析覆盖表主数组 -> {name: (flags_expr, src)}。"""
    body = OVERRIDES_H.read_text(encoding='utf-8')
    m = re.search(r'TD_PLANT_BEHAVIOR\[\] = \{(.*?)\n\};', body, re.S)
    assert m, 'TD_PLANT_BEHAVIOR[] 未找到'
    out = {}
    # 条目可能跨行，先按 '{ ... },' 粗分再取名字与第 9 列（flags）
    for raw in re.findall(r'\{(.*?)\},', m.group(1), re.S):
        flat = ' '.join(raw.split())
        nm = re.match(r'"(Plant\w+)"\s*,', flat)
        if not nm:
            continue
        cols = [c.strip() for c in flat.split(',')]
        out[nm.group(1)] = (cols[8] if len(cols) > 8 else '', flat)
    return out


class TestOriginalPlantDataLayer(unittest.TestCase):
    """v89 数据层：59 株必须真的进了主表 / meta / 解锁表。"""

    def test_all_original_plants_in_main_table_and_meta(self):
        names = set(original_names())
        self.assertEqual(names - main_table_names(), set(),
                         '有原作植物没进 TD_PLANTS[]')
        self.assertEqual(names - meta_names(), set(),
                         '有原作植物缺 TD_PLANT_META 能力行')

    def test_every_original_plant_has_a_real_unlock_level(self):
        rows = unlock_rows()
        by_plant = {p: lv for lv, p in rows}
        names = set(original_names())
        self.assertEqual(names - set(by_plant), set(),
                         '有原作植物未进解锁表（选卡界面选不出来）')
        levels = level_keys()
        bad = {p: lv for p, lv in by_plant.items()
               if p in names and lv not in levels}
        self.assertEqual(bad, {}, '解锁关卡在 td_levels_data.h 里不存在')

    def test_no_duplicate_unlock_and_no_challenge_level(self):
        rows = unlock_rows()
        plants = [p for _, p in rows]
        self.assertEqual(len(plants), len(set(plants)), '解锁表有重复植物')
        self.assertNotIn('Challenge_Level2_3', [lv for lv, _ in rows],
                         'PlantGatlingPot 的无效关卡仍未修正')

    def test_generator_is_idempotent_source_of_unlock_policy(self):
        """21 株补挂策略与关卡修正必须写在生成脚本里，而非手改 .h。"""
        src = GEN_PLANTS_PY.read_text(encoding='utf-8')
        self.assertIn('FALLBACK_UNLOCKS', src)
        self.assertIn('INVALID_LEVEL_FIX', src)
        self.assertIn('PlantLmitater', src)
        self.assertIn('unlock_map.update(FALLBACK_UNLOCKS)', src)


class TestOriginalPlantBehaviorLayer(unittest.TestCase):
    """v90 行为层：组件型植物必须挂上会被 pb_is_* 消费的 PBOV 位。"""

    # 每株 -> 至少应出现的标志。判据来自 resources/pvz_src 反编译组件。
    EXPECTED = {
        'PlantChomper':        'PBOV_CHOMP',
        'PlantBlover':         'PBOV_BLOWER',
        'PlantGravebuster':    'PBOV_GRAVE',
        'PlantHypnoShroom':    'PBOV_HYPNO',
        'PlantIceShroom':      'PBOV_FREEZE',
        'PlantMagnetsShroom':  'PBOV_MAGNET',
        'PlantGoldMagnet':     'PBOV_MAGNET',
        'PlantGarlic':         'PBOV_GARLIC',
        'PlantCobCannon':      'PBOV_CANNON',
    }

    def test_component_plants_have_override_entries(self):
        ov = override_entries()
        main = main_table_names()
        for name, flag in self.EXPECTED.items():
            self.assertIn(name, ov, '%s 缺覆盖表条目' % name)
            self.assertIn(name, main, '%s 不在主表' % name)
            self.assertIn(flag, ov[name][0],
                          '%s 未挂 %s（当前 flags=%s）' % (name, flag, ov[name][0]))

    def test_no_duplicate_override_entries(self):
        body = OVERRIDES_H.read_text(encoding='utf-8')
        m = re.search(r'TD_PLANT_BEHAVIOR\[\] = \{(.*?)\n\};', body, re.S)
        names = re.findall(r'\{\s*"(Plant\w+)"\s*,', m.group(1))
        self.assertEqual(len(names), len(set(names)), '覆盖表有重复条目')

    def test_every_override_flag_has_a_runtime_consumer(self):
        """防止挂上「没有 pb_is_* 消费点」的假标志。"""
        body = ''
        for p in (ROOT / 'native/src/gameplay').glob('*.c'):
            body += p.read_text(encoding='utf-8')
        used = set(re.findall(r'PBOV_\w+', body))
        for flag in set(self.EXPECTED.values()):
            self.assertIn(flag, used, '%s 在引擎里没有消费点' % flag)

    def test_torchwood_registered_in_projectile_change(self):
        src = PROJ_CHANGE_C.read_text(encoding='utf-8')
        self.assertRegex(src, r'"PlantTorchwood"\s*,\s*"Fire"',
                         '火炬树桩未接入点燃表 PC_PLANTS[]')

    def test_gravestone_buster_can_actually_be_planted_and_clears_grave(self):
        actions = ACTIONS_C.read_text(encoding='utf-8')
        self.assertRegex(
            actions,
            r'battle_world_grave_at\([^)]*\)\s*&&\s*\n?\s*!pb_is_gravebuster',
            '墓碑格仍无条件拒绝种植，墓碑吞噬者种不下去')
        plants = PLANTS_C.read_text(encoding='utf-8')
        self.assertIn('battle_world_clear_grave(ctx->world, r, c)', plants,
                      'comp_grave_try 仍只是 5s 占位消失，没清墓碑')
        self.assertNotIn('本引擎还没有墓碑系统', plants)
        self.assertNotIn('本引擎还没有墓碑系统',
                         OVERRIDES_H.read_text(encoding='utf-8'))


class TestRenderingPipelineContract(unittest.TestCase):
    """渲染/资源管线：手工层迁移后 build.sh 前置校验不能断链。"""

    def test_handmade_layer_supports_both_locations(self):
        src = HANDMADE_PY.read_text(encoding='utf-8')
        self.assertIn("'handle_bake'", src, '手工层新位置未接入')
        self.assertIn("'assets-src'", src, '手工层旧位置回退未保留')
        self.assertIn('MANIFEST.json', src)

    def test_build_sh_still_runs_all_preflight_checks(self):
        src = (ROOT / 'native/build.sh').read_text(encoding='utf-8')
        self.assertIn('check_plants_anim.py', src)
        self.assertIn('zombie_handmade check', src)
        self.assertIn('package_data.py', src)


if __name__ == '__main__':
    unittest.main()
