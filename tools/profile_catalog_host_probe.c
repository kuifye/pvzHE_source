/* Host-only catalog integration probe. This NEVER touches ux0:data/PVZH.
 * Build with PROFILE_ROOT pointing to an empty temporary host directory.
 * No Vita SDK required; no plant/zombie modules are linked. */
#include "profile.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#ifndef PROFILE_ROOT
#error "Pass -DPROFILE_ROOT with the temporary host directory."
#endif

static const char *const types[5] = {
    "progress", "cards", "zen", "almanac", "achievements"
};
static const char *const copies[3] = {"", ".bak", ".tmp"};

static void player_file(char *path, size_t cap, int player, int file_index) {
    int len;
    if (file_index < 15)
        len = snprintf(path, cap, PROFILE_ROOT "/player%02d_%s_v1.dat%s",
                       player, types[file_index % 5], copies[file_index / 5]);
    else if (file_index < 18)
        len = snprintf(path, cap, PROFILE_ROOT "/player%02d_purchase.txn%s",
                       player, copies[file_index - 15]);
    else if (file_index < 21)
        len = snprintf(path, cap, PROFILE_ROOT "/player%02d_survival_ckpt.dat%s",
                       player, copies[file_index - 18]);
    else
        len = snprintf(path, cap, PROFILE_ROOT "/player%02d_survival_ckpt.deleted%s",
                       player, file_index == 21 ? "" : ".tmp");
    assert(len > 0 && (size_t)len < cap);
}

static void create_player_samples(int player) {
    for (int k = 0; k < 23; k++) {
        char path[512];
        player_file(path, sizeof(path), player, k);
        FILE *f = fopen(path, "wb");
        assert(f != NULL);
        assert(fputc(player * 20 + k, f) != EOF);
        assert(fclose(f) == 0);
    }
}

static int file_content(int player, int k) {
    char path[512];
    player_file(path, sizeof(path), player, k);
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    int value = fgetc(f);
    assert(fgetc(f) == EOF);
    assert(fclose(f) == 0);
    return value;
}

int main(void) {
    assert(profile_init() == 1);
    assert(profile_ready() == 1);
    assert(profile_count() == 1);
    assert(profile_active() == 0);
    assert(strcmp(profile_name(0), "Player 1") == 0);
    assert(strstr(profile_path(0), "player01_progress_v1.dat") != NULL);
    assert(profile_create("   ") == 0);
    assert(profile_create("Player 1") == 0);

    assert(profile_create("Second") == 1);
    assert(profile_create("Third") == 1);
    assert(profile_count() == 3);
    assert(profile_active() == 2);
    assert(strcmp(profile_name(2), "Third") == 0);
    assert(profile_create("Second") == 0);
    assert(profile_rename(0, "Third") == 0);

    /* All 23 paths follow immutable physical slots, not catalog row numbers. */
    create_player_samples(2);
    create_player_samples(3);
    assert(profile_delete(1) == 1);
    assert(profile_count() == 2);
    assert(profile_active() == 1);
    assert(strcmp(profile_name(1), "Third") == 0);
    for (int k = 0; k < 23; k++) {
        assert(file_content(2, k) == -1);
        assert(file_content(3, k) == 3 * 20 + k);
    }
    assert(profile_rename(1, "Renamed") == 1);
    assert(profile_select(0) == 1);
    assert(strstr(profile_path(0), "player01_progress_v1.dat") != NULL);
    assert(profile_select(1) == 1);
    assert(strstr(profile_path(4), "player03_achievements_v1.dat") != NULL);

    /* The mirrored A/B catalog must survive a fresh re-initialization. */
    assert(profile_init() == 1);
    assert(profile_count() == 2);
    assert(profile_active() == 1);
    assert(strcmp(profile_name(1), "Renamed") == 0);

    /* Unknown orphan file in free slot 2 must never be deleted or reused.
     * The next account skips it and uses physical slot 4. */
    {
        char path[512];
        player_file(path, sizeof(path), 2, 19); /* survival .bak */
        FILE *f = fopen(path, "wb");
        assert(f);
        assert(fputc('X', f) != EOF);
        assert(fclose(f) == 0);
        assert(profile_create("Fourth") == 1);
        assert(strstr(profile_path(0), "player04_progress_v1.dat") != NULL);
        assert(file_content(2, 19) == 'X');
    }
    assert(profile_delete(0) == 1);
    assert(profile_count() == 2);
    assert(strcmp(profile_name(0), "Renamed") == 0);
    assert(strcmp(profile_name(1), "Fourth") == 0);
    puts("PASS profile catalog: V2 slots, 23 file variants, unknown orphans, A/B fallback");
    return 0;
}
