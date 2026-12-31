#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "input_probe_bindings.h"
#include "battle_geometry.h"
Game g;
BattleInputFrame inp;
const TowerDefenseLevelConfig *g_level;
int s_hp_mult,s_seeds[8],s_seed_n;
static Game production;
static Game *active;
static int free_sun,no_cd,multiplier;
static unsigned int events[128],saved[128];
static int count;
int legacy_battle_update(float);
static void event(unsigned int x) {assert(count<128);events[count++]=x;}
int cheat_sun_free(void) {event(100);return free_sun;}
int cheat_no_cd(void) {event(101);return no_cd;}
int cheat_hp_multiplier(void) {event(102);return multiplier;}
int input_repeat(unsigned int mask) {event(mask+1000);return !!(inp.pressed&mask);}
void battle_tick(float dt) {event(200);active->t+=dt;}
void battle_start(const TowerDefenseLevelConfig *level,const int *seeds,int n) {
    event(201);assert(level==g_level && seeds==s_seeds && n==s_seed_n);
    memset(active,0,sizeof *active);active->state=ST_PLAY;active->sun=level->sunManager.begin;
}
static const BattleInputButtons buttons={SCE_CTRL_START,SCE_CTRL_SQUARE,SCE_CTRL_UP,SCE_CTRL_DOWN,
 SCE_CTRL_LEFT,SCE_CTRL_RIGHT,SCE_CTRL_LTRIGGER,SCE_CTRL_L2,SCE_CTRL_RTRIGGER,SCE_CTRL_R2,SCE_CTRL_CROSS,SCE_CTRL_CIRCLE};
static const BattleInputServices services={&buttons,input_repeat,{cheat_sun_free,cheat_no_cd,cheat_hp_multiplier}};
static int production_update(float dt,int *hp) {
    int result=battle_input_update(&production,g_level,dt,&inp,hp,&services);
    if(result==BATTLE_INPUT_RESTART) {battle_start(g_level,s_seeds,s_seed_n);return BATTLE_RUNNING;}
    if(result==BATTLE_INPUT_TICK) {battle_tick(dt);return BATTLE_RUNNING;}
    return result;
}
static void initialize(int c) {
    memset(&g,0,sizeof g);g.state=(c%6==0)?ST_WIN:(c%6==1?ST_LOSE:ST_PLAY);
    g.end_timer=(c%3)?0.5f:0.0f;g.cursor_row=2;g.cursor_col=3;g.shovel=c%2;
    g.sun=(c%4)?500.0f:0;g.seed_count=(c%5==0)?0:(c%5==1?8:2);g.selected=0;
    for(int i=1;i<=g.seed_count;i++) {
        g.seeds[i].plant_type=(c+i)%TD_PLANT_COUNT+1;g.seeds[i].cost=50;
        g.seeds[i].cd=(c%7==0)?3:0;g.seeds[i].cd_max=7;g.seeds[i].once=c%3==0;
    }
    for(int sl=0;sl<TD_SLOT_COUNT;sl++) {
        Plant *p=&g.plants[2][3][sl];p->type=c%TD_PLANT_COUNT+1;p->used=(c%4==0 || (c%4==1 && sl==TD_SLOT_GROUND));
        p->hp=100;p->max_hp=300;p->fire_timer=p->melee_timer=p->chew_timer=42;p->shield=2;p->shield_hp=3;
    }
    if(c%4==2){g.suns[0].used=1;g.suns[0].x=cell_cx(3);g.suns[0].y=cell_cy(2);g.suns[0].value=25;}
    if(c%4==3){g.packets[0].used=1;g.packets[0].x=cell_cx(3);g.packets[0].y=cell_cy(2);g.packets[0].plant_type=1;}
    multiplier=c%2?10:1;free_sun=c%3==0;no_cd=c%4==0;s_hp_mult=1;
    s_seed_n=2;s_seeds[0]=1;s_seeds[1]=2;
}
static void frame(int c,int tick) {
    inp=(BattleInputFrame){0};
    static const unsigned int keys[]={SCE_CTRL_CROSS,SCE_CTRL_CIRCLE,SCE_CTRL_START,SCE_CTRL_SQUARE,
       SCE_CTRL_UP|SCE_CTRL_DOWN|SCE_CTRL_LEFT|SCE_CTRL_RIGHT,
       SCE_CTRL_LTRIGGER|SCE_CTRL_L2|SCE_CTRL_RTRIGGER|SCE_CTRL_R2,
       SCE_CTRL_CROSS|SCE_CTRL_SQUARE|SCE_CTRL_START,0};
    inp.pressed=keys[(c+tick)%8];
    inp.tap=(c+tick)%2;
    switch((c/8+tick)%5) {
      case 0:inp.tap_x=(int)cell_cx(3);inp.tap_y=(int)cell_cy(2);break;
      case 1:inp.tap_x=910;inp.tap_y=55;break;
      case 2:inp.tap_x=150;inp.tap_y=10;break;
      case 3:inp.tap_x=-1;inp.tap_y=600;break;
      default:inp.tap_x=960;inp.tap_y=44;break;
    }
}
int main(void) {
    TowerDefenseLevelConfig level={0};level.lineMask=31;level.plantMask=31;level.sunManager.begin=50;g_level=&level;
    int steps=0;
    for(int c=0;c<3200;c++) {
        initialize(c);production=g;int production_hp=s_hp_mult;
        level.plantMask=c%3?31:4;level.lineMask=c%5?31:4;
        for(int tick=0;tick<3;tick++) {
            frame(c,tick);float dt=(tick==0)?0:.25f;
            active=&g;count=0;int result=legacy_battle_update(dt);int n=count;
            memcpy(saved,events,(size_t)n*sizeof(unsigned int));
            active=&production;count=0;int actual=production_update(dt,&production_hp);
            if(result!=actual || s_hp_mult!=production_hp || memcmp(&g,&production,sizeof g)) {
                fprintf(stderr,"input mismatch c=%d tick=%d\n",c,tick);return 1;
            }
            assert(n==count && !memcmp(saved,events,(size_t)n*sizeof(unsigned int)));steps++;
        }
    }
    printf("PASS %d input/action steps; state, repeat/cheat query order, planting/pickup/shovel and restart/tick/result flow\n",steps);
    return 0;
}
