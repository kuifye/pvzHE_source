#ifndef PVZ_TEXTURE_MEMORY_H
#define PVZ_TEXTURE_MEMORY_H
#include <vita2d.h>
typedef struct {unsigned long long total,cdram,other;int estimated;} TextureMemory;
typedef struct {unsigned long long us,max_us;unsigned calls;} TextureFactoryStats;
void texture_factory_snapshot(TextureFactoryStats *out);
unsigned long long texture_factory_begin(void);
void texture_factory_end(unsigned long long started);
typedef struct {unsigned migrations,failures,reserve_skips,direct_requests;unsigned long long cdram_reclaimed_total;} PaletteMemoryStats;
void texture_palette_stats(PaletteMemoryStats *out);
void texture_palette_factory_scope(int enter);
void texture_memory_compact_palette(vita2d_texture *texture);
TextureMemory texture_memory_allocation(const vita2d_texture *texture);
/* Advisory admission for NONESSENTIAL prewarm only. Demand pages retain
 * the allocator's normal failure/fallback path; this does not reserve RAM. */
typedef struct {
    unsigned cdram_free, user_free;
    int valid, via_user;
} TextureMemoryAdmission;
int texture_memory_can_preload(unsigned long long expected_bytes,
                               TextureMemoryAdmission *sample);
/* Unique texture identity ledger, main thread only. Estimated bytes are
 * separate from confirmed pools. RETIRING supersedes former ownership. */
enum { TEX_LEDGER_FACTORY, TEX_LEDGER_ASSET, TEX_LEDGER_GLOBAL,
       TEX_LEDGER_MENU, TEX_LEDGER_SHARED, TEX_LEDGER_ANIMATION,
       TEX_LEDGER_BOOT, TEX_LEDGER_SCENE, TEX_LEDGER_RETIRING,
       TEX_LEDGER_KIND_COUNT };
#define TEX_LEDGER_SCENE_COUNT 32
typedef struct {
    unsigned textures,estimated_count;
    unsigned long long cdram,user_gpu,estimated_bytes;
} TextureLedgerGroup;
typedef struct {
    TextureLedgerGroup total,kind[TEX_LEDGER_KIND_COUNT];
    TextureLedgerGroup scene[TEX_LEDGER_SCENE_COUNT];
    unsigned fonts,overflow,unobserved_frees;
} TextureLedgerSnapshot;
void texture_ledger_observe(const vita2d_texture *texture,int kind);
void texture_ledger_scene_scope(int scene);
void texture_ledger_scene_observe(const vita2d_texture *texture);
void texture_ledger_font_observe(const void *font);
void texture_ledger_snapshot(TextureLedgerSnapshot *out);

/* P0 diagnostic: measures whether the 256 KiB CDRAM block granularity
 * is imposed by libvita2d's get_aligned_size() or by the physical
 * allocator. Runs once at boot only when gpu_gran_probe.txt exists. */
void texture_memory_probe_granularity(void (*log_fn)(const char *, ...));
#endif
