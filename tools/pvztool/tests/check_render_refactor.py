"""Compare full render command streams against the frozen pre-refactor renderer.
Host drawing adapters record parameters; this does not compare rendered pixels.
"""
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile
from pvztool.paths import ROOT, native_source, native_include_flags
FIXTURE_SHA = "a443790e4b1184162f079d258dc712081f008e6d614818ad4026ecd69a3167f9"

def check():
    fixture=ROOT/'tools/host_probe/fixtures/battle_render_legacy.c'
    assert hashlib.sha256(fixture.read_text(encoding='utf-8').encode()).hexdigest()==FIXTURE_SHA
    with tempfile.TemporaryDirectory(prefix='pvz-render-') as td:
        exe=Path(td)/'probe'
        subprocess.run([os.environ.get('CC','cc'),'-std=c11',os.environ.get('PVZ_TEST_OPT','-O1'),'-g',
          '-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-const-variable',
          '-fsanitize=address,undefined','-I'+str(ROOT/'tools/host_probe/render_stubs'),
          *native_include_flags(ROOT),str(ROOT/'tools/host_probe/render_probe.c'),str(fixture),
          str(native_source('battle_render.c',ROOT)),str(native_source('plant_behavior.c',ROOT)),
          '-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__=='__main__':check()
