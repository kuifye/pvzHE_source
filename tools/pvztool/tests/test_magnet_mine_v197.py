"""Regression checks for the magnet mine's contact fuse and collection."""
import os
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from pvztool.paths import ROOT

SRC = ROOT / "native/src"


def source(path):
    return (SRC / path).read_text(encoding="utf-8")


def function(text, signature):
    start = text.index(signature)
    return text[start:text.index("\n}", start) + 2]


class MagnetMineTests(unittest.TestCase):
    def test_prices_and_effect(self):
        prices = source("orig/td_plant.h")
        self.assertRegex(prices, r'\{ "PlantMagnetMine", "[^"]+", 35,')
        self.assertRegex(prices, r'\{ "PlantPotatoMine", "[^"]+", 10,')
        effects = function(source("battle/battle_plants.c"), "static int explosion_cloud_kind(")
        for name in ("PlantPotatoMine", "PlantSunMine", "PlantIceSunMine",
                     "PlantMagnetMine", "PlantWildMine", "PlantPotatoMineR"):
            self.assertRegex(effects, r'!strcmp\(name,"%s"\)\s*\?\s*IMPACT_EXPLODE_MINE' % name)

    def test_trigger_paths(self):
        plants = source("battle/battle_plants.c")
        timer = function(plants, "static int plant_try_explosion(")
        magnet = timer[timer.index("if (battle_plant_is_magnet_mine"):timer.index("/* ---- 灰烬型")]
        self.assertRegex(magnet, re.compile(
            r"explode_grid_hit.*p->explode_timer = 1\.0f;.*p->explode_timer -= dt;"
            r".*if \(p->explode_timer > 0\.0f\) return 0;.*battle_plants_magnet_mine_explode", re.S))
        settle = function(plants, "int battle_plants_magnet_mine_explode(")
        self.assertLess(settle.index("battle_plant_magnet_mine_collect"), settle.index("explode_settle"))
        for file in ("battle_plant_life.c", "battle_zombie_vehicle.c", "battle_zombie_melee_attack.c"):
            self.assertIn("battle_plants_magnet_mine_explode(", source("battle/" + file))

    @unittest.skipUnless(shutil.which(os.environ.get("CC", "cc")), "C compiler unavailable")
    def test_collect(self):
        collect = function(source("battle/battle_plant_magnet.c"),
                           "void battle_plant_magnet_mine_collect(")
        stubs = r"""
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#define TD_ZBF_DIGGER 1
#define TD_ZBF_POGO 2
#define ZOMBIE_COUNT 10
#define CELL_W 80.0f
#define S(x) (x)
typedef struct {
    int used, hypno, dying, air, armor, vehicle, blown;
    int zbh, dig, dig_reversed, row, pogo, eating;
    float x, dig_t, anim;
} Zombie;
typedef struct { Zombie zombies[ZOMBIE_COUNT]; } Game;
static float terrain_cell_cx(int r, int c) { return 80.0f * c + 10.0f * r; }
static int zombie_blown_hidden(const Zombie *z) { return z->blown; }
static const Zombie *zdef(const Zombie *z) { return z; }
static int td_zombie_is_vehicle(const Zombie *z) { return z->vehicle; }
static int sounds;
static int moved_rows;
static void battle_zombie_row_index_moved(int a, int b) { moved_rows += a != b; }
static void audio_sfx_play(const char *name) { (void)name; ++sounds; }
"""
        cases = r"""
int main(void) {
    Game game = {0};
    for (int i = 0; i < ZOMBIE_COUNT; ++i)
        game.zombies[i] = (Zombie){.used = 1, .armor = 1, .x = 250, .row = 0, .eating = 1};
    game.zombies[0].armor = 0; game.zombies[0].vehicle = 1;
    game.zombies[1].armor = 0; game.zombies[1].zbh = TD_ZBF_DIGGER; game.zombies[1].dig = 1;
    game.zombies[2].armor = 0; game.zombies[2].zbh = TD_ZBF_POGO; game.zombies[2].pogo = 1;
    game.zombies[5].armor = 0;
    game.zombies[6].hypno = 1;
    game.zombies[7].row = 5;
    game.zombies[8].x = 365;
    game.zombies[9].dying = 1;
    battle_plant_magnet_mine_collect(&game, 2, 2);
    for (int i = 0; i < 5; ++i) {
        assert(game.zombies[i].x == 204 && game.zombies[i].row == 2);
        assert(!game.zombies[i].eating);
    }
    for (int i = 5; i < ZOMBIE_COUNT; ++i) assert(game.zombies[i].eating);
    assert(game.zombies[1].dig == 2 && game.zombies[1].dig_t == 3.75f);
    assert(sounds == 1);
    assert(moved_rows == 5);
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            code = Path(tmp) / "mine.c"
            exe = Path(tmp) / "mine"
            code.write_text(stubs + collect + cases, encoding="utf-8")
            subprocess.run([os.environ.get("CC", "cc"), str(code), "-o", str(exe), "-lm"], check=True)
            subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    unittest.main()
