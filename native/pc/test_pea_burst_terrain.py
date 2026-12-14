"""Production burst + angled-shot simulation, with no resource pack or PSV required."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
includes = [native / "pc/perf/platform/include", src]
includes += [src / d for d in "battle animation rendering gameplay scenes audio debug platform zen".split()]

probe = r'''
#include <assert.h>
#include <stdio.h>
#include "battle_plants.c"
#include "battle_projectiles.c"

const TowerDefenseLevelConfig *g_level;
float GRID_X=248, GRID_Y=70, CELL_W=81.1f, CELL_H=99.45f, CAM_X=90.6f, CAM_Y=0;
Game g={.rows=5};
int battle_grid_cols(void){return 9;}
uint64_t battle_plant_mote_ensure_identity(Game *world,Plant *p){abort();}
/* A deliberately narrow, stationary test body. All row/column tests, contact,
 * splash and wall logic use production code, not a second copy of the math. */
float zombie_sprite_world_h(int type){return 140;}
int zombie_sprite_body_box(int type,float h,float *width,float *dx){
    *width=8.0f;*dx=0;return 1;
}
static int hit_count;
static void hit(Bullet *b,Zombie *z){
    assert(b->used && b->dmg==20 && z->used);
    z->hp-=b->dmg; b->used=0; ++hit_count;
}
static const BattleProjectileEffects fx={.hit=hit};
static BattleProjectileWorld world;
static int type;
static PbExplode ex;

static void spawn(int row,int col,int cannon,float offset){
    memset(g.bullets,0,sizeof(g.bullets));
    const float x=terrain_cell_cx(row,col);
    const float y=cell_shot_y(row)+S(terrain_dy_cell(row,col)+offset);
    if(cannon){
        /* Touch targets use the precise pixel, not the snapped cell center. */
        battle_plants_pea_bomb(&g,x,y,row);
    }else{
        BattlePlantsContext ctx={.world=&g};
        apply_explode_burst(&ctx,&ex,row,col,0,type);
    }
    for(int i=0;i<360;i++){
        const Bullet *b=&g.bullets[i];
        assert(b->used && b->angle && b->row==row && b->dmg==20);
        assert(!b->air_hit && fabsf(b->x-x)<.01f);
        if(cannon)assert(fabsf(b->y-(y-S(10.0f)))<.01f);
        assert(fabsf(b->fly_z-g.bullets[0].fly_z)<.001f);
    }
    assert(!g.bullets[360].used);
}
static void burst_cross(int row,int col,int cannon,float offset){
    spawn(row,col,cannon,offset);
    int up=0,down=0;
    for(int i=0;i<360;++i){
        Bullet *b=&g.bullets[i];
        float start=b->y;
        /* Travel through one full row, not just across a centerline.
         * No collision or lifetime expiry is expected on this empty lawn.
         * The top lane can legitimately leave the map through the top. */
        float dt=S(112.0f)/hypotf(b->vx,b->vy)/8;
        for(int j=0;j<8 && b->used;j++){
            update_angle(&world,b,dt,&fx);
            if(!b->used && !battle_projectile_outside_bounds(b,&world.bounds)){
                fprintf(stderr,"unexpected hit: row=%d col=%d cannon=%d offset=%g i=%d step=%d z=%g x=%g y=%g\n",
                        row,col,cannon,offset,i,j,b->fly_z,b->x,b->y);
                abort();
            }
        }
        if(b->used && b->y<start-S(CELL_H))++up;
        if(b->used && b->y>start+S(CELL_H))++down;
    }
    assert((row==0 || up>0) && down>0);
}
static void adjacent_hits(void){
    spawn(1,6,0,0);
    for(int r=0;r<=2;r+=2){
        Zombie *z=&g.zombies[0];
        *z=(Zombie){.used=1,.hp=100,.type=ztype_by_name("ZombieNormal"),
                    .row=r,.x=terrain_cell_cx(r,6)};
        /* +90 degrees fires down and +270 up. */
        Bullet *b=&g.bullets[r?9:27];
        int before=hit_count;
        for(int j=0;j<90 && b->used;j++)update_angle(&world,b,1.0f/60.0f,&fx);
        assert(!b->used && hit_count==before+1 && z->hp==80);
        z->used=0;
    }
    Zombie z={.used=1,.row=2,.type=ztype_by_name("ZombieNormal")};
    for(int c=4;c<=8;++c){
        z.x=terrain_cell_cx(z.row,c);
        assert(!!explode_grid_hit(&ex,1,6,&z)==(c>=5 && c<=7));
    }
    z.x=terrain_cell_cx(0,6); z.row=0;
    assert(!explode_grid_hit(&ex,2,6,&z));
}
void achievements_battle_cob_kill(void){abort();}
static void hurt(Zombie *z,float amount){z->hp-=amount;}
static void cannon_scatter(const Bullet *b){
    battle_plants_pea_bomb(&g,b->x,b->target_y,b->target_row);
}
static void cannon_aoe(void){
    /* Column 7's highland center maps to flat column 8. Verify that the
     * real lob landing, not just the target preview, uses columns 6..8. */
    const int row=1,col=6;
    float x=terrain_cell_cx(row,col),y=cell_shot_y(row)+S(terrain_dy_cell(row,col)+40);
    memset(g.bullets,0,sizeof(g.bullets));
    memset(g.zombies,0,sizeof(g.zombies));
    for(int r=0;r<4;r++)for(int c=4;c<9;c++){
        Zombie *z=&g.zombies[5*r+c-4];
        *z=(Zombie){.used=1,.hp=2000,.type=ztype_by_name("ZombieNormal"),
                    .row=r,.x=terrain_cell_cx(r,c)};
    }
    Bullet shell={.used=1,.lob=1,.aoe=1,.pea_bomb=1,.dmg=1800,.target_row=row,
                  .target_x=x,.target_y=y,.x=x,.y=y-1,.vy=100,.snap_x=1};
    const BattleProjectileEffects landing={.damage=hurt,.pea_bomb=cannon_scatter};
    update_lob(&world,&shell,0.05f,&landing);
    assert(!shell.used && g.bullets[359].used && !g.bullets[360].used);
    for(int r=0;r<4;r++)for(int c=4;c<9;c++){
        Zombie *z=&g.zombies[5*r+c-4];
        assert(z->hp==((r<=2 && c>=5 && c<=7)?200:2000));
    }
    memset(g.zombies,0,sizeof(g.zombies));
}
void audio_sfx_play(const char *key){assert(!strcmp(key,"CobLaunch"));}
/* Drive an actual pixel release, the original firing-frame event, all three
 * phases of the lob, the landing callback and the first scatter step. */
static void manual_shot(int row,int col,float offset){
    memset(g.bullets,0,sizeof(g.bullets));
    Plant *p=&g.plants[4][1][TD_SLOT_GROUND];
    *p=(Plant){.used=1,.type=pb_type_of_name("PlantPeaCannon"),.act_timer=120};
    float x=terrain_cell_cx(row,col)+S(4);
    float y=cell_shot_y(row)+S(roof_dy_col(&g,col)+terrain_dy_cell(row,col)+offset);
    assert(battle_plants_cannon_fire_px(&g,4,1,TD_SLOT_GROUND,x,y));
    assert(p->cannon_pending && p->cannon_target_row==row && p->cannon_target_col==col);
    BattlePlantsContext ctx={.world=&g};
    for(int i=0;i<200 && p->cannon_pending;++i)
        plant_update_cannon_pending(&ctx,p,4,1,pdef(p->type),1.0f/60.0f);
    Bullet *b=&g.bullets[0];
    assert(!p->cannon_pending && b->used && b->pea_bomb && b->cannon_arc);
    assert(fabsf(b->target_x-x)<.01f && fabsf(b->target_y-y)<.01f);
    const BattleProjectileEffects landing={.damage=hurt,.pea_bomb=cannon_scatter};
    for(int i=0;i<200 && b->used;++i)update_lob(&world,b,1.0f/60.0f,&landing);
    assert(!b->used && g.bullets[360].used && !g.bullets[361].used);
    for(int i=1;i<=360;++i){
        Bullet *shot=&g.bullets[i];
        assert(shot->row==row && fabsf(shot->x-x)<.01f && fabsf(shot->y-(y-S(10)))<.01f);
        update_angle(&world,shot,1.0f/60.0f,&fx);
        assert(shot->used);
    }
    *p=(Plant){0};
}
static void touch_and_height(int row,int col){
    /* A precise tap changes the projected explosion point, not the height
     * of the volley above the supporting lawn. */
    spawn(row,col,1,0);
    const float center_z=g.bullets[0].fly_z;
    spawn(row,col,1,40);
    assert(fabsf(g.bullets[0].fly_z-center_z)<.01f);
    float x=terrain_cell_cx(row,col);
    float y=W2SY(DAVE_HIGHLAND_Y0+row*DAVE_HIGHLAND_ROW_H+6.0f);
    float sx=x, sy=y;
    cannon_clamp_target(&g,&sx,&sy);
    assert(fabsf(sx-x)<.01f && fabsf(sy-y)<.01f);
    assert(cannon_row_at(&g,sx,sy)==row);
    assert(terrain_point_grid_col(row,sx)==col);
    /* The last column extends beyond the ordinary flat-lawn right edge.
     * The clamped result must still be in the column after unprojection. */
    sx=W2SX(1080.0f);
    cannon_clamp_target(&g,&sx,&sy);
    assert(terrain_point_grid_col(row,sx)==8 && cannon_row_at(&g,sx,sy)==row);
}
/* Project a horizontal lawn plane into screen coordinates for a test that
 * enters from outside or crosses an internal seam at low clearance. */
static int wall(float x0,float feet0,float x1,float feet1,float height){
    float off=S(height+6.0f-.5f*CELL_H);
    Bullet b={.used=1,.fly_z=height,.hit_radius=S(14),.x=W2SX(x1),.y=W2SY(feet1)-off};
    int h=battle_projectile_ground_hit(&g,&b,W2SX(x0),W2SY(feet0)-off);
    assert(!!h==!b.used);
    return h;
}
static void boundaries(void){
    /* v361（2026-12-14）：墙顶是与投影无关的常量 100（见
     * terrain_hl_wall_dy）。旧版把逐行投影高度 43/35.45/27.9 当墙顶，
     * 导致「第 3 行放 height=45 过、第 1 行却拦」的纵深漂移 —— 那正是
     * 被修掉的 bug。现在 eff=height-14，三行统一门槛 100：
     *   height=45 -> eff=31 < 100 拦；height=80 -> eff=66 < 100 拦。
     * 台面内部起点仍由连续矩形起点豁免放行（w1/w2）。 */
    assert(!wall(800,310,800,113,45)); /* 台面内部移动：不碰外缘 */
    assert(!wall(800,310,1100,113,45));/* 从台面飞出：不拦 */
    assert(wall(580,113,700,113,45));  /* 外部进入 row0，eff31 拦 */
    assert(wall(1100,113,580,113,45)); /* 反向进入 row0，eff31 拦 */
    assert(wall(580,310,700,310,45));  /* v361: 旧为放行(阈值27.9)，今拦 */
    assert(wall(800,415,800,310,30));  /* 从下方外部进入 row2，eff16 拦 */
    assert(wall(580,113,700,113,80));  /* v361: 旧为放行(阈值43)，今拦 */
    assert(!wall(580,415,700,415,10)); /* feet415 在台面矩形外，不碰 */
}
static void splash_hit(Bullet *b,Zombie *z){z->hp-=b->dmg;}
static void check_cross_terrain_splash(void){
    const char *shots[]={"Popcorn","IcePopcorn"};
    for(int p=0;p<2;++p){
        memset(g.zombies,0,sizeof(g.zombies));
        /* Hit row 3 column 7 on the deck. Row 4 below it uses flat X, so
         * both neighbors must be mapped separately from the impact. */
        for(int i=0;i<6;i++){
            int r=i?3:2,c=i?3+i:6;
            g.zombies[i]=(Zombie){.used=1,.type=ztype_by_name("ZombieNormal"),.hp=1000,
                                  .row=r,.x=terrain_cell_cx(r,c)};
        }
        float x=terrain_cell_cx(2,6), y=terrain_cell_shot_y(&g,2,6);
        Bullet b={.used=1,.lob=1,.target_row=2,.dmg=100,.ptype=proj_by_name(shots[p]),
                  .x=x,.y=y-1,.target_x=x,.target_y=y,.vy=110,.snap_x=1};
        const BattleProjectileEffects effects={.hit=splash_hit};
        update_lob(&world,&b,0.02f,&effects);
        assert(!b.used && g.zombies[0].hp==900);
        for(int i=1;i<6;i++)assert(g.zombies[i].hp==((i>=2 && i<=4)?950:1000));
    }
    memset(g.zombies,0,sizeof(g.zombies));
}
static void check_aim_bounds(void){
    /* Invert every actual touch point, including the small strip of screen
     * beyond the lower lawn at the right edge of a highland map. */
    const float saved=CAM_X;
    const float cameras[]={90.6f,0,127.5f};
    for(int k=0;k<3;k++){
        CAM_X=cameras[k];
        int seen[5]={0};
        for(int sy=0;sy<SCREEN_H;sy++)for(int sx=0;sx<SCREEN_W;sx++){
            int row,col;
            if(!grid_cell_at_screen(&g,sx,sy,&row,&col))continue;
            float x=sx,y=sy;
            cannon_clamp_target(&g,&x,&y);
            int tr=cannon_row_at(&g,x,y);
            assert(tr==row && terrain_point_grid_col(tr,x)==col);
            if(terrain_is_highland_cell(row,col))assert(x==sx && y==sy);
            ++seen[row];
        }
        for(int row=0;row<5;row++)assert(seen[row]>0);
    }
    CAM_X=saved;
}

/* Randomness changes the projected position, not the shot's altitude.
 * Two out of these four kernels previously hit the roof on the first tick. */
static const float jitter[]={0,46,48,49.5f};
static int draws;
static float corn_random(float lo,float hi){
    assert(draws<8);
    if(draws++%2){assert(lo==300 && hi==400);return 350;}
    assert(lo==-S(50) && hi==S(50));
    return S(jitter[(draws-1)/2]);
}
void audio_sfx_play_pick(const char *key,int n){assert(!strcmp(key,"ProjectileThrow") && n==2);}
static void corn_shots(void){
    memset(g.bullets,0,sizeof(g.bullets));
    const BattlePlantEffects effects={.rndf=corn_random};
    BattlePlantsContext ctx={.world=&g,.effects=&effects};
    const int r=2,c=1;
    Plant *pot=&g.plants[r][c][TD_SLOT_POT], *p=&g.plants[r][c][TD_SLOT_GROUND];
    *pot=(Plant){.used=1,.type=pb_type_of_name("PlantPot")};
    *p=(Plant){.used=1,.type=pb_type_of_name("PlantCornRotater")};
    const float x=cell_cx(c),y=cell_shot_y(r)+S(g.roof_dy[c]-24.0f);
    plant_fire_lane_corn_rotater(&ctx,p,r,c,pdef(p->type),(PlantShotTargets){.front=1});
    assert(draws==8 && !g.bullets[4].used);
    for(int i=0;i<4;i++){
        Bullet *b=&g.bullets[i];
        assert(b->used && b->angle && b->vx==350 && b->vy==0);
        assert(fabsf(b->x-x)<.001f && fabsf(b->y-(y+S(jitter[i])))<.001f);
        assert(fabsf(b->fly_z-projectile_launch_z(r,y))<.001f);
        update_angle(&world,b,1.0f/60.0f,&fx);
        assert(b->used && fabsf(b->x-(x+350.0f/60.0f))<.001f);
    }
    *pot=(Plant){0};*p=(Plant){0};
}
int main(void){
    TowerDefenseLevelConfig lv={.map="DaveHighlandDay"};
    g_level=&lv;
    world=battle_projectile_world(g.bullets,g.zombies);
    world.map=&g;
    type=pb_type_of_name("PlantCherryPea");
    assert(type && pb_explode(type,&ex) && ex.method==PB_EXP_BURST);
    check_aim_bounds();
    const char *maps[]={"DaveHighlandDay","DaveHighlandNight","DaveHighlandSnow"};
    for(int m=0;m<3;m++){
        lv.map=maps[m];
        for(int r=0;r<3;r++)for(int c=4;c<9;c++){
            burst_cross(r,c,0,0);
            burst_cross(r,c,1,0);
            burst_cross(r,c,1,40);
            touch_and_height(r,c);
        }
        adjacent_hits();
        cannon_aoe();
        check_cross_terrain_splash();
        manual_shot(2,6,40);
        manual_shot(2,8,-41);
        boundaries();
    }
    lv.map="Frontlawn";
    assert(!wall(580,113,700,113,10));
    burst_cross(2,6,0,0);
    manual_shot(2,6,0);
    lv.map="Roof";
    g.is_roof=1;
    GRID_Y=107; CELL_W=80; CELL_H=82;
    for(int i=0;i<9;i++)g.roof_dy[i]=fmaxf(0,90-20*i);
    manual_shot(2,2,0);
    manual_shot(2,2,30);
    manual_shot(2,6,30);
    corn_shots();
    printf("PASS 3 highland maps, 15 cells, 360-shot plant/center/low-tap bursts, "
           "adjacent hits, splash, walls, full-screen aim, manual cannon and roof corn jitter\n");
}
'''

with tempfile.TemporaryDirectory() as td:
    exe = Path(td) / "terrain"
    flags = ["-std=gnu11", "-O1", "-ffunction-sections", "-fdata-sections",
             "-Wl,-dead_strip" if sys.platform == "darwin" else "-Wl,--gc-sections"]
    if os.environ.get("SANITIZE"):
        flags.extend(["-fsanitize=address,undefined", "-fno-omit-frame-pointer"])
    sources = [src / "gameplay/plant_behavior.c", src / "animation/plant_visual_action.c"]
    sources += [src / "battle" / ("battle_" + n + ".c")
                for n in ("projectile_policy", "common", "collision", "zombie_vehicle", "entities")]
    subprocess.run([os.getenv("CC", "cc"), *flags, *["-I" + str(p) for p in includes],
                    "-x", "c", "-", *sources, "-lm", "-o", exe],
                   input=probe, text=True, check=True)
    subprocess.run([exe], cwd=td, check=True)
