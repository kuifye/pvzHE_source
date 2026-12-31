/* Reuse the battle host harness, but test the new behavior directly rather
 * than comparing it with the deliberately obsolete unbounded-spawn fixture. */
#define main frozen_zombie_probe_main
#include "zombies_probe.c"
#undef main
#include "battle_entities.h"

int zombie_sprite_native_event_time(int type,int st,int var,const char *command,
                                    double *time,double *duration) {
    (void)type;(void)st;(void)var;(void)command;(void)time;(void)duration;return 0;
}
int zombie_sprite_native_events(int type,int st,int var,double from,double to,
                                int start,const char *command,uint64_t *count,double *duration) {
    (void)type;(void)st;(void)var;(void)from;(void)to;(void)start;
    (void)command;(void)count;(void)duration;return 0;
}

int main(void) {
    TowerDefenseLevelConfig level={0};
    level.lineMask=31;
    const BattleZombieEffects effects={&plants,zombie_start_death,zombie_land};
    memset(&production,0,sizeof(production));
    production.state=ST_PLAY;
    for(int r=0;r<ROWS;r++) production.mower_alive[r]=1;
    active=&production;
    const TowerDefenseZombieDef *def=td_zombie_find("ZombieDisco");
    assert(def);
    int owner_index=battle_zombies_spawn(active,rndf,(int)(def-TD_ZOMBIE_DEFS),2,cell_cx(4));
    assert(owner_index>=0);
    Zombie *owner=&production.zombies[owner_index];
    assert(owner->dance_state == 3);
    owner->x = owner->dance_intro_x - S(CELL_W * 2.5f + 1.0f);
    battle_zombies_update(&production,&level,0.01f,&effects);
    assert(owner->dance_state == 1);
    owner->dance_state=1;owner->dance_t=0;owner->spawn_done=0;
    battle_zombies_update(&production,&level,0.7f,&effects);
    ZombieHandle old[4];
    for(int i=0;i<4;i++) {
        old[i]=owner->dancer_slots[i];
        assert(battle_zombie_resolve(production.zombies,old[i]));
        for(int j=0;j<i;j++) assert(old[i].slot_plus_one!=old[j].slot_plus_one);
    }
    /* After rising, all members advance by the owner's displacement. */
    owner->dance_state=0;owner->dance_t=0;
    float owner_x=owner->x, before[4];
    for(int i=0;i<4;i++) {
        Zombie *child=battle_zombie_resolve(production.zombies,old[i]);
        child->rise_t=0;before[i]=child->x;
    }
    battle_zombies_update(&production,&level,0.1f,&effects);
    float dx=owner->x-owner_x;
    assert(dx < 0.0f);
    for(int i=0;i<4;i++) {
        Zombie *child=battle_zombie_resolve(production.zombies,old[i]);
        assert(fabsf((child->x-before[i])-dx)<0.001f);
    }
    /* An attacking dancer stops the rest of the formation. */
    Zombie *blocked=battle_zombie_resolve(production.zombies,old[0]);
    blocked->eating=1;owner_x=owner->x;
    for(int i=0;i<4;i++) before[i]=battle_zombie_resolve(production.zombies,old[i])->x;
    battle_zombies_update(&production,&level,0.1f,&effects);
    assert(owner->x==owner_x);
    for(int i=0;i<4;i++) assert(battle_zombie_resolve(production.zombies,old[i])->x==before[i]);
    /* Living, unblocked dancers use the same dance phase as their owner. */
    owner->dance_state=2;owner->dance_t=0;owner->dancer_hold=0;
    for(int i=0;i<4;i++) {
        Zombie *child=battle_zombie_resolve(production.zombies,old[i]);
        child->eating=0;before[i]=child->x;
    }
    battle_zombies_update(&production,&level,0.1f,&effects);
    for(int i=0;i<4;i++) {
        Zombie *child=battle_zombie_resolve(production.zombies,old[i]);
        assert(child->dancer_dancing && child->x==before[i]);
    }
    owner->dance_state=0;owner->dance_t=10.0f;
    battle_zombies_update(&production,&level,0.01f,&effects);
    assert(owner->dance_state == 2); /* full formation -> dance, not Point */
    owner->dance_state=1;owner->dance_t=0;owner->spawn_done=0;
    battle_zombies_update(&production,&level,0.7f,&effects);
    for(int i=0;i<4;i++) assert(owner->dancer_slots[i].generation==old[i].generation);
    Zombie *removed=battle_zombie_resolve(production.zombies,old[2]);
    assert(removed); removed->used=0;
    owner->dance_state=1;owner->dance_t=0;owner->spawn_done=0;
    battle_zombies_update(&production,&level,0.7f,&effects);
    assert(!battle_zombie_resolve(production.zombies,old[2]));
    assert(battle_zombie_resolve(production.zombies,owner->dancer_slots[2]));
    for(int i=0;i<4;i++) if(i!=2) assert(owner->dancer_slots[i].generation==old[i].generation);
    /* DanceProcessing in the original permits an attack and pauses the dance. */
    int plant_type=0;
    for(int j=0;j<TD_PLANT_COUNT;j++)
        if(!strcmp(TD_PLANTS[j].saveName,"PlantPeaShooterSingle")) { plant_type=j+1; break; }
    assert(plant_type);
    owner->x=cell_cx(4); owner->dance_state=2; owner->dance_t=0.25f;
    owner->eating=0;
    int col=zombie_col(owner->x);
    Plant *target=&production.plants[owner->row][col][TD_SLOT_GROUND];
    target->used=1; target->type=plant_type; target->hp=target->max_hp=300.0f;
    battle_zombies_update(&production,&level,0.1f,&effects);
    assert(owner->eating && owner->dance_state==2 && owner->dance_t==0.25f);
    target->used=0;
    battle_zombies_update(&production,&level,0.1f,&effects);
    assert(!owner->eating && owner->dance_t>0.25f);
    puts("PASS dancer slot occupancy, replacement and generation safety");
    return 0;
}
