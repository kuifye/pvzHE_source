#ifndef PROFILE_H
#define PROFILE_H
#define PROFILE_MAX 8
#define PROFILE_NAME_SIZE 24
/* Call after the data directory exists. Zero disables profile persistence; no global-file fallback is used. */
int profile_init(void);
int profile_ready(void);
int profile_count(void);
int profile_active(void);
int profile_is_admin(void);
const char *profile_name(int index);
int profile_create(const char *name);
int profile_rename(int index,const char *name);
/* Delete a catalog entry without renumbering any other player's on-disk slot.
 * Unreferenced save files, recovery copies and purchase journals are reclaimed
 * only after both checksummed catalog copies agree. A completed catalog commit
 * is reported as success even when redundant mirroring/cleanup must wait.
 * 0 = invalid index, last remaining player, or failed initial catalog commit.
 * On success, call app_reload_profile(). */
int profile_delete(int index);
int profile_select(int index);
/* kind: progress, cards, zen, almanac, achievements; stable buffer until next selection. */
const char *profile_path(int kind);
int profile_setup_pending(void);
int profile_guide_enabled(void);
int profile_setup_tier(void); /* -1: existing player using legacy settings */
int profile_save_setup(int tier,int guide);

typedef enum {
    PROFILE_CHECKPOINT_PRIMARY,
    PROFILE_CHECKPOINT_BACKUP,
    PROFILE_CHECKPOINT_TEMP,
    PROFILE_CHECKPOINT_DELETED,
    PROFILE_CHECKPOINT_DELETE_TEMP,
    PROFILE_CHECKPOINT_LEGACY_TEMP,
    PROFILE_CHECKPOINT_FILE_COUNT
} ProfileCheckpointFile;

/* Returns zero if there is no active profile or the path does not fit. */
int profile_checkpoint_path(char *out, unsigned capacity, ProfileCheckpointFile file);
#endif
