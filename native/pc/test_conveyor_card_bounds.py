"""Run production belt geometry and recovery movement for supported capacities."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
header = (root / "src/battle/battle_render.h").read_text()
world = (root / "src/battle/battle_world.c").read_text()
render = (root / "src/battle/battle_render.c").read_text()
rules = (root / "src/gameplay/conveyor_rules.c").read_text()
geometry = header[header.index("#define CARD_X0"):header.index("/* ---- v115 掉在草坪")]
cards = header[header.index("static inline float battle_card_width"):
               header.index("/* Draws the current scene")]
motion = world[world.index("    for(int i=1;i<=world->seed_count;++i) {", world.index("void battle_world_update_conveyor")):
               world.index("    int counts[CONVEYOR_MAX_POOL]", world.index("void battle_world_update_conveyor"))]
assert "seed->belt_x=conveyor_belt_spawn_x();" in world
assert "cfg->max_count>10" in rules
assert "CONVEYOR_BELT_REVEAL_X, 544.0f" in render
assert "float x=battle_card_x(world,i), y=battle_card_y(world,i);" in render
prefix = r"""
#include <assert.h>
#define S(v) ((v)*0.6f)
typedef struct {float belt_x;} Seed;
typedef struct {int conveyor_active,seed_count;Seed seeds[11];} Game;
"""
driver = r"""
static void move(Game *world,int belt_max,float dt) {
""" + motion + r"""
}
int main(void) {
    assert(conveyor_belt_spawn_x()==825.0f);
    assert(conveyor_belt_spawn_x()+CARD_CONVEYOR_W<=CONVEYOR_BELT_REVEAL_X);
    assert(CONVEYOR_BELT_REVEAL_X<=CONVEYOR_BELT_DRAW_X+CONVEYOR_BELT_DRAW_W);
    for(int n=1;n<=10;n++){
        assert(conveyor_belt_step(n)==CARD_CONVEYOR_W+CONVEYOR_BELT_GAP);
        Game g={0};g.conveyor_active=1;g.seed_count=n;
        for(int i=1;i<=n;i++) {
            float target=conveyor_belt_target(i,n);
            assert(target>=CONVEYOR_BELT_LEFT);
            assert(target<=conveyor_belt_spawn_x());
            if(i>1)assert(target>=conveyor_belt_target(i-1,n)+CARD_CONVEYOR_W);
            g.seeds[i].belt_x=conveyor_belt_spawn_x();
            assert(battle_card_hit(&g,i,g.seeds[i].belt_x+22,CONVEYOR_BELT_Y+31));
            assert(!battle_card_hit(&g,i,CONVEYOR_BELT_REVEAL_X,CONVEYOR_BELT_Y+31));
        }
        /* Previously saved spawn x is recovered before first movement. */
        for(int i=1;i<=n;i++)g.seeds[i].belt_x=CONVEYOR_BELT_RIGHT;
        move(&g,n,0);
        for(int i=1;i<=n;i++)assert(g.seeds[i].belt_x==conveyor_belt_spawn_x());
        for(int f=0;f<1000;f++) {
            move(&g,n,0.016f);
            for(int i=1;i<=n;i++) {
                assert(g.seeds[i].belt_x>=conveyor_belt_target(i,n));
                assert(g.seeds[i].belt_x+CARD_CONVEYOR_W<=CONVEYOR_BELT_REVEAL_X);
            }
        }
        for(int i=1;i<=n;i++)assert(g.seeds[i].belt_x==conveyor_belt_target(i,n));
    }
    Game normal={0};normal.seed_count=8;
    assert(battle_card_x(&normal,1)==CARD_X0);
    assert(battle_card_width(&normal)==CARD_W);
    return 0;
}
"""
with tempfile.TemporaryDirectory() as temp:
    source = Path(temp) / "belt.c"
    source.write_text(prefix + geometry + cards + driver)
    binary = Path(temp) / "belt"
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS belt: full-card spawn, clip/hit coordinates, capacities 1..10, movement, old checkpoint bounds; normal cards unchanged")
