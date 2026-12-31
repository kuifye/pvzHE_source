#!/usr/bin/env python3
"""T32: compile the actual production row-index C body with tiny host types.

Tests fallback iteration, stable slot ordering, movement dirty invalidation,
newly spawned slot / zombie_sequence invalidation, and battle-end cleanup.
This is a real C11 host compilation, NOT a whole-game/VitaSDK build.
"""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
source = (ROOT / "native/src/battle/battle_zombie_row_index.c").read_text(encoding="utf-8")
inc = '#include "battle_zombie_row_index.h"'
assert source.count(inc) == 1
source = source.replace(inc, "")
HOST = r"""
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define GRID_MAX_ROWS 4
#define ZOMBIE_COUNT 8
typedef struct { int used; int row; } Zombie;
typedef struct {
    Zombie zombies[ZOMBIE_COUNT];
    uint64_t zombie_sequence;
} Game;
"""
CASES = r"""
int main(void) {
    Game a = {0}, b = {0};
    a.zombie_sequence = 1;
    a.zombies[1] = (Zombie){1, 2};
    a.zombies[5] = (Zombie){1, 2};
    a.zombies[6] = (Zombie){1, 1};

    /* Direct callers outside battle tick keep full-slot fallback. */
    assert(battle_zombie_row_index_first(&a, 2) == 0);
    assert(battle_zombie_row_index_next(&a, 2, 0) == 1);
    assert(battle_zombie_row_index_next(&a, 2, 7) == -1);
    assert(battle_zombie_row_index_first(&a, -1) == -1);

    battle_zombie_row_index_begin(&a);
    assert(battle_zombie_row_index_first(&a, 2) == 1);
    assert(battle_zombie_row_index_next(&a, 2, 1) == 5);
    assert(battle_zombie_row_index_next(&a, 2, 5) == -1);
    assert(battle_zombie_row_index_first(&a, 1) == 6);

    /* A mover must be visible to subsequent actors in the same frame. */
    a.zombies[5].row = 1;
    battle_zombie_row_index_moved(2, 1);
    assert(battle_zombie_row_index_next(&a, 2, 1) == -1);
    assert(battle_zombie_row_index_first(&a, 1) == 5);
    assert(battle_zombie_row_index_next(&a, 1, 5) == 6);

    /* New spawn in a previously empty slot changes the generation counter. */
    a.zombies[3] = (Zombie){1, 2};
    ++a.zombie_sequence;
    assert(battle_zombie_row_index_next(&a, 2, 1) == 3);

    /* A saved cursor that just changed rows must not end iteration early. */
    a.zombies[7] = (Zombie){1, 2};
    ++a.zombie_sequence;
    a.zombies[1].row = 0;
    battle_zombie_row_index_moved(2, 0);
    assert(battle_zombie_row_index_next(&a, 2, 1) == 3);
    assert(battle_zombie_row_index_next(&a, 2, 3) == 7);

    /* Removed current slot should also resume after its original position. */
    a.zombies[3].used = 0;
    assert(battle_zombie_row_index_next(&a, 2, 3) == 7);
    assert(battle_zombie_row_index_next(&a, 2, 7) == -1);

    /* Different world inside a borrowed index must use safe fallback. */
    assert(battle_zombie_row_index_first(&b, 1) == 0);
    battle_zombie_row_index_end();
    assert(battle_zombie_row_index_first(&a, 2) == 0);
    battle_zombie_row_index_begin(&b);
    assert(battle_zombie_row_index_first(&b, 0) == -1);
    battle_zombie_row_index_end();
    puts("T32 real row index C11 host compile + runtime: PASS");
    return 0;
}
"""
with tempfile.TemporaryDirectory(prefix="pvzh_row_") as td:
    tmp = Path(td)
    src = tmp / "row_index.c"
    exe = tmp / "row_index"
    src.write_text(HOST + "\n" + source + "\n" + CASES, encoding="utf-8")
    subprocess.run(
        [os.environ.get("CC", "cc"), "-std=c11", "-O2", "-Wall", "-Wextra",
         "-Werror", "-pedantic", str(src), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
