"""Host-side fault injection for progress-only store purchases.

The test extracts production purchase functions from app.c and compiles them
with small deterministic shop_rules stubs. No Vita SDK/device is required.
Run: python3 native/pc/test_app_purchase_atomicity.py
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
APP = (ROOT / "native/src/app.c").read_text(encoding="utf-8")
for _part in ("app_scene_flow.inc", "app_battle_flow.inc"):
    APP = APP.replace('#include "' + _part + '"',
        (ROOT / "native/src" / _part).read_text(encoding="utf-8"))


def function(source, name):
    marker = "int " + name + "("
    start = source.index(marker)
    opening = source.index("{", start)
    i, depth = opening, 0
    # Production purchase functions have no braces in comment strings.
    while i < len(source):
        if source[i] == "{":
            depth += 1
        elif source[i] == "}":
            depth -= 1
            if depth == 0:
                return source[start:i + 1]
        i += 1
    raise ValueError(name)


names = ("app_purchase_next_slot", "app_purchase_shop_feature",
         "app_purchase_rake", "app_purchase_shop_packet")
production = "\n\n".join(function(APP, n) for n in names)
assert "if(app_save_progress())return 1;" in production or "if (app_save_progress()) return 1;" in production
assert "app.shop_orig_owned[index]=old_owned" in APP
assert "zen_save_with_progress(" in APP  # pair journal is kept, not replaced
assert "app_progress_retry_tick(dt);" in APP
assert "app_checkpoint_defer(BATTLE_WIN)" in APP
assert "app_flush_pending_progress(void)" in APP

harness = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

typedef struct {
    int64_t coins;
    int seed_slot_capacity;
    uint32_t shop_features;
    int rake_stock[2];
    unsigned char shop_packet_owned[8];
} App;
static App app;
static int can_write, writes;

int app_save_progress(void) { ++writes; return can_write; }
int shop_buy_slot(int *capacity, int64_t *coins) {
    if (*capacity != 7 || *coins < 100) return 0;
    ++*capacity; *coins -= 100; return 1;
}
int shop_buy_feature(int item, uint32_t *features, int64_t *coins) {
    if (item != 1 || (*features & 1u) || *coins < 80) return 0;
    *features |= 1u; *coins -= 80; return 1;
}
int shop_buy_rake(int item, int stock[2], int64_t *coins) {
    if (item != 3 || stock[0] || *coins < 60) return 0;
    stock[0] = 3; *coins -= 60; return 1;
}
int shop_buy_packet(int index, unsigned char *owned, int64_t *coins) {
    if (index != 2 || owned[2] || *coins < 75) return 0;
    owned[2] = 1; *coins -= 75; return 1;
}
int shop_orig_plant_index(const char *plant) { (void)plant; return -1; }
int shop_packet_plant_index(const char *plant) { (void)plant; return -1; }
const char *shop_packet_plant_at(int index) { (void)index; return "PlantPeashooter"; }
''' + production + r'''

int main(void) {
    app.coins = 500;
    app.seed_slot_capacity = 7;

    /* Failed commits may not mutate any live balance or inventory. */
    can_write = 0;
    assert(!app_purchase_next_slot());
    assert(app.coins == 500 && app.seed_slot_capacity == 7);
    assert(!app_purchase_shop_feature(1));
    assert(app.coins == 500 && app.shop_features == 0);
    assert(!app_purchase_rake(3));
    assert(app.coins == 500 && app.rake_stock[0] == 0);
    assert(!app_purchase_shop_packet(2));
    assert(app.coins == 500 && app.shop_packet_owned[2] == 0);
    assert(writes == 4);

    /* A successful save commits purchase side effects exactly once. */
    can_write = 1;
    assert(app_purchase_next_slot());
    assert(app.coins == 400 && app.seed_slot_capacity == 8);
    assert(app_purchase_shop_feature(1));
    assert(app.coins == 320 && app.shop_features == 1);
    assert(app_purchase_rake(3));
    assert(app.coins == 260 && app.rake_stock[0] == 3);
    assert(app_purchase_shop_packet(2));
    assert(app.coins == 185 && app.shop_packet_owned[2] == 1);
    assert(!app_purchase_shop_packet(2));
    assert(app.coins == 185);
    assert(writes == 8);
    puts("PASS atomic rollback/commit for slot, feature, rake, and packet");
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="pvzh_purchase_") as td:
    folder = Path(td)
    source = folder / "purchases.c"
    binary = folder / "purchases"
    source.write_text(harness)
    subprocess.run(
        ["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
         str(source), "-o", str(binary)], check=True
    )
    subprocess.run([str(binary)], check=True)
