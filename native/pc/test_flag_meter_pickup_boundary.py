"""Compile production flag classification, shipped 1-5 table and settlement sweep."""
from pathlib import Path
import subprocess, tempfile

src = Path(__file__).resolve().parents[1] / "src"
battle = src / "battle"
wave = (battle / "battle_wave.c").read_text()
table = wave[wave.index("static const TowerDefenseLevelSpawnConfig g_l15_w1[]"):wave.index("/* ==================== v227")]
world = (battle / "battle_world.c").read_text()
sweep = world[world.index("void battle_world_collect_end_pickups"):world.index("void battle_world_update_result")]
hud = (battle / "battle_render.c").read_text()
assert "battle_wave_is_huge(wm,i)" in hud and "battle_wave_is_huge(wm, world->wave_idx)" in wave
assert "world->state == ST_PLAY && pickup_magnets_tick" in world
assert "if(world->state == ST_PLAY &&" in world and "c->auto_collect_timer>=0.0f" in world
program = '''
#include <assert.h>
#include "battle_level_override.h"
''' + table + '''
#define SUN_POOL_MAX 1
#define COIN_POOL_MAX 5
typedef struct {int used,flying,insp,kind;float x,y,fly_x0,fly_y0,fly_t;} Coin;
typedef Coin Sun;
typedef struct {Sun suns[1]; Coin coins[5];} Game;
enum { COIN_KIND_DIAMOND=1 };
static void audio_sfx_play_pick(const char *s,int n){(void)s;(void)n;}
''' + sweep + '''
int main(void) {
 for(int i=0;i<13;i++) assert(battle_wave_is_huge(&g_l15_wm,i)==(i==12));
 TowerDefenseLevelSpawnConfig flag={.zombie="ZombieFlagCone",.num=1};
 TowerDefenseLevelWaveConfig waves[14]={0};
 waves[2].spawn=&flag; waves[2].spawnCount=1; waves[13]=waves[2];
 TowerDefenseLevelWaveManagerConfig wm={.wave=waves,.waveCount=14,.flagWaveInterval=7};
 for(int i=-1;i<=14;i++) assert(battle_wave_is_huge(&wm,i)==(i==2 || i==6 || i==13));
 wm.flagWaveInterval=0;assert(battle_wave_is_huge(&wm,2) && !battle_wave_is_huge(&wm,6));
 Game g={0};g.suns[0].used=1;
 for(int i=0;i<5;i++)g.coins[i]=(Coin){.used=1,.kind=i};
 battle_world_collect_end_pickups(&g);assert(g.suns[0].flying);
 for(int i=0;i<5;i++)assert(!g.coins[i].flying);
}
'''
with tempfile.TemporaryDirectory() as td:
    exe = Path(td) / "check"
    subprocess.run(["cc","-std=c11","-Wall","-Werror","-I"+str(src),"-I"+str(battle),
                    "-x","c","-","-o",str(exe)],input=program,text=True,check=True)
    subprocess.run([exe],check=True)
print("PASS: 1-5 one flag, interval + authored flags, overlap counted once, settlement loose currency remains")
