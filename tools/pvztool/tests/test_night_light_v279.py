# -*- coding: utf-8 -*-
"""v279：第六章雪夜浓雾关「暗黑层」三个问题的修复。

维护者原话（2026-11-14）：
  「第六章是雪夜浓雾关，这个关卡有浓雾系统+深夜暗黑系统。但是现在深夜黑暗
    系统有个问题，就是渲染器在做黑暗效果时，把网格也渲染进去了。而且现在植
    物能照亮的区域太少了，需要让这个区域再多一点，而且光照效果不够柔和，可
    能要让光照系统的边缘有一个模糊效果。」

三个现象是同一个函数（battle_render.c::draw_dave_night_lighting）的三个病灶：
  ① 网格 30x17（32px 一格）+ (1-d)^2 硬衰减 → 相邻格点 alpha 差 58~95 级，
     GPU 逐顶点线性插值把三角形网格显出来 = 「黑暗里透着一张菱形网格」；
  ② 半径偏小（路灯花 170 / 猫尾草 118 / 火系 135 / 阳光 100 / 萤火 58），
     可见半径只有 0.8~1.2 格，等于只有中心一小圈算亮；
  ③ (1-d)^2 在边界有折角，光斑是一道硬边。

修法（全部落在同一个函数里，不动光源集合、不动暗黑强度 222）：
  · 格点 48x27（20px）+ smoothstep 衰减 + 三趟 [1 2 1] 可分离模糊；
  · 三角形对角线按棋盘格交错，打散规则网格方向；
  · 半径整体放大到「可见半径 ≈ 2.3 格」，五类光源的可见半径都涨 1.8~2.0 倍。

本测试 = 静态锁 + Python 按 C 端同一套数学复算，不依赖 C 编译器。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
RENDER_C = ROOT / 'native/src/battle/battle_render.c'

RENDER = RENDER_C.read_text(encoding='utf-8')

SW, SH = 960.0, 544.0
MAXA = 222.0


def fn_block(src, start, end='\n}\n'):
    i = src.index(start)
    return src[i:src.index(end, i)]


NIGHT_FN = fn_block(RENDER, 'static void draw_dave_night_lighting')
BLUR_FN = fn_block(RENDER, 'static void night_blur_alpha')


def const(name):
    """取 `#define NAME 值` 的整行值（去掉行尾注释），便于锁 `(A + 1)` 这种表达式。"""
    m = re.search(r'^#define\s+%s[ \t]+(.+)$' % re.escape(name), RENDER, re.M)
    if not m:
        raise AssertionError('找不到宏 %s' % name)
    val = re.sub(r'/\*.*?\*/', '', m.group(1))
    val = re.sub(r'//.*$', '', val)
    return val.strip()


def num(name):
    return float(const(name).rstrip('fF'))


# ---------------------------------------------------------------- 复算工具


def analytic(x, y, lights, mode):
    """C 端 night_dark_alpha 的等价实现。mode='sq' 是改前、(1-d)^2。"""
    best = 0.0
    for (lx, ly, r, pw) in lights:
        dx = (x - lx) / r
        dy = (y - ly) / r
        d = dx * dx + dy * dy
        if d >= 1.0:
            continue
        if mode == 'sq':
            v = (1.0 - d) ** 2 * pw
        else:
            t = 1.0 - d
            v = t * t * (3.0 - 2.0 * t) * pw
        if v > best:
            best = v
    return MAXA * (1.0 - best)


def lattice(gx, gy, lights, mode, passes):
    vx, vy = gx + 1, gy + 1
    a = [[analytic(SW * x / gx, SH * y / gy, lights, mode) for x in range(vx)]
         for y in range(vy)]
    for _ in range(passes):
        t = [[0.0] * vx for _ in range(vy)]
        for y in range(vy):
            row = a[y]
            for x in range(vx):
                l = row[x - 1] if x > 0 else row[0]
                r = row[x + 1] if x < gx else row[gx]
                t[y][x] = (l + 2.0 * row[x] + r) * 0.25
        for y in range(vy):
            up = t[y - 1] if y > 0 else t[0]
            dn = t[y + 1] if y < gy else t[gy]
            for x in range(vx):
                a[y][x] = (up[x] + 2.0 * t[y][x] + dn[x]) * 0.25
    return a


def bilinear(a, gx, gy, x, y):
    """GPU 逐顶点线性插值的等价采样（一条边内就是双线性）。"""
    cw, ch = SW / gx, SH / gy
    fx, fy = x / cw, y / ch
    i = min(int(fx), gx - 1)
    j = min(int(fy), gy - 1)
    u, v = fx - i, fy - j
    A, B = a[j][i], a[j][i + 1]
    C, D = a[j + 1][i], a[j + 1][i + 1]
    return (A * (1 - u) + B * u) * (1 - v) + (C * (1 - u) + D * u) * v


def visible_radius(a, gx, gy, cx=480.0, cy=300.0, thr=111.0):
    """从灯心往外走到「半暗」的距离，代表玩家眼里的「照亮范围」。"""
    for r in range(0, 520):
        if bilinear(a, gx, gy, cx + r, cy) > thr:
            return r
    return 0


def max_step(a, gx, gy):
    """相邻格点的 alpha 最大落差 —— 网格感强弱的直接量。"""
    worst = 0.0
    for y in range(gy + 1):
        for x in range(gx):
            worst = max(worst, abs(a[y][x + 1] - a[y][x]))
    return worst


def max_slope_jump(a, gx, gy, row_frac=0.55):
    """格边两侧坡度差（马赫带/折角的强度）。"""
    cw = SW / gx
    j = int(gy * row_frac)
    row = a[j]
    s = [(row[i + 1] - row[i]) / cw for i in range(gx)]
    return max(abs(s[i + 1] - s[i]) for i in range(len(s) - 1))


NEW_GX, NEW_GY = 48, 27
OLD_GX, OLD_GY = 30, 17


def new_lattice(radius, power=0.96):
    return lattice(NEW_GX, NEW_GY, [(480.0, 300.0, radius, power)], 'smooth', 3)


def old_lattice(radius, power=0.96):
    return lattice(OLD_GX, OLD_GY, [(480.0, 300.0, radius, power)], 'sq', 0)


# ---------------------------------------------------------------- 静态锁


class TestGridResolutionV279(unittest.TestCase):
    def test_grid_constants(self):
        self.assertEqual(num('NIGHT_GRID_X'), 48.0)
        self.assertEqual(num('NIGHT_GRID_Y'), 27.0)
        self.assertEqual(const('NIGHT_GRID_VX'), '(NIGHT_GRID_X + 1)')
        self.assertEqual(const('NIGHT_GRID_VY'), '(NIGHT_GRID_Y + 1)')

    def test_cell_size_is_about_20px(self):
        cw = SW / num('NIGHT_GRID_X')
        ch = SH / num('NIGHT_GRID_Y')
        self.assertLess(abs(cw - 20.0), 1.0, '横向格距 %.2f 应≈20px' % cw)
        self.assertLess(abs(ch - 20.1), 1.0, '纵向格距 %.2f 应≈20px' % ch)

    def test_darkness_strength_unchanged(self):
        self.assertEqual(num('NIGHT_DARK_MAX'), 222.0,
                         '只改柔化，不动「没光的时候有多黑」')

    def test_vertex_budget_fits_pool(self):
        count = num('NIGHT_GRID_X') * num('NIGHT_GRID_Y') * 6
        bytes_used = count * 16          # vita2d_color_vertex = 3xfloat + uint
        self.assertLess(bytes_used, 512 * 1024 * 0.35,
                        '顶点 %.0f 个 / %.0f B 要留在 512KB 顶点池里' % (count, bytes_used))


class TestFalloffV279(unittest.TestCase):
    def test_smoothstep_curve(self):
        fn = fn_block(RENDER, 'static float night_light_falloff')
        self.assertIn('t * t * (3.0f - 2.0f * t)', fn,
                      'smoothstep：中心与边界一阶导都为 0，才不会有折角')
        self.assertIn('if (d >= 1.0f) return 0.0f;', fn)

    def test_old_square_falloff_gone(self):
        self.assertNotIn('v = v * v * lights[i].power', RENDER,
                         '旧 (1-d)^2 硬衰减必须清掉')
        self.assertNotIn('v = (1.0f - d); v = v * v', RENDER)

    def test_alpha_uses_falloff_and_max(self):
        fn = fn_block(RENDER, 'static float night_dark_alpha')
        self.assertIn('night_light_falloff(d) * lights[i].power', fn)
        self.assertIn('NIGHT_DARK_MAX * (1.0f - best)', fn)


class TestBlurV279(unittest.TestCase):
    def test_blur_is_separable_121(self):
        self.assertIn('static void night_blur_alpha(float *grid, float *tmp)', RENDER)
        # 横向 + 纵向各一段，权重 1:2:1 / 4
        self.assertEqual(BLUR_FN.count('* 0.25f'), 2, '两个方向各一次 [1 2 1]')
        self.assertEqual(BLUR_FN.count('2.0f *'), 2)
        self.assertIn('src[x > 0 ? x - 1 : 0]', BLUR_FN, '左边界夹取')
        self.assertIn('src[x < NIGHT_GRID_X ? x + 1 : NIGHT_GRID_X]', BLUR_FN)

    def test_three_passes(self):
        self.assertEqual(int(num('NIGHT_BLUR_PASSES')), 3)

    def test_blur_runs_before_any_draw(self):
        i_lat = NIGHT_FN.index('night_lattice[')
        i_blur = NIGHT_FN.index('night_blur_alpha(night_lattice, night_lattice_tmp)')
        i_draw = NIGHT_FN.index('vita2d_pool_malloc')
        self.assertLess(i_lat, i_blur)
        self.assertLess(i_blur, i_draw, '先糊完格点再建顶点，别在绘制循环里糊')

    def test_lattice_is_static_not_on_stack(self):
        self.assertIn('static float night_lattice[NIGHT_GRID_VY * NIGHT_GRID_VX];', NIGHT_FN)
        self.assertIn('static float night_lattice_tmp[NIGHT_GRID_VY * NIGHT_GRID_VX];', NIGHT_FN)


class TestMeshBreakupV279(unittest.TestCase):
    def test_checkerboard_diagonal(self):
        self.assertIn('if ((x + y) & 1)', NIGHT_FN,
                      '对角线棋盘交错：同向对角线会连成规则格网')

    def test_both_split_emit_six_vertices(self):
        i = NIGHT_FN.index('if ((x + y) & 1)')
        seg = NIGHT_FN[i:i + 700]
        self.assertEqual(seg.count('vertices[k++]'), 12, '两种拆法各 3 个顶点 × 2')

    def test_colors_come_from_lattice(self):
        self.assertIn('(int)(night_lattice[y * NIGHT_GRID_VX + x] + 0.5f)', NIGHT_FN)
        self.assertNotIn('RGBA8(3,6,20,(int)night_dark_alpha(', NIGHT_FN,
                         '顶点色不能再各自现算，否则模糊白做')


class TestRadiiV279(unittest.TestCase):
    def test_plant_radii(self):
        self.assertIn('NIGHT_LIGHT_LANTERN ? 240.0f', NIGHT_FN)
        self.assertIn('NIGHT_LIGHT_CAT ? 168.0f : 190.0f', NIGHT_FN)
        for old in ('170.0f', '118.0f', '135.0f'):
            self.assertNotIn(old, NIGHT_FN, '旧半径 %s 应已被替换' % old)

    def test_sun_and_mote_radii(self):
        self.assertIn('s->x, s->y, 140.0f, 0.92f', NIGHT_FN)
        self.assertIn('b->x, b->y, 82.0f, 0.78f', NIGHT_FN)
        self.assertNotIn('s->x, s->y, 100.0f', NIGHT_FN)
        self.assertNotIn('b->x, b->y, 58.0f', NIGHT_FN)

    def test_light_sources_untouched(self):
        self.assertIn('battle_night_light_kind(TD_PLANTS[p->type - 1].saveName)', NIGHT_FN,
                      '这次只放大范围，没有增删光源种类')
        self.assertIn('if (s->used && !s->brain && !s->flying)', NIGHT_FN)
        self.assertIn('if (b->used && b->mote)', NIGHT_FN)

    def test_only_two_night_maps(self):
        self.assertIn('strcmp(level->map, "DaveFogBackyardNight")', NIGHT_FN)
        self.assertIn('strcmp(level->map, "DaveHighlandSnow")', NIGHT_FN)


class TestPcPathV279(unittest.TestCase):
    def test_pc_uses_blurred_lattice(self):
        i = NIGHT_FN.index('#else')
        seg = NIGHT_FN[i:]
        self.assertIn('night_lattice + y * NIGHT_GRID_VX + x', seg)
        self.assertIn('* 0.25f', seg, '四角均值')
        self.assertNotIn('night_dark_alpha(', seg, 'PC 也不能各自现算原始光强')


# ---------------------------------------------------------------- 复算


class TestRecomputeV279(unittest.TestCase):
    def test_dark_corner_still_dark(self):
        a = new_lattice(240.0)
        self.assertAlmostEqual(max(max(r) for r in a), 222.0, places=3,
                               msg='远离光源必须还是全黑 222')

    def test_light_centre_still_bright(self):
        a = new_lattice(240.0)
        self.assertLess(bilinear(a, NEW_GX, NEW_GY, 480.0, 300.0), 20.0,
                        '灯心仍要接近全亮，(1-d) 曲线下 power=0.96 → ≈9')

    def test_grid_step_shrinks(self):
        old = max_step(old_lattice(170.0), OLD_GX, OLD_GY)
        new = max_step(new_lattice(240.0), NEW_GX, NEW_GY)
        self.assertGreater(old, 50.0, '改前相邻格点落差 %.1f 级，就是网格的来源' % old)
        self.assertLess(new, 40.0, '改后应收到 40 级以内（实测 %.1f）' % new)
        self.assertLess(new, old * 0.7)

    def test_slope_jump_halves(self):
        old = max_slope_jump(old_lattice(170.0), OLD_GX, OLD_GY)
        new = max_slope_jump(new_lattice(240.0), NEW_GX, NEW_GY)
        self.assertGreater(old, 0.9)
        self.assertLess(new, old * 0.7, '折角强度要明显下降（%.3f → %.3f）' % (old, new))

    def test_visible_radius_grows_for_every_kind(self):
        """五类光源的「可见半径」都要涨到 1.7 倍以上。"""
        cases = [('路灯花', 170.0, 240.0), ('猫尾草', 118.0, 168.0),
                 ('火系', 135.0, 190.0), ('阳光', 100.0, 140.0),
                 ('萤火弹', 58.0, 82.0)]
        for name, r_old, r_new in cases:
            vo = visible_radius(old_lattice(r_old, 0.92), OLD_GX, OLD_GY)
            vn = visible_radius(new_lattice(r_new, 0.92), NEW_GX, NEW_GY)
            self.assertGreater(vn, vo * 1.7,
                               '%s 可见半径 %d → %d px，至少要 1.7 倍' % (name, vo, vn))

    def test_visible_radius_is_about_two_cells(self):
        r = visible_radius(new_lattice(240.0), NEW_GX, NEW_GY)
        cell = SW / 12.0                       # 12 列，一格 ≈ 72px（世界 80px）
        self.assertGreater(r / cell, 1.8, '路灯花要照亮约 2 格')
        self.assertLess(r / cell, 3.0, '再大就把整关点亮了')

    def test_far_field_untouched(self):
        """离所有光源 300px 之外，改动前后都应该是同一档最暗。"""
        for mode, gx, gy, passes, r in (('sq', OLD_GX, OLD_GY, 0, 170.0),
                                        ('smooth', NEW_GX, NEW_GY, 3, 240.0)):
            a = lattice(gx, gy, [(480.0, 300.0, r, 0.96)], mode, passes)
            self.assertAlmostEqual(bilinear(a, gx, gy, 20.0, 20.0), 222.0, places=3)


if __name__ == '__main__':
    unittest.main(verbosity=2)
