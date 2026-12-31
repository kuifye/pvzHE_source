"""v209：缠绕海草 / 魅惑海草「拖僵尸下水」回归。

维护者 2026-11-11 原话：
  「植物：缠绕海草的行为不正确，没法正确的缠绕僵尸，会被吃掉。诱惑海草的行为
    倒是正色直言的，但是攻击 box 不正确，有时候僵尸能吃到他了，他都还没把僵尸
    拖下水。就是他被吃的时候，hitbox 不会触发，很奇怪。」

两个问题的根因都在**抓取判定框**这一层：

1) 缠绕海草（PlantTanglekelp）此前压根没接拖拽 —— 数据表里那套 melee 字段
   （1.5s / 84x36 / 20 点）被当成「咬人」，它走通用近战，于是僵尸照样啃它，
   300 血被啃光。原作它和魅惑海草挂的是同一个 TanglekelpComponent
   （TanglekelpComponent.cs），只是本体脚本没有 OnDrag 回调（空类）。

2) 魅惑海草（PlantTanglekelpH）抓取窗口是 0.62 格 ≈ 45px，而僵尸自己的啃食
   判据（battle_zombies.c::zombie_find_plant）是
       zombie_col(z->x) == c 且 z->x - 24 < cell_cx(c) + 26
   僵尸一旦满足就 eating=1 站住不再往里走，中心停在 cell_cx(c) + 50px。
   45px < 50px —— 僵尸咬得到它、它永远等不到目标进窗，只有被别的僵尸推挤才
   偶尔抓到，这就是「有时候僵尸能吃到他了，他都还没把僵尸拖下水」。

本测试锁：
  · 两株共用同一个拖拽状态机，缠绕海草不再走通用近战；
  · 抓取窗口 > 僵尸啃食停点（用真实几何常量算，不是抄数字）；
  · 索敌要求僵尸已经走进本格（与 zombie_find_plant 同口径）；
  · 只有魅惑海草会在原地生成魅惑骷髅，缠绕海草只淹死不生成；
  · 拖拽 0.55s 内本体免伤（原作 owner.instance.invincible = true）；
  · BOSS 拽不动（原作 Drag() 里 zombiePhysique==BOSS 直接 return）。
"""
import os
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from pvztool.paths import ROOT

SRC = ROOT / 'native/src'
PLANTS_C = SRC / 'battle/battle_plants.c'
PLANT_LIFE_C = SRC / 'battle/battle_plant_life.c'
INTERNAL_H = SRC / 'battle/battle_internal.h'
GEOMETRY_H = SRC / 'battle/battle_geometry.h'
ZOMBIES_C = SRC / 'battle/battle_zombies.c'

# battle_zombies.c::zombie_find_plant 的接触判据常数：
#   if (reverse ? (z->x + 24.0f > cx - 26.0f) : (z->x - 24.0f < cx + 26.0f))
ZOMBIE_ANCHOR_PX = 24.0
ZOMBIE_REACH_PX = 26.0
BITE_STOP_PX = ZOMBIE_ANCHOR_PX + ZOMBIE_REACH_PX   # 僵尸咬住后停下的位置（离格心）


def read(p):
    return p.read_text(encoding='utf-8')


def block(src, start, end='\n}'):
    i = src.find(start)
    assert i >= 0, '找不到锚点: ' + start[:60]
    j = src.find(end, i + len(start))
    assert j >= 0, '找不到块尾: ' + start[:60]
    return src[i:j + len(end)]


def macro_float(src, name):
    m = re.search(r'#define\s+%s\s+([0-9.]+)f' % name, src)
    assert m, '找不到常量 %s' % name
    return float(m.group(1))


def world_scale():
    h = read(INTERNAL_H)
    m = re.search(r'#define\s+WORLD_SCALE\s+\(([0-9.]+)f\s*/\s*([0-9.]+)f\)', h)
    assert m, 'World_scale 定义变了，先更新本测试'
    return float(m.group(1)) / float(m.group(2))


class KelpGrabSource(unittest.TestCase):
    """静态锁：两株共用状态机 + 判定窗口。"""

    def test_both_kelp_variants_use_the_grab_state_machine(self):
        s = read(PLANTS_C)
        seg = block(s, 'static int comp_kelpgrab_try(')
        self.assertIn('"PlantTanglekelpH"', seg)
        self.assertIn('"PlantTanglekelp"', seg,
                      '缠绕海草必须一起接进拖拽状态机，否则退回通用近战只会咬人')
        self.assertIn('if (comp_kelpgrab_try(ctx, p, r, c, d, dt))   return 1;', s,
                      '状态机必须在常规三段之前接管整帧')
        # 接管后通用近战不再生效：没目标也要 return 1 吃掉这一帧
        self.assertIn('if (!pick) return 1;', seg)

    def test_grab_window_covers_bite_stop_point(self):
        plants = read(PLANTS_C)
        reach = macro_float(plants, 'KELP_REACH')
        ws = world_scale()

        def window_px(cell_w):
            return cell_w * ws * reach

        # 后院 78 / 其它 80（battle_internal.h 的 CELL_W 注释）
        for cell_w in (80.0, 78.0):
            win = window_px(cell_w)
            self.assertGreater(
                win, BITE_STOP_PX,
                'cell_w=%.0f 时抓取窗 %.1fpx 仍小于僵尸啃食停点 %.0fpx —— '
                '僵尸会先咬住、站住不动，海草永远等不到目标（v209 修的就是这个）'
                % (cell_w, win, BITE_STOP_PX))
        # 同时不能宽到隔一格就把远处的僵尸拽下来
        self.assertLess(reach, 1.0, '抓取窗超过一格会隔空抓人')

    def test_grab_requires_zombie_inside_the_cell(self):
        s = read(PLANTS_C)
        seg = block(s, 'static int comp_kelpgrab_try(')
        self.assertRegex(
            seg, r'zombie_col\(q->x.+?\) != c\) continue;',
            '索敌必须与 zombie_find_plant 同口径：僵尸得先走进本格')

    def test_only_hypno_variant_spawns_skeleton(self):
        s = read(PLANTS_C)
        seg = block(s, 'static int comp_kelpgrab_try(')
        self.assertIn('if (hypno_variant) spawn_ally_zombie(ctx, "ZombieSkeleton"', seg,
                      '只有魅惑海草拖下水后生成魅惑骷髅；缠绕海草只淹死、不生成')

    def test_kelp_is_invincible_while_dragging(self):
        s = read(PLANT_LIFE_C)
        seg = block(s, 'float plant_apply_damage(')
        self.assertIn('p->kelp_t > 0.0f', seg,
                      '拖拽期间必须免伤（原作 owner.instance.invincible = true）')
        self.assertIn('"PlantTanglekelp"', seg)
        self.assertIn('"PlantTanglekelpH"', seg)
        # 必须在扣血之前返回 0
        i_guard = seg.find('p->kelp_t > 0.0f')
        i_hp = seg.find('p->hp -=')
        self.assertGreater(i_hp, i_guard, '免伤判断要排在扣血之前')

    def test_boss_cannot_be_dragged(self):
        s = read(PLANTS_C)
        seg = block(s, 'static int kelp_is_undragable(')
        self.assertIn('"ZombieBoss"', seg)
        self.assertIn('if (kelp_is_undragable(q)) continue;', read(PLANTS_C))

    def test_bite_rule_anchor_still_matches(self):
        """僵尸啃食判据若被改动，抓取窗口的推导就失效了 —— 先红。"""
        s = read(ZOMBIES_C)
        self.assertIn('z->x - 24.0f < cx + 26.0f', s)


class KelpBossProbe(unittest.TestCase):
    """从真实源码抽 kelp_is_undragable 编译运行。"""

    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_boss_names(self):
        s = read(PLANTS_C)
        fn = block(s, 'static int kelp_is_undragable(')

        c_src = r'''/* 由 test_kelp_grab_v209.py 从部署后源码抽块生成，勿手改。 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { const char *name; } ZombieDef;
typedef struct { int type; } Zombie;

static ZombieDef DEFS[8];
static const char *DEF_NAMES[8] = {
    "ZombieNormal", "ZombieBoss", "ZombieBossDave", "ZombieBossEdgarII",
    "ZombieGargantuar", "ZombieDigger", "ZombieBucket", ""
};

static const ZombieDef *zdef(const Zombie *z) { return &DEFS[z->type]; }

__FN__

int main(void) {
    Zombie z;
    for (int i = 0; i < 8; ++i) DEFS[i].name = DEF_NAMES[i];
    int boss[3] = {1, 2, 3};
    for (int i = 0; i < 3; ++i) { z.type = boss[i]; assert(kelp_is_undragable(&z) == 1); }
    int plain[4] = {0, 4, 5, 6};
    for (int i = 0; i < 4; ++i) { z.type = plain[i]; assert(kelp_is_undragable(&z) == 0); }
    printf("PASS v209 kelp undragable: boss blocked, normal/gargantuar/digger ok\n");
    return 0;
}
'''
        c_src = c_src.replace('__FN__', fn)

        with tempfile.TemporaryDirectory(prefix='pvz-kelp-v209-') as tmp:
            c_path = Path(tmp) / 'probe.c'
            exe = Path(tmp) / 'probe'
            c_path.write_text(c_src, encoding='utf-8')
            cc = os.environ.get('CC', 'cc')
            cp = subprocess.run([cc, '-std=c11', '-O1', '-w', str(c_path),
                                 '-o', str(exe)], capture_output=True, text=True)
            self.assertEqual(cp.returncode, 0, 'gcc 编译失败:\n' + cp.stderr)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0,
                             '探针断言失败:\n' + run.stdout + run.stderr)
            self.assertIn('PASS v209 kelp undragable', run.stdout)


if __name__ == '__main__':
    unittest.main()
