"""v146：冰炬 / 阳光 / 荧光 三株魅惑菇被补上（此前是纯摆设）。

用户 2026-11-09 报：「这三株要补的话是个小功能，补一下吧」。
根因不是缺数据也不是缺名单：`pb_hypno_oneshot()` 一直列着这三个名字，
缺的是 `pb_is_hypno()` —— 它只查覆盖表的 PBOV_HYPNO，而覆盖表里只有
`PlantHypnoShroom` 带这一位。结果三株被啃时走不进魅惑分支，只是站着。

补的时候顺带补齐各自的附魔（原作写在 Hypnoses 的 buff 参数里）：
  · Ice  ：被魅惑者死亡时整行 IceFire（1800 伤害 / 冻 3s / 减速 15s）
  · Sun  ：被魅惑者每 5s 掉 25 阳光（对应 SetupSunProduce）
  · Light：原作只给 BuffRadiance（光照 + 死亡同格 5s 眩晕），移植版没有
           光照系统与眩晕状态机，只保留翻阵营，见源码注释。
  · 其它魅惑植物（普通魅惑菇 / 魅惑大蒜 / 红眼菇）不得误挂附魔。
"""
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from pvztool.paths import ROOT, native_include_flags, native_source

ZOMBIES = ROOT / 'native/src/battle/battle_zombies.c'
BEHAVIOR = ROOT / 'native/src/gameplay/plant_behavior.c'

MODULES = ['battle_zombies.c', 'battle_damage.c', 'battle_plants.c', 'plant_visual_action.c',
           'battle_world.c', 'battle_common.c', 'battle_entities.c',
           'battle_projectiles.c', 'battle_collision.c', 'battle_projectile_policy.c',
           'battle_map.c', 'plant_behavior.c', 'animation_clip.c']


class HypnoShroomSource(unittest.TestCase):
    def test_is_hypno_covers_three_shrooms(self):
        s = BEHAVIOR.read_text(encoding='utf-8')
        body = s[s.find('int pb_is_hypno(int type)'):s.find('int pb_is_garg_spawn(int type)')]
        for name in ('PlantHypnoShroomIce', 'PlantHypnoShroomSun', 'PlantHypnoShroomLight'):
            self.assertIn('"%s"' % name, body, '%s 仍不会魅惑' % name)

    def test_buff_macros_declared_before_use(self):
        s = ZOMBIES.read_text(encoding='utf-8')
        self.assertLess(s.find('#define HYPNO_BUFF_SUN'),
                        s.find('static int zombie_try_hypno_reaction('),
                        '附魔宏定义在使用点之后，编译会 undeclared')

    def test_buff_targets_are_plant_specific(self):
        s = ZOMBIES.read_text(encoding='utf-8')
        self.assertIn('strcmp(pn, "PlantHypnoShroomSun")', s)
        self.assertIn('strcmp(pn, "PlantHypnoShroomIce")', s)
        # 附魔位只在被啃支里赋值，且仍受 v145 睡眠门约束
        self.assertIn('!target->asleep && pb_is_hypno(target->type)', s)


class HypnoShroomProbe(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_probe(self):
        with tempfile.TemporaryDirectory(prefix='pvz-hypno-buff-') as tmp:
            exe = Path(tmp) / 'hypno-buff-probe'
            cmd = [os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-w',
                   '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                   *native_include_flags(ROOT),
                   '-I' + str(ROOT / 'native/src/audio'),
                   '-I' + str(ROOT / 'tools/host_probe/stub'),
                   str(ROOT / 'tools/host_probe/hypno_buff_probe.c'),
                   *[str(native_source(m, ROOT)) for m in MODULES],
                   '-lm', '-o', str(exe)]
            subprocess.run(cmd, check=True, capture_output=True)
            out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
        self.assertIn('case1 sun_shroom hypno=1 plant_used=0 buff=1', out)
        self.assertIn('case1 after7s suns=1 total=25', out)
        self.assertIn('case1 after32s suns=6 total=150', out)
        self.assertIn('case2 plain_shroom hypno=1 buff=0', out)
        self.assertIn('case3 light_shroom hypno=1 plant_used=0 buff=0', out)
        self.assertIn('row3_hp=3000 ally_hp=200', out)   # 只烧敌方、且只烧整行
        self.assertIn('PASS v146', out)


if __name__ == '__main__':
    unittest.main()
