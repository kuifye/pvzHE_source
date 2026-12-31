"""v225：巨人僵尸半血抛小鬼 —— 从「凭空冒出来」改成真演出。

维护者原话：「目前巨人僵尸投掷小鬼，小鬼不会真的被投出去」。

旧实现（v158 起）在 `battle_damage.c` 里，半血那一帧直接
`fx->spawn_imp(row, z->x - S(CELL_W), hypno)` —— 小鬼凭空出现在巨人身前
一格的地面上，既没有抬手动作也没有飞行轨迹，看起来就是这个 bug。

按原作 `TowerDefenseZombieGargantuarBase` 拆成三段：
  ① 半血 `DamagePointReach("ThrowImp")` 只 `impThrowFlag = true`
     → 这里等价成 `Zombie.throw_pending`
  ② `IdleProcessing`/`WalkProcessing` 调 `Fire()`：播 `Fire` 剪辑
     （就是原版 `anim_throw`，0.30.0 里改名的原因见 clips 表头注释）
  ③ 剪辑内第 25 帧的 `fire` 事件里 `SetImpFilter()` + `SpawnImp()`
     → 这里在第 25 帧生成 `ZombieImp` 并给它挂一段抛物线飞行

本测试锁的是「这三段没有被任何一侧的顺手改动合并回去」，以及几个必须钉住的
数值：事件帧 25、34 帧 @12fps、落点 3~5 格、抬手期间独占整帧。
"""
import re
import unittest
from pathlib import Path

from pvztool.paths import ROOT

SRC = ROOT / 'native/src'
DAMAGE_C = SRC / 'battle/battle_damage.c'
ZOMBIES_C = SRC / 'battle/battle_zombies.c'
INTERNAL_H = SRC / 'battle/battle_internal.h'
RENDER_C = SRC / 'battle/battle_render.c'
SPRITE_C = SRC / 'animation/zombie_sprite.c'
SPRITE_H = SRC / 'animation/zombie_sprite.h'
CLIPS_H = SRC / 'animation/zombie_garg_throw_clips.h'


def read(p):
    return Path(p).read_text(encoding='utf-8')


def fn_body(text, name):
    """切出函数体：跳过同名前置声明，只认「右括号后面跟 {」那一处。"""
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
            continue                      # 前置声明，继续找
        depth, open_at = 0, j
        for k in range(open_at, len(text)):
            if text[k] == '{':
                depth += 1
            elif text[k] == '}':
                depth -= 1
                if depth == 0:
                    return text[idx:k + 1]
        raise AssertionError(name + ' 的花括号没有配平')


def define_int(text, name):
    m = re.search(r'#define\s+%s\s+(-?\d+)\b' % name, text)
    assert m, '#define %s 不存在' % name
    return int(m.group(1))


def define_float(text, name):
    m = re.search(r'#define\s+%s\s+(-?[0-9.]+)f?\b' % name, text)
    assert m, '#define %s 不存在' % name
    return float(m.group(1))


class GargThrowV225(unittest.TestCase):

    # ---- ① 半血只挂 pending，绝不再直接生成小鬼 ------------------------
    def test_damage_only_flags_pending(self):
        body = fn_body(read(DAMAGE_C), 'damage_common')
        self.assertIn('TD_ZBF_IMPTHROW', body)
        self.assertIn('throw_pending = 1', body)
        # 旧行为的两条特征都必须消失：直接 spawn、以及当场置 imp_thrown
        self.assertNotIn('spawn_imp', body,
                         '半血那一帧不能在 damage 层直接生成小鬼')
        self.assertNotIn('imp_thrown = 1', body,
                         'imp_thrown 必须等到 Fire 剪辑第 25 帧才置位')

    def test_pending_is_single_shot(self):
        """pending 置位要带「还没抛过」的守卫，否则每帧受击都重新起演出。"""
        body = fn_body(read(DAMAGE_C), 'damage_common')
        self.assertIn('TD_ZBF_IMPTHROW', body, '半血判定读不到行为位')
        guard = '!z->imp_thrown && !z->throw_pending'
        self.assertEqual(body.count(guard), 1,
                         '半血判定必须带「还没抛过 / 还没排队」的守卫')

    # ---- 状态字段 ------------------------------------------------------
    def test_zombie_fields(self):
        text = read(INTERNAL_H)
        for field in ('throw_pending', 'throwing', 'throw_t',
                      'imp_fly', 'imp_fly_t', 'imp_fly_x0', 'imp_fly_x1',
                      'imp_fly_z', 'imp_fly_hi', 'imp_fly_dur'):
            self.assertRegex(text, r'\b%s\b' % field,
                             'Zombie 缺少 v225 字段 ' + field)

    # ---- ② 素材表：34 帧 / 12fps / 事件帧 25 ---------------------------
    def test_clip_table(self):
        text = read(CLIPS_H)
        rows = re.findall(
            r'\{\s*"(zombies/[^"]+_Fire\.png)"\s*,\s*(\d+)\s*,\s*([0-9.]+)f?\s*,\s*(\d+)\s*,\s*(\d+)\s*\}',
            text)
        self.assertEqual(len(rows), 4, '登记表应只有 4 条（基础 + 三个植物头）')
        for path, frames, fps, loop, event in rows:
            self.assertEqual(int(frames), 34, path + ' 帧数')
            self.assertAlmostEqual(float(fps), 12.0, places=3, msg=path + ' 帧率')
            self.assertEqual(int(loop), 0, path + ' 必须不循环')
            self.assertEqual(int(event), 25, path + ' 事件帧必须是 25')

    def test_state_outside_table(self):
        """ZS_GARG_THROW 必须落在 ZS_NSTATES 之外的「显示专用状态」区间。"""
        text = read(SPRITE_H)
        self.assertEqual(define_int(text, 'ZS_GARG_THROW'), 33)
        self.assertLess(define_int(text, 'ZS_NSTATES'), 33,
                        '显示专用状态号必须 >= ZS_NSTATES，不能占 zs_pick 的槽')

    def test_lookup_helper(self):
        text = read(SPRITE_C)
        body = fn_body(text, 'zombie_sprite_garg_throw_info')
        self.assertIn('zombie_garg_throw_clip', body)
        self.assertIn('ZSPR[type].folder', body)

    # ---- ③ 状态机：抬手 -> 事件帧抛出 -> 播完收手 ----------------------
    def test_state_machine(self):
        text = read(ZOMBIES_C)
        body = fn_body(text, 'zombie_try_garg_throw')
        self.assertIn('TD_ZBF_IMPTHROW', body)
        self.assertIn('zombie_sprite_garg_throw_info', body)
        # 事件帧按 frames/fps 换算成秒，不允许写死一个魔法数
        self.assertRegex(body, r'release_t\s*=.*event_frame.*/\s*fps')
        self.assertRegex(body, r'end_t\s*=.*frames.*/\s*fps')
        # 跨帧判定：只抛一次
        self.assertIn('!z->imp_thrown && prev < release_t', body)
        # 啃食期间不抬手（原作 Fire() 只在 Idle/Walk 里调）
        self.assertIn('if (z->eating) return 0;', body)

    def test_state_machine_is_exclusive_and_reachable(self):
        text = read(ZOMBIES_C)
        body = fn_body(text, 'zombie_update_one')
        call = 'if (zombie_try_garg_throw(ctx, z, dt)) return 0;'
        self.assertEqual(body.count(call), 1,
                         '投掷演出必须在 zombie_update_one 里独占整帧且只接一次')
        # 接在大蒜之后（演出期间不该再走换行），且在走路分支之前
        self.assertLess(body.index('zombie_try_garlic'),
                        body.index(call))

    def test_release_spawns_flying_imp(self):
        text = read(ZOMBIES_C)
        body = fn_body(text, 'zombie_garg_release_imp')
        self.assertIn('imp_thrown = 1', body)
        self.assertIn('ZombieImp', body)
        self.assertIn('imp_fly = 1', body)
        # 阵营继承母体
        self.assertIn('zombie_hypnotize', body)
        # 落点夹在草坪左缘以内，别扔进屋
        self.assertIn('floor_x', body)

    def test_landing_range(self):
        text = read(ZOMBIES_C)
        self.assertAlmostEqual(define_float(text, 'GARG_IMP_LAND_MIN'), 3.0)
        self.assertAlmostEqual(define_float(text, 'GARG_IMP_LAND_MAX'), 5.0)

    def test_flight_parabola(self):
        text = read(ZOMBIES_C)
        body = fn_body(text, 'zombie_update_one')
        # 位置推进 + 落地清标志
        self.assertIn('z->imp_fly_t += dt', body)
        self.assertIn('z->imp_fly = 0', body)
        self.assertIn('z->imp_fly_z = 0.0f', body)
        # 飞行中独占：不索敌、不啃、不自己挪步
        self.assertRegex(body, r'if\s*\(z->imp_fly\)\s*\{\s*z->anim \+=\s*dt;\s*z->eating = 0;\s*return 0;')

    # ---- 渲染三层 ------------------------------------------------------
    def test_render_state(self):
        body = fn_body(read(RENDER_C), 'zombie_render_state')
        self.assertIn('z->throwing', body)
        self.assertIn('zombie_sprite_garg_throw_info', body)

    def test_render_anim_time(self):
        body = fn_body(read(RENDER_C), 'zombie_anim_time')
        self.assertIn('ZS_GARG_THROW) return z->throw_t', body)

    def test_render_foot_lift(self):
        body = fn_body(read(RENDER_C), 'zombie_render_foot')
        self.assertIn('lift += S(z->imp_fly_z)', body,
                      '抛出的小鬼必须抬离地面，否则看着还在地上走')

    def test_draw_has_armor_layer(self):
        """巨人那条 Fire 是整帧条，黑头盔是独立 armor 层，必须一起画。"""
        body = fn_body(read(SPRITE_C), 'draw_garg_throw_state')
        self.assertIn('zs_armor_visible', body)
        self.assertIn('zs_armor_path', body)
        # 缺页时停在上一个已就绪的帧，而不是把巨人画没
        self.assertIn('PNG_PAGE_RESIDENT', body)
        self.assertIn('png_sprite_page_request_ex', body)

    def test_dispatch_branch(self):
        body = fn_body(read(SPRITE_C), 'int draw_zombie_sprite(')
        self.assertIn('st == ZS_GARG_THROW', body)

    # ---- 时序算术（意图留档：抬手 2.08s 才出手，整段 2.83s）-----------
    def test_timing_math(self):
        text = read(CLIPS_H)
        frames, fps, event = 34, 12.0, 25
        m = re.search(r'"(zombies/ZombieGargantuar/ZombieGargantuar_Fire\.png)"\s*,\s*'
                      r'(\d+)\s*,\s*([0-9.]+)f?\s*,\s*\d+\s*,\s*(\d+)', text)
        self.assertIsNotNone(m, '基础巨人的 Fire 条读不到')
        frames, fps, event = int(m.group(2)), float(m.group(3)), int(m.group(4))
        release = event / fps
        end = frames / fps
        self.assertAlmostEqual(release, 2.083, places=2)
        self.assertAlmostEqual(end, 2.833, places=2)
        self.assertLess(release, end, '事件帧必须落在条内')


if __name__ == '__main__':
    unittest.main()
