"""Compare the game's ray test with full-pool acquisition, including same-step changes."""
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / "native/src"
BATTLE = SRC / "battle"
plants = (BATTLE / "battle_plants.c").read_text(encoding="utf-8")
helpers = plants[plants.index("static int clip_axis("):plants.index("static int check_ray_hit(")]
ray = plants[plants.index("static int check_ray_hit("):]
ray = ray[:ray.index("\n}") + 2]
# Keep the original exhaustive candidate loop, sharing only the geometry,
# live eligibility and nearest-hit tie break. No Git history needed.
full_scan = (ray[:ray.index("    const int single_row =")]
             + """    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &ctx->world->zombies[i];
"""
             + ray[ray.index("        if (!plant_target_eligible("):])
full_scan = full_scan.replace("check_ray_hit(", "reference_hit(", 1)
probe = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "battle_catapult_rows.h"
#include "battle_common.h"
#include "portal_route.h"
#include "boss_classic.h"

Game g;
float CAM_X, CAM_Y, GRID_X = 248, GRID_Y = 75, CELL_W = 80, CELL_H = 98;
const TowerDefenseLevelConfig *g_level;
int battle_grid_cols(void) { return 9; }
typedef struct { Game *world; CatapultRows *lob_rows; } BattlePlantsContext;
static unsigned boxes, checks;
float zombie_sprite_world_h(int type) { ++boxes; return type ? 0.0f : 160.0f; }
const TowerDefenseZombieDef *zdef(const Zombie *z) { return &TD_ZOMBIE_DEFS[z->type]; }
""" + helpers + full_scan + "\n" + ray + r"""
static int compare(BattlePlantsContext *ctx, int row, int col, int end,
                   int air, int wide, int only) {
    float x = cell_cx(col), y = cell_shot_y(row), tx = cell_cx(end);
    int ref = reference_hit(ctx, x, y, tx, y, air, wide, row, only);
    int now = check_ray_hit(ctx, x, y, tx, y, air, wide, row, only);
    ++checks;
    assert(now == ref);
    return now;
}

static Zombie *spawn(int slot, int row, int col) {
    Zombie *z = &g.zombies[slot];
    *z = (Zombie){.generation = ++g.zombie_sequence, .used = 1,
                  .row = row, .x = cell_cx(col)};
    return z;
}

int main(void) {
    g.rows = 5;
    CatapultRows rows = {0};
    BattlePlantsContext ctx = {&g, &rows};
    assert(compare(&ctx, 1, 0, 8, 0, 0, 0) == -1);
    assert(compare(&ctx, 1, 0, 8, 0, 0, 0) == -1);
    Zombie *a = spawn(8, 1, 5);
    Zombie *b = spawn(119, 1, 5);
    assert(compare(&ctx, 1, 0, 8, 0, 0, 0) == 8);
    a->hypno = 1;
    assert(compare(&ctx, 1, 0, 8, 0, 0, 0) == 119);
    b->air = 1;
    assert(compare(&ctx, 1, 0, 8, 0, 0, 0) == -1);
    assert(compare(&ctx, 1, 0, 8, 1, 0, 1) == 119);
    b->air = 0;
    battle_zombie_row_index_moved(b->row, 3);
    b->row = 3;
    assert(compare(&ctx, 1, 0, 8, 0, 0, 0) == -1);
    assert(compare(&ctx, 3, 0, 8, 0, 0, 0) == 119);
    g.portal_count = 1;
    g.portals[0] = (PortalPair){.active=1,.hittable=1,.row1=2,.col1=3,.row2=4,.col2=2};
    assert(compare(&ctx, 1, 0, 8, 0, 0, 0) == 119);
    g.portal_count = 0;
    Zombie *boss = spawn(2, -1, 5);
    boss->boss_classic = 1;
    boss->boss_action = BOSS_CLASSIC_HEAD_IDLE;
    assert(compare(&ctx, 3, 0, 8, 0, 0, 0) == 2);
    boss->boss_action = BOSS_CLASSIC_HEAD_EXIT;
    boss->boss_t = BOSS_HEAD_EXIT_EXPOSED_SEC;
    assert(compare(&ctx, 3, 0, 8, 0, 0, 0) == 119);
    boss->used = 0;
    b->used = 0;
    assert(compare(&ctx, 3, 0, 8, 0, 0, 0) == -1);
    spawn(2, 3, 4);
    assert(compare(&ctx, 3, 0, 8, 0, 0, 0) == 2);
    ctx.lob_rows = NULL;
    assert(compare(&ctx, 3, 8, 0, 0, 0, 0) == 2);
    ctx.lob_rows = &rows;
    for (int count = 1; count <= GRID_MAX_ROWS; ++count) {
        g.rows = count;
        for (int i = 0; i < ZOMBIE_COUNT; ++i) {
            Zombie *z = spawn(i, i % count, (i * 7) % 9);
            z->type = i % 2; z->used = i % 3 != 0; z->air = i % 4 == 0;
            z->hypno = i % 7 == 0; z->dying = i % 11 == 0; z->dig = i % 13 == 0;
            z->blowing = i % 17 == 0; z->airdrop = i % 19 == 0;
            if (i % 23 == 0) { z->zbh = TD_ZBF_POLE; z->pole_state = 2; }
        }
        for (int row = 0; row < count; ++row)
            for (int col = 0; col < 9; ++col)
                for (int wide = 0; wide <= 1; ++wide)
                    for (int air = 0; air < 3; ++air) {
                        compare(&ctx, row, col, 8, air > 0, wide, air == 2);
                        compare(&ctx, row, col, 0, air > 0, wide, air == 2);
                    }
    }
    g.rows = 5;
    memset(g.zombies, 0, sizeof(g.zombies));
    for (int i = 0; i < 40; ++i) spawn(7*i, i % 5, 3+i%6);
    rows.state = 0;
    unsigned old = 0, now = 0;
    for (int i = 0; i < 20; ++i) {
        int row = i % 5;
        float x = cell_cx(i % 3), y = cell_shot_y(row), tx = cell_cx(8);
        boxes = 0;
        int ref = reference_hit(&ctx, x, y, tx, y, 0, 0, row, 0);
        old += boxes;
        boxes = 0;
        assert(check_ray_hit(&ctx, x, y, tx, y, 0, 0, row, 0) == ref);
        now += boxes;
    }
    assert(rows.state == 2 && old == 800 && now == 160);
    printf("PASS %u ray comparisons; 20 shooters / 40 enemies: %u -> %u bounding boxes\n",
           checks + 20, old, now);
    return 0;
}
"""

with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "ray_probe"
    includes = [ROOT / "native/pc/perf/platform/include", SRC]
    includes += [SRC / name for name in ("battle", "animation", "rendering", "gameplay",
                                         "scenes", "audio", "debug", "platform", "zen")]
    subprocess.run([os.getenv("CC", "cc"), "-std=gnu11", "-O2",
                    *["-I" + str(path) for path in includes], "-x", "c", "-",
                    str(BATTLE / "battle_zombie_row_index.c"), "-lm", "-o", str(exe)],
                   input=probe, text=True, check=True)
    subprocess.run([str(exe)], check=True)
