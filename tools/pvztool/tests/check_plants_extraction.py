"""Frozen pre-migration implementation versus production plant module, host only.
The fixture includes pending mechanisms, so it deliberately uses the actual
pre-extraction workspace rather than an older Git commit with different rules.
"""
import hashlib
import os
import re
from pathlib import Path
import subprocess
import tempfile
from pvztool.paths import ROOT, native_source, native_include_flags
FIXTURE_SHA = "171c90acd724d98fb414be6976a04ae9ae2359288a9a3f2c8d28c41291d28fe4"

def check():
    fixture=ROOT/'tools/host_probe/fixtures/battle_plants_legacy.c'
    assert hashlib.sha256(fixture.read_text(encoding='utf-8').encode()).hexdigest()==FIXTURE_SHA
    with tempfile.TemporaryDirectory(prefix='pvz-plants-') as td:
        td=Path(td);exe=td/'probe'
        # The behavior library has a private random stream. Give the frozen
        # reference its own copy, just like its original translation unit.
        def legacy(text):return re.sub(r'\bpb_\w+\b',lambda m:'legacy_'+m.group(),text)
        ref=td/'legacy_plants.c';ref.write_text(legacy(fixture.read_text(encoding='utf-8')),encoding='utf-8')
        for name in ['plant_behavior.c','plant_behavior.h','plant_behavior_overrides.h']:
            (td/name).write_text(legacy((native_source(name, ROOT)).read_text(encoding='utf-8')),encoding='utf-8')
        modules=['battle_plants.c', 'plant_visual_action.c','battle_world.c','battle_entities.c','battle_projectile_policy.c','plant_behavior.c']
        subprocess.run([os.environ.get('CC','cc'),'-std=c11',os.environ.get('PVZ_TEST_OPT','-O1'),'-g',
          '-Wall','-Wextra','-Werror','-Wno-unused-parameter','-Wno-unused-function','-Wno-unused-const-variable','-fsanitize=address,undefined',
          *native_include_flags(ROOT),str(ROOT/'tools/host_probe/plants_probe.c'),str(ref),str(td/'plant_behavior.c'),
          *[str(native_source(m, ROOT)) for m in modules],'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__=='__main__':check()
