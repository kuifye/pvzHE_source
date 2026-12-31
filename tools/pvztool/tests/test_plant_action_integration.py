"""Check the real battle update aligns the pea shot with its visual event."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from pvztool.paths import ROOT, native_include_flags, native_source

class PlantActionIntegration(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_attack_timeline_tracks_existing_shot(self):
        modules=['battle_zombies.c','battle_damage.c','battle_plants.c','plant_visual_action.c',
                 'battle_world.c','battle_common.c','battle_entities.c','battle_projectiles.c',
                 'battle_collision.c','battle_projectile_policy.c','plant_behavior.c','animation_clip.c']
        with tempfile.TemporaryDirectory() as tmp:
            exe=Path(tmp)/'probe'
            cmd=[os.environ.get('CC','cc'),'-std=c11','-O1','-Wall','-Wextra',
                 '-Wno-unused-parameter','-Wno-unused-function','-Wno-unused-const-variable',
                 *native_include_flags(ROOT),str(ROOT/'tools/host_probe/plant_action_probe.c'),
                 str(ROOT/'tools/host_probe/fixtures/battle_zombies_legacy.c'),
                 *[str(native_source(m,ROOT)) for m in modules],'-lm','-o',str(exe)]
            subprocess.run(cmd,check=True,capture_output=True)
            subprocess.run([str(exe)],check=True,capture_output=True)

if __name__=='__main__': unittest.main()
