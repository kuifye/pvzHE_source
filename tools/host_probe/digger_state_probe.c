/* Test the actual miner update and projectile policy with battle host stubs. */
#define main frozen_zombie_probe_main
#include "zombies_probe.c"
#undef main
#include "battle_projectile_policy.h"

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
    TowerDefenseLevelConfig level={0};level.lineMask=31;
    const BattleZombieEffects effects={&plants,zombie_start_death,zombie_land};
    memset(&production,0,sizeof production);production.state=ST_PLAY;active=&production;
    const TowerDefenseZombieDef *def=td_zombie_find("ZombieDigger");assert(def);
    int i=battle_zombies_spawn(active,rndf,(int)(def-TD_ZOMBIE_DEFS),2,cell_cx(4));
    assert(i>=0);
    Zombie *z=&production.zombies[i];
    assert(z->dig==1 && !z->dig_reversed);
    Bullet bullet={0};
    assert(!battle_projectile_target_allowed(z,&bullet,BATTLE_TARGET_ACQUIRE));
    z->x=W2SX(MOWER_WORLD_X)+31.0f;
    battle_zombies_update(&production,&level,0.1f,&effects);
    assert(z->dig==2 && z->dig_reversed && z->dig_t==0.0f);
    assert(!battle_projectile_target_allowed(z,&bullet,BATTLE_TARGET_ACQUIRE));
    battle_zombies_update(&production,&level,0.75f,&effects);
    assert(z->dig_t>=0.75f && battle_projectile_target_allowed(z,&bullet,BATTLE_TARGET_ACQUIRE));
    battle_zombies_update(&production,&level,1.25f,&effects);
    battle_zombies_update(&production,&level,1.75f,&effects);
    assert(z->dig_t>=3.75f);
    float previous=z->x;
    battle_zombies_update(&production,&level,0.1f,&effects);
    assert(z->x>previous && production.state==ST_PLAY);
    /* After turning, an edible plant on the right is a target. */
    int plant_type=0;
    for(int j=0;j<TD_PLANT_COUNT;j++)
        if(!strcmp(TD_PLANTS[j].saveName,"PlantPeaShooterSingle")) { plant_type=j+1; break; }
    assert(plant_type);
    z->x=cell_cx(3)-40.0f;
    int target_col=zombie_col(z->x+48.0f);
    assert(target_col>=0 && target_col<COLS);
    Plant *plant=&production.plants[2][target_col][TD_SLOT_GROUND];
    plant->used=1;plant->type=plant_type;plant->hp=plant->max_hp=300.0f;
    previous=z->x;
    battle_zombies_update(&production,&level,0.1f,&effects);
    assert(z->eating && z->x==previous && plant->hp<300.0f);
    plant->used=0;z->eating=0;
    z->x=LAWN_RIGHT_S+S(151.0f);
    battle_zombies_update(&production,&level,0.1f,&effects);
    assert(!z->used && production.state==ST_PLAY);
    /* A magnet removes Pick underground and causes early emergence without
     * the direction flip reserved for reaching the left boundary. */
    memset(&production,0,sizeof production);production.state=ST_PLAY;
    i=battle_zombies_spawn(active,rndf,(int)(def-TD_ZOMBIE_DEFS),2,cell_cx(4));
    assert(i>=0);z=&production.zombies[i];
    int magnet_type=0;
    for(int j=0;j<TD_PLANT_COUNT;j++)
        if(!strcmp(TD_PLANTS[j].saveName,"PlantMagnetnut")) { magnet_type=j+1; break; }
    assert(magnet_type && pb_is_magnet(magnet_type));
    Plant *magnet=&production.plants[2][4][TD_SLOT_GROUND];
    magnet->used=1;magnet->type=magnet_type;magnet->hp=magnet->max_hp=4000;
    magnet->magnet_timer=1.4f;
    float hp=z->hp;
    battle_plants_update(&production,0.2f,&plants);
    assert(z->dig==2 && z->dig_t==0.0f && !z->dig_reversed && z->hp==hp);
    puts("PASS miner underground, phases, reverse movement and map exit");
    return 0;
}
