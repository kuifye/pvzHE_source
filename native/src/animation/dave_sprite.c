#include "asset_path.h"
#include <stdio.h>
#include <string.h>
#include "dave_sprite.h"
#include "png_sprite_cache.h"
#include "animation_data_path.h"
#include "texture_retire.h"
#include "texture_memory.h"
static vita2d_texture *fallback;
static int prepared;
static struct {DaveClip clip;int frame,valid;} last;
void dave_sprite_prepare(void){
    prepared=1;
    if(!fallback){
        char path[256];
        if(animation_data_path(path,sizeof(path),"assets/game/npc/dave/CrazyDave_Fallback.png"))
            fallback=asset_load_png(path);
    }
    for(int i=0;i<DAVE_CLIP_COUNT;i++){
        char page[160];const char *dot=strrchr(DAVE_CLIPS[i].file,'.');
        if(dot){
            int n=snprintf(page,sizeof(page),"%.*s__part000.png",(int)(dot-DAVE_CLIPS[i].file),DAVE_CLIPS[i].file);
            if(n>0 && n<(int)sizeof(page))
                (void)png_sprite_texture_urgent(page,DAVE_CLIPS[i].frames<4?DAVE_CLIPS[i].frames:4);
        }
    }
}
vita2d_texture *dave_sprite_page(const DaveClip *clip,int frame,int *local,int *count){
    *local=0;*count=0;if(!clip || clip->frames<=0)return NULL;
    if(!prepared)dave_sprite_prepare();
    if(frame<0)frame=0;if(frame>=clip->frames)frame=clip->frames-1;
    int shown=0;
    vita2d_texture *t=png_sprite_page_aligned(clip->file,clip->frames,frame,local,count,&shown,1);
    if(t && *count>0){last.clip=*clip;last.frame=shown;last.valid=1;}
    else if(last.valid){
        t=png_sprite_page_cached(last.clip.file,last.clip.frames,last.frame,local,count);
    }
    if(!t || *count<=0){t=fallback;*local=0;*count=t?1:0;}
    if(t){
        /* Every returned page, including recycled allocations and fallback,
         * must use the same filtering in shop and campaign dialogue. */
        vita2d_texture_set_filters(t,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
        png_sprite_cache_mark_draw(t);
    }
    return t;
}

void dave_sprite_release(void) {
    texture_retire_owned(&fallback);
    prepared = last.valid = 0;
}

#include "dave_shop_clips.h"
static vita2d_texture *shop_fallback;
static int shop_prepared;
static struct {DaveClip clip;int frame,valid;} shop_last;
static int shop_animation_page(const char *key, const void *context) {
    (void)context;
    return !strncmp(key, "npc/dave/DaveShop_", sizeof("npc/dave/DaveShop_") - 1) ||
           !strncmp(key, DAVE_SHOP_BUBBLE_FILE, sizeof(DAVE_SHOP_BUBBLE_FILE) - 1);
}

void dave_shop_sprite_release(void) {
    texture_retire_owned(&shop_fallback);
    shop_prepared = shop_last.valid = 0;
    png_sprite_cache_drop_matching(shop_animation_page, NULL);
}

void dave_shop_sprite_request_idle(void) {
    const DaveClip *idle = &DAVE_SHOP_CLIPS[DAVE_CLIP_IDLE];
    png_sprite_page_request_ex(idle->file, idle->frames, 0, 0);
    (void)png_sprite_texture(DAVE_SHOP_BUBBLE_FILE, 1);
}

int dave_shop_sprite_prepare(int speculative) {
    if (shop_prepared || (speculative && !texture_memory_can_preload(1024ULL * 1024, NULL)))
        return 0;
    shop_prepared = 1;
    char path[256];
    if (animation_data_path(path, sizeof(path), "assets/game/npc/dave/DaveShopFallback.png"))
        shop_fallback = asset_load_png(path);
    dave_shop_sprite_request_idle();
    return 1;
}
vita2d_texture *dave_shop_sprite_page(const DaveClip *clip,int frame,int *local,int *count){
    *local=0;*count=0;if(!clip || clip->frames<=0)return NULL;
    if(frame<0)frame=0;if(frame>=clip->frames)frame=clip->frames-1;
    int shown=0;
    vita2d_texture *t=png_sprite_page_aligned(clip->file,clip->frames,frame,local,count,&shown,1);
    if(t && *count>0){shop_last.clip=*clip;shop_last.frame=shown;shop_last.valid=1;}
    else if(shop_last.valid){
        t=png_sprite_page_cached(shop_last.clip.file,shop_last.clip.frames,shop_last.frame,local,count);
    }
    if(!t || *count<=0){t=shop_fallback;*local=0;*count=t?1:0;}
    if(t){
        /* Every returned page, including recycled allocations and shop_fallback,
         * must use the same filtering in shop and campaign dialogue. */
        vita2d_texture_set_filters(t,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
        png_sprite_cache_mark_draw(t);
    }
    return t;
}
