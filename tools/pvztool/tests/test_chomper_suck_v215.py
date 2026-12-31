"""v215：三叶大嘴花「3 格吸人」+ 大嘴花一族 14 秒消化 CD + 女王下移 14px。

维护者 2026-11-11 原话：
  「把向日葵女王和她的影子都向下调整14像素，让三叶草大嘴花可以攻击前面3格的
    单位（包括空中单位），他张嘴的时候，会被三格内的单位迅速拉到他身前。然后再
    吃掉，价格上调到200。把三叶草大嘴花和大嘴花的攻击后的消化cd都增强到14秒。
    （每14秒就可以攻击一次）」

四件事各自的口径：

1) 射程 1.75 -> 3 格，并且**含空中单位**。此前 `z->air` 一刀切跳过，理由是原作
   suckShape 是贴地框；维护者这次明确要求三叶大嘴花能吸空中单位，所以只给它开口，
   同族其它株仍保持 v193 的地面判定。

2) 「迅速拉到他身前」——原作 ChomperComponent.AttackProcessing 的 suckUse 分支本来
   就是拖拽（目标离嘴 > 80 就按 200/s 往自身拉，进到 80 内才播 BiteEnd）。
   移植版此前是 1.75 格内**隔空判死**，没有拖拽。现在在 bite_pending 期间按
   CHOMPER_PULL_CELLS_PER_SEC 把目标拖到嘴前（格心 + 0.55 格），Bite 事件到点才吞。

3) 消化 CD：大嘴花 / 三叶大嘴花 30 -> 14 秒，同族其它株保持 30。

4) 向日葵女王本体与影子各下移 14 屏幕像素（本体在 plant_visual_pose，
   影子在 plant_shadow_extra_dy，两边同量、相对关系不变）。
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
RENDER_C = SRC / 'battle/battle_render.c'
SHADOW_H = SRC / 'battle/battle_shadow.h'
TD_PLANT_H = SRC / 'orig/td_plant.h'
ACTION_CATALOG = SRC / 'animation/plant_action_catalog.h'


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


def plant_row(save_name):
    """取 td_plant.h 里某株的整行（含可能的前置注释行）。"""
    m = re.search(r'^\s*\{ "%s",\s*"([^"]+)",\s*([0-9]+),' % re.escape(save_name),
                  read(TD_PLANT_H), re.M)
    assert m, '找不到植物行 %s' % save_name
    return m.group(1), int(m.group(2))


class ChomperSuckSource(unittest.TestCase):
    """静态锁：射程 / 空中单位 / 吸拽 / 价格。"""

    def test_price_is_200(self):
        name, cost = plant_row('PlantChomperBlow')
        self.assertEqual(name, '三叶大嘴花')
        self.assertEqual(cost, 200, '维护者要求 150 -> 200')

    def test_other_chompers_keep_their_price(self):
        # 只调三叶大嘴花，同族别一起飘
        self.assertEqual(plant_row('PlantChomper')[1], 125)
        self.assertEqual(plant_row('PlantGarlicChomper')[1], 100)

    def test_blow_range_is_three_cells(self):
        s = read(PLANTS_C)
        self.assertEqual(macro_float(s, 'CHOMPER_BLOW_RANGE_CELLS'), 3.0)
        seg = block(s, 'static int comp_chomper_try(')
        self.assertIn('CHOMPER_BLOW_RANGE_CELLS', seg,
                      '索敌范围必须走常量，不能再写死 1.75')
        self.assertNotIn('suck ? 1.75f', seg, 'v193 的 1.75 格已被 v215 的 3 格取代')

    def test_only_blow_variant_can_hit_air(self):
        # v222 把「air 一刀切 continue」换成了「地面 / 空中双候选」：
        # 空中那一支只有 suck 才收，收进来后覆盖地面结果（见 test_batch_v222）。
        # 语义不变：其它大嘴花仍然一只空中单位也咬不到。
        seg = block(read(PLANTS_C), 'static int comp_chomper_try(')
        self.assertIn('if (suck && (!victim_air || z->x < victim_air->x)) victim_air = z;', seg,
                      '只有三叶大嘴花能咬空中单位，其它大嘴花仍只吃地面')
        self.assertIn('if (z->air) {', seg, '空中的必须在自己的分支里处理完就 continue')
        self.assertIn('int suck = !strcmp(d->saveName, "PlantChomperBlow");', seg)

    def test_invisible_zombies_are_not_eaten(self):
        seg = block(read(PLANTS_C), 'static int comp_chomper_try(')
        self.assertIn('zombie_blown_hidden(z)', seg)
        self.assertIn('zombie_underground_hidden(z)', seg,
                      '3 格射程会盖到挖地中的矿工，看不见的目标不能被空气吃掉')

    def test_pull_runs_before_the_bite_event(self):
        s = read(PLANTS_C)
        seg = block(s, 'static void plant_update_bite_pending(')
        i_pull = seg.find('chomper_pull_target(ctx, p, r, c, d, dt);')
        i_event = seg.find('before < event_t && before + dt >= event_t')
        self.assertGreater(i_pull, -1, '张嘴期间必须每帧把目标往身前拖')
        self.assertLess(i_pull, i_event, '先拖到位，再判 Bite 事件')

    def test_pull_moves_but_does_not_kill(self):
        seg = block(read(PLANTS_C), 'static void chomper_pull_target(')
        self.assertNotIn('hp', seg, '吸拽只搬位置，伤害仍由 biteAttack=-1 一口吞结算')
        self.assertNotIn('damage_zombie', seg)
        self.assertIn('CHOMPER_MOUTH_CELLS', seg)
        self.assertIn('z->eating = 0;', seg, '被吸住时不能再啃别的植物')

    def test_pull_finishes_within_the_wind_up(self):
        s = read(PLANTS_C)
        cells = 3.0
        speed = macro_float(s, 'CHOMPER_PULL_CELLS_PER_SEC')
        self.assertGreater(speed, 0.0)
        pull_sec = cells / speed
        # BiteChain：31 帧 / 事件帧 22 / 12fps（plant_action_catalog.h）
        cat = read(ACTION_CATALOG)
        m = re.search(r'\{"PlantChomperBlow", "[^"]+BiteChain[^"]*", '
                      r'PLANT_VISUAL_ATTACK,\s*(\d+),\s*(\d+),\s*([0-9.]+)f\}', cat)
        self.assertIsNotNone(m, 'BiteChain 剪辑条目变了，先更新本测试')
        event_t = int(m.group(2)) / float(m.group(3))
        self.assertLess(pull_sec, event_t,
                        '吸拽 %.2fs 必须在咬合事件 %.2fs 之前完成，否则吞的是空气'
                        % (pull_sec, event_t))


class ChomperChewSource(unittest.TestCase):
    """静态锁：14 秒消化 CD 只给大嘴花与三叶大嘴花。"""

    def test_fast_chew_constant(self):
        s = read(PLANTS_C)
        self.assertEqual(macro_float(s, 'CHOMP_CHEW_SEC_FAST'), 14.0)
        self.assertEqual(macro_float(s, 'CHOMP_CHEW_SEC_ORIG'), 30.0)

    def test_only_two_plants_get_14s(self):
        seg = block(read(PLANTS_C), 'static int chomp_is_fast(')
        self.assertIn('"PlantChomper"', seg)
        self.assertIn('"PlantChomperBlow"', seg)
        others = ['PlantGarlicChomper', 'PlantChomperPot', 'PlantChomperZ', 'PlantSpikeChomper']
        for name in others:
            self.assertNotIn(name, seg, '%s 不是维护者点名的那两株，保持 30 秒' % name)

    def test_chew_timer_uses_the_helper(self):
        s = read(PLANTS_C)
        seg = block(s, 'static void plant_update_bite_pending(')
        self.assertIn('p->chew_timer = chomp_chew_sec(p->type);', seg)
        self.assertNotIn('p->chew_timer = 30.0f;', s,
                         '写死 30 会让 14 秒档失效')

    def test_no_extra_scan_wait_after_chew(self):
        seg = block(read(PLANTS_C), 'static int comp_chomper_try(')
        self.assertIn('if (chomp_is_fast(p->type)) p->melee_timer = 1.5f;', seg,
                      '咀嚼一结束就要能重新索敌，否则 14 秒还要再加 1.5 秒')

    def test_swallow_animation_is_not_interrupted(self):
        seg = block(read(PLANTS_C), 'static int comp_chomper_try(')
        i_guard = seg.find('if (p->visual_action.kind == PLANT_VISUAL_SWALLOW) return 1;')
        i_scan = seg.find('p->melee_timer += dt;')
        self.assertGreater(i_guard, -1, '缺少吞咽演出保护')
        self.assertLess(i_guard, i_scan, '吞咽没放完就开始下一次咬会截断 blow 事件')


class QueenDropSource(unittest.TestCase):
    """静态锁：女王本体与影子各下移 14 像素。"""

    def test_body_drops_14px(self):
        s = read(RENDER_C)
        seg = block(s, 'static float plant_visual_extra_dy(')
        self.assertIn('{ "QueenSunFlower", 14.0f }', seg)
        pose = block(s, 'static void plant_visual_pose(')
        self.assertIn('fy += plant_visual_extra_dy(pd->saveName);', pose,
                      '本体必须在下传之前叠上这项，预览与战场才一致')

    def test_shadow_drops_14px(self):
        s = read(SHADOW_H)
        seg = block(s, 'static inline float plant_shadow_extra_dy(')
        self.assertIn('{ "QueenSunFlower", 4.0f }', seg,
                      '影子原来是 -10，下移 14 之后应变成 +4')
        self.assertNotIn('-10.0f', seg, '旧的 -10 必须被替换，不能两行都在')


class ChompChewProbe(unittest.TestCase):
    """从真实源码抽 chomp_is_fast / chomp_chew_sec 编译运行。"""

    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_chew_seconds(self):
        s = read(PLANTS_C)
        fn_fast = block(s, 'static int chomp_is_fast(')
        fn_sec = block(s, 'static float chomp_chew_sec(')
        fast = macro_float(s, 'CHOMP_CHEW_SEC_FAST')
        orig = macro_float(s, 'CHOMP_CHEW_SEC_ORIG')

        c_src = r'''/* 由 test_chomper_suck_v215.py 从部署后源码抽块生成，勿手改。 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct { const char *saveName; } TowerDefensePlantRow;
static const char *NAMES[] = {
    "PlantChomper", "PlantChomperBlow", "PlantGarlicChomper",
    "PlantChomperPot", "PlantChomperZ", "PlantSpikeChomper", "PlantSunFlower"
};
static TowerDefensePlantRow ROWS[7];
static const TowerDefensePlantRow *pdef(int t) { return &ROWS[t]; }

#define CHOMP_CHEW_SEC_FAST __FAST_VAL__f
#define CHOMP_CHEW_SEC_ORIG __ORIG_VAL__f

__FAST__
__SEC__

int main(void) {
    for (int i = 0; i < 7; ++i) ROWS[i].saveName = NAMES[i];
    assert(chomp_is_fast(0) == 1);
    assert(chomp_is_fast(1) == 1);
    for (int i = 2; i < 7; ++i) assert(chomp_is_fast(i) == 0);
    assert(chomp_chew_sec(0) == CHOMP_CHEW_SEC_FAST);
    assert(chomp_chew_sec(1) == CHOMP_CHEW_SEC_FAST);
    for (int i = 2; i < 7; ++i) assert(chomp_chew_sec(i) == CHOMP_CHEW_SEC_ORIG);
    printf("PASS v215 chomper chew: chomper/blow %.0fs, others %.0fs\n",
           (double)CHOMP_CHEW_SEC_FAST, (double)CHOMP_CHEW_SEC_ORIG);
    return 0;
}
'''
        c_src = (c_src.replace('__FAST_VAL__', '%.1f' % fast)
                       .replace('__ORIG_VAL__', '%.1f' % orig)
                       .replace('__FAST__', fn_fast)
                       .replace('__SEC__', fn_sec))

        with tempfile.TemporaryDirectory(prefix='pvz-chomp-v215-') as tmp:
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
            self.assertIn('PASS v215 chomper chew', run.stdout)


if __name__ == '__main__':
    unittest.main()
