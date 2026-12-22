#include "asset_path.h"
#include "sprite_draw_stats.h"
#include "../rendering/asset_diagnostics.h"
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <stdint.h>
#include <psp2/kernel/processmgr.h>
#include "png_sprite_cache.h"
#include "animation_data_path.h"
#include "sprite_pack.h"
#include <stdlib.h>
#include "texture_retire.h"
#include "../rendering/sprite_desaturate.h"
#include "../rendering/sprite_hue.h"
#include "../rendering/indexed_png.h"
#include "../rendering/png_cpu_decode.h"
#include "../rendering/png_decode_worker.h"
#include "png_warm_budget.h"
#include "decoded_page_cache.h"
#include "../rendering/texture_memory.h"
/* v135：同一份源 PNG 的「运行时降饱和」变体。
 * 缓存键加一个真实路径里不会出现的后缀，让灰页与彩页各自持有独立的
 * vita2d_texture；加载完成后由 sprite_desaturate_texture() 原地滤镜处理。
 * 于是灰页和彩页共用同一套 LRU / 页缓存预算 / prepare() 时间预算，
 * 不需要新增纹理对象、不需要额外 PNG、也不绕过任何内存统计。 */
#define PNG_DESAT_SUFFIX "@gray"
#define PNG_DESAT_SUFFIX_LEN 5
/* v316：色相变体。与灰版同一套机制 —— 同一个源 PNG 挂不同后缀就是另一页
 * 独立的 vita2d_texture，解码完首次绘制前原地做一次 HSV 色相旋转。
 * 目前只有「辣椒小喷菇」用（小喷菇品红相 +50° = 辣椒红），所以角度写死；
 * 以后要别的角度，再加一条后缀即可，调用方只需在 catalog 的路径后带上
 * 这个后缀，其余全链路不用改。 */
#define PNG_HUE_SUFFIX "@hue50"
#define PNG_HUE_SUFFIX_LEN 6

static void page_key(char *out, size_t n, const char *base, int desaturate) {
    if(!n)return;
    size_t length=strlen(base),copy=length<n-1?length:n-1;
    memcpy(out,base,copy);
    if(desaturate&&copy==length){size_t suffix=n-1-copy;if(suffix>PNG_DESAT_SUFFIX_LEN)suffix=PNG_DESAT_SUFFIX_LEN;memcpy(out+copy,PNG_DESAT_SUFFIX,suffix);copy+=suffix;}
    out[copy]=0;
}
/* 从缓存键剥掉变体后缀，得到真正要 fopen 的相对路径。
 * 返回值是变体位掩码：0 = 普通键；1 = 灰版（@gray）；2 = 色相版（@hue50）；
 * 3 = 两种都挂（灰卡画色相变体时会出现，见下）。
 *
 * v316：后缀可以**叠加**。画灰卡时 plant_sprite 会把 gray=1 传下去，
 * page_key() 在已有 `@hue50` 的键尾再加 `@gray`，得到
 * `.../Idle.png@hue50@gray` —— 只认单个后缀的旧写法会把它当成普通键，
 * 于是 fopen 一个不存在的文件名，灰卡整帧消失。这里循环剥到没有为止。 */
static int key_variant(const char *key, char *buf, size_t n) {
    static const struct { const char *suffix; size_t len; int variant; } kSuffixes[] = {
        { PNG_DESAT_SUFFIX, PNG_DESAT_SUFFIX_LEN, 1 },
        { PNG_HUE_SUFFIX,   PNG_HUE_SUFFIX_LEN,   2 },
    };
    size_t len = strlen(key);
    int variant = 0;
    for (;;) {
        int hit = 0;
        for (unsigned i = 0; i < sizeof(kSuffixes) / sizeof(kSuffixes[0]); ++i) {
            size_t sl = kSuffixes[i].len;
            /* v346：必须是 strncmp 而不是 strcmp。剥掉一层后剩余末尾还有别的后缀，
             * 例如 `...@hue50@gray` 剥走 `@gray` 之后，key + len - sl 指向
             * `@hue50@gray`，strcmp 与 `@hue50` 比较必然不等 —— 循环只剥一层，
             * 文件名里留着 @hue50 去 fopen，灰卡整帧消失。只比尾部 sl 个字符即可。 */
            if (len <= sl || strncmp(key + len - sl, kSuffixes[i].suffix, sl)) continue;
            len -= sl;
            variant |= kSuffixes[i].variant;
            hit = 1;
            break;
        }
        if (!hit) break;
    }
    if (!variant) return 0;
    if (len >= n) return 0;
    memcpy(buf, key, len);
    buf[len] = 0;
    return variant;
}
/* Shared LRU budget; an absent file is cached to avoid retrying each frame. */
/* Confirmed absence has its own bounded metadata table; GPU slots stay 512. */
#define PNG_SPRITE_CACHE_LIMIT 512
#ifndef PNG_SPRITE_BUDGET_BYTES
/* Legacy/default model for standalone tests. The app selects 96 MiB GPU-
 * mapped pages + 64 MiB decoded backing at a cold startup boundary; the
 * benchmark holds GPU-mapped pages at 96 MiB and compares 48/64 MiB backing.
 * This budget includes CDRAM AND GPU-visible USER allocations. */
#define PNG_SPRITE_BUDGET_BYTES (64ULL * 1024 * 1024)
#endif
static unsigned long long g_budget_bytes=PNG_SPRITE_BUDGET_BYTES;

/* P0.5 replay trace: one CSV line per residency transition so the real
 * allocation sequence of a scene can be replayed offline through both the
 * shipping allocator and a candidate arena. Off by default; only the PC
 * perf harness defines PVZ_PERF_ALLOC_TRACE. Columns: op,bytes,resident,key
 * where op is I (became resident) or O (left residency). */
#if defined(PVZ_PERF_ALLOC_TRACE)
static FILE *g_alloc_trace;
static unsigned g_alloc_trace_pending;
static void alloc_trace_close(void){ if(g_alloc_trace){ fflush(g_alloc_trace); fclose(g_alloc_trace); g_alloc_trace=NULL; } }
static void alloc_trace_emit(char op,const char *key,unsigned long long bytes,unsigned long long raw,unsigned long long resident){
    if(!g_alloc_trace){ g_alloc_trace=fopen("alloc_trace.csv","wb"); if(!g_alloc_trace)return; atexit(alloc_trace_close); }
    fprintf(g_alloc_trace,"%c,%llu,%llu,%llu,%s\n",op,bytes,raw,resident,key?key:"");
    if((++g_alloc_trace_pending&0xFFu)==0)fflush(g_alloc_trace);
}
#else
#define alloc_trace_emit(op,key,bytes,raw,resident) ((void)0)
#endif
typedef struct {
	char   key[160];
	vita2d_texture *tex;   /* NULL 且 valid=1 表示「确认不存在」，避免每帧重试加载 */
	int    frames;
	uint64_t last;         /* LRU 时间戳，避免长时间运行时有符号溢出 */
	int    valid;
    unsigned long long bytes,recreate_bytes,cdram_bytes,other_gpu_bytes;
    uint32_t hash;
    int hash_next;
    int texture_next;
    unsigned draw_epoch;
    int draw_seen;
} ZCache;

#define PNG_HASH_BUCKETS 512
static ZCache g_cache[PNG_SPRITE_CACHE_LIMIT];
static int g_hash_heads[PNG_HASH_BUCKETS];
static int g_texture_heads[PNG_HASH_BUCKETS];
static unsigned texture_bucket(const vita2d_texture *tex){
    return (unsigned)(((uintptr_t)tex>>4)%PNG_HASH_BUCKETS);
}
static uint32_t key_hash(const char *key) {
    uint32_t hash=2166136261u;
    while(*key) { hash^=(unsigned char)*key++; hash*=16777619u; }
    return hash;
}
static uint64_t g_seq = 0;
static PngSpriteCacheStats g_metrics;
/* Missing optional layers are metadata, not GPU pages. Keep their bounded
 * negative cache separate so candidate probes cannot evict live animation. */
#define PNG_NEGATIVE_LIMIT 1024
typedef struct {char key[160];uint32_t hash;int next;uint64_t last;int valid;} NegativePage;
static NegativePage negative_pages[PNG_NEGATIVE_LIMIT];
static int negative_heads[PNG_HASH_BUCKETS],negative_initialized;
static void negative_reset(void){memset(negative_pages,0,sizeof(negative_pages));for(unsigned i=0;i<PNG_HASH_BUCKETS;i++)negative_heads[i]=-1;negative_initialized=1;}
static int negative_find(const char *key,uint32_t hash){if(!negative_initialized)return -1;for(int i=negative_heads[hash%PNG_HASH_BUCKETS];i>=0;i=negative_pages[i].next)if(negative_pages[i].hash==hash&&!strcmp(negative_pages[i].key,key))return i;return -1;}
static void negative_add(const char *key){
 if(strlen(key)>=sizeof(negative_pages[0].key))return;uint32_t hash=key_hash(key);if(negative_find(key,hash)>=0)return;int slot=-1;
 for(int i=0;i<PNG_NEGATIVE_LIMIT;i++)if(!negative_pages[i].valid){slot=i;break;}
 if(slot<0){slot=0;for(int i=1;i<PNG_NEGATIVE_LIMIT;i++)if(negative_pages[i].last<negative_pages[slot].last)slot=i;int *link=&negative_heads[negative_pages[slot].hash%PNG_HASH_BUCKETS];while(*link>=0&&*link!=slot)link=&negative_pages[*link].next;if(*link==slot)*link=negative_pages[slot].next;}
 NegativePage *p=&negative_pages[slot];strcpy(p->key,key);p->hash=hash;p->last=++g_seq;p->valid=1;unsigned bucket=hash%PNG_HASH_BUCKETS;p->next=negative_heads[bucket];negative_heads[bucket]=slot;
}

/* v156：请求由绘制期发现、在下一帧绘制前按**时间预算**批量解码。
 * 旧实现每帧只解 1 张，且把「上一帧未处理」的请求整体丢弃：300 只僵尸
 * 同屏时请求还没等到解码就被清掉，动画只能长期回放旧状态。
 * 现在请求常驻队列直到被处理（或老化），队列 1024；解码按 5ms 时间
 * 预算（不按固定张数，单页解码耗时随尺寸差 10 倍以上）。 */
#define PNG_REQUEST_LIMIT 1024
#ifndef PNG_PREPARE_BUDGET_US
#define PNG_PREPARE_BUDGET_US 5000ULL   /* PSV Cortex-A9 实测标定，可编译期覆盖 */
#endif
#define PNG_REQUEST_MAX_AGE 90u        /* 连续 90 帧未被重新请求即老化丢弃 */
typedef struct {
    char key[160];
    uint32_t hash;      /* 去重先比哈希，避免 1024 项线性 strcmp */
    unsigned born, seen;
    int frames, urgent, prefetch, hash_next;
} PngRequest;
static PngRequest g_requests[PNG_REQUEST_LIMIT];
static unsigned g_request_count;
#define PNG_REQUEST_BUCKETS 512
static int g_request_heads[PNG_REQUEST_BUCKETS];
static void request_index_reset(void){
    for(unsigned i=0;i<PNG_REQUEST_BUCKETS;++i)g_request_heads[i]=-1;
}
static int request_find(const char *key,uint32_t hash){
    for(int i=g_request_heads[hash%PNG_REQUEST_BUCKETS];i>=0;i=g_requests[i].hash_next)
        if(g_requests[i].hash==hash && !strcmp(g_requests[i].key,key))return i;
    return -1;
}
static void request_unlink(unsigned index){
    int *link=&g_request_heads[g_requests[index].hash%PNG_REQUEST_BUCKETS];
    while(*link>=0 && (unsigned)*link!=index)link=&g_requests[*link].hash_next;
    if(*link>=0)*link=g_requests[index].hash_next;
}
static void request_link(unsigned index){
    unsigned bucket=g_requests[index].hash%PNG_REQUEST_BUCKETS;
    g_requests[index].hash_next=g_request_heads[bucket];g_request_heads[bucket]=(int)index;
}
static int g_preparing;
static int g_drawing;
static int g_prefetching;static unsigned g_prefetch_issued;
static unsigned g_epoch;
#if PVZ_PERF_STATS
#define CACHE_STAT(expr) do{expr;}while(0)
static struct {char key[160];unsigned epoch;int valid;} recently_evicted[64];
static unsigned recent_cursor;
#else
#define CACHE_STAT(expr) ((void)0)
#endif

#define PNG_RETRY_LIMIT 64
#define PNG_RETRY_DELAY 30u
typedef struct { char key[160]; uint32_t hash; unsigned retry_epoch; int valid,speculative; } PngRetry;
static PngRetry g_retries[PNG_RETRY_LIMIT];
static unsigned g_retry_cursor;
static int retry_waiting(const char *key) {
    uint32_t hash=key_hash(key);
    for(unsigned i=0;i<PNG_RETRY_LIMIT;i++)
        if(g_retries[i].valid && g_retries[i].hash==hash && !strcmp(g_retries[i].key,key)) {
            if(g_retries[i].speculative&&!g_prefetching){g_retries[i].valid=0;return 0;}
            if((int32_t)(g_epoch-g_retries[i].retry_epoch)<0) return 1;
            g_retries[i].valid=0; return 0;
        }
    return 0;
}
static void defer_retry(const char *key) {
    uint32_t hash=key_hash(key);
    for(unsigned i=0;i<PNG_RETRY_LIMIT;i++)
        if(g_retries[i].valid && g_retries[i].hash==hash && !strcmp(g_retries[i].key,key)) {
            g_retries[i].retry_epoch=g_epoch+PNG_RETRY_DELAY;g_retries[i].speculative=g_prefetching; return;
        }
    PngRetry *r=&g_retries[g_retry_cursor++ % PNG_RETRY_LIMIT];
    snprintf(r->key,sizeof(r->key),"%s",key);
    r->hash=hash;
    r->retry_epoch=g_epoch+PNG_RETRY_DELAY; r->valid=1;r->speculative=g_prefetching;
}

static void ws_cache_reset(void);
static void page_format_reset(void);
static int ws_priority(const char *key);
static int g_initialized,g_shutting_down;
void png_sprite_cache_init(void) {
    ws_cache_reset();
    if(g_initialized)png_sprite_cache_shutdown();
    g_initialized=1;
    decoded_page_cache_set_priority(ws_priority);
    decoded_page_cache_reset();
    sprite_pack_reset();
#if PVZ_PERF_STATS
    memset(recently_evicted,0,sizeof(recently_evicted));recent_cursor=0;
#endif
    memset(g_cache, 0, sizeof(g_cache));
    for (int i=0;i<PNG_HASH_BUCKETS;i++) g_hash_heads[i]=-1;
    g_seq = 0;negative_reset();page_format_reset();
    g_request_count = 0;request_index_reset();
    g_preparing = 0;
    g_drawing = 0;g_prefetching=0;g_prefetch_issued=0;
    for(unsigned i=0;i<PNG_HASH_BUCKETS;i++)g_texture_heads[i]=-1;
    g_epoch = 1;
    g_retry_cursor=0;
    memset(g_retries,0,sizeof(g_retries));
    memset(&g_metrics, 0, sizeof(g_metrics));
    /* Started last: it needs the pack index open and the cache counters
     * cleared. Restarting after a shutdown simply reopens its handle. */
    png_decode_worker_start();
}
unsigned png_sprite_cache_pending_requests(void) { return g_request_count; }
void png_sprite_cache_clear_requests(void){g_request_count=0;request_index_reset();}
void png_sprite_cache_stats(unsigned *loads, unsigned *failures) {
    if (loads) *loads = g_metrics.loads;
    if (failures) *failures = g_metrics.failures;
}
void png_sprite_cache_metrics(PngSpriteCacheStats *out) {
    if (out) *out = g_metrics;
}
void png_sprite_cache_note_atomic_wait(int overlay_pending) {
    CACHE_STAT(++g_metrics.atomic_pose_waits;
               if (overlay_pending) ++g_metrics.atomic_overlay_waits);
#if !PVZ_PERF_STATS
    (void)overlay_pending;
#endif
}
void png_sprite_cache_note_atomic_replay(void) {
    CACHE_STAT(++g_metrics.atomic_pose_replays);
}

/* Only confirmed absent files are cached as negative entries. Decode and I/O
 * failures remain retryable; all actual loading occurs during prepare. */
static vita2d_texture *lookup_impl(const char *rel, int *known) {
    uint32_t hash=key_hash(rel);
    for (int i=g_hash_heads[hash % PNG_HASH_BUCKETS];i>=0;i=g_cache[i].hash_next) {
        CACHE_STAT(++g_metrics.lookup_steps);
        if (g_cache[i].hash==hash && !strcmp(g_cache[i].key,rel)) {
            g_cache[i].last=++g_seq;
            CACHE_STAT(++g_metrics.hits);
            *known=1;
            return g_cache[i].tex;
        }
    }
    int absent=negative_find(rel,hash);
    if(absent>=0){negative_pages[absent].last=++g_seq;CACHE_STAT(++g_metrics.hits);*known=1;return NULL;}
    *known=0;
    return NULL;
}
static vita2d_texture *lookup(const char *rel,int *known){unsigned long long t=sprite_profile_begin(SDS_PHASE_LOOKUP);vita2d_texture*r=lookup_impl(rel,known);sprite_profile_end(SDS_PHASE_LOOKUP,t);return r;}

/* 队列满时淘汰「本帧未再出现」的最老请求；若全是本帧请求，淘汰最老的
 * 一个。旧实现直接 return（静默丢弃新请求），会把刚出现的新帧页永远
 * 挡在队列外。所有替换都计数，便于极限测试观测。 */
static unsigned queue_victim(void) {
    unsigned best=0;
    for(unsigned i=1;i<g_request_count;++i) {
        int stale=g_requests[i].seen!=g_epoch;
        int best_stale=g_requests[best].seen!=g_epoch;
        if(stale>best_stale) { best=i; continue; }
        if(stale==best_stale && (int32_t)(g_requests[i].born-g_requests[best].born)<0) best=i;
    }
    return best;
}
static void request(const char *rel, int frames, int urgent) {
    if (retry_waiting(rel)) return;
    uint32_t hash=key_hash(rel);
    int existing=request_find(rel,hash);
    if(existing>=0){
        g_requests[existing].seen=g_epoch;
        if(urgent)g_requests[existing].urgent=1;
        g_requests[existing].prefetch=0;
        return;
    }
    if (strlen(rel) >= sizeof(g_requests[0].key)) return;
    unsigned at;
    if (g_request_count == PNG_REQUEST_LIMIT) {
        at=queue_victim();request_unlink(at);
        CACHE_STAT(++g_metrics.request_evicted);
    } else at=g_request_count++;
    PngRequest *r=&g_requests[at];
    snprintf(r->key,sizeof(r->key),"%s",rel);
    r->hash=hash;
    r->frames=frames;r->prefetch=0;
    r->born=g_epoch;
    r->seen=g_epoch;
    r->urgent=urgent;request_link(at);
    asset_diag_animation_request(rel,frames);
    /* Hand the CPU decode to the background thread now, so it overlaps the
     * next update() instead of stalling prepare(). The index already knows
     * the page size, so this needs no I/O and no pricing estimate; a page
     * that turns out to be RGBA costs the worker one header read and is
     * reported back so the caller keeps the original path. */
    if (png_decode_worker_running()) {
        char plain[160], relative[144];
        const char *path = key_variant(rel, plain, sizeof(plain)) ? plain : rel;
        int n = snprintf(relative, sizeof(relative), "assets/game/%s", path);
        if (n > 0 && n < (int)sizeof(relative)) {
            unsigned w = 0, h = 0;
            if (sprite_pack_size_cached(relative, &w, &h) && sprite_png_uses_indexed(w, h, 3))
                png_decode_worker_submit(rel, relative, 1);
        }
    }
}
/* Format-aware physical allocation estimate on Vita. Negative means absent,
 * zero means an I/O or invalid-header error that must not become a negative
 * cache entry. The decoder may allocate additional temporary/driver memory. */
/* Formatting metadata only: the original page keys and shared texture cache
 * remain authoritative. Direct-mapped collisions simply recompute a name. */
typedef struct {char source[160],page_path[160];uint32_t hash;int page,length,valid;} PageFormat;
static PageFormat page_formats[256];
static void page_format_reset(void){memset(page_formats,0,sizeof(page_formats));}
static int page_format(char *out,size_t capacity,const char *source,int page){
 uint32_t hash=key_hash(source)^((uint32_t)page*2654435761u);PageFormat *memo=&page_formats[hash&255u];
 if(memo->valid&&memo->hash==hash&&memo->page==page&&!strcmp(memo->source,source)){
  size_t copy=capacity?(size_t)memo->length<capacity-1?(size_t)memo->length:capacity-1:0;
  if(capacity){memcpy(out,memo->page_path,copy);out[copy]=0;}CACHE_STAT(++g_metrics.page_key_hits);return memo->length;
 }
 CACHE_STAT(++g_metrics.page_key_misses);
 /* v346：变体后缀必须原样带到页名尾部。
  * source 形如 ".../Idle.png@hue50"：旧的 strrchr('.') 落在 .png 上，
  * "%.*s__part%03d.png" 只保留点号之前的部分，@hue50 整段被丢掉 ——
  * 页键退化成母本的普通键，key_variant() 读到 variant=0，
  * sprite_hue_rotate_texture() 一次都不会被调用。
  * 现在先在 '@' 处切开：页名插在 ".png" 之前，后缀接在页名之后。
  *   Idle.png@hue50  ->  Idle__part000.png@hue50
  * key_variant() 循环剥后缀后得到真实文件 Idle__part000.png、variant=2；
  * 灰卡再叠一层 => Idle__part000.png@hue50@gray、variant=3（先色相后降饱和）。
  * 后缀里不含 '.'，所以 dot 只在 [source, '@') 范围内找。 */
 const char *tail=strchr(source,'@');
 const char *stop=tail?tail:source+strlen(source);
 const char *dot=NULL;
 for(const char *p=source;p<stop;++p) if(*p=='.') dot=p;
 if(!dot)return -1;
 int count=snprintf(out,capacity,"%.*s__part%03d.png%s",(int)(dot-source),source,page,tail?tail:"");
 if(count>0&&count<160&&(size_t)count<capacity&&strlen(source)<160){strcpy(memo->source,source);memcpy(memo->page_path,out,(size_t)count+1);memo->hash=hash;memo->page=page;memo->length=count;memo->valid=1;}
 return count;
}

static int png_estimate(const char *path, unsigned long long *bytes,unsigned long long *model) {
    unsigned char h[26];
    CACHE_STAT(++g_metrics.header_reads); /* File-open attempt; a missing file still counts. */
    FILE *f = fopen(path, "rb");
    if (!f) return errno == ENOENT ? -1 : 0;
    size_t got = fread(h, 1, sizeof(h), f);
    int failed = ferror(f);
    fclose(f);
    static const unsigned char sig[8] = {137,80,78,71,13,10,26,10};
    if (failed || got != sizeof(h) || memcmp(h,sig,8) || memcmp(h+12,"IHDR",4)) return 0;
    unsigned w=((unsigned)h[16]<<24)|((unsigned)h[17]<<16)|((unsigned)h[18]<<8)|h[19];
    unsigned hgt=((unsigned)h[20]<<24)|((unsigned)h[21]<<16)|((unsigned)h[22]<<8)|h[23];
    if (!w || !hgt || w>2048 || hgt>2048) return 0;
    *bytes = sprite_png_gpu_bytes(w,hgt,h[25]);
    if(model)*model=sprite_png_resident_model(w,hgt,h[25]);
    return 1;
}
#include "png_workset.inc"

void png_sprite_cache_mark_draw(const vita2d_texture *texture){
    if(!texture || !g_drawing)return;
    for(int i=g_texture_heads[texture_bucket(texture)];i>=0;i=g_cache[i].texture_next){
        CACHE_STAT(++g_metrics.draw_lookup_steps);
        if(g_cache[i].tex==texture){g_cache[i].draw_epoch=g_epoch;g_cache[i].draw_seen=1;return;}
    }
}
static int evict_entry(int index) {
    if (!g_cache[index].valid) return 1;
    if (g_cache[index].tex && !texture_retire(g_cache[index].tex,g_cache[index].bytes)) return 0;
    if(g_cache[index].tex&&!g_shutting_down)decoded_page_cache_store(g_cache[index].key,g_cache[index].tex,g_cache[index].recreate_bytes?g_cache[index].recreate_bytes:g_cache[index].bytes,g_cache[index].bytes);
    if(g_cache[index].tex){
        int *texture_link=&g_texture_heads[texture_bucket(g_cache[index].tex)];
        while(*texture_link>=0 && *texture_link!=index)texture_link=&g_cache[*texture_link].texture_next;
        if(*texture_link==index)*texture_link=g_cache[index].texture_next;
    }
    int *link=&g_hash_heads[g_cache[index].hash % PNG_HASH_BUCKETS];
    while (*link>=0 && *link!=index) link=&g_cache[*link].hash_next;
    if (*link==index) *link=g_cache[index].hash_next;

#if PVZ_PERF_STATS
    if(g_cache[index].tex){
        if(g_cache[index].draw_seen && (unsigned)(g_epoch-g_cache[index].draw_epoch)<=8u)CACHE_STAT(++g_metrics.evicted_recent_draws);
        unsigned i=recent_cursor++%64;recently_evicted[i].valid=1;recently_evicted[i].epoch=g_epoch;
        strcpy(recently_evicted[i].key,g_cache[index].key);
    }
#endif
    alloc_trace_emit('O',g_cache[index].key,g_cache[index].bytes,0,g_metrics.resident_bytes);
    g_metrics.resident_bytes -= g_cache[index].bytes;
    g_metrics.cdram_bytes-=g_cache[index].cdram_bytes;g_metrics.other_gpu_bytes-=g_cache[index].other_gpu_bytes;
    CACHE_STAT(++g_metrics.evictions);
    g_cache[index].valid=0;
    return 1;
}
/* ---- steady sprites ----------------------------------------------------
 * Scene derivatives -- ice trails, Doom-shroom craters, ground decals -- stay
 * on screen for many seconds and never animate. The LRU page cache is the
 * wrong home for them: they land in the CDRAM hot pool next to zombie
 * animation, so they either evict a page that is about to animate or get
 * evicted themselves and re-decoded while the trail is still visible. They
 * are also tiny and their number is fixed per scene, so they belong in USER
 * RAM, outside the animation budget, for as long as the scene lives.
 *
 * The set is closed, so a linear scan over a handful of entries is cheaper
 * than a hash and cannot fragment. Entries are only dropped in shutdown: the
 * textures are reused across rows and frames, and reloading one mid-scene
 * would defeat the point. */
#define STEADY_SPRITE_LIMIT 32
static struct {
    char key[96];
    vita2d_texture *texture;
} g_steady[STEADY_SPRITE_LIMIT];
static unsigned g_steady_count;

static vita2d_texture *steady_load(const char *rel) {
    char relative[144], full[160];
    int n=snprintf(relative,sizeof(relative),"assets/game/%s",rel);
    if(n<=0||n>=(int)sizeof(relative)) return NULL;
    unsigned long long bytes=0;
    int packed=sprite_pack_probe(relative,&bytes);
    if(packed>0){
        size_t length=0;void *png=sprite_pack_read(relative,&length);
        if(!png) return NULL;
        vita2d_texture *t=sprite_load_png_buffer(png,length);
        free(png);
        return t;
    }
    if(packed<0) return NULL;
    if(!animation_data_path(full,sizeof(full),relative)) return NULL;
    return asset_load_png(full);
}

vita2d_texture *png_sprite_steady_texture(const char *rel) {
    if(!rel) return NULL;
    for(unsigned i=0;i<g_steady_count;i++)
        if(!strcmp(g_steady[i].key,rel)) return g_steady[i].texture;
    if(g_steady_count>=STEADY_SPRITE_LIMIT) return NULL;
#ifdef PVZ_VITA_BUILD
    /* USER RAM only while the pool can spare it; otherwise keep the default
     * tier rather than starving the heap, audio or the save path. */
    SceKernelFreeMemorySizeInfo memory={0};memory.size=sizeof(memory);
    SceKernelMemBlockType previous=0;
    int user_tier=sceKernelGetFreeMemorySize(&memory)>=0&&memory.size_user>=64u*1024*1024;
    if(user_tier){
        previous=vita2d_texture_get_alloc_memblock_type();
        vita2d_texture_set_alloc_memblock_type(SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE);
    }
#endif
    vita2d_texture *texture=steady_load(rel);
#ifdef PVZ_VITA_BUILD
    if(user_tier) vita2d_texture_set_alloc_memblock_type(previous);
#endif
    if(!texture) return NULL;
    snprintf(g_steady[g_steady_count].key,sizeof(g_steady[0].key),"%s",rel);
    g_steady[g_steady_count].texture=texture;
    ++g_steady_count;
    return texture;
}

/* Same contract as png_sprite_page() for an image that is its own page (a
 * standalone N-cel strip): the texture is the whole image, *local is the
 * requested cel and *count the cel count. The crater sheets are exactly
 * that, so the callers' cel arithmetic is unchanged. */
vita2d_texture *png_sprite_steady_page(const char *rel,int frames,int frame,int *local,int *count) {
    if(!rel||frames<=0||frame<0||frame>=frames) return NULL;
    vita2d_texture *texture=png_sprite_steady_texture(rel);
    if(!texture) return NULL;
    if(local)*local=frame;
    if(count)*count=frames;
    return texture;
}

void png_sprite_cache_drop_steady(void) {
    for(unsigned i=0;i<g_steady_count;i++){
        if(g_steady[i].texture) vita2d_free_texture(g_steady[i].texture);
        g_steady[i].texture=NULL;
        g_steady[i].key[0]=0;
    }
    g_steady_count=0;
}

void png_sprite_cache_shutdown(void) {
    g_shutting_down=1;
    /* A full retire queue can occur on exit; make room safely and retry. */
    for (int i=0;i<PNG_SPRITE_CACHE_LIMIT;i++) {
        if (!g_cache[i].valid) continue;
        if (!evict_entry(i)) {
            texture_retire_flush();
            (void)evict_entry(i);
        }
    }
    texture_retire_flush();
    png_sprite_cache_drop_steady();
    /* The worker holds its own pack handle and CPU buffers; stop it before
     * the pack index is released underneath it. */
    png_decode_worker_stop();
    g_request_count=0;
    sprite_pack_reset();
    g_initialized=0;g_shutting_down=0;
    decoded_page_cache_reset();
}

void png_sprite_cache_drop_matching(int (*match)(const char *, const void *), const void *context) {
    if (!g_initialized || g_drawing) return;
    g_shutting_down = 1;
    for (int i = 0; i < PNG_SPRITE_CACHE_LIMIT; ++i) {
        if (!g_cache[i].valid || !match(g_cache[i].key, context)) continue;
        if (!evict_entry(i)) {
            texture_retire_flush();
            (void)evict_entry(i);
        }
    }
    g_shutting_down = 0;
    decoded_page_cache_drop_matching(match, context);
}

unsigned long long png_sprite_cache_purge_idle(void) {
    if (!g_initialized || g_drawing) return 0;
    unsigned long long reclaimed = g_metrics.resident_bytes +
        texture_retire_pending_bytes();
    /* A scene that draws no animation sprites has nothing to reconstruct:
     * skip the CPU decoded backup so both GPU and host copies go away.
     * g_shutting_down only gates that backup store; it does not alter
     * budget, policy, workset settings or the initialized state. */
    g_shutting_down = 1;
    for (int i=0;i<PNG_SPRITE_CACHE_LIMIT;i++) {
        if (!g_cache[i].valid) continue;
        if (!evict_entry(i)) {
            texture_retire_flush();
            (void)evict_entry(i);
        }
    }
    g_shutting_down = 0;
    /* Actually hand the textures back to the GPU driver before the target
     * scene starts loading its own artwork. */
    texture_retire_flush();
    g_request_count = 0;
    request_index_reset();
    /* UI shell pages were decoded once at boot; they are not scene-owned.
     * Keep their CPU copies only, still subject to the shared RAM limits. */
    decoded_page_cache_purge_animation();
    return reclaimed;
}

static int oldest_entry(void) {
    int oldest=-1,best_priority=4;
    for(int i=0;i<PNG_SPRITE_CACHE_LIMIT;i++){
        if(!g_cache[i].valid || (g_cache[i].tex && g_cache[i].draw_seen && (unsigned)(g_epoch-g_cache[i].draw_epoch)<=1u))continue;
        int priority=ws_priority(g_cache[i].key);
        if(oldest<0 || priority<best_priority || (priority==best_priority && g_cache[i].last<g_cache[oldest].last)){oldest=i;best_priority=priority;}
    }
    return oldest;
}

/* Upload a background-decoded P8 image. GXM texture creation, the arena
 * allocation and the palette/pixel copy all stay on the render thread; the
 * worker only produces tightly packed CPU bytes. Row-by-row copying keeps the
 * GPU stride authoritative instead of predicting it in the decoder.
 * Host builds have no P8 palette support and never reach this (the worker is
 * a no-op there), so the stub only has to link. */
#ifdef PVZ_VITA_BUILD
static vita2d_texture *upload_cpu_image(PngCpuImage *image) {
    if (!image || !image->pixels || !image->width || !image->height) return NULL;
    vita2d_texture *t = vita2d_create_empty_texture_format(
        image->width, image->height, SCE_GXM_TEXTURE_FORMAT_P8_ABGR);
    if (!t) return NULL;
    unsigned char *pixels = vita2d_texture_get_datap(t);
    unsigned char *gpu_palette = vita2d_texture_get_palette(t);
    unsigned stride = vita2d_texture_get_stride(t);
    if (!pixels || !gpu_palette || stride < image->width) {
        vita2d_free_texture(t);
        return NULL;
    }
    memcpy(gpu_palette, image->palette, sizeof(image->palette));
    for (unsigned y = 0; y < image->height; ++y)
        memcpy(pixels + (size_t)y * stride,
               image->pixels + (size_t)y * image->width, image->width);
    return t;
}
#else
static vita2d_texture *upload_cpu_image(PngCpuImage *image) {
    (void)image;
    return NULL;
}
#endif

static vita2d_texture *load_texture(const char *key, int frames) {
    decoded_page_cache_unprotect();
    int already_known=0;
    vita2d_texture *resident=lookup(key,&already_known);
    if(already_known){CACHE_STAT(++g_metrics.redundant_requests);return resident;}
    char full[160], relative[144], plain[160];
    int variant = key_variant(key, plain, sizeof(plain));
    const char *rel = variant ? plain : key;
    int n=snprintf(relative,sizeof(relative),"assets/game/%s",rel);
    if(n<0 || n>=(int)sizeof(relative)) return NULL;
    unsigned long long bytes=0,model_bytes=0;
    unsigned long long probe_start=0;
    CACHE_STAT(probe_start=sceKernelGetProcessTimeWide());
    int restored=decoded_page_cache_probe(key,&bytes);
    int packed=restored?0:sprite_pack_probe(relative,&bytes);
    CACHE_STAT(unsigned long long us=sceKernelGetProcessTimeWide()-probe_start;g_metrics.probe_us+=us;if(us>g_metrics.probe_max_us)g_metrics.probe_max_us=us);
    if(packed<0){CACHE_STAT(++g_metrics.failures;++g_metrics.probe_failures);defer_retry(key);return NULL;}
#ifdef PVZ_PERF_VITA_BUDGET
    if(restored)model_bytes=decoded_page_cache_resident_model(key);
    else if(packed>0)(void)sprite_pack_resident_model_cached(relative,&model_bytes);
#endif
    int probe=1;
    if(!packed&&!restored){
        if(!animation_data_path(full,sizeof(full),relative))return NULL;
        CACHE_STAT(probe_start=sceKernelGetProcessTimeWide());
        probe=png_estimate(full,&bytes,&model_bytes);
        CACHE_STAT(unsigned long long us=sceKernelGetProcessTimeWide()-probe_start;g_metrics.probe_us+=us;if(us>g_metrics.probe_max_us)g_metrics.probe_max_us=us);
    }
    /* v193c：区分「文件不存在」和「文件坏了」。
     *
     * png_estimate 返回 -1 = ENOENT（数据包里没有这一页，多半是改了素材
     * 却没重打数据包）。旧代码走的是同一条 `!probe` 分支：只 defer_retry、
     * 不落缓存项，于是 png_sprite_page_state() 对这张页永远返回 PENDING，
     * zvs_page() 的 *ok 永远是 0，上层僵尸层直接 `return -1` ——
     * **整只僵尸一帧都不画**。2026-11-10 的「被魅惑的巨人贴图不见了」
     * 就是它：V182 把 ZombieGargantuar 的护甲归到 blackhelmet 之后，
     * 设备上 11-08 的旧数据包没有 `__armor_blackhelmet_stage0__partNNN.png`，
     * 巨人整个消失（魅惑只是让它变醒目）。
     *
     * 现在的规则：ENOENT 记成「确认不存在」（tex=NULL 的缓存项），
     * 让状态机走到 ABSENT，调用方退化成「少画这一层」；
     * probe==0（头坏了 / 尺寸超限）仍然 defer_retry，那是可重试的。 */
    if (probe < 0) {
        negative_add(key);WsPage *missing=ws_find(key,1);if(missing)missing->absent=1;
        CACHE_STAT(++g_metrics.absent_pages;++g_metrics.failures);
        return NULL;
    } else if (!probe || bytes > g_budget_bytes) {
        CACHE_STAT(if(!probe)++g_metrics.probe_failures;else ++g_metrics.oversized_pages);
        CACHE_STAT(++g_metrics.failures); defer_retry(key); return NULL;
    }
#ifdef PVZ_VITA_BUILD
    if(probe>0)bytes=(bytes+262143u)&~262143ULL;
#endif
    /* T22: speculative cold-start (including newborn prewarm) must leave
     * 8 MiB uncommitted, not merely fit within the 64 MiB hard cap. Check
     * after probing and Vita allocation rounding, before decode/submit.
     * Demand loads are unaffected, and can immediately bypass speculative
     * retry deferral when the page becomes visible. */
    if (g_prefetching &&
        !png_warm_can_admit(g_metrics.resident_bytes,
                            texture_retire_pending_bytes(), bytes,
                            g_budget_bytes, 8ULL*1024ULL*1024ULL)) {
        defer_retry(key);
        return NULL;
    }
    if(g_prefetching && g_metrics.resident_bytes+texture_retire_pending_bytes()+bytes>g_budget_bytes){defer_retry(key);return NULL;}
    /* Before decoder allocation, skip speculative work when neither GPU
     * allocation pool has room. Visible/demand pages remain unaffected. */
    if(g_prefetching && !texture_memory_can_preload(bytes,NULL)) {
        CACHE_STAT(++g_metrics.prewarm_memory_skips);
        defer_retry(key);
        return NULL;
    }
    /* Pending GPU textures count toward the same budget. Flush only under
     * pressure; the flush waits before freeing any submitted texture. */
    while (probe>0 && g_metrics.resident_bytes + bytes > g_budget_bytes) {
        int victim=oldest_entry();
        if(victim<0){CACHE_STAT(++g_metrics.protected_stalls);return NULL;}
        if(!evict_entry(victim))return NULL;
        CACHE_STAT(++g_metrics.evict_byte_budget);
    }
    /* Retire all victims before one GPU fence, rather than fence once per victim. */
    if(probe>0 && g_metrics.resident_bytes+texture_retire_pending_bytes()+bytes>g_budget_bytes){
        unsigned long long started=sceKernelGetProcessTimeWide();
        texture_retire_flush();
        unsigned long long elapsed=sceKernelGetProcessTimeWide()-started;
        g_metrics.pressure_wait_us+=elapsed;
        if(elapsed>g_metrics.pressure_wait_max_us)g_metrics.pressure_wait_max_us=elapsed;
    }
    int slot=-1;
    for (int i=0;i<PNG_SPRITE_CACHE_LIMIT;i++) if(!g_cache[i].valid) { slot=i; break; }
    if(slot<0) {
        if(g_prefetching){defer_retry(key);return NULL;}
        slot=oldest_entry();
        if(slot<0){CACHE_STAT(++g_metrics.protected_stalls);return NULL;}
        if(!evict_entry(slot))return NULL;
        CACHE_STAT(++g_metrics.evict_slot_limit);
    }
    vita2d_texture *t=NULL;
    unsigned long long recreate_bytes=bytes,cdram_bytes=0,other_gpu_bytes=0;
    if (probe>0) {
        unsigned long long started=sceKernelGetProcessTimeWide();
#if defined(PVZ_VITA_BUILD) && PVZ_PERF_STATS
        TextureFactoryStats factory_before;texture_factory_snapshot(&factory_before);
#endif
        if(restored)t=decoded_page_cache_restore(key);
        if(!restored){
#ifdef PVZ_PERF_VITA_BUDGET
        extern void pvz_perf_decode_delay(void);
        pvz_perf_decode_delay();
#endif
        CACHE_STAT(++g_metrics.decode_attempts);
        if(packed){
            /* This page was handed to the background decoder when it was
             * requested, so it has had at least one frame of head start. A
             * finished P8 result turns the whole load into a texture create
             * plus a row copy; the wait is capped so a slow page can never
             * stall prepare() for longer than a synchronous decode would. */
            PngCpuImage image;
            memset(&image,0,sizeof(image));
            int not_indexed=0;
            int have=png_decode_worker_take(key,&image,&not_indexed);
            if(!have)have=png_decode_worker_wait(key,&image,&not_indexed,500ULL);
            if(have && !not_indexed){
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
                /* Judge with the real page size before touching GPU memory.
                 * The probe estimate can undershoot, and when it does the old
                 * order built the texture and then threw it away, paying a
                 * full row copy (up to 1 MiB through uncached CDRAM) for
                 * nothing. Rejecting here keeps the same defer_retry outcome
                 * without the wasted copy. */
                unsigned long long need=sprite_png_gpu_bytes(image.width,image.height,3);
                if(need && g_metrics.resident_bytes+texture_retire_pending_bytes()+need>g_budget_bytes){
                    png_cpu_image_free(&image);
                    CACHE_STAT(++g_metrics.post_upload_rejects);
                    defer_retry(key);return NULL;
                }
#endif
                t=upload_cpu_image(&image);
                png_cpu_image_free(&image);
                if(!t)CACHE_STAT(++g_metrics.decode_failures);
            }else{
                png_cpu_image_free(&image);
                /* About to decode this page here; stop the worker from
                 * finishing the same work for nothing. */
                png_decode_worker_cancel(key);
                unsigned long long read_started=sceKernelGetProcessTimeWide();
                size_t length=0;void *png=sprite_pack_read(relative,&length);
                CACHE_STAT(unsigned long long read_elapsed=sceKernelGetProcessTimeWide()-read_started;g_metrics.read_us+=read_elapsed;if(read_elapsed>g_metrics.read_max_us)g_metrics.read_max_us=read_elapsed);
                if(png){
#ifdef PVZ_VITA_BUILD
                    t=sprite_load_png_buffer(png,length);
#else
                    int palette=sprite_clear_png_palette(png,length);t=vita2d_load_PNG_buffer(png);if(!palette)sprite_clear_transparent_texture(t);
#endif
                    free(png);
                    if(!t)CACHE_STAT(++g_metrics.decode_failures);
                }else CACHE_STAT(++g_metrics.read_failures);
            }
        }else {t=asset_load_png(full);if(!t)CACHE_STAT(++g_metrics.decode_failures);}
        }
        unsigned long long elapsed=sceKernelGetProcessTimeWide()-started;
#if defined(PVZ_VITA_BUILD) && PVZ_PERF_STATS
        TextureFactoryStats factory_after;texture_factory_snapshot(&factory_after);
        unsigned long long create_us=factory_after.us-factory_before.us;g_metrics.texture_create_us+=create_us;if(create_us>g_metrics.texture_create_max_us)g_metrics.texture_create_max_us=create_us;
#endif
        g_metrics.load_us+=elapsed;
        if(elapsed>g_metrics.load_max_us) g_metrics.load_max_us=elapsed;
        if(!t) { CACHE_STAT(++g_metrics.failures); defer_retry(key); return NULL; }

#if PVZ_PERF_STATS
        for(unsigned i=0;i<64;i++)if(recently_evicted[i].valid &&
            (unsigned)(g_epoch-recently_evicted[i].epoch)<=120u && !strcmp(recently_evicted[i].key,key)){
            CACHE_STAT(++g_metrics.short_reloads);recently_evicted[i].valid=0;break;
        }
#endif
        CACHE_STAT(++g_metrics.loads);
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
        /* CDRAM has 256 KiB allocation granularity, including the palette.
         * Use a conservative physical allocation estimate, not just pixels. */
        unsigned long long estimated_bytes=bytes;
#ifdef PVZ_PERF_VITA_BUDGET
        if(model_bytes)bytes=model_bytes;
#else
        /* Vita2D can fall back from exhausted CDRAM to USER memory, whose
         * physical allocation alignment is 4 KiB rather than 256 KiB. */
        TextureMemory allocation=texture_memory_allocation(t);
        bytes=allocation.total;cdram_bytes=allocation.cdram;other_gpu_bytes=allocation.other;
        CACHE_STAT(g_metrics.allocation_estimates+=allocation.estimated);
#endif
        unsigned long long pending_bytes=texture_retire_pending_bytes();
        /* Allocation may exceed its preflight estimate (stride / palette).
         * Reject speculative pages that would consume the protected 8 MiB.
         * Never force an eviction or GPU wait to satisfy a warm request. */
        if (g_prefetching &&
            !png_warm_can_admit(g_metrics.resident_bytes, pending_bytes, bytes,
                                g_budget_bytes, 8ULL*1024ULL*1024ULL)) {
            vita2d_free_texture(t);
            CACHE_STAT(++g_metrics.post_upload_rejects);
            defer_retry(key);
            return NULL;
        }

        CACHE_STAT(g_metrics.upload_estimate_bytes=estimated_bytes;g_metrics.upload_actual_bytes=bytes;
            g_metrics.upload_live_bytes=g_metrics.resident_bytes;g_metrics.upload_pending_bytes=pending_bytes;
            if(bytes>estimated_bytes)++g_metrics.allocation_underestimates);
        if(bytes>g_budget_bytes || g_metrics.resident_bytes+pending_bytes+bytes>g_budget_bytes){
            /* Never submitted: immediate free needs no GPU retirement fence.
             * Existing visible pages remain protected; the caller keeps its pose.
             * This prevents admitting an underestimated allocation, but cannot
             * undo the temporary peak during the decoder's allocation itself. */
            vita2d_free_texture(t);
            CACHE_STAT(++g_metrics.failures;++g_metrics.post_upload_rejects);
            defer_retry(key);return NULL;
        }
#endif
        /* 刚解码、还没有任何绘制命令引用这块纹理，原地改像素是安全的。
         * 转换失败（数据指针/步长异常）时保持彩图，只影响观感不会崩。 */
        if (!restored) {
            /* 顺序固定：先色相、后降饱和。灰卡（模仿者的灰选择层）要的是
             * 「红色小喷菇的灰度版」，反过来先降饱和再看不出色相差异，
             * 结果虽然也是灰的，但保留色相更利于以后加半透明混色。 */
            if (variant & 2) (void)sprite_hue_rotate_texture(t, SPRITE_HUE_RED_DEG);
            if (variant & 1) (void)sprite_desaturate_texture(t, SPRITE_DESATURATE_FULL);
        }
        if(restored)decoded_page_cache_mark_resident(key);
        WsPage *loaded_page=ws_loaded(key,bytes,elapsed);
        if(loaded_page){CACHE_STAT(if(restored)++loaded_page->ram_restores;else ++loaded_page->png_decodes);}
    } else CACHE_STAT(++g_metrics.failures);
    /* Newly uploaded pages get one prepare-to-draw handoff grace. Failed
     * partial assemblies do not renew it merely by querying their pages. */
    g_cache[slot].draw_seen=t!=NULL;
    g_cache[slot].draw_epoch=g_epoch;
    g_cache[slot].bytes=t ? bytes : 0;
    g_cache[slot].recreate_bytes=recreate_bytes;g_cache[slot].cdram_bytes=cdram_bytes;g_cache[slot].other_gpu_bytes=other_gpu_bytes;
    g_metrics.cdram_bytes+=cdram_bytes;g_metrics.other_gpu_bytes+=other_gpu_bytes;
    g_metrics.resident_bytes+=g_cache[slot].bytes;
    alloc_trace_emit('I',key,g_cache[slot].bytes,t?(unsigned long long)vita2d_texture_get_stride(t)*(unsigned long long)vita2d_texture_get_height(t):0,g_metrics.resident_bytes);
    if(g_metrics.resident_bytes>g_metrics.peak_resident_bytes) g_metrics.peak_resident_bytes=g_metrics.resident_bytes;
    snprintf(g_cache[slot].key,sizeof(g_cache[slot].key),"%s",key);
    g_cache[slot].tex=t;
    texture_ledger_observe(t,TEX_LEDGER_ANIMATION);
    g_cache[slot].texture_next=-1;
    if(t){unsigned b=texture_bucket(t);g_cache[slot].texture_next=g_texture_heads[b];g_texture_heads[b]=slot;}
    g_cache[slot].frames=frames;
    g_cache[slot].last=++g_seq;
    g_cache[slot].valid=1;
    g_cache[slot].hash=key_hash(key);
    unsigned bucket=g_cache[slot].hash % PNG_HASH_BUCKETS;
    g_cache[slot].hash_next=g_hash_heads[bucket];
    g_hash_heads[bucket]=slot;
    return t;
}

static vita2d_texture *texture_request(const char *rel, int frames, int urgent) {
    int known;
    vita2d_texture *texture = lookup(rel, &known);
    if (!known) { CACHE_STAT(++g_metrics.misses); request(rel, frames, urgent); }
    return texture;
}
vita2d_texture *png_sprite_texture(const char *rel, int frames) { return texture_request(rel,frames,0); }
vita2d_texture *png_sprite_texture_urgent(const char *rel, int frames) { return texture_request(rel,frames,1); }

/* Main loop and individual scenes both bracket draws. A boolean allowed an
 * inner scene's end_draw to unprotect the rest of the still-active frame. */
void png_sprite_cache_begin_draw(void) { ++g_drawing; }
void png_sprite_cache_end_draw(void) { if(g_drawing>0)--g_drawing; }

/* 选下一个要解码的请求：前 2 个名额优先 urgent（防止短命碎片饿死），
 * 之后一律按 born 先入先出。同为 urgent 时取等待最久的。 */
static unsigned pick_request(int urgent_priority) {
    unsigned best=0;
    for(unsigned i=1;i<g_request_count;++i) {
        if(g_requests[i].prefetch!=g_requests[best].prefetch){if(!g_requests[i].prefetch)best=i;continue;}
        if(urgent_priority) {
            if(g_requests[i].urgent && !g_requests[best].urgent) { best=i; continue; }
            if(!g_requests[i].urgent && g_requests[best].urgent) continue;
        }
        /* v156b：同一优先级内先服务「最近仍在被请求」的页。绘制期
         * 每帧为可见实体刷新 seen；离场僵尸的残留请求 seen 停在旧值。
         * 只调顺序，不改生命周期：残留项仍按 born FIFO 被处理，
         * 90 帧无人请求才老化，不会饿死有效请求。 */
        int32_t fresh=(int32_t)(g_requests[i].seen-g_requests[best].seen);
        if(fresh>0) { best=i; continue; }
        if(fresh<0) continue;
        if((int32_t)(g_requests[i].born-g_requests[best].born)<0) best=i;
    }
    return best;
}
static void drop_request(unsigned at) {
    unsigned last=g_request_count-1;
    request_unlink(at);
    if(at!=last){request_unlink(last);g_requests[at]=g_requests[last];request_link(at);}
    --g_request_count;
}
void png_sprite_cache_prepare(void) {
    png_sprite_cache_prepare_budget(PNG_PREPARE_BUDGET_US);
}
void png_sprite_cache_prepare_budget(unsigned long long budget_us) {
    if(budget_us>PNG_PREPARE_BUDGET_US)budget_us=PNG_PREPARE_BUDGET_US;
    /* Never load, evict or advance the request epoch during drawing. */
    if (g_drawing || g_preparing) return;
    /* The pack may not have been mounted when the worker started; retrying
     * here keeps the worker on the pak path instead of the loose-file
     * fallback, which does not exist in a compact pack. No I/O once the
     * handle is open. */
    png_decode_worker_ensure_reader();
    unsigned long long diag_start=asset_diag_prepare_begin();
    unsigned diag_pages=0,diag_queue=g_request_count;
    unsigned long long ws_prepare_start=sceKernelGetProcessTimeWide();
    ws_metadata_prepare(ws_prepare_start);
    /* v156：请求不再因「不是本帧」被清空。只丢弃长期无人再请求的旧项，
     * 避免僵尸死亡后残留请求永久占队列。 */
    for(unsigned i=0;i<g_request_count;) {
        if((unsigned)(g_epoch-g_requests[i].seen)>PNG_REQUEST_MAX_AGE) {
            CACHE_STAT(++g_metrics.request_expired);
            drop_request(i);
        } else ++i;
    }
    /* T22: observed next/loop pages are enqueued only with enough headroom.
     * This never performs synchronous work itself; the ordinary prepare loop
     * applies the same 5ms page-boundary time budget to warm requests. */
    ws_warm_prepare();
    CACHE_STAT(++g_metrics.prepare_frames);
    if(g_request_count&&!budget_us)CACHE_STAT(++g_metrics.no_budget_frames);
    if (g_request_count&&budget_us) {
        unsigned long long started=ws_prepare_start;
        unsigned pages=0, urgent_quota=2;
        unsigned long long last_page_us=0;
        g_preparing = 1;
        while (g_request_count) {
            unsigned pick=pick_request(urgent_quota>0);
            PngRequest next=g_requests[pick];
            if(budget_us<=1 && next.prefetch)break;
            if(sceKernelGetProcessTimeWide()-started>=budget_us &&
               (pages>0 || next.prefetch))break;
            /* T17：原有 5ms 是页间预算。已解码过的页再次请求时，
             * 利用历史成本预测同步解码+上传，避免在预算尾声
             * 再启动一张已知昂贵的页。请求不出队，下一帧优先继续。
             * 第一页照常允许加载，防止所有大页永久饿死。
             * 未知新页仍可能超时；不能把本策略称为硬实时中断。 */
            if(pages>0) {
                unsigned long long predicted=ws_predict_request_us(next.key);
                unsigned long long spent=sceKernelGetProcessTimeWide()-started;
                if(predicted && spent+predicted>=budget_us) {
                    CACHE_STAT(++g_metrics.predicted_prepare_stops);
                    break;
                }
            }
            if(next.urgent && urgent_quota>0) --urgent_quota;
            drop_request(pick);
            /* PNG 解码 + GPU 上传是同步的，单页内部无法打断，只能整页计时。 */
            unsigned long long page_start=sceKernelGetProcessTimeWide();
            g_prefetching=next.prefetch;
            (void)load_texture(next.key, next.frames);
            g_prefetching=0;
            last_page_us=sceKernelGetProcessTimeWide()-page_start;
            if(last_page_us>budget_us)CACHE_STAT(++g_metrics.single_page_overruns);
            ++pages;++diag_pages;
            unsigned long long elapsed=sceKernelGetProcessTimeWide()-started;
            /* v156b：时间预算只在页与页之间生效。除硬超时外，再用刚测
             * 的单页耗时预测下一页：预算不够就提前收工，避免「已用
             * 4.9ms 又开一张 12ms」把整帧打爆。判断在末尾，保底 1 页。
             * 第一页本身超时无法避免，靠 load_max_us / prepare_max_us
             * 实机观测后再标定预算（不做异步解码、不改素材）。 */
            if (elapsed >= budget_us ||
                (last_page_us && elapsed + last_page_us >= budget_us)) {
                CACHE_STAT(++g_metrics.prepare_budget_stops);
                break;
            }
        }
        g_preparing = 0;
        g_metrics.prepare_pages+=pages;
        if(pages>g_metrics.prepare_max_pages) g_metrics.prepare_max_pages=pages;
    }
    /* 下一帧绘制期的请求用新 epoch；prepare() 内不能提前推进，
     * 否则刚入队的请求会被老化逻辑误判成「过期」。 */
    ++g_epoch;++ws_clock;g_prefetch_issued=0;ws_owner[0]=0;
    asset_diag_prepare_end(diag_start,diag_pages,diag_queue);
}

/* Offline-generated pages contain at most four consecutive frames. Keep the
 * original sheet fallback so older external data packs remain readable.
 * desaturate!=0 时所有 lookup / request 都用带后缀的变体键，但拼页名的
 * 依据仍是原始 rel，所以页号、帧序、配对逻辑与彩色版逐字节一致。 */
static vita2d_texture *page_aligned_impl(const char *rel,int frames,int frame,
                                    int *local_frame,int *page_frames,int *displayed_frame,
                                    int allow_nearest,int desaturate) {
    if(displayed_frame) *displayed_frame=frame;
	char path[160], key[160];
	const char *dot=strrchr(rel,'.');
	if(dot && frames>0 && frame>=0 && frame<frames) {
		int page=frame/4, first=page*4;
		int n=page_format(path,sizeof(path),rel,page);
		if(n>0 && n<(int)sizeof(path)) {
            int known;
            page_key(key,sizeof(key),path,desaturate);
            vita2d_texture *texture=lookup(key, &known);
            if (!known) { CACHE_STAT(++g_metrics.misses); request(key, 4, 0); }
			if(texture) {
				*local_frame=frame-first;
				*page_frames=(frames-first<4) ? frames-first : 4;
				return texture;
			}
            /* While the requested page is pending, keep a frame from the
             * nearest resident page of this same clip. This never changes the
             * simulation clock, and cannot borrow another clip's texture. */
            if (!known) {
                if (!allow_nearest) return NULL;
                int page_count=(frames+3)/4;
                for (int distance=1;distance<page_count;++distance) {
                    for (int direction=-1;direction<=1;direction+=2) {
                        int candidate=page+distance*direction;
                        if(candidate<0 || candidate>=page_count) continue;
                        char previous[160], prevkey[160];
                        int m=page_format(previous,sizeof(previous),rel,candidate);
                        if(m<=0 || m>=(int)sizeof(previous)) continue;
                        page_key(prevkey,sizeof(prevkey),previous,desaturate);
                        int cached;
                        vita2d_texture *old=lookup(prevkey,&cached);
                        if(old) {
                            int start=candidate*4;
                            *page_frames=(frames-start<4) ? frames-start : 4;
                            *local_frame=candidate<page ? *page_frames-1 : 0;
                            if(displayed_frame) *displayed_frame=start+*local_frame;
                            return old;
                        }
                    }
                }
                return NULL;
            }
		}
	}
	*local_frame=frame; *page_frames=frames;
	{
        char relkey[160];
        page_key(relkey,sizeof(relkey),rel,desaturate);
        png_sprite_cache_workset_texture(rel,frames,frame,desaturate);
	    return texture_request(relkey,frames,0);
	}
}

vita2d_texture *png_sprite_page_aligned(const char *rel,int frames,int frame,
                                    int *local_frame,int *page_frames,int *displayed_frame,int allow_nearest) {
    return page_aligned_impl(rel,frames,frame,local_frame,page_frames,displayed_frame,allow_nearest,0);
}
vita2d_texture *png_sprite_page_ex(const char *rel,int frames,int frame,
                                   int *local_frame,int *page_frames,int desaturate) {
    return page_aligned_impl(rel,frames,frame,local_frame,page_frames,NULL,1,desaturate);
}

static vita2d_texture *page_cached_impl(const char *rel,int frames,int frame,
                                        int *local_frame,int *page_frames,int desaturate) {
    const char *dot=strrchr(rel,'.');
    if(!dot || frames<=0 || frame<0 || frame>=frames) return NULL;
    char path[160], key[160]; int first=(frame/4)*4, known=0;
    int n=page_format(path,sizeof(path),rel,frame/4);
    if(n<=0 || n>=(int)sizeof(path)) return NULL;
    page_key(key,sizeof(key),path,desaturate);
    vita2d_texture *texture=lookup(key,&known);
    if(texture) {
        *local_frame=frame-first; *page_frames=(frames-first<4) ? frames-first : 4;
        return texture;
    }
    /* Legacy packs may contain the unsplit strip instead of pages. Only
     * use it after the page has been confirmed absent. */
    if(known) {
        char relkey[160];
        page_key(relkey,sizeof(relkey),rel,desaturate);
        texture=lookup(relkey,&known);
        if(texture) { *local_frame=frame; *page_frames=frames; return texture; }
    }
    return NULL;
}

vita2d_texture *png_sprite_page_cached(const char *rel,int frames,int frame,int *local_frame,int *page_frames) {
    return page_cached_impl(rel,frames,frame,local_frame,page_frames,0);
}
vita2d_texture *png_sprite_page_cached_ex(const char *rel,int frames,int frame,
                                          int *local_frame,int *page_frames,int desaturate) {
    return page_cached_impl(rel,frames,frame,local_frame,page_frames,desaturate);
}

vita2d_texture *png_sprite_page(const char *rel,int frames,int frame,int *local_frame,int *page_frames) {
    return png_sprite_page_aligned(rel,frames,frame,local_frame,page_frames,NULL,1);
}

/* 只把某一页排进解码队列、不返回纹理（选卡/预热用）。
 * 变体页与彩色页是两条独立请求，统一受 prepare() 的时间预算调度。 */
void png_sprite_page_request_ex(const char *rel,int frames,int frame,int desaturate) {
    if(!rel || frames<=0 || frame<0 || frame>=frames) return;
    const char *dot=strrchr(rel,'.');
    if(!dot) return;
    char path[160], key[160];
    int n=page_format(path,sizeof(path),rel,frame/4);
    if(n<=0 || n>=(int)sizeof(path)) return;
    page_key(key,sizeof(key),path,desaturate);
    int known=0;
    (void)lookup(key,&known);
    if(!known) { CACHE_STAT(++g_metrics.misses); request(key,4,0); }
}



/* v154：见 png_sprite_cache.h。只做查询 + LRU touch，不排队、不加载。 */
int png_sprite_page_state(const char *rel,int frames,int frame) {
    (void)frames;
    const char *dot=strrchr(rel,'.');
    if(!dot || frame<0) return PNG_PAGE_ABSENT;
    char path[160];
    int n=page_format(path,sizeof(path),rel,frame/4);
    if(n<=0||n>=(int)sizeof(path)) return PNG_PAGE_ABSENT;
    int known=0;
    vita2d_texture *t=lookup(path,&known);
    if(t) return PNG_PAGE_RESIDENT;
    /* 旧数据包可能只有未拆页的整条；page_cached_impl / page_aligned_impl
     * 走的都是这条回退。 */
    int strip_known=0;
    vita2d_texture *strip=lookup(rel,&strip_known);
    if(strip) return PNG_PAGE_RESIDENT;
    /* 页与整条都**确认不存在**才判 ABSENT（两者的 tex=NULL 条目 —— 见
     * load_texture 对 ENOENT 的处理）。页缺失但整条还没问过时继续 PENDING，
     * 调用方会顺手请求整条，下一帧就能收敛到 ABSENT。
     *
     * v193c：以前 ENOENT 根本不落缓存项，`known` 永远是 0，这条 ABSENT 分支
     * 是死路 —— 缺页的护甲层会让 zvs_page 的 *ok 恒为 0，上层僵尸整只
     * `return -1`，表现成「贴图整个不见」。 */
    if(known && strip_known) return PNG_PAGE_ABSENT;
    return PNG_PAGE_PENDING;
}
vita2d_texture *png_sprite_page_exact_ex(const char *rel,int frames,int frame,int *local,int *count,int gray){
 return page_aligned_impl(rel,frames,frame,local,count,NULL,0,gray);
}

int png_sprite_cache_prefetch_room(void) {
 return g_initialized && !g_drawing && !g_preparing &&
        g_prefetch_issued<2 && g_request_count<PNG_REQUEST_LIMIT;
}
void png_sprite_cache_prefetch_page(const char *path,int frames,int frame,int gray){
 if(g_request_count==PNG_REQUEST_LIMIT || g_prefetch_issued>=2 || !path || frame<0 || frame>=frames)return;
 const char *dot=strrchr(path,'.');if(!dot)return;char part[160],key[160];
 int n=page_format(part,sizeof(part),path,frame/4);if(n<=0||n>=160)return;
 page_key(key,sizeof(key),part,gray);int known=0;
 (void)lookup(key,&known);if(known)return;
 if(request_find(key,key_hash(key))>=0)return;
 unsigned before=g_request_count;g_prefetching=1;request(key,4,0);g_prefetching=0;
 if(g_request_count>before){
  g_requests[g_request_count-1].prefetch=1;
  ++g_prefetch_issued;
  if(ws_warm&&ws_dynamic&&ws_lookahead)++ws_warm_explicit_queued;
 }
}

unsigned long long png_sprite_cache_get_budget(void){return g_budget_bytes;}
int png_sprite_cache_set_budget(unsigned long long bytes){
    /* Cold-boundary changes only. Never destroy submitted textures or shrink
     * a live working set as a side effect of adjusting a diagnostic setting. */
    if(bytes<16ULL*1024*1024 || bytes>PNG_SPRITE_BUDGET_MAX_BYTES || g_drawing ||
       g_metrics.resident_bytes || texture_retire_pending_bytes())return 0;
    g_budget_bytes=bytes;return 1;
}
