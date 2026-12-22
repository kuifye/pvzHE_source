/* CPU copies of immutable decoded animation pages. GPU creation stays on the
 * render thread; live textures are still owned/retired by the original cache.
 * No worker touches Vita2D or GXM. CPU keys include the gray variant suffix. */
#include "decoded_page_cache.h"
#ifdef PVZ_DECODED_PAGE_CACHE
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <psp2/kernel/processmgr.h>
#ifdef PVZ_VITA_BUILD
#include <psp2/kernel/sysmem.h>
#include <malloc.h>
#endif
#define CPU_PAGE_LIMIT 512
#define CPU_PAGE_BUCKETS 1024
#define CPU_PAGE_MAX_BUDGET (164ULL*1024*1024)
#define CPU_PAGE_DEFAULT_BUDGET (48ULL*1024*1024)
#define CPU_PAGE_FREE_RESERVE (48ULL*1024*1024)
typedef struct {char key[160];uint32_t hash;int next;unsigned width,height,stride;SceGxmTextureFormat format;unsigned char *pixels;unsigned char palette[1024];int indexed,gpu_resident;size_t bytes;unsigned long long gpu_bytes,resident_bytes,last;} CpuPage;
static CpuPage pages[CPU_PAGE_LIMIT];static int heads[CPU_PAGE_BUCKETS],initialized;
static int protected_page=-1;
static int (*page_priority)(const char *);
void decoded_page_cache_set_priority(int (*priority)(const char *)){page_priority=priority;}
static unsigned long long clock_tick,budget=CPU_PAGE_DEFAULT_BUDGET;
static DecodedPageStats stats;
static unsigned hash_key(const char *key){unsigned h=2166136261u;while(*key){h^=(unsigned char)*key++;h*=16777619u;}return h;}
static void init(void){if(initialized)return;for(unsigned i=0;i<CPU_PAGE_BUCKETS;i++)heads[i]=-1;initialized=1;}
static int find(const char *key,unsigned hash){init();for(int i=heads[hash&(CPU_PAGE_BUCKETS-1)];i>=0;i=pages[i].next)if(pages[i].hash==hash&&!strcmp(pages[i].key,key))return i;return -1;}
static void remove_page(int slot, int eviction) {
    CpuPage *page = &pages[slot];
    if (!page->pixels) return;
    int *link = &heads[page->hash & (CPU_PAGE_BUCKETS - 1)];
    while (*link >= 0 && *link != slot) link = &pages[*link].next;
    if (*link == slot) *link = page->next;
    free(page->pixels);
    stats.bytes -= page->bytes;
    page->pixels = NULL;
    if (eviction) ++stats.evictions;
}
void decoded_page_cache_drop_matching(int (*match)(const char *, const void *), const void *context) {
    for (int i = 0; i < CPU_PAGE_LIMIT; ++i) {
        if (!pages[i].pixels || !match(pages[i].key, context)) continue;
        if (protected_page == i) protected_page = -1;
        remove_page(i, 1);
    }
}

static void discard(int slot) { remove_page(slot, 1); }
static int oldest(void) {
    int slot = -1, best_priority = 4;
    for (int i = 0; i < CPU_PAGE_LIMIT; ++i) {
        const CpuPage *page = &pages[i];
        if (!page->pixels || i == protected_page) continue;
        int tier = page->gpu_resident;
        int best_tier = slot >= 0 && pages[slot].gpu_resident;
        if (tier < best_tier) continue;
        int priority = page_priority ? page_priority(page->key) : 0;
        if (slot < 0 || tier > best_tier ||
            priority < best_priority ||
            (priority == best_priority && page->last < pages[slot].last)) {
            slot = i;
            best_priority = priority;
        }
    }
    return slot;
}
void decoded_page_cache_unprotect(void){protected_page=-1;}
#ifdef PVZ_VITA_BUILD
/* The kernel count excludes reusable heap blocks. Do not drain the tier if
 * freeing a victim cannot improve the measured headroom. */
static int reserve_available(size_t extra) {
    SceKernelFreeMemorySizeInfo memory = {0};
    memory.size = sizeof(memory);
    if (sceKernelGetFreeMemorySize(&memory) < 0) return 1;
    struct mallinfo heap = mallinfo();
    unsigned long long available = (unsigned long long)memory.size_user +
        (heap.fordblks > 0 ? (unsigned long long)heap.fordblks : 0);
    while (available < CPU_PAGE_FREE_RESERVE + extra) {
        int victim = oldest();
        if (victim < 0) return 0;
        unsigned long long before = available;
        discard(victim);
        if (sceKernelGetFreeMemorySize(&memory) < 0) return 0;
        heap = mallinfo();
        available = (unsigned long long)memory.size_user +
            (heap.fordblks > 0 ? (unsigned long long)heap.fordblks : 0);
        if (available <= before) return 0;
    }
    return 1;
}
#endif

void decoded_page_cache_purge_animation(void) {
    /* Match the ui_shell_cache namespace, not the soft workset priority:
     * some animation effects have the same high priority as UI entries. */
    protected_page = -1;
    for (int i = 0; i < CPU_PAGE_LIMIT; ++i) {
        if (pages[i].pixels && strncmp(pages[i].key, "ui:", 3))
            remove_page(i, 0);
    }
#ifdef PVZ_VITA_BUILD
    if (stats.bytes) (void)reserve_available(0);
#endif
}
void decoded_page_cache_reset(void){for(int i=0;i<CPU_PAGE_LIMIT;i++)if(pages[i].pixels)free(pages[i].pixels);memset(pages,0,sizeof(pages));memset(&stats,0,sizeof(stats));initialized=0;clock_tick=0;protected_page=-1;init();}
void decoded_page_cache_budget(unsigned long long value){protected_page=-1;budget=value>CPU_PAGE_MAX_BUDGET?CPU_PAGE_MAX_BUDGET:value;while(stats.bytes>budget){int i=oldest();if(i<0)break;discard(i);}}
unsigned long long decoded_page_cache_get_budget(void){return budget;}
void decoded_page_cache_stats(DecodedPageStats *out){*out=stats;out->budget_bytes=budget;}
int decoded_page_cache_probe(const char *key,unsigned long long *gpu_bytes){if(!budget)return 0;int i=find(key,hash_key(key));if(i<0)return 0;*gpu_bytes=pages[i].gpu_bytes;pages[i].last=++clock_tick;protected_page=i;return 1;}
unsigned long long decoded_page_cache_resident_model(const char *key){int i=find(key,hash_key(key));return i<0?0:pages[i].resident_bytes;}
vita2d_texture *decoded_page_cache_restore(const char *key) {
    if (!budget) return NULL;
    int slot = find(key, hash_key(key));
    protected_page = -1;
    if (slot < 0) return NULL;

    CpuPage *page = &pages[slot];
    unsigned long long start = sceKernelGetProcessTimeWide();
    vita2d_texture *texture = vita2d_create_empty_texture_format(
        page->width, page->height, page->format);
    if (!texture) goto fail;

    unsigned char *pixels = vita2d_texture_get_datap(texture);
    if (!pixels || vita2d_texture_get_stride(texture) != page->stride) goto fail;
#ifdef PVZ_VITA_BUILD
    void *palette = page->indexed ? vita2d_texture_get_palette(texture) : NULL;
    if (page->indexed && !palette) goto fail;
    if (palette) memcpy(palette, page->palette, sizeof(page->palette));
#endif
    memcpy(pixels, page->pixels, (size_t)page->stride * page->height);
    page->last = ++clock_tick;
    ++stats.hits;
    unsigned long long elapsed = sceKernelGetProcessTimeWide() - start;
    stats.restore_us += elapsed;
    if (elapsed > stats.restore_max_us) stats.restore_max_us = elapsed;
    return texture;

fail:
    if (texture) vita2d_free_texture(texture);
    ++stats.allocation_failures;
    return NULL;
}
void decoded_page_cache_mark_resident(const char *key) {
    int slot = find(key, hash_key(key));
    if (slot < 0) return;
    /* Only retain duplicate pixels while the RAM tier still has room.
     * At high occupancy, release restored copies as on the original path. */
    if (stats.bytes > budget - budget / 4) {
        remove_page(slot, 0);
        return;
    }
    pages[slot].gpu_resident = 1;
}

void decoded_page_cache_store(const char *key,vita2d_texture *texture,unsigned long long gpu_bytes,unsigned long long resident_bytes){
 if(!budget||!texture||strlen(key)>=sizeof(pages[0].key))return;
 unsigned hash=hash_key(key);
 int existing=find(key,hash);
 if(existing>=0) {
    CpuPage *page=&pages[existing];
    page->gpu_resident=0;
    page->last=++clock_tick;
    page->resident_bytes=resident_bytes;
    ++stats.reused_stores;
    return;
 }
 unsigned long long start=sceKernelGetProcessTimeWide();unsigned width=vita2d_texture_get_width(texture),height=vita2d_texture_get_height(texture),stride=vita2d_texture_get_stride(texture);SceGxmTextureFormat format=vita2d_texture_get_format(texture);int indexed=0;
#ifdef PVZ_VITA_BUILD
 indexed=format==SCE_GXM_TEXTURE_FORMAT_P8_ABGR;
 if(!indexed&&format!=SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR)return;
#endif
 if(!width||!height||height>4096||!stride||stride>65536)return;size_t count=(size_t)stride*height,bytes=count+(indexed?1024:0);if(bytes>budget)return;
 unsigned char *source=vita2d_texture_get_datap(texture);if(!source)return;
#ifdef PVZ_VITA_BUILD
 void *palette=indexed?vita2d_texture_get_palette(texture):NULL;if(indexed&&!palette)return;
 if(!reserve_available(bytes))return;
#endif
 while(stats.bytes+bytes>budget){int victim=oldest();if(victim<0)return;discard(victim);}
 int slot=-1;for(int i=0;i<CPU_PAGE_LIMIT;i++)if(!pages[i].pixels){slot=i;break;}if(slot<0){slot=oldest();if(slot<0)return;discard(slot);}
 unsigned char *copy=malloc(count);if(!copy){++stats.allocation_failures;return;}memcpy(copy,source,count);
 CpuPage *p=&pages[slot];memset(p,0,sizeof(*p));strcpy(p->key,key);p->hash=hash;p->pixels=copy;p->bytes=bytes;p->gpu_bytes=gpu_bytes;p->resident_bytes=resident_bytes;p->width=width;p->height=height;p->stride=stride;p->format=format;p->indexed=indexed;p->last=++clock_tick;
#ifdef PVZ_VITA_BUILD
 if(indexed)memcpy(p->palette,palette,1024);
#endif
 unsigned bucket=hash&(CPU_PAGE_BUCKETS-1);p->next=heads[bucket];heads[bucket]=slot;stats.bytes+=bytes;if(stats.bytes>stats.peak_bytes)stats.peak_bytes=stats.bytes;++stats.stores;stats.store_us+=sceKernelGetProcessTimeWide()-start;
}
#endif
