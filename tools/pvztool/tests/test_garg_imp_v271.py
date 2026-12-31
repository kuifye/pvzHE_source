"""v271：巨人抛小鬼「距离短了」+ 小鬼「走得慢了」。

维护者原话（2026-11-14）：「那个巨人投掷小鬼的距离好像短了。小鬼的行走速度
好像慢了」。

一、落点是**绝对地图列**，不是「巨人前方 N 格」
--------------------------------------------------
原作 ImpThrowerComponent.SpawnImp()：
    num2 = GD.RandRange(GetMapCellPos(new Vector2I(landingGridMin, 0)).X,
                        GetMapCellPos(new Vector2I(landingGridMax, 0)).X);
TowerDefenseManager.GetMapCellPos() = gridBeginPos + (gridPos - 1) * gridSize，
gridPos 是 1-indexed，返回格子左上角。于是 landingGridMin/Max = 3/5 的含义是
「草坪左起第 3~5 列左边缘之间」的**绝对 x**，与巨人当下站哪完全无关。
v225 把它读成相对距离 `x1 = z->x - S(CELL_W) * cells`：巨人还在右侧时落点被
推到更靠右（离屋子更远），看起来就是「扔得不够远」。

移植侧对应 `W2SX(GRID_X + (col - 1) * CELL_W)`；飞行时长改按实际水平距离算，
不能再用抽到的列号当格数。

二、被抛出的小鬼步速
--------------------
td_zombie.h 里 ZombieImp.speed = 20（.res 真值，生成表不动），只比普通僵尸 17
快 18%，还吃普通组 PickRandomSpeed 的 ±16.4% 抽签，抽到下限比普通僵尸还慢。
按 zombie_walk_policy.h v194 已记的「本移植步速标尺整体比原版慢约 1.6 倍」，
给 ZombieImp 单独 ×1.5（20 -> 30，落在表内已有的 30 档），腿速同比放大避免
滑步。只认精确名字，其它 ZombieImp* 变体保持表值。

本机 Windows 没有 cc/gcc，所以这里只做静态锁 + Python 复算；真编译验证由
`cmake --build /tmp/pvz-build-nas` 承担（别把 cc 探针塞进来造成本机必红）。
"""
import re
import unittest
from pathlib import Path

from pvztool.paths import ROOT

SRC = ROOT / 'native/src'
ZOMBIES_C = SRC / 'battle/battle_zombies.c'
POLICY_H = SRC / 'battle/zombie_walk_policy.h'
ZDEFS_H = SRC / 'orig/td_zombie.h'


def read(p):
    return Path(p).read_text(encoding='utf-8')


def fn_body(text, name):
    """切出函数体：跳过同名前置声明/调用，只认「右括号后面跟 {」那一处。"""
    start = 0
    while True:
        idx = text.find(name, start)
        if idx < 0:
            raise AssertionError('源码里找不到 ' + name + ' 的定义')
        start = idx + 1
        paren = text.find('(', idx)
        if paren < 0:
            continue
        depth, i = 0, paren
        while i < len(text):
            if text[i] == '(':
                depth += 1
            elif text[i] == ')':
                depth -= 1
                if depth == 0:
                    break
            i += 1
        j = i + 1
        while j < len(text) and text[j] in ' \t\r\n':
            j += 1
        if j >= len(text) or text[j] != '{':
            continue
        depth, open_at = 0, j
        for k in range(open_at, len(text)):
            if text[k] == '{':
                depth += 1
            elif text[k] == '}':
                depth -= 1
                if depth == 0:
                    return text[idx:k + 1]
        raise AssertionError(name + ' 的花括号没有配平')


def define_float(text, name):
    m = re.search(r'#define\s+%s\s+(-?[0-9.]+)f?\b' % name, text)
    assert m, '#define %s 不存在' % name
    return float(m.group(1))


def zombie_row(text, name):
    m = re.search(r'\{\s*"%s"\s*,([^}]*)\}' % re.escape(name), text)
    assert m, 'td_zombie.h 里没有 ' + name
    return [x.strip() for x in m.group(1).split(',')]


class TestAbsoluteLandingV271(unittest.TestCase):

    def setUp(self):
        self.text = read(ZOMBIES_C)
        self.body = fn_body(self.text, 'zombie_garg_release_imp')

    def test_landing_is_absolute_grid_x(self):
        self.assertIn('W2SX(GRID_X + (col - 1.0f) * CELL_W)', self.body,
                      '落点必须按原作 GetMapCellPos 换算成绝对格坐标')

    def test_relative_landing_is_gone(self):
        self.assertNotIn('float x1 = z->x', self.body,
                         '不能再用「巨人 x 减去 N 格」当落点')
        self.assertNotIn('S(CELL_W) * cells', self.body,
                         'cells 现在是飞行距离，不能再拿来算落点')

    def test_column_is_randomized_3_to_5(self):
        self.assertIn('float col = GARG_IMP_LAND_MIN + rf * '
                      '(GARG_IMP_LAND_MAX - GARG_IMP_LAND_MIN);', self.body)
        self.assertAlmostEqual(define_float(self.text, 'GARG_IMP_LAND_MIN'), 3.0)
        self.assertAlmostEqual(define_float(self.text, 'GARG_IMP_LAND_MAX'), 5.0)

    def test_constants_document_absolute_semantics(self):
        self.assertIn('1-indexed 绝对地图列', self.text,
                      '常量注释必须写清语义，免得下次又被读成相对格数')
        self.assertIn('GetMapCellPos', self.text)
        self.assertIn('ImpThrowerComponent', self.text)

    def test_floor_clamp_kept(self):
        self.assertIn('if (x1 < floor_x) x1 = floor_x;', self.body,
                      '草坪左缘的夹取要留着，别扔进屋子')

    def test_flight_duration_uses_real_distance(self):
        self.assertIn('fabsf(x1 - x0) / S(CELL_W)', self.body,
                      '绝对落点下飞行距离不再等于抽到的列号')
        self.assertRegex(self.body,
                         r'imp_fly_dur\s*=\s*GARG_IMP_ARC_SEC\s*\+\s*'
                         r'GARG_IMP_SEC_CELL\s*\*\s*cells')

    def test_spawn_and_flags_untouched(self):
        for token in ('ZombieImp', 'imp_thrown = 1', 'imp_fly = 1',
                      'imp_fly_x1 = x1', 'zombie_hypnotize'):
            self.assertIn(token, self.body, 'v225 的其余结算被改坏了: ' + token)


class TestImpWalkSpeedV271(unittest.TestCase):

    def setUp(self):
        self.text = read(POLICY_H)

    def test_multiplier_value(self):
        self.assertAlmostEqual(define_float(self.text, 'ZWALK_IMP_MULT'), 1.5)

    def test_imp_name_is_exact(self):
        body = fn_body(self.text, 'zwalk_is_imp')
        self.assertIn('!strcmp(name, "ZombieImp")', body)
        self.assertNotIn('strncmp', body,
                         '前缀匹配会误伤云小鬼 / 蜗牛 / 投石车等变体')
        for other in ('ZombieImpCloud', 'ZombieImppult', 'ZombieImpSkeleton'):
            self.assertNotIn(other, body)

    def test_initial_speed_branch_order(self):
        body = fn_body(self.text, 'zombie_initial_walk_speed')
        i_imp = body.index('zwalk_is_imp(name)')
        self.assertLess(i_imp, body.index('zwalk_is_fast(name)'))
        self.assertLess(body.index('zwalk_is_fast(name)'),
                        body.index('zwalk_is_dancer(name)'))
        self.assertIn('return fallback * ZWALK_IMP_MULT;', body)

    def test_leg_rate_matches_walk_speed(self):
        body = fn_body(self.text, 'zombie_walk_animation_rate')
        self.assertIn('if (zwalk_is_imp(name)) return ZWALK_IMP_MULT;', body,
                      '步速 ×1.5 后腿速必须同比，否则滑步')

    def test_generated_table_not_touched(self):
        text = read(ZDEFS_H)
        row = zombie_row(text, 'ZombieImp')
        self.assertAlmostEqual(float(row[3].rstrip('f')), 20.0,
                               msg='td_zombie.h 是生成表，倍率只能走 policy 层')
        # 30 是表内既有档位，不引入新数值
        self.assertIn('30.0f', text)

    def test_effective_numbers(self):
        base = float(zombie_row(read(ZDEFS_H), 'ZombieImp')[3].rstrip('f'))
        mult = define_float(self.text, 'ZWALK_IMP_MULT')
        self.assertAlmostEqual(base * mult, 30.0)
        self.assertGreater(base * mult / 17.0, 1.5,
                           '要明显快于普通僵尸 17，否则真机还是觉得慢')

    def test_spawn_still_goes_through_policy(self):
        body = fn_body(read(ZOMBIES_C), 'battle_zombies_spawn')
        self.assertIn('z->speed = S(zombie_initial_walk_speed(d->name, d->speed));',
                      body, '小鬼生成必须仍走统一的步速定标入口')


if __name__ == '__main__':
    unittest.main()
