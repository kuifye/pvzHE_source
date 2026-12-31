#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle_zombies.h"
#include "battle_damage.h"
#include "battle_geometry.h"
#include "orig/td_zombie.h"
#include "zombie_sprite.h"
Game g;
static Game production;
static Game *active;
const TowerDefenseLevelConfig *g_level;
int legacy_zombies_update(Game*,const TowerDefenseLevelConfig*,float,const BattleZombieEffects*);
int legacy_zombies_spawn(Game*,float(*)(float,float),int,int,float);
void legacy_zombies_throw_part(Zombie*,int);
void legacy_zombies_update_parts(Zombie*,float);
typedef struct {int kind,a,b;float value;} Event;
static Event events[65536],saved[65536];
static int count;
static unsigned int rng;
static void event(int kind,int a,int b,float value) {
    assert(count<65536);events[count++]=(Event){kind,a,b,value};
}
static unsigned int rnd(void) {rng=rng*1103515245u+12345u;event(0,0,0,0);return (rng>>16)&0x7fff;}
float rndf(float a,float b) {return a+(b-a)*(float)(rnd()%1000)/1000.0f;}
float zombie_sprite_world_h(int type) {event(10,type,0,0);return type%3?166.0f:0;}
int zombie_sprite_has_part(int type,int part) {event(11,type,part,0);return type%2;}
float zombie_sprite_scale_for(int type,float h) {event(12,type,0,h);return h/166.0f;}
int zombie_sprite_part_rect(int type,int part,float x,float y,float h,float out[4]) {
    event(13,type,part,h);out[0]=x-10;out[1]=y;out[2]=20;out[3]=30;return 1;
}
int zombie_sprite_anim(int type,int st,int var,int *frames,float *fps) {
    event(14,type,st,(float)var);*frames=(st==ZS_GASP)?12:24;*fps=12;return type%5!=0;
}
int zombie_sprite_anim_ev(int type,int st,int var,int *frames,float *fps,int *ev) {
    event(15,type,st,(float)var);*frames=33;*fps=12;*ev=(st==ZS_JUMP)?12:21;return type%5!=0;
}
int zombie_sprite_has_attack(int type) {event(16,type,0,0);return type%2;}
const AnimClip *zombie_sprite_clip(int type,int st,int var) {
    static const AnimEvent e={21,"smash",0};
    static const AnimClip clips[]={{"attack",33,1,12,&e,1},{"fallback",33,1,12,0,0}};
    event(17,type,st,(float)var);return &clips[type%2];
}
int spawn_zombie(int type,int row,float x) {
    event(3,type,row,x);return battle_zombies_spawn(active,rndf,type,row,x);
}
static void part(Zombie *z,int which) {
    event(4,(int)(z-active->zombies),which,0);
    if(active==&g)legacy_zombies_throw_part(z,which);else battle_zombies_throw_part(z,which);
}
static int death_clip(int type,int var,int *frames,float *fps) {return zombie_sprite_anim(type,ZS_DEATH,var,frames,fps);}
static void imp(int row,float x) {spawn_zombie((int)(td_zombie_find("ZombieImp")-TD_ZOMBIE_DEFS),row,x);}
static const BattleDamageEffects damage={part,death_clip,imp};
static BattleDamageRules rules(Zombie *z) {
    const TowerDefenseZombieDef *d=(z->type<0 || z->type>=TD_ZOMBIE_DEF_COUNT)?td_zombie_find("ZombieNormal"):&TD_ZOMBIE_DEFS[z->type];
    return (BattleDamageRules){d->hp,S(td_zombie_find("ZombieNormal")->speed)};
}
void damage_zombie(Zombie *z,float value) {event(1,(int)(z-active->zombies),0,value);battle_damage_normal(z,value,rules(z),&damage);}
static void damage_body(Zombie *z,float value) {event(2,(int)(z-active->zombies),0,value);battle_damage_body(z,value,rules(z),&damage);}
void zombie_start_death(Zombie *z) {event(5,(int)(z-active->zombies),0,0);battle_damage_start_death(z,&damage);}
void zombie_land(Zombie *z) {event(6,(int)(z-active->zombies),0,0);battle_damage_land(z,S(td_zombie_find("ZombieNormal")->speed));}
static const BattlePlantEffects plants={rnd,rndf,damage_zombie,damage_body,spawn_zombie,damage_zombie};
void apply_explode(const PbExplode *ex,int r,int c,int air) {battle_plants_explode(active,&plants,ex,r,c,air);}
void plant_death_spawn(Plant *p,int r,int c) {battle_plants_death_spawn(active,&plants,p,r,c);}
void cast_haste(void) {battle_plants_cast_haste(active);}
static void compare(int n,unsigned int expected_rng,int type,int mode,int tick) {
    if(memcmp(&g,&production,sizeof g)) {fprintf(stderr,"zombie state mismatch type=%d mode=%d tick=%d\n",type,mode,tick);assert(0);}
    assert(n==count && rng==expected_rng);
    for(int i=0;i<n;i++)assert(events[i].kind==saved[i].kind && events[i].a==saved[i].a && events[i].b==saved[i].b && events[i].value==saved[i].value);
}
static void initialize(int type,int mode) {
    memset(&g,0,sizeof g);g.zombie_sequence=128;g.state=ST_PLAY;
    for(int r=0;r<ROWS;r++) {g.mower_alive[r]=(mode!=15);g.mower_x[r]=W2SX(MOWER_WORLD_X);}
    int used=mode==14?ZOMBIE_COUNT:4;
    for(int i=0;i<used;i++) {
        Zombie *z=&g.zombies[i];const TowerDefenseZombieDef *d=&TD_ZOMBIE_DEFS[type];
        z->used=1;z->generation=(unsigned)i+1;z->type=type;z->row=2;z->x=cell_cx(3)+(float)i*40;
        z->hp=z->max_hp=d->hp+d->armor;z->armor_hp=d->armor;z->armor=d->metal;z->speed=S(d->speed);
        z->zbh=d->behave;z->air=td_zombie_is_air(d);z->pogo=!!(z->zbh&TD_ZBF_POGO);z->pole_state=!!(z->zbh&TD_ZBF_POLE);
        z->dance_state=mode%3;z->dance_t=10;z->atk_t=2.5f;
        if(mode==0)z->hp=-1;
        if(mode==1){z->dying=1;z->die_dur=.4f;z->die_scale=1;}
        if(mode==2){z->freeze=.1f;z->butter_time=2;}
        if(mode==3)z->butter_time=.1f;
        if(mode==4)z->gasp_play=1;
        if(mode==5)z->hypno=1;
        if(mode==6){z->dig=1;z->x=W2SX(MOWER_WORLD_X)+31;}
        if(mode==7){z->dig=2;z->dig_t=.2f;}
        if(mode==8)z->rise_t=.2f;
        if(mode==9){z->pole_state=2;z->pole_jt=.9f;}
        if(mode==10){z->cherry=.1f;z->slow=1;}
        if(mode==11){z->push_t=.3f;z->push_v=100;}
        if(mode==12)z->launch_t=.3f;
        if(mode==13){z->paper_angry=1;z->prt_live[0]=1;z->prt_y[0]=cell_bottom(2)-50;z->prt_scl[0]=1;z->prt_h[0]=20;}
        if(mode==15)z->x=W2SX(MOWER_WORLD_X)-27;
    }
    for(int c=0;c<COLS;c++)for(int sl=0;sl<2;sl++) {
        Plant *p=&g.plants[2][c][sl];p->used=1;p->type=(type*7+mode*3+c)%TD_PLANT_COUNT+1;
        p->hp=p->max_hp=50;p->armed=mode%2;p->floating=sl;p->slot=sl;
        if(mode%3==0){p->shield=1;p->shield_hp=20;}
    }
}
int main(void) {
    TowerDefenseLevelConfig level={0};g_level=&level;const BattleZombieEffects effects={&plants,zombie_start_death,zombie_land};int steps=0;
    for(int type=0;type<TD_ZOMBIE_DEF_COUNT;type++)for(int mode=0;mode<16;mode++) {
        level.lineMask=mode%2?31:4;initialize(type,mode);production=g;
        for(int tick=0;tick<5;tick++) {
            unsigned int seed=(unsigned int)(type*100+mode*7+tick);float dt=tick==4?3.0f:.25f;
            active=&g;rng=seed;count=0;int result=legacy_zombies_update(&g,&level,dt,&effects);
            int n=count;memcpy(saved,events,(size_t)n*sizeof(Event));unsigned int expected_rng=rng;
            active=&production;rng=seed;count=0;int actual=battle_zombies_update(&production,&level,dt,&effects);
            assert(result==actual);compare(n,expected_rng,type,mode,tick);steps++;
            if(result)break;
        }
    }
    for(int type=0;type<TD_ZOMBIE_DEF_COUNT;type++)for(int mode=0;mode<3;mode++) {
        initialize(type,14);
        if(mode!=1)g.zombies[7].used=0;
        if(mode==2)g.zombie_sequence=UINT64_MAX;
        for(int i=0;i<BULLET_COUNT;i++)g.bullets[i].hitmask[0]=~0ULL;
        production=g;
        active=&g;rng=17;count=0;int result=legacy_zombies_spawn(&g,rndf,type,2,cell_cx(4));
        int n=count;memcpy(saved,events,(size_t)n*sizeof(Event));unsigned int expected_rng=rng;
        active=&production;rng=17;count=0;int actual=battle_zombies_spawn(&production,rndf,type,2,cell_cx(4));
        assert(result==actual);compare(n,expected_rng,type,mode,-1);
        for(int part_index=0;part_index<2;part_index++) {
            active=&g;count=0;legacy_zombies_throw_part(&g.zombies[0],part_index);
            n=count;memcpy(saved,events,(size_t)n*sizeof(Event));expected_rng=rng;
            active=&production;count=0;battle_zombies_throw_part(&production.zombies[0],part_index);
            compare(n,expected_rng,type,mode,-2);
        }
        legacy_zombies_update_parts(&g.zombies[0],.5f);
        battle_zombies_update_parts(&production.zombies[0],.5f);
        assert(!memcmp(&g,&production,sizeof g));
    }
    printf("PASS %d zombie phase steps across %d types; state priority, early return, RNG, real damage/plant effects, host animation metadata; spawn reuse/full/overflow and fragment cases\n",steps,TD_ZOMBIE_DEF_COUNT);
    return 0;
}
