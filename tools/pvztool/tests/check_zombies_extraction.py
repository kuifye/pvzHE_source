"""Frozen zombie phase versus production; host animation metadata adapters."""
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile
from pvztool.paths import ROOT, native_source, native_include_flags
FIXTURE_SHA = "15ea72eefe55f91319a7124948332a03c744f02223db8eb269ab9cf05f7da72a"

def check():
    fixture=ROOT/'tools/host_probe/fixtures/battle_zombies_legacy.c'
    assert hashlib.sha256(fixture.read_text(encoding='utf-8').encode()).hexdigest()==FIXTURE_SHA
    with tempfile.TemporaryDirectory(prefix='pvz-zombies-') as td:
        exe=Path(td)/'probe'
        modules=['battle_zombies.c','battle_damage.c','battle_plants.c', 'plant_visual_action.c','battle_world.c','battle_entities.c',
                 'battle_projectiles.c','battle_collision.c','battle_projectile_policy.c','plant_behavior.c','animation_clip.c']
        subprocess.run([os.environ.get('CC','cc'),'-std=c11',os.environ.get('PVZ_TEST_OPT','-O1'),'-g',
          '-Wall','-Wextra','-Werror','-Wno-unused-parameter','-Wno-unused-function','-Wno-unused-const-variable',
          '-fsanitize=address,undefined',*native_include_flags(ROOT),
          str(ROOT/'tools/host_probe/zombies_probe.c'),str(fixture),
          *[str(native_source(m, ROOT)) for m in modules],'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__=='__main__':check()
