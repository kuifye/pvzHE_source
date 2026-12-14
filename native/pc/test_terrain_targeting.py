"""Exercise actual giant impacts and both stages of the enemy cat projectile."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
battle = src / "battle"
zombies = (battle / "battle_zombies.c").read_text()
target_start = zombies.index("int plant_is_zombie_target(")
target_rule = zombies[target_start:zombies.index("\n}",target_start)+2]
game = (battle / "battle.c").read_text()
tick_start = game.index("if(b->vehicle_projectile==4){",game.index("static void battle_zombie_bullets_update("))
cat_step = game[tick_start:game.index("int basketball_waited",tick_start)]

probe = r"""
#include <assert.h>
#include <stdio.h>
#include "battle_map.h"
#include "battle_zombie_fire.c"
#include "battle_zombie_fire_projectile.c"
#include "battle_zombie_melee_attack.c"

Game g;
const TowerDefenseLevelConfig *g_level;
float GRID_X,GRID_Y,CELL_W,CELL_H,CAM_X=90.6f,CAM_Y;
int battle_grid_cols(void){return 9;}
static int plant_hits, cat_hits;
static float rind_x;
static void damage(Zombie *z,float n){z->hp-=n;}
static int vulnerable(const Plant *p){return 0;}
static const BattlePlantEffects plants={.damage_zombie=damage};
static const BattleZombieEffects effects={.plants=&plants};
static const BattleZombieMeleeContext melee={.world=&g,.effects=&effects,.plant_immune=vulnerable};
static const BattleZombieFireContext fire={.world=&g,.plant_target=plant_is_zombie_target};
float plant_apply_damage(Game *w,Plant *p,float n,PlantHurtKind kind,const BattlePlantEffects *fx){
    assert(kind==PLANT_HURT_SMASH && w==&g);
    p->hp-=n; ++plant_hits; return n;
}
void battle_world_spikerind_smash(Game *w,float x,int r){rind_x=x;}
int battle_plants_magnet_mine_explode(Game *w,const BattlePlantEffects *f,Plant *p,int r,int c){
    assert(!strcmp(pdef(p->type)->saveName,"PlantWallnut"));return 0;
}
int battle_zombie_in_grid_window(int r,int c,int dr,int dc,const Zombie *z){assert(0);return 0;}
void battle_squash_submit(Game *w,int t,int r,const PlantSquashSnap *snap){assert(0);}
static void zombie_bullet_hurt_plant(Game *w,Plant *p,float n){++cat_hits;p->hp-=n;}
""" + target_rule + r"""
static void advance(float dt){
    Game *w=&g;
    for(int i=0;i<BULLET_COUNT;i++){
        Bullet *b=&w->bullets[i];
        if(!b->used || b->camp!=BULLET_CAMP_ZOMBIE)continue;
""" + cat_step + r"""
    }
}
static void eq(float a,float b){assert(fabsf(a-b)<.002f);}
static Plant *place(const char *name,int r,int c,int sl){
    Plant *p=&g.plants[r][c][sl];
    *p=(Plant){.used=1,.type=pb_type_of_name(name),.row=r,.col=c,.slot=sl,.hp=300};
    assert(p->type>0);
    return p;
}
static void smash(int r,int c){
    memset(g.zombies,0,sizeof(g.zombies));
    memset(g.plants,0,sizeof(g.plants));
    memset(g.impacts,0,sizeof(g.impacts));
    plant_hits=0; rind_x=-1;
    float x=terrain_cell_cx(r,c), ground=cell_bottom(r)+S(terrain_surface_dy_cell(&g,r,c));
    Zombie giant={.used=1,.row=r,.type=ztype_by_name("ZombieGargantuar")};
    Zombie *foe=&g.zombies[0], *same=&g.zombies[1], *far=&g.zombies[2];
    *foe=(Zombie){.used=1,.type=ztype_by_name("ZombieNormal"),.hypno=1,.row=r,.hp=2000,.x=x+24};
    *same=*far=*foe; same->x=x-S(CELL_W*.50f); far->x=x+S(CELL_W);
    Plant *p=place("PlantWallnut",r,c,TD_SLOT_GROUND);
    Plant *neighbor=place("PlantWallnut",r,(c+1)%9,TD_SLOT_GROUND);
    zombie_smash_resolve(&melee,&giant,1800,foe->x,foe,0);
    assert(!plant_hits && foe->hp==200 && same->hp==200 && far->hp==2000);
    eq(g.impacts[0].x,x); eq(g.impacts[0].y,ground-S(18)); eq(rind_x,x);
    zombie_smash_resolve(&melee,&giant,1800,cell_cx(c),NULL,1);
    assert(plant_hits==1 && p->hp<300 && neighbor->hp==300);
    eq(g.impacts[1].x,x); eq(g.impacts[1].y,ground-S(18)); eq(rind_x,x);
    /* The real foe remains hittable even beyond the last clamped cell. */
    foe->x=terrain_cell_cx(r,8)+S(150);foe->hp=2000;
    zombie_smash_resolve(&melee,&giant,1800,foe->x,foe,0);
    assert(foe->hp==200 && plant_hits==1);
}
static void cat(const char *blocked,int slot){
    memset(g.plants,0,sizeof(g.plants));memset(g.bullets,0,sizeof(g.bullets));
    cat_hits=0;
    Plant *avoid=place(blocked,1,7,slot), *nut=place("PlantWallnut",1,4,TD_SLOT_GROUND);
    assert(!plant_is_zombie_target(avoid->type) || pb_is_elf(avoid->type));
    Zombie z={.used=1,.row=1,.x=terrain_cell_cx(1,7)+S(30)};
    const ZombieFireDef *d=zombie_fire_of(zombie_fire_index("ZombieCat")+1);
    assert(d);
    int row=-1;float x=-1;
    assert(cat_global_target(&fire,&z,0,&row,&x) && row==1);
    eq(x,terrain_cell_cx(1,4));
    battle_zombie_fire_bullet(&g,&z,d,row,z.row,x,0);
    Bullet *b=&g.bullets[0];assert(b->used && b->track);
    advance(.033f);assert(!cat_hits && b->used && avoid->hp==300);
    for(int i=0;i<120 && b->used;++i)advance(.033f);
    assert(!b->used && cat_hits==1 && avoid->hp==300 && nut->hp==280);
    battle_zombie_fire_bullet(&g,&z,d,row,z.row,x,0);
    nut->used=0;advance(.033f);
    assert(!b->used && cat_hits==1 && avoid->hp==300);
    assert(!cat_global_target(&fire,&z,0,&row,&x));
}
int main(void){
    const char *maps[]={"Frontlawn","Roof","DaveHighlandDay","DaveHighlandNight","DaveHighlandSnow"};
    g.rows=5;g.cols=9;
    for(int i=0;i<5;++i){
        TowerDefenseLevelConfig lv={.map=maps[i]};g_level=&lv;
        GRID_X=battle_map_grid_x(&lv);GRID_Y=battle_map_grid_y(&lv);
        CELL_W=battle_map_cell_w(&lv);CELL_H=battle_map_cell_h(&lv);
        g.is_roof=battle_map_is_roof(&lv);
        for(int c=0;c<9;++c)g.roof_dy[c]=battle_map_ground_dy_col(&lv,c);
        for(int r=0;r<5;++r)for(int c=0;c<9;++c)smash(r,c);
        cat("PlantSunBean",TD_SLOT_AIR);
        cat("PlantSpikeRock",TD_SLOT_GROUND);
        cat("PlantPuffShroomElf",TD_SLOT_GROUND);
    }
    puts("PASS 225 giant impact/plant/foe/off-grid cases, 15 cat acquisition + homing + target loss cases");
}
"""

inc = [native/"pc/perf/platform/include",src]
inc.extend(src/p for p in "battle animation rendering gameplay scenes audio debug platform zen".split())
units = [battle/"battle_common.c",battle/"battle_map.c",battle/"battle_zombie_melee_target.c",
         src/"gameplay/plant_behavior.c"]
with tempfile.TemporaryDirectory() as tmp:
    exe=Path(tmp)/"test"
    flags=["-std=gnu11","-O2","-ffunction-sections","-fdata-sections","-Wno-comment",
           "-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections"]
    if os.getenv("SANITIZE"):
        flags.extend(["-fsanitize=address,undefined","-fno-omit-frame-pointer"])
    subprocess.run([os.getenv("CC","cc"),*flags,*["-I"+str(d) for d in inc],
                    "-x","c","-",*units,"-lm","-o",exe],input=probe,text=True,check=True)
    subprocess.run([exe],check=True)
