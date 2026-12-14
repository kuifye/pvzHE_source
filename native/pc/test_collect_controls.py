"""Run extracted production collection/card-cycle/IME branches with small data stubs.

Does not emulate the Vita sensors or claim full battle/PSV validation.
"""
from pathlib import Path
import os
import subprocess
import tempfile

NATIVE = Path(__file__).resolve().parents[1]
BATTLE = (NATIVE / 'src/battle/battle.c').read_text()
BATTLE = BATTLE[BATTLE.index('int battle_update(float dt)'):]
UPDATE = (NATIVE / 'src/battle/battle_input.c').read_text()
PLATFORM = (NATIVE / 'src/platform/input.c').read_text()
INPUT_H = (NATIVE / 'src/platform/input.h').read_text()
FRAME_H = (NATIVE / 'src/battle/battle_input.h').read_text()


def block(source, marker):
    start = source.index(marker)
    brace = source.index('{', start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]


def typedef(source, name):
    end = source.index('} ' + name + ';') + len('} ' + name + ';')
    start = source.rfind('typedef struct {', 0, end)
    return source[start:end]


frame_init = block(BATTLE, 'BattleInputFrame frame=') + ';'
collect = block(UPDATE, 'if (frame->collect_sun)')
actions_src = (NATIVE / 'src/battle/battle_actions.c').read_text()
bulk = block(actions_src, 'void battle_actions_collect_suns(')
assert 'battle_actions_pick_for_cell(' not in UPDATE
cursor = block(actions_src, 'int battle_actions_cursor(')
assert 'collect_coin_at(' not in cursor and 'collect_packet_at(' not in cursor
plant_commit = block(actions_src,'static void plant_consume_card(')
clear = block(actions_src,'void battle_actions_clear_focus(')
win = UPDATE[UPDATE.index('            int accept='):UPDATE.index('            if(accept)')]
cycle_at = UPDATE.index('        int dir =')
cycle = UPDATE[cycle_at:UPDATE.index('        if ((frame->pressed & services->buttons->square)', cycle_at)]
ime = block(PLATFORM, 'if (s_ime_active || s_ime_ready)')
rear_at = PLATFORM.index('    inp.rear_tap =')
rear = PLATFORM[rear_at:PLATFORM.index('    inp.pointer_x', rear_at)]

# Static placement guards: extracted branches do not model the entire game loop.
pause = block(BATTLE, 'if(s_pause_open)')
assert 'return BATTLE_RUNNING;' in pause
assert BATTLE.index('if(s_pause_open)') < BATTLE.index('BattleInputFrame frame=')
assert UPDATE.index('if (world->state == ST_PLAY) {') < UPDATE.index('if (frame->collect_sun)')
assert UPDATE.index('battle_tutorial_dialog_active()') < UPDATE.index('if (frame->collect_sun)')
assert 'rear_was_down = 0;' in block(PLATFORM, 'void input_init(void)')

pre = r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
enum { ST_PLAY=3, SCE_CTRL_TRIANGLE=1u<<12, L=1u<<8, R=1u<<9, L2=1u<<0, R2=1u<<1 };
#define SUN_POOL_MAX 4
#define PACKET_POOL_MAX 2
typedef struct { int used,flying,insp; float fly_t,fly_x0,fly_y0,x,y; } Sun;
typedef struct {int used;} Packet;
enum { COIN_KIND_GOLD, COIN_KIND_DIAMOND, COIN_KIND_SILVER, COIN_KIND_CHOCOLATE, COIN_KIND_ZEN_PLANT };
#define COIN_POOL_MAX 6
typedef struct { int kind,used,flying; float fly_t,fly_x0,fly_y0,x,y; } Coin;
typedef struct {int once;} Seed;
typedef struct {int (*cheat_sun_free)(void);} Rules;
typedef struct { int state,seed_count,selected_packet,card_focus,selected,coin_pick_events,drag_mode; Sun suns[SUN_POOL_MAX]; Packet packets[PACKET_POOL_MAX]; Coin coins[COIN_POOL_MAX]; Seed seeds[5]; } Game;
typedef struct { Game *world; Rules *rules; } BattleActions;
static void battle_tech_discount_spend(Seed*s){(void)s;}
static int gift;
static Game g;
static int sounds, effects;
static void battle_guide_planted(Game*w){(void)w;}
static void battle_guide_picked_sun(void){}
static void audio_sfx_play_pick(const char *s,int n){assert(!strcmp(s,"Sun")&&n==4);sounds++;}
static void shovel_drop(Game*w,int n){(void)w;(void)n;effects++;}
static void battle_actions_cancel_cannon(void*a){(void)a;}
'''
decls = '\n'.join(typedef(s, n) for s, n in [
    (INPUT_H, 'InputState'), (FRAME_H, 'BattleInputFrame'), (FRAME_H, 'BattleInputButtons')])
body = clear + '\n' + plant_commit + '\n' + bulk + r'''
static InputState inp;
static int s_ime_active,s_ime_ready,s_repeat_btn,rear_was_down;
static float s_repeat_t;
static struct { int lx,ly; } s_pad;
static const BattleInputButtons buttons={.ltrigger=L,.rtrigger=R};
static struct {const BattleInputButtons*buttons;} svc={&buttons};
enum {VICTORY_BAG=2, VICTORY_REWARD_W=80, VICTORY_REWARD_H=80};
static int reward_accept(const BattleInputFrame*frame, int kind){
 struct {int kind,spawn_x,spawn_y;} reward={kind,600,280},*v=&reward;
''' + win + r'''
 return accept;
}
static BattleInputFrame sample(void) {
''' + frame_init + r'''
 return frame;
}
static void consume(const BattleInputFrame*frame) {
 Game *world=&g;typeof(svc)*services=&svc;BattleActions actions={world};
''' + cycle + collect + r'''
}
static void keyboard(void) {
''' + ime + r'''
}
static void back(int rear_down) {
''' + rear + r'''
}
static void reset(void){memset(&inp,0,sizeof(inp));memset(&g,0,sizeof(g));g.state=ST_PLAY;
 g.seed_count=3;g.card_focus=1;g.selected=1;sounds=effects=gift=0;
 for(int i=0;i<5;i++)g.coins[i]=(Coin){.used=1,.kind=i,.x=17,.y=23};
 g.coins[5]=(Coin){.used=1,.flying=1,.fly_t=0.5f};
 g.suns[0]=(Sun){.used=1,.x=10,.y=20,.fly_t=9};
 g.suns[1]=(Sun){.used=1,.flying=1,.fly_t=7};
 g.suns[2]=(Sun){.used=0,.fly_t=8};
}
int main(void){
 reset();g.drag_mode=3;BattleActions actions={.world=&g};plant_consume_card(&actions,&g.seeds[2],NULL);
 assert(!g.card_focus && !g.selected_packet && !g.drag_mode && g.selected==1 && g.seed_count==3);
 g.card_focus=1;g.seeds[2].once=1;plant_consume_card(&actions,&g.seeds[2],NULL);
 assert(!g.card_focus && !g.selected && g.seed_count==2);
 reset();g.selected_packet=1;g.packets[0].used=1;
 plant_consume_card(&actions,&g.seeds[2],&g.packets[0]);assert(!g.selected_packet && !g.packets[0].used && !g.card_focus);
 BattleInputFrame award={.pressed=1};
 assert(!reward_accept(&award,VICTORY_BAG) && !reward_accept(&award,1));
 award=(BattleInputFrame){.collect_sun=1,.tap=1,.tap_x=10,.tap_y=10};assert(!reward_accept(&award,VICTORY_BAG));
 award.tap_x=600;award.tap_y=280;assert(reward_accept(&award,VICTORY_BAG));
 for(int source=0;source<3;source++){
  reset();if(source==0)inp.shake=1;else if(source==1)inp.rear_tap=1;else inp.pressed=SCE_CTRL_TRIANGLE;
  BattleInputFrame f=sample();assert(f.pressed==inp.pressed&&f.collect_sun);
  consume(&f);assert(g.selected==1&&g.card_focus&&effects==0);
  assert(g.suns[0].flying&&g.suns[0].fly_t==0&&g.suns[0].fly_x0==10&&g.suns[0].fly_y0==20);
  assert(g.suns[1].fly_t==7&&g.suns[2].fly_t==8&&sounds==1);
  g.suns[0].fly_t=0.2f;consume(&f);assert(sounds==1&&g.suns[0].fly_t==0.2f);
  for(int i=0;i<5;i++)assert(!g.coins[i].flying);assert(!gift && !g.coin_pick_events);
  assert(g.coins[5].fly_t==0.5f);
  g.state=0;assert(!sample().collect_sun);
 }
 for(int dir=-1;dir<=1;dir+=2){reset();inp.pressed=dir<0?L:R;BattleInputFrame f=sample();
  assert(!f.collect_sun);consume(&f);assert(g.selected==1+dir&&effects==1&&sounds==0&&!g.suns[0].flying);}
 for(int dir=-1;dir<=1;dir+=2)for(int last=-1;last<3;last++){
  reset();g.card_focus=0;g.selected=last;inp.pressed=dir<0?L:R;BattleInputFrame f=sample();
  int first=last<0?0:last;consume(&f);assert(g.card_focus && g.selected==first);
  consume(&f);assert(g.selected==(first+dir+3)%3);
 }
 for(unsigned int trigger=L2;trigger<=R2;trigger*=2){reset();inp.pressed=trigger;BattleInputFrame f=sample();
  assert(!f.collect_sun);consume(&f);assert(g.selected==1&&effects==0&&sounds==0&&!g.suns[0].flying);}
 reset();inp.pressed=L|R;BattleInputFrame f=sample();consume(&f);assert(g.selected==1&&effects==0);
 reset();inp.pressed=R|SCE_CTRL_TRIANGLE;f=sample();consume(&f);assert(g.selected==2&&sounds==1);
 for(int active=0;active<2;active++){reset();inp.shake=inp.rear_tap=1;inp.pressed=SCE_CTRL_TRIANGLE|L;
  s_ime_active=active;s_ime_ready=!active;keyboard();f=sample();assert(!f.collect_sun&&!f.pressed);}
 rear_was_down=0;back(1);assert(inp.rear_tap);back(1);assert(!inp.rear_tap);back(0);assert(!inp.rear_tap);back(1);assert(inp.rear_tap);
 reset();inp.held=SCE_CTRL_TRIANGLE;assert(!sample().collect_sun);
 puts("PASS: seed/once/packet commit clears hand, L/R recalls then cycles, no non-sun button pickups, reward touch hit vs miss, pause and IME guards");
}
'''
with tempfile.TemporaryDirectory() as directory:
    exe = Path(directory) / 'collect-controls'
    subprocess.run([os.getenv('CC', 'cc'), '-std=gnu11', '-O2', '-Wall', '-Werror',
                    '-x', 'c', '-', '-o', str(exe)], input=pre + decls + body, text=True, check=True)
    subprocess.run([str(exe)], check=True)
