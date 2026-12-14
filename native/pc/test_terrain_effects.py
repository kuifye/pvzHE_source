"""Run the live lantern, cat, smash and Boss emitters with a headless lawn."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / 'src'
include = [native/'pc/perf/platform/include', src]
include.extend(src / p for p in 'animation battle rendering gameplay scenes audio debug platform zen'.split())
probe = r'''
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include "battle_plant_lantern.c"
#include "battle_zombie_fire.c"
#include "battle_zombie_fire_projectile.c"
#include "battle_zombie_boss.c"
#include "battle_zombie_melee_attack.c"
Game g;
float CAM_X=91.0f, CAM_Y=0, GRID_X=248, GRID_Y=70, CELL_W=81.1f, CELL_H=99.45f;
static TowerDefenseLevelConfig level;
const TowerDefenseLevelConfig *g_level=&level;
int battle_grid_cols(void){return 9;}
int pb_is_elf(int type){return 0;}
const TowerDefensePlantRow *pb_row_of(int type){return type>=1 && type<=TD_PLANT_COUNT?&TD_PLANTS[type-1]:NULL;}
const TowerDefenseZombieDef *zdef(const Zombie *z){return &TD_ZOMBIE_DEFS[z->type];}
void audio_sfx_play(const char *n){}
float plant_apply_damage(Game *w,Plant *p,float n,PlantHurtKind k,const BattlePlantEffects *fx){
    p->hp-=n;return n;
}
static void dmg(Zombie *z,float n){z->hp-=n;}
static unsigned int rnd(void){return 0;}
static float rndf(float min,float max){return max;}
static int eligible(int t){return t>0;}
static const BattlePlantEffects fx={.damage_zombie=dmg,.damage_zombie_body=dmg,.rnd=rnd,.rndf=rndf};
static const BattleZombieEffects zfx={.plants=&fx};
static const BattleZombieBossContext boss={.world=&g,.level=&level,.effects=&zfx,
    .smash_impact=battle_zombie_melee_smash_impact,.projectile_index=battle_zombie_projectile_index,
    .plant_target=eligible};
static void eq(float a,float b){assert(fabsf(a-b)<0.002f);}

static void reset(const char *map){
    memset(&g,0,sizeof(g));g.rows=5;g.cols=9;level.map=map;
}
static void anchors(int r,int c,float x,float dy){
    memset(g.impacts,0,sizeof(g.impacts));
    em_spawn_aura_ring(&g,r,c);
    em_spawn_aura_arc(&g,r,c,42,44);
    em_spawn_beam(&g,r,c,r,2);
    eq(g.impacts[0].x,x);eq(g.impacts[0].y,cell_cy(r)+S(dy));
    eq(g.impacts[1].x,x);eq(g.impacts[1].y,cell_shot_y(r)+S(dy));
    eq(g.impacts[1].x2,42);eq(g.impacts[1].y2,44);
    eq(g.impacts[2].x,x);eq(g.impacts[2].y,cell_cy(r)+S(dy));
    eq(g.impacts[2].x2,cell_cx(2));eq(g.impacts[2].y2,cell_cy(r)+S(g.roof_dy[2]));
    Zombie z={.used=1,.row=r,.boss_smash_row=r,.boss_smash_col=c};
    boss_resolve_smash(&boss,&z);
    eq(g.impacts[3].x,x);eq(g.impacts[3].y,cell_bottom(r)+S(dy)-S(18.0f));
    memset(g.bullets,0,sizeof(g.bullets));
    g.plants[r][c][0]=(Plant){.used=1,.type=1};
    boss_dave_missile(&boss,&z);
    const Bullet *b=&g.bullets[0];assert(b->used && b->boss_dave_missile);
    eq(b->target_x,x);eq(b->target_y,cell_shot_y(r)+S(dy));
    assert(terrain_point_grid_col(r,b->target_x)==c);
    g.plants[r][c][0].used=0;
}
static void lantern(void){
    reset("DaveHighlandDay");
    Plant p={.used=1,.row=2,.col=6};
    float x=terrain_cell_cx(2,6);
    g.zombies[0]=(Zombie){.used=1,.row=2,.x=x+S(115.0f),.hp=100,.shield_hp=1};
    g.zombies[1]=(Zombie){.used=1,.row=2,.x=x-S(130.0f),.hp=100,.shield_hp=1};
    g.zombies[2]=(Zombie){.used=1,.row=3,.x=x,.hp=100};
    TowerDefensePlantRow d={.saveName="PlantEMPlantern"};
    battle_plant_lantern_em_update(&g,&fx,&p,2,6,&d,0.1f);
    eq(g.zombies[0].hp,60);eq(g.zombies[0].slow,EMP_SLOW_SEC);
    eq(g.zombies[1].hp,100);eq(g.zombies[1].slow,0);eq(g.zombies[2].hp,60);
    eq(g.impacts[0].x,x);eq(g.impacts[0].y,cell_cy(2)-S(27.9f));
    eq(g.impacts[1].y,cell_shot_y(2)-S(27.9f));eq(g.impacts[1].y2,cell_shot_y(2)-S(27.9f));
    eq(g.impacts[2].y2,cell_shot_y(3));
    /* A downward pair crosses the step: neither endpoint may use the other end's X. */
    p.em_token[1]=77;
    g.zombies[0].x=x+S(55.0f);g.zombies[2].x=cell_cx(6)-S(55.0f);
    em_beam_apply(&g,&fx,&p,2,6,3,6,1);
    em_beam_apply(&g,&fx,&p,2,6,3,6,1);
    eq(g.zombies[0].hp,20);eq(g.zombies[2].hp,20);eq(g.zombies[1].hp,100);
    d.saveName="PlantPlanternTanglekelp";p.aura_timer=0;
    g.zombies[0].x=x+S(115.0f);
    battle_plant_lantern_tangle_update(&g,&fx,&p,2,6,&d,0.01f);
    eq(g.zombies[0].hp,20-TLKELP_AURA_DMG);eq(g.zombies[1].hp,100);
}
static void crossing(void){
    reset("DaveHighlandDay");battle_lantern_reset_hits();
    Plant p={.used=1,.em_token={90,91}};
    Zombie *z=&g.zombies[0];
    *z=(Zombie){.used=1,.generation=11,.hp=10000,.row=2,.x=terrain_cell_cx(2,6)};
    for(int n=0;n<32;n++){
        em_beam_apply(&g,&fx,&p,2,6,2,8,0);
        em_beam_apply(&g,&fx,&p,2,6,4,6,1);
        eq(z->hp,9920);
    }
    p.em_token[0]=92;
    em_beam_apply(&g,&fx,&p,2,6,2,8,0);
    em_beam_apply(&g,&fx,&p,2,6,4,6,1);
    eq(z->hp,9880);
    z->generation++;z->em_pulse=0;
    em_beam_apply(&g,&fx,&p,2,6,4,6,1);
    eq(z->hp,9840);
    battle_lantern_reset_hits();
    /* The earlier restored token survives a hit by a different beam first. */
    p.em_token[0]=93;
    em_beam_apply(&g,&fx,&p,2,6,2,8,0);
    em_beam_apply(&g,&fx,&p,2,6,4,6,1);
    eq(z->hp,9800);
}
static void cat(void){
    reset("DaveHighlandDay");
    const BattleZombieFireContext ctx={.world=&g,.plant_target=eligible};
    Zombie z={.used=1,.row=2,.x=terrain_cell_cx(2,6)+S(20.0f)};
    const ZombieFireDef *d=zombie_fire_of(zombie_fire_index("ZombieCat")+1);
    assert(d);
    /* Flat Y chooses row 3 by mistake. The extra height makes row 2 nearer. */
    g.plants[2][5][0]=(Plant){.used=1,.type=1};
    g.plants[3][7][0]=(Plant){.used=1,.type=1};
    int row;float x;
    assert(cat_global_target(&ctx,&z,0,&row,&x) && row==2);eq(x,terrain_cell_cx(2,5));
    g.zombies[0]=(Zombie){.used=1,.row=2,.x=x};
    g.zombies[1]=(Zombie){.used=1,.row=3,.x=cell_cx(7)};
    assert(cat_global_target(&ctx,&z,1,&row,&x) && row==2);
    battle_zombie_fire_bullet(&g,&z,d,3,2,cell_cx(7),0);
    const Bullet *b=&g.bullets[0];assert(b->used && b->track);
    eq(b->y,cell_shot_y(2)-S(27.9f));eq(b->oy,b->y);eq(b->target_y,cell_shot_y(3));
    eq(b->fly_z,CELL_H*.42f+27.9f);
    reset("Roof");g.is_roof=1;g.roof_dy[0]=40;g.roof_dy[1]=20;
    z.x=cell_cx(0);
    battle_zombie_fire_bullet(&g,&z,d,1,2,cell_cx(1),0);
    eq(b->y,cell_shot_y(2)+S(30));eq(b->target_y,cell_shot_y(1)+S(20));
    battle_zombie_fire_bullet(&g,&z,d,1,2,cell_cx(1),1);
    eq(g.bullets[1].target_y,cell_shot_y(1)+S(10));
}
int main(void){
    reset("Frontlawn");anchors(0,1,cell_cx(1),0);
    reset("Roof");g.is_roof=1;g.roof_dy[1]=50;g.roof_dy[2]=25;anchors(0,1,cell_cx(1),50);
    reset("DaveHighlandSnow");
    for(int r=0;r<3;++r)for(int c=4;c<9;++c)
        anchors(r,c,W2SX(618+(c-4)*83.4f+CELL_W*.5f),-43+r*7.55f);
    lantern();crossing();cat();
    puts("PASS terrain: 15 platform cells, roof/flat anchors, aura, cross-edge beam, cat targeting, Boss smash and missile");
}
'''
with tempfile.TemporaryDirectory() as td:
    out = Path(td) / 'terrain'
    flags = ['-fsanitize=address,undefined', '-fno-omit-frame-pointer'] if os.environ.get('SANITIZE') else []
    subprocess.run([os.getenv('CC','cc'), '-std=gnu11', '-O1', '-Wno-comment', '-ffunction-sections',
                    '-fdata-sections','-Wl,-dead_strip' if sys.platform=='darwin' else '-Wl,--gc-sections',
                    *flags,*['-I'+str(p) for p in include], '-x','c','-', '-lm','-o',out],
                   input=probe, text=True, check=True)
    subprocess.run([out], check=True)
