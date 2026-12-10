#include "almanac_progress.h"
#include "battle_perf.h"
#include "profile.h"
#include <stdio.h>
#include <string.h>

#define ALMANAC_LIMIT 512
#define ALMANAC_NAME 64
static char defeated[ALMANAC_LIMIT][ALMANAC_NAME];
static char seen[ALMANAC_LIMIT][ALMANAC_NAME];
static unsigned char noted_types[ALMANAC_LIMIT];
static int defeated_count, seen_count, seen_saved;

static int has_name(char list[][ALMANAC_NAME], int count, const char *name) {
    if (!name) return 0;
    for (int i = 0; i < count; ++i)
        if (!strcmp(list[i], name)) return 1;
    return 0;
}

int almanac_zombie_defeated(const char *name) {
    return has_name(defeated, defeated_count, name);
}

int almanac_zombie_seen(const char *name) {
    return has_name(seen, seen_count, name) || almanac_zombie_defeated(name);
}

void almanac_progress_load(void) {
    defeated_count = seen_count = seen_saved = 0;
    memset(noted_types, 0, sizeof(noted_types));
    FILE *f = fopen(profile_path(3), "rb");
    if (!f) return;
    /* Old files use plain names for defeats. A leading plus records an encounter. */
    char line[ALMANAC_NAME + 2];
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        int encounter = line[0] == '+';
        const char *name = line + encounter;
        int *count = encounter ? &seen_count : &defeated_count;
        char (*list)[ALMANAC_NAME] = encounter ? seen : defeated;
        size_t len = strlen(name);
        if (len && len < ALMANAC_NAME && *count < ALMANAC_LIMIT && !has_name(list, *count, name))
            memcpy(list[(*count)++], name, len + 1);
    }
    fclose(f);
    seen_saved = seen_count;
}

void almanac_note_zombie_visible(int type, const char *name) {
    if (type < 0 || type >= ALMANAC_LIMIT || noted_types[type] || battle_perf_active()) return;
    size_t len = name ? strlen(name) : 0;
    if (!len || len >= ALMANAC_NAME) return;
    noted_types[type] = 1;
    if (seen_count < ALMANAC_LIMIT && !almanac_zombie_seen(name))
        memcpy(seen[seen_count++], name, len + 1);
}

void almanac_flush_seen(void) {
    if (seen_saved == seen_count) return;
    FILE *f = fopen(profile_path(3), "ab");
    if (!f) return;
    int written = seen_saved;
    while (written < seen_count && fprintf(f, "+%s\n", seen[written]) >= 0) ++written;
    if (fclose(f) == 0) seen_saved = written;
}

void almanac_record_defeat(const char *name) {
    size_t len = name ? strlen(name) : 0;
    if (battle_perf_active() || !len || len >= ALMANAC_NAME ||
        defeated_count >= ALMANAC_LIMIT || almanac_zombie_defeated(name)) return;
    FILE *f = fopen(profile_path(3), "ab");
    if (!f) return;
    int ok = fprintf(f, "%s\n", name) >= 0;
    if (fclose(f) == 0 && ok) memcpy(defeated[defeated_count++], name, len + 1);
}
