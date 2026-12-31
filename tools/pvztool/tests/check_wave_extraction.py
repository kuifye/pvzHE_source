"""Host differential probe for wave state, RNG consumption and spawn order."""
import os
from pathlib import Path
import subprocess
import tempfile
from pvztool.paths import ROOT, native_source, native_include_flags
BASELINE = '8a8e80c1a832e4a25010f148fceba367bb54100d'

def check():
    source = subprocess.check_output(['git', '-C', str(ROOT), 'show', BASELINE + ':native/src/battle.c']).decode('utf-8')
    a = source.index('\t/* --- 波次 --- */', source.index('static void battle_tick('))
    b = source.index('\t/* --- 植物 --- */', a)
    reference = '\n'.join([
        '#include "battle_wave.h"', '#include "battle_geometry.h"',
        'extern const TowerDefenseLevelConfig *g_level;',
        'unsigned int rnd(void); int ztype_from_name(const char*); int spawn_zombie(int,int,float);',
        'static int line_ok(int row) { if(row<0 || row>=ROWS) return 0; if(!g_level) return 1; return (g_level->lineMask>>row)&1; }',
        'void legacy_wave_update(float dt) {', source[a:b], '}'])
    with tempfile.TemporaryDirectory(prefix='pvz-wave-') as temp:
        temp = Path(temp)
        ref = temp / 'legacy.c'
        ref.write_text(reference, encoding='utf-8')
        exe = temp / 'probe'
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', os.environ.get('PVZ_TEST_OPT', '-O1'),
                        '-g', '-Wall', '-Wextra', '-Werror', '-Wno-unused-function', '-Wno-unused-const-variable',
                        '-fsanitize=address,undefined', *native_include_flags(ROOT),
                        str(ROOT/'tools/host_probe/wave_probe.c'), str(native_source('battle_wave.c', ROOT)),
                        str(ref), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == '__main__':
    check()
