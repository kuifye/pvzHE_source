# -*- coding: utf-8 -*-
"""v256：阳光胆小菇长大伤害降回 20 + 胆小菇/阳光胆小菇接上胆小动画。

维护者原话（2026-11-13）：
  「把长大的阳光胆小菇攻击降回20点。还有把胆小菇和阳光胆小菇的胆小动画接上。」

本文件锁两件事：

1. **长大伤害 = 20**（`gameplay/plant_behavior_overrides.h` 的 TD_PLANT_GROW）。
   原作 TowerDefensePlantScaredySunShroom.cs 的 GowUp 把 projectileData.baseDamage
   从 20 抬到 40；v256 按维护者口径填回 20，等于「长成只换产量/体型、不加伤害」。

2. **胆小动画三段**（原作 ScaredComponent）：
      Scared(13 帧)   -> scared.down        一次性，PLANT_VISUAL_SCARED
      ScaredIdle(11帧) -> scared.scared_idle 循环，PLANT_STATE_SCAREDY_HIDE
      Grow(10 帧)     -> scared.grow        一次性，PLANT_VISUAL_SCARED_RISE
   页由 tools/bake_plant_state_clips.py 的 scaredy 组烘出，画布与同角色
   Idle 页逐像素一致（"idle-identical"），所以这里除了锁表，还要按 PNG 头
   核对「页高 == Idle 页高」「逐页帧数之和 == 表里声明的帧数」——画布一旦
   漂移，切状态时整株会缩放跳变，而单看 C 表是发现不了的。

所有断言都读源码/资源文件本身，不跑游戏、不依赖 Pillow。
"""
import re
import struct
import unittest

from pvztool.paths import ROOT

OVERRIDES_H = ROOT / 'native/src/gameplay/plant_behavior_overrides.h'
STATE_H     = ROOT / 'native/src/animation/plant_state_catalog.h'
SPRITE_H    = ROOT / 'native/src/animation/plant_sprite.h'
VISUAL_H    = ROOT / 'native/src/animation/plant_visual_action.h'
EXTRA_H     = ROOT / 'native/src/animation/plant_extra_actions.h'
PLANTS_C    = ROOT / 'native/src/battle/battle_plants.c'
RENDER_C    = ROOT / 'native/src/battle/battle_render.c'
SPRITE_C    = ROOT / 'native/src/animation/plant_sprite.c'
ASSETS      = ROOT / 'native/assets/game/plants_anim'

CHARS = ('ScaredyShroom', 'ScaredySunShroom')
PLANTS = ('PlantScaredyShroom', 'PlantScaredySunShroom')

# 画布不变量的真值来源：pck 里两株的 clips 帧数
CLIP_FRAMES = {'Scared': 13, 'ScaredIdle': 11, 'Grow': 10}


def read(path):
    return path.read_text(encoding='utf-8')


def png_size(path):
    """不依赖 Pillow：PNG 头里 IHDR 的宽高。"""
    data = path.read_bytes()[:33]
    assert data[:8] == b'\x89PNG\r\n\x1a\n', 'not a png: %s' % path
    return struct.unpack('>II', data[16:24])


def grow_row(src, plant):
    """取 TD_PLANT_GROW 里某一行的字段（grow_time / sun_after / dmg_after / hp_add / scale）。"""
    m = re.search(r'\{\s*"%s",\s*([0-9.]+)f,\s*(-?\d+),\s*([0-9.]+)f,'
                  r'\s*(-?\d+),\s*([0-9.]+)f,' % plant, src)
    assert m, 'TD_PLANT_GROW 里找不到 %s' % plant
    return {'grow_time': float(m.group(1)), 'sun_after': int(m.group(2)),
            'dmg_after': float(m.group(3)), 'hp_add': int(m.group(4)),
            'scale': float(m.group(5))}


def state_rows(src):
    """plant_state_catalog.h -> [(plant, state, path, frames, fps, loop)]"""
    rows = []
    for m in re.finditer(r'\{"(\w+)",\s*(\d+),\s*"([^"]+)",\s*(\d+),\s*([0-9.]+)f,\s*(\d+)\}',
                         src):
        rows.append((m.group(1), int(m.group(2)), m.group(3),
                     int(m.group(4)), float(m.group(5)), int(m.group(6))))
    return rows


def action_rows(src, plant):
    """plant_extra_actions.h 里某个植物的 (clip, kind, frames, event, fps) 列表。"""
    out = []
    for m in re.finditer(
            r'\{"%s",\s*"plants_anim/[^/]+/(\w+)\.png",\s*(PLANT_VISUAL_\w+),\s*'
            r'(\d+),\s*(\d+),\s*([0-9.]+)f\}' % plant, src):
        out.append((m.group(1), m.group(2), int(m.group(3)), int(m.group(4)),
                    float(m.group(5))))
    return out


class TestGrownDamageV256(unittest.TestCase):
    """长大的阳光胆小菇攻击降回 20。"""

    @classmethod
    def setUpClass(cls):
        cls.src = read(OVERRIDES_H)

    def test_grown_damage_back_to_20(self):
        row = grow_row(self.src, 'PlantScaredySunShroom')
        self.assertEqual(row['dmg_after'], 20.0,
                         '阳光胆小菇长成后的弹丸伤害应为 20（原作 GowUp 抬到了 40，v256 降回）')

    def test_other_grow_fields_untouched(self):
        row = grow_row(self.src, 'PlantScaredySunShroom')
        # 其余成长项保持原作/既有口径：产量 15->25、不加血、体型 1.25。
        # grow_time 这里**不再锁具体值**：并行实例 v257 按维护者要求把它从
        # 60s 调到 70s（同一批还改了 fireInterval），与本用例锁的「长大
        # 伤害 20」是两件事，别把别人的有意调整锁死成回归红灯。
        self.assertGreater(row['grow_time'], 0.0, '成长时间仍为正')
        self.assertEqual(row['sun_after'], 25, '成长后每颗阳光仍是 25')
        self.assertEqual(row['hp_add'], 0, '阳光胆小菇长成不加血')
        self.assertEqual(row['scale'], 1.25, '长成体型倍率仍走 ComponentSet Default(1.25)')

    def test_no_leftover_40_claim(self):
        # 表行本身不能再写着 40.0f 的 dmg_after；注释里提到「原作 40」是允许的
        row_text = re.search(r'\{\s*"PlantScaredySunShroom",[^}]*\}', self.src).group(0)
        self.assertNotIn('40.0f', row_text, '表行里不应再有 40.0f 的伤害覆盖')


class TestScaredyClipTablesV256(unittest.TestCase):
    """C 侧三张表：枚举、状态页、一次性动作。"""

    @classmethod
    def setUpClass(cls):
        cls.state = read(STATE_H)
        cls.sprite = read(SPRITE_H)
        cls.visual = read(VISUAL_H)
        cls.extra = read(EXTRA_H)

    def test_state_enum_declared(self):
        self.assertRegex(self.sprite, r'PLANT_STATE_SCAREDY_HIDE\s*=\s*7',
                         'plant_sprite.h 要有 PLANT_STATE_SCAREDY_HIDE = 7')

    def test_visual_kinds_declared(self):
        self.assertRegex(self.visual, r'PLANT_VISUAL_SCARED\s*=\s*\d+',
                         '缺少 PLANT_VISUAL_SCARED')
        self.assertRegex(self.visual, r'PLANT_VISUAL_SCARED_RISE\s*=\s*\d+',
                         '缺少 PLANT_VISUAL_SCARED_RISE')

    def test_state_rows_for_both_plants(self):
        rows = [r for r in state_rows(self.state) if r[1] == 7]
        self.assertEqual(len(rows), 2, '状态 7 应恰好两行（胆小菇 + 阳光胆小菇）')
        by_plant = {r[0]: r for r in rows}
        for plant, ch in zip(PLANTS, CHARS):
            self.assertIn(plant, by_plant, '%s 缺少 SCAREDY_HIDE 状态行' % plant)
            _, state, path, frames, fps, loop = by_plant[plant]
            self.assertEqual(path, 'plants_anim/%s/ScaredIdle.png' % ch,
                             '%s 的躲藏页应是 ScaredIdle.png' % plant)
            self.assertEqual(frames, CLIP_FRAMES['ScaredIdle'],
                             '%s 的 ScaredIdle 帧数应为 %d' % (plant, CLIP_FRAMES['ScaredIdle']))
            self.assertEqual(fps, 12.0, 'ScaredIdle 是 12fps 源帧率')
            self.assertEqual(loop, 1, 'ScaredIdle 必须 loop=1（趴下是长期状态）')

    def test_one_shot_actions_registered(self):
        for plant, ch in zip(PLANTS, CHARS):
            rows = {r[0]: r for r in action_rows(self.extra, plant)}
            self.assertIn('Scared', rows, '%s 缺少 Scared 过渡动作' % plant)
            self.assertIn('Grow', rows, '%s 缺少 Grow 起身动作' % plant)
            clip, kind, frames, event, fps = rows['Scared']
            self.assertEqual(kind, 'PLANT_VISUAL_SCARED')
            self.assertEqual(frames, CLIP_FRAMES['Scared'])
            self.assertEqual(fps, 12.0)
            self.assertEqual(event, 0, 'Scared 没有玩法事件')
            clip, kind, frames, event, fps = rows['Grow']
            self.assertEqual(kind, 'PLANT_VISUAL_SCARED_RISE',
                             'Grow 是「起身」，不能挂到别的 kind 上')
            self.assertEqual(frames, CLIP_FRAMES['Grow'])
            self.assertEqual(fps, 12.0)
            self.assertEqual(event, 0, 'Grow 没有玩法事件')


class TestScaredyAssetCanvasV256(unittest.TestCase):
    """烘焙页必须与同角色 Idle 页同画布 —— 否则切状态整株会缩放跳变。"""

    def test_pages_exist_and_match_idle_canvas(self):
        for ch in CHARS:
            idle0 = ASSETS / ch / 'Idle__part000.png'
            self.assertTrue(idle0.is_file(), '%s 没有正式 Idle 页' % ch)
            iw, ih = png_size(idle0)
            cell_w, cell_h = iw // 4, ih
            self.assertGreater(cell_w, 0)

            for clip, want_frames in CLIP_FRAMES.items():
                parts = sorted((ASSETS / ch).glob('%s__part*.png' % clip))
                self.assertTrue(parts, '%s 缺少 %s 页（先跑 bake_plant_state_clips.py）'
                                % (ch, clip))
                frames = 0
                for p in parts:
                    w, h = png_size(p)
                    self.assertEqual(h, cell_h,
                                     '%s/%s 页高 %d 与 Idle 页高 %d 不一致'
                                     % (ch, p.name, h, cell_h))
                    self.assertEqual(w % cell_w, 0,
                                     '%s/%s 宽度 %d 不是整帧宽 %d 的整数倍'
                                     % (ch, p.name, w, cell_w))
                    frames += w // cell_w
                self.assertEqual(frames, want_frames,
                                 '%s 的 %s 页共 %d 帧，表里声明 %d 帧'
                                 % (ch, clip, frames, want_frames))


class TestScaredyWiringV256(unittest.TestCase):
    """玩法/渲染接线：判定、门控、状态页选择。"""

    @classmethod
    def setUpClass(cls):
        cls.plants = read(PLANTS_C)
        cls.render = read(RENDER_C)
        cls.sprite_c = read(SPRITE_C)

    def test_range_matches_scare_shape(self):
        # scareShape = RectangleShape2D size(134,144) => 半宽 67 世界单位
        self.assertIn('S(67.0f)', self.plants,
                      '判定半宽应取 scareShape 的 134/2 = 67 世界单位')
        self.assertIn('SCAREDY_HALF_W_S', self.plants)

    def test_only_two_scaredy_plants(self):
        m = re.search(r'static int plant_is_scaredy\(int type\)\s*\{(.*?)\n\}',
                      self.plants, re.S)
        self.assertIsNotNone(m, '缺少 plant_is_scaredy()')
        body = m.group(1)
        self.assertIn('PlantScaredyShroom', body)
        self.assertIn('PlantScaredySunShroom', body)
        # 精灵胆小菇（Chapter10 那株）不在这套组件里，别顺手套上
        self.assertNotIn('PlantScaredyShroomElf', body)

    def test_fire_and_grow_gated_while_scared(self):
        self.assertRegex(self.plants, r'if \(!p->scared_state\) plant_update_grow\(',
                         '胆小期间必须跳过成长（原作停用 grow_up 组件）')
        self.assertRegex(self.plants, r'if \(!p->scared_state\) plant_update_shooting\(',
                         '胆小期间必须跳过开火（原作停用 fire 组件）')

    def test_state_machine_three_phases(self):
        m = re.search(r'(static void plant_update_scaredy\(.*?\n\})', self.plants, re.S)
        self.assertIsNotNone(m, '缺少 plant_update_scaredy()')
        body = m.group(1)
        self.assertIn('PLANT_VISUAL_SCARED', body, '趴下要起播 Scared')
        self.assertIn('PLANT_VISUAL_SCARED_RISE', body, '起身要起播 Grow')
        self.assertIn('p->scared_state = 2', body, '要有起身阶段')
        # 起身播完才真正解除
        self.assertIn('p->visual_action.kind == 0', body)

    def test_render_uses_hide_state(self):
        self.assertRegex(self.render,
                         r'p->scared_state != 0\s*&&\s*\n?\s*plant_state_duration\([^)]*'
                         r'PLANT_STATE_SCAREDY_HIDE',
                         'plant_render_state() 要在胆小期间选 PLANT_STATE_SCAREDY_HIDE')

    def test_prefetch_queues_transition_pages(self):
        self.assertIn('PLANT_VISUAL_SCARED_RISE', self.sprite_c,
                      'plant_sprite_prefetch 也要把 Scared/Grow 的分页排进加载队列')


if __name__ == '__main__':
    unittest.main()
