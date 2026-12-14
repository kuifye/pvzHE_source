"""Fault-inject app settlement: one reward after a failed progress commit.

Extracts the production functions from app_battle_flow.inc, compiles them
with a tiny host-only App/model stub, and checks failure/retry behavior.
Run: python3 native/pc/test_app_win_commit_retry.py
"""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
SOURCE = (ROOT / "native/src/app_battle_flow.inc").read_text(encoding="utf-8")


def extract(name, return_type):
    marker = "static " + return_type + " " + name + "("
    a = SOURCE.index(marker)
    i = SOURCE.index("{", a)
    depth = 0
    while i < len(SOURCE):
        if SOURCE[i] == "{":
            depth += 1
        elif SOURCE[i] == "}":
            depth -= 1
            if not depth:
                return SOURCE[a:i + 1]
        i += 1
    raise AssertionError("Unbalanced source for " + name)


functions = "\n\n".join(
    extract(name, ret)
    for name, ret in (
        ("app_battle_completion_rollback", "void"),
        ("app_battle_win_minigame", "int"),
        ("app_battle_win_adventure", "int"),
    )
)
harness = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { SCENE_AWARD=10, SCENE_MODES=11 };
typedef struct {
    int completed_count, max_unlocked, level_index, adventure_clear_count;
    char completed_levels[8][64];
    int64_t coins;
    char award_plant[64];
    int award_plant_count;
} App;
typedef struct { const char *name; } Level;
static App app;
static Level level={"Challenge_1"};
static int is_challenge, is_vase, is_izm, persist_ok, writes, nav, tab, awards, grant_calls;
static int app_level_completed(const char *name) {
    for (int i=0;i<app.completed_count;i++)
        if(!strcmp(app.completed_levels[i],name))return 1;
    return 0;
}
static Level *app_level(void) { return &level; }
static int app_mark_level_completed(const char *name) {
    if(app_level_completed(name))return 1;
    if(app.completed_count==8)return 0;
    snprintf(app.completed_levels[app.completed_count++],64,"%s",name);
    return 1;
}
static void app_challenge_grant_coins(const char *name) {
    (void)name;app.coins+=200;grant_calls++;
}
static void app_award_fill(const char *name) {
    (void)name;awards++;
    strcpy(app.award_plant,"PlantPeaShooter");
    app.award_plant_count=1;
}
static int app_save_progress(void) { writes++;return persist_ok; }
static int app_level_is_challenge(void) { return is_challenge; }
static int app_level_is_vase(void) { return is_vase; }
static int app_level_is_izm(void) { return is_izm; }
static const char *app_level_reward_plant(const char *name) {
    (void)name;return "PlantPeaShooter";
}
static int app_level_count(void) { return 40; }
static const Level *app_level_at(int i) {
    static const Level last = {"Level10_20"};
    assert(i==app_level_count()-1);
    return &last;
}
static void modes_request_tab(int value) { tab=value; }
static void app_goto(int scene) { nav=scene; }
static void app_goto_next_level(void) { nav=42; }
''' + functions + r'''

int main(void) {
    app.coins=1000;nav=-1;tab=-1;is_challenge=1;
    persist_ok=0;
    assert(!app_battle_win_minigame());
    assert(app.coins==1000 && app.completed_count==0 && nav==-1 && tab==-1);
    assert(app.completed_levels[0][0]=='\0');
    assert(writes==1 && grant_calls==1);

    /* Retry must reconstruct the same reward once and only navigate on save. */
    persist_ok=1;
    assert(app_battle_win_minigame());
    assert(app.coins==1200 && app.completed_count==1);
    assert(nav==SCENE_AWARD && tab==3 && writes==2 && grant_calls==2);
    assert(app_battle_win_minigame());
    assert(app.coins==1200 && app.completed_count==1);
    assert(nav==SCENE_MODES && writes==2 && grant_calls==2);

    /* Adventure failure may not advance its completion/unlock frontier. */
    memset(&app,0,sizeof(app));
    app.coins=250;app.level_index=3;app.max_unlocked=1;
    is_challenge=0;nav=-1;persist_ok=0;
    level.name="Level1_4";
    assert(!app_battle_win_adventure());
    assert(app.completed_count==0 && app.max_unlocked==1 && nav==-1);
    assert(app.completed_levels[0][0]=='\0');
    persist_ok=1;
    assert(app_battle_win_adventure());
    assert(app.completed_count==1 && app.max_unlocked==4 && nav==SCENE_AWARD);
    assert(app.coins==250);
    assert(app.adventure_clear_count==0);

    /* The finale write must roll back both the level and the clear counter. */
    app.level_index=app_level_count()-1;app.max_unlocked=38;app.adventure_clear_count=2;
    level.name="Level10_20";persist_ok=0;nav=-1;
    assert(!app_battle_win_adventure());
    assert(app.adventure_clear_count==2 && app.completed_count==1);
    assert(!app.completed_levels[1][0] && app.max_unlocked==38 && nav==-1 && app.coins==250);
    persist_ok=1;
    assert(app_battle_win_adventure());
    assert(app.adventure_clear_count==3 && app.completed_count==2);
    assert(app.max_unlocked==39 && nav==SCENE_AWARD && app.coins==250);
    /* Replaying the finale counts another clear but not a second level. */
    assert(app_battle_win_adventure());
    assert(app.adventure_clear_count==4 && app.completed_count==2);
    level.name="NotTheFinale";
    assert(app_battle_win_adventure());
    assert(app.adventure_clear_count==4 && app.max_unlocked==39);
    level.name="Level10_20";app.adventure_clear_count=INT32_MAX;
    assert(app_battle_win_adventure());
    assert(app.adventure_clear_count==INT32_MAX);
    puts("PASS finale rollback, replay, non-finale override and counter saturation");
    puts("PASS reward rollback, first-clear idempotence, navigation gating");
}
''';

with tempfile.TemporaryDirectory(prefix="pvzh_win_commit_") as td:
    target = Path(td) / "test.c"
    binary = Path(td) / "test"
    target.write_text(harness)
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror",
                    str(target), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
