#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle_world.h"
#include "battle_geometry.h"
Game g;
static Game production;
const TowerDefenseLevelConfig *g_level;
void legacy_spawn_sun(float,float,int);
void legacy_sky(float,float*);
void legacy_cooldowns(float);
void legacy_mowers(float);
void legacy_pickups(float);
void legacy_result(void);
static unsigned int rng;
static int calls;
float rndf(float a,float b) {
    rng=rng*1103515245u+12345u; calls++;
    return a+(b-a)*(float)((rng>>16)%1000)/1000.0f;
}
static void same(void) { assert(!memcmp(&g,&production,sizeof g)); }
int main(void) {
    TowerDefenseLevelConfig level={0};g_level=&level;
    for(int c=0;c<1600;c++) {
        memset(&g,0,sizeof g);level.sunManager.open=c%2;
        level.sunManager.spawnInterval=(c%3)?5.0f:0.0f;level.sunManager.spawnNum=25.0f;
        level.waveManager.waveCount=c%3;g.wave_idx=c%4;g.zombie_alive_count=c%2;
        g.state=(c%3)?ST_PLAY:ST_LOSE;
        for(int i=0;i<32;i++) {
            g.suns[i].used=(c%5)?1:i%2;g.suns[i].y=cell_cy(3)+(float)(i-16);
            g.suns[i].vy=70;g.suns[i].life=(i%2)?0.25f:8.0f;
        }
        for(int i=0;i<8;i++) {g.packets[i].used=i%2;g.packets[i].life=(i%3)?15.0f:0.1f;}
        for(int i=1;i<P_KIND_COUNT;i++)g.seeds[i].cd=(i%2)?0.1f:-1.0f;
        for(int r=0;r<ROWS;r++) {
            g.mower_running[r]=(c+r)%2;g.mower_alive[r]=1;
            g.mower_x[r]=(c%3)?W2SX(MOWER_WORLD_X):LAWN_RIGHT_S+19;
        }
        for(int i=0;i<ZOMBIE_COUNT;i++) {
            Zombie *z=&g.zombies[i];z->used=i%3;z->air=i%2;z->row=i%ROWS;
            z->x=g.mower_x[z->row]+(float)(i%50);z->hp=100;
        }
        production=g;
        float dt=(c%4==0)?0.0f:(c%4==1?0.25f:(c%4==2?0.5f:20.0f));
        float timer=(c%3)?5.0f:4.9f, expected_timer=timer;
        rng=(unsigned int)c+1;calls=0;legacy_sky(dt,&expected_timer);
        unsigned int expected_rng=rng;int expected_calls=calls;
        rng=(unsigned int)c+1;calls=0;
        battle_world_update_sky(&production,&level,dt,&timer,rndf);
        same();assert(timer==expected_timer);assert(rng==expected_rng && calls==expected_calls);
        legacy_cooldowns(dt);battle_world_update_cooldowns(&production,dt);same();
        legacy_mowers(dt);battle_world_update_mowers(&production,dt);same();
        legacy_pickups(dt);battle_world_update_pickups(&production,dt);same();
        legacy_result();battle_world_update_result(&production,&level);same();
        legacy_spawn_sun(35,45,50);battle_world_spawn_sun(&production,35,45,50);same();
    }
    puts("PASS 9600 world phase comparisons; sky timer/RNG, full sun pool, cooldown, mower, expiry, existing result count");
    return 0;
}
