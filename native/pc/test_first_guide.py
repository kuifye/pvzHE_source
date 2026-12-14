"""Host test: real profile persistence, modal input and the first-plant guide branches."""
import ctypes as C
from pathlib import Path
import subprocess, tempfile

src=Path(__file__).resolve().parents[1]/'src'
world=(src/'battle/battle_world.c').read_text()
tut=(src/'battle/battle_tutorial.c').read_text()
ui=(src/'scenes/scene_settings.c').read_text()
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp)
    lib=root/'profile.so'
    subprocess.run(['cc','-shared','-fPIC','-std=c11','-Wall','-Werror',
                    f'-DPROFILE_ROOT="{root}"',str(src/'profile.c'),'-o',str(lib)],check=True)
    p=C.CDLL(str(lib)); assert p.profile_init() and p.profile_setup_pending()
    assert p.profile_init() and p.profile_setup_pending()  # interrupted setup
    assert p.profile_save_setup(3,1) and not p.profile_setup_pending()
    assert p.profile_init() and p.profile_guide_enabled() and p.profile_setup_tier()==3
    assert p.profile_create(b"B") and p.profile_setup_pending()
    assert p.profile_save_setup(0,0) and not p.profile_guide_enabled()
    assert p.profile_select(0) and p.profile_setup_tier()==3 and p.profile_guide_enabled()
    assert p.profile_delete(1) and p.profile_create(b"C") and p.profile_setup_pending()
    # Simulate a player from the previous binary that only has a recovery save.
    for item in root.glob("player02_setup_v1.dat*"): item.unlink()
    recovery=root/'player02_progress_v1.dat.bak'; recovery.write_bytes(b"old")
    assert p.profile_init() and not p.profile_setup_pending() and p.profile_setup_tier()==-1
    assert recovery.read_bytes()==b"old"

    setup=ui[ui.index('static int setup_page'):ui.index('void player_setup_draw')]
    guide=tut[tut.index('enum { GUIDE_OFF'):tut.index('static int s_line;')]
    init=tut[tut.index('s_guide=level_name'):tut.index('s_state = BTUT_OFF;',tut.index('s_guide=level_name'))]
    drop=world[world.index('static Sun *spawn_sun_kind'):world.index('void battle_world_spawn_sun(')]
    code=r'''
#include <assert.h>
#include <string.h>
enum {ST_PLAY=1,SUN_POOL_MAX=2,SHOP_SUN_COLLECT=1,SUN_LIFETIME_SEC=12,
 SCE_CTRL_CROSS=1,SCE_CTRL_RIGHT=2,SCE_CTRL_LEFT=4,SCENE_PROFILES=1,SCENE_MENU=2};
enum SunSpecialKind { SUN_SPECIAL_NONE };
typedef struct {int used,value,brain,from_sky,special_kind,insp,flying,sucked;
 float x,y,vy,life,auto_collect_timer,fly_x0,fly_y0,fly_t;} Sun;
typedef struct {int state,shop_features;Sun suns[SUN_POOL_MAX];} Game;
static int battle_world_drops_enabled(Game*w){return w && w->state==ST_PLAY;}
static struct {int tap,tap_x,tap_y,pressed;} inp;
static struct {int scene;} app;
static int tier,enabled,writes;
static int profile_guide_enabled(void){return enabled;}
static int profile_save_setup(int t,int e){tier=t;enabled=e;writes++;return 1;}
static void app_goto(int s){app.scene=s;}
static void audio_sfx_play(const char*s){(void)s;}
static int input_repeat(int b){return !!(inp.pressed&b);}
static int ui_hit_rect(int x,int y,int a,int b,int w,int h){return x>=a&&x<a+w&&y>=b&&y<b+h;}
''' + setup+drop+guide+'static void begin(const char *level_name,int level_completed){'+init+'}\n'+r'''
int main(void){
 for(int t=0;t<4;t++)for(int yes=0;yes<=1;yes++){
  app.scene=SCENE_PROFILES;writes=0;player_setup_reset();
  inp.tap=1;inp.tap_x=setup_x(4,t)+10;inp.tap_y=280;player_setup_update();
  assert(setup_page==1&&!writes);
  inp.tap_x=setup_x(2,!yes)+10;player_setup_update();assert(writes==1&&tier==t&&enabled==yes&&app.scene==SCENE_MENU);
 }
 player_setup_reset();inp.tap=0;inp.pressed=SCE_CTRL_RIGHT;player_setup_update();
 inp.pressed=SCE_CTRL_CROSS;player_setup_update();assert(setup_page&&setup_tier==2);
 Game g={.state=ST_PLAY,.shop_features=SHOP_SUN_COLLECT};
 enabled=0;begin("Level1_1",0);battle_guide_planted(&g);assert(!g.suns[0].used);
 enabled=1;begin("Level1_2",0);assert(!s_guide);begin("Level1_1",1);assert(!s_guide);
 begin("Level1_1",0);assert(battle_guide_waiting_first_plant()&&!g.suns[0].used);
 battle_guide_picked_sun();assert(s_guide==GUIDE_PLANT);
 battle_guide_planted(&g);assert(s_guide==GUIDE_SUN && g.suns[0].used && g.suns[0].vy>0);
 assert(g.suns[0].from_sky && g.suns[0].value==25 && g.suns[0].auto_collect_timer<0);
 battle_guide_planted(&g);assert(!g.suns[1].used);
 battle_guide_picked_sun();assert(!s_guide);battle_guide_planted(&g);assert(!g.suns[1].used);
 begin("Level1_1",0);g.suns[1].used=1;battle_guide_planted(&g);assert(s_guide==GUIDE_DROP_PENDING);
 g.suns[1].used=0;guide_drop(&g);assert(s_guide==GUIDE_SUN&&g.suns[1].used);
}
'''
    exe=root/'guide'
    subprocess.run(['cc','-std=c11','-Wall','-Werror','-x','c','-','-o',str(exe)],input=code,text=True,check=True)
    subprocess.run([str(exe)],check=True)
print('PASS: fresh/legacy profiles, restart, slot reuse, four difficulties × tutorial yes/no, one falling sun, full pool retry')
