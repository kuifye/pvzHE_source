#include "texture_memory.h"
#include "gpu_arena.h"
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#ifdef PVZ_VITA_BUILD
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/processmgr.h>
#endif
TextureMemory texture_memory_allocation(const vita2d_texture *texture){
 TextureMemory result={0};if(!texture)return result;
#ifdef PVZ_VITA_BUILD
 SceKernelMemBlockInfo pixels={0},palette={0};pixels.size=sizeof(pixels);palette.size=sizeof(palette);
 int indexed=vita2d_texture_get_format(texture)==SCE_GXM_TEXTURE_FORMAT_P8_ABGR;
 void *data=vita2d_texture_get_datap(texture);
#if PVZ_GPU_ARENA
 { unsigned long long extent=gpu_arena_extent_size(data);
   if(extent){
    int tier=gpu_arena_tier(data);
    result.total=extent;
    if(tier==0)result.cdram=extent;else result.other=extent;
    /* P8 palettes stay in their own 4 KiB USER block, outside the arena. */
    if(vita2d_texture_get_format(texture)==SCE_GXM_TEXTURE_FORMAT_P8_ABGR){
     void *pal=vita2d_texture_get_palette(texture);
     SceKernelMemBlockInfo pinfo={0};pinfo.size=sizeof(pinfo);
     if(pal&&!gpu_arena_contains(pal)&&sceKernelGetMemBlockInfoByAddr(pal,&pinfo)>=0&&pinfo.mappedSize){
      result.total+=pinfo.mappedSize;
      if(pinfo.type==SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW)result.cdram+=pinfo.mappedSize;else result.other+=pinfo.mappedSize;
     }
    }
    return result;
   } }
#endif
 if(data&&sceKernelGetMemBlockInfoByAddr(data,&pixels)>=0&&pixels.mappedSize&&
    (!indexed||(vita2d_texture_get_palette(texture)&&sceKernelGetMemBlockInfoByAddr(vita2d_texture_get_palette(texture),&palette)>=0&&palette.mappedSize))){
  result.total=pixels.mappedSize;
  if(pixels.type==SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW)result.cdram=pixels.mappedSize;else result.other=pixels.mappedSize;
  if(indexed&&palette.mappedBase!=pixels.mappedBase){result.total+=palette.mappedSize;if(palette.type==SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW)result.cdram+=palette.mappedSize;else result.other+=palette.mappedSize;}
  return result;
 }
#endif
 result.estimated=1;result.total=(unsigned long long)vita2d_texture_get_stride(texture)*vita2d_texture_get_height(texture);
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
 result.total=(result.total+262143u)&~262143ULL;
#ifdef PVZ_VITA_BUILD
 if(vita2d_texture_get_format(texture)==SCE_GXM_TEXTURE_FORMAT_P8_ABGR)result.total+=262144u;
#endif
#endif
 result.cdram=result.total;return result;
}

/* Prefer available USER RAM for a speculative GPU page if CDRAM is full.
 * A full 112 MiB VMEM overlay does not imply USER mapped textures cannot
 * fit. Keep 48 MiB USER RAM for CPU backing, game state and allocator peaks.
 * This is an advisory gate only, not a way to guarantee allocation success. */
int texture_memory_can_preload(unsigned long long expected_bytes,
                               TextureMemoryAdmission *sample) {
    TextureMemoryAdmission status={0};
#ifdef PVZ_VITA_BUILD
    SceKernelFreeMemorySizeInfo m={0};m.size=sizeof(m);
    if(sceKernelGetFreeMemorySize(&m)<0) {
        if(sample)*sample=status;
        return 0; /* skip optional work on unknown memory pressure */
    }
    status.valid=1;
    status.cdram_free=m.size_cdram;
    status.user_free=m.size_user;
    const unsigned long long MB=1024ULL*1024ULL;
    const unsigned long long cdram_reserve=8ULL*MB;
    const unsigned long long user_reserve=48ULL*MB;
    /* Test USER first: a full CDRAM should not veto sensible preloads. */
    if((unsigned long long)m.size_user>=64ULL*MB+expected_bytes) {
        status.via_user=1;
        if(sample)*sample=status;
        return 1;
    }
    if((unsigned long long)m.size_user>=user_reserve &&
       (unsigned long long)m.size_cdram>=cdram_reserve+expected_bytes) {
        if(sample)*sample=status;
        return 1;
    }
    if(sample)*sample=status;
    return 0;
#else
    (void)expected_bytes;
    if(sample)*sample=status;
    return 1;
#endif
}

static PaletteMemoryStats palette_stats;
void texture_palette_stats(PaletteMemoryStats *out){*out=palette_stats;}
#if defined(PVZ_VITA_BUILD) && PVZ_COMPACT_PALETTE
static unsigned palette_factory_depth;
#endif
void texture_palette_factory_scope(int enter){
#if defined(PVZ_VITA_BUILD) && PVZ_COMPACT_PALETTE
 if(enter)++palette_factory_depth;else if(palette_factory_depth)--palette_factory_depth;
#else
 (void)enter;
#endif
}
#if defined(PVZ_VITA_BUILD) && (PVZ_COMPACT_PALETTE || PVZ_GPU_ARENA)
/* This Vita2D build exports gpu_alloc (its texture object references it).
 * Intercept only the P8 factory's exact palette request, not image pixels,
 * render targets or other library buffers. Original allocator owns fallback. */
void *__real_gpu_alloc(SceKernelMemBlockType,unsigned int,unsigned int,unsigned int,SceUID*);
void *__wrap_gpu_alloc(SceKernelMemBlockType type,unsigned int bytes,unsigned int alignment,unsigned int attributes,SceUID *uid){
#if PVZ_COMPACT_PALETTE
 if(palette_factory_depth&&type==SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW&&bytes==1024&&alignment==SCE_GXM_PALETTE_ALIGNMENT&&attributes==SCE_GXM_MEMORY_ATTRIB_READ){
  SceKernelFreeMemorySizeInfo free_memory={0};free_memory.size=sizeof(free_memory);
  if(sceKernelGetFreeMemorySize(&free_memory)>=0&&free_memory.size_user>=32u*1024*1024){++palette_stats.direct_requests;return __real_gpu_alloc(SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,bytes,alignment,attributes,uid);}
 }
#endif
#if PVZ_GPU_ARENA
 /* T40: a pixel request becomes an arena extent. The caller's memblock type
  * already carries the placement intent (CDRAM for hot animation pages,
  * USER for plants/menu), so the arena needs no policy API of its own. */
 { void *arena=gpu_arena_alloc((unsigned)type,bytes);
   if(arena){if(uid)*uid=-1;return arena;} }
#endif
 return __real_gpu_alloc(type,bytes,alignment,attributes,uid);
}
#if PVZ_GPU_ARENA
/* 1 KiB palettes never enter the arena: a whole grain for 1 KiB plus the
 * palette compaction pass both assume a real, own memblock. */
void __real_gpu_free(void *ptr,SceUID uid);
void __wrap_gpu_free(void *ptr,SceUID uid){
 if(ptr&&gpu_arena_contains(ptr)){gpu_arena_free(ptr);return;}
 __real_gpu_free(ptr,uid);
}
#endif
#endif


/* Only called inside the texture factory, before any draw can reference the
 * texture. Pixels remain in their original allocation; the public Vita2D
 * palette UID is updated so its normal destructor owns the replacement. */
void texture_memory_compact_palette(vita2d_texture *texture){
#if defined(PVZ_VITA_BUILD) && PVZ_COMPACT_PALETTE
 static int disabled;
 if(disabled||!texture||texture->palette_UID<=0||vita2d_texture_get_format(texture)!=SCE_GXM_TEXTURE_FORMAT_P8_ABGR)return;
 void *old_palette=vita2d_texture_get_palette(texture);SceKernelMemBlockInfo old={0};old.size=sizeof(old);
#if PVZ_GPU_ARENA
 if(gpu_arena_contains(old_palette))return;
#endif
 if(!old_palette||sceKernelGetMemBlockInfoByAddr(old_palette,&old)<0||old.type!=SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW)return;
 SceKernelFreeMemorySizeInfo memory={0};memory.size=sizeof(memory);
 if(sceKernelGetFreeMemorySize(&memory)<0||memory.size_user<32u*1024*1024){++palette_stats.reserve_skips;return;}
 SceUID uid=sceKernelAllocMemBlock("pvz_palette",SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE,4096,NULL);
 if(uid<0){++palette_stats.failures;return;}void *palette=NULL;
 if(sceKernelGetMemBlockBase(uid,&palette)<0||!palette){sceKernelFreeMemBlock(uid);++palette_stats.failures;return;}
 if(sceGxmMapMemory(palette,4096,SCE_GXM_MEMORY_ATTRIB_READ)<0){sceKernelFreeMemBlock(uid);++palette_stats.failures;return;}
 memcpy(palette,old_palette,1024);
 if(sceGxmTextureSetPalette(&texture->gxm_tex,palette)<0){sceGxmUnmapMemory(palette);sceKernelFreeMemBlock(uid);++palette_stats.failures;return;}
 SceUID old_uid=texture->palette_UID;texture->palette_UID=uid;++palette_stats.migrations;
 /* The old block has never been submitted. Unexpected cleanup failure
  * disables further migrations, bounding any leaked block to this one. */
 if(sceGxmUnmapMemory(old_palette)<0){disabled=1;++palette_stats.failures;return;}
 if(sceKernelFreeMemBlock(old_uid)<0){disabled=1;++palette_stats.failures;}else palette_stats.cdram_reclaimed_total+=old.mappedSize;
#else
 (void)texture;
#endif
}

static TextureFactoryStats factory_stats;
#if defined(PVZ_VITA_BUILD) && PVZ_PERF_STATS
static unsigned factory_depth;
#endif
void texture_factory_snapshot(TextureFactoryStats *out){*out=factory_stats;}
unsigned long long texture_factory_begin(void){
#if defined(PVZ_VITA_BUILD) && PVZ_PERF_STATS
 if(factory_depth++)return 0;return sceKernelGetProcessTimeWide();
#else
 return 0;
#endif
}
void texture_factory_end(unsigned long long start){
#if defined(PVZ_VITA_BUILD) && PVZ_PERF_STATS
 if(factory_depth)--factory_depth;
 if(start){unsigned long long elapsed=sceKernelGetProcessTimeWide()-start;factory_stats.us+=elapsed;++factory_stats.calls;if(elapsed>factory_stats.max_us)factory_stats.max_us=elapsed;}
#else
 (void)start;
#endif
}
#if defined(PVZ_VITA_BUILD) && (PVZ_PERF_STATS || PVZ_COMPACT_PALETTE) && !PVZ_ASSET_LOAD_DIAGNOSTICS
vita2d_texture *__real_vita2d_create_empty_texture(unsigned int,unsigned int);
vita2d_texture *__real_vita2d_create_empty_texture_format(unsigned int,unsigned int,SceGxmTextureFormat);
vita2d_texture *__wrap_vita2d_create_empty_texture(unsigned int w,unsigned int h){unsigned long long start=texture_factory_begin();vita2d_texture *t=__real_vita2d_create_empty_texture(w,h);texture_memory_compact_palette(t);texture_ledger_observe(t,TEX_LEDGER_FACTORY);texture_factory_end(start);return t;}
vita2d_texture *__wrap_vita2d_create_empty_texture_format(unsigned int w,unsigned int h,SceGxmTextureFormat format){unsigned long long start=texture_factory_begin();int indexed=format==SCE_GXM_TEXTURE_FORMAT_P8_ABGR;if(indexed)texture_palette_factory_scope(1);vita2d_texture *t=__real_vita2d_create_empty_texture_format(w,h,format);if(indexed)texture_palette_factory_scope(0);texture_memory_compact_palette(t);texture_ledger_observe(t,TEX_LEDGER_FACTORY);texture_factory_end(start);return t;}
#endif

/* T39: bounded observational registry. Only intercepted factories and
 * explicitly observed texture pointers are covered; this is not the allocator. */
#ifdef PVZ_VITA_BUILD
#define LEDGER_SLOTS 2048u
typedef struct {
    const vita2d_texture *ptr;
    TextureMemory memory;
    int kind,scene;
    unsigned char used;
} LedgerEntry;
static LedgerEntry ledger[LEDGER_SLOTS];
static const void *ledger_fonts[64];
static unsigned ledger_overflow,ledger_unobserved_frees;
static int ledger_scene_scope=-1;
static unsigned ledger_hash(const vita2d_texture *ptr) {
    return (unsigned)(((uintptr_t)ptr>>4)*2654435761u)&(LEDGER_SLOTS-1u);
}
static LedgerEntry *ledger_find(const vita2d_texture *ptr,int insert) {
    unsigned start=ledger_hash(ptr);
    for(unsigned k=0;k<LEDGER_SLOTS;k++) {
        LedgerEntry *e=&ledger[(start+k)&(LEDGER_SLOTS-1u)];
        if(e->ptr==ptr)return e;
        if(!e->ptr)return insert?e:NULL;
    }
    return NULL;
}
/* Backward-shift deletion keeps probe chains intact without accumulating
 * tombstones during long high-density animation-cache runs. */
static void ledger_erase(LedgerEntry *entry) {
    const unsigned mask=LEDGER_SLOTS-1u;
    unsigned hole=(unsigned)(entry-ledger);
    memset(&ledger[hole],0,sizeof(ledger[hole]));
    for(unsigned pos=(hole+1u)&mask;ledger[pos].ptr;pos=(pos+1u)&mask){
        unsigned home=ledger_hash(ledger[pos].ptr);
        if(((hole-home)&mask)<((pos-home)&mask)){
            ledger[hole]=ledger[pos];
            memset(&ledger[pos],0,sizeof(ledger[pos]));
            hole=pos;
        }
    }
}
void texture_ledger_observe(const vita2d_texture *texture,int kind) {
    if(!texture || kind<0 || kind>=TEX_LEDGER_KIND_COUNT)return;
    LedgerEntry *e=ledger_find(texture,1);
    if(!e){++ledger_overflow;return;}
    if(!e->ptr) {
        e->used=1;e->ptr=texture;e->scene=-1;e->kind=kind;
        e->memory=texture_memory_allocation(texture);
    } else if(kind==TEX_LEDGER_ASSET && e->kind==TEX_LEDGER_FACTORY) {
        e->kind=TEX_LEDGER_ASSET;
    } else if(kind!=TEX_LEDGER_FACTORY && kind!=TEX_LEDGER_ASSET) {
        if(e->kind==TEX_LEDGER_RETIRING)return;
        if(kind==TEX_LEDGER_GLOBAL && e->kind==TEX_LEDGER_SHARED)return;
        if(kind==TEX_LEDGER_SCENE && e->kind!=TEX_LEDGER_ASSET &&
           e->kind!=TEX_LEDGER_FACTORY && e->kind!=TEX_LEDGER_SCENE)return;
        e->kind=kind;
    }
}
void texture_ledger_scene_scope(int scene){ledger_scene_scope=scene;}
void texture_ledger_scene_observe(const vita2d_texture *texture) {
    if(!texture || ledger_scene_scope<0 || ledger_scene_scope>=TEX_LEDGER_SCENE_COUNT)return;
    texture_ledger_observe(texture,TEX_LEDGER_SCENE);
    LedgerEntry *e=ledger_find(texture,0);
    if(e&&e->kind==TEX_LEDGER_SCENE) {
        if(e->scene==-1)e->scene=ledger_scene_scope;
        else if(e->scene!=ledger_scene_scope)e->scene=-2;
    }
}
void texture_ledger_font_observe(const void *font) {
    if(!font)return;
    int vacant=-1;
    for(int i=0;i<64;i++){
        if(ledger_fonts[i]==font)return;
        if(!ledger_fonts[i]&&vacant<0)vacant=i;
    }
    if(vacant>=0)ledger_fonts[vacant]=font;else ++ledger_overflow;
}
static void ledger_add(TextureLedgerGroup *g,const LedgerEntry *e) {
    ++g->textures;
    if(e->memory.estimated) {
        ++g->estimated_count;g->estimated_bytes+=e->memory.total;
    } else {
        g->cdram+=e->memory.cdram;g->user_gpu+=e->memory.other;
    }
}
void texture_ledger_snapshot(TextureLedgerSnapshot *out) {
    if(!out)return;
    memset(out,0,sizeof(*out));
    for(unsigned i=0;i<LEDGER_SLOTS;i++)if(ledger[i].ptr) {
        LedgerEntry *e=&ledger[i];
        ledger_add(&out->total,e);
        ledger_add(&out->kind[e->kind],e);
        if(e->kind==TEX_LEDGER_SCENE&&e->scene>=0&&e->scene<TEX_LEDGER_SCENE_COUNT)
            ledger_add(&out->scene[e->scene],e);
    }
    for(unsigned i=0;i<64;i++)if(ledger_fonts[i])++out->fonts;
    out->overflow=ledger_overflow;
    out->unobserved_frees=ledger_unobserved_frees;
}
void __real_vita2d_free_texture(vita2d_texture *);
void __wrap_vita2d_free_texture(vita2d_texture *texture) {
    if(texture) {
        LedgerEntry *e=ledger_find(texture,0);
        if(e)ledger_erase(e);
        else ++ledger_unobserved_frees;
    }
    __real_vita2d_free_texture(texture);
}
void __real_vita2d_free_font(vita2d_font *);
void __wrap_vita2d_free_font(vita2d_font *font) {
    if(font)for(unsigned i=0;i<64;i++)if(ledger_fonts[i]==font){
        ledger_fonts[i]=NULL;break;
    }
    __real_vita2d_free_font(font);
}
#else
void texture_ledger_observe(const vita2d_texture *t,int k){(void)t;(void)k;}
void texture_ledger_scene_scope(int s){(void)s;}
void texture_ledger_scene_observe(const vita2d_texture *t){(void)t;}
void texture_ledger_font_observe(const void *f){(void)f;}
void texture_ledger_snapshot(TextureLedgerSnapshot *out){if(out)memset(out,0,sizeof(*out));}
#endif

#ifdef PVZ_VITA_BUILD
/* Ask the kernel for exact-size CDRAM blocks and watch size_cdram before and
 * after. libvita2d's get_aligned_size() rounds CDRAM to 256 KiB, so every
 * page texture costs a full block regardless of its real pixel size. That
 * rounding could be either a libvita2d convention or a physical allocation
 * granularity; the free-counter delta tells the two apart without touching
 * any shipping allocation path. Read-only experiment: every block is freed
 * before returning, and nothing is registered in the texture ledger. */
void texture_memory_probe_granularity(void (*log_fn)(const char *, ...)) {
    /* P0 granularity sweep. Question: is the 256 KiB step applied by
     * libvita2d's get_aligned_size(), or by sceKernelAllocMemBlock itself?
     *
     * Evidence hierarchy, strongest first:
     *   1. info.mappedSize from sceKernelGetMemBlockInfoByAddr -- what the
     *      kernel says the block actually occupies. Immune to free-memory
     *      noise and to other allocations happening around us.
     *   2. base address low bits -- if every 16 KiB request lands on a
     *      256 KiB boundary, the granularity is physical.
     *   3. size_cdram delta -- only a cross-check, it drifts with unrelated
     *      allocations, so it must never decide the verdict alone.
     *
     * Sizes are fixed (16/64/128/256/512 KiB) so one run covers the whole
     * range; the config only controls block count and repeat rounds.
     * Trigger file ux0:data/PVZH/gpu_gran_probe.txt, e.g. "8 3". */
    if (!log_fn) return;
    FILE *cfg = fopen("ux0:data/PVZH/gpu_gran_probe.txt", "rb");
    if (!cfg) return;
    unsigned blocks = 8, rounds = 3;
    { char line[64] = {0};
      if (fgets(line, sizeof(line), cfg)) {
          unsigned a = 0, b = 0;
          int got = sscanf(line, "%u %u", &a, &b);
          if (got >= 1 && a >= 1 && a <= 16) blocks = a;
          if (got >= 2 && b >= 1 && b <= 8) rounds = b;
      }
      fclose(cfg);
    }
    static const unsigned kSizes[] = { 16u, 64u, 128u, 256u, 512u };
    const unsigned kCount = (unsigned)(sizeof(kSizes) / sizeof(kSizes[0]));

    SceKernelFreeMemorySizeInfo m = {0};
    m.size = sizeof(m);
    if (sceKernelGetFreeMemorySize(&m) < 0) { log_fn("GPU_GRAN probe=abort reason=no_free_query\n"); return; }
    log_fn("GPU_GRAN probe=start blocks=%u rounds=%u cdram_free=%u user_free=%u\n",
           blocks, rounds, m.size_cdram, m.size_user);

    /* Warm-up: the very first CDRAM allocation after vita2d_init can pull in
     * allocator bookkeeping. Do one throwaway cycle so round 0 is comparable
     * with later rounds instead of being an outlier. */
    { SceUID w = sceKernelAllocMemBlock("pvz_gran_warm",
          SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, 256u * 1024u, NULL);
      if (w >= 0) sceKernelFreeMemBlock(w); }

    unsigned s;
    for (s = 0; s < kCount; s++) {
        const unsigned want = kSizes[s] * 1024u;
        unsigned r;
        unsigned ok_rounds = 0, fail_total = 0;
        unsigned mapped_min = 0xFFFFFFFFu, mapped_max = 0;
        unsigned align_or = 0;                 /* OR of low 18 bits across bases */
        int charge_min = 0x7FFFFFFF, charge_max = -0x7FFFFFFF;
        for (r = 0; r < rounds; r++) {
            SceUID uid[16];
            unsigned ok = 0, fail = 0;
            SceKernelFreeMemorySizeInfo before = {0};
            before.size = sizeof(before);
            if (sceKernelGetFreeMemorySize(&before) < 0) break;
            unsigned i;
            for (i = 0; i < blocks; i++) {
                SceUID id = sceKernelAllocMemBlock("pvz_gran_probe",
                    SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, want, NULL);
                if (id < 0) { ++fail; continue; }
                void *base = NULL;
                if (sceKernelGetMemBlockBase(id, &base) < 0 || !base) {
                    sceKernelFreeMemBlock(id); ++fail; continue;
                }
                SceKernelMemBlockInfo info = {0};
                info.size = sizeof(info);
                unsigned mapped = want;
                if (sceKernelGetMemBlockInfoByAddr(base, &info) >= 0 && info.mappedSize)
                    mapped = (unsigned)info.mappedSize;
                if (mapped < mapped_min) mapped_min = mapped;
                if (mapped > mapped_max) mapped_max = mapped;
                align_or |= (unsigned)((uintptr_t)base & 0x3FFFFu);
                uid[ok++] = id;
            }
            SceKernelFreeMemorySizeInfo after = {0};
            after.size = sizeof(after);
            int after_free = sceKernelGetFreeMemorySize(&after) >= 0 ? (int)after.size_cdram
                                                                     : (int)before.size_cdram;
            if (ok) {
                int per = ((int)before.size_cdram - after_free) / (int)ok;
                if (per < charge_min) charge_min = per;
                if (per > charge_max) charge_max = per;
                ++ok_rounds;
            }
            fail_total += fail;
            for (i = 0; i < ok; i++) sceKernelFreeMemBlock(uid[i]);
            SceKernelFreeMemorySizeInfo back = {0};
            back.size = sizeof(back);
            if (sceKernelGetFreeMemorySize(&back) >= 0 &&
                (int)back.size_cdram < (int)before.size_cdram - 65536)
                log_fn("GPU_GRAN req=%u round=%u leak_hint held=%d\n", want, r,
                       (int)before.size_cdram - (int)back.size_cdram);
        }
        if (mapped_min == 0xFFFFFFFFu) mapped_min = 0;
        const char *verdict;
        if (fail_total && !ok_rounds)            verdict = "rejected";
        else if (mapped_min >= 262144u)          verdict = "physical_rounding";
        else if (mapped_max <= want + 4096u)     verdict = "allocator_only";
        else if (mapped_max > want + 4096u)      verdict = "partial_rounding";
        else                                     verdict = "unclear";
        log_fn("GPU_GRAN req=%u ok_rounds=%u fail=%u mapped_min=%u mapped_max=%u "
               "align_low18_or=%u charge_min=%d charge_max=%d verdict=%s\n",
               want, ok_rounds, fail_total, mapped_min, mapped_max,
               align_or, charge_min, charge_max, verdict);
    }
    log_fn("GPU_GRAN probe=done\n");
}
#else
void texture_memory_probe_granularity(void (*log_fn)(const char *, ...)) { (void)log_fn; }
#endif
