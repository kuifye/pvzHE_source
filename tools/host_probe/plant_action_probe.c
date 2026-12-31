/* Verify the real plant update starts the visual before its existing shot. */
#define main frozen_zombie_probe_main
#include "zombies_probe.c"
#undef main
int zombie_sprite_native_event_time(int t,int s,int v,const char *c,double *x,double *d)
{ (void)t;(void)s;(void)v;(void)c;(void)x;(void)d;return 0; }
int zombie_sprite_native_events(int t,int s,int v,double f,double to,int st,const char *c,uint64_t *n,double *d)
{ (void)t;(void)s;(void)v;(void)f;(void)to;(void)st;(void)c;(void)n;(void)d;return 0; }
int main(void) {
    memset(&production,0,sizeof production);production.state=ST_PLAY;active=&production;
    int type=0;
    for(int i=0;i<TD_PLANT_COUNT;i++)
        if(!strcmp(TD_PLANTS[i].saveName,"PlantPeaShooterSingle")) {type=i+1;break;}
    assert(type);
    Plant *p=&production.plants[2][3][TD_SLOT_GROUND];
    p->used=1;p->type=type;p->hp=p->max_hp=300.0f;
    const TowerDefensePlantRow *d=&TD_PLANTS[type-1];
    float interval=pb_fire_interval(type,d->fireInterval);assert(interval>0.5f);
    p->fire_timer=interval-0.34f;
    const TowerDefenseZombieDef *def=td_zombie_find("ZombieNormal");assert(def);
    assert(battle_zombies_spawn(active,rndf,(int)(def-TD_ZOMBIE_DEFS),2,cell_cx(6))>=0);
    battle_plants_update(&production,0.02f,&plants);
    assert(p->visual_action.kind==PLANT_VISUAL_FIRE);
    for(int i=0;i<BULLET_COUNT;i++) assert(!production.bullets[i].used);
    float before=p->visual_action.elapsed;p->freeze=0.1f;
    battle_plants_update(&production,0.02f,&plants);
    assert(p->visual_action.elapsed==before);p->freeze=0;
    int fired=0;
    for(int step=0;step<30 && !fired;step++) {
        battle_plants_update(&production,0.02f,&plants);
        for(int i=0;i<BULLET_COUNT;i++) if(production.bullets[i].used) fired=1;
    }
    assert(fired && p->visual_action.kind==PLANT_VISUAL_FIRE);
    assert(fabsf(p->visual_action.elapsed-12.0f/36.0f)<0.025f);
    puts("PASS actual shot timing and frozen visual clock");
    return 0;
}
