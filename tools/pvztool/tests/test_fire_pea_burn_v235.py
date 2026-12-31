"""v235：点燃火豌豆（FirePeaS）恢复灼烧 ——「10 点 × 两次」。

维护者 2026-11-12 原话：「把火豌豆（不是向日葵女王，而是普通豌豆被火焰点燃
的那种）增加 10 点灼烧伤害，灼烧两次。」

背景：
  · v94  两种火豌豆都挂 40dps×3s 的 BuffBurn（原作 pck 数值）。
  · v194 维护者说「把持续的烧灼伤害关了」—— 点燃弹 FirePeaS 只剩直伤 + 溅射。
  · v216 女王弹 FirePea 的燃烧从 30dps 调到 10dps×3s（合计 30）。
  · v235 点燃弹重新挂燃烧，参数 10dps × 2s = 合计 20，正好对应「10 点 × 两次」：
    燃烧是连续结算（dps*dt），但 BURN_SPLAT_INTERVAL = 1.0s，所以两秒里
    僵尸身上正好补两团火，读起来就是「烧两下，各掉 10 点」。

本测试锁三件事：
  1) 常量就是 10 / 2（别照旧值 40dps 或 v194 的「不挂」改回去）；
  2) 女王弹 FirePea 的口径不受影响（仍是 10dps × BURN_TIME_SEC）；
  3) 真编译探针：把 battle_burn.h 原样抽出来编译，模拟 2 秒，累计伤害 = 20、
     挂身火焰正好起 2 次 —— 验时间线，而不是复述常量。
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
BATTLE_C = SRC / 'battle/battle.c'
BURN_H = SRC / 'battle/battle_burn.h'


def read(p):
    return Path(p).read_text(encoding='utf-8')


class FirePeaBurnV235(unittest.TestCase):

    def test_burn_params_are_10_times_2(self):
        s = read(BATTLE_C)
        self.assertIn('#define FIREPEAS_BURN_DPS     10.0f', s,
                      '点燃火豌豆灼烧应为 10 点/次')
        self.assertIn('#define FIREPEAS_BURN_SEC      2.0f', s,
                      '灼烧两次 = 10dps 烧 2 秒（两个 1s 结算点）')

    def test_ignited_pea_applies_burn(self):
        s = read(BATTLE_C)
        self.assertIn(
            'zombie_apply_burn_vals(hit, FIREPEAS_BURN_DPS, FIREPEAS_BURN_SEC);', s,
            'FirePeaS 直击必须重新挂上燃烧（v194 曾整段关掉）')
        # 不能退回 v194 的「只有女王挂燃烧」写法
        self.assertNotIn('/* v194（维护者 2026-11-12）：「把持续的烧灼伤害关了」', s)

    def test_queen_unchanged(self):
        s = read(BATTLE_C)
        self.assertIn(
            'zombie_apply_burn_vals(hit, FIREPEA_BURN_DPS, BURN_TIME_SEC);', s,
            '女王弹 FirePea 仍是 v216 的 10dps × 3s')
        self.assertIn('#define FIREPEA_BURN_DPS      10.0f', s)

    def test_splash_targets_do_not_burn(self):
        """原作 BuffBurn 在 hitTargetEventList，只作用于直击目标；
        溅射目标只吃二次伤害 + 红热，不该被顺手挂上燃烧。"""
        s = read(BATTLE_C)
        i = s.index('static void fire_pea_after_hit(')
        j = s.index('\n}\n', s.index('zombie_apply_red_heat(z, RED_HEAT_ORIG_SEC);', i))
        body = s[i:j]
        tail = body[body.index('int hit_col = zombie_col(hit->x);'):]
        self.assertNotIn('zombie_apply_burn', tail,
                         '溅射循环里不应再挂燃烧（原作只在直击目标上挂）')

    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_burn_timeline_probe(self):
        """真编译 battle_burn.h，模拟 2 秒：累计 20 伤害、两团火。"""
        h = read(BURN_H)
        h = re.sub(r'^#include .*$', '', h, flags=re.M)
        h = h.replace('#ifndef BATTLE_BURN_H', '').replace('#define BATTLE_BURN_H', '')
        h = h.replace('#endif /* BATTLE_BURN_H */', '')

        # 10/2 与女王的 10 这两个常量定义在 battle.c 里，按原文抽出来注入，
        # 这样探针用的就是线上数值，而不是测试里另抄一份。
        bc = read(BATTLE_C)
        defines = re.findall(
            r'^#define (FIREPEA_BURN_DPS|FIREPEAS_BURN_DPS|FIREPEAS_BURN_SEC)\s+\S+.*$',
            bc, flags=re.M)
        self.assertEqual(len(defines), 3, 'battle.c 里应有三条燃烧常量')
        defs = '\n'.join(re.findall(
            r'^#define (?:FIREPEA_BURN_DPS|FIREPEAS_BURN_DPS|FIREPEAS_BURN_SEC)\s+\S+.*$',
            bc, flags=re.M))

        c_src = r'''/* 由 test_fire_pea_burn_v235.py 从部署后源码抽出 battle_burn.h 生成。 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* battle_burn.h 只需要 Zombie 的这几个字段。 */
typedef struct {
    int used;
    int dying;
    float burn_t;
    float burn_dps;
    float burn_splat_t;
    float red_heat_t;
} Zombie;

__DEFS__

__BURN__

static int near(float a, float b, float eps) { return fabsf(a - b) <= eps; }

int main(void) {
    Zombie z;
    z.used = 1; z.dying = 0;
    z.burn_t = 0; z.burn_dps = 0; z.burn_splat_t = 0; z.red_heat_t = 0;

    /* 1) 参数：10dps 烧 2 秒 */
    zombie_apply_burn_vals(&z, FIREPEAS_BURN_DPS, FIREPEAS_BURN_SEC);
    if (!near(z.burn_t, 2.0f, 1e-5f)) return 1;
    if (!near(z.burn_dps, 10.0f, 1e-5f)) return 2;

    /* 2) 时间线：按 60fps 走 2.2 秒，累计伤害必须正好 20 */
    float total = 0.0f;
    int splats = 0, was_burning_flame = 0;
    for (int i = 0; i < 132; i++) {
        float step = zombie_burn_step(&z, 1.0f / 60.0f);
        total += step * 10.0f;
        int flame = zombie_burn_flame_frame(&z) >= 0.0f;
        if (flame && !was_burning_flame) splats++;
        was_burning_flame = flame;
    }
    if (!near(total, 20.0f, 0.05f)) { printf("total=%f\n", total); return 3; }
    if (!near(z.burn_t, 0.0f, 1e-4f)) return 4;
    if (splats != 2) { printf("splats=%d\n", splats); return 5; }

    /* 3) 女王弹那条 3 秒口径不受影响：10dps × 3s = 30 */
    z.burn_t = 0; z.burn_dps = 0; z.burn_splat_t = 0;
    zombie_apply_burn_vals(&z, FIREPEA_BURN_DPS, BURN_TIME_SEC);
    total = 0.0f;
    for (int i = 0; i < 200; i++)
        total += zombie_burn_step(&z, 1.0f / 60.0f) * 10.0f;
    if (!near(total, 30.0f, 0.05f)) return 6;

    printf("PASS v235 fire pea burn: 10x2=%.1f, queen 10x3=%.1f, splats=%d\n",
           20.0f, total, splats);
    return 0;
}
'''
        c_src = c_src.replace('__DEFS__', defs)
        c_src = c_src.replace('__BURN__', h)

        with tempfile.TemporaryDirectory(prefix='pvz-v235-') as tmp:
            c_path = Path(tmp) / 'probe.c'
            exe = Path(tmp) / 'probe'
            c_path.write_text(c_src, encoding='utf-8', errors='replace')
            cc = os.environ.get('CC', 'cc')
            cp = subprocess.run([cc, '-std=c11', '-O1', '-w', str(c_path),
                                 '-o', str(exe)], capture_output=True, text=True)
            self.assertEqual(cp.returncode, 0, 'gcc 编译失败:\n' + cp.stderr[:2000])
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0,
                             '探针断言失败（退出码 %d）:\n%s%s' %
                             (run.returncode, run.stdout, run.stderr))
            self.assertIn('PASS v235 fire pea burn', run.stdout)


if __name__ == '__main__':
    unittest.main()
