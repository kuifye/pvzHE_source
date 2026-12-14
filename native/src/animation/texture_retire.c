#include "texture_retire.h"
#include "../rendering/texture_memory.h"
#include <string.h>
#ifdef PVZ_VITA_BUILD
#include <psp2/kernel/processmgr.h>
#endif
#define RETIRED_LIMIT 16
#define RETIRED_BATCH_COUNT 8
#define RETIRED_BATCH_BYTES (4u * 1024u * 1024u)
#define RETIRED_MAX_AGE 30
static vita2d_texture *retired[RETIRED_LIMIT];
static unsigned retired_count, age;
static unsigned long long retired_bytes;
static TextureRetireStats stats;

void texture_retire_stats(TextureRetireStats *out) {
    if(!out)return;
    *out=stats;
}
int texture_retire(vita2d_texture *texture, unsigned long long hint_bytes) {
    if(!texture)return 1;
    if(retired_count==RETIRED_LIMIT) {
        ++stats.queue_full;
        return 0;
    }
    /* Never count a submitted texture as physically free at logical eviction.
     * The global cache budget therefore includes both resident and pending. */
    TextureMemory memory=texture_memory_allocation(texture);
    unsigned long long actual=memory.total?memory.total:hint_bytes;
    if(memory.estimated)++stats.estimated_allocations;
    retired[retired_count++]=texture;
    texture_ledger_observe(texture,TEX_LEDGER_RETIRING);
    retired_bytes+=actual;
    ++stats.queued;
    return 1;
}
unsigned long long texture_retire_pending_bytes(void){return retired_bytes;}
void texture_retire_flush(void) {
    if(!retired_count)return;
    unsigned long long elapsed=0;
#ifdef PVZ_VITA_BUILD
    unsigned long long started=sceKernelGetProcessTimeWide();
#endif
    vita2d_wait_rendering_done();
#ifdef PVZ_VITA_BUILD
    elapsed=sceKernelGetProcessTimeWide()-started;
#endif
    stats.wait_us+=elapsed;
    if(elapsed>stats.wait_max_us)stats.wait_max_us=elapsed;
    ++stats.flushes;
    stats.freed_textures+=retired_count;
    stats.freed_bytes+=retired_bytes;
    for(unsigned i=0;i<retired_count;i++)vita2d_free_texture(retired[i]);
    retired_count=0;retired_bytes=0;age=0;
}
void texture_retire_owned(vita2d_texture **texture) {
    if (!*texture) return;
    if (!texture_retire(*texture, 0)) {
        texture_retire_flush();
        (void)texture_retire(*texture, 0);
    }
    *texture = NULL;
}

static void flush_due(unsigned frame_age) {
    if(retired_count>=RETIRED_BATCH_COUNT ||
       retired_bytes>=RETIRED_BATCH_BYTES || frame_age>=RETIRED_MAX_AGE)
        texture_retire_flush();
}
void texture_retire_before_draw(void) {
    /* Wait for prior submissions only. Never queue another whole lawn before
     * a fence already due from update/prepare. Age advances only at frame end. */
    if(retired_count)flush_due(age+1u);
}
void texture_retire_finish_frame(void) {
    if(retired_count)flush_due(++age);
}
