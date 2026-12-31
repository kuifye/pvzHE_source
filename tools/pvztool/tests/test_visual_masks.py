import unittest
from pvztool.animation.anime_extract import visual_default_hidden_layers, visual_default_hidden_media, layer_masks


class VisualMasks(unittest.TestCase):
    def test_mustache_is_selected_by_name_not_layer_number(self):
        props = {'layerDictionary': {'Zombie_mustache': 7, 'Zombie_body': 23}}
        self.assertEqual(visual_default_hidden_layers(props, 'ZombieOther'), {7})

    def test_mustache_media_on_generic_layer_is_hidden(self):
        props = {'mediaDictionary': {'__dict__': {'"Zombie_hypnotist_mustache.png"': 20,
                                                  '"Zombie_hypnotist_face.png"': 21}}}
        self.assertEqual(visual_default_hidden_media(props), {20})

    def test_normal_variant_hand_masks(self):
        names = ['anim_innerarm3', 'anim_innerarm2', 'anim_innerarm1',
                 'Zombie_flaghand', 'Zombie_innerarm_screendoor', 'Zombie_mustache',
                 'Zombie_innerarm_screendoor_hand', 'Zombie_outerarm_screendoor',
                 'Zombie_outerarm_hand', 'Zombie_outerarm_upper', 'Zombie_outerarm_lower']
        props = {'layerDictionary': dict(zip(names, range(len(names))))}
        # v138：摇旗僵尸的左手必须是「举起来握旗杆」，不能是垂下来的。
        # 依据 TowerDefenseZombieDivineMage.cs 的 RaisedArms / LoweredArms，
        # 以及 TowerDefenseZombieFlag.cs 的 SetFliters 状态机。
        # 编号：0/1/2=anim_innerarm3/2/1, 3=Zombie_flaghand,
        # 4=Zombie_innerarm_screendoor, 5=Zombie_mustache,
        # 6=Zombie_innerarm_screendoor_hand, 7=Zombie_outerarm_screendoor,
        # 8/9/10=Zombie_outerarm_hand/upper/lower
        normal = visual_default_hidden_layers(props, 'ZombieNormal')
        flag = visual_default_hidden_layers(props, 'ZombieFlag')
        door = visual_default_hidden_layers(props, 'ZombieNormalScreendoor')
        # 普通：只留垂手组，关掉举旗手与举臂组
        self.assertEqual(normal, {3, 4, 5, 6, 7})
        # 摇旗：握旗手(3)/袖子(4)，另一侧保留普通垂手(8/9/10)，隐藏铁门手(6/7)
        self.assertEqual(flag, {0, 1, 2, 5, 6, 7})
        self.assertTrue({3, 4, 8, 9, 10}.isdisjoint(flag))
        # 铁门：关掉垂手组 + 举旗手 + 胡子；保留 RaisedArms 作前景手
        self.assertEqual(door, {0, 1, 2, 3, 5, 8, 9, 10})
        self.assertTrue({4, 6, 7}.isdisjoint(door))

    def test_flag_screendoor_composite_hides_whole_left_arm(self):
        # v140 预留组合：摇旗的左手在握旗杆(3)，拿门的左臂 4/6 与右手 7
        # 都不该出现在 body 里；7 由 __shield_front 在门后单独补画。
        # 只关手(6) 会残留袖子(4)，所以必须整组关。
        names = ['anim_innerarm3', 'anim_innerarm2', 'anim_innerarm1',
                 'Zombie_flaghand', 'Zombie_innerarm_screendoor', 'Zombie_mustache',
                 'Zombie_innerarm_screendoor_hand', 'Zombie_outerarm_screendoor',
                 'Zombie_outerarm_hand', 'Zombie_outerarm_upper', 'Zombie_outerarm_lower']
        props = {'layerDictionary': dict(zip(names, range(len(names))))}
        composite = visual_default_hidden_layers(props, 'ZombieFlagScreendoor')
        flag = visual_default_hidden_layers(props, 'ZombieFlag')
        self.assertEqual(composite, flag | {4, 6, 7, 8, 9, 10})
        self.assertTrue({3}.isdisjoint(composite))   # 握旗杆的手保留
        self.assertIn(4, composite)                  # 棕色袖子也必须关
        self.assertIn(6, composite)                  # 小绿手
        self.assertIn(7, composite)                  # body 里不画右手

    def test_missing_expected_layers_fail_closed(self):
        with self.assertRaises(ValueError):
            visual_default_hidden_layers({'layerDictionary': {}}, 'ZombieNormal')

    def test_reported_gargantuars_keep_head_layer(self):
        props = {'layerDictionary': {'Zombie_gargantua_body1': 1, 'anim_head1': 31}}
        for name in ('ZombieBackupGargantuar', 'ZombieDiscoGargantuar',
                     'ZombieGargantuarDiamond', 'ZombieGargantuarDigger',
                     'ZombieGargantuarGD', 'ZombieGargantuarPaper', 'ZombieGargantuarZamboni'):
            with self.subTest(character=name):
                self.assertNotIn(31, layer_masks(props, name)[0])
        self.assertIn(31, layer_masks(props, 'ZombieGargantuar')[0])


if __name__ == '__main__':
    unittest.main()
