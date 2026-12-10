#ifndef ALMANAC_PROGRESS_H
#define ALMANAC_PROGRESS_H
void almanac_progress_load(void);
int almanac_zombie_defeated(const char *name);
int almanac_zombie_seen(const char *name);
void almanac_note_zombie_visible(int type, const char *name);
void almanac_flush_seen(void);
void almanac_record_defeat(const char *name);
#endif
