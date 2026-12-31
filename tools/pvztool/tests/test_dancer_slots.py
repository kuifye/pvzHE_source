"""Exercise dancer slot tracking against the real battle update."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from pvztool.paths import ROOT, native_include_flags, native_source


class DancerSlots(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC', 'cc')), 'C compiler unavailable')
    def test_missing_slots_are_replaced_without_duplicate_spawns(self):
        modules = ['battle_zombies.c', 'battle_damage.c', 'battle_plants.c', 'plant_visual_action.c',
                   'battle_world.c', 'battle_common.c', 'battle_entities.c',
                   'battle_projectiles.c', 'battle_collision.c',
                   'battle_projectile_policy.c', 'plant_behavior.c', 'animation_clip.c']
        with tempfile.TemporaryDirectory(prefix='pvz-dancer-') as tmp:
            exe = Path(tmp) / 'dancer-probe'
            cmd = [os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-Wall', '-Wextra',
                   '-Wno-unused-parameter', '-Wno-unused-function', '-Wno-unused-const-variable',
                   *native_include_flags(ROOT), str(ROOT / 'tools/host_probe/dancer_slots_probe.c'),
                   str(ROOT / 'tools/host_probe/fixtures/battle_zombies_legacy.c'),
                   *[str(native_source(module, ROOT)) for module in modules], '-lm', '-o', str(exe)]
            subprocess.run(cmd, check=True, capture_output=True)
            subprocess.run([str(exe)], check=True, capture_output=True)


if __name__ == '__main__':
    unittest.main()
