"""Host regression: first-wave content, RNG and flag warnings in production C."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
probe = r'''
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "battle_wave.h"
#include "battle_map.h"
#include "battle_geometry.h"
#include "battle_common.h"
#include "challenge_wave.h"
#include "wave_events.h"
#include "orig/td_minigame_levels.h"

Game g;
const TowerDefenseLevelConfig *g_level;
float GRID_X=248,GRID_Y=70,CELL_W=81.1f,CELL_H=99.45f,CAM_X=90.6f,CAM_Y=0;
int battle_grid_cols(void){return g.cols;}
int audio_settings_difficulty(void){return 1;}
int battle_perf_active(void){return 0;}
static unsigned draws, spawns, flags, warnings;
void audio_sfx_play(const char *s){
    if(!strcmp(s,"WaveHuge") || !strcmp(s,"WaveFinal")) ++warnings;
}
void audio_sfx_play_pick(const char *s,int n){(void)s;(void)n;}
static unsigned rnd(void){return ++draws*1103515245u+12345u;}
static int spawn(int type,int row,float x){
    (void)x;
    assert(row>=0 && row<g.rows && type>=0 && type<TD_ZOMBIE_DEF_COUNT);
    if(battle_wave_flag_name(TD_ZOMBIE_DEFS[type].name))++flags;
    ++spawns;
    return 0; /* simulate an immediately cleared target */
}
static int spawn_ex(int t,int r,float x,int h){(void)h;return spawn(t,r,x);}
static int airdrop(int t,int r,int c,int h){return spawn_ex(t,r,cell_cx(c),h);}
static const BattleWaveEffects fx={rnd,ztype_by_name,spawn,spawn_ex,spawn,airdrop};

static void start(const TowerDefenseLevelConfig *lv){
    memset(&g,0,sizeof(g));
    wave_events_reset();g_level=lv;
    g.rows=battle_map_row_count(lv);g.cols=battle_map_col_count(lv);
    g.state=ST_PLAY;draws=spawns=flags=warnings=0;
}
static void tick(float dt){
    g.t+=dt; battle_wave_update(&g,g_level,dt,&fx);
}
static void dynamic_opening(const char *name,int count){
    const TowerDefenseLevelConfig *lv=NULL;
    for(int i=0;i<MINIGAME_LEVEL_COUNT;++i)
        if(!strcmp(name,MINIGAME_LEVELS[i].name))lv=&MINIGAME_LEVELS[i];
    for(int i=0;i<CHALLENGE_LEVEL_COUNT;++i)
        if(!strcmp(name,CHALLENGE_LEVELS[i].name))lv=&CHALLENGE_LEVELS[i];
    assert(lv);
    start(lv);
    const TowerDefenseLevelWaveManagerConfig *wm=level_wave_manager(lv);
    assert(wm->waveCount>count && wm->wave[count].spawnCount>0);
    for(int i=0;i<count;++i){
        assert(!wm->wave[i].spawnCount);
        assert(challenge_wave_has_spawns(name,battle_wave_source_index(i)));
    }
    for(int i=0;i<90;++i)tick(.1f);
    assert(!g.wave_idx && !draws && !spawns);
    for(int wave=0;wave<count;++wave){
        unsigned before=spawns;
        for(int step=0;step<500 && g.wave_idx==wave;++step)tick(.1f);
        assert(g.wave_idx==wave+1 && spawns>before);
    }
}
static void prep_and_force(void){
    TowerDefenseLevelSpawnConfig normal={"ZombieNormal",1,1}, flag={"ZombieFlag",1,1};
    TowerDefenseLevelWaveConfig waves[4]={{0},{0},{&normal,1,0},{&normal,1,0}};
    TowerDefenseLevelConfig lv={.name="TestIntro",.map="Frontlawn",
        .waveManager={.wave=waves,.waveCount=4}};
    start(&lv);tick(.1f);
    assert(g.wave_idx==2 && !draws && !spawns);
    lv.waveManager.waveCount=2;start(&lv);tick(.1f);
    assert(!g.wave_idx && !draws && !spawns); /* entirely empty special map */
    waves[0].spawn=&flag;waves[0].spawnCount=1;
    start(&lv);g.wave_force=1;tick(.1f);
    assert(g.wave_idx==1 && spawns==1 && flags==1 && !g.wave_force);
    start(&lv);g.t=10.f;tick(.1f);
    assert(g.wave_spawn_hold>0 && !g.wave_idx && !draws && warnings==1);
    g.wave_force=1;tick(.1f);
    assert(g.wave_idx==1 && spawns==1 && flags==1 && !g.wave_force);
    assert(g.wave_spawn_hold==0 && warnings==1);
}
static void survival(int index,float dt){
    battle_survival_begin(&SURVIVAL_LEVELS[index]);
    const TowerDefenseLevelConfig *lv=battle_survival_level();
    const TowerDefenseLevelWaveManagerConfig *wm=level_wave_manager(lv);
    assert(wm->waveCount==20);
    for(int i=0;i<wm->waveCount;++i){
        if(!battle_wave_is_huge(wm,i) && i!=wm->waveCount-1)continue;
        start(lv);g.wave_idx=i;g.wave_clear_t=10.f;g.t=20.f;
        tick(dt);
        assert(g.wave_idx==i && !draws && !spawns && warnings==1);
        assert(g.wave_banner==(i+1==wm->waveCount?WAVE_BANNER_FINAL:WAVE_BANNER_HUGE));
        float lead=0;
        while(!spawns && lead<3.f){tick(dt);lead+=dt;}
        assert(lead>=1.6f-.0001f && lead<1.6f+dt+.0001f);
        assert(g.wave_idx==i+1 && flags==1 && warnings==1);
    }
    battle_survival_reset();
}
int main(void){
    prep_and_force();
    dynamic_opening("MiniGames_Level1_7",2);
    dynamic_opening("MiniGames_Level13_1",1);
    dynamic_opening("Challenge_Level10_3",4);
    dynamic_opening("Challenge_Level_Diamond7_5",3);
    dynamic_opening("Challenge_Level_Diamond8_2",3);
    dynamic_opening("Challenge_Level_Diamond8_3",3);
    for(int i=0;i<SURVIVAL_LEVEL_COUNT;++i){
        survival(i,1.f/60.f);survival(i,.1f);
    }
    puts("PASS 16 dynamic opening waves, preparation/RNG/forced waves, 60 survival boards at 60 and 10 Hz");
}
'''
includes = [native/"pc/perf/platform/include",src]
includes += [src/x for x in "battle animation rendering gameplay scenes audio debug platform zen".split()]
files = [src/"battle"/f"battle_{x}.c" for x in "wave world common map fog hammer zombie_row_index entities".split()]
files += [src/"gameplay"/(x+".c") for x in "wave_events challenge_wave conveyor_rules plant_behavior lookstar_rules plant_sources shop_rules rain_rules".split()]
flags = ["-std=gnu11", "-O1", "-ffunction-sections", "-fdata-sections", "-Wno-comment",
         "-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections"]
if os.environ.get("SANITIZE"):
    flags += ["-fsanitize=address,undefined","-fno-omit-frame-pointer"]
with tempfile.TemporaryDirectory() as t:
    exe = Path(t)/"waves"
    subprocess.run([os.getenv("CC","cc"),*flags,*["-I"+str(p) for p in includes],
                    "-x","c","-",*files,"-lm","-o",exe],input=probe,text=True,check=True)
    subprocess.run([exe],cwd=t,check=True)
