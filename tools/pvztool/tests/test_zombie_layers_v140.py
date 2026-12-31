# -*- coding: utf-8 -*-
"""v140：预留「摇旗 + 铁门」组合变体 + 护甲破损全阶段的契约回归。

两条用户反馈：
  - 「破损也分好几个阶段的」：完整 / stage0 / stage1 / stage2 都要出图并永久化；
  - 「原作里没有归没有，渲染还是不要出问题，也许之后我会想加上呢」：
    不能用「干脆不画手」逃避组合渲染，必须给出可随时接入的完整规则。

权威层次见 docs/僵尸组件渲染层次.md（由 export_zombie_layer_order.py 生成）。
"""
import json
import os
import sys
import unittest

from PIL import Image, ImageChops

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
ZOMBIES = os.path.join(ROOT, 'native', 'assets', 'game', 'zombies')
FW = 140
FRAME = 2
STAGE_CLIPS = ('Walk1', 'Walk2', 'Eat')


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8') as f:
        return f.read()


def cell(path):
    im = Image.open(path).convert('RGBA')
    return im.crop((FRAME * FW, 0, (FRAME + 1) * FW, 125))


class TestCompositeVariantContract(unittest.TestCase):
    def test_hidden_mask_is_registered(self):
        sys.path.insert(0, os.path.join(ROOT, 'tools'))
        from pvztool.animation.anime_extract import visual_default_hidden_layers
        names = ['anim_innerarm3', 'anim_innerarm2', 'anim_innerarm1',
                 'Zombie_flaghand', 'Zombie_innerarm_screendoor',
                 'Zombie_mustache', 'Zombie_innerarm_screendoor_hand',
                 'Zombie_outerarm_screendoor', 'Zombie_outerarm_hand',
                 'Zombie_outerarm_upper', 'Zombie_outerarm_lower']
        props = {'layerDictionary': dict(zip(names, range(len(names))))}
        flag = visual_default_hidden_layers(props, 'ZombieFlag')
        composite = visual_default_hidden_layers(props, 'ZombieFlagScreendoor')
        self.assertEqual(composite, flag | {4, 6, 7})
        self.assertTrue({3}.isdisjoint(composite))  # 层 4 编号 3：握旗杆的手

    def test_front_layer_rules(self):
        ae = read('tools/pvztool/animation/anime_extract.py')
        self.assertIn('FRONT_LAYER_RULES', ae)
        self.assertIn("'ZombieFlagScreendoor': ('Zombie_outerarm_screendoor',)", ae)
        self.assertIn("'ZombieNormalScreendoor': ('Zombie_innerarm_screendoor_hand',", ae)
        self.assertIn('drop.update(front_layers)', ae)

    def test_flag_branches_cover_composite(self):
        ae = read('tools/pvztool/animation/anime_extract.py')
        self.assertIn("is_flag_variant = variant in ('ZombieFlag', 'ZombieFlagScreendoor')", ae)
        self.assertNotIn("name == 'ZombieFlag'", ae)
        self.assertIn("'ZombieFlagScreendoor') else name", ae)  # damage_name

    def test_overlay_recipe_registered(self):
        p = read('tools/extract_overlay_variants.py')
        self.assertIn("'ZombieFlagScreendoor': ('ZombieNormal', [('ZombieFlagpole', 'Idle')])", p)

    def test_rebake_uses_normal_body_as_geometry_reference(self):
        p = read('tools/pvztool/animation/rebake_normal_variants.py')
        self.assertIn("'ZombieFlagScreendoor'", p)
        self.assertIn("if not manifest_path.is_file():", p)
        self.assertIn("ref = 'ZombieNormal' if variant == 'ZombieFlagScreendoor' else folder", p)

    def test_runtime_composite_contract(self):
        c = read('native/src/animation/zombie_sprite.c')
        self.assertIn('flag_door_composite', c)
        self.assertIn('"ZombieFlagScreendoor"', c)
        self.assertIn('!flag_door_composite', c)
        self.assertIn('strcmp(TD_ZOMBIE_DEFS[type].name, "ZombieFlagScreendoor")', c)
        # 门后的通用前景手绘制分支不能被去掉
        self.assertIn('zs_suffix_path(c->file, "shield_front"', c)

    def test_preview_composite_body_and_right_hand(self):
        p = read('tools/preview_zombie_layers.py')
        self.assertIn("LEFT_DOOR_ARM = r.ids('Zombie_innerarm_screendoor',", p)
        self.assertIn('flag_door_drop = flag_drop | LEFT_DOOR_ARM', p)
        self.assertIn("'front_right': r.ids('Zombie_outerarm_screendoor')", p)
        self.assertIn("layer['front_right'] if flag else layer['front']", p)
        self.assertIn('make(body_flag_door, door=True, flag=True', p)
        self.assertIn('pvz_composite_compare.png', p)
        self.assertNotIn('if not flag:', p)


class TestArmorStageContract(unittest.TestCase):
    def test_all_stage_strips_exist(self):
        for folder in ('ZombieNormal', 'ZombieFlag'):
            for kind in ('cone', 'bucket'):
                for clip in STAGE_CLIPS:
                    for stage in range(3):
                        p = os.path.join(
                            ZOMBIES, folder,
                            '%s_%s__armor_%s_stage%d.png'
                            % (folder, clip, kind, stage))
                        self.assertTrue(os.path.isfile(p), p)

    def test_stage_strips_differ_from_intact(self):
        for folder in ('ZombieNormal', 'ZombieFlag'):
            for kind in ('cone', 'bucket'):
                intact = cell(os.path.join(
                    ZOMBIES, folder, '%s_Walk1__armor_%s.png' % (folder, kind)))
                for stage in range(3):
                    p = os.path.join(
                        ZOMBIES, folder,
                        '%s_Walk1__armor_%s_stage%d.png'
                        % (folder, kind, stage))
                    d = ImageChops.difference(intact, cell(p)).convert('RGB')
                    self.assertIsNotNone(d.getbbox(), p)

    def test_runtime_thresholds_and_path_pattern(self):
        h = read('native/src/animation/zombie_armor_visual.h')
        self.assertIn('0.333f', h)
        self.assertIn('0.666f', h)
        c = read('native/src/animation/zombie_sprite.c')
        self.assertIn('__armor_%s_stage%d', c)
        self.assertIn('zombie_armor_visual_stage(armor_ratio)', c)

    def test_preview_has_four_state_sheet(self):
        p = read('tools/preview_zombie_layers.py')
        self.assertIn('def build_stage_sheets(', p)
        self.assertIn('def stage_cell(', p)
        self.assertIn('pvz_armor_stages.png', p)
        self.assertIn('pvz_armor_stage_detail.png', p)
        for s in ("'完整(无后缀·回退)'", "'stage0  HP>2/3'", "'stage1  1/3~2/3'",
                  "'stage2  HP<=1/3'"):
            self.assertIn(s, p)
        self.assertIn('build_stage_sheets(a, body_normal, body_flag, make)', p)


class TestAuthoritativeTableV140(unittest.TestCase):
    def test_json_composite_and_stage_sections(self):
        with open(os.path.join(ROOT, 'docs/僵尸组件渲染层次.json'),
                  encoding='utf-8') as f:
            d = json.load(f)
        self.assertIn('ZombieFlagScreendoor', d['variants'])
        c = d['composite_variants']['ZombieFlagScreendoor']
        self.assertFalse(c['exists_in_game'])
        self.assertEqual(c['front_layers'], [26])
        self.assertEqual(c['front_strip'], '__shield_front')
        self.assertIn(5, c['hidden_layers'])
        self.assertIn(25, c['hidden_layers'])
        self.assertIn(26, c['hidden_layers'])
        self.assertNotIn(4, c['hidden_layers'])       # 握旗杆的手保留
        self.assertGreater(len(c['activation_checklist']), 3)
        a = d['armor_stages']
        self.assertEqual(a['clips_with_stages'], ['Eat', 'Walk1', 'Walk2'])
        self.assertEqual(len(a['thresholds']), 3)
        for folder in ('ZombieNormal', 'ZombieFlag'):
            for kind in ('cone', 'bucket'):
                states = a['folders'][folder][kind]
                self.assertEqual(len(states), 3)
                for s in states:
                    self.assertTrue(s['exists'])
                    self.assertGreater(s['diff_px_vs_intact'], 100)
        self.assertIn('hand_left_door', d['component_groups'])
        self.assertIn('hand_right_door', d['component_groups'])

    def test_authoritative_docs_are_not_gitignored(self):
        # /docs/* 默认忽略所有新文件，必须显式放开，否则「永久化」只是本地文件。
        gi = read('.gitignore')
        self.assertIn('!/docs/僵尸组件渲染层次.md', gi)
        self.assertIn('!/docs/僵尸组件渲染层次.json', gi)

    def test_md_records_v140_sections(self):
        md = read('docs/僵尸组件渲染层次.md')
        for key in ('## 7. v140：摇旗 + 铁门组合的完整渲染规则',
                    '## 8. 护甲破损阶段表',
                    '### 7.1 两只手的身份',
                    '### 7.2 三代方案',
                    '### 7.3 预留变体契约',
                    '无后缀的「完整」条带是回退图',
                    '## 9. 代表帧绘制序列',
                    '## 10. 数据来源'):
            self.assertIn(key, md, key)


if __name__ == '__main__':
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    unittest.main(verbosity=2)
