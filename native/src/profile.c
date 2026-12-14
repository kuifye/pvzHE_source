#include "profile.h"
#include "save_record.h"
#include <stdio.h>
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifndef PROFILE_ROOT
#define PROFILE_ROOT "ux0:data/PVZH"
#endif

/* V1 files use positional slots: playerNN == catalog array index + 1.
 * V2 persists each player's physical slot. Removing an entry no longer moves
 * unrelated save files (or a pending cross-record purchase journal). */
#define PROFILE_MAGIC_V1 0x31524650u
#define PROFILE_MAGIC_V2 0x32524650u

typedef struct {
    uint32_t magic, generation, count, active;
    char names[PROFILE_MAX][PROFILE_NAME_SIZE];
    uint32_t checksum;
} LegacyCatalog;

typedef struct {
    uint32_t magic, generation, count, active;
    char names[PROFILE_MAX][PROFILE_NAME_SIZE];
    uint32_t slots[PROFILE_MAX]; /* physical slots 1..PROFILE_MAX, not row indices */
    uint32_t checksum;
} Catalog;

static Catalog catalog;
static int ready;
/* Separate from the catalog/progress: earlier builds can still read those files. */
#define SETUP_MAGIC 0x31545547u
typedef struct { int32_t tier, guide; } Setup;
static Setup setup;
static int pending_setup;
static char setup_path[256];
static char paths[5][256];
static const char *const copies[] = {"", ".bak", ".tmp"};
static const char *const suffix[] = {
    "progress", "cards", "zen", "almanac", "achievements"
};

static uint32_t hash_prefix(const void *data, size_t n) {
    const unsigned char *p = (const unsigned char *)data;
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 16777619u; }
    return h;
}

static uint32_t checksum(const Catalog *c) {
    return hash_prefix(c, offsetof(Catalog, checksum));
}
static int valid_names(uint32_t count, char names[PROFILE_MAX][PROFILE_NAME_SIZE]) {
    if (count < 1 || count > PROFILE_MAX) return 0;
    for (uint32_t i = 0; i < count; ++i)
        if (!names[i][0] || !memchr(names[i], 0, PROFILE_NAME_SIZE)) return 0;
    return 1;
}
static int valid(const Catalog *c) {
    if (c->magic != PROFILE_MAGIC_V2 || c->active >= c->count ||
        !valid_names(c->count, (char (*)[PROFILE_NAME_SIZE])c->names) ||
        c->checksum != checksum(c)) return 0;
    unsigned used = 0;
    for (uint32_t i = 0; i < c->count; ++i) {
        uint32_t slot = c->slots[i];
        if (slot < 1 || slot > PROFILE_MAX || (used & (1u << (slot - 1)))) return 0;
        used |= 1u << (slot - 1);
    }
    return 1;
}
static int valid_legacy(const LegacyCatalog *c) {
    return c->magic == PROFILE_MAGIC_V1 && c->active < c->count &&
           valid_names(c->count, (char (*)[PROFILE_NAME_SIZE])c->names) &&
           c->checksum == hash_prefix(c, offsetof(LegacyCatalog, checksum));
}
static void slot_catalog_path(char *dst, size_t cap, int slot) {
    snprintf(dst, cap, PROFILE_ROOT "/profiles_v1_%d.dat", slot);
}
static int read_slot(int slot, Catalog *out) {
    char path[256];
    slot_catalog_path(path, sizeof(path), slot);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    uint32_t magic = 0;
    int ok = fread(&magic, sizeof(magic), 1, f) == 1 && fseek(f, 0, SEEK_SET) == 0;
    if (ok && magic == PROFILE_MAGIC_V2) {
        ok = fread(out, sizeof(*out), 1, f) == 1 &&
             fgetc(f) == EOF && !ferror(f) && valid(out);
    } else if (ok && magic == PROFILE_MAGIC_V1) {
        LegacyCatalog previous;
        ok = fread(&previous, sizeof(previous), 1, f) == 1 &&
             fgetc(f) == EOF && !ferror(f) && valid_legacy(&previous);
        if (ok) {
            memset(out, 0, sizeof(*out));
            out->magic = PROFILE_MAGIC_V2;
            out->generation = previous.generation;
            out->count = previous.count;
            out->active = previous.active;
            memcpy(out->names, previous.names, sizeof(out->names));
            for (uint32_t i = 0; i < previous.count; ++i) out->slots[i] = i + 1;
            out->checksum = checksum(out);
        }
    } else {
        ok = 0;
    }
    fclose(f);
    return ok;
}

/* Commit a new catalog to the alternate file, then read it back before the
 * in-memory catalog changes. This also upgrades a legacy catalog on write. */
static int write_catalog(Catalog *next) {
    char path[256];
    Catalog check;
    next->magic = PROFILE_MAGIC_V2;
    next->generation = catalog.generation + 1;
    next->checksum = checksum(next);
    if (!valid(next)) return 0;
    int slot = (int)(next->generation & 1u);
    slot_catalog_path(path, sizeof(path), slot);
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    int ok = fwrite(next, sizeof(*next), 1, f) == 1 && fflush(f) == 0;
    if (fclose(f) != 0) ok = 0;
    if (!ok || !read_slot(slot, &check) || memcmp(&check, next, sizeof(check)))
        return 0;
    catalog = *next;
    return 1;
}
static int slot_has_files(uint32_t slot);
static void update_paths(void) {
    uint32_t slot = catalog.slots[catalog.active];
    for (int i = 0; i < 5; ++i)
        snprintf(paths[i], sizeof(paths[i]),
                 PROFILE_ROOT "/player%02u_%s_v1.dat", slot, suffix[i]);
    snprintf(setup_path,sizeof(setup_path),PROFILE_ROOT "/player%02u_setup_v1.dat",slot);
    Setup saved;
    setup=(Setup){-1,0};pending_setup=0;
    if(save_record_read_plain(setup_path,SETUP_MAGIC,&saved,sizeof(saved)) &&
       saved.tier>=-1 && saved.tier<=3 && (saved.guide==0||saved.guide==1)){
        setup=saved;pending_setup=saved.tier<0;return;
    }
    /* Preserve legacy progress, garden, purchases and recovery-only players.
     * A new slot has no records yet. Do not overwrite an unreadable sidecar. */
    if(slot_has_files(slot))return;
    pending_setup=1;
    (void)save_record_write_plain(setup_path,SETUP_MAGIC,&setup,sizeof(setup));
}
int profile_setup_pending(void){return ready && pending_setup;}
int profile_setup_tier(void){return ready?setup.tier:-1;}
int profile_guide_enabled(void){return ready && setup.tier>=0 && setup.guide;}
int profile_save_setup(int tier,int guide){
    Setup s={tier,guide};
    if(!ready||tier<0||tier>3||(guide!=0&&guide!=1)||
       !save_record_write_plain(setup_path,SETUP_MAGIC,&s,sizeof(s)))return 0;
    setup=s;pending_setup=0;return 1;
}
static int slot_in_use(const Catalog *c, uint32_t slot) {
    for (uint32_t i = 0; i < c->count; ++i)
        if (c->slots[i] == slot) return 1;
    return 0;
}
static int checkpoint_slot_path(char *out, size_t cap, uint32_t slot,
                                ProfileCheckpointFile file) {
    static const char *const suffixes[PROFILE_CHECKPOINT_FILE_COUNT] = {
        ".dat", ".dat.bak", ".tmp", ".deleted", ".deleted.tmp", ".dat.tmp"
    };
    int n = snprintf(out, cap, PROFILE_ROOT "/player%02u_survival_ckpt%s",
                     slot, suffixes[file]);
    return n > 0 && (size_t)n < cap;
}

int profile_checkpoint_path(char *out, unsigned capacity, ProfileCheckpointFile file) {
    if (!ready || !out || !capacity || (unsigned)file >= PROFILE_CHECKPOINT_FILE_COUNT)
        return 0;
    return checkpoint_slot_path(out, capacity, catalog.slots[catalog.active], file);
}

static void record_path(char *dst, size_t cap, uint32_t slot, int k) {
    if (k < 15) {
        snprintf(dst, cap, PROFILE_ROOT "/player%02u_%s_v1.dat%s",
                 slot, suffix[k % 5], copies[k / 5]);
    } else if (k < 18) {
        snprintf(dst, cap, PROFILE_ROOT "/player%02u_purchase.txn%s",
                 slot, copies[k - 15]);
    } else if(k < 18 + PROFILE_CHECKPOINT_FILE_COUNT) {
        checkpoint_slot_path(dst, cap, slot, (ProfileCheckpointFile)(k - 18));
    } else {
        snprintf(dst,cap,PROFILE_ROOT "/player%02u_setup_v1.dat%s",slot,copies[k-18-PROFILE_CHECKPOINT_FILE_COUNT]);
    }
}
static int slot_has_files(uint32_t slot) {
    for (int k = 0; k < 21 + PROFILE_CHECKPOINT_FILE_COUNT; ++k) {
        char path[288];
        record_path(path, sizeof(path), slot, k);
        FILE *f = fopen(path, "rb");
        if (f) { fclose(f); return 1; }
        /* Fail closed on I/O errors rather than reuse another player's data. */
        if (errno != ENOENT) return 1;
    }
    return 0;
}
static void delete_slot_files(uint32_t slot) {
    for (int k = 0; k < 21 + PROFILE_CHECKPOINT_FILE_COUNT; ++k) {
        char path[288];
        record_path(path, sizeof(path), slot, k);
        (void)remove(path); /* A failed unlink leaves an orphan, never a reused slot. */
    }
}

/* Reclamation is NOT a free-slot sweep: an unreferenced file might be a
 * recoverable journal from a damaged older catalog. Never delete orphan
 * files merely because they are absent from the latest A/B pair.
 * Only the exact slot the user explicitly deleted may be reclaimed, and
 * only after both catalog copies have committed that deletion. */
static int catalogs_both_unreference(uint32_t deleted_slot) {
    Catalog a, b;
    if (!read_slot(0, &a) || !read_slot(1, &b)) return 0;
    if (a.count != b.count || a.active != b.active ||
        memcmp(a.names, b.names, sizeof(a.names)) ||
        memcmp(a.slots, b.slots, sizeof(a.slots))) return 0;
    return !slot_in_use(&a, deleted_slot) &&
           !slot_in_use(&b, deleted_slot);
}

int profile_init(void) {
    Catalog a, b, first;
    int va = read_slot(0, &a), vb = read_slot(1, &b);
    ready = 0;
    memset(&catalog, 0, sizeof(catalog));
    if (va || vb) {
        catalog = (!vb || (va && a.generation >= b.generation)) ? a : b;
        ready = 1;
        update_paths();
        /* Unknown orphans remain untouched, and cannot be reused. */
        return 1;
    }
    /* Do not silently create a fresh player over a corrupt catalog. */
    for (int slot = 0; slot < 2; ++slot) {
        char path[256];
        slot_catalog_path(path, sizeof(path), slot);
        FILE *f = fopen(path, "rb");
        if (f) { fclose(f); return 0; }
        if (errno != ENOENT) return 0;
    }
    /* Never attach orphaned records, pair journals or checkpoints to a
     * new default account. Every path variant is checked fail-closed. */
    if (slot_has_files(1)) return 0;
    memset(&first, 0, sizeof(first));
    first.count = 1;
    first.active = 0;
    first.slots[0] = 1;
    snprintf(first.names[0], PROFILE_NAME_SIZE, "Player 1");
    if (!write_catalog(&first)) return 0;
    /* Mirror the ownership map before any future orphan cleanup is allowed. */
    Catalog mirror = catalog;
    (void)write_catalog(&mirror);
    ready = 1;
    update_paths();
    return 1;
}

int profile_ready(void) { return ready; }
int profile_count(void) { return ready ? (int)catalog.count : 0; }
int profile_active(void) { return ready ? (int)catalog.active : 0; }
const char *profile_name(int i) {
    return ready && i >= 0 && i < (int)catalog.count ? catalog.names[i] : "Player 1";
}
int profile_is_admin(void) {
    return ready && !strcmp(catalog.names[catalog.active], "Lizi_admin");
}
const char *profile_path(int kind) {
    return ready && kind >= 0 && kind < 5 ? paths[kind] : "";
}
static int valid_name(const char *name) {
    if (!name) return 0;
    size_t len = strlen(name);
    if (!len || len >= PROFILE_NAME_SIZE) return 0;
    int visible = 0;
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = (unsigned char)name[i];
        if (c < 32 || c > 126) return 0;
        if (c != ' ') visible = 1;
    }
    return visible;
}

int profile_create(const char *name) {
    if (!ready || catalog.count >= PROFILE_MAX || !valid_name(name)) return 0;
    for (uint32_t i = 0; i < catalog.count; ++i)
        if (!strcmp(catalog.names[i], name)) return 0;
    uint32_t slot = 0;
    for (uint32_t candidate = 1; candidate <= PROFILE_MAX; ++candidate)
        if (!slot_in_use(&catalog, candidate) && !slot_has_files(candidate)) {
            slot = candidate;
            break;
        }
    if (!slot) return 0;
    Catalog next = catalog;
    snprintf(next.names[next.count], PROFILE_NAME_SIZE, "%s", name);
    next.slots[next.count] = slot;
    next.active = next.count++;
    if (!write_catalog(&next)) return 0;
    update_paths();
    return 1;
}
int profile_rename(int index, const char *name) {
    if (!ready || index < 0 || index >= (int)catalog.count || !valid_name(name)) return 0;
    for (uint32_t i = 0; i < catalog.count; ++i)
        if ((int)i != index && !strcmp(catalog.names[i], name)) return 0;
    Catalog next = catalog;
    snprintf(next.names[index], PROFILE_NAME_SIZE, "%s", name);
    return write_catalog(&next);
}
int profile_select(int index) {
    if (!ready || index < 0 || index >= (int)catalog.count) return 0;
    if (index == (int)catalog.active) return 1;
    Catalog next = catalog;
    next.active = (uint32_t)index;
    if (!write_catalog(&next)) return 0;
    update_paths();
    return 1;
}

/* Only catalog rows move, not physical files. In particular, a live
 * playerNN_purchase.txn never becomes another player's journal.
 *
 * First commit the new catalog, then mirror it to the second validated slot.
 * The removed player's files may be reclaimed ONLY after both copies agree.
 * If mirroring fails, the deletion is logically committed but cleanup waits:
 * the old catalog can still recover with its files intact. */
int profile_delete(int index) {
    if (!ready || index < 0 || index >= (int)catalog.count || catalog.count <= 1)
        return 0;
    uint32_t removed_slot = catalog.slots[index];
    Catalog next = catalog;
    for (uint32_t i = (uint32_t)index; i + 1 < next.count; ++i) {
        memcpy(next.names[i], next.names[i + 1], PROFILE_NAME_SIZE);
        next.slots[i] = next.slots[i + 1];
    }
    memset(next.names[next.count - 1], 0, PROFILE_NAME_SIZE);
    next.slots[next.count - 1] = 0;
    --next.count;
    if (next.active == (uint32_t)index) next.active = 0;
    else if (next.active > (uint32_t)index) --next.active;
    if (!write_catalog(&next)) return 0;
    update_paths();
    Catalog mirror = catalog;
    if (write_catalog(&mirror) && catalogs_both_unreference(removed_slot))
        delete_slot_files(removed_slot);
    /* Partial delete/cleanup leaves an orphan and fails closed on reuse.
     * The catalog deletion itself has already committed at this point. */
    return 1;
}
