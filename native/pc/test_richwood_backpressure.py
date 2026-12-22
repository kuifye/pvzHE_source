"""Production chest collision, partial bursts and pressure retries on a full board."""
from pathlib import Path
import os
import subprocess as sp
import sys
import tempfile

native=Path(__file__).resolve().parents[1]
src=native/"src"
battle=src/"battle"
logic=(battle/"battle.c").read_text()
start=logic.index("battle_richwood_on_hit(&g, b, z);")
guard=logic[start:logic.index("/* v200", start)]
assert logic.index("battle_richwood_retry(&g, dt);") < logic.index("battle_plants_update(&g, dt,")

code=r'''
#include <assert.h>
#include <stdio.h>
#include "battle_richwood.c"
#include "battle_projectiles.c"
Game g;
const TowerDefenseLevelConfig *g_level;
float CAM_X=0,CAM_Y=0,GRID_X=248,GRID_Y=75,CELL_W=80,CELL_H=98;
int battle_grid_cols(void){return g.cols;}
void audio_sfx_play_pick(const char *key,int n){(void)key;(void)n;}
static int damage_hits;
static void hit(Bullet*b,Zombie*z){
    '''+guard+r'''
    ++damage_hits;z->hp-=b->dmg;b->used=0;
}
static const BattleProjectileEffects effects={.hit=hit};
static void eq(float x,float y){assert(fabsf(x-y)<.001f);}
static int count_child(void){
    unsigned mask=0;int count=0;
    for(int i=0;i<BULLET_COUNT;++i){
        Bullet *b=&g.bullets[i];
        if(!b->used||b->chest_cd!=RICHWOOD_COLLECT_NEVER || b->dmg<100 || b->dmg>105)continue;
        int k=(int)b->dmg-100;
        assert(!(mask&(1u<<k)));mask|=1u<<k;++count;
        assert(!b->chest_bullet && b->row==1 && !richwood_collectable(b));
        assert(b->fire==(k%2) && b->air_hit==1);
        eq(b->x,450.f+S((k-2.5f)*3.f));eq(b->y,150.f+S(((k%3)-1)*6.f));
    }
    assert(mask==(1u<<count)-1);
    return count;
}
static void setup(int free_slots, int busy){
    memset(&g,0,sizeof(g));g.rows=5;g.cols=9;
    damage_hits=0;
    for(int i=0;i<BULLET_COUNT-free_slots;i++)
        g.bullets[i]=(Bullet){.used=1,.row=4,.ptype=1,.speed=300};
    for(int i=0;i<busy;i++){
        RichwoodPending *q=&g.richwood_pending[i];
        q->t=.5f;q->n=3;q->row=2;
        for(int j=0;j<3;j++)q->shot[j]=(ChestStored){1,0,20};
    }
    Bullet *b=&g.bullets[0];
    *b=(Bullet){.used=1,.row=1,.chest_bullet=1,.chest_n=6,.ptype=chest_ptype(),
                .dmg=60,.speed=300,.dir=1,.x=450,.y=150,.hit_radius=20};
    for(int j=0;j<6;j++)
        b->chest[j]=(ChestStored){1,CHEST_FLAG_AIR_HIT|(j%2),100+j};
    g.zombies[0]=(Zombie){.used=1,.row=1,.type=ztype_by_name("ZombieNormal"),
                          .generation=21,.x=450,.hp=1000,.max_hp=1000};
}
static void scenario(int free_slots,int busy){
    setup(free_slots,busy);
    BattleProjectileWorld world=battle_projectile_world(g.bullets,g.zombies);
    Bullet *b=&g.bullets[0];Zombie *z=&g.zombies[0];
    int held=busy==4 || (busy==3 && free_slots<3);
    update_straight(&world,b,0,&effects);
    if(held){
        assert(b->used && b->chest_n==6 && b->chest_bullet && !b->speed);
        for(int i=0;i<15;i++){richwood_target_upkeep(&g,b);update_straight(&world,b,.01f,&effects);}
        assert(!damage_hits && !count_child() && !z->push_t && z->hp==1000 && b->x==450);
        /* Let the existing batches actually drain before retrying this contact. */
        for(int i=1;i<=3*busy;i++)g.bullets[i].used=0;
        richwood_pending_update(&g,.51f);
        for(int i=1;i<=3*busy;i++)assert(g.bullets[i].used && g.bullets[i].dmg==20);
        update_straight(&world,b,.01f,&effects);
    }
    assert(!b->used && !b->chest_bullet && !b->chest_n && z->hp==940 && damage_hits==1);
    assert(z->push_t>.09f && count_child()==(free_slots<3?free_slots:3));
    /* Reuse the host immediately with unrelated content; delayed fire must not alias it. */
    *b=(Bullet){.used=1,.ptype=2,.dmg=77,.row=3};
    static Game save;
    memcpy(&save,&g,sizeof(g));memset(&g,0,sizeof(g));memcpy(&g,&save,sizeof(g));
    int next=24;
    while(count_child()<3){
        int n=count_child();
        g.bullets[next++].used=0;
        battle_richwood_retry(&g,.01f);
        assert(count_child()==n+1);
    }
    richwood_pending_update(&g,.19f);assert(count_child()==3);
    richwood_pending_update(&g,.011f);
    while(count_child()<6){
        int n=count_child();
        g.bullets[next++].used=0;
        battle_richwood_retry(&g,.01f);
        assert(count_child()==n+1);
    }
    battle_richwood_retry(&g,.01f);
    assert(b->used && b->ptype==2 && b->dmg==77 && count_child()==6 && damage_hits==1);
}
int main(void){
    for(int n=0;n<=6;n++)for(int k=0;k<=4;k++)scenario(n,k);
    setup(0,4);Bullet*b=&g.bullets[0];
    battle_richwood_on_hit(&g,b,&g.zombies[0]);assert(!b->speed);
    g.zombies[0].generation++;
    richwood_target_upkeep(&g,b);
    assert(b->speed==300 && !b->has_target && b->chest_n==6);
    setup(0,0);
    g.richwood_pending[0].n=3; /* stale count in a vacant slot */
    g.richwood_pending[2].t=1.f/60.f;g.richwood_pending[2].n=1;
    g.richwood_pending[2].shot[0]=(ChestStored){1,0,20};
    g.bullets[10].used=0;
    battle_richwood_retry(&g,.005f);assert(!g.bullets[10].used);
    for (int i=0;i<BULLET_COUNT;++i)g.bullets[i].chest_bullet=1;
    Plant p={.used=1,.chest_n=6};
    assert(!richwood_fire(&g,&p,1,1,450,chest_ptype()) && p.chest_n==6);
    puts("PASS 35 pool/queue combinations; one impact; six unique children; retry positions; slot reuse, restore and held target loss");
}
'''
inc=[src,native/"pc/perf/platform/include"]+[src/x for x in "battle animation rendering gameplay scenes audio debug platform zen".split()]
files=[battle/("battle_"+s+".c") for s in ("common","entities","projectile_policy","world","collision","zombie_row_index")]
flags=["-std=gnu11","-O1","-ffunction-sections","-fdata-sections","-Wno-comment",
       "-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections"]
if os.environ.get("SANITIZE"):
    flags+=["-fsanitize=address,undefined","-fno-omit-frame-pointer"]
with tempfile.TemporaryDirectory() as td:
    exe=Path(td)/"pressure"
    sp.run([os.getenv("CC","cc"),*flags,*["-I"+str(d) for d in inc],
            "-x","c","-",*files,"-lm","-o",exe],input=code,text=True,check=True)
    sp.run([exe],cwd=td,check=True)
