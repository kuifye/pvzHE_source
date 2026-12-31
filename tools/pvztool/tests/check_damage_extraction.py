"""Production damage/death versus an immutable source baseline; host only."""
import os
from pathlib import Path
import re
import subprocess
import tempfile
from pvztool.paths import ROOT, native_source, native_include_flags
BASELINE='db4e2259e63168192c29cfb13f22cceaf77724ef'

def function(source,name):
    m=re.search(r'^static (?:inline )?[^\n]+\b'+re.escape(name)+r'\([^;\n]*\)\s*\{',source,re.M)
    if not m:raise ValueError('Baseline function missing: '+name)
    start=source.index('{',m.start());depth=1;end=start+1
    while depth:
        if source[end]=='{':depth+=1
        if source[end]=='}':depth-=1
        end+=1
    return source[m.start():end]

def check():
    source=subprocess.check_output(['git','-C',str(ROOT),'show',BASELINE+':native/src/battle.c']).decode('utf-8')
    names=['zombie_land','zombie_check_arm_loss','zombie_start_death','damage_zombie','damage_zombie_body']
    reference='#include "battle_internal.h"\n#include "zombie_sprite.h"\n#include "orig/td_zombie.h"\n'
    reference+='void zombie_throw_part(Zombie*,int);\nint spawn_zombie(int,int,float);\nvoid zombie_update_parts(Zombie*,float);\n'
    reference+=function(source,'zdef_of')+'\n'+function(source,'zdef')+'\n'+function(source,'ztype_by_name')+'\n'
    reference+=re.search(r'^#define ZDIE_MAX[^\n]+',source,re.M).group()+'\n'
    for name in names:reference+=function(source,name).replace('static void ','void ',1)+'\n'
    for name in names:reference=re.sub(r'\b'+name+r'\b','legacy_'+name,reference)
    reference+=function(source,'bullet_hit').replace('static void bullet_hit','void legacy_bullet_hit',1).replace('damage_zombie(', 'legacy_damage_zombie(')+'\n'
    a=source.index('if (z->dying) {',source.index('/* --- 僵尸 --- */'));brace=source.index('{',a);end=brace+1;depth=1
    while depth:
        if source[end]=='{':depth+=1
        if source[end]=='}':depth-=1
        end+=1
    body=source[brace+1:end-1].replace('continue;','return 1;')
    reference+='int legacy_update_death(Zombie *z,float dt) { if(!z||!z->used||!z->dying)return 0;'+body+'}\n'
    with tempfile.TemporaryDirectory(prefix='pvz-damage-') as td:
        td=Path(td);ref=td/'legacy.c';ref.write_text(reference,encoding='utf-8');exe=td/'probe'
        subprocess.run([os.environ.get('CC','cc'),'-std=c11',os.environ.get('PVZ_TEST_OPT','-O1'),'-g','-Wall','-Wextra','-Werror',
                        '-Wno-unused-function','-Wno-unused-const-variable','-fsanitize=address,undefined',
                        *native_include_flags(ROOT),str(ROOT/'tools/host_probe/damage_probe.c'),
                        str(native_source('battle_damage.c', ROOT)),str(ref),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
if __name__=='__main__':check()
