/* v367：UI 壳的 RAM 常驻层。实现说明见 ui_shell_cache.h。
 *
 * 这里只做三件事：
 *   1. 启动加载阶段把清单里的 PNG 解出来，像素存进 decoded_page_cache；
 *   2. asset_load_png() 命中清单时，从 RAM 副本直接生成纹理；
 *   3. 记账（存了几张、多少字节、跳了几张、命中几次）。
 *
 * 解码仍然走 asset_load_png()，所以数据包（ux0:data/PVZH）覆盖、索引色 P8
 * 判定、透明像素清理、纹理账本这些既有口径全部不变 —— 本模块不另开解码器，
 * 也不改显存归属。 */
#include "ui_shell_cache.h"
#include "ui_shell_manifest.h"
#include "asset_path.h"
#include "texture_memory.h"
#include "animation/decoded_page_cache.h"
#include <stdio.h>
#include <string.h>
#ifdef PVZ_VITA_BUILD
#include <psp2/kernel/processmgr.h>
#endif

/* decoded_page_cache 的键与动画页共用一个命名空间（键长上限 160），
 * 加前缀避免和 png_sprite_cache 的页键撞车。 */
#define UI_SHELL_KEY_PREFIX "ui:"
#define UI_SHELL_KEY_MAX    160

/* 上限只是护栏：清单当前合计约 61 MiB。真正的闸门是 decoded_page_cache
 * 内部的 48 MiB 空闲 RAM 保留线 —— 那一条按真机余量走，装不完就跳过。 */
#define UI_SHELL_BUDGET_DEFAULT (96ULL * 1024ULL * 1024ULL)
#define UI_SHELL_BUDGET_MIN     (8ULL * 1024ULL * 1024ULL)

static int s_group, s_cursor, s_done, s_ready;
static int s_stored, s_skipped, s_failed, s_missing;
static int s_group_stored[UI_SHELL_GROUP_COUNT];
static unsigned long long s_bytes, s_budget, s_started_us, s_elapsed_us;
static unsigned s_restores, s_restore_misses;

static void budget_init(void) {
    s_budget = UI_SHELL_BUDGET_DEFAULT;
    FILE *cfg = fopen("ux0:data/PVZH/ui_shell_mb.txt", "rb");
    if (cfg) {
        char line[16] = {0};
        unsigned mb = 0;
        char trailing = 0;
        if (fgets(line, sizeof(line), cfg) && sscanf(line, "%u %c", &mb, &trailing) == 1) {
            unsigned long long bytes = (unsigned long long)mb * 1024ULL * 1024ULL;
            if (bytes >= UI_SHELL_BUDGET_MIN) s_budget = bytes;
        }
        fclose(cfg);
    }
}

void ui_shell_preload_begin(void) {
    s_group = 0;
    s_cursor = 0;
    s_done = 0;
    s_ready = 1;
    s_stored = s_skipped = s_failed = s_missing = 0;
    s_bytes = 0;
    s_restores = s_restore_misses = 0;
    memset(s_group_stored, 0, sizeof(s_group_stored));
#ifdef PVZ_VITA_BUILD
    s_started_us = sceKernelGetProcessTimeWide();
#else
    s_started_us = 0;
#endif
    s_elapsed_us = 0;
    budget_init();
    /* 关掉 PVZ_DECODED_PAGE_CACHE 时 CPU 层预算是 0，store 全是空桩：
     * 这时候把 119 张全解一遍是纯浪费，直接收摊（进场景走原路径）。 */
    if (!decoded_page_cache_get_budget()) s_done = 1;
}

int ui_shell_has_path(const char *path) {
    if (!path) return 0;
    int lo = 0, hi = (int)UI_SHELL_MANIFEST_COUNT - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        int cmp = strcmp(path, UI_SHELL_MANIFEST[mid].path);
        if (cmp == 0) return 1;
        if (cmp < 0) hi = mid - 1;
        else lo = mid + 1;
    }
    return 0;
}

static int ui_shell_key(const char *path, char *out, size_t capacity) {
    int n = snprintf(out, capacity, UI_SHELL_KEY_PREFIX "%s", path);
    return n > 0 && (size_t)n < capacity;
}

vita2d_texture *ui_shell_restore(const char *path) {
    if (!path || !ui_shell_has_path(path)) return NULL;
    char key[UI_SHELL_KEY_MAX];
    if (!ui_shell_key(path, key, sizeof(key))) return NULL;
    vita2d_texture *texture = decoded_page_cache_restore(key);
    if (texture) ++s_restores;
    else ++s_restore_misses;
    return texture;
}

/* 按 UI_SHELL_GROUP_ORDER 走完整个表；游标跨调用保留，所以总代价是
 * O(组数 x 条目数) 一次，不是每次调用一遍。 */
static const UiShellEntry *next_entry(void) {
    while (s_group < UI_SHELL_GROUP_COUNT) {
        const char *want = UI_SHELL_GROUP_ORDER[s_group];
        while (s_cursor < (int)UI_SHELL_MANIFEST_COUNT) {
            const UiShellEntry *entry = &UI_SHELL_MANIFEST[s_cursor++];
            if (!strcmp(entry->group, want)) return entry;
        }
        ++s_group;
        s_cursor = 0;
    }
    return NULL;
}

/* 按 entry 自己的组记账（next_entry 可能已经走到下一组，不能用 s_group）。 */
static int group_index(const char *name) {
    for (int i = 0; i < UI_SHELL_GROUP_COUNT; ++i)
        if (!strcmp(UI_SHELL_GROUP_ORDER[i], name)) return i;
    return -1;
}

static void account_stored(const UiShellEntry *entry, unsigned long long bytes) {
    ++s_stored;
    s_bytes += bytes;
    int gi = group_index(entry->group);
    if (gi >= 0) ++s_group_stored[gi];
}

int ui_shell_preload_step(void) {
    if (!s_ready) ui_shell_preload_begin();
    if (s_done) return 0;
    for (;;) {
        const UiShellEntry *entry = next_entry();
        if (!entry) {
#ifdef PVZ_VITA_BUILD
            s_elapsed_us = sceKernelGetProcessTimeWide() - s_started_us;
#endif
            s_done = 1;
            return 0;
        }

        char key[UI_SHELL_KEY_MAX];
        if (!ui_shell_key(entry->path, key, sizeof(key))) { ++s_failed; continue; }

        unsigned long long gpu_bytes = 0;
        /* 已经在 RAM 里（重启同一进程内重复 begin 也不算重复劳动）。 */
        if (decoded_page_cache_probe(key, &gpu_bytes)) { account_stored(entry, gpu_bytes); continue; }

        if (s_budget && s_bytes >= s_budget) { ++s_skipped; continue; }

        vita2d_texture *texture = asset_load_png(entry->path);
        if (!texture) { ++s_missing; continue; }
        TextureMemory memory = texture_memory_allocation(texture);
        /* store() 自己会按预算和 48 MiB 空闲保留线裁决；拒绝时 probe 不会命中。 */
        decoded_page_cache_store(key, texture, memory.total, memory.total);
        vita2d_free_texture(texture);   /* 从未提交绘制，无需 GPU fence */
        if (decoded_page_cache_probe(key, &gpu_bytes)) {
            account_stored(entry, gpu_bytes);
        } else {
            ++s_failed;
        }
        return 1;
    }
}

int ui_shell_preload_done(void) { return s_done; }
int ui_shell_preload_count(void) { return (int)UI_SHELL_MANIFEST_COUNT; }
int ui_shell_preload_stored(void) { return s_stored; }
unsigned long long ui_shell_preload_bytes(void) { return s_bytes; }
unsigned long long ui_shell_preload_elapsed_ms(void) { return s_elapsed_us / 1000ULL; }
unsigned ui_shell_preload_failed(void) { return (unsigned)s_failed; }
unsigned ui_shell_preload_skipped(void) { return (unsigned)s_skipped; }

void ui_shell_log_summary(void) {
    fprintf(stderr,
            "[v367] ui_shell total=%d stored=%d failed=%d missing=%d skipped=%d "
            "ram_bytes=%llu budget_bytes=%llu elapsed_ms=%llu\n",
            (int)UI_SHELL_MANIFEST_COUNT, s_stored, s_failed, s_missing, s_skipped,
            s_bytes, s_budget, s_elapsed_us / 1000ULL);
    /* 分组计数：预算/空闲 RAM 在哪个组断掉，一眼看得出。 */
    for (int i = 0; i < UI_SHELL_GROUP_COUNT; ++i)
        fprintf(stderr, "[v367] ui_shell group=%s stored=%d/%d\n",
                UI_SHELL_GROUP_ORDER[i], s_group_stored[i],
                UI_SHELL_GROUP_EXPECTED[i]);
    fprintf(stderr, "[v367] ui_shell restores=%u restore_misses=%u\n",
            s_restores, s_restore_misses);
}
