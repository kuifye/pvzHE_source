"""Compare unchanged projectile modes against an immutable legacy Git phase.
Tracking identity and lifecycle policies have direct regression cases.
The legacy comparison only covers short in-bounds motion, excluding TTL fields.
Run on a host with Git and a C11 compiler; no SDK, game assets or Vita stubs.
"""
import os
from pathlib import Path
import subprocess
import tempfile
from pvztool.paths import ROOT, native_source, native_include_flags
BASELINE='bc2771a6b780787bbe8b7d5b7bc7d1706f752769'

def check():
    source=subprocess.check_output(['git','-C',str(ROOT),'show',BASELINE+':native/src/battle.c']).decode('utf-8')
    a=source.index('\t/* --- 子弹 --- */',source.index('static void battle_tick('))
    b=source.index('\t/* --- 阳光 --- */',a)
    ga=source.index('/* ---------------- 坐标 ---------------- */');gb=source.index('/* 撑杆跳：',ga)
    reference='#include <math.h>\n#include <stdlib.h>\n#include "battle_internal.h"\n'
    reference+='void bullet_hit(Bullet*,Zombie*);\nvoid damage_zombie(Zombie*,float);\nvoid damage_zombie_body(Zombie*,float);\n'
    reference+=source[ga:gb]+'void legacy_projectiles_update(float dt) {\n'+source[a:b]+'}\n'
    with tempfile.TemporaryDirectory(prefix='pvz-projectiles-') as td:
        td=Path(td);ref=td/'legacy.c';ref.write_text(reference,encoding='utf-8')
        exe=td/'probe'
        subprocess.run([os.environ.get('CC','cc'),'-std=c11',os.environ.get('PVZ_TEST_OPT','-O1'),'-g','-Wall','-Wextra',
                        '-Werror','-Wno-unused-function','-Wno-unused-const-variable',
                        '-fsanitize=address,undefined',*native_include_flags(ROOT),
                        str(ROOT/'tools/host_probe/projectiles_probe.c'),
                        str(native_source('battle_projectiles.c', ROOT)),str(native_source('battle_gloom.c', ROOT)),str(native_source('battle_collision.c', ROOT)),str(native_source('battle_entities.c', ROOT)),str(native_source('battle_projectile_policy.c', ROOT)),str(ref),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
if __name__=='__main__':check()
