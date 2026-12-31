"""v142 胜利瞬间「一次性全收阳光 / 金币」回归（2026-11-08 用户反馈）。

用户口径：胜利判定那一刻（奖励卡跳出来的时候）就该把场上已有的阳光和金币
全部收走，而不是等玩家去点奖励卡。

v133 的实现在 `battle_input.c` 的奖励 `accept` 分支里调用
`battle_world_collect_all_on_award()`；v142 把调用点搬到 `battle.c` 的胜利入口
（`victory_start()` 之后），函数随之改名为 `battle_world_collect_end_pickups()`，
点奖励那一帧只负责拾取奖励本体。

契约：
  A. 胜利判定那一帧就启动全收，顺序是 victory_start -> 清 end_timer -> 全收；
  B. 全收只把掉落物改成「飞向 HUD」，账户在飞到之前不动（沿用 v114/v118 口径）；
  C. 点奖励不再收第二遍（奖励钱袋本身的 50 币照旧入账）；
  D. 已经在飞 / 已经入账的金币不重复收。
"""
import re
import sys
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / 'native' / 'src'
BATTLE = SRC / 'battle'
BATTLE_C = BATTLE / 'battle.c'
BATTLE_INPUT_C = BATTLE / 'battle_input.c'
BATTLE_WORLD_C = BATTLE / 'battle_world.c'
BATTLE_WORLD_H = BATTLE / 'battle_world.h'
PROBE = ROOT / 'tools' / 'host_probe' / 'victory_autocollect_probe.c'

INCLUDES = ('', 'battle', 'gameplay', 'orig', 'rendering', 'animation',
            'platform', 'scenes', 'audio', 'debug')


def _cc():
    return shutil.which('cc') or shutil.which('gcc')


def _read(p):
    return p.read_text(encoding='utf-8', errors='replace')


def code_only(s):
    """剥掉注释：注释里会引用旧实现，不能算命中。"""
    return re.sub(r'/\*.*?\*/', '', s, flags=re.S)


class VictoryAutoCollectBehaviourTest(unittest.TestCase):
    """真编译真跑：胜利那帧全收、飞到才入账、点奖励不重复收。"""

    def test_victory_frame_collects_everything_once(self):
        cc = _cc()
        if not cc:
            raise unittest.SkipTest('host C compiler unavailable')
        self.assertTrue(PROBE.is_file(), '缺少探针 %s' % PROBE)
        with tempfile.TemporaryDirectory() as td:
            exe = Path(td) / 'probe'
            cmd = [cc, '-std=c11', '-w', '-ffunction-sections', '-fdata-sections']
            cmd += ['-I' + str(SRC / x) for x in INCLUDES]
            cmd += ['-I' + str(ROOT / 'tools' / 'host_probe' / 'stub')]
            cmd += [str(PROBE),
                    str(BATTLE / 'battle_input.c'),
                    str(BATTLE / 'battle_world.c'),
                    str(BATTLE / 'battle_actions.c'),
                    str(BATTLE / 'victory_sequence.c')]
            cmd += ['-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections', '-lm', '-o', str(exe)]
            r = subprocess.run(cmd, capture_output=True, text=True, cwd=str(ROOT))
            self.assertEqual(r.returncode, 0, 'compile failed:\n' + r.stdout + r.stderr)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, 'probe failed:\n' + run.stdout + run.stderr)
            out = run.stdout

        for tag in ('AWARD_NOT_AUTO_CLICKED', 'NO_COLLECT_WITHOUT_TRIGGER',
                    'VICTORY_COLLECTS_ALL_SUN', 'VICTORY_LEAVES_LOOSE_COINS',
                    'SUN_NOT_CREDITED_INSTANTLY', 'COIN_NOT_CREDITED_INSTANTLY',
                    'SUN_CREDITED_ON_ARRIVAL', 'COIN_CREDITED_ON_ARRIVAL',
                    'AWARD_TAP_COLLECTS_REWARD', 'AWARD_TAP_KEEPS_SUN',
                    'AWARD_TAP_NO_DOUBLE_CREDIT', 'NO_COIN_LEFT_TO_RECOLLECT',
                    'DEFEAT_PICKUPS_CREDITED', 'DEFEAT_ANY_BUTTON_RESTARTS'):
            self.assertIn(tag + ' 1', out, tag)
        self.assertIn('RESULT PASS', out)


class VictoryAutoCollectSourceContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.hdr = _read(BATTLE_WORLD_H)
        cls.world = code_only(_read(BATTLE_WORLD_C))
        cls.battle = code_only(_read(BATTLE_C))
        cls.input = code_only(_read(BATTLE_INPUT_C))

    def test_function_renamed_to_on_victory(self):
        self.assertIn('void battle_world_collect_end_pickups(Game *world);', self.hdr)
        self.assertNotIn('collect_all_on_award', self.hdr,
                         'v133 的 on_award 名字必须退场，否则调用点会继续挂在点奖励上')
        self.assertIn('void battle_world_collect_end_pickups(Game *world) {', self.world)

    def test_collect_helpers_keep_flight_semantics(self):
        body = self.world.split('void battle_world_collect_end_pickups(Game *world) {', 1)[1]
        body = body.split('\n}', 1)[0]
        self.assertIn('if (!world) return;', body)
        self.assertIn('if (!s->used || s->flying) continue;', body)
        self.assertNotIn('world->coins', body)
        self.assertIn('s->flying = 1;', body)
        self.assertNotIn('c->flying = 1;', body)
        self.assertNotIn('world->sun +=', body, '不许瞬间加阳光')
        self.assertNotIn('coin_balance +=', body, '不许瞬间加金币')

    def test_call_site_is_victory_entry(self):
        self.assertIn('battle_world_collect_end_pickups(&g);', self.battle)
        self.assertEqual(self.battle.count('battle_world_collect_end_pickups(&g);'), 2,
                         '只允许一处调用')
        i_win = self.battle.index('if (was_playing && g.state == ST_WIN) {')
        i_start = self.battle.index('victory_start(&g.victory', i_win)
        i_reset = self.battle.index('g.end_timer=0.0f;', i_start)
        i_call = self.battle.index('battle_world_collect_end_pickups(&g);', i_reset)
        i_end = self.battle.index('\n    }', i_reset)
        self.assertLess(i_win, i_start)
        self.assertLess(i_reset, i_call, '全收必须排在清 end_timer 之后')
        self.assertLess(i_call, i_end, '全收要在同一个胜利分支里')

    def test_award_click_no_longer_collects_drops(self):
        accept = re.search(r'if\s*\(accept\)\s*\{(.*?)\n\s*\}', self.input, re.S)
        self.assertIsNotNone(accept, '奖励 accept 分支应仍存在')
        body = accept.group(1)
        self.assertIn('victory_collect(v,world->end_timer)', body)
        # 注意：不能只匹配 'collect_all' —— ○ 键的 battle_actions_collect_all
        # （手动一键收取）是另一个合法接口，这里只禁 battle_world_ 那一个。
        self.assertNotIn('battle_world_collect_all', body, '点奖励不许再触发全收')
        self.assertNotIn('battle_world_collect_all', self.input,
                         'battle_input.c 里不该再有全收调用')
        self.assertNotIn('#include "battle_world.h"', self.input,
                         '去掉调用后不该继续依赖 battle_world.h')

    def test_drop_lifetime_still_frozen_on_victory(self):
        # 结算演出可能持续几秒，掉落物在飞到 HUD 前不能自己过期
        self.assertIn('int freeze_life = world && world->state == ST_WIN;', self.world)
        self.assertEqual(self.world.count('if (!freeze_life) {'), 2)


if __name__ == '__main__':
    unittest.main()
