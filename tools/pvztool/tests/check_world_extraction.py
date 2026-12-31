"""Compare world phases with immutable pre-extraction source, host only."""
import os
from pathlib import Path
import subprocess
import tempfile
from pvztool.paths import ROOT, native_source, native_include_flags
BASELINE = '8a8e80c1a832e4a25010f148fceba367bb54100d'

def check():
    source = subprocess.check_output(['git','-C',str(ROOT),'show',BASELINE+':native/src/battle.c']).decode('utf-8')
    def phase(start,end):
        a=source.index(start,source.index('static void battle_tick'));b=source.index(end,a)
        return source[a:b]
    a=source.index('static void spawn_sun(float');b=source.index('\n}\n',a)+3
    reference='#include <math.h>\n#include "battle_world.h"\n#include "battle_geometry.h"\nextern const TowerDefenseLevelConfig *g_level;\nfloat rndf(float,float);\n'
    reference+=source[a:b].replace('static void spawn_sun','void legacy_spawn_sun')+'\n'
    bodies={
      'sky':phase('\t/* --- 天空阳光 --- */','\t/* --- 冷却 --- */').replace('\tstatic float sky_timer = 0;\n','').replace('sky_timer','(*sky_timer)').replace('spawn_sun(','legacy_spawn_sun('),
      'cooldowns':phase('\t/* --- 冷却 --- */','\t/* --- 波次 --- */'),
      'mowers':phase('\t/* --- 割草机 --- */','    /* Projectile phase'),
      'pickups':phase('\t/* --- 阳光 --- */','\t/* --- 胜利 --- */'),
      'result':phase('\t/* --- 胜利 --- */','\n}\n')}
    for name,body in bodies.items():
        args='float dt, float *sky_timer' if name=='sky' else ('void' if name=='result' else 'float dt')
        reference+='void legacy_'+name+'('+args+') {\n'+body+'}\n'
    with tempfile.TemporaryDirectory(prefix='pvz-world-') as td:
        td=Path(td);ref=td/'legacy.c';ref.write_text(reference,encoding='utf-8');exe=td/'probe'
        subprocess.run([os.environ.get('CC','cc'),'-std=c11',os.environ.get('PVZ_TEST_OPT','-O1'),'-g',
          '-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-unused-const-variable','-fsanitize=address,undefined',
          *native_include_flags(ROOT),str(ROOT/'tools/host_probe/world_probe.c'),
          str(native_source('battle_world.c', ROOT)),str(ref),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__=='__main__':check()
