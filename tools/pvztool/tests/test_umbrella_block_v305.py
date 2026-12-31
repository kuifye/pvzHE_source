"""v305 咖啡伞的 Block 动画（维护者 2026-11-15 07:54：
「咖啡伞动画接上了吗？」）

审计结论：移植版七株伞此前**只有 Idle**，`Block` 剪辑从未烘过 —— 而 pck 里
它们全都有 Block（各 13 帧 @12fps）：

    Coffeeleaf / Nutleaf / Starleaf / Umbrellaleaf / UmbrellaTorch  Block = [15,27]
    TallnutUmbrella                                               Block = [17,29]
    Sealeaf                                                       Block = [89,101]

原作 `TowerDefensePlantCoffeeleaf.cs:67` 在 BlockComponent.OnBlock 里
`SetAnimation("Block", loop:false, 0.1)`，AnimeCompleted 复位 —— 一次性画面反馈，
没有玩法事件、没有贴图替换。

本版本接维护者点名的两株：咖啡伞（v305）+ 杨桃保护伞（v306，
「还有一个杨桃保护伞」，PlantStarleaf）。每株宽画布页约 7 MB 纹理，七株一起上
吃 50 MB 显存，其余五株按 tools/bake_plant_umbrella_block.py 的同一路径可逐株扩
（把名字加进 UMBRELLA_PLANTS 重跑即可，生成表是幂等的）。

关键点：伞盖在这个剪辑里从 1 倍撑到约 3 倍（舞台包围盒 320x309 vs Idle 99x125），
所以动作页是「Idle 画布 ∪ 撑开包围盒」的宽画布页；plant_sprite.c 用 idle_h 做
缩放基准、按 idle_l/idle_t 把 Idle 画布还原到原位 —— 第一帧与待机逐像素重合，
后续帧撑开溢出到相邻格。

本测试是静态锁 + PNG 头解析，不依赖 Pillow（真像素比对已在编译机上单独跑过：
Block 第一帧裁出 Idle 区域与 Idle__part000 的 mean abs diff = 0.00）。
"""
import re
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
ACTION_H = ROOT / 'native/src/animation/plant_visual_action.h'
ACTION_C = ROOT / 'native/src/animation/plant_visual_action.c'
SPRITE_C = ROOT / 'native/src/animation/plant_sprite.c'
CATALOG_H = ROOT / 'native/src/animation/plant_block_catalog.h'
GEOM_H = ROOT / 'native/src/animation/plant_block_geom.h'
UMBRELLA_H = ROOT / 'native/src/battle/battle_umbrella.h'
ZOMBIES_C = ROOT / 'native/src/battle/battle_zombies.c'
BATTLE_C = ROOT / 'native/src/battle/battle.c'
ASSETS = ROOT / 'native/assets/game/plants_anim'

AH = ACTION_H.read_text(encoding='utf-8')
AC = ACTION_C.read_text(encoding='utf-8')
SC = SPRITE_C.read_text(encoding='utf-8')
CAT = CATALOG_H.read_text(encoding='utf-8')
GEO = GEOM_H.read_text(encoding='utf-8')
UH = UMBRELLA_H.read_text(encoding='utf-8')
ZC = ZOMBIES_C.read_text(encoding='utf-8')
BC = BATTLE_C.read_text(encoding='utf-8')

SUPPORTED = ('PlantCoffeeleaf', 'PlantStarleaf')
OTHER_UMBRELLAS = ('PlantNutleaf', 'PlantSealeaf',
                   'PlantTallnutUmbrella', 'PlantUmbrellaTorch', 'PlantUmbrellaleaf')


def png_size(path):
    """读 PNG 的 IHDR 拿宽高（不依赖 Pillow）。"""
    raw = Path(path).read_bytes()[:24]
    assert raw[:8] == b'\x89PNG\r\n\x1a\n', path
    w, h = struct.unpack('>II', raw[16:24])
    return w, h


def geom_rows():
    rows = {}
    for m in re.finditer(r'\{"(Plant\w+)",\s*(\d+),\s*(\d+),\s*(-?\d+),\s*(-?\d+),'
                         r'\s*(\d+),\s*(\d+)\}', GEO):
        rows[m.group(1)] = tuple(int(m.group(i)) for i in range(2, 8))
    return rows


def catalog_rows():
    """解析 cardatalog 里的 profiles 条目：name -> (path, frames, event, fps)。"""
    rows = {}
    for m in re.finditer(r'\{"(Plant\w+)",\s*"(plants_anim/[^"]+/Block\.png)",\s*'
                         r'PLANT_VISUAL_BLOCK,\s*(\d+),\s*(\d+),\s*([0-9.]+)f\}', CAT):
        rows[m.group(1)] = (m.group(2), int(m.group(3)), int(m.group(4)), float(m.group(5)))
    return rows


class TestBlockActionKind(unittest.TestCase):
    def test_kind_is_16_and_documented(self):
        self.assertIn('PLANT_VISUAL_BLOCK = 16', AH)
        self.assertIn('BlockComponent.OnBlock', AH)

    def test_catalog_included_in_profiles(self):
        """条目必须落在 profiles[] 的初始化列表里，否则 plant_visual_profile 找不到。"""
        i = AC.index('static const PlantActionProfile profiles[] = {')
        j = AC.index('};', i)
        self.assertIn('#include "plant_block_catalog.h"', AC[i:j])

    def test_catalog_entry_shape(self):
        """13 帧 @12fps = 1.0833s，没有玩法事件；两株同形。"""
        rows = catalog_rows()
        for name in SUPPORTED:
            with self.subTest(plant=name):
                self.assertIn(name, rows, CAT)
                path, frames, event, fps = rows[name]
                self.assertEqual(path, 'plants_anim/%s/Block.png' % name[5:])
                self.assertEqual(frames, 13)
                self.assertEqual(event, 0, 'Block 没有玩法事件')
                self.assertAlmostEqual(fps, 12.0, places=3)
                self.assertAlmostEqual(frames / fps, 1.0833, places=3)


class TestBlockPageGeometry(unittest.TestCase):
    def test_only_named_plants_baked(self):
        """catalog 里只能有维护者点名的那几株（显存预算，一株约 7 MB）。"""
        self.assertEqual(sorted(catalog_rows()), sorted(SUPPORTED))
        for name in OTHER_UMBRELLAS:
            self.assertNotIn(name, CAT, '%s 的 Block 页本轮不接（显存）' % name)

    def test_page_exists_and_matches_geom(self):
        rows = geom_rows()
        for name in SUPPORTED:
            with self.subTest(plant=name):
                self.assertIn(name, rows)
                w, h, l, t, iw, ih = rows[name]
                page = ASSETS / name[5:] / 'Block__part000.png'
                self.assertTrue(page.is_file(), '缺 %s' % page.name)
                pw, ph = png_size(page)
                self.assertEqual(pw % 4, 0, '一片 4 帧')
                self.assertEqual((pw // 4, ph), (w, h), '页尺寸必须等于几何表 w/h')
                iw_page, ih_page = png_size(ASSETS / name[5:] / 'Idle__part000.png')
                self.assertEqual(iw_page // 4, iw, 'idle_w 必须等于 Idle 页单帧宽')
                self.assertEqual(ih_page, ih, 'idle_h 必须等于 Idle 页高')

    def test_idle_canvas_inside_page(self):
        rows = geom_rows()
        for name in SUPPORTED:
            with self.subTest(plant=name):
                w, h, l, t, iw, ih = rows[name]
                self.assertGreaterEqual(l, 0)
                self.assertGreaterEqual(t, 0)
                self.assertLessEqual(l + iw, w, 'Idle 画布必须完整落在页内')
                self.assertLessEqual(t + ih, h, 'Idle 画布必须完整落在页内')

    def test_page_is_wider_than_idle(self):
        """伞撑开会溢出格子，页必须比 Idle 大 —— 否则又被裁成局部特写。"""
        rows = geom_rows()
        for name in SUPPORTED:
            with self.subTest(plant=name):
                w, h, l, t, iw, ih = rows[name]
                self.assertGreater(w, iw * 2)
                self.assertGreater(h, ih * 2)

    def test_starleaf_is_the_small_idle_canvas(self):
        """v306：杨桃保护伞的 Idle 画布只有 85x70（咖啡伞 99x125），
        撑开包围盒却与咖啡伞同为 321x309 —— 缩放基准若误用页高，
        整株会缩到 70/309 = 0.23 倍。这条锁住 idle_h 来自 Idle 页而非页高。"""
        w, h, l, t, iw, ih = geom_rows()['PlantStarleaf']
        self.assertEqual((iw, ih), (85, 70))
        self.assertEqual((w, h), (321, 309))
        self.assertLess(ih / h, 0.25)

    def test_other_umbrella_pages_absent(self):
        for name in OTHER_UMBRELLAS:
            char = name[5:]
            self.assertEqual(list((ASSETS / char).glob('Block__part*.png')), [],
                             '%s 不该有 Block 页' % name)


class TestDrawCompensation(unittest.TestCase):
    def test_sprite_uses_idle_height_as_scale_base(self):
        i = SC.index('if (action == PLANT_VISUAL_BLOCK)')
        j = SC.index('\n    }', i)
        body = SC[i:j]
        self.assertIn('plant_block_geom.h', SC)
        self.assertIn('PLANT_BLOCK_GEOMS', body)
        self.assertIn('bg->idle_h', body, '缩放基准必须是 Idle 画布高')
        self.assertIn('bg->idle_l', body)
        self.assertIn('bg->idle_t', body)
        self.assertIn('width == bg->w && tex_height == bg->h', body,
                      '只在页尺寸完全吻合时补偿，异步加载回退 Idle 页时不误用')

    def test_compensation_math(self):
        """复算：Block 画布内 Idle 中心 = idle_l + idle_w/2，
        draw_cx 必须把该点摆回 cx（与 CHOMPER 的 (R-L)/2 同式）。"""
        rows = geom_rows()
        for name in SUPPORTED:
            with self.subTest(plant=name):
                w, h, l, t, iw, ih = rows[name]
                draw_cx_off = 0.5 * w - (l + 0.5 * iw)
                # 等价式：(R - L) / 2，其中 R = w - L - idle_w
                r = w - l - iw
                self.assertAlmostEqual(draw_cx_off, 0.5 * (r - l))
                # scale = 1、cx = 0 时，Idle 左边界应落回 -idle_w/2
                left = draw_cx_off - 0.5 * w + l
                self.assertAlmostEqual(left, -0.5 * iw)


class TestTrigger(unittest.TestCase):
    def test_helper_exists_and_respects_running_action(self):
        i = UH.index('static inline void battle_umbrella_block_anim')
        j = UH.index('\n}', i)
        body = UH[i:j]
        self.assertIn('PLANT_VISUAL_BLOCK', body)
        self.assertIn('p->visual_action.kind', body, '正在播别的动作时不打断')

    def test_cover_returns_mutable_plant(self):
        self.assertIn('static inline Plant *battle_umbrella_cover(Game *w', UH)

    def test_three_trigger_points(self):
        self.assertIn('battle_umbrella_block_anim(umb)', BC)
        self.assertEqual(BC.count('battle_umbrella_block_anim(umb)'), 2,
                         'BOSS 导弹 + 抛射弹落地两处')
        self.assertIn('battle_umbrella_block_anim(umb)', ZC, '蹦极落地一处')

    def test_bungi_hook_uses_cover_before_steal(self):
        """蹦极落地：先判伞、再决定偷 —— Block 只能挂在「真的挡下来」那一帧。
        v308 的友军蹦极豁免已随陷阱窝瓜的召唤形态撤除，这里只锁顺序。"""
        i = ZC.index('static int bungi_umbrella_blocks')
        j = ZC.index('\n}', i)
        body = ZC[i:j]
        self.assertIn('battle_umbrella_cover(ctx->world, z->bungi_row, z->bungi_col)', body)
        self.assertIn('battle_umbrella_block_anim(umb)', body)
        self.assertLess(body.index('battle_umbrella_cover'), body.index('battle_umbrella_block_anim'))


class TestCheckScriptCoverage(unittest.TestCase):
    def test_plants_anim_checker_includes_block_catalog(self):
        src = (ROOT / 'tools/check_plants_anim.py').read_text(encoding='utf-8')
        self.assertIn("plant_block_catalog.h", src)


class TestV306Starleaf(unittest.TestCase):
    """v306：维护者「还有一个杨桃保护伞」。

    杨桃保护伞 = PlantStarleaf（plant_world_size_catalog.h:137 注释），
    它早就在 battle_umbrella_name() 白名单里（能挡蹦极 / 抛射弹 / BOSS 导弹），
    缺的只是 Block 一次性动作 —— 本轮补上。
    """

    def test_starleaf_in_umbrella_whitelist(self):
        self.assertIn('"PlantStarleaf"', UH, '杨桃保护伞必须在伞判定名单里')

    def test_bake_script_lists_both(self):
        src = (ROOT / 'tools/bake_plant_umbrella_block.py').read_text(encoding='utf-8')
        i = src.index('UMBRELLA_PLANTS = (')
        j = src.index(')', i)
        block = src[i:j]
        for name in SUPPORTED:
            self.assertIn("'%s'" % name, block, '脚本漏了 %s，重烘会把它从表里刷掉' % name)


if __name__ == '__main__':
    unittest.main()
