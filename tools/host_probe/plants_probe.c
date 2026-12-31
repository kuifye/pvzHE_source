#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle_plants.h"
#include "battle_world.h"
#include "battle_geometry.h"
#include "battle_entities.h"
#include "orig/td_zombie.h"
Game g;
static Game production;
static Game *active;
void legacy_plants_update(Game*,float,const BattlePlantEffects*);
void legacy_plants_explode(Game*,const BattlePlantEffects*,const PbExplode*,int,int,int);
void legacy_plants_death_spawn(Game*,const BattlePlantEffects*,Plant*,int,int);
void legacy_plants_cast_haste(Game*);
typedef struct {int kind,a,b;float value;} Event;
static Event log_items[32768],saved[32768];
static int count;
static unsigned int rng;
static void event(int kind,int a,int b,float value) {
    assert(count<32768);log_items[count++]=(Event){kind,a,b,value};
}
unsigned int rnd(void) {
    rng=rng*1103515245u+12345u;unsigned int v=(rng>>16)&0x7fff;
    event(0,(int)v,0,0);return v;
}
float rndf(float a,float b) {return a+(b-a)*(float)(rnd()%1000)/1000.0f;}
void damage_zombie(Zombie *z,float damage) {
    event(1,(int)(z-active->zombies),z->used,damage);
    if(z->used && damage>0) {z->hp-=damage;if(z->hp<=0)z->dying=1;}
}
void damage_zombie_body(Zombie *z,float damage) {
    event(2,(int)(z-active->zombies),z->used,damage);
    if(z->used && damage>0) {z->hp-=damage;if(z->hp<=0)z->dying=1;}
}
int spawn_zombie(int type,int row,float x) {
    event(3,type,row,x);
    for(int i=0;i<ZOMBIE_COUNT;i++) if(!active->zombies[i].used) {
        Zombie *z=&active->zombies[i];
        if(!battle_zombie_begin_lifetime(z,&active->zombie_sequence))return -1;
        z->type=type;z->row=row;z->x=x;z->hp=z->max_hp=100;return i;
    }
    return -1;
}
void spawn_sun(float x,float y,int value) {battle_world_spawn_sun(active,x,y,value);}
float zombie_sprite_world_h(int type) {return type%3?166.0f:0.0f;}
static void initialize(int type,int mode) {
    memset(&g,0,sizeof g);g.zombie_sequence=128;
    for(int i=0;i<ZOMBIE_COUNT;i++) {
        Zombie *z=&g.zombies[i];z->used=(mode==7 || (mode!=8 && i<18));z->generation=(unsigned)i+1;
        z->type=i%TD_ZOMBIE_DEF_COUNT;z->row=i%ROWS;z->x=cell_cx(2)+(float)((i%6)-2)*20;
        z->hp=z->max_hp=1000;z->armor_hp=200;z->armor=i%2;
        z->air=(mode%3==0 && i%2);z->hypno=(i%7==0);z->dying=(i%11==0);
    }
    for(int r=1;r<4;r++) {
        Plant *p=&g.plants[r][2][0];p->used=1;p->type=type;p->row=r;p->col=2;
        p->hp=p->max_hp=300;p->fire_timer=p->melee_timer=p->spike_timer=30;
        p->act_timer=(mode%2)?40:0;p->patch_timer=2;p->magnet_timer=20;
        p->arm_timer=(mode%2)?0:.01f;p->armed=mode%2;
        p->haste=(mode%3)?2:0;p->sun_timer=30;p->spawn_timer=(mode==2)?.01f:0;
        p->rain_left=(mode==3)?2:0;p->rain_timer=0;
        p->splat_left=(mode==4)?2:0;p->splat_timer=0;
    }
    for(int i=0;i<128;i++) {
        Zombie *z=&g.zombies[i];
        if(mode==9)z->x=cell_cx(0)-60;
        if(mode==10){z->row=i%2?0:4;z->x=cell_cx(4);}
        if(mode==11){z->dying=1;z->hypno=i%2;z->air=!(i%2);}
    }
    if(mode==12) {
        for(int i=0;i<BULLET_COUNT;i++)g.bullets[i].used=1;
        for(int r=1;r<4;r++){g.plants[r][2][0].burst_left=2;g.plants[r][2][0].burst_timer=.01f;}
    }
    if(mode==13) {
        g.plants[0][2][0]=g.plants[1][2][0];g.plants[0][2][0].row=0;
        g.plants[4][2][0]=g.plants[3][2][0];g.plants[4][2][0].row=4;
    }
    if(mode==5)for(int i=0;i<BULLET_COUNT;i++)g.bullets[i].used=1;
    if(mode==6)for(int i=0;i<32;i++)g.suns[i].used=1;
}
static void compare_events(int n) {
    assert(n==count);
    for(int i=0;i<n;i++)assert(saved[i].kind==log_items[i].kind && saved[i].a==log_items[i].a && saved[i].b==log_items[i].b && saved[i].value==log_items[i].value);
}
int main(void) {
    const BattlePlantEffects effects={rnd,rndf,damage_zombie,damage_zombie_body,spawn_zombie,damage_zombie};
    int steps=0;
    for(int type=1;type<=TD_PLANT_COUNT;type++)for(int mode=0;mode<15;mode++) {
        initialize(type,mode);production=g;
        for(int tick=0;tick<5;tick++) {
            if(mode==14)for(int i=0;i<128;i++) {
                g.zombies[i].used=production.zombies[i].used=(i<18 && tick!=1);
            }
            float dt=tick%2?.25f:1.0f;unsigned int seed=(unsigned)(type*100+mode*7+tick);
            active=&g;rng=seed;count=0;legacy_plants_update(&g,dt,&effects);
            int n=count;memcpy(saved,log_items,(size_t)n*sizeof(Event));unsigned int expected_rng=rng;
            active=&production;rng=seed;count=0;battle_plants_update(&production,dt,&effects);
            if(memcmp(&g,&production,sizeof g)) {fprintf(stderr,"state mismatch type=%d mode=%d tick=%d\n",type,mode,tick);for(size_t off=0,n=0;off<sizeof g && n<20;off++) if(((unsigned char*)&g)[off]!=((unsigned char*)&production)[off]) {fprintf(stderr,"offset %zu: %u != %u\n",off,((unsigned char*)&g)[off],((unsigned char*)&production)[off]);n++;} fprintf(stderr,"plants=%zu zombies=%zu bullets=%zu suns=%zu\n",(size_t)((char*)&g.plants-(char*)&g),(size_t)((char*)&g.zombies-(char*)&g),(size_t)((char*)&g.bullets-(char*)&g),(size_t)((char*)&g.suns-(char*)&g));return 1;}
            assert(rng==expected_rng);compare_events(n);steps++;
        }
    }
    printf("PASS %d plant phase steps across %d types; full state, RNG and damage/spawn order; no/back/cross-row targets, pool limits, lost/reacquired bursts (host effects)\n",steps,TD_PLANT_COUNT);
    return 0;
}
