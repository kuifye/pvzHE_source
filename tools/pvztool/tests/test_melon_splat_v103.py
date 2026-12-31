#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""v103 西瓜碎裂特效回归。

背景
----
用户 2026-11-06：「西瓜似乎缺少碎裂特效，就是普通西瓜撞击普通僵尸时，
缺少一个特效。」

排查结论：特效**有**，但参数比原作弱一个量级。`draw_impacts()` 的最末
`else` 分支（西瓜 / 冰瓜 / 黄金西瓜）写的是：

    for (int j = 0; j < 5; ++j) {
        int k = (j + (int)(t * 3.0f)) % 9;
        float dx = (float)(j - 2) * S(12.0f) * t;
        float dy = S((float)((j % 2) * 12 - 24) * t + 38.0f * t * t);
        float scale = S(0.65f * (1.0f - t * 0.5f));
        ...offsets[k], 0, 36, 37, scale, scale
    }

5 颗、尺寸只有 0.65→0.33 倍（约原作的 1/3）、方向只有水平左右两组，
还越飞越小 —— 看起来就是一小撮绿点往地上掉。

原作参数（pck 内实测）
----------------------
`Asset/Config/Projectile/Melon/MelonDefault.tres`
    splatScene = res://Prefab/Particles/Splats/MelonpultSplats/MelonpultSplats.tscn
    splatAudio = "MelonImpact"

`MelonpultSplats.tscn`（GPUParticles2D）：
    amount = 12   lifetime = 0.3   one_shot = true   explosiveness = 1.0
    CanvasItemMaterial: particles_anim_h_frames = 9, v_frames = 1, loop = false
    ParticleProcessMaterial:
        emission_shape = SPHERE, emission_sphere_radius = 20
        spread = 180, initial_velocity = 148.44
        gravity = (0, 490, 0)
        scale_curve = (0,1)(1,1)            碎块全程不缩放
        alpha_curve = (0,1)(0.502,1)(1,0)   后半程线性淡出
        anim_offset_max = 1.0               每颗随机取 9 帧之一
`GoldMelonpultSplats.tscn` 只有 amount = 4，其余相同。
"""
import os
import re
import subprocess
import sys
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(ROOT, 'tools'))

HEADER = 'native/src/battle/battle_melon_splat.h'
RENDER = 'native/src/battle/battle_render.c'
RENDERER = 'native/src/rendering/render.c'
BATTLE = 'native/src/battle/battle.c'
INTERNAL = 'native/src/battle/battle_internal.h'
PROBE = os.path.join(ROOT, 'tools/host_probe/build/melon_splat_probe.exe')
PCK = os.path.join(ROOT,
                   'resources/hybrid_game/植物大战僵尸杂交版发布版0.30.0.Csharp.pck')


def read(rel):
    with open(os.path.join(ROOT, rel), encoding='utf-8') as f:
        return f.read()


def body_of(src, start, end):
    i = src.index(start)
    j = src.index(end, i)
    return src[i:j]


def const(header, name):
    m = re.search(r'#define\s+%s\s+([0-9.]+)f?' % name, header)
    assert m, name
    return float(m.group(1))


class MelonSplatConstants(unittest.TestCase):
    """头文件里的常量必须与 pck 里的 .tscn 逐项对齐。"""

    def setUp(self):
        self.h = read(HEADER)

    def test_amount_matches_scene(self):
        self.assertEqual(const(self.h, 'MELON_SPLAT_COUNT'), 12)
        self.assertEqual(const(self.h, 'MELON_SPLAT_COUNT_GOLD'), 4)

    def test_lifetime_and_motion(self):
        self.assertAlmostEqual(const(self.h, 'MELON_SPLAT_SEC'), 0.3)
        self.assertAlmostEqual(const(self.h, 'MELON_SPLAT_SPEED'), 148.44)
        self.assertAlmostEqual(const(self.h, 'MELON_SPLAT_GRAVITY'), 490.0)
        self.assertAlmostEqual(const(self.h, 'MELON_SPLAT_RADIUS'), 20.0)

    def test_texture_is_nine_frames(self):
        self.assertEqual(const(self.h, 'MELON_SPLAT_FRAMES'), 9)
        self.assertAlmostEqual(const(self.h, 'MELON_SPLAT_ART_W'), 37.1, places=1)

    def test_alpha_knee(self):
        self.assertAlmostEqual(const(self.h, 'MELON_SPLAT_ALPHA_KNEE'), 0.502, places=3)

    def test_alpha_curve_shape(self):
        # 与 demo 里 alpha_curve = (0,1)(0.502,1)(1,0) 一致
        h = self.h
        self.assertIn('if (t <= MELON_SPLAT_ALPHA_KNEE) return 255;', h)
        self.assertIn('if (t >= 1.0f) return 0;', h)
        self.assertIn('MELON_SPLAT_ALPHA_KNEE', h)

    def test_gold_branch(self):
        self.assertIn('return gold ? MELON_SPLAT_COUNT_GOLD : MELON_SPLAT_COUNT;', self.h)


class MelonSplatSourceShape(unittest.TestCase):
    """绘制分支必须换成粒子语义，旧的「5 颗 / 0.65 倍」不能残留。"""

    def setUp(self):
        self.src = read(RENDER)

    def test_render_uses_new_geometry(self):
        self.assertIn('melon_splat_count(v->kind == 3)', self.src)
        self.assertIn('melon_splat_offset(j, v->age, &ox, &oy)', self.src)
        self.assertIn('melon_splat_frame(j)', self.src)
        self.assertIn('melon_splat_alpha(v->age)', self.src)

    def test_old_parameters_gone(self):
        self.assertNotIn('S(0.65f * (1.0f - t * 0.5f))', self.src)
        self.assertNotIn('offsets[k], 0, 36, 37', self.src)
        # 手工 offsets 表已经不需要，函数里不该再有它
        self.assertNotIn('static const int offsets[]', self.src)

    def test_frame_width_computed_from_texture(self):
        """帧宽按 贴图宽/9 现算，不能写死 36 或 37。"""
        self.assertIn('(float)s->w / (float)MELON_SPLAT_FRAMES', self.src)

    def test_draws_with_alpha(self):
        """必须走 tint 接口，alpha_curve 才有地方生效。"""
        self.assertIn('vita2d_draw_texture_tint_part_scale', self.src)
        self.assertIn('RGBA8(255, 255, 255, a)', self.src)

    def test_header_included(self):
        self.assertIn('#include "battle_melon_splat.h"', self.src)

    def test_internal_header_included(self):
        """battle.c 通过 battle_internal.h 拿 MELON_SPLAT_SEC。"""
        self.assertIn('#include "battle_melon_splat.h"', read(INTERNAL))

    def test_textures_registered_as_nine_frames(self):
        r = read(RENDERER)
        for tex in ('MelonpultSplats.png', 'WinterMelonSplats.png',
                    'GoldMelonpultParticles.png'):
            m = re.search(re.escape(tex) + r'", (\d+) \}', r)
            self.assertIsNotNone(m, tex)
            self.assertEqual(int(m.group(1)), 9, tex)

    def test_impact_life_is_point_three(self):
        b = read(BATTLE)
        self.assertIn('MELON_SPLAT_SEC', b)
        seg = body_of(b, 'float life = (kind == 4)', 'for (int i = 0; i < IMPACT_POOL_MAX')
        self.assertIn('(kind >= 1 && kind <= 3) ? MELON_SPLAT_SEC', seg)


class MelonSplatSceneMatch(unittest.TestCase):
    """直接读 pck 里的 .tscn，和头文件常量对表 —— 防止以后改了参数没对齐。"""

    @classmethod
    def setUpClass(cls):
        if not os.path.exists(PCK):
            raise unittest.SkipTest('pck 不在本机')
        from pvztool.formats.pck_tool import Pck
        p = Pck(PCK)
        try:
            e = p.find('Prefab/Particles/Splats/MelonpultSplats/MelonpultSplats.tscn')
            cls.scene = p.read(e).decode('utf-8', 'replace') if e else ''
            e = p.find('Prefab/Particles/Splats/GoldMelonpultSplats/'
                       'GoldMelonpultSplats.tscn')
            cls.gold = p.read(e).decode('utf-8', 'replace') if e else ''
        finally:
            p.close()

    def test_scene_values(self):
        s = self.scene
        self.assertIn('amount = 12', s)
        self.assertIn('lifetime = 0.3', s)
        self.assertIn('explosiveness = 1.0', s)
        self.assertIn('particles_anim_h_frames = 9', s)
        self.assertIn('emission_sphere_radius = 20.0', s)
        self.assertIn('spread = 180.0', s)
        self.assertIn('initial_velocity_min = 148.44', s)
        self.assertIn('initial_velocity_max = 148.44', s)
        self.assertIn('gravity = Vector3(0, 490, 0)', s)
        # scale 曲线两端都是 1 —— 碎块不缩放
        self.assertIn('Vector2(0, 1), 0.0, 0.0, 0, 0, Vector2(1, 1)', s)

    def test_gold_amount(self):
        self.assertIn('amount = 4', self.gold)


class MelonSplatProbe(unittest.TestCase):
    """跑真函数：MSVC 编译 battle_melon_splat.h，验证几何与动画曲线。"""

    def setUp(self):
        if not os.path.exists(PROBE):
            self.skipTest('host 探针未编译：见 tools/host_probe/melon_splat_probe.c')

    def run_probe(self):
        out = subprocess.run([PROBE], capture_output=True, text=True,
                             errors='replace', timeout=60)
        self.assertEqual(out.returncode, 0, out.stdout + out.stderr)
        return out.stdout

    def test_probe_passes(self):
        self.assertIn('MELON_SPLAT_OK', self.run_probe())

    def test_particles_spread_over_full_circle(self):
        out = self.run_probe()
        m = re.search(r'angle min_gap=([0-9.]+) max_gap=([0-9.]+)', out)
        self.assertIsNotNone(m, out)
        # 12 颗铺满一圈：最小的两两夹角不能太小，最大空档要有半个圆以上
        self.assertGreater(float(m.group(1)), 0.25)
        self.assertGreater(float(m.group(2)), 2.5)

    def test_gravity_pulls_down(self):
        out = self.run_probe()
        m = re.search(r'dy_range=\[(-?[0-9.]+), (-?[0-9.]+)\]', out)
        self.assertIsNotNone(m, out)
        self.assertGreater(float(m.group(1)), -50.0)   # 最上方被重力抵消
        self.assertGreater(float(m.group(2)), 55.0)    # 最下方确实下坠

    def test_frame_variety(self):
        out = self.run_probe()
        m = re.search(r'distinct_frames=(\d+)', out)
        self.assertIsNotNone(m, out)
        self.assertGreaterEqual(int(m.group(1)), 5)


if __name__ == '__main__':
    unittest.main()
