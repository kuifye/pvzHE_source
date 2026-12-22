"""Exercise the real DolphiSN picker and capture special-strip draw commands."""
import os
from pathlib import Path
import subprocess as sp
import sys
import tempfile

native = Path(__file__).resolve().parents[1]
src = native / "src"
probe = r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "zombie_sprite.c"
static SpriteQuadCommand q;
static int callbacks;
void sprite_quad_submit(const SpriteQuadCommand *cmd){q=*cmd;callbacks++;}
void png_sprite_cache_workset_timing(int loop,float fps){}
void png_sprite_cache_workset_layer(const char *p,int n,int f,int gray){}
void sprite_draw_stats_record(const vita2d_texture *tex,int plant){}
int vita2d_texture_get_width(const vita2d_texture *t){return 329;}
int vita2d_texture_get_height(const vita2d_texture *t){return 272;}
vita2d_texture *png_sprite_page_aligned(const char *p,int n,int f,int *lf,int *pf,int *df,int near){
    assert(!near && f>=0 && f<n);
    *lf=0;*pf=1;*df=f;return (vita2d_texture*)(void*)&q;
}
static int find_type(const char *name){
    for(int i=0;i<ZS_COUNT;i++)if(ZSPR[i].folder&&!strcmp(name,ZSPR[i].folder))return i;
    abort();
}
static void check(int type,int st,int f,int mirror,float size,float ax,float ay){
    float h=ZSPR[type].ref_h*size;
    int before=callbacks;
    assert(draw_dolphin_state(type,400,320-h,h,st,(f+.01f)/12.f,mirror));
    assert(callbacks==before+1 && mirror==q.mirrored);
    assert(fabsf(q.x+(mirror?-1:1)*ax*q.scale_x-400)<1.01f);
    assert(fabsf(q.y+ay*q.scale_y-320)<1.01f);
}
int main(void){
    int id=find_type("ZombieDolphiSN"),rider=find_type("ZombieDolphinrider");
    for(int mount=0;mount<2;mount++)for(int wet=0;wet<2;wet++){
        zombie_sprite_set_pool(wet);zombie_sprite_set_dolphin(mount);
        for(int v=0;v<6;v++)for(int arm=0;arm<2;arm++){
            int w=arm?ZS_WALK_NOARM:ZS_WALK,e=arm?ZS_EAT_NOARM:ZS_EAT;
            const char *walk=mount?"_DolphinWalk.png":wet?"_SwimWalk.png":"_Walk.png";
            assert(strstr(zs_pick(id,w,v)->file,walk));
            assert(strstr(zs_pick(id,e,v)->file,wet?"_SwimEat.png":"_Eat.png"));
            float x,y;dolphisn_anchor(id,w,0,&x,&y);
            if(wet&&!mount)assert(x==195.5f && y==135);
            else assert(y==195);
            dolphisn_anchor(id,e,0,&x,&y);
            if(wet)assert(x==181 && y==143);
            else assert(y==195);
        }
    }
    float unit=ZSPR[id].ref_h/ZSPR[id].world_h;
    for(int flip=0;flip<2;flip++)for(int i=1;i<=3;i++){
        float size=.5f*i;
        check(id,ZS_DOLPHIN_JUMP_IN,0,flip,size,188.5f,195);
        check(id,ZS_DOLPHIN_JUMP_IN,26,flip,size,136+64*unit,242);
        for(int f=0;f<5;f++)check(id,ZS_DOLPHIN_RUN,f,flip,size,136,242);
        check(id,ZS_DOLPHIN_JUMP,0,flip,size,136,242);
        check(id,ZS_DOLPHIN_JUMP,22,flip,size,23+104*unit,186);
        check(id,ZS_DOLPHIN_UP_EAT,0,flip,size,195.5f,135);
        check(id,ZS_DOLPHIN_UP_EAT,11,flip,size,181,143);
        check(rider,ZS_DOLPHIN_RUN,2,flip,size,ZSPR[rider].ref_cx,ZSPR[rider].foot_y);
    }
    printf("PASS DolphiSN: 48 clip combinations, %d draw commands, mirrors, scales and ordinary rider control\n",callbacks);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/"dolphisn"
    inc=[src, native/"pc/perf/platform/include"]+[p for p in src.iterdir() if p.is_dir()]
    flags = ["-fsanitize=address,undefined","-fno-omit-frame-pointer"] if os.getenv("SANITIZE") else []
    sp.run([os.getenv("CC","cc"),"-std=gnu11","-O1","-Wno-comment","-ffunction-sections",
            "-fdata-sections","-Wl,-dead_strip" if sys.platform=="darwin" else "-Wl,--gc-sections",
            *flags,*["-I"+str(p) for p in inc],"-x","c","-",src/"animation/animation_clip.c",
            "-lm","-o",exe],input=probe,text=True,check=True)
    sp.run([exe],cwd=tmp,check=True)
