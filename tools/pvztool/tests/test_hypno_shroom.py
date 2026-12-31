"""魅惑菇系「被啃」分支：菇用完即毁、大蒜留着继续魅惑、红眼菇仍旧换巨人。

用户 2026-11-06 报：「僵尸吃了诱惑菇会被魅惑，但魅惑菇不消失，可以无限魅惑」。
原作 TowerDefensePlantHypnoShroom.cs:46-53 在 Hypnoses() 之后立刻 Destroy()，
魅惑大蒜则没有（只有 Smash/Chomp 才死）。
"""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

from pvztool.paths import ROOT, native_include_flags, native_source


class HypnoShroom(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_one_shot_hypno_plants(self):
        modules = ['battle_zombies.c', 'battle_damage.c', 'battle_plants.c', 'plant_visual_action.c',
                   'battle_world.c', 'battle_common.c', 'battle_entities.c',
                   'battle_projectiles.c', 'battle_collision.c', 'battle_projectile_policy.c',
                   'battle_map.c', 'plant_behavior.c', 'animation_clip.c']
        with tempfile.TemporaryDirectory(prefix='pvz-hypno-') as tmp:
            exe = Path(tmp) / 'hypno-probe'
            cmd = [os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-w',
                   '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                   *native_include_flags(ROOT),
                   '-I' + str(ROOT / 'native/src/audio'),
                   '-I' + str(ROOT / 'tools/host_probe/stub'),
                   str(ROOT / 'tools/host_probe/hypno_probe.c'),
                   *[str(native_source(module, ROOT)) for module in modules],
                   '-lm', '-o', str(exe)]
            subprocess.run(cmd, check=True, capture_output=True)
            out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
        self.assertIn('case1 shroom hypno=1 plant_used=0', out)
        self.assertIn('case2 second_zombie hypno=0', out)
        self.assertIn('case3 garlic hypno=1 plant_used=1', out)
        self.assertIn('case4 garg shroom hypno=1 plant_used=0 type_is_garg=1', out)
        self.assertIn('PASS hypno shroom is one-shot', out)


if __name__ == '__main__':
    unittest.main()
