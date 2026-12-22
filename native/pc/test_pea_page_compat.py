"""Exercise three-pea clip timing and the real page -> strip -> Walk decision."""
from pathlib import Path
import os
import subprocess
import tempfile

native = Path(__file__).resolve().parents[1]
anim = native / "src/animation"
sprite = (anim/"zombie_sprite.c").read_text(encoding="utf-8")
cache = (anim/"png_sprite_cache.c").read_text(encoding="utf-8")


def function(src, signature):
    i = src.index(signature)
    return src[i:src.index("\n}", i)+2] + "\n"


code = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "zombie_sprite.h"
#include "zombie_balloon_clips.h"
#include "zombie_pea_clips.h"
#include "png_sprite_cache.h"
#include "zombie_pose_atomic.h"
#define ZS_COUNT 1
#define CACHE_STAT(...) ((void)0)
#define png_sprite_cache_workset_timing(...) ((void)0)
#define png_sprite_cache_workset_texture(...) ((void)0)
#define png_sprite_cache_workset_layer(...) ((void)0)
#define png_sprite_cache_note_atomic_wait(...) ((void)0)
static const struct { const char *folder;float ref_cx,foot_y; } ZSPR[]={
    {"ZombieNormalThreePeater",96,119}
};
static float g_zs_sx=1, g_zs_sy=1;
static int g_zs_pose_complete, displayed;
static float zs_ref_h(int type){return 160;}
enum { STRIP=8 };
static const ZBClip *current;
static int pages[STRIP+1], pending[STRIP+1];
struct vita2d_texture { int unused; };
static vita2d_texture tex;
int vita2d_texture_get_width(const vita2d_texture *t){return 1024;}
int vita2d_texture_get_height(const vita2d_texture *t){return 180;}
static int page_format(char *dst, size_t n, const char *path,int page){
    assert(!strcmp(path,current->file) && page>=0 && page<STRIP);
    return snprintf(dst,n,"part%d",page);
}
static void page_key(char *dst,size_t n,const char *rel,int gray){
    assert(!gray);snprintf(dst,n,"%s",rel);
}
static int slot(const char *key){
    if(!strcmp(key,current->file))return STRIP;
    assert(!strncmp(key,"part",4) && key[4]>='0' && key[4]<='7');
    return key[4]-'0';
}
static vita2d_texture *lookup(const char *key, int *known){
    int state=pages[slot(key)];
    *known=state!=PNG_PAGE_PENDING;
    return state==PNG_PAGE_RESIDENT ? &tex : NULL;
}
static void request(const char *key,int frames,int urgent){
    assert(frames==(slot(key)==STRIP?current->frames:4));
    pending[slot(key)]=1;
}
static int zb_draw_strip(const ZBClip *c,int frame,float x,float y,float sx,float sy,int mirror){
    assert(c==current);displayed=frame;return 1;
}
"""
for sig in ("static vita2d_texture *texture_request(", "static vita2d_texture *page_aligned_impl(",
            "static vita2d_texture *page_cached_impl(", "vita2d_texture *png_sprite_page_cached(",
            "void png_sprite_page_request_ex(", "int png_sprite_page_state(",
            "vita2d_texture *png_sprite_page_exact_ex("):
    code += function(cache, sig)
code += function(sprite,"static int zb_strip_ready(")
code += function(sprite,"static int draw_pea_state(")
dispatch = sprite.index("if (st == ZS_PEA_IDLE || st == ZS_PEA_ATTACK) {")
code += r"""
static int render(int st,int frame){
    const int type=0,facing_right=0;
    float cx=10,top=0,h=160,anim_t=(frame+.1f)/12;
    g_zs_pose_complete=0;displayed=-1;
""" + sprite[dispatch:sprite.index("\n    }",dispatch)+6] + r"""
    /* The real dispatch must change just the state, never the character. */
    assert(type==0 && st==ZS_WALK);return 0;
}
static void reset(void){memset(pages,0,sizeof pages);memset(pending,0,sizeof pending);}
int main(void){
    for(int k=0;k<2;k++){
        int st=k ? ZS_PEA_ATTACK : ZS_PEA_IDLE;
        current=k ? &ZPEA[0].attack : &ZPEA[0].idle;
        for(int i=0;i<current->frames;i++){
            int idx=i/4;
            reset();
            /* Retryable stalls remain pending, and nearby pages are never borrowed. */
            pages[idx^1]=PNG_PAGE_RESIDENT;
            for(int t=0;t<3;t++){
                assert(render(st,i) && displayed==-1 && !g_zs_pose_complete);
                assert(pending[idx] && !pending[STRIP]);
            }
            pages[idx]=PNG_PAGE_ABSENT;pending[idx]=0;
            assert(render(st,i) && displayed==-1 && pending[STRIP]);
            pages[STRIP]=PNG_PAGE_ABSENT;pending[STRIP]=0;
            assert(!render(st,i) && !pending[idx] && !pending[STRIP]);
            /* Older packs may carry just an unsplit animation. */
            pages[STRIP]=PNG_PAGE_RESIDENT;
            assert(render(st,i) && displayed==i && g_zs_pose_complete);
            reset();pages[idx]=PNG_PAGE_RESIDENT;
            assert(render(st,i) && displayed==i && g_zs_pose_complete);
            assert(!pending[idx] && !pending[STRIP]);
        }
    }
    puts("PASS three-pea: all 29 idle + 13 attack frames, retry, legacy strip, same-role Walk and exact pages");
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/"pea"
    flags = ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"] if os.environ.get("SANITIZE") else []
    subprocess.run([os.getenv("CC","cc"),"-std=gnu11","-O1",*flags,"-I",anim,
                    "-I",native/"pc/perf/platform/include","-x","c","-",
                    anim/"animation_clip.c","-lm","-o",exe],input=code,text=True,check=True)
    subprocess.run([exe],cwd=tmp,check=True)
