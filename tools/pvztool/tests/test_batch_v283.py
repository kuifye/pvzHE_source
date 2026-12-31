# -*- coding: utf-8 -*-
"""v283：四项一起改（维护者 2026-11-14 同一轮口径）。

① 「把火炬坚果的灼伤伤害去掉」
   → battle_projectile_change.c 在点火时就给这一发打 Bullet.no_burn
     （只有 PlantFirenut 打），battle.c::fire_pea_after_hit() 见到这一位就
     不挂持续灼烧。直伤 40 与 1.25 格 10 点溅射**原样保留**；
     火炬树桩 / 火焰南瓜壳点出来的火豌豆照旧烧。

② 「把六号路灯花的冰冻，对僵尸造成的伤害减半」
   → 真实伤害在 orig/td_plant.h 的 meleeDamage（20 → 10）；
     plant_behavior_overrides.h 那一行的 hurt 只是口径镜像，一并改 10。
     减速（IceSpeedDown 0.5s）与 1.5s / 3x3 节奏都不动。

③ 「仙人掌攻击高处的单位时，弹道抬升 63 像素，并且不会再因为地形变化
    导致子弹位置改变」+「骄阳仙人掌可以到 77」
   → fire_bullet_proj() 出膛时 b->y -= 63 / 77（屏幕像素），并置
     Bullet.terrain_lock；battle_projectiles.c::highland_wall_hit() 见到
     这一位直穿台阶（不再 -= S(DAVE_HIGHLAND_RISE)=39px、也不被台阶吃掉）。
     只在「本行前方有踩在高台格上的活僵尸」且「自己不在高台格上」且
     「不是追踪弹」时抬。

④ 「让骄阳仙人掌机制和骄阳豌豆一样，必须被天上掉下来的阳光叫醒，
    或者被小猫向日葵叫醒，或者下面是骄阳莲叶也可以被叫醒」
   → pb_is_sunpea() 名单加上 PlantSunCactus，落位即睡 / 三种吸收式唤醒 /
     咖啡豆直唤 / 模仿者变身同一套代码。

本测试纯静态锁 + Python 复算，不依赖 C 编译器（真编译走编译机）。
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
BATTLE = ROOT / 'native/src/battle/battle.c'
PLANTS = ROOT / 'native/src/battle/battle_plants.c'
PROJS = ROOT / 'native/src/battle/battle_projectiles.c'
PCHANGE = ROOT / 'native/src/battle/battle_projectile_change.c'
INTERNAL = ROOT / 'native/src/battle/battle_internal.h'
TDPLANT = ROOT / 'native/src/orig/td_plant.h'
OVERRIDES = ROOT / 'native/src/gameplay/plant_behavior_overrides.h'

B = BATTLE.read_text(encoding='utf-8')
P = PLANTS.read_text(encoding='utf-8')
PR = PROJS.read_text(encoding='utf-8')
PC = PCHANGE.read_text(encoding='utf-8')
H = INTERNAL.read_text(encoding='utf-8')
TD = TDPLANT.read_text(encoding='utf-8')
OV = OVERRIDES.read_text(encoding='utf-8')

WORLD_SCALE = 544.0 / 600.0


def fn(src, start, end='\n}\n'):
    i = src.index(start)
    return src[i:src.index(end, i)]


def macro(src, name):
    m = re.search(r'#define\s+%s\s+\(?([0-9.]+)f?\)?' % name, src)
    return float(m.group(1)) if m else None


def plant_row(name):
    """把 td_plant.h 里某一行的字段切出来（按顶层逗号切）。"""
    m = re.search(r'\{\s*"%s",(.*?)\},' % re.escape(name), TD, re.S)
    assert m, 'td_plant.h 里找不到 %s' % name
    body = m.group(1)
    # 去掉行尾注释再切
    body = re.sub(r'/\*.*?\*/', '', body)
    return [f.strip() for f in body.split(',')]


AFTER_HIT = fn(B, 'static void fire_pea_after_hit')
WALL_HIT = fn(PR, 'static int highland_wall_hit')
FIRE_PROJ = fn(P, 'static void fire_bullet_proj')
SLEEP_APPLY = fn(P, 'static void plant_apply_sungun_sleep')
SUNPEA_ID = fn(P, 'static int pb_is_sunpea')
WAKE_TICK = fn(P, 'static void sunpea_wake_tick')


class TestFirenutNoBurnV283(unittest.TestCase):
    """① 火炬坚果点出来的火豌豆不再挂灼烧，其它火源不受影响。"""

    def test_bullet_flag_exists(self):
        self.assertRegex(H, r'int\s+no_burn;')

    def test_only_firenut_sets_flag(self):
        assigns = re.findall(r'b->no_burn\s*=', PC)
        self.assertEqual(len(assigns), 1, 'no_burn 只应在 pc_apply 后置一次')
        self.assertIn('b->no_burn = pp->plant && !strcmp(pp->plant, "PlantFirenut");', PC)

    def test_burn_block_guarded(self):
        self.assertIn('if (!b->no_burn) {', AFTER_HIT, '灼烧段必须被 no_burn 闸门包住')
        i = AFTER_HIT.index('if (!b->no_burn) {')
        block = AFTER_HIT[i:AFTER_HIT.index('zombie_apply_red_heat')]
        self.assertIn('zombie_apply_burn_vals', block)
        self.assertIn('zombie_apply_burn_ticks', block)

    def test_queen_branch_kept(self):
        self.assertIn('if (queen)', AFTER_HIT)

    def test_burn_numbers_untouched(self):
        """数值不动：只是不给火炬坚果的那一发挂，别顺手把常数也改了。

        v366（用户 2026-12-12）「烧灼伤害增加两跳」：跳数 2 -> 4 是有意改动，
        单跳伤害与溅射仍是 20 / 10。
        """
        self.assertAlmostEqual(macro(B, 'FIREPEA_BURN_DPS'), 10.0)
        self.assertAlmostEqual(macro(B, 'FIREPEAS_BURN_TICK_DMG'), 20.0)
        self.assertEqual(int(macro(B, 'FIREPEAS_BURN_TICKS')), 4)
        self.assertAlmostEqual(macro(B, 'FIREPEAS_SPLASH_DMG'), 10.0)

    def test_splash_still_after_burn(self):
        """溅射是「伤害」不是「灼烧」，必须留着。"""
        self.assertLess(AFTER_HIT.index('if (!b->no_burn) {'),
                        AFTER_HIT.index('FIREPEA_SPLASH_RADIUS'))
        self.assertIn('zombie_apply_red_heat(hit, RED_HEAT_ORIG_SEC);', AFTER_HIT)

    def test_direct_damage_unchanged(self):
        """Firenut 点火目标仍是 FirePeaS 40 直伤。"""
        m = re.search(r'\{\s*"FirePeaS",\s*([0-9.]+)f', PC)
        self.assertIsNotNone(m, 'PC_TARGETS 里找不到 FirePeaS')
        self.assertAlmostEqual(float(m.group(1)), 40.0)


class TestPlanternSixHalfDamageV283(unittest.TestCase):
    """② 6号路灯花的范围伤害 20 -> 10，减速与节奏不动。"""

    def test_melee_damage_halved(self):
        # plant_row() 从 cnName 开始（saveName 已被正则吃掉），
        # 故 meleeDamage 的下标 = 结构体里的 26 - 1 = 25
        row = plant_row('PlantPlanternSix')
        self.assertEqual(len(row), 34, '字段数不对，结构体可能改了：%d' % len(row))
        self.assertEqual(row[25], '10.0f', 'meleeDamage 应为 10.0f，实际 %s' % row[25])

    def test_melee_shape_and_rate_kept(self):
        row = plant_row('PlantPlanternSix')
        self.assertEqual(row[22], '1.5f', '攻击间隔仍为 1.5s')
        self.assertEqual(row[23], '120.0f', '范围宽不动')
        self.assertEqual(row[24], '147.0f', '范围高不动')

    def test_override_mirror(self):
        m = re.search(r'\{\s*"PlantPlanternSix",\s*1,\s*1,\s*-1,\s*0,\s*1\.5f,\s*1\.5f,\s*(\d+),', OV)
        self.assertIsNotNone(m, '覆写表 PlanternSix 行格式变了')
        self.assertEqual(m.group(1), '10', '覆写表 hurt 应与真实伤害同为 10')

    def test_slow_buff_kept(self):
        """减速是 6 号路灯花的本体价值，别一起砍。"""
        self.assertIn('comp_planternsix_update', P)


class TestCactusHighlandLiftV283(unittest.TestCase):
    """③ 仙人掌族打高台僵尸：出膛抬 63 / 骄阳 77px，飞行高度锁死。"""

    def test_lift_constants(self):
        self.assertAlmostEqual(macro(P, 'CACTUS_HIGHLAND_LIFT'), 63.0)
        self.assertAlmostEqual(macro(P, 'SUN_CACTUS_HIGHLAND_LIFT'), 77.0)

    def test_lift_is_screen_pixels(self):
        """维护者说的是「像素」—— 不能写成 S(63)（那只有 57px）。"""
        self.assertIn('#define CACTUS_HIGHLAND_LIFT      63.0f', P)
        self.assertIn('#define SUN_CACTUS_HIGHLAND_LIFT  77.0f', P)

    def test_lift_applied_in_fire_path(self):
        self.assertIn('b->y -= (cshooter && !strcmp(cshooter, "PlantSunCactus"))', FIRE_PROJ)
        self.assertIn('? SUN_CACTUS_HIGHLAND_LIFT : CACTUS_HIGHLAND_LIFT;', FIRE_PROJ)
        self.assertIn('b->terrain_lock = 1;', FIRE_PROJ)

    def test_lift_conditions(self):
        """三个前置条件缺一不可：仙人掌族 / 非追踪 / 自己不在高台 / 高台有目标。"""
        self.assertIn('if (pb_cactus_air_first(ptype) && !shot.track &&', FIRE_PROJ)
        self.assertIn('!terrain_is_highland_cell(r, c) &&', FIRE_PROJ)
        self.assertIn('row_has_highland_zombie(ctx->world, r)) {', FIRE_PROJ)

    def test_lift_after_spread(self):
        """三线射手那套会把 b->y 覆盖成 spread_y0，抬升必须排在它后面。"""
        self.assertLess(FIRE_PROJ.index('b->y = b->spread_y0;'),
                        FIRE_PROJ.index('b->terrain_lock = 1;'))

    def test_target_probe_uses_terrain(self):
        probe = fn(P, 'static int row_has_highland_zombie')
        self.assertIn('terrain_is_dave_highland()', probe)
        self.assertIn('terrain_dy_x(row, z->x) == 0.0f', probe,
                      '必须用 terrain_dy_x 复核，不能只看 x 落在高台带里')
        self.assertIn('z->hypno', probe)
        self.assertIn('z->dying', probe)

    def test_wall_hit_skips_locked_bullet(self):
        i = WALL_HIT.index('if (b->terrain_lock) return 0;')
        j = WALL_HIT.index('b->y -= S(DAVE_HIGHLAND_RISE)')
        self.assertLess(i, j, 'terrain_lock 的早退必须在台阶抬升之前')
        self.assertIn('if (b->air_first) { if (!b->track) b->y -= S(DAVE_HIGHLAND_RISE); return 0; }',
                      WALL_HIT, '其它 air_first 弹（非仙人掌高弹道）行为要原样保留')

    def test_lift_taller_than_wall_rise(self):
        """63px 比旧台阶抬升 39px 高，且落点仍在僵尸身上（判定只按行 + x）。"""
        rise = 43.0 * WORLD_SCALE       # DAVE_HIGHLAND_RISE 的世界单位值
        self.assertAlmostEqual(rise, 38.99, delta=0.02)
        self.assertGreater(macro(P, 'CACTUS_HIGHLAND_LIFT'), rise)
        self.assertGreater(macro(P, 'SUN_CACTUS_HIGHLAND_LIFT'),
                           macro(P, 'CACTUS_HIGHLAND_LIFT'))
        upd = fn(PR, 'static void update_straight')
        self.assertIn('if (fabsf(z->x - b->x) < b->hit_radius) {', upd,
                      '命中只看 x + 行，抬 y 不会让刺打空')


class TestSunCactusWakeV283(unittest.TestCase):
    """④ 骄阳仙人掌 = 骄阳豌豆那套「吸收式唤醒」。"""

    def test_in_sunwake_list(self):
        self.assertIn('!strcmp(d->saveName, "PlantSunCactus")', SUNPEA_ID)
        self.assertIn('!strcmp(d->saveName, "PlantSunPeashooter")', SUNPEA_ID)

    def test_sleeps_on_place(self):
        self.assertIn('if (!pb_is_sunpea(p->type)) return;', SLEEP_APPLY)
        self.assertIn('p->asleep = 1;', SLEEP_APPLY)
        self.assertIn('if (w->izm_mode) return;', SLEEP_APPLY, 'IZM 里没有天空阳光，不能睡死')

    def test_placed_hook_called(self):
        self.assertIn('plant_apply_sungun_sleep(w, p);', P)
        self.assertIn('plant_apply_sungun_sleep(ctx->world, p);', P,
                      '模仿者变身成骄阳仙人掌也要落位即睡')

    def test_three_wake_sources(self):
        self.assertIn('pb_is_sunpea(p->type))', P, '唤醒 tick 必须按名单门控')
        self.assertIn('if (cell_has_sunpad(w, r, c)) {', WAKE_TICK, '骄阳睡莲（莲叶）唤醒')
        self.assertIn('!s->from_sky', WAKE_TICK, '只认天上掉的阳光')
        self.assertIn('if (!m->used || !m->mote) continue;', WAKE_TICK, '小猫向日葵的小太阳唤醒')

    def test_delay_and_pull(self):
        self.assertAlmostEqual(macro(P, 'SUNPEA_WAKE_DELAY'), 1.0)
        self.assertIn('s->sucked = 1;', WAKE_TICK)
        self.assertIn('plant_wake_one(p);', WAKE_TICK)

    def test_coffee_still_wakes(self):
        self.assertIn('if (p->sunwake_t > 0.0f) {', fn(P, 'static void plant_wake_one'),
                      '咖啡豆等既有唤醒源要清掉吸收倒计时')


if __name__ == '__main__':
    unittest.main(verbosity=2)
