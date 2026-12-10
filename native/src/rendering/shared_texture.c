#include "shared_texture.h"
#include "asset_path.h"
#include "texture_memory.h"
#include "sprite_desaturate.h"
#include "../animation/texture_retire.h"
#include <string.h>

/* Static metadata only: ~32 KiB, no runtime heap allocation. Exact-path
 * equality is deliberate; future normalization must be separately reviewed. */
#define SHARED_TEXTURE_LIMIT 160
#define SHARED_PATH_LIMIT 192
typedef struct {
    char path[SHARED_PATH_LIMIT];
    vita2d_texture *texture;
    unsigned refs;
    unsigned char variant;
    TextureMemory allocation;
} SharedEntry;
static SharedEntry entries[SHARED_TEXTURE_LIMIT];
static SharedTextureStats counters;

vita2d_texture *shared_texture_acquire(const char *path,int variant) {
    if(!path || !*path || (variant!=SHARED_TEXTURE_COLOR &&
                           variant!=SHARED_TEXTURE_GRAY))return NULL;
    size_t len=strlen(path);
    if(len>=SHARED_PATH_LIMIT){++counters.failures;return NULL;}
    int vacant=-1;
    for(int i=0;i<SHARED_TEXTURE_LIMIT;i++){
        SharedEntry *e=&entries[i];
        if(e->texture && e->variant==(unsigned char)variant &&
           !strcmp(e->path,path)) {
            ++e->refs;
            ++counters.cache_hits;
            return e->texture;
        }
        if(!e->texture&&vacant<0)vacant=i;
    }
    if(vacant<0){++counters.table_full;return NULL;}
    /* Only newly-created, not-yet-submitted textures can be modified. */
    vita2d_texture *texture=asset_load_png(path);
    if(!texture){++counters.failures;return NULL;}
    if(variant==SHARED_TEXTURE_GRAY &&
       !sprite_desaturate_texture(texture,SPRITE_DESATURATE_FULL)){
        vita2d_free_texture(texture);
        ++counters.failures;
        return NULL;
    }
    SharedEntry *e=&entries[vacant];
    memcpy(e->path,path,len+1);
    e->texture=texture;
    e->refs=1;
    e->variant=(unsigned char)variant;
    e->allocation=texture_memory_allocation(texture);
    texture_ledger_observe(texture,TEX_LEDGER_SHARED);
    ++counters.loads;
    return texture;
}
void shared_texture_release(vita2d_texture **slot) {
    if(!slot||!*slot)return;
    vita2d_texture *texture=*slot;
    *slot=NULL;
    for(int i=0;i<SHARED_TEXTURE_LIMIT;i++){
        SharedEntry *e=&entries[i];
        if(e->texture!=texture)continue;
        if(e->refs>1){--e->refs;return;}
        /* This is the last owner. Remove the key BEFORE retirement so the
         * next acquisition cannot borrow a texture queued for destruction. */
        unsigned long long bytes=e->allocation.total;
        memset(e,0,sizeof(*e));
        if(!texture_retire(texture,bytes)){
            texture_retire_flush();
            if(!texture_retire(texture,bytes)){
                /* Defensive fallback: do not free an in-flight GPU source. */
                vita2d_wait_rendering_done();
                vita2d_free_texture(texture);
            }
        }
        ++counters.retired;
        return;
    }
    /* Unknown pointers are not owned by this table; do not double-free. */
    ++counters.unknown_releases;
}
void shared_texture_stats(SharedTextureStats *out) {
    if(!out)return;
    *out=counters;
    out->live_textures=0;
    out->active_refs=0;
    out->cdram_bytes=0;
    out->user_gpu_bytes=0;
    out->total_bytes=0;
    out->estimated_allocations=0;
    for(int i=0;i<SHARED_TEXTURE_LIMIT;i++)if(entries[i].texture) {
        const SharedEntry *e=&entries[i];
        ++out->live_textures;
        out->active_refs+=e->refs;
        out->cdram_bytes+=e->allocation.cdram;
        out->user_gpu_bytes+=e->allocation.other;
        out->total_bytes+=e->allocation.total;
        out->estimated_allocations+=(unsigned)(e->allocation.estimated!=0);
    }
}
