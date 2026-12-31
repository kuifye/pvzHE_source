"""Compare interaction state and scene-flow ordering against frozen input code."""
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile
from pvztool.paths import ROOT, native_source, native_include_flags
FIXTURE_SHA = "3a0b40817c347e57aa99795f8ba49804c1ba13bb9b93d6aaab74437ee20bcf79"

def check():
    fixture=ROOT/'tools/host_probe/fixtures/battle_input_legacy.c'
    assert hashlib.sha256(fixture.read_text(encoding='utf-8').encode()).hexdigest()==FIXTURE_SHA
    with tempfile.TemporaryDirectory(prefix='pvz-input-') as td:
        exe=Path(td)/'probe'
        subprocess.run([os.environ.get('CC','cc'),'-std=c11',os.environ.get('PVZ_TEST_OPT','-O1'),'-g',
          '-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-const-variable','-fsanitize=address,undefined',
          *native_include_flags(ROOT),'-I'+str(ROOT/'tools/host_probe'),str(ROOT/'tools/host_probe/input_probe.c'),
          str(fixture),str(native_source('battle_actions.c', ROOT)),str(native_source('battle_input.c', ROOT)),
          str(native_source('plant_behavior.c', ROOT)),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__=='__main__':check()
