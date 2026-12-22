"""Check the production IceCactus emitter, fan motion, and lane/air eligibility."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
probe = r'''
#include <stdio.h>
#include <assert.h>
#include "battle_plants.c"
#include "battle_projectiles.c"
uint64_t battle_plant_mote_ensure_identity(Game*w,Plant*p){abort();}
void audio_sfx_play(const char*s){}
void audio_sfx_play_pick(const char *s,int n){}
static int hits;
static void hit_test(Bullet*b,Zombie*z){hits=(int)(z-g.zombies)+1;b->used=0;}
static float rf(float a,float b){return b;}
static unsigned rn(void){return 1;}
Game g={.rows=5,.cols=9};
const TowerDefenseLevelConfig *g_level;
float GRID_X=248,GRID_Y=70,CELL_W=81.1f,CELL_H=99.45f,CAM_X=90.6f,CAM_Y=0;
int battle_grid_cols(void){return 9;}
float zombie_sprite_world_h(int type){return 140;}

static TowerDefenseLevelConfig lv;
static int cases;
static void eq(float a,float b){assert(fabsf(a-b)<.002f);}
static void volley(const char *map,int row,int col,int target_row,float enemy_x,int air,
                   int pot,int expect_up, float expected_lift){
    lv.map=map;g_level=&lv;
    g.is_roof=!strcmp(map,"Roof");
    for(int c=0;c<9;c++)g.roof_dy[c]=g.is_roof?fmaxf(0,90-20*c):0;
    memset(g.bullets,0,4*sizeof(Bullet));memset(g.zombies,0,2*sizeof(Zombie));
    int type=pb_type_of_name("PlantIceCactus");
    BattlePlantEffects fx={.rndf=rf,.rnd=rn};
    BattlePlantsContext ctx={.world=&g,.effects=&fx};
    Plant p={.used=1,.row=row,.col=col,.type=type,.burst_left=1};
    g.plants[row][col][TD_SLOT_POT]=(Plant){.used=pot,.type=pb_type_of_name("PlantPot")};
    g.zombies[0]=(Zombie){.used=1,.hp=200,.x=W2SX(enemy_x),.row=target_row,
        .air=air,.type=ztype_by_name(air?"ZombieBalloon":"ZombieNormal")};
    PlantShotLayout l=plant_shot_layout(type,row);
    assert(l.lanes==3 && l.per_lane==1);
    PlantShotTargets t=plant_shot_targets(&ctx,type,row,col,&l);
    assert(t.front && t.air_only==expect_up && battle_cactus_is_raised(&g,&p)==expect_up);
    plant_shooting_emit_burst(&ctx,&p,row,col,pdef(type),&l,t,0,0,.016f);
    assert(!g.bullets[3].used);
    float y=terrain_cell_shot_y(&g,row,col)-S(17.19f+24.0f*pot)-expected_lift;
    float x=g.bullets[1].x;
    BattleProjectileWorld world=battle_projectile_world(g.bullets,g.zombies);world.map=&g;
    BattleProjectileEffects eff={.hit=hit_test};
    for(int i=0;i<3;i++){
        Bullet *b=&g.bullets[i];
        int dest=row+i-1;
        if(dest<0 || dest>=g.rows)dest=row;
        assert(b->used && b->air_first && !b->track && b->row==dest);
        eq(b->y,y);eq(b->oy,y);eq(b->x,x);eq(b->fly_z,g.bullets[1].fly_z);
        if(!expect_up && !terrain_is_highland_cell(row,col) &&
           !terrain_is_highland_cell(dest,DAVE_HIGHLAND_C0)){
            for(int step=0;step<=4;step++){
                if(step)battle_projectile_advance_spread(b,BULLET_SPREAD_SEC/4);
                float u=1-step*.25f;
                eq(b->y,y+(1-u*u*u)*(cell_shot_y(dest)-cell_shot_y(row)));
            }
            assert(!b->spread);
            eq(b->y-cell_shot_y(dest),y-cell_shot_y(row));
        }else{
            assert(b->air_first==AIR_FIRST_ICE_ARC);
            float prev=y;
            for(int step=0;step<4 && b->used;step++){
                battle_projectile_advance_spread(b,BULLET_SPREAD_SEC/4);
                eq(b->y,prev);
                update_straight(&world,b,BULLET_SPREAD_SEC/4,&eff);
                assert(isfinite(b->visual_rotation));
                prev=b->y;
            }
            if(b->used && b->spread_t>=1)eq(b->y,b->spread_y1);
        }
    }
    g.plants[row][col][TD_SLOT_POT]=(Plant){0};
    ++cases;
}
static void contact(void){
    lv.map="Frontlawn";g.is_roof=0;
    int type=pb_type_of_name("PlantIceCactus");
    BattlePlantEffects fx={.rndf=rf,.rnd=rn};
    BattlePlantsContext ctx={.world=&g,.effects=&fx};
    memset(g.bullets,0,4*sizeof(Bullet));
    fire_bullet_proj_lift(&ctx,2,2,pdef(type),type,1,pdef(type)->projectile,20,0,1,0,1);
    Bullet b=g.bullets[0]; assert(b.spread && b.air_first);
    battle_projectile_advance_spread(&b,.001f);
    BattleProjectileWorld w=battle_projectile_world(g.bullets,g.zombies);w.map=&g;
    BattleProjectileEffects eff={.hit=hit_test};
    /* A high needle physically still in lane 2 must not hit a foe in lane 1. */
    g.zombies[0]=(Zombie){.used=1,.type=ztype_by_name("ZombieNormal"),.hp=100,.row=0,.x=b.x};
    g.zombies[1]=(Zombie){0};hits=0;update_straight(&w,&b,0,&eff);assert(!hits && b.used);
    g.zombies[0].row=1;
    g.zombies[1]=(Zombie){.used=1,.air=1,.type=ztype_by_name("ZombieBalloon"),.hp=100,.row=1,.x=b.x+150};
    update_straight(&w,&b,0,&eff);assert(!hits && b.used);
    g.zombies[1].air=0;update_straight(&w,&b,0,&eff);assert(!hits && b.used);
    g.zombies[0].row=2;
    for(int step=0;b.used && step<20;step++) update_straight(&w,&b,1.f/60,&eff);
    assert(hits==1 && !b.used);
}
static int arcs;
static void mixed(const char *map,int col,float range,int fps,int air,int moving){
    lv.map=map;g_level=&lv;g.is_roof=0;
    memset(g.bullets,0,4*sizeof(Bullet));memset(g.zombies,0,5*sizeof(Zombie));
    int type=pb_type_of_name("PlantIceCactus");
    BattlePlantEffects fx={.rndf=rf,.rnd=rn};
    BattlePlantsContext ctx={.world=&g,.effects=&fx};
    Plant p={.used=1,.row=3,.col=col,.type=type,.burst_left=1};
    PlantShotLayout layout=plant_shot_layout(type,p.row);
    float origin=terrain_cell_cx(3,col)+S(3.85f);
    for(int k=0;k<3;k++){
        g.zombies[k]=(Zombie){.used=1,.row=2+k,.hp=200,.x=(k?origin+range:W2SX(995)),
            .type=ztype_by_name("ZombieNormal"),.generation=k+1};
    }
    if(air)g.zombies[3]=(Zombie){.used=1,.air=1,.row=3,.hp=200,.x=origin+range+S(35),
        .type=ztype_by_name("ZombieBalloon"),.generation=4};
    PlantShotTargets targets=plant_shot_targets(&ctx,type,p.row,col,&layout);
    assert(targets.front && targets.ice_highland && battle_cactus_is_raised(&g,&p));
    plant_shooting_emit_burst(&ctx,&p,p.row,col,pdef(type),&layout,targets,0,0,1.f/fps);
    BattleProjectileWorld w=battle_projectile_world(g.bullets,g.zombies);w.map=&g;
    BattleProjectileEffects eff={.hit=hit_test};
    float start=g.bullets[1].y;
    for(int lane=0;lane<3;lane++){
        Bullet b=g.bullets[lane];
        eq(b.x,origin);eq(b.y,start);assert(b.used && b.terrain_lock);
        int goal=air && lane==1 ? 3 : lane;
        Zombie *z=&g.zombies[goal];float zx=z->x;
        int trace=getenv("TRACE_ARC") && col==4 && range==190 && fps==60 && !air && !moving &&
                  !strcmp(map,"DaveHighlandDay");
        if (trace) printf("arc,%d,0,%.3f,%.3f,0,0\n",lane,b.x,b.y);
        hits=0;
        int f=0;
        while(b.used && f++<fps*4){
            float dt=fps==17?(f%2?.018f:.10f):1.f/fps;
            if(moving)z->x-=S(17)*dt;
            float x=b.x,y=b.y;
            battle_projectile_advance_spread(&b,dt);
            eq(b.y,y);
            update_straight(&w,&b,dt,&eff);
            assert(isfinite(b.y)&&isfinite(battle_projectile_visual_angle(&b)));
            if (b.used && (fabsf(b.x-x)>.001f || fabsf(b.y-y)>.001f))
                eq(battle_projectile_visual_angle(&b),atan2f(b.y-y,b.x-x));
            if (!moving && !air && range==190 && fps==60) {
                /* Neither overshoot nor bounce is allowed as the arc flattens. */
                assert(lane==0 ? b.y<=y+.001f : b.y>=y-.001f);
                assert(fabsf(b.y-y)<15.f);
                if(f>=17)eq(b.y,b.spread_y1);
            }
            if (trace)
                printf("arc,%d,%d,%.3f,%.3f,%.4f,%d\n",lane,f,b.x,b.y,b.visual_rotation,hits);
        }
        if(hits!=goal+1)fprintf(stderr,"miss %s col=%d dx=%.2f fps=%d air=%d moving=%d lane=%d hit=%d x=%.2f y=%.2f\n",
            map,col,range,fps,air,moving,lane,hits,b.x,b.y);
        assert(hits==goal+1 && !b.used);
        float body=cell_bottom(z->row)+S(terrain_surface_dy_x(&g,z->row,z->x)-59-(z->air?54:0));
        if (trace) printf("target,%d,%.3f,%.3f,%.3f\n",lane,z->x,body,b.hit_radius);
        assert(hypotf(z->x-b.x,body-b.y)<=b.hit_radius+.01f);
        if(lane==2 && fps==60)assert(f>=5 && b.y>start+S(CELL_H));
        z->x=zx;
    }
    g.zombies[0].used=g.zombies[3].used=0;
    assert(!battle_cactus_is_raised(&g,&p));
    ++arcs;
}
/* A roof changes the firing pose even without a balloon. A clear deck
 * on the upper lane still needs to carry a shot from a low-lane volley. */
/* deck_case: 0 occupied, 1 vacant, 2 victim beyond the far edge. */
static void terrain_volley(int ice,int roof,int col,int fps,int deck_case){
    lv.map=roof?"Roof":"DaveHighlandDay";g_level=&lv;g.is_roof=roof;
    GRID_X=roof?260:248;GRID_Y=roof?107:70;CELL_W=roof?80:81.1f;CELL_H=roof?82:99.45f;
    for(int c=0;c<9;c++)g.roof_dy[c]=battle_map_ground_dy_col(&lv,c);
    memset(g.bullets,0,4*sizeof(Bullet));memset(g.zombies,0,5*sizeof(Zombie));
    memset(g.plants,0,sizeof(g.plants));
    int type=pb_type_of_name(ice?"PlantIceCactus":"PlantCactus");
    int r=roof?2:(ice?3:1);
    Plant p={.used=1,.row=r,.col=col,.type=type,.burst_left=1};
    if(roof)g.plants[r][col][TD_SLOT_POT]=(Plant){.used=1,.type=pb_type_of_name("PlantPot")};
    BattlePlantEffects fx={.rndf=rf,.rnd=rn};
    BattlePlantsContext ctx={.world=&g,.effects=&fx};
    PlantShotLayout l=plant_shot_layout(type,r);
    PlantShotTargets t=plant_shot_targets(&ctx,type,r,col,&l);
    assert(!t.front && !t.back);
    if(roof)assert(battle_cactus_is_raised(&g,&p)==(col<5));
    int count=ice?3:1;
    for(int k=0;k<count;k++){
        if(deck_case==1 && ice && k==0)continue;
        g.zombies[k]=(Zombie){.used=1,.hp=200,.x=W2SX(roof?945:(!ice?455:910)),
            .row=r+(ice?k-1:0),.type=ztype_by_name("ZombieNormal"),.generation=k+1};
    }
    if(!ice && !roof && !deck_case){
        g.zombies[1]=g.zombies[2]=g.zombies[0];
        g.zombies[1].x=W2SX(724);g.zombies[2].x=W2SX(888);
        g.zombies[1].generation=2;g.zombies[2].generation=3;
    }
    if (deck_case==2) {
        int k=ice?0:1;
        g.zombies[k]=g.zombies[0];
        g.zombies[k].x=W2SX(1075);
        g.zombies[k].generation=k+1;
    }
    t=plant_shot_targets(&ctx,type,r,col,&l);
    assert(t.front && (!roof || t.air_only==(col<5)));
    plant_shooting_emit_burst(&ctx,&p,r,col,pdef(type),&l,t,0,0,1.f/fps);
    BattleProjectileWorld w=battle_projectile_world(g.bullets,g.zombies);w.map=&g;
    BattleProjectileEffects eff={.hit=hit_test};
    for(int lane=0;lane<count;lane++){
        Bullet b=g.bullets[lane];assert(b.used);
        int n=0,deck=0;
        for(int f=0;b.used && f<fps*5;f++){
            hits=0;float dt=1.f/fps;
            battle_projectile_advance_spread(&b,dt);
            update_straight(&w,&b,dt,&eff);
            if(hits){
                assert(hits==(ice?lane+1:n+1));n++;
                if((roof && col<5) || (deck_case==2 && lane==0)){
                    Zombie *z=&g.zombies[hits-1];
                    float y=cell_bottom(z->row)+S(terrain_surface_dy_x(&g,z->row,z->x)-59);
                    assert(hypotf(b.x-z->x,b.y-y)<=b.hit_radius+.01f);
                }
            }
            if(!roof && b.row<3 && b.x>=W2SX(720) && b.x<W2SX(815)){
                eq(b.y,cell_bottom(b.row)+S(terrain_hl_dy(b.row)-59));deck=1;
            }
        }
        assert(!b.used);
        if(!roof && deck_case && lane==0)assert(deck);
        int expected=ice?(deck_case==1 && lane==0?0:1):(roof||deck_case==1?1:deck_case==2?2:3);
        assert(n==expected);
    }
}
int main(void){
    float lift=S(65.94f);
    for(int row=0;row<5;row++){
        volley("Frontlawn",row,2,row,720,0,0,0,0);
        volley("Frontlawn",row,2,row,720,1,0,1,lift);
        volley("Roof",row,2,row,720,1,1,1,lift);
    }
    for(int tr=0;tr<3;tr++){
        volley("DaveHighlandDay",1,2,tr,700,0,0,1,63);
        volley("DaveHighlandNight",1,2,tr,700,1,1,1,63);
        volley("DaveHighlandSnow",1,5,tr,870,1,0,1,lift);
    }
    volley("DaveHighlandDay",1,2,1,590,0,0,0,0);
    volley("DaveHighlandDay",3,2,3,720,0,0,0,0);
    volley("DaveHighlandDay",2,5,2,870,0,0,0,0);
    contact();
    const char *maps[]={"DaveHighlandDay","DaveHighlandNight","DaveHighlandSnow"};
    float ranges[]={0,10,32,75,190};int steps[]={60,30,17};
    for(int m=0;m<3;m++)for(int c=2;c<=7;c++)for(int d=0;d<5;d++)
      for(int f=0;f<3;f++)for(int a=0;a<=1;a++)for(int mv=0;mv<=1;mv++)
        mixed(maps[m],c,ranges[d],steps[f],a,mv);
    printf("PASS %d IceCactus pose cases, %d three-needle mixed volleys, collision, close range and air priority\n",cases,arcs);
    for(int ice=0;ice<2;ice++)for(int fps=10;fps<=60;fps+=10){
        for(int col=0;col<7;col++)terrain_volley(ice,1,col,fps,0);
        for(int scenario=0;scenario<3;scenario++)terrain_volley(ice,0,0,fps,scenario);
    }
    puts("PASS 120 slope/crest, empty deck, far edge, low-first and piercing cases");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    inc=[src,native/"pc/perf/platform/include"]+[src/x for x in "battle animation rendering gameplay scenes audio debug platform zen".split()]
    sources=[src/"gameplay/plant_behavior.c",src/"animation/plant_visual_action.c"]
    sources += [src/"battle"/("battle_"+n+".c") for n in ("common","zombie_row_index","map","projectile_policy","entities","world","collision","zombie_vehicle")]
    exe=Path(tmp)/"probe"
    flags=["-fsanitize=address,undefined","-fno-omit-frame-pointer"] if os.environ.get("SANITIZE") else []
    subprocess.run([os.getenv("CC","cc"),"-std=gnu11","-Wno-comment","-O1","-ffunction-sections","-fdata-sections",
                    "-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections",
                    *flags,*["-I"+str(x) for x in inc],"-x","c","-",*sources,"-lm","-o",exe],
                   input=probe,text=True,check=True)
    subprocess.run([exe],cwd=tmp,check=True)
