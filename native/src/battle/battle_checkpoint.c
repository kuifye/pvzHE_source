#include "battle_achievements.h"
/* battle_checkpoint.c —— v194 生存模式断点续玩（实现）
 *
 * 文件格式（小端、定长头 + 稀疏块）：
 *   CkptHeader
 *   block_map[nblocks]          每块 1 字节：0 = 全零跳过，1 = 后面有数据
 *   非零块的原始字节（按块序，末块按 sizeof(Game) 截断）
 * checksum 覆盖 header 到 checksum 之前的字节 + block_map + 所有块数据。
 * 写档走 .tmp + rename，中途断电最多丢这一次，旧档仍完整。
 *
 * 跨平台说明：只用 stdio/stdlib/string，不碰 vita2d / sceIo。路径由
 * profile_path(0) 派生，天然跟着当前玩家档案走（多档案互不串档）。
 */
#include "battle_checkpoint.h"

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <errno.h>

#include "battle_internal.h"  /* Game g / ST_PLAY / MAX_SEED_CARDS / g_level */
#include "battle.h"           /* battle_set_seeds */
#include "profile.h"
#include "battle_level_override.h"  /* v212：断点存档读波数走统一入口（轻量头，不拉 565KB 生存表） */

/* 这两个函数定义在别处；这里只做前向声明，避免 include battle_wave.h /
 * app.h 把 565KB 生存关表再实例化一份到本编译单元。 */
int battle_survival_active_for(const TowerDefenseLevelConfig *lv);
TowerDefenseLevelConfig *battle_survival_level(void);
/* battle_seed_cards 由上面的 battle.h 提供，这里不再重复声明。 */

#define CKPT_MAGIC     0x314B4353u  /* "SCK1" */
#define CKPT_VERSION   9u /* Plant now records local frost exposure. */
#define CKPT_BLOCK     4096u
#define CKPT_NAME      32
/* Any tombstone file, even a partial one, blocks recovery until clear finishes.
 * Deletion must be marked before primary/backup images are removed. */
#define CKPT_SEEDS     MAX_SEED_CARDS
#define FNV_SEED       2166136261u

typedef struct {
	uint32_t magic;
	uint32_t version;
	uint32_t game_size;      /* sizeof(Game)：布局变了旧档直接作废 */
	uint32_t nblocks;
	uint32_t stored_blocks;
	uint32_t checksum;
	int      level_index;
	char     level_name[CKPT_NAME];
	int      wave_idx;
	int      wave_total;
	int      loop;
	int      mid_wave;
	int      at_pick;
	int      sun;
	int      seed_count;
	int      seeds[CKPT_SEEDS];
	BattleSurvivalState surv;
} CkptHeader;

static int   s_index = -1;              /* 当前正在打的生存关下标，<0 = 未启用 */
static int   s_last_loop = -1;
static int   s_last_wave = -1;
static int   s_seeds[CKPT_SEEDS];       /* 最近一次写/读档的卡组，供 app.picked 回填 */
static int   s_seed_count;
static int   s_checkpoint_verified; /* Last load/save completed and passed checksum validation. */
static int   s_last_attempt_loop = -1;
static int   s_last_attempt_wave = -1;
static unsigned s_failed_retry_frames;
#define CKPT_RETRY_FRAME_INTERVAL 120u /* Only attempts on eligible cleared-wave frames. */

static uint32_t ck_hash(uint32_t h, const void *p, size_t n) {
	const unsigned char *b = (const unsigned char *)p;
	for (size_t i = 0; i < n; ++i) { h ^= b[i]; h *= 16777619u; }
	return h;
}

static int ck_block_nonzero(const unsigned char *raw, size_t off, size_t len) {
	for (size_t i = 0; i < len; ++i) if (raw[off + i]) return 1;
	return 0;
}

static uint32_t ck_nblocks(void) {
	return (uint32_t)((sizeof(Game) + CKPT_BLOCK - 1) / CKPT_BLOCK);
}

/* ---------- 元数据 ---------- */
static void ck_fill_header(CkptHeader *h, int mid_wave, uint32_t stored) {
	BattleSurvivalState st;
	const int *cards;
	int n = 0;
	const TowerDefenseLevelConfig *lv;
	memset(h, 0, sizeof(*h));
	h->magic = CKPT_MAGIC;
	h->version = CKPT_VERSION;
	h->game_size = (uint32_t)sizeof(Game);
	h->nblocks = ck_nblocks();
	h->stored_blocks = stored;
	h->level_index = s_index;
	lv = battle_survival_level();
	if (lv && lv->name) {
		snprintf(h->level_name, sizeof(h->level_name), "%s", lv->name);
		h->wave_total = (int)level_wave_manager(lv)->waveCount;
	}
	h->wave_idx = g.wave_idx;
	h->mid_wave = mid_wave ? 1 : 0;
	h->sun = (int)g.sun;
	battle_survival_state_get(&st);
	h->loop = st.loop;
	h->at_pick = (st.stage == SURV_ST_AWAIT_PICK) ? 1 : 0;
	h->surv = st;
	cards = battle_seed_cards(&n);
	if (!cards || n < 0) n = 0;
	if (n > CKPT_SEEDS) n = CKPT_SEEDS;
	h->seed_count = n;
	for (int i = 0; i < n; ++i) h->seeds[i] = cards[i];
	/* 记住本局卡组，恢复后 app.picked 可以回填续战选卡界面。 */
	memcpy(s_seeds, h->seeds, sizeof(s_seeds));
	s_seed_count = n;
}

/* V4/V5 used a legacy checksum covering only header bytes preceding
 * checksum. V6 includes the remaining metadata (level, seeds, wave state)
 * without changing the serialized CkptHeader layout. */
static uint32_t ck_header_hash(const CkptHeader *h) {
 uint32_t sum = ck_hash(FNV_SEED, h, offsetof(CkptHeader, checksum));
 if (h->version >= 6u) {
  size_t off = offsetof(CkptHeader, checksum) + sizeof(h->checksum);
  sum = ck_hash(sum, (const unsigned char *)h + off, sizeof(*h) - off);
 }
 return sum;
}

static int ck_header_valid(const CkptHeader *h, int level_index) {
 if (h->magic != CKPT_MAGIC || h->version != CKPT_VERSION) return 0;
 /* Never reinterpret a different raw Game layout. */
 if (h->game_size != (uint32_t)sizeof(Game)) return 0;
 if (h->nblocks != ck_nblocks() || h->stored_blocks > h->nblocks) return 0;
 if (h->level_index != level_index || level_index < 0) return 0;
 if (!memchr(h->level_name, 0, CKPT_NAME)) return 0;
 if (h->seed_count < 0 || h->seed_count > CKPT_SEEDS ||
     h->wave_idx < 0 || h->wave_total < 0 || h->loop < 0 ||
     (h->mid_wave != 0 && h->mid_wave != 1) ||
     (h->at_pick != 0 && h->at_pick != 1)) return 0;
 if (h->surv.loop < 0 || h->surv.stage < SURV_ST_FIRST ||
     h->surv.stage > SURV_ST_SECOND) return 0;
 return 1;
}

/* Check complete sparse data, block count, checksum and EOF before exposing
 * either the resume menu or a live Game image. A query streams 4 KiB pages;
 * a load uses a zeroed private snapshot and commits only after verification. */
static int ck_read_verified(const char *path, int level_index,
                            CkptHeader *out, unsigned char **snapshot) {
 if (snapshot) *snapshot = NULL;
 FILE *f = fopen(path, "rb");
 if (!f) return 0;
 CkptHeader h;
 unsigned char *map = NULL, *bytes = NULL;
 unsigned char scratch[CKPT_BLOCK];
 uint32_t sum = 0, stored = 0;
 int ok = 0;
 if (fread(&h, sizeof(h), 1, f) != 1 || !ck_header_valid(&h, level_index))
  goto done;
 map = (unsigned char *)malloc(h.nblocks ? h.nblocks : 1);
 if (!map || fread(map, 1, h.nblocks, f) != h.nblocks) goto done;
 if (snapshot) {
  bytes = (unsigned char *)calloc(sizeof(Game) ? sizeof(Game) : 1, 1);
  if (!bytes) goto done;
 }
 sum = ck_header_hash(&h);
 sum = ck_hash(sum, map, h.nblocks);
 for (uint32_t b = 0; b < h.nblocks; ++b) {
  size_t off = (size_t)b * CKPT_BLOCK;
  size_t len = sizeof(Game) - off;
  if (len > CKPT_BLOCK) len = CKPT_BLOCK;
  if (map[b] != 0 && map[b] != 1) goto done;
  if (!map[b]) continue;
  unsigned char *dst = bytes ? bytes + off : scratch;
  if (fread(dst, 1, len, f) != len) goto done;
  sum = ck_hash(sum, dst, len);
  ++stored;
 }
 if (stored != h.stored_blocks || sum != h.checksum ||
     fgetc(f) != EOF || ferror(f)) goto done;
 if (out) *out = h;
 if (snapshot) { *snapshot = bytes; bytes = NULL; }
 ok = 1;
done:
 if (fclose(f) != 0) ok = 0;
 if (!ok && snapshot) { free(*snapshot); *snapshot = NULL; }
 free(map);
 free(bytes);
 return ok;
}

/* A tombstone separates the logical deletion commit from physical cleanup.
 * Recovery refuses BOTH primary and backup whenever this name exists.
 * There is still no proven fsync-backed power-loss durability on Vita. */
static int ck_tombstone_status(void) {
 char path[256];
 if (!profile_checkpoint_path(path, sizeof(path), PROFILE_CHECKPOINT_DELETED)) return -1;
 FILE *f = fopen(path, "rb");
 if (f) { fclose(f); return 1; }
 return errno == ENOENT ? 0 : -1;
}
static int ck_tombstone_create(void) {
 int status = ck_tombstone_status();
 if (status > 0) return 1;
 if (status < 0) return 0;
 char marker[256], tmp[256];
 if (!profile_checkpoint_path(marker, sizeof(marker), PROFILE_CHECKPOINT_DELETED) ||
     !profile_checkpoint_path(tmp, sizeof(tmp), PROFILE_CHECKPOINT_DELETE_TEMP)) return 0;
 FILE *f = fopen(tmp, "wb");
 if (!f) return 0;
 static const uint32_t token = 0x4D504B43u; /* CKPM: logical delete pending */
 int ok = fwrite(&token, sizeof(token), 1, f) == 1 && fflush(f) == 0;
 if (fclose(f) != 0) ok = 0;
 if (!ok) return 0;
 return rename(tmp, marker) == 0;
}

/* A malformed primary must never suppress a complete older backup. */
static int ck_read_available(int level_index, CkptHeader *out,
                             unsigned char **snapshot) {
 /* Never revive a deleted checkpoint through a stale .bak after power loss
  * between logical deletion and physical file cleanup. */
 if (ck_tombstone_status() != 0) return 0;
 char path[256], backup[288];
 if (!profile_checkpoint_path(path, sizeof(path), PROFILE_CHECKPOINT_PRIMARY)) return 0;
 if (ck_read_verified(path, level_index, out, snapshot)) return 1;
 return profile_checkpoint_path(backup, sizeof(backup), PROFILE_CHECKPOINT_BACKUP) &&
        ck_read_verified(backup, level_index, out, snapshot);
}

/* ---------- 写档 ---------- */
int battle_checkpoint_save(int mid_wave) {
 char path[256], tmp[256], backup[288];
 CkptHeader h;
 uint32_t nb = ck_nblocks();
 unsigned char *map = NULL;
 const unsigned char *raw = (const unsigned char *)&g;
 uint32_t sum;
 FILE *f;
 int ok = 0, had_primary = 0;
 s_checkpoint_verified = 0;
 if (s_index < 0 || !battle_survival_active_for(g_level) ||
     g.state != ST_PLAY) return 0;

 map = (unsigned char *)calloc(nb ? nb : 1, 1);
 if (!map) return 0;
 uint32_t stored = 0;
 for (uint32_t b = 0; b < nb; ++b) {
  size_t off = (size_t)b * CKPT_BLOCK;
  size_t len = sizeof(Game) - off;
  if (len > CKPT_BLOCK) len = CKPT_BLOCK;
  if (ck_block_nonzero(raw, off, len)) { map[b] = 1; ++stored; }
 }
 ck_fill_header(&h, mid_wave, stored);
 sum = ck_header_hash(&h);
 sum = ck_hash(sum, map, nb);
 for (uint32_t b = 0; b < nb; ++b) {
  size_t off = (size_t)b * CKPT_BLOCK;
  size_t len = sizeof(Game) - off;
  if (len > CKPT_BLOCK) len = CKPT_BLOCK;
  if (map[b]) sum = ck_hash(sum, raw + off, len);
 }
 h.checksum = sum;

 if (!profile_checkpoint_path(path, sizeof(path), PROFILE_CHECKPOINT_PRIMARY) ||
     !profile_checkpoint_path(backup, sizeof(backup), PROFILE_CHECKPOINT_BACKUP) ||
     !profile_checkpoint_path(tmp, sizeof(tmp), PROFILE_CHECKPOINT_TEMP)) {
  free(map);
  return 0;
 }
 f = fopen(tmp, "wb");
 if (!f) goto done;
 ok = fwrite(&h, sizeof(h), 1, f) == 1 &&
      fwrite(map, 1, nb, f) == nb;
 for (uint32_t b = 0; ok && b < nb; ++b) {
  size_t off = (size_t)b * CKPT_BLOCK;
  size_t len = sizeof(Game) - off;
  if (len > CKPT_BLOCK) len = CKPT_BLOCK;
  if (map[b]) ok = fwrite(raw + off, 1, len, f) == len;
 }
 if (ok) ok = fflush(f) == 0;
 if (fclose(f) != 0) ok = 0;
 if (!ok || !ck_read_verified(tmp, s_index, NULL, NULL)) {
  ok = 0;
  goto done;
 }

 /* Keep the previously committed image until the new .tmp is fully verified.
  * If promotion fails, readers still accept the .bak copy. */
 had_primary = ck_read_verified(path, s_index, NULL, NULL);
 if (had_primary) {
  if (remove(backup) != 0 && errno != ENOENT) { ok = 0; goto done; }
  if (rename(path, backup) != 0) { ok = 0; goto done; }
 } else if (remove(path) != 0 && errno != ENOENT) {
  ok = 0;
  goto done;
 }
 if (rename(tmp, path) != 0) {
  if (had_primary) (void)rename(backup, path);
  ok = 0;
  goto done;
 }
 ok = 1;
done:
 if (!ok) (void)remove(tmp);
 free(map);
 s_checkpoint_verified = ok;
 return ok;
}

/* ---------- 读档 ---------- */
int battle_checkpoint_query(int level_index, BattleCheckpointInfo *out) {
 CkptHeader h;
 if (level_index < 0 || !ck_read_available(level_index, &h, NULL)) return 0;
 /* Do not compare against battle_survival_level()->name in mode menus:
  * it may still describe the previously played survival level. */
 if (out) {
  out->wave_idx = h.wave_idx;
  out->wave_total = h.wave_total;
  out->loop = h.loop;
  out->mid_wave = h.mid_wave;
  out->at_pick = h.at_pick;
  out->sun = h.sun;
 }
 return 1;
}

int battle_checkpoint_load(int level_index) {
 CkptHeader h;
 unsigned char *bytes = NULL;
 const TowerDefenseLevelConfig *lv;
 s_checkpoint_verified = 0;
 if (!ck_read_available(level_index, &h, &bytes)) return 0;
 /* The live battle config is meaningful only after survival_begin(). */
 lv = battle_survival_level();
 if (lv && lv->name && h.level_name[0] &&
     strncmp(h.level_name, lv->name, CKPT_NAME - 1) != 0) {
  free(bytes);
  return 0;
 }
 /* Validation above is entirely private. Only now change live game state. */
 battle_set_seeds(h.seeds, h.seed_count);
 memcpy(&g, bytes, sizeof(Game));
 free(bytes);
 achievements_battle_invalidate();
 for (int i = 0; i < ZOMBIE_COUNT; ++i) g.zombies[i].dizziness_t = 0.0f;
 battle_survival_state_set(&h.surv);
 memcpy(s_seeds, h.seeds, sizeof(s_seeds));
 s_seed_count = h.seed_count;
 s_index = level_index;
 s_last_loop = -1;
 s_last_wave = -1;
 s_last_attempt_loop = -1;
 s_last_attempt_wave = -1;
 s_failed_retry_frames = 0;
 s_checkpoint_verified = 1;
 return 1;
}

/* ---------- 生命周期 ---------- */
int battle_checkpoint_clear(void) {
 char path[256], tmp[256], backup[288], marker[256], mark_tmp[256];
 if (!profile_checkpoint_path(tmp, sizeof(tmp), PROFILE_CHECKPOINT_TEMP) ||
     !profile_checkpoint_path(path, sizeof(path), PROFILE_CHECKPOINT_PRIMARY) ||
     !profile_checkpoint_path(backup, sizeof(backup), PROFILE_CHECKPOINT_BACKUP) ||
     !profile_checkpoint_path(marker, sizeof(marker), PROFILE_CHECKPOINT_DELETED) ||
     !profile_checkpoint_path(mark_tmp, sizeof(mark_tmp), PROFILE_CHECKPOINT_DELETE_TEMP)) return 0;
 /* Commit the logical invalidation first. A crash after this point cannot
  * make an old .bak reappear as a valid resume option in normal recovery. */
 if (!ck_tombstone_create()) return 0;
 int ok = 1;
 if (remove(tmp) != 0 && errno != ENOENT) ok = 0;
 if (remove(path) != 0 && errno != ENOENT) ok = 0;
 if (remove(backup) != 0 && errno != ENOENT) ok = 0;
 if (remove(mark_tmp) != 0 && errno != ENOENT) ok = 0;
 /* If any physical deletion failed, leave the tombstone installed. */
 if (ok && remove(marker) != 0 && errno != ENOENT) ok = 0;
 s_checkpoint_verified = 0;
 return ok;
}

void battle_checkpoint_begin(int level_index) {
 s_index = level_index;
 s_last_loop = -1;
 s_last_wave = -1;
 s_last_attempt_loop = -1;
 s_last_attempt_wave = -1;
 s_failed_retry_frames = 0;
 s_checkpoint_verified = 0;
 s_seed_count = 0;
}

void battle_checkpoint_mark_saved(void) {
 /* Called after restore and after round-end save. Do not mark a failed
  * round-end write as committed: the old code did so unconditionally. */
 if (!s_checkpoint_verified) return;
 BattleSurvivalState st;
 battle_survival_state_get(&st);
 s_last_loop = st.loop;
 s_last_wave = g.wave_idx;
 s_last_attempt_loop = st.loop;
 s_last_attempt_wave = g.wave_idx;
 s_failed_retry_frames = 0;
}

void battle_checkpoint_tick(void) {
 BattleSurvivalState st;
 if (s_index < 0 || g.state != ST_PLAY) return;
 if (g.zombie_alive_count != 0 || g.wave_idx <= 0) return;
 battle_survival_state_get(&st);
 if (st.stage == SURV_ST_AWAIT_PICK) return;
 if (st.loop == s_last_loop && g.wave_idx == s_last_wave) return;
 /* Failed writes can retry, but not every frame: snapshot hashing and disk
  * IO may take several milliseconds on PS Vita. This counts eligible frames,
  * not wall-clock seconds, and never re-submits a successful checkpoint. */
 if (st.loop == s_last_attempt_loop && g.wave_idx == s_last_attempt_wave) {
  if (++s_failed_retry_frames < CKPT_RETRY_FRAME_INTERVAL) return;
 } else {
  s_last_attempt_loop = st.loop;
  s_last_attempt_wave = g.wave_idx;
 }
 s_failed_retry_frames = 0;
 if (battle_checkpoint_save(0)) {
  s_last_loop = st.loop;
  s_last_wave = g.wave_idx;
 }
}

const int *battle_checkpoint_seeds(int *count) {
	if (count) *count = s_seed_count;
	return s_seeds;
}

int battle_checkpoint_index(void) { return s_index; }
