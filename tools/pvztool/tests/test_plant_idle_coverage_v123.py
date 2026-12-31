"""v123 植物待机动画登记回归（2026-11-07，维护者问「向日葵女王为什么是灰的」）。

现象与根因（三层，都可复现）：
  1) `Pin` 生产端：`PlantQueenSunFlower` 的 Animate 资源
     `Asset/Anime/Character/Plant/Gold/QueenSunFlower/QueenSunFlower.res`
     里 AnimeClips 只有 `anim_idle`（24 帧 / 12fps），烘焙页已经在
     `native/assets/game/plants_anim/QueenSunFlower/Idle__part000..005.png`；
  2) 但 `native/src/animation/plant_idle_catalog.h` 里没有它 —— 那批
     `work/gen-allplants-idle`（86 株）只写了批内 catalog，从没并进主表。
     于是 `plant_sprite_draw_ex()` 返回 0；
  3) 回退到 `battle_render.c` 的 `draw_plant_at(pd->ax, ...)`，而 TD_PLANTS
     里它的 ax/ay/aw/ah **全是 0**，`render.c:draw_plant_at()` 便画
     `RGBA8(235,235,235,210)` 的浅灰方块 —— 就是进游戏看到的「灰色、没动画」。

顺带一个会二次踩的坑：`plant_world_size_catalog.h` 是 183 株时代的产物
（TD_PLANTS 现在 354 行），没有尺寸行的植物会退回 canvas_h=70，把 128 高的
页面压成 70 —— 就算登记了 idle 也会明显偏小。所以两表必须一起补。

本文件锁的是「别再静默长出灰块」，不是锁死现状：缺口集合只允许**缩小**。
"""
import re
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / 'native' / 'src'
TD_PLANT_H = SRC / 'orig' / 'td_plant.h'
IDLE_H = SRC / 'animation' / 'plant_idle_catalog.h'
SIZE_H = SRC / 'animation' / 'plant_world_size_catalog.h'
RENDER_C = SRC / 'rendering' / 'render.c'
BATTLE_RENDER_C = SRC / 'battle' / 'battle_render.c'
PLANTS_ANIM = ROOT / 'native' / 'assets' / 'game' / 'plants_anim'

# 已经烘好 Idle 页、但还没并进主目录表的植物。
# 2026-11-07 v123 第四批：C 类 36 株已全部并表（含 27 株 Fire），基线清零。
# 这个集合只允许缩小；新增植物烘完页却没登记会在这里报错。
PENDING_IDLE_MERGE = frozenset()

# PeaShooterSingle 不在目录表里，但 plant_sprite.c 有硬编码兜底，不是灰块。
HARDCODED_IDLE = {'PlantPeaShooterSingle'}


def td_plant_names():
    text = TD_PLANT_H.read_text(encoding='utf-8')
    return set(re.findall(r'\{\s*"(Plant\w+)",\s*"[^"]*"', text))


def idle_entries():
    """name -> (path, frames, fps)；同表重复登记以首次为准（运行时也是首次命中）。"""
    text = IDLE_H.read_text(encoding='utf-8')
    out = {}
    for name, path, frames, fps in re.findall(
            r'\{\s*"(Plant\w+)",\s*"([^"]+)",\s*(\d+),\s*([\d.]+)f\s*\}', text):
        out.setdefault(name, (path, int(frames), float(fps)))
    return out


def size_rows():
    text = SIZE_H.read_text(encoding='utf-8')
    out = {}
    for name, wh, ch, pad, dx in re.findall(
            r'\{\s*"(Plant\w+)",\s*([\d.]+)f,\s*([\d.]+)f,\s*([\d.]+)f,\s*(-?[\d.]+)f\s*\}', text):
        out.setdefault(name, tuple(float(v) for v in (wh, ch, pad, dx)))
    return out


def png_size(path):
    """只读 IHDR，避免依赖 Pillow（本机 Windows 侧没装）。"""
    with open(path, 'rb') as f:
        head = f.read(24)
    assert head[:8] == b'\x89PNG\r\n\x1a\n', path
    return struct.unpack('>II', head[16:24])


class QueenSunflowerAnimation(unittest.TestCase):
    """向日葵女王：有待机、没攻击，且现在必须真的画出来。"""

    def test_idle_registered_as_24_frames_12fps(self):
        e = idle_entries().get('PlantQueenSunFlower')
        self.assertIsNotNone(e, 'PlantQueenSunFlower 必须登记进 plant_idle_catalog.h')
        path, frames, fps = e
        self.assertEqual(path, 'plants_anim/QueenSunFlower/Idle.png')
        # 数值不是手估：work/gen-allplants-idle/catalog.json 里该角色
        # frames=24 / fps=12.0 / cell=102x128，与页面 408x128（4 帧一页）一致。
        self.assertEqual(frames, 24)
        self.assertAlmostEqual(fps, 12.0, places=3)

    def test_idle_pages_are_baked(self):
        d = PLANTS_ANIM / 'QueenSunFlower'
        if not d.is_dir():
            self.skipTest('native/assets 未生成（本机没跑过 build.sh）')
        pages = sorted(d.glob('Idle__part*.png'))
        # 24 帧 / 每页 4 帧 = 6 页
        self.assertEqual(len(pages), 6, [p.name for p in pages])
        for p in pages:
            self.assertEqual(png_size(p), (408, 128), p.name)

    def test_world_size_row_matches_generator(self):
        row = size_rows().get('PlantQueenSunFlower')
        self.assertIsNotNone(row, 'PlantQueenSunFlower 必须有尺寸行，否则 canvas_h 退回 70')
        world_h, canvas_h, pad, dx = row
        # 数值来源：tools/gen_plant_world_size.py 对真实页面算出
        # cell 102x128、内容 y=20..113、invk=1.0 -> world_h 93 / canvas 128 / pad 15 / dx 1
        self.assertAlmostEqual(world_h, 93.0, places=2)
        self.assertAlmostEqual(canvas_h, 128.0, places=2)
        self.assertAlmostEqual(pad, 15.0, places=2)
        self.assertAlmostEqual(dx, 1.0, places=2)
        # canvas_h 必须大于 world_h（画布有底部留白），否则锚点会算错
        self.assertGreater(canvas_h, world_h)

    def test_source_has_no_attack_clip(self):
        """原作女王的 AnimClips 只有 anim_idle，没有 Fire/Attack 剪辑。

        所以「攻击动画」不是漏做，是资源里就没有：她靠 FireComponent 发
        FirePea x6（反编译 fireInterval=3.0 / fireNum=6），身体播的仍是 idle。
        """
        decompiled = ROOT / 'PVZ_Hybrid' / 'pvz_src_decompiled' / 'pvz_src'
        cs = decompiled / 'TowerDefensePlantQueenSunFlower.cs'
        if not cs.is_file():
            self.skipTest('反编译源码不在本机')
        text = cs.read_text(encoding='utf-8', errors='replace')
        self.assertIn('projectileName = "FirePea"', text)
        self.assertIn('fireNum = 6', text)
        # 动作表里不该凭空出现她的 Fire/Attack 行
        actions = (SRC / 'animation' / 'plant_action_catalog.h').read_text(encoding='utf-8')
        self.assertNotIn('PlantQueenSunFlower', actions)


class IdleCatalogCoverage(unittest.TestCase):
    """目录表与资产、尺寸表的一致性。"""

    def test_registered_entries_resolve_to_real_pages(self):
        if not PLANTS_ANIM.is_dir():
            self.skipTest('native/assets 未生成')
        broken = []
        for name, (path, _frames, _fps) in idle_entries().items():
            first = PLANTS_ANIM.parent / path.replace('.png', '__part000.png')
            if not first.is_file():
                broken.append((name, str(first.relative_to(PLANTS_ANIM.parent))))
        self.assertEqual(broken, [], '目录表指向了不存在的烘焙页')

    def test_no_new_baked_plant_is_left_unregistered(self):
        """烘了 Idle 页却没登记 = 进战斗是灰块。缺口只允许缩小。"""
        if not PLANTS_ANIM.is_dir():
            self.skipTest('native/assets 未生成')
        idle = idle_entries()
        gap = {n for n in td_plant_names()
               if n not in idle and n not in HARDCODED_IDLE
               and (PLANTS_ANIM / n[5:]).is_dir()}
        new_gap = sorted(gap - PENDING_IDLE_MERGE)
        self.assertEqual(new_gap, [],
                         '这些植物烘了待机页却没登记进 plant_idle_catalog.h，'
                         '进战斗会画成灰方块')

    def test_registered_plants_have_world_size_rows(self):
        """缺尺寸行会退回 canvas_h=70，把大画布页面压扁。v123 之后应为 0。"""
        idle, sizes = idle_entries(), size_rows()
        missing = sorted(n for n in idle if n not in sizes)
        self.assertEqual(missing, [],
                         '登记的待机植物缺尺寸行，会按 canvas_h=70 压扁：%s' % missing)


# v123 维护者 03:1x 定案采用 A+B 共 16 株（C 类 PlantStressShroom 保留旧值）。
# 数值 = tools/gen_plant_world_size.py 对真实页面算出的结果，逐值锁死：
# 谁重生成尺寸表时丢了这些行，三叶草系列就会重新被压扁成一半高。
SIZE_OVERRIDES_V123 = {
    # A 类：大画布被压扁（canvas 与页面高度严重不符）
    'PlantBlover':        (90.00, 119.00,  18.00,    9.50),
    'PlantCactusBlover':  (92.00, 325.00,  95.00,   18.00),
    'PlantCoffeeBlover':  (90.00, 325.00,  95.00,   18.50),
    'PlantSnowBlover':    (89.00, 440.00, 146.00,   25.00),
    'PlantGravebusterG':  (94.00, 145.00,  51.00,   -6.00),
    # B 类：canvas 不变或只差几个单位，锚点 / 偏移微调
    'PlantCobCannon':     (102.74, 306.00,  1.10,  -13.26),
    'PlantDoomTanglekelp': (68.00,  83.00,  15.00,   28.00),
    'PlantGraveMine':     (74.00,  75.00,   0.00,   -0.00),
    'PlantGravebuster':   (72.00,  75.00,   0.00,   -0.00),
    'PlantMagnetShroomIce': (70.00, 83.00,   3.00,    9.50),
    'PlantMagnetnut':     (108.00, 118.00,  0.00,    9.00),
    'PlantMagnetsShroom': (70.00,  83.00,   3.00,   11.00),
    'PlantTanglekelp':    (65.00,  83.00,  18.00,   28.00),
    'PlantBungiSquash':   (98.00,  113.00,  0.00,   -5.50),
    'PlantSquashCandy':   (78.00,  87.00,   0.00,   -3.00),
    'PlantPotatoSquash':  (61.00,  98.00,   2.00,   -0.00),
}

# A 类 5 株：canvas_h 必须等于首帧页面的真实像素高度（1 美术像素 = 1 世界单位）。
BLOVER_FAMILY = ('PlantBlover', 'PlantCactusBlover', 'PlantCoffeeBlover',
                 'PlantSnowBlover', 'PlantGravebusterG')


class WorldSizeOverridesV123(unittest.TestCase):
    """维护者 03:1x 选的 A+B 16 行必须真的落在表里。"""

    def test_all_sixteen_rows_match_decided_values(self):
        rows = size_rows()
        bad = []
        for name, want in SIZE_OVERRIDES_V123.items():
            got = rows.get(name)
            if got is None:
                bad.append((name, 'missing'))
                continue
            if any(abs(g - w) > 0.01 for g, w in zip(got, want)):
                bad.append((name, got, want))
        self.assertEqual(bad, [], 'v123 A+B 覆盖行被改动或丢失')

    def test_blover_canvas_equals_real_page_height(self):
        """旧值把 325/440 高的页面按 90/130 缩，正是「三叶草渲染错误」的根因。"""
        if not PLANTS_ANIM.is_dir():
            self.skipTest('native/assets 未生成')
        rows = size_rows()
        for name in BLOVER_FAMILY:
            pages = sorted((PLANTS_ANIM / name[5:]).glob('Idle__part000.png'))
            self.assertTrue(pages, name + ' 缺 Idle 首帧页')
            _w, page_h = png_size(pages[0])
            self.assertAlmostEqual(rows[name][1], float(page_h), delta=0.51,
                                   msg='%s 的 canvas_h 与页面高度不一致，会被压扁' % name)

    def test_stress_shroom_keeps_manual_value(self):
        """C 类不能采用：它没有 Idle 页，生成器只给默认 70。"""
        row = size_rows()['PlantStressShroom']
        self.assertAlmostEqual(row[1], 102.0, delta=0.01)
        self.assertFalse(list((PLANTS_ANIM / 'StressShroom').glob('Idle__part*.png'))
                         if (PLANTS_ANIM / 'StressShroom').is_dir() else [],
                         'StressShroom 若开始有 Idle 页，就不会再落默认 70，需重算')


# v123 第二批：12 株「多节点场景」（Head / Head1..3 / Back 子节点）。
# 它们的 source 帧数/fps 一直躺在 work/gen-allplants-multinode-v2/catalog.json 里，
# 缺的不是烘焙——bake_plant_multinode.py 早已按 layer 顺序 + follow 变换把子节点
# **合成到同一张页**了（CatGatlingPea 7 页 468x117 等都在正式源里），
# 缺的只是 plant_idle_catalog.h 的登记，于是进战斗照样是灰块。
MULTINODE_V123 = {
    # plant: (character, frames, fps)
    'PlantCatGatlingPea':     ('CatGatlingPea',     25, 12.0),
    'PlantPeaShooterMagic':   ('PeaShooterMagic',   25, 12.0),
    'PlantPiratePeater':      ('PiratePeater',      25, 12.0),
    'PlantStarPeater':        ('StarPeater',        25, 12.0),
    'PlantThreeHybirdPeater': ('ThreeHybirdPeater', 25, 12.0),
    'PlantThreePeaterU':      ('ThreePeaterU',      25, 12.0),
    'PlantPumpSled':          ('PumpSled',          21, 12.0),
    'PlantPumpkinBig':        ('PumpkinBig',        21, 12.0),
    'PlantPumpkinNut':        ('PumpkinNut',        21, 12.0),
    'PlantPumpkinPea':        ('PumpkinPea',        21, 12.0),
    'PlantPumpkinPult':       ('PumpkinPult',       21, 12.0),
    'PlantPumpkinRobot':      ('PumpkinRobot',      21, 12.0),
}

# 4 株源里有 Fire 片段；fps 已按组件 timeScale 折算（同 ThreePeater 口径，不叠加倍率）。
MULTINODE_FIRE_V123 = {
    # plant: (character, frames, event, fps)
    'PlantCatGatlingPea':   ('CatGatlingPea',   39, 10, 36.0),   # 12 * 3.0
    'PlantPeaShooterMagic': ('PeaShooterMagic', 25, 12, 24.0),   # 12 * 2.0
    'PlantPumpkinPea':      ('PumpkinPea',      25,  9, 24.0),   # 12 * 2.0
    'PlantPumpkinPult':     ('PumpkinPult',     38, 13, 36.0),   # 12 * 3.0
}


class MultiNodeIdleV123(unittest.TestCase):
    """12 株多节点植物：页面早烘好、子节点已合成，只欠登记。"""

    def test_all_twelve_registered_with_source_frames(self):
        idle = idle_entries()
        bad = []
        for name, (ch, frames, fps) in MULTINODE_V123.items():
            got = idle.get(name)
            if got is None:
                bad.append((name, 'missing'))
                continue
            path, f, r = got
            if path != 'plants_anim/%s/Idle.png' % ch:
                bad.append((name, 'path', path))
            if f != frames or abs(r - fps) > 0.01:
                bad.append((name, 'timing', (f, r), (frames, fps)))
        self.assertEqual(bad, [], '多节点植物待机登记缺失或被改动')

    def test_pages_match_frame_count(self):
        """页数 = ceil(帧/4)，且每页宽度 = 单帧宽 × 本页帧数。

        末页通常只有 1 帧（25 = 6×4+1），所以「所有页同宽」是错的断言；
        png_sprite_page_aligned 按总帧数推本页帧数（page_frames=min(4, 剩余)），
        宽度必须跟着这个数走，否则 count 与像素格会错位。
        """
        if not PLANTS_ANIM.is_dir():
            self.skipTest('native/assets 未生成')
        bad = []
        for name, (ch, frames, _fps) in MULTINODE_V123.items():
            pages = sorted((PLANTS_ANIM / ch).glob('Idle__part*.png'))
            want = (frames + 3) // 4
            if len(pages) != want:
                bad.append((ch, 'pages', len(pages), want))
                continue
            first_w, first_h = png_size(pages[0])
            cell_w = first_w // min(4, frames)
            for i, p in enumerate(pages):
                w, h = png_size(p)
                in_page = min(4, frames - i * 4)
                if h != first_h or w != cell_w * in_page:
                    bad.append((ch, p.name, (w, h), (cell_w * in_page, first_h)))
        self.assertEqual(bad, [], '多节点待机页尺寸/页数与帧数不符')

    def test_canvas_height_equals_page_height(self):
        """canvas_h 必须等于页高，否则整页被缩放（三叶草家族就是这么压扁的）。"""
        if not PLANTS_ANIM.is_dir():
            self.skipTest('native/assets 未生成')
        rows = size_rows()
        bad = []
        for name, (ch, _frames, _fps) in MULTINODE_V123.items():
            first = PLANTS_ANIM / ch / 'Idle__part000.png'
            if not first.is_file():
                bad.append((name, 'no page'))
                continue
            _w, page_h = png_size(first)
            row = rows.get(name)
            if row is None:
                bad.append((name, 'no size row'))
            elif abs(row[1] - page_h) > 0.51:
                bad.append((name, 'canvas_h', row[1], page_h))
        self.assertEqual(bad, [], '多节点植物画布高度与页面不一致')

    def test_fire_rows_use_source_frames_and_event(self):
        actions = (SRC / 'animation' / 'plant_action_catalog.h').read_text(encoding='utf-8')
        found = {}
        for name, path, kind, frames, event, fps in re.findall(
                r'\{\s*"(Plant\w+)",\s*"([^"]+)",\s*(PLANT_VISUAL_FIRE),\s*(\d+),\s*(\d+),\s*([\d.]+)f\s*\}',
                actions):
            found.setdefault(name, (path, int(frames), int(event), float(fps)))
        bad = []
        for name, (ch, frames, event, fps) in MULTINODE_FIRE_V123.items():
            got = found.get(name)
            if got is None:
                bad.append((name, 'missing'))
                continue
            path, f, ev, r = got
            if path != 'plants_anim/%s/Fire.png' % ch:
                bad.append((name, 'path', path))
            if (f, ev) != (frames, event) or abs(r - fps) > 0.01:
                bad.append((name, 'timing', (f, ev, r), (frames, event, fps)))
        self.assertEqual(bad, [], '多节点攻击片段与源不符')

    def test_baked_composite_is_not_drawn_as_split(self):
        """烘焙已把 Head/Back 合成进同一页：这些株不能再走前后双层分支。

        走 split 会让 plant_sprite.c 去找 `IdleBack.png`（多节点烘焙没产这个文件），
        拿不到就整株不画 —— 比灰块更糟（直接消失）。
        """
        sprite_c = (SRC / 'animation' / 'plant_sprite.c').read_text(encoding='utf-8')
        block = sprite_c[sprite_c.index('int plant_sprite_is_split'):]
        block = block[:block.index('return 0;')]
        for name in MULTINODE_V123:
            self.assertNotIn('"%s"' % name, block,
                             '%s 已由烘焙合成单页，不该进 split 名单' % name)
        if PLANTS_ANIM.is_dir():
            for name, (ch, _f, _r) in MULTINODE_V123.items():
                extra = list((PLANTS_ANIM / ch).glob('IdleBack__part*.png'))
                self.assertEqual(extra, [], ch + ' 出现了 IdleBack 页，说明烘焙口径变了')

    def test_pumpkin_pea_only_covers_itself(self):
        """豆荚壳是 SHIELD，但 plantCover 为空（mask=0）→ 只能叠自己。

        所以它不需要「前壳后壳夹住被罩植物」的分层绘制；合成单页即可。
        若哪天原作改成能保护别的植物，这条断言会失败，提醒重新烘双层。
        """
        meta = (SRC / 'orig' / 'td_plant_meta.h').read_text(encoding='utf-8')
        m = re.search(r'\{\s*"PlantPumpkinPea",\s*(0x[0-9A-Fa-f]+),\s*(0x[0-9A-Fa-f]+),', meta)
        self.assertIsNotNone(m, 'TD_PLANT_META 里找不到 PlantPumpkinPea')
        flags, mask = int(m.group(1), 16), int(m.group(2), 16)
        self.assertTrue(flags & 0x2, 'TD_AF_SHIELD 位丢了')
        self.assertEqual(mask, 0, 'PlantPumpkinPea 开始能覆盖别的植物了，需改回双层烘焙')


# v123 第三批：4 株「被 128px 上限压过」的多节点南瓜壳家族重烘还原。
# 源画布 196x79 / 187x84 / 140x66 / 165x135 被早期烘焙按 min(1,128/max) 整体缩过，
# 于是页宽只有 128、canvas_h 只有真实高度的 65%~91%（world_h 也跟着错）。
# 2026-11-07 04:0x 用 `bake_plant_multinode.py --target-scale 1.0` 重烘成
# 1 美术像素 = 1 像素，尺寸表由 tools/gen_plant_world_size.py 对新页实算（invk=1.0）。
# 这里逐值锁死：谁再跑一遍旧烘焙，这 4 行会立刻失败。
SUPERSAMPLE_REBAKE_V123 = {
    # plant: (character, cell_w, cell_h, world_h, canvas_h, dx)
    'PlantPumpSled':    ('PumpSled',    196,  79, 79.00,  79.00,  0.00),
    'PlantPumpkinBig':  ('PumpkinBig',  187,  84, 84.00,  84.00,  0.00),
    'PlantPumpkinPea':  ('PumpkinPea',  140,  66, 66.00,  66.00,  0.00),
    'PlantPumpkinPult': ('PumpkinPult', 165, 135, 88.00, 135.00, -5.50),
}


class SupersampleRebakeV123(unittest.TestCase):
    """4 株南瓜壳：页面已是源分辨率，尺寸行必须按新页重算且不再回退。"""

    def test_pages_are_one_art_pixel_per_pixel(self):
        if not PLANTS_ANIM.is_dir():
            self.skipTest('native/assets 未生成')
        bad = []
        for name, (ch, cw, chh, _wh, _cv, _dx) in SUPERSAMPLE_REBAKE_V123.items():
            pages = sorted((PLANTS_ANIM / ch).glob('Idle__part*.png'))
            if not pages:
                bad.append((ch, 'no idle pages'))
                continue
            w, h = png_size(pages[0])
            if (w, h) != (cw * 4, chh):
                bad.append((ch, 'cell', (w // 4, h), (cw, chh)))
            # 末页按 min(4, 剩余帧) 收窄，别再用「所有页同宽」判
            last_w, last_h = png_size(pages[-1])
            if last_h != chh or last_w % cw:
                bad.append((ch, 'last page', (last_w, last_h)))
        self.assertEqual(bad, [], '南瓜壳页面被压过：应为源分辨率（页宽 = 单帧宽 x 4）')

    def test_size_rows_come_from_rebaked_pages(self):
        rows = size_rows()
        bad = []
        for name, (ch, _cw, _ch, wh, cv, dx) in SUPERSAMPLE_REBAKE_V123.items():
            got = rows.get(name)
            if got is None:
                bad.append((name, 'missing'))
                continue
            world_h, canvas_h, pad, got_dx = got
            if abs(world_h - wh) > 0.01 or abs(canvas_h - cv) > 0.01:
                bad.append((name, 'wh/canvas', got, (wh, cv)))
            elif abs(pad) > 0.01 or abs(got_dx - dx) > 0.01:
                bad.append((name, 'pad/dx', got, (0.0, dx)))
        self.assertEqual(bad, [], '南瓜壳尺寸行与重烘后的页面不符（会被压扁/偏移）')


# C 类 36 株（v123 第四批）。数值全部来自 `work/c36-*-scale1/catalog.json`，
# 而那份 catalog 是 `bake_plant_batch` / `bake_plant_attacks` 从原作 .res 读出来的，
# 不是按页数硬猜。这里逐值锁定：idle 帧数/fps、Fire 帧数/事件帧/fps。
#   ch: (idle 帧, idle fps, (fire 帧, 事件帧, fire fps) 或 None)
C36_V123 = {
    'CabbageCob': (31, 12.0, (38, 11, 36.0)),
    'CabbagepultInside': (31, 12.0, (38, 12, 24.0)),
    'CaltropMelon': (21, 12.0, None),
    'CaltropSnow': (21, 12.0, None),
    'CaltropZ': (21, 12.0, None),
    'CatTailZ': (19, 12.0, (16, 9, 36.0)),
    'CattailMagic': (19, 12.0, (16, 10, 36.0)),
    'ChomperBlow': (25, 6.0, None),
    'ChomperMagic': (25, 12.0, None),
    'ChomperPot': (13, 12.0, None),
    'ChomperZ': (25, 12.0, None),
    'Diamondseed': (30, 12.0, (22, 9, 36.0)),
    'FumeSeaShroom': (17, 12.0, (30, 10, 12.0)),
    'FumeShroomMagic': (17, 12.0, (30, 10, 12.0)),
    'GWC': (19, 12.0, (16, 10, 24.0)),
    'GarCobCannon': (19, 11.0, (42, 24, 11.0)),
    'GatlingCabbage': (31, 12.0, (38, 12, 36.0)),
    'GoldCat': (37, 12.0, (16, 10, 36.0)),
    'GoldPea': (37, 12.0, (17, 9, 36.0)),
    'HWC': (28, 12.0, (19, 10, 24.0)),
    'PeaVase': (25, 12.0, (25, 12, 36.0)),
    'PeashooterZ': (21, 12.0, (25, 12, 36.0)),
    'PotatoCobCannon': (19, 12.0, (42, 24, 12.0)),
    'PotatoStar': (17, 12.0, (17, 10, 36.0)),
    'PumpkinWizard': (21, 12.0, None),
    'SWC': (35, 12.0, (38, 12, 24.0)),
    'ScaredyShroomElf': (16, 12.0, (15, 8, 36.0)),
    'SeaShroomMagic': (25, 12.0, (14, 7, 24.0)),
    'Sealeaf': (25, 12.0, (14, 7, 24.0)),
    'SnowManPea': (25, 12.0, (25, 12, 24.0)),
    'SpikeChomper': (25, 12.0, None),
    'SplitPeaCat': (25, 12.0, (25, 10, 36.0)),
    'StarCaltrop': (17, 12.0, (17, 10, 12.0)),
    'StarRobot': (17, 12.0, (17, 10, 12.0)),
    'TallnutSurf': (17, 12.0, (17, 9, 12.0)),
    'ThreeCornpult': (19, 12.0, (34, 11, 36.0)),
}

# 这些角色原本就带 Fire 以外的剪辑页（Attack / Bite / BiteEnd），
# 换 1:1 待机页时不能把它们删掉 —— 那才是真正的「静默丢素材」。
C36_EXTRA_CLIPS = {
    'CaltropMelon': 'Attack', 'CaltropSnow': 'Attack', 'CaltropZ': 'Attack',
    'ChomperBlow': 'BiteEnd', 'ChomperMagic': 'Bite', 'ChomperPot': 'Bite',
    'ChomperZ': 'Bite', 'PumpkinWizard': 'Attack', 'SpikeChomper': 'Bite',
    'PeashooterZ': 'HeadFire',
}


class BatchCFinalV123(unittest.TestCase):
    """C 类 36 株并表：登记 / 帧数 / 1:1 页面 / 不丢旧剪辑。"""

    def test_all_36_registered(self):
        idle = idle_entries()
        missing = [n for n in C36_V123 if 'Plant' + n not in idle]
        self.assertEqual(missing, [], 'C 类植物缺待机登记（进战斗是灰块）')

    def test_idle_frames_and_fps(self):
        idle = idle_entries()
        bad = []
        for ch, (frames, fps, _fire) in C36_V123.items():
            got = idle.get('Plant' + ch)
            if got is None:
                bad.append((ch, 'missing'))
                continue
            path, f, r = got
            if path != 'plants_anim/%s/Idle.png' % ch or f != frames or abs(r - fps) > 0.01:
                bad.append((ch, (path, f, r), (frames, fps)))
        self.assertEqual(bad, [], 'C 类待机帧数/fps 被改动')

    def test_pages_match_frame_count(self):
        if not PLANTS_ANIM.is_dir():
            self.skipTest('native/assets 未生成')
        bad = []
        for ch, (frames, _fps, _fire) in C36_V123.items():
            pages = sorted((PLANTS_ANIM / ch).glob('Idle__part*.png'))
            want = (frames + 3) // 4
            if len(pages) != want:
                bad.append((ch, 'pages', len(pages), want))
                continue
            first_w, first_h = png_size(pages[0])
            cell_w = first_w // 4
            for i, p in enumerate(pages):
                w, h = png_size(p)
                in_page = min(4, frames - i * 4)
                if h != first_h or w != cell_w * in_page:
                    bad.append((ch, p.name, (w, h), (cell_w * in_page, first_h)))
        self.assertEqual(bad, [], 'C 类待机页尺寸/页数与帧数不符')

    def test_fire_rows_use_catalog_values(self):
        actions = (SRC / 'animation' / 'plant_action_catalog.h').read_text(encoding='utf-8')
        found = {}
        for name, path, kind, frames, event, fps in re.findall(
                r'\{\s*"(Plant\w+)",\s*"([^"]+)",\s*(PLANT_VISUAL_\w+),\s*(\d+),\s*(\d+),\s*([\d.]+)f\s*\}',
                actions):
            found.setdefault((name, kind), (path, int(frames), int(event), float(fps)))
        bad = []
        for ch, (_frames, _fps, fire) in C36_V123.items():
            got = found.get(('Plant' + ch, 'PLANT_VISUAL_FIRE'))
            if fire is None:
                if got is not None:
                    bad.append((ch, '登记了不存在的 Fire', got))
                continue
            if got is None:
                bad.append((ch, '缺 Fire 登记'))
                continue
            path, f, ev, r = got
            frames, event, fps = fire
            if path != 'plants_anim/%s/Fire.png' % ch:
                bad.append((ch, 'path', path))
            if (f, ev) != (frames, event) or abs(r - fps) > 0.01:
                bad.append((ch, 'timing', (f, ev, r), (frames, event, fps)))
        self.assertEqual(bad, [], 'C 类攻击片段与源不符')

    def test_size_rows_are_one_pixel_per_pixel(self):
        """这 36 株的页面已 1:1，canvas_h 必须等于页高（否则整株被缩放）。"""
        if not PLANTS_ANIM.is_dir():
            self.skipTest('native/assets 未生成')
        rows = size_rows()
        bad = []
        for ch in C36_V123:
            first = PLANTS_ANIM / ch / 'Idle__part000.png'
            if not first.is_file():
                bad.append((ch, 'no page'))
                continue
            _w, page_h = png_size(first)
            row = rows.get('Plant' + ch)
            if row is None:
                bad.append((ch, 'no size row'))
            elif abs(row[1] - page_h) > 0.51:
                bad.append((ch, 'canvas_h', row[1], page_h))
            elif not (0 < row[0] <= row[1] + 0.01):
                bad.append((ch, 'world_h', row[0], row[1]))
        self.assertEqual(bad, [], 'C 类尺寸行与页面不一致')

    def test_extra_clips_are_not_dropped(self):
        if not PLANTS_ANIM.is_dir():
            self.skipTest('native/assets 未生成')
        lost = [ch for ch, clip in C36_EXTRA_CLIPS.items()
                if not list((PLANTS_ANIM / ch).glob(clip + '__part*.png'))]
        self.assertEqual(lost, [], '换 1:1 页面时把旧剪辑页删掉了')

    def test_batch_is_declared_in_source_registry(self):
        """来源必须登记进 tools/plants_anim_sources.json，否则重建时又变「计划外」。"""
        data = (ROOT / 'tools' / 'plants_anim_sources.json').read_text(encoding='utf-8')
        self.assertIn('work/c36-attack-scale1/plants_anim', data)
        self.assertIn('work/c36-idle-scale1/plants_anim', data)


class GrayFallbackContract(unittest.TestCase):
    """把「为什么是灰的」这条链路钉在源码里，避免文档与实现脱节。"""

    def test_render_falls_back_to_gray_rect(self):
        text = RENDER_C.read_text(encoding='utf-8')
        self.assertIn('RGBA8(235, 235, 235, 210)', text)

    def test_battle_render_falls_back_to_card_atlas(self):
        text = BATTLE_RENDER_C.read_text(encoding='utf-8')
        self.assertIn('plant_sprite_draw_ex(pd->saveName', text)
        self.assertIn('draw_plant_at(pd->ax, pd->ay, pd->aw, pd->ah', text)


if __name__ == '__main__':
    unittest.main()
