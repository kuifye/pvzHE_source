"""v313 碾压 / 砸击残影改用「当前帧动画」而不是图集立绘（维护者 2026-11-15：
「不行，不能是立绘，应该改成当前帧动画。直接被压扁就行，也不要加颜色遮罩」）

改动前（v88 ~ v312）：`draw_squashes()` 拿 `pdef(type)->ax/ay/aw/ah` 画
`plants_atlas.png` 里那一格**静态立绘**，再乘一层 (150,130,110) 暗土色 ——
压扁的饼和植物死前的样子完全是两张画，颜色也不对。

改动后：死亡那一刻把「正在播的那一帧」的绘制参数整份抓成 `PlantSquashSnap`
（三条时钟 + 状态 + 一次性动作 + 朝向 + 脚底锚点），由
`plant_sprite_draw_squashed()` 用同一页、同一帧重画，只把纵向缩到 0.22、
横向保持原宽，底边钉在原地；不加任何染色，白色 alpha 只负责 0.9 秒淡出。

三条硬约束（本测试锁定）：
  1. 抓帧必须早于 `plant_destroy()` —— used 归零后槽位是空的；
  2. 绘制不许再碰图集 / 不许再乘颜色；
  3. 压扁只压纵向、横向 1.0、底边不动（top 下移 content*(1-sy)）。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
INTERNAL_H = ROOT / 'native/src/battle/battle_internal.h'
RENDER_H = ROOT / 'native/src/battle/battle_render.h'
RENDER_C = ROOT / 'native/src/battle/battle_render.c'
ZOMBIES_C = ROOT / 'native/src/battle/battle_zombies.c'
LIFE_C = ROOT / 'native/src/battle/battle_plant_life.c'
SPRITE_H = ROOT / 'native/src/animation/plant_sprite.h'
SPRITE_C = ROOT / 'native/src/animation/plant_sprite.c'


def read(p):
    return p.read_text(encoding='utf-8')


def fn(src, sig):
    """取函数体：从签名那一行起，到第一个顶层 '\n}' 为止。"""
    i = src.index(sig)
    j = src.index('\n}', i)
    return src[i:j + 2]


class TestSnapStruct(unittest.TestCase):
    """快照字段 = draw_plant_layer() 需要的一整份输入。"""

    def setUp(self):
        self.src = read(INTERNAL_H)

    def test_snap_declared(self):
        self.assertIn('typedef struct {\n    float x, fy, h;\n    float time, '
                      'state_time, action_time;\n    int   state, action, gray, facing;\n} '
                      'PlantSquashSnap;', self.src)

    def test_squash_visual_embeds_snap(self):
        body = self.src[self.src.index('typedef struct {\n    float x;'):
                        self.src.index('} SquashVisual;')]
        self.assertIn('PlantSquashSnap snap;', body, 'SquashVisual 必须带整份快照')
        self.assertIn('float h;', body, 'h 仍是池位占用标记（battle.c 按它老化回收）')

    def test_smash_husk_embeds_snap(self):
        i = self.src.index('#define SMASH_HUSK_MAX 8')
        self.assertIn('typedef struct { int type, row, col; PlantSquashSnap snap; } SmashHusk;',
                      self.src[i:])

    def test_charmed_documented_as_retired(self):
        """旧版紫红染色位保留但不用 —— 维护者明确说不要颜色遮罩。"""
        body = self.src[self.src.index('typedef struct {\n    float x;'):
                        self.src.index('} SquashVisual;')]
        self.assertIn('v313 起植物不再染色', body)


class TestCapture(unittest.TestCase):
    """抓帧读的是「与活体绘制同源」的那几个量。"""

    def setUp(self):
        self.body = fn(read(RENDER_C),
                       'void battle_squash_capture(const Game *world, const Plant *p, '
                       'PlantSquashSnap *out) {')

    def test_uses_live_pose_and_state(self):
        self.assertIn('plant_visual_pose(world, p, r, c, -1, &px, &fy, &ph, &vh);', self.body)
        self.assertIn('plant_render_state(world, p, r, c, slot, &state, &state_time);', self.body)

    def test_same_minus_five_offsets(self):
        """draw_plant_visual() 里 fy -= S(5.0f)；少这一行饼会浮起 5 像素。"""
        self.assertIn('fy -= S(5.0f);', self.body)

    def test_copies_all_live_fields(self):
        for frag in ('out->time = p->visual_time;',
                     'out->action = action; out->action_time = action_time;',
                     'out->gray = p->imitater_gray; out->facing = p->facing_left;'):
            self.assertIn(frag, self.body)
        self.assertIn('int action = p->visual_action.kind;', self.body)
        self.assertIn('float action_time = p->visual_action.elapsed;', self.body)

    def test_cactus_raised_branch_mirrors_draw_layer(self):
        """打高台的仙人掌 Idle 是抬臂末帧，被碾时不能突然放下炮口。"""
        self.assertIn('battle_cactus_is_raised(world, p)', self.body)
        self.assertIn('PLANT_VISUAL_FIRE_UP', self.body)

    def test_invalid_cell_zeroes_snapshot(self):
        """h <= 0 是无效标记；越界格直接返回，submit 会丢弃。"""
        self.assertIn('memset(out, 0, sizeof(*out));', self.body)
        self.assertIn('if (r < 0 || r >= world->rows || c < 0 || c >= COLS) return;', self.body)

    def test_slot_lookup_by_pointer(self):
        """调用点只握着 Plant*，没有槽号；按地址反查才能算对炮台状态。
        同时必须扫全表 —— 旧落位路径有不写 p->row/col 的，读字段会落到 (0,0)。"""
        self.assertIn('if (&world->plants[rr][cc][sl] == p) { r = rr; c = cc; slot = sl; break; }',
                      self.body)
        self.assertIn('if (slot < 0) { r = p->row; c = p->col; }', self.body)


class TestDrawSquashes(unittest.TestCase):
    """绘制：同一帧 + 纵向压扁，不碰图集、不乘颜色。"""

    def setUp(self):
        self.src = read(RENDER_C)
        self.body = fn(self.src, 'static void draw_squashes(const Game *world) {')

    def test_uses_frozen_frame(self):
        self.assertIn('plant_sprite_draw_squashed(pd->saveName, s->snap.x, s->snap.fy, '
                      's->snap.h,', self.body)

    def test_no_atlas_art_anymore(self):
        for gone in ('pd->ax', 'pd->ay', 'pd->aw', 'pd->ah', 'draw_plant_at_tint_stretch'):
            self.assertNotIn(gone, self.body, '立绘路径必须彻底断掉：%s' % gone)

    def test_no_color_mask(self):
        for gone in ('150, 130, 110', 'CHARM_COLOR'):
            self.assertNotIn(gone, self.body, '颜色遮罩必须去掉：%s' % gone)

    def test_alpha_only_tint(self):
        self.assertIn('RGBA8(255, 255, 255, a)', self.body,
                      '唯一允许的 tint 是纯 alpha 淡出（三通道 255 = 不改颜色）')

    def test_splat_factors(self):
        self.assertIn('#define SQUASH_SPLAT_Y 0.22f', self.src)
        self.assertIn('#define SQUASH_SPLAT_X 1.0f', self.src)
        self.assertIn('SQUASH_SPLAT_X, SQUASH_SPLAT_Y', self.body)

    def test_empty_alpha_skipped(self):
        self.assertIn('if (a <= 0) continue;', self.body)


class TestOrdering(unittest.TestCase):
    """「先抓帧、后销毁」是唯一的正确顺序。"""

    def test_crush_sites_capture_before_destroy(self):
        src = read(ZOMBIES_C)
        n = 0
        for m in re.finditer(r'battle_squash_capture\(ctx->world, sp, &snap\);', src):
            tail = src[m.end():m.end() + 900]
            d = tail.index('plant_destroy(ctx->world, sp, PLANT_DIE_CRUSH')
            s = tail.index('battle_squash_submit(ctx->world, ptype, z->row, &snap);')
            self.assertLess(d, s, 'submit 必须在 destroy 之后（此时 ptype 已取好）')
            n += 1
        self.assertEqual(n, 2, '两条碾压路径（地刺 / 普通植物）都要抓帧')

    def test_smash_record_captures(self):
        body = fn(read(LIFE_C), 'static void smash_husk_record(Game *w, const Plant *p) {')
        self.assertIn('battle_squash_capture(w, p, &hk->snap);', body)

    def test_flush_submits_snapshot(self):
        self.assertIn('battle_squash_submit(w, hk->type, hk->row, &hk->snap);', read(ZOMBIES_C))

    def test_old_push_helper_removed(self):
        src = read(ZOMBIES_C)
        self.assertNotIn('static void zombie_squash_push(', src,
                         'v313 起入池统一走 battle_squash_submit()')
        self.assertNotIn('zombie_squash_push(w,', src, '旧 push 不该还有调用点')

    def test_public_api_declared(self):
        h = read(RENDER_H)
        for sig in ('void battle_squash_capture(const Game *world, const Plant *p, '
                    'PlantSquashSnap *out);',
                    'void battle_squash_submit(Game *w, int type, int row, '
                    'const PlantSquashSnap *snap);',
                    'void battle_squash_push_plant(Game *w, const Plant *p);'):
            self.assertIn(sig, h)


class TestSpritePath(unittest.TestCase):
    """压扁只改缩放，不改帧、不改颜色。"""

    def setUp(self):
        self.h = read(SPRITE_H)
        self.c = read(SPRITE_C)
        self.body = fn(self.c, 'int plant_sprite_draw_squashed(')

    def test_declared(self):
        self.assertIn('int plant_sprite_draw_squashed(', self.h)

    def test_same_impl_as_live_draw(self):
        self.assertIn('plant_sprite_draw_state_impl(name, cx, bottom, height, time, action,',
                      self.body)

    def test_stretch_reset(self):
        """必须复位 —— 否则下一株正常植物会被压扁。"""
        self.assertEqual(self.body.count('s_squash_sx = 1.0f;'), 1)
        self.assertEqual(self.body.count('s_squash_sy = 1.0f;'), 1)
        # 复位必须在绘制调用之后
        self.assertLess(self.body.index('plant_sprite_draw_state_impl('),
                        self.body.index('s_squash_sx = 1.0f;'))

    def test_defaults_are_one(self):
        self.assertIn('static float s_squash_sx = 1.0f;', self.c)
        self.assertIn('static float s_squash_sy = 1.0f;', self.c)

    def test_both_draw_paths_apply_stretch(self):
        """整株与 split 壳（南瓜壳）两条都要吃倍率。"""
        self.assertEqual(self.c.count('scale * s_squash_sx'), 2)
        self.assertEqual(self.c.count('scale * s_squash_sy'), 2)

    def test_water_pot_branch_apply(self):
        self.assertIn('float dhs = dh * s_squash_sy, dws = dw * s_squash_sx;', self.c)

    def test_bottom_edge_pinned(self):
        """top' = top + content*(1-sy)  =>  底边 top'+content*sy == top+content。"""
        helper = fn(self.c, 'static float squash_top(float top, float content_h) {')
        self.assertIn('return top + content_h * (1.0f - s_squash_sy);', helper)
        # Python 复算三条：0.22 / 0.5 / 1.0
        for sy in (0.22, 0.5, 1.0):
            top, content = 100.0, 80.0
            top2 = top if sy == 1.0 else top + content * (1.0 - sy)
            self.assertAlmostEqual(top2 + content * sy, top + content, places=6,
                                   msg='sy=%.2f 时底边必须不动' % sy)

    def test_anchor_calls_squash_top(self):
        self.assertIn('squash_top(draw_top, (float)tex_height * scale)', self.c)
        self.assertIn('squash_top(bottom - height, height)', self.c)


if __name__ == '__main__':
    unittest.main()
