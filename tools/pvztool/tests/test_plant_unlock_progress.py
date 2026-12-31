"""Host check of original initial cards, level rewards and debug override."""
import shutil
import subprocess
from pathlib import Path
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]

def run_probe(tmp_path):
    cc = shutil.which("cc")
    if not cc: raise unittest.SkipTest("host C compiler unavailable")
    stub = tmp_path / "psp2"
    stub.mkdir()
    (stub / "ctrl.h").write_text("")
    probe = tmp_path / "probe.c"
    probe.write_text(r'''#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "app.h"
static int cheat;
int cheat_all_plants(void) { return cheat; }
int cheat_full_slots(void) { return 0; }
int main(void) {
    app.max_unlocked=0;
    assert(app_plant_unlocked("PlantSunflowerPea"));
    assert(!app_plant_unlocked("PlantFirenut"));
    app.max_unlocked=100; /* cheat access is not proof of completed levels */
    assert(!app_plant_unlocked("PlantFirenut"));
    assert(app_mark_level_completed("Level1_2"));
    assert(app_plant_unlocked("PlantSunBomb"));
    assert(!app_plant_unlocked("PlantFirenut"));
    assert(app_mark_level_completed("Level1_1"));
    assert(app_plant_unlocked("PlantFirenut"));
    assert(app_mark_level_completed("Level1_1"));
    assert(app.completed_count==2);
    cheat=1; assert(app_plant_unlocked("PlantBYWZ"));
    cheat=0; assert(!app_plant_unlocked("PlantBYWZ"));
    /* Two-integer legacy saves migrate already-unlocked mainline levels. */
    int legacy[2]={2,0x50565A48};
    FILE *fp=fopen(PROGRESS_PATH,"wb"); assert(fp);
    assert(fwrite(legacy,sizeof(legacy),1,fp)==1); fclose(fp);
    memset(&app,0,sizeof(app));app.previous_count=1;strcpy(app.previous_cards[0],"stale");app_load_progress();
    assert(app.previous_count==0 && app.previous_cards[0][0]==0);
    assert(app_level_completed("Level1_1") && app_level_completed("Level1_2"));
    assert(app_plant_unlocked("PlantSunBomb"));
    /* Immediately preceding format: 7-card block followed by WIN1. */
    unsigned int legacy_cards_magic=0x53445243u, legacy_win_magic=0x314e4957u;
    int oldhead[3]={4,0x50565A48,7}, legacy_count=1, completed_count=1;
    char oldcards[7][64]={0};char wins[APP_MAX_COMPLETED_LEVELS][APP_LEVEL_NAME_SIZE]={0};
    strcpy(oldcards[0],"PlantSunBomb");strcpy(wins[0],"Level1_2");
    fp=fopen(PROGRESS_PATH,"wb");assert(fp);fwrite(oldhead,sizeof(oldhead),1,fp);
    fwrite(&legacy_cards_magic,sizeof(legacy_cards_magic),1,fp);fwrite(&legacy_count,sizeof(legacy_count),1,fp);
    fwrite(oldcards,sizeof(oldcards),1,fp);fwrite(&legacy_win_magic,sizeof(legacy_win_magic),1,fp);
    fwrite(&completed_count,sizeof(completed_count),1,fp);fwrite(wins,sizeof(wins),1,fp);fclose(fp);
    memset(&app,0,sizeof(app));app_load_progress();
    assert(app.previous_count==1 && !strcmp(app.previous_cards[0],"PlantSunBomb"));
    assert(app_level_completed("Level1_2") && !app_level_completed("Level1_1"));
    /* A non-linear win must survive a save/load without unlocking earlier levels. */
    memset(&app,0,sizeof(app));app.seed_slot_capacity=7;app.max_unlocked=100;
    assert(app_mark_level_completed("Level1_2"));app_save_progress();
    memset(&app,0,sizeof(app));app_load_progress();
    assert(app_level_completed("Level1_2") && app_plant_unlocked("PlantSunBomb"));
    assert(!app_level_completed("Level1_1") && !app_plant_unlocked("PlantFirenut"));
    /* New previous selection writes full 16 without breaking WIN1 layout. */
    memset(&app,0,sizeof(app));app.seed_slot_capacity=16;app.previous_count=16;
    for(int i=0;i<16;i++)snprintf(app.previous_cards[i],64,"PlantTest%d",i);
    app_save_progress();memset(&app,0,sizeof(app));app_load_progress();
    assert(app.seed_slot_capacity==16 && app.previous_count==16);
    assert(!strcmp(app.previous_cards[15],"PlantTest15"));
    /* Original CGP1 uses 3x7 fixed-width records. */
    unsigned int old_magic=0x31504743u; int counts[3]={1,0,1};
    char old[3][7][64]={0};strcpy(old[0][0],"PlantSunBomb");strcpy(old[2][0],"PlantFirenut");
    fp=fopen(CARD_GROUP_PATH,"wb");assert(fp);fwrite(&old_magic,sizeof(old_magic),1,fp);
    fwrite(counts,sizeof(counts),1,fp);fwrite(old,sizeof(old),1,fp);fclose(fp);
    memset(app.card_groups,0,sizeof(app.card_groups));app_read_card_groups();
    assert(app.card_group_count[0]==1 && !strcmp(app.card_groups[0][0],"PlantSunBomb"));
    assert(app.card_group_count[2]==1 && !strcmp(app.card_groups[2][0],"PlantFirenut"));
    /* New group with more than seven cards round-trips. */
    app.picked_count=16; for(int i=0;i<16;i++)app.picked[i]=i+1;
    app_save_card_group(1);memset(app.card_groups,0,sizeof(app.card_groups));
    memset(app.card_group_count,0,sizeof(app.card_group_count));app_read_card_groups();
    assert(app.card_group_count[1]==16 && app.card_groups[1][15][0]);
    /* Loading preserves all saved candidates; picker enforces its slot limit after filtering. */
    app.seed_slot_capacity=7;app_load_card_group(1);assert(app.picked_count==16);
    app.seed_slot_capacity=16;app_load_card_group(1);assert(app.picked_count==16);
    return 0;
}
''')
    paths = [tmp_path, ROOT / "tools/host_probe/stub"] + [ROOT / "native/src" / p for p in ("", "platform", "scenes", "battle", "debug", "rendering", "gameplay", "audio", "zen")]
    cmd = [cc, "-std=c11", "-ffunction-sections", "-fdata-sections",
           '-DPROGRESS_PATH="' + str(tmp_path / "progress.dat") + '"',
           '-DCARD_GROUP_PATH="' + str(tmp_path / "groups.dat") + '"']
    cmd += ["-I" + str(p) for p in paths]
    cmd += [str(probe), str(ROOT / "native/src/app.c"), "-Wl,--gc-sections", "-o", str(tmp_path / "probe")]
    subprocess.run(cmd, check=True)
    subprocess.run([str(tmp_path / "probe")], check=True)

class PlantUnlockProgressTest(unittest.TestCase):
    def test_mainline_reward_progress_and_cheat(self):
        with tempfile.TemporaryDirectory() as path:
            run_probe(Path(path))

if __name__ == "__main__": unittest.main()
