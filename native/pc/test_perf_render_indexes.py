"""Host A/B: current catalog lookups and current draw traversals vs the old linear rules."""
import os
from pathlib import Path
import subprocess
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
includes = [src, src / "animation", src / "battle", src / "rendering",
            src / "gameplay", native / "pc/perf/platform/include"]


def probe(code, *sources):
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "probe"
        subprocess.run([os.getenv("CC", "cc"), "-std=gnu11", "-O2",
                        *["-I" + str(d) for d in includes], "-x", "c", "-", *sources,
                        "-o", exe, "-lm"], input=code, text=True, check=True)
        subprocess.run([exe], check=True)


plant = (src / "animation/plant_sprite.c").read_text(encoding="utf-8")
catalog = plant[plant.index('#include "plant_world_size_catalog.h"'):
                plant.index("/* Source: PeaShooterSingle")]
probe(r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "plant_sprite.h"
#include "puff_cluster.h"
#include "orig/td_plant.h"
typedef struct { const char *name, *path; int frames; float fps; } PlantIdleProfile;
#include "plant_idle_catalog.h"
""" + catalog + r"""
static int checked;
static void compare(const char *name) {
    const PlantIdleProfile *old_idle = NULL;
    for (int i = 0; i < PLANT_IDLE_ROWS; ++i)
        if (!strcmp(name, PLANT_IDLE_PROFILES[i].name)) {
            old_idle = &PLANT_IDLE_PROFILES[i]; break;
        }
    assert(idle_profile_of(name) == old_idle);  /* Includes duplicate first-match. */
    const char *key = puff_cluster_is(name) || !strcmp(name, "PlantJalaPuffShroom")
                    ? "PlantPuffShroom" : name;
    PlantVisualSize expected;
    int found = 0;
    if (!strcmp(key, PLANT_WATER_POT_NAME)) {
        expected = (PlantVisualSize){PLANT_WATER_POT_H, PLANT_WATER_POT_H, 0, 0};
        found = 1;
    } else {
        for (int i = 0; i < PLANT_WORLD_SIZE_COUNT; ++i) {
            const PlantWorldSize *s = &PLANT_WORLD_SIZES[i];
            if (strcmp(s->name, key)) continue;
            expected = (PlantVisualSize){s->world_h, s->canvas_h, s->pad, s->dx};
            found = 1; break;
        }
    }
    const PlantVisualSize *actual = plant_visual_size(name);
    assert(!!actual == found);
    if (found) assert(!memcmp(&expected, actual, sizeof(expected)));
    ++checked;
}
int main(void) {
    assert(!plant_visual_size(NULL) && !idle_profile_of(NULL));
    char tmp[256];
    compare("");
    compare(PLANT_WATER_POT_NAME);
    compare(PUFF_CLUSTER_PLANT);
    compare("PlantJalaPuffShroom");
    for (int i = 0; i < PLANT_IDLE_ROWS; ++i) compare(PLANT_IDLE_PROFILES[i].name);
    for (int i = 0; i < PLANT_WORLD_SIZE_COUNT; ++i) compare(PLANT_WORLD_SIZES[i].name);
    for (int i = 0; i < TD_PLANT_COUNT; ++i) {
        /* Same caller address, changing contents, unknown names must not occupy slots. */
        snprintf(tmp, sizeof tmp, "%s", TD_PLANTS[i].saveName);
        compare(tmp);
        for (int n = 0; n < 4; ++n) {
            snprintf(tmp, sizeof tmp, "missing-%d-%d", i, n);
            compare(tmp);
        }
    }
    printf("PASS %d size/idle A/B lookups (aliases, duplicates, misses, reused buffers)\n", checked);
}
""")

render = (src / "battle/battle_render.c").read_text(encoding="utf-8")
rows = render[render.index("static int zombie_depth_row("):render.index("/* v159：两种火豌豆")]
assert render.count("build_zombie_draw_rows(world, &zombie_rows, &garlic_rows);") == 1
assert render.count("draw_zombie_row(world, row, &zombie_rows);") == 1
assert render.count("draw_garlic_effects(world, row, &garlic_rows);") == 1
probe(r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "battle_render_order.h"
#include "battle_garlic.h"
#include "orig/td_zombie.h"
static Game w;
static int bodies[ZOMBIE_COUNT], clouds[ZOMBIE_COUNT], nb, nc;
static int render_row_at_ground(const Game *world, float x, float y) { return (int)y; }
static float zombie_ground_line(const Game *world, const Zombie *z, int row) { return z->boss_ty; }
static void draw_one_zombie(const Game *world, const Zombie *z, int row) {
    assert(nb < ZOMBIE_COUNT && row == z->row);
    bodies[nb++] = (int)(z - world->zombies);
}
typedef struct { int tex; } Sprite;
static Sprite shadow;
#define spr(id) (&shadow)
#define cell_cx(c) (0.0f)
#define cell_bottom(r) (0.0f)
#define zombie_render_foot(...) (0.0f)
#define draw_tint_center(...) ((void)0)
#define zdef(z) NULL
static float zombie_render_height(const Zombie *z, const TowerDefenseZombieDef *zd) {
    assert(nc < ZOMBIE_COUNT);
    clouds[nc++] = (int)(z - w.zombies);
    return 1.0f;
}
""" + rows + r"""
static uint32_t seed = 74123;
static uint32_t rnd(void) { seed = 1664525u * seed + 1013904223u; return seed; }
int main(void) {
    ZombieDrawRows body, garlic;
    int order[ZOMBIE_COUNT];
    for (int r = 1; r <= GRID_MAX_ROWS; ++r) for (int frame = 0; frame < 90; ++frame) {
        w.rows = r;
        shadow.tex = frame % 7 != 0;
        for (int i = 0; i < ZOMBIE_COUNT; ++i) {
            Zombie *z = &w.zombies[i];
            z->used = frame % 3 == 0 ? 0 : frame % 3 == 1 ? 1 : (rnd() >> 24) < 30;
            z->row = (int)(rnd() % (r + 4)) - 2;
            z->boss_action = rnd() % 5;
            z->boss_ty = (int)(rnd() % (r + 2)) - 1;
            z->garlic.phase = frame % 4 ? (int)(rnd() >> 30) : GARLIC_PHASE_NONE;
            z->garlic.t = (rnd() % 3) * 0.15f;
            z->ash_die = rnd() >> 31;
            z->ash_t = (rnd() % 3) * ASH_BLACK_SEC;
            z->dying = rnd() >> 31;
        }
        /* Independent reference: original logical row order, then pool index. */
        int count = 0;
        for (int logical = 0; logical < r; ++logical)
            for (int i = 0; i < ZOMBIE_COUNT; ++i)
                if (w.zombies[i].used && w.zombies[i].row == logical) order[count++] = i;
        build_zombie_draw_rows(&w, &body, &garlic);
        for (int row = 0; row < r; ++row) {
            nb = nc = 0;
            draw_zombie_row(&w, row, &body);
            draw_garlic_effects(&w, row, &garlic);
            int b = 0, c = 0;
            for (int j = 0; j < count; ++j) {
                int i = order[j];
                if (zombie_depth_row(&w, &w.zombies[i]) == row) {
                    assert(b < nb && bodies[b] == i); ++b;
                }
            }
            if (shadow.tex) for (int i = 0; i < ZOMBIE_COUNT; ++i) {
                const Zombie *z = &w.zombies[i];
                if (!z->used || !garlic_active(&z->garlic) || zombie_depth_row(&w, z) != row) continue;
                if (garlic_biting(&z->garlic) || (z->ash_die && z->ash_t >= ASH_BLACK_SEC)) continue;
                assert(c < nc && clouds[c] == i); ++c;
            }
            assert(b == nb && c == nc);
        }
    }
    printf("PASS %d frames, exact body + garlic order (cross-row, ash, bite, texture misses, reuse)\n",
           GRID_MAX_ROWS * 90);
}
""", src / "battle/battle_render_order.c")
