"""v198：屋顶关「豌豆炸弹弹幕」出膛点补斜坡偏移的回归。

维护者 2026-11-10 原话：
  「豌豆炸弹，在屋顶关上，只能往上爆炸，豌豆炸不到下面的方向。而且豌豆炸弹
    的豌豆和普通豌豆不知道为什么不一样，不会被地形挡住（这个地形指的是，
    如果你种在前三列，豌豆射出去之后，会被屋顶的高度挡住。但豌豆炸弹即便在
    第一列爆炸也不会挡住，这个不合理）。」
  「看高度……你斜着飞，如果你在第一列，理论斜飞出三格，也应该会被挡才对，
    因为上下方向是水平的，左右方向有一个高度。关键是起始位置的坡度和飞行
    位置的坡度。」

根因：`fire_volley()`（豌豆炸弹 / 狂野机枪 / 豌豆许愿池共用的出膛入口）
写的是 `cell_shot_y(r) - v->spawn_dy`，**漏了 `+ S(roof_dy_col(world, c))`**，
而普通豌豆 `fire_bullet_proj`、杨桃 `fire_starfruit_five`、投手 muzzle 都有。
屋顶第一列 `roof_dy = 90` 世界单位（≈82 屏幕像素），于是整条弹幕浮在坡面
之上：横向散弹永远不会 `b->y > gy`，向下的又提前坠到坡面以下被删。

锁四件事：
  1) 三个出膛入口（fire_volley / 兜底分支）都带该列的斜坡偏移；
  2) `fire_volley_at` 本身**不**再补一次（否则同一列会被加两遍）；
  3) 屋顶拦截判据仍是「弹丸 y > 行基准格底 + 该 x 处斜坡偏移」（几何正确，
     不需要为散弹另开豁免）；
  4) 按真实几何推演：第一列平射散弹飞 3 格内必被坡挡住、斜下比平射更早、
     斜上不会被挡 —— 与维护者「斜飞三格也该被挡」的口径一致。
"""
import re
import unittest

from pvztool.paths import ROOT

PLANTS_C = ROOT / 'native/src/battle/battle_plants.c'
BATTLE_C = ROOT / 'native/src/battle/battle.c'

# ---- 屋顶地图几何（battle_map.c 实测结论，改地图必须同步） ----------------
# 「屋顶 bg_roof 对不上 .tres 的 (260,70,80,82) … 取整体下移 37，
#   grid_x 260 / cell_w 80 / cell_h 82 全部保持不变」
ROOF_GRID_X = 260.0
ROOF_GRID_Y = 107.0
ROOF_CELL_W = 80.0
ROOF_CELL_H = 82.0
COLS = 9
# battle_internal.h：WORLD_SCALE = 544/600，PLANT_OFFSET = 50
WORLD_SCALE = 544.0 / 600.0
# battle_map.c：dy = 90 - 20*col（下限 0）
def ground_dy_col(col):
    return max(0.0, 90.0 - 20.0 * float(col))


def read(p):
    return p.read_text(encoding='utf-8')


def block(src, start, end='\n}'):
    i = src.find(start)
    assert i >= 0, '找不到锚点: ' + start[:60]
    j = src.find(end, i + len(start))
    assert j >= 0, '找不到块尾: ' + start[:60]
    return src[i:j + len(end)]


# ---- 与 battle_geometry.h 等价的世界坐标（全部用世界单位，不含屏幕缩放）----
def cell_bottom_w(row):
    return ROOF_GRID_Y + (row + 1) * ROOF_CELL_H - 6.0


def cell_shot_y_w(row):
    return cell_bottom_w(row) - ROOF_CELL_H * 0.42


def cell_cx_w(col):
    return ROOF_GRID_X + col * ROOF_CELL_W + ROOF_CELL_W * 0.5


def roof_dy_x(fc):
    """复刻 battle_geometry.h::roof_dy_x 的线性插值（参数直接是列号小数）。"""
    if fc <= 0.0:
        return ground_dy_col(0)
    c = int(fc)
    if c >= COLS - 1:
        return ground_dy_col(COLS - 1)
    t = fc - float(c)
    return ground_dy_col(c) + (ground_dy_col(c + 1) - ground_dy_col(c)) * t


def first_blocked_col(start_col, row, spawn_dy, deg, speed=600.0):
    """从 start_col 的格心按 deg 方向直飞，返回弹丸中心首次低于坡面时
    已经飞过的格数（float）。deg: 0=正右，正角=屏幕向下。

    屋顶面 y = 行基准格底 + 该 x 处的斜坡偏移 —— 坡度只在左右方向，
    同一列内高度恒定（维护者 2026-11-10：「高度随左右变，同列水平，
    豌豆是向右飞才会撞墙」）。因此 vx≈0 的纯上下弹不参与坡面判定。
    """
    import math
    a = math.radians(deg)
    vx = math.cos(a) * speed
    vy = math.sin(a) * speed
    if abs(vx) < 20.0:
        return float('inf')       # 同列无坡度，不撞坡
    x0 = cell_cx_w(start_col)
    bx = x0
    by = cell_shot_y_w(row) - spawn_dy + ground_dy_col(start_col)
    base = cell_bottom_w(row)
    # 1ms 一步，最多飞 8 格
    for _ in range(8000):
        bx += vx * 0.001
        by += vy * 0.001
        fc = (bx - ROOF_GRID_X) / ROOF_CELL_W
        if by > base + roof_dy_x(fc):
            return (bx - x0) / ROOF_CELL_W
    return float('inf')


class RoofVolleyLaunchSource(unittest.TestCase):
    """静态锁：出膛高度必须带发射列的斜坡偏移。"""

    def test_fire_volley_applies_roof_offset(self):
        s = read(PLANTS_C)
        b = block(s, 'static void fire_volley(BattlePlantsContext *ctx, int r, int c,')
        self.assertIn('+ S(roof_dy_col(ctx->world, c))', b,
                      'fire_volley 的出膛点必须加发射列的 roof_dy，'
                      '否则弹幕整体浮在屋顶坡面之上')
        self.assertIn('cell_shot_y(r) - v->spawn_dy', b)

    def test_fire_volley_at_does_not_double_apply(self):
        s = read(PLANTS_C)
        b = block(s, 'static void fire_volley_at(BattlePlantsContext *ctx, float bx, float by, int row,')
        self.assertNotIn('roof_dy', b,
                         'fire_volley_at 收的是算好的屏幕坐标，不能再补斜坡偏移')

    def test_explode_burst_fallback_has_roof_offset(self):
        s = read(PLANTS_C)
        b = block(s, 'static void apply_explode_burst(BattlePlantsContext *ctx, const PbExplode *ex,')
        self.assertIn('S(roof_dy_col(ctx->world, c))', b,
                      '兜底分支同样要带斜坡偏移，避免 pb_volley 缺项时又浮空')

    def test_other_launchers_already_have_it(self):
        """对照：普通豌豆 / 杨桃 / 投手炮口都有这一项（说明 fire_volley 是漏的）。"""
        s = read(PLANTS_C)
        self.assertIn('cell_shot_y(r) + S(roof_dy_col(ctx->world, c))', s)   # 普通豌豆
        self.assertIn('float by = cell_shot_y(r) + S(roof_dy_col(ctx->world, c));', s)  # 杨桃五向

    def test_roof_intercept_is_column_grounded(self):
        s = read(BATTLE_C)
        m = re.search(
            r'if \(g\.is_roof\) \{(.*?)\n\t\}', s, re.S)
        self.assertIsNotNone(m, '找不到屋顶拦截段')
        seg = m.group(1)
        self.assertIn('S(roof_dy_x(&g, b->x))', seg,
                      '拦截判据必须按弹丸所在 x 的斜坡高度，而不是一个固定基准')
        self.assertIn('if (b->y > gy) b->used = 0;', seg)
        self.assertIn('fabsf(b->vx) < S(20.0f)', seg,
                      '纯上下（同列）没有坡度，必须豁免；含水平分量的才按坡面判')
        self.assertNotIn('b->angle', seg,
                         '散弹不该按「是不是散弹」豁免 —— 斜飞含水平分量就会爬坡')

    def test_straight_down_ignores_slope(self):
        """同列水平：正下方飞的弹不会「爬坡」，不该被屋顶面吃掉。"""
        n = first_blocked_col(2, 2, spawn_dy=10.0, deg=90.0)
        self.assertEqual(n, float('inf'),
                         '正下方的散弹被坡面吃掉了；同列高度恒定，它只是往下走')

    def test_straight_up_ignores_slope(self):
        n = first_blocked_col(2, 2, spawn_dy=10.0, deg=-90.0)
        self.assertEqual(n, float('inf'))


class RoofVolleyGeometry(unittest.TestCase):
    """按真实几何推演弹幕到底能飞多远。"""

    def test_flat_shot_blocked_within_three_cells(self):
        n = first_blocked_col(0, 2, spawn_dy=10.0, deg=0.0)
        self.assertTrue(n < float('inf'), '第一列平射散弹居然一路飞出去，'
                                          '说明出膛点仍在坡面之上')
        self.assertLessEqual(n, 3.5, '第一列平射散弹飞超过 3 格才被挡，太远（%.2f 格）' % n)
        self.assertGreater(n, 1.0, '第一列平射散弹 1 格内就被挡，太近（%.2f 格）' % n)

    def test_flat_shot_matches_normal_pea_within_one_cell(self):
        bomb = first_blocked_col(0, 2, spawn_dy=10.0, deg=0.0)
        pea = first_blocked_col(0, 2, spawn_dy=0.0, deg=0.0)
        self.assertLessEqual(abs(bomb - pea), 1.0,
                             '豌豆炸弹（%.2f 格）与普通豌豆（%.2f 格）被挡位置差超过 1 格' % (bomb, pea))

    def test_downward_shot_blocked_earlier_than_flat(self):
        flat = first_blocked_col(0, 2, spawn_dy=10.0, deg=0.0)
        down = first_blocked_col(0, 2, spawn_dy=10.0, deg=+30.0)
        self.assertLess(down, flat,
                        '斜下 30° 含水平分量的同时还在下沉，必须比平射更早撞坡')

    def test_upward_shot_escapes_slope(self):
        up = first_blocked_col(0, 2, spawn_dy=10.0, deg=-30.0)
        self.assertEqual(up, float('inf'),
                         '斜上 30° 的散弹不该被坡挡住（它一直在离开坡面）')


if __name__ == '__main__':
    unittest.main()
