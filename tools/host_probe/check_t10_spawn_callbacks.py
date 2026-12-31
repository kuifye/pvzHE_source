#!/usr/bin/env python3
"""Host probe: extract and compile real Garg/Necromancer spawn callbacks."""
from pathlib import Path
import subprocess
import tempfile
import os

ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/"native/src/battle/battle_zombies.c"

def extract(s,signature):
    at=s.find(signature)
    if at<0: raise AssertionError("Production function not found: "+signature)
    begin=s.find("{",at)
    if begin<0: raise AssertionError("Missing function body")
    depth=0
    for i in range(begin,len(s)):
        if s[i]=="{": depth+=1
        if s[i]=="}":
            depth-=1
            if depth==0: return s[at:i+1]
    raise AssertionError("Unbalanced function "+signature)

HOST=r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#define ZOMBIE_COUNT 320
#define S(x) ((x)*1.0f)
#define W2SX(x) ((x)*1.0f)
#define CELL_W 80.0f
#define GRID_X 200.0f
#define NECRO_SKELETON "ZombieSkeleton"
#define NECRO_RISE_SEC 2.5f
#define GARG_IMP_LAND_MIN 4.0f
#define GARG_IMP_LAND_MAX 6.0f
#define GARG_IMP_START_Z 55.0f
#define GARG_IMP_ARC_Z 110.0f
#define GARG_IMP_ARC_SEC .4f
#define GARG_IMP_SEC_CELL .1f
typedef struct {
 int used,row,hypno,imp_thrown,throw_pending,eating,attacking,imp_fly;
 float x,rise_t,anim,imp_fly_t,imp_fly_x0,imp_fly_x1;
 float imp_fly_z,imp_fly_hi,imp_fly_dur;
} Zombie;
typedef struct {Zombie zombies[ZOMBIE_COUNT];} Game;
typedef struct {
 int (*spawn_zombie)(int,int,float);
 float (*rndf)(float,float);
} HostPlants;
typedef struct {HostPlants *plants;} HostEffects;
typedef struct {Game *world;HostEffects *effects;} BattleZombiesContext;
static Game *active_game;
static unsigned calls, fallback_calls;
static int next_slot,fail_first,has_imp=1,last_type,last_row;
static float last_x;
static int near(float a,float b){return fabsf(a-b)<.0001f;}
static float sample_rng(float a,float b){return a+(b-a)*.5f;}
static float necro_randf(float a,float b){return sample_rng(a,b);}
static int ztype_by_name(const char *name){
 if(!strcmp(name,"ZombieSkeleton"))return 3;
 if(!strcmp(name,"ZombieImp"))return has_imp?4:0;
 return 0;
}
static void zombie_hypnotize(Zombie *z){z->hypno=1;}
static int reserve(Game *g,int type,int row,float x){
 if(next_slot<0||next_slot>=ZOMBIE_COUNT)return -1;
 int i=next_slot++;
 g->zombies[i]=(Zombie){.used=1,.row=row,.x=x};
 last_type=type;last_row=row;last_x=x;
 return i;
}
static int host_spawn(int type,int row,float x){
 ++calls;
 if(fail_first && calls==1u)return -1;
 return reserve(active_game,type,row,x);
}
static int battle_zombies_spawn(Game *g,float (*rng)(float,float),
                                int type,int row,float x){
 assert(rng && near(rng(0,1),.5f));
 ++fallback_calls;
 return reserve(g,type,row,x);
}
''';
TEST=r'''
int main(void){
 Game world={0};active_game=&world;
 HostPlants plants={host_spawn,sample_rng};
 HostEffects effects={&plants};
 BattleZombiesContext ctx={&world,&effects};
 next_slot=200;
 assert(necro_spawn_zombie(&ctx,47,2,512.5f)==200);
 assert(calls==1&&fallback_calls==0&&last_type==47&&
        last_row==2&&near(last_x,512.5f));
 Zombie caster={.used=1,.row=3,.x=620.0f,.hypno=1};
 calls=0;next_slot=210;
 necro_summon_skeletons(&ctx,&caster);
 assert(calls==2&&last_type==3&&last_row==3);
 assert(near(world.zombies[210].x,520)&&near(world.zombies[211].x,500));
 assert(near(world.zombies[210].rise_t,2.5f)&&
        near(world.zombies[211].rise_t,2.5f));
 assert(world.zombies[210].hypno&&world.zombies[211].hypno);
 calls=0;fail_first=1;next_slot=220;
 necro_summon_skeletons(&ctx,&caster);
 assert(calls==2&&world.zombies[220].used&&
        near(world.zombies[220].x,500)&&world.zombies[220].hypno);
 fail_first=0;
 plants.spawn_zombie=NULL;fallback_calls=0;next_slot=230;
 caster.hypno=0;necro_summon_skeletons(&ctx,&caster);
 assert(fallback_calls==2&&world.zombies[230].used&&
        world.zombies[231].used&&!world.zombies[231].hypno);
 plants.spawn_zombie=host_spawn;next_slot=240;calls=0;
 Zombie garg={.used=1,.row=2,.x=600,.hypno=1,
              .throw_pending=1,.eating=1,.attacking=1};
 zombie_garg_release_imp(&ctx,&garg);
 Zombie *imp=&world.zombies[240];
 assert(calls==1&&last_type==4&&last_row==2);
 assert(garg.imp_thrown&&!garg.throw_pending&&imp->used&&imp->hypno);
 assert(imp->imp_fly&&near(imp->imp_fly_x0,last_x)&&
        near(imp->imp_fly_x0,572)&&imp->imp_fly_dur>.4f);
 assert(!imp->eating&&!imp->attacking&&imp->anim==0);
 calls=0;next_slot=-1;garg.imp_thrown=0;garg.throw_pending=1;
 zombie_garg_release_imp(&ctx,&garg);
 assert(calls==1&&garg.imp_thrown&&!garg.throw_pending);
 has_imp=0;calls=0;garg.imp_thrown=0;garg.throw_pending=1;
 zombie_garg_release_imp(&ctx,&garg);
 assert(calls==0&&garg.imp_thrown&&!garg.throw_pending);
 puts("T10 real summon/Garg callback probe PASS");
 return 0;
}
''';

def main():
    source=SRC.read_text(encoding="utf-8")
    funcs="\n".join(extract(source,sig) for sig in (
        "static int necro_spawn_zombie(",
        "static void necro_summon_skeletons(",
        "static void zombie_garg_release_imp("))
    with tempfile.TemporaryDirectory(prefix="t10_spawn_") as folder:
        c=Path(folder)/"probe.c"; exe=Path(folder)/"probe"
        c.write_text(HOST+"\n"+funcs+"\n"+TEST,encoding="utf-8")
        subprocess.run([os.environ.get("CC","cc"),"-std=c11","-O2",
          "-Wall","-Wextra","-Werror","-pedantic",str(c),"-lm","-o",
          str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

if __name__=="__main__":
    main()
