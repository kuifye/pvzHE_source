"""Host simulation for once-only explosion timing and generated effects."""
import os,shutil,subprocess,tempfile,unittest
from pathlib import Path
from pvztool.paths import ROOT, native_source, native_include_flags
from pvztool.tests.check_plant_mechanics import MODULES

PROBE=r'''
#define main ignored_fixcheck_main
#include "fixcheck_plants.c"
#undef main
#include <assert.h>
static int sound_count;
void audio_sfx_play(const char *name){(void)name;++sound_count;}
void audio_sfx_play_pick(const char *name,int count){(void)name;(void)count;}
const char *audio_sfx_explode_for(const char *name,int fire){(void)name;(void)fire;return "explode";}
static void check(const char *name,int wanted_kind,int wanted_count) {
    memset(&g,0,sizeof(g));g.rows=5;g.zombie_sequence=128;sound_count=0;
    int type=type_by_name(name);assert(type>0);
    Plant *p=&g.plants[2][2][0];p->used=1;p->type=type;p->row=2;p->col=2;
    p->hp=p->max_hp=300;p->armed=1;p->explode_timer=pb_explode_fuse(type);
    int zi=spawn_zombie(1,2,cell_cx(3));assert(zi>=0);
    BattlePlantEffects fx={.rnd=rnd,.rndf=rndf,.damage_zombie=damage_zombie,
        .damage_zombie_body=damage_zombie_body,.spawn_zombie=spawn_zombie,.damage_zombie_ash=damage_zombie};
    battle_plants_update(&g,0.02f,&fx);
    assert(p->used && p->exploding && g.zombies[zi].hp==1000 && sound_count==0);
    for(int i=0;i<200 && p->used;i++)battle_plants_update(&g,0.02f,&fx);
    assert(!p->used && g.zombies[zi].hp<1000 && sound_count==1);
    int count=0;for(int i=0;i<IMPACT_POOL_MAX;i++)if(g.impacts[i].kind==wanted_kind)count++;
    assert(count==wanted_count);
    if(wanted_kind==14) {
        int now=0,delayed=0;for(int i=0;i<IMPACT_POOL_MAX;i++)if(g.impacts[i].kind==14)
            {if(g.impacts[i].age==0)now++;else if(g.impacts[i].age<0)delayed++;}
        assert(now>0 && delayed>0);
    }
}
static void check_imitater_wallnut(void) {
    memset(&g,0,sizeof(g));g.rows=5;g.zombie_sequence=128;sound_count=0;
    int type=type_by_name("PlantImitaterW");assert(type>0);
    Plant *p=&g.plants[2][2][0];p->used=1;p->type=type;p->row=2;p->col=2;p->slot=0;
    p->hp=p->max_hp=4000;p->armed=1;p->explode_timer=pb_explode_fuse(type);
    int zi=spawn_zombie(1,2,cell_cx(3));assert(zi>=0);
    BattlePlantEffects fx={.rnd=rnd,.rndf=rndf,.damage_zombie=damage_zombie,
      .damage_zombie_body=damage_zombie_body,.spawn_zombie=spawn_zombie,.damage_zombie_ash=damage_zombie};
    for(int i=0;i<200 && p->type==type;i++)battle_plants_update(&g,0.02f,&fx);
    assert(p->used && p->type!=type && g.zombies[zi].hp==1000 && sound_count==0);
    int clouds=0;for(int i=0;i<IMPACT_POOL_MAX;i++)if(g.impacts[i].kind==19)clouds++;
    assert(clouds==1);
}
int main(void){check("PlantCherryBomb",13,1);check("PlantJalapeno",14,9);
    check("PlantJalaCherryBomb",14,27);check_imitater_wallnut();return 0;}
'''

class ExplosionPresentation(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get("CC","cc")),"C compiler unavailable")
    def test_damage_sound_and_effect_commit_together(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td);src=p/"probe.c";src.write_text(PROBE,encoding="utf-8")
            cmd=[os.environ.get("CC","cc"),"-std=c11","-O1",
                 *native_include_flags(ROOT),"-I"+str(ROOT/"native/src/audio"),
                 "-I"+str(ROOT/"tools/host_probe"),"-I"+str(ROOT/"tools/host_probe/stub"),
                 str(src),*[str(native_source(m,ROOT)) for m in MODULES],"-lm","-o",str(p/"probe")]
            subprocess.run(cmd,check=True,capture_output=True)
            subprocess.run([str(p/"probe")],check=True,capture_output=True)
if __name__=="__main__":unittest.main()
