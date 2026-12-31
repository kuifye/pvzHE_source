"""Host check: squash waits for landing before applying its attack."""
import os,shutil,subprocess,tempfile,unittest
from pathlib import Path
from pvztool.paths import ROOT,native_source,native_include_flags
from pvztool.tests.check_plant_mechanics import MODULES
PROBE=r'''
#define main ignored_fixcheck_main
#include "fixcheck_plants.c"
#undef main
#include <assert.h>
/* v313：音频三个空桩已经由 fixcheck_plants.c 提供（并行实例补的，见那里的
 * 「音频与销毁」段）。这里再定义一遍就是 redefinition，编译直接失败 —
 * 留着注释说明为什么不再需要它们。 */
static void check(const char *name,int ice) {
    memset(&g,0,sizeof(g));g.rows=5;g.zombie_sequence=128;
    int type=type_by_name(name);assert(type>0);
    Plant *p=&g.plants[2][2][0];p->used=1;p->type=type;p->row=2;p->col=2;
    p->hp=p->max_hp=300;p->armed=1;p->melee_timer=30;
    int target=spawn_zombie(1,2,cell_cx(3)),other=spawn_zombie(1,4,cell_cx(7));
    assert(target>=0 && other>=0);
    BattlePlantEffects fx={.rnd=rnd,.rndf=rndf,.damage_zombie=damage_zombie,
      .damage_zombie_body=damage_zombie_body,.spawn_zombie=spawn_zombie,.damage_zombie_ash=damage_zombie};
    battle_plants_update(&g,0.02f,&fx);
    assert(p->squash_phase==1 && p->used && g.zombies[target].hp==1000);
    for(int i=0;i<50;i++)battle_plants_update(&g,0.02f,&fx);
    assert(p->squash_phase==1 && p->used && g.zombies[target].hp==1000);
    assert(p->visual_action.kind==PLANT_VISUAL_JUMP_UP);
    for(int i=0;i<50 && p->squash_phase!=2;i++)battle_plants_update(&g,0.02f,&fx);
    assert(p->squash_phase==2 && p->used && g.zombies[target].hp<1000);
    if(ice) assert(g.zombies[other].freeze>0.0f);
    else assert(g.zombies[other].freeze==0.0f);
    for(int i=0;i<30 && p->used;i++)battle_plants_update(&g,0.02f,&fx);
    assert(!p->used);
}
static void check_gloom_visual(void) {
    memset(&g,0,sizeof(g));g.rows=5;g.zombie_sequence=128;
    Plant *p=&g.plants[2][2][0];p->used=1;p->type=type_by_name("PlantGloomShroom");
    p->row=2;p->col=2;p->hp=p->max_hp=300;p->armed=1;
    int target=spawn_zombie(1,2,cell_cx(3));assert(target>=0);
    BattlePlantEffects fx={.rnd=rnd,.rndf=rndf,.damage_zombie=damage_zombie,
      .damage_zombie_body=damage_zombie_body,.spawn_zombie=spawn_zombie,.damage_zombie_ash=damage_zombie};
    for(int i=0;i<70;i++)battle_plants_update(&g,0.02f,&fx);
    assert(p->visual_action.kind==PLANT_VISUAL_ATTACK && g.zombies[target].hp==1000);
    for(int i=0;i<45;i++)battle_plants_update(&g,0.02f,&fx);
    assert(g.zombies[target].hp<1000);
}
int main(void){check("PlantSquash",0);check("PlantIceSquash",1);check("PlantSquashKing",0);
    check_gloom_visual();return 0;}
'''
class SquashSequence(unittest.TestCase):
 @unittest.skipUnless(shutil.which(os.environ.get("CC","cc")),"C compiler unavailable")
 def test_smash_occurs_at_landing(self):
  with tempfile.TemporaryDirectory() as td:
   p=Path(td);src=p/"probe.c";src.write_text(PROBE,encoding="utf-8")
   cmd=[os.environ.get("CC","cc"),"-std=c11","-O1",*native_include_flags(ROOT),
     "-I"+str(ROOT/"native/src/audio"),"-I"+str(ROOT/"tools/host_probe"),
     "-I"+str(ROOT/"tools/host_probe/stub"),str(src),
     *[str(native_source(m,ROOT)) for m in MODULES],"-lm","-o",str(p/"probe")]
   subprocess.run(cmd,check=True,capture_output=True)
   subprocess.run([str(p/"probe")],check=True,capture_output=True)
if __name__=="__main__":unittest.main()
