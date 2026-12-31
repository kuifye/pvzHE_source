#!/usr/bin/env python3
"""T24 module ownership and source-order smoke checks (not a Vita build)."""
from pathlib import Path
import subprocess
import tempfile
r=Path(__file__).resolve().parents[2]
read=lambda p:(r/p).read_text(encoding="utf-8")
z=read("native/src/battle/battle_zombies.c")
v=read("native/src/battle/battle_zombie_vehicle.c")
h=read("native/src/battle/battle_zombie_vehicle.h")
cm=read("native/CMakeLists.txt")
assert "src/battle/battle_zombie_vehicle.c" in cm
assert "battle_zombie_vehicle_crush(&v, z, target);" in z
assert "battle_zombie_vehicle_ice(&v, z, spd, dt);" in z
assert "static int zombie_lays_ice(" not in z
assert "void battle_zombie_body_cols(" not in z
assert "battle_zombie_body_cols(" in v
assert "battle_zombie_in_grid_window(" in v
assert "void battle_zombie_vehicle_crush(" in v
assert "int battle_zombie_vehicle_ice(" in v
assert "ctx->plant_immune(sp)" in v
assert "plant_bite_immune(" not in v
assert "battle_squash_capture(ctx->world, sp, &snap);" in v
assert "plant_destroy(ctx->world, sp, PLANT_DIE_CRUSH" in v
assert "battle_squash_submit(ctx->world, ptype, z->row, &snap);" in v
assert "ctx->effects->start_death(z);" in v
assert "if (creates && !z->hypno" in v
assert "if (!z->hypno && z->ice_front < (float)INFINITY" in v
assert "BattleZombieVehicleContext" in h
assert z.index("zombie_update_crush(ctx, z, &target)") < z.index("zombie_update_ice(ctx, z, &state->speed, dt)")
print("T24 vehicle ice/crush source contracts: PASS")

# Run the production ice update with only the world and sprite I/O replaced.
ice = v[v.index("static int zombie_lays_ice("):v.index("/* ---- v279")]
fixture = r"""
#include <assert.h>
#include <math.h>
#include <string.h>
#define S(x) (x)
#define W2SX(x) (x)
#define WORLD_SCALE 1.0f
#define CAM_X 0.0f
#define ICE_TRAIL_SPEED_MULT 2.0f
typedef struct {const char *name;} Def;
typedef struct {
    Def def;
    int type, row, hypno, fire_ammo, ice_state, dying;
    float x, hp, ice_front;
} Zombie;
typedef struct {float front; int laid;} Game;
typedef struct {void (*start_death)(Zombie *);} Effects;
typedef struct {Game *world; const Effects *effects;} BattleZombieVehicleContext;
static const Def *zdef(Zombie *z) {return &z->def;}
static int battle_world_ice_row(Game *g,int row) {(void)row; return isfinite(g->front);}
static float battle_world_ice_front(Game *g,int row) {(void)row; return g->front;}
static void battle_world_ice_extend(Game *g,int row,float x) {(void)row; (void)x; ++g->laid;}
static float zombie_sprite_world_h(int type) {(void)type; return 0;}
static int zombie_sprite_body_box(int t,float h,float *w,float *dx)
{(void)t; (void)h; (void)w; (void)dx; return 0;}
static void die(Zombie *z) {z->dying=1;}
"""
cases = r"""
int main(void) {
    Game game={ .front=400 };
    const Effects effects={die};
    BattleZombieVehicleContext ctx={&game,&effects};
    Zombie z={.def={"ZombieBobsledTeam"}, .x=402, .hp=200};
    float speed=13;
    assert(!battle_zombie_vehicle_ice(&ctx,&z,&speed,.01f));
    assert(speed==26 && z.ice_front==400);
    game.front=320; z.x=401;
    assert(battle_zombie_vehicle_ice(&ctx,&z,&speed,.01f) && z.dying);
    z=(Zombie){.def={"ZombieBobsledTeam"}, .x=400, .hp=200, .hypno=1};
    speed=13;
    assert(!battle_zombie_vehicle_ice(&ctx,&z,&speed,.01f) && speed==26);
    assert(game.laid==0);
    game.front=INFINITY;
    assert(battle_zombie_vehicle_ice(&ctx,&z,&speed,.01f) && z.dying);
    z=(Zombie){.def={"ZombieYetiBobsledTeam"}, .x=405, .hp=200};
    game.front=400; speed=17;
    assert(!battle_zombie_vehicle_ice(&ctx,&z,&speed,.01f) && speed==34);
    z.x=401; speed=17;
    assert(!battle_zombie_vehicle_ice(&ctx,&z,&speed,.01f) && speed==17);
    game.front=200; z.x=400; speed=17;
    assert(!battle_zombie_vehicle_ice(&ctx,&z,&speed,.01f) && speed==17);
}
"""
with tempfile.TemporaryDirectory() as directory:
    src = Path(directory) / "ice.c"
    exe = Path(directory) / "ice"
    src.write_text(fixture + ice + cases, encoding="utf-8")
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", str(src), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print("Vehicle ice: captured edge, charm, ice loss and one-shot boost PASS")
