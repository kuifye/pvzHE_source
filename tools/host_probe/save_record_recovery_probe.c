/* Standalone real C regression for save_record.h. Compile on a POSIX host.
 * No PSV files are touched; argv[1] is a temporary test directory. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "save_record.h"

#define PROGRESS_TEST_MAGIC 0x315250AAu
#define ZEN_TEST_MAGIC      0x315A45AAu

static void make_path(char *out, size_t cap, const char *dir, const char *name) {
 int n = snprintf(out, cap, "%s/%s", dir, name);
 assert(n > 0 && (size_t)n < cap);
}
static void overwrite_bad(const char *path) {
 FILE *f = fopen(path, "wb");
 assert(f);
 assert(fwrite("bad", 1, 3, f) == 3);
 assert(fclose(f) == 0);
}
int main(int argc, char **argv) {
 assert(argc == 2);
 char p1[256], p1bak[288], p2[256], z2[256], journal[288];
 make_path(p1, sizeof(p1), argv[1], "player01_progress_v1.dat");
 make_path(p2, sizeof(p2), argv[1], "player02_progress_v1.dat");
 make_path(z2, sizeof(z2), argv[1], "player02_zen_v1.dat");
 make_path(journal, sizeof(journal), argv[1], "player02_purchase.txn");
 assert(snprintf(p1bak, sizeof(p1bak), "%s.bak", p1) < (int)sizeof(p1bak));
 const char first[] = "FIRST", later[] = "LATER";
 char output[sizeof(first)];
 assert(save_record_write_plain(p1, PROGRESS_TEST_MAGIC, first, sizeof(first)));
 assert(save_record_write_plain(p1, PROGRESS_TEST_MAGIC, later, sizeof(later)));
 assert(save_record_read_plain(p1, PROGRESS_TEST_MAGIC, output, sizeof(output)));
 assert(!memcmp(output, later, sizeof(output)));

 /* Corrupt current: fallback must load the previous committed copy. */
 overwrite_bad(p1);
 memset(output, 0xA5, sizeof(output));
 assert(save_record_read_plain(p1, PROGRESS_TEST_MAGIC, output, sizeof(output)));
 assert(!memcmp(output, first, sizeof(output)));
 overwrite_bad(p1bak);
 memset(output, 0xA5, sizeof(output));
 assert(!save_record_read_plain(p1, PROGRESS_TEST_MAGIC, output, sizeof(output)));
 for (size_t i = 0; i < sizeof(output); i++)
  assert((unsigned char)output[i] == 0xA5);

 /* A pair's journal is authoritative after commit, even before promotion.
  * Replaying the same journal does not duplicate payment or change contents. */
 const char prog_old[] = "P-OLD", zen_old[] = "Z-OLD";
 const char prog_new[] = "P-NEW", zen_new[] = "Z-NEW";
 assert(save_record_write_pair(p2, PROGRESS_TEST_MAGIC, prog_old, sizeof(prog_old),
                               z2, ZEN_TEST_MAGIC, zen_old, sizeof(zen_old)));
 size_t bytes = sizeof(SavePair) + sizeof(prog_new) + sizeof(zen_new);
 SavePair *pair = (SavePair *)calloc(1, bytes);
 assert(pair);
 assert(strlen(p2) < sizeof(pair->path[0]));
 assert(strlen(z2) < sizeof(pair->path[1]));
 strcpy(pair->path[0], p2);
 strcpy(pair->path[1], z2);
 pair->magic[0] = PROGRESS_TEST_MAGIC;
 pair->magic[1] = ZEN_TEST_MAGIC;
 pair->bytes[0] = sizeof(prog_new);
 pair->bytes[1] = sizeof(zen_new);
 memcpy(pair + 1, prog_new, sizeof(prog_new));
 memcpy((unsigned char *)(pair + 1) + sizeof(prog_new), zen_new, sizeof(zen_new));
 assert(save_record_write_plain(journal, SAVE_PAIR_MAGIC, pair, bytes));
 free(pair);
 char pcheck[sizeof(prog_new)], zcheck[sizeof(zen_new)];
 assert(save_record_read(p2, PROGRESS_TEST_MAGIC, pcheck, sizeof(pcheck)));
 assert(save_record_read(z2, ZEN_TEST_MAGIC, zcheck, sizeof(zcheck)));
 assert(!memcmp(pcheck, prog_new, sizeof(pcheck)));
 assert(!memcmp(zcheck, zen_new, sizeof(zcheck)));
 assert(save_pair_recover(journal));
 assert(save_pair_recover(journal)); /* idempotent no-journal recovery */
 assert(save_record_read_plain(p2, PROGRESS_TEST_MAGIC, pcheck, sizeof(pcheck)));
 assert(save_record_read_plain(z2, ZEN_TEST_MAGIC, zcheck, sizeof(zcheck)));
 assert(!memcmp(pcheck, prog_new, sizeof(pcheck)));
 assert(!memcmp(zcheck, zen_new, sizeof(zcheck)));
 puts("PASS record fallback, failed-read isolation, committed pair journal and idempotent replay");
 return 0;
}
