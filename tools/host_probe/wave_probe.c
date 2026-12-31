#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle_wave.h"
Game g;
const TowerDefenseLevelConfig *g_level;
void legacy_wave_update(float dt);
static Game production;
static Game *active;
static unsigned int rng;
typedef struct { int kind, a, b; float x; } Event;
static Event events[8192], saved[8192];
static int count;
static void log_event(int kind,int a,int b,float x) {
    assert(count<8192); events[count++]=(Event){kind,a,b,x};
}
unsigned int rnd(void) {
    rng=rng*1103515245u+12345u;
    unsigned int value=(rng>>16)&0x7fff;
    log_event(0,(int)value,0,0); return value;
}
int ztype_from_name(const char *name) {
    int type=(int)strlen(name); log_event(1,type,0,0); return type;
}
int spawn_zombie(int type,int row,float x) {
    log_event(2,type,row,x);
    for(int i=0;i<ZOMBIE_COUNT;i++) if(!active->zombies[i].used) {
        active->zombies[i].used=1; active->zombies[i].type=type;
        active->zombies[i].row=row; active->zombies[i].x=x;
        active->zombies[i].hp=active->zombies[i].max_hp=100;
        return i;
    }
    return -1;
}
int main(void) {
    TowerDefenseLevelSpawnConfig spawn[]={{"Normal",-1,12},{"Cone",3,3},{"Imp",8,2}};
    TowerDefenseLevelWaveConfig waves[]={{spawn,3,0},{spawn,1,0}};
    TowerDefenseLevelConfig level={0}; level.waveManager.wave=waves;
    level.waveManager.waveCount=2; level.waveManager.flagWaveInterval=5;
    level.waveManager.minNextWaveHealthPercentage=.1f; level.waveManager.spawnColStart=10;
    g_level=&level;
    static const BattleWaveEffects effects={rnd,ztype_from_name,spawn_zombie};
    for(int c=0;c<1800;c++) {
        memset(&g,0,sizeof g); level.lineMask=c%32;
        g.t=(c%4==0)?10.0f:(c%4==1?9.99f:35.0f);
        g.wave_idx=c%3; g.wave_timer=(c%5==0)?5.0f:4.75f;
        int used=(c%7==0)?ZOMBIE_COUNT:(c%7==1?ZOMBIE_COUNT-1:c%11);
        for(int i=0;i<used;i++) {
            g.zombies[i].used=1; g.zombies[i].max_hp=100;
            g.zombies[i].hp=(c%3==0)?-2:(c%3==1?10:11);
        }
        production=g; unsigned int seed=(unsigned int)c+1;
        rng=seed; count=0; active=&g;
        float dt=(c%2)?0.25f:0.0f;
        legacy_wave_update(dt); int expected_count=count;
        memcpy(saved,events,(size_t)count*sizeof(Event)); unsigned int expected_rng=rng;
        rng=seed; count=0; active=&production;
        battle_wave_update(&production,&level,dt,&effects);
        assert(!memcmp(&g,&production,sizeof g)); assert(rng==expected_rng);
        assert(count==expected_count);
        for(int i=0;i<count;i++) {
            assert(events[i].kind==saved[i].kind && events[i].a==saved[i].a);
            assert(events[i].b==saved[i].b && events[i].x==saved[i].x);
        }
    }
    puts("PASS 1800 wave state/RNG/effect-order cases; first-wave threshold, health gate, row retries, full pool");
    return 0;
}
