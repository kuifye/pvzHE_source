# -*- coding: utf-8 -*-
"""v288 / v313 / v314 / v400：挑战关隐藏与奖励前置（维护者 2026-11-14~15、2026-12-31）。

口径：关卡数据表 `orig/td_challenge_levels.h` 是生成物（重跑
`tools/gen_challenge_level.py` 会整表重建），所以隐藏规则写在 `app.c`，
按**关卡名**（稳定 ID）匹配，不按下标。

隐藏名单：
  · 精确名单 `HIDDEN[]`：
      HybridPark_Level1_1（[144] 魅惑花盆）—— v288
      HybridPark_Level1_2（[145] 海叶伞）—— v313
      HybridPark_Level1_3（[146] 大蒜火炬树桩）—— v313
      Challenge_Level_Diamond8_1（[102] 生命重塑者 挑战 1）—— v378
  · 系列前缀 `HIDDEN_PREFIX[]`（v314，10 个整系列 51 关）：
      Challenge_Level12_ / 13_ / 17_ / _Diamond4_ / _Diamond5_ / _Diamond6_ /
      _Diamond10_ / _Diamond11_ / _Diamond13_ / _Diamond14_
  · v400 系列奖励前置 VISIBLE_SERIES（17 条系列只保留指定关可见）：
      高冰果 3_1/3_2（两关）；汉堡射手 4_1/4_2/4_3（三关）；
      热狗 5_1；毁灭加农炮 6_1；冰瓜香蒲 8_1；黄油忧郁菇 10_2（原 1 隐藏）；
      雷果子 11_1；黄金西瓜 14_1；大王钢齿花 15_1；寒冰加农炮 16_1；
      僵尸加农炮 18_1；Diamond1/2/3/9/12 各保 _1；Diamond8 保 _2（生命重塑者）。
合计 109 关隐藏，挑战页可见槽位 147 -> 38。

一处判定、多处生效：
  · `challenge_level_hidden()`    名单判定（static，按 name 比对）
  · `app_mode_level_available()`  tab3 = !challenge_level_hidden && 卡组可玩
                                  （各入口统一经它收敛）
  · `mode_level_locked()`         tab==3 且隐藏 -> 恒 1，**在 cheat 之前**
  · `challenge_unlocked()`        不可见前置关不算门槛（经 availability）
  · `app_mode_level_key()`        不可见 -> NULL -> 金向日葵/奖杯分母跳过

v400 奖励前置：`CHALLENGE_REWARD_ALIAS[]` 把 16 条系列的 Packet 发卡关
挪到前段（发放 app_level_reward_plants 与解锁 app_plant_unlocked /
app_plant_obtainable 统一走 app_challenge_reward_grant_level() /
app_challenge_reward_done()）。13 张无其他来源的卡（v288 副作用）不受影响。

本测试纯静态锁 + Python 复算，不依赖 C 编译器（真编译走编译机）。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
APP_C = ROOT / 'native/src/app.c'
SCENE_MODES = ROOT / 'native/src/scenes/scene_modes.c'
CH_LEVELS = ROOT / 'native/src/orig/td_challenge_levels.h'

A = APP_C.read_text(encoding='utf-8')
S = SCENE_MODES.read_text(encoding='utf-8')
L = CH_LEVELS.read_text(encoding='utf-8')

TARGET = 'HybridPark_Level1_1'          # v288 首个被隐藏的（保留给兼容断言）
HIDDEN_NAMES = (
    'HybridPark_Level1_1',   # [144] 魅惑花盆   v288
    'HybridPark_Level1_2',   # [145] 海叶伞     v313
    'HybridPark_Level1_3',   # [146] 大蒜火炬树桩 v313
    'Challenge_Level_Diamond8_1',  # [102] 生命重塑者 挑战 1  v378
)
SERIES = HIDDEN_NAMES[:3]   # HybridPark 三关（系列连续性测试用）

HIDDEN_PREFIXES = (
    'Challenge_Level12_',           #  39- 41 浴火三线射手
    'Challenge_Level13_',           #  42- 44 猫猫星机枪
    'Challenge_Level17_',           #  54- 56 骄阳仙人掌
    'Challenge_Level_Diamond4_',    #  78- 83 太阳神咖啡豆
    'Challenge_Level_Diamond5_',    #  84- 89 宝藏吞噬者
    'Challenge_Level_Diamond6_',    #  90- 95 消消乐糖果
    'Challenge_Level_Diamond10_',   # 114-119 护盾咖啡豆
    'Challenge_Level_Diamond11_',   # 120-125 月神咖啡豆
    'Challenge_Level_Diamond13_',   # 132-137 基因寒冰菇
    'Challenge_Level_Diamond14_',   # 138-143 魔方盒子
)

# v400：系列奖励前置 —— 前缀 -> 保留可见的关（其余全隐藏）
VISIBLE_SERIES_MODEL = {
    'Challenge_Level3_':          ('Challenge_Level3_1', 'Challenge_Level3_2'),
    'Challenge_Level4_':          ('Challenge_Level4_1', 'Challenge_Level4_2', 'Challenge_Level4_3'),
    'Challenge_Level5_':          ('Challenge_Level5_1',),
    'Challenge_Level6_':          ('Challenge_Level6_1',),
    'Challenge_Level8_':          ('Challenge_Level8_1',),
    'Challenge_Level10_':         ('Challenge_Level10_2',),
    'Challenge_Level11_':         ('Challenge_Level11_1',),
    'Challenge_Level14_':         ('Challenge_Level14_1',),
    'Challenge_Level15_':         ('Challenge_Level15_1',),
    'Challenge_Level16_':         ('Challenge_Level16_1',),
    'Challenge_Level18_':         ('Challenge_Level18_1',),
    'Challenge_Level_Diamond1_':  ('Challenge_Level_Diamond1_1',),
    'Challenge_Level_Diamond2_':  ('Challenge_Level_Diamond2_1',),
    'Challenge_Level_Diamond3_':  ('Challenge_Level_Diamond3_1',),
    'Challenge_Level_Diamond8_':  ('Challenge_Level_Diamond8_2',),
    'Challenge_Level_Diamond9_':  ('Challenge_Level_Diamond9_1',),
    'Challenge_Level_Diamond12_': ('Challenge_Level_Diamond12_1',),
}

# v400 发卡别名（reward 关 -> done 关）
V400_ALIAS = (
    ('Challenge_Level3_1',          'Challenge_Level3_2'),          # 高冰果：两关后发卡
    ('Challenge_Level5_3',          'Challenge_Level5_1'),          # 热狗射手
    ('Challenge_Level6_3',          'Challenge_Level6_1'),          # 毁灭加农炮
    ('Challenge_Level8_3',          'Challenge_Level8_1'),          # 冰瓜香蒲
    ('Challenge_Level10_3',         'Challenge_Level10_2'),         # 黄油忧郁菇
    ('Challenge_Level11_3',         'Challenge_Level11_1'),         # 雷果子
    ('Challenge_Level14_3',         'Challenge_Level14_1'),         # 黄金西瓜投手
    ('Challenge_Level15_3',         'Challenge_Level15_1'),         # 大王钢齿花
    ('Challenge_Level16_3',         'Challenge_Level16_1'),         # 寒冰加农炮
    ('Challenge_Level18_3',         'Challenge_Level18_1'),         # 僵尸加农炮
    ('Challenge_Level_Diamond1_6',  'Challenge_Level_Diamond1_1'),  # 魅惑菇射手
    ('Challenge_Level_Diamond2_6',  'Challenge_Level_Diamond2_1'),  # 魅惑毁灭菇
    ('Challenge_Level_Diamond3_6',  'Challenge_Level_Diamond3_1'),  # 财神金盏花
    ('Challenge_Level_Diamond8_6',  'Challenge_Level_Diamond8_2'),  # 生命重塑者
    ('Challenge_Level_Diamond9_6',  'Challenge_Level_Diamond9_1'),  # 寒冰菇王
    ('Challenge_Level_Diamond12_6', 'Challenge_Level_Diamond12_1'), # 鬼影魅惑菇
)

# 隐藏后的下标集合（0-based）：v288/313/314 的 54 + v378 的 1 + v400 的 54 = 109
EXPECT_HIDDEN = (set(range(39, 45)) | set(range(54, 57)) | set(range(78, 96))
                 | set(range(114, 126)) | set(range(132, 147))
                 | {102}                                   # v378 Diamond8_1
                 | {7, 9, 10, 11, 13, 15, 17, 19, 20, 22, 23, 28, 29, 33, 35,
                    37, 38, 46, 47, 49, 50, 52, 53, 58, 59}  # v400 Level 系列尾关/D 变体
                 | set(range(61, 66)) | set(range(67, 72)) | set(range(73, 78))
                 | set(range(104, 108))                    # Diamond8 _3.._6（102 由 v378 藏）
                 | set(range(109, 114)) | set(range(127, 132)))
VISIBLE_TOTAL = 147 - len(EXPECT_HIDDEN)     # 38


def fn(src, sig):
    """按签名取函数体（到行首 } 为止）。"""
    i = src.index(sig)
    j = src.index('\n}', i)
    return src[i:j + 2]


def fn_with_doc(src, sig, back=1800):
    """函数体 + 紧贴其上的注释块（留档类断言要看注释）。"""
    i = src.index(sig)
    j = src.index('\n}', i)
    return src[max(0, i - back):j + 2]


# ---------------------------------------------------------------- 名单本体
class TestHiddenList(unittest.TestCase):
    def test_helper_exists_and_matches_by_name(self):
        body = fn(A, 'static int challenge_level_hidden(int index)')
        self.assertIn('static const char *const HIDDEN[]', body)
        for name in HIDDEN_NAMES:
            self.assertIn('"%s"' % name, body,
                          '名单里应含 %s（按关卡名，不按下标）' % name)
        self.assertIn('const char *name = CHALLENGE_LEVELS[index].name;', body,
                      '必须先取出 CHALLENGE_LEVELS[].name 再比对')
        self.assertIn('!strcmp(name, HIDDEN[i])', body, '精确名单按 name 全等比对')
        self.assertIn('index >= CHALLENGE_LEVEL_COUNT', body, '越界要挡住')

    def test_exact_list_matches_v378(self):
        """v313+v378：精确名单 = HybridPark 三关 + Diamond8_1，不夹带别的关。"""
        body = fn(A, 'static int challenge_level_hidden(int index)')
        i = body.index('static const char *const HIDDEN[] = {')
        seg = body[i:body.index('};', i)]
        names = re.findall(r'"(HybridPark_Level\d_\d|Challenge_Level\w*)"', seg)
        self.assertEqual(names, list(HIDDEN_NAMES),
                         '精确名单应恰好是 HybridPark 三关 + Diamond8_1：%s' % names)

    def test_prefix_list_covers_ten_series(self):
        """v314：前缀名单恰好是这 10 个系列，多一个少一个都算错。"""
        body = fn(A, 'static int challenge_level_hidden(int index)')
        i = body.index('static const char *const HIDDEN_PREFIX[] = {')
        seg = body[i:body.index('};', i)]
        prefixes = re.findall(r'"(Challenge_Level\w*_)"', seg)
        self.assertEqual(prefixes, list(HIDDEN_PREFIXES),
                         '前缀名单不符：%s' % prefixes)
        self.assertIn('!strncmp(name, HIDDEN_PREFIX[i], strlen(HIDDEN_PREFIX[i]))', body,
                      '前缀必须走 strncmp + strlen 长度精确匹配，不能用 strstr')

    def test_prefixes_do_not_overlap_other_series(self):
        """前缀必须是整系列边界：Diamond1_ 不能被 Diamond10_..14_ 吃掉。"""
        for p in HIDDEN_PREFIXES:
            self.assertTrue(p.endswith('_'), '前缀必须以尾下划线收尾：%s' % p)
        for a in HIDDEN_PREFIXES:
            for b in HIDDEN_PREFIXES:
                if a != b:
                    self.assertFalse(b.startswith(a),
                                     '%s 是 %s 的前缀，范围会被隐式放大' % (a, b))
        for bad in ('Challenge_Level_Diamond1_', 'Challenge_Level_Diamond12_',
                    'Challenge_Level_Diamond2_', 'Challenge_Level_Diamond9_'):
            self.assertNotIn(bad, HIDDEN_PREFIXES,
                             '%s 不该进整系列隐藏前缀（v400 只保留首关）' % bad)

    def test_target_is_real_level_in_generated_table(self):
        for name, idx, cn in (('HybridPark_Level1_1', '[144]', '魅惑花盆'),
                              ('HybridPark_Level1_2', '[145]', '海叶伞'),
                              ('HybridPark_Level1_3', '[146]', '大蒜火炬树桩')):
            self.assertIn('"%s"' % name, L)
            self.assertIsNotNone(re.search(re.escape(idx) + r'\s*' + cn, L),
                                 '生成表里 %s 应该是%s' % (idx, cn))
            i = L.index('"%s"' % name)
            near = L[max(0, i - 260):i]
            self.assertIn(idx, near, '%s 应为第 %s 号（0-based）' % (name, idx[1:-1]))
            self.assertIn(cn, near)

    def test_generated_tables_untouched(self):
        """生成物不能手改 —— 名单必须在 app.c，不在 td_challenge_levels.h。"""
        i = L.index('/** 与 CHALLENGE_LEVELS 同序的 UI 真名') if '/** 与 CHALLENGE_LEVELS 同序的 UI 真名' in L else -1
        self.assertNotIn('challenge_level_hidden', L)
        self.assertNotIn('v288', L, '生成表里不该出现本轮标记（重跑生成器会丢）')
        self.assertEqual(i >= -1, True)


# ---------------------------------------------------------------- 解锁链
class TestUnlockChain(unittest.TestCase):
    def test_helper_declared_before_use(self):
        a = A.index('static int challenge_level_hidden(int index)')
        b = A.index('int challenge_unlocked(int index)')
        c = A.index('int mode_level_locked(int tab, int index)')
        d = A.index('const char *app_mode_level_key(int tab, int index)')
        e = A.index('int app_mode_level_available(int tab,int index)')
        self.assertLess(a, e, 'hidden 判定必须在 availability 之前')
        self.assertLess(a, b, 'hidden 判定必须在 challenge_unlocked 之前')
        self.assertLess(a, c, 'hidden 判定必须在 mode_level_locked 之前')
        self.assertLess(a, d, 'hidden 判定必须在 app_mode_level_key 之前')

    def test_availability_converges_to_hidden(self):
        """tab3 可见性统一收敛：!challenge_level_hidden && 卡组可玩。"""
        avail = fn(A, 'int app_mode_level_available(int tab,int index)')
        self.assertIn('!challenge_level_hidden(index) && app_deck_playable(&CHALLENGE_LEVELS[index])',
                      avail, 'tab3 必须经 challenge_level_hidden 判定')

    def test_unlocked_rejects_hidden(self):
        body = fn(A, 'int challenge_unlocked(int index)')
        i_avail = body.index('if (!app_mode_level_available(3,index)) return 0;')
        i_first = body.index('challenge_first_in_series(index)')
        self.assertLess(i_avail, i_first, '不可见关必须先于系列判定被拒')

    def test_unlocked_skips_hidden_predecessor(self):
        body = fn(A, 'int challenge_unlocked(int index)')
        self.assertIn('for (int p = index - 1; p >= first; p--)', body,
                      '要往前扫同系列前置，而不是直接看 index-1')
        self.assertIn('if (!app_mode_level_available(3,p)) continue;', body,
                      '不可见的前置关不算门槛')
        self.assertIn('return app_level_completed(CHALLENGE_LEVELS[p].name);', body)
        self.assertIn('return 1;', body,
                      '扫不到任何可见前置（自己就是新首关）时恒解锁')
        self.assertNotIn('CHALLENGE_LEVELS[index - 1].name', body,
                         '不能再直接拿 index-1 当前置（隐藏首关会锁死整条系列）')

    def test_tables_match_recomputed_hidden_set(self):
        """v314/v400：把 app.c 的真实名单套到生成表的 147 个名字上，复算隐藏集合。

        同时验「前缀没误伤别的系列」「51+3+1+54 关一个不漏」和
        「VISIBLE_SERIES 恰好是 16 条系列、保留关与模型一致」。"""
        all_names = re.findall(r'^\t\{ 0, 0x[0-9A-F]+, 0x[0-9A-F]+, "([^"]+)"',
                               L[L.index('CHALLENGE_LEVELS[] = {'):], re.M)
        self.assertEqual(len(all_names), 147, '生成表应仍是 147 关')

        def hidden(name):
            if name in HIDDEN_NAMES:
                return True
            if any(name.startswith(p) for p in HIDDEN_PREFIXES):
                return True
            for p, keep in VISIBLE_SERIES_MODEL.items():
                if name.startswith(p):
                    return name not in keep
            return False

        got = {i for i, n in enumerate(all_names) if hidden(n)}
        self.assertEqual(got, EXPECT_HIDDEN,
                         '隐藏集合不符，多藏：%s 漏藏：%s'
                         % (sorted(got - EXPECT_HIDDEN), sorted(EXPECT_HIDDEN - got)))
        # 抽查「不该被藏」的保留关（v400 各系列发卡关）
        for keep in ('Challenge_Level_Diamond1_1', 'Challenge_Level_Diamond12_1',
                     'Challenge_Level11_1', 'Challenge_Level14_1',
                     'Challenge_Level3_1', 'Challenge_Level3_2',
                     'Challenge_Level4_3', 'Challenge_Level10_2',
                     'Challenge_Level_Diamond8_2', 'Challenge_Level_Diamond9_1'):
            self.assertFalse(hidden(keep), '%s 不该被隐藏' % keep)
        # 反向抽查：v400 应藏掉的尾关 / D 变体 / 黄油忧郁菇原第 1 关
        for gone in ('Challenge_Level5_3', 'Challenge_Level3_1D', 'Challenge_Level4_1D',
                     'Challenge_Level10_1', 'Challenge_Level18_3',
                     'Challenge_Level_Diamond1_6', 'Challenge_Level_Diamond12_6'):
            self.assertTrue(hidden(gone), '%s 应被隐藏' % gone)

        # app.c 的 VISIBLE_SERIES 表与模型一致（防止手滑改错保留关）
        body = fn(A, 'static int challenge_level_hidden(int index)')
        i = body.index('static const struct {')
        j = body.index('};', i)
        rows = re.findall(r'\{ "(Challenge_Level\w*_)",\s*\{([^}]*)\}', body[i:j])
        got_series = {}
        for prefix, cells in rows:
            got_series[prefix] = tuple(re.findall(r'"(Challenge_Level\w*)"', cells))
        self.assertEqual(got_series,
                         {p: tuple(k) for p, k in VISIBLE_SERIES_MODEL.items()},
                         'VISIBLE_SERIES 表与模型不符')

    def test_series_walk_matches_generated_names(self):
        """复算：HybridPark 三关同系列且全部隐藏 -> 谁也进不去。"""
        def key(name):
            buf = name[:-1] if name.endswith('D') else name
            us = buf.rfind('_')
            if us > 0 and buf[us + 1:].isdigit():
                buf = buf[:us]
            return buf
        self.assertEqual(len({key(n) for n in SERIES}), 1,
                         '三关必须同系列，否则隐藏首关不影响后续解锁')
        self.assertEqual([key(n) for n in SERIES],
                         ['HybridPark_Level1'] * 3)

        hidden = set(SERIES)

        def unlocked(i, done=()):
            if SERIES[i] in hidden:
                return False
            for p in range(i - 1, -1, -1):
                if SERIES[p] in hidden:
                    continue
                return SERIES[p] in done
            return True      # 没有可见前置 -> 首关

        for i in range(3):
            self.assertFalse(unlocked(i), '%s 被隐藏，不可进' % SERIES[i])
            self.assertFalse(unlocked(i, done=set(SERIES)),
                             '%s 即使已通关也不可进（隐藏优先于进度）' % SERIES[i])

        # 可见槽位压缩：147 -> 38，最后可见关是 [126] 鬼影魅惑菇 挑战 1（v400）
        slots = [n for n in range(147) if n not in EXPECT_HIDDEN]
        self.assertEqual(len(slots), VISIBLE_TOTAL)
        self.assertEqual(VISIBLE_TOTAL, 38)
        self.assertEqual(slots[-1], 126, '最后一个可见槽应是 [126] 鬼影魅惑菇 1')


# ---------------------------------------------------------------- v400 奖励前置
class TestRewardAliasV400(unittest.TestCase):
    def test_alias_table_complete(self):
        """16 条别名登记齐全，方向正确（reward 关 -> done 关）。"""
        self.assertIn('static const ChallengeRewardAlias CHALLENGE_REWARD_ALIAS[] = {', A)
        i = A.index('CHALLENGE_REWARD_ALIAS[] = {')
        seg = A[i:A.index('};', i)]
        rows = re.findall(r'\{ "(Challenge_Level[\w]*)",\s*"(Challenge_Level[\w]*)" \}', seg)
        self.assertEqual(sorted(rows), sorted(V400_ALIAS), '别名表与模型不符')
        self.assertNotIn('"Challenge_Level4_3"', seg, '汉堡射手 4_3 奖励本来就在第 3 关，不挪')

    def test_grant_and_unlock_use_alias(self):
        """发放 / 解锁 / 图鉴三处读口统一走别名。"""
        self.assertIn('app_challenge_reward_grant_level(CHALLENGE_REWARDS[i].level)', A,
                      '发放侧（app_level_reward_plants）要按 grant_level 结算')
        self.assertIn('app_challenge_reward_done(CHALLENGE_REWARDS[i].level)', A,
                      '解锁侧（app_plant_unlocked）要按 done 关判完成')
        self.assertIn('app_normal_reward_level(app_challenge_reward_grant_level(',
                      A, '图鉴侧（app_plant_obtainable）要按发放关判可见')

    def test_ice_tallnut_direction_is_reversed(self):
        """高冰果特例：奖励从 3_1 挪到 3_2（打完两关才发卡）。"""
        self.assertIn('{ "Challenge_Level3_1",          "Challenge_Level3_2" }', A)


# ---------------------------------------------------------------- UI / 入口
class TestEntryPoints(unittest.TestCase):
    def test_locked_before_cheat(self):
        body = fn(A, 'int mode_level_locked(int tab, int index)')
        i_hidden = body.index('if (tab == 3 && challenge_level_hidden(index)) return 1;')
        i_cheat = body.index('if (cheat_all_levels()) return 0;')
        self.assertLess(i_hidden, i_cheat,
                        '隐藏要优先于 cheat，否则「打开全部关卡」又把格子画回来')

    def test_enter_rejects_hidden(self):
        body = fn(A, 'int app_enter_challenge(int index)')
        i_hidden = body.index('if (challenge_level_hidden(index)) return 0;')
        i_cheat = body.index('cheat_all_levels()')
        self.assertLess(i_hidden, i_cheat, 'cheat 也不能进隐藏关')
        self.assertLess(i_hidden, body.index('s_level_override ='),
                        '拒绝必须在写 s_level_override 之前')

    def test_mode_level_key_returns_null(self):
        body = fn(A, 'const char *app_mode_level_key(int tab, int index)')
        i_avail = body.index('if (!app_mode_level_available(tab, index)) return NULL;')
        i_switch = body.index('switch (tab)')
        self.assertLess(i_avail, i_switch,
                        '不可见关（含 tab3 隐藏）返回 NULL，金向日葵/奖杯分母据此跳过')

    def test_trophy_denominator_skips_hidden(self):
        self.assertIn('app_mode_level_key(tab,i)', S, '奖杯分母要按 key 非空计数')
        i = S.index('void modes_draw(void)')
        seg = S[i:S.index('mode_ui_footer', i)]
        self.assertIn('if(!k)continue;++total;', seg.replace(' ', ''),
                      '分母不能再用 mode_tab_real_count 直接下发（会 146/147）')
        self.assertNotIn('total=mode_tab_real_count(tab)', seg)


# ---------------------------------------------------------------- 副作用留档
class TestSideEffects(unittest.TestCase):
    # 关卡 -> 该关唯一发放的植物（v288/v313/v314 全量；这 13 张依然断供）
    REWARD_AT = {
        'HybridPark_Level1_1': 'PlantHypnoPot',
        'HybridPark_Level1_2': 'PlantSealeaf',
        'HybridPark_Level1_3': 'PlantGarlicWood',
        'Challenge_Level12_3': 'PlantThreePeaterU',
        'Challenge_Level13_3': 'PlantCatGatlingPea',
        'Challenge_Level17_3': 'PlantSunCactus',
        'Challenge_Level_Diamond4_6': 'PlantSunGodBean',
        'Challenge_Level_Diamond5_6': 'PlantGravebusterG',
        'Challenge_Level_Diamond6_6': 'PlantPinata',
        'Challenge_Level_Diamond10_6': 'PlantCoffeeSheild',
        'Challenge_Level_Diamond11_6': 'PlantMoonGodBean',
        'Challenge_Level_Diamond13_6': 'PlantIceShroomGene',
        'Challenge_Level_Diamond14_6': 'PlantCubeBox',
    }

    def test_reward_source_is_now_unreachable(self):
        """13 张卡的唯一来源都是被隐藏关的首通奖励 —— 隐藏后暂时拿不到。"""
        rows = re.findall(r'\{\s*"([\w]+)",\s*"Packet",\s*\d+,\s*"(Plant\w+)"\s*\}', L)
        for level, plant in self.REWARD_AT.items():
            sources = [lvl for lvl, p in rows if p == plant]
            self.assertEqual(sources, [level],
                             '%s 的唯一发放点应是 %s；若将来加了别的获取路径，改这里与本测试注释'
                             % (plant, level))
        body = fn_with_doc(A, 'static int challenge_level_hidden(int index)')
        for plant in self.REWARD_AT.values():
            self.assertIn(plant, body,
                          '隐藏名单旁边要写明「这张卡没有其他来源」的副作用留档：%s' % plant)

    def test_unlock_table_still_lists_hidden_levels(self):
        """td_plant_unlocks.h 与挑战奖励同源；隐藏关仍在表里（不是删除，只是不可达）。"""
        unlocks = (ROOT / 'native/src/orig/td_plant_unlocks.h').read_text(encoding='utf-8')
        for level in HIDDEN_NAMES:
            if level == 'Challenge_Level_Diamond8_1':
                # v378：该关只走挑战 Packet 表（CHALLENGE_REWARDS），不在 unlocks 表
                self.assertNotIn('"%s"' % level, unlocks)
                continue
            self.assertIn('"%s"' % level, unlocks,
                          '%s 在 td_plant_unlocks.h 里也登记了解锁，副作用要一起考虑' % level)

    def test_comment_documents_semantics(self):
        body = fn_with_doc(A, 'static int challenge_level_hidden(int index)')
        for k in ('mode_level_locked', 'challenge_unlocked',
                  'app_enter_challenge', 'app_mode_level_key'):
            self.assertIn(k, body, '注释里要列清楚四处生效点：%s' % k)


if __name__ == '__main__':
    unittest.main(verbosity=2)
