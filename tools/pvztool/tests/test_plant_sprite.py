"""Host check of the plant animation's page selection and fallback."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
from pvztool.paths import ROOT

HEADER = r"""
#ifndef TEST_VITA2D_H
#define TEST_VITA2D_H
/* v164：补齐 v140/v163 之后 plant_sprite.c 真正用到的绘制原语。此前桩里只有
 * part_scale，而实现早已全部走 tint 孪生 + 顶点镜像，于是这个用例从 v140
 * 起就一直编译失败（红着没人看，等于白丢一层覆盖）。 */
#define RGBA8(r,g,b,a) ((unsigned int)(((a)<<24)|((b)<<16)|((g)<<8)|(r)))
#define SCE_GXM_PRIMITIVE_TRIANGLE_STRIP 4
typedef struct {int dummy;} vita2d_texture;
typedef struct {float x,y,z,u,v;} vita2d_texture_vertex;
int vita2d_texture_get_width(const vita2d_texture *);
int vita2d_texture_get_height(const vita2d_texture *);
void vita2d_draw_texture_part_scale(const vita2d_texture*,float,float,float,float,float,float,float,float);
void vita2d_draw_texture_tint_part_scale(const vita2d_texture*,float,float,float,float,float,float,float,float,unsigned int);
void vita2d_draw_texture_part_tint_scale_rotate(const vita2d_texture*,float,float,float,float,float,float,float,float,float,unsigned int);
void *vita2d_pool_memalign(unsigned int,unsigned int);
void vita2d_draw_array_textured(const vita2d_texture*,int,vita2d_texture_vertex*,unsigned int,unsigned int);
#endif
"""
PROBE = r"""
#include <assert.h>
#include <math.h>
#include <string.h>
#include "plant_sprite.h"
#include "png_sprite_cache.h"
static vita2d_texture texture;
static int requested=-1, draw_count=0, missing=0, action_selected=0, split_ready=0, split_rear_ready=0;
static float dx,dy,sx;
vita2d_texture *png_sprite_page(const char *path,int frames,int frame,int *local,int *count) {
    assert((!strcmp(path,"plants_anim/PeaShooterSingle/Idle.png") && frames==25) ||
           (!strcmp(path,"plants_anim/PeaShooterSingle/Fire.png") && frames==25) ||
           (!strcmp(path,"plants_anim/SplitPea/Idle.png") && frames==25) ||
           (!strcmp(path,"plants_anim/SplitPea/Fire.png") && frames==25) ||
           (!strcmp(path,"plants_anim/Gloompult/Idle.png") && frames==19) ||
           (!strcmp(path,"plants_anim/Gloompult/Fire.png") && frames==31) ||
           (!strcmp(path,"plants_anim/Gloompult/Attack.png") && frames==31));
    action_selected = strstr(path,"/Fire.png") || strstr(path,"/Attack.png");
    requested=frame; *local=frame%4; *count=(frames-frame<4 && frame/4==(frames-1)/4) ? frames-(frame/4)*4 : 4;
    return missing ? 0 : &texture;
}
vita2d_texture *png_sprite_page_aligned(const char *path,int frames,int frame,int *local,int *count,int *shown,int nearest) {
    (void)path;(void)frames;(void)frame;(void)local;(void)count;(void)shown;(void)nearest;return 0;
}
vita2d_texture *png_sprite_page_cached(const char *path,int frames,int frame,int *local,int *count) {
    (void)path;(void)frames;requested=frame;*local=frame%4;*count=4;
    return split_ready && (!strstr(path,"Back") || split_rear_ready) ? &texture : 0;
}
/* v164：v135 引入的灰态变体入口，探针一直没提供实现 —— 链接在 split_page /
 * prefetch 上断掉，这个用例自那以后就没真正跑起来过。灰态与本用例无关，
 * 直接转调非灰版即可。 */
vita2d_texture *png_sprite_page_ex(const char *path,int frames,int frame,int *local,int *count,int desaturate) {
    (void)desaturate;return png_sprite_page(path,frames,frame,local,count);
}
vita2d_texture *png_sprite_page_cached_ex(const char *path,int frames,int frame,int *local,int *count,int desaturate) {
    (void)desaturate;return png_sprite_page_cached(path,frames,frame,local,count);
}
void png_sprite_page_request_ex(const char *path,int frames,int frame,int desaturate) {
    /* 只是「排进解码队列」，不取页、也不参与本用例的路径白名单。 */
    (void)path;(void)frames;(void)frame;(void)desaturate;
}
int vita2d_texture_get_width(const vita2d_texture *t) { (void)t; return requested==24?72:288; }
int vita2d_texture_get_height(const vita2d_texture *t) { (void)t; return 71; }
void vita2d_draw_texture_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,
                                   float w,float h,float xs,float ys) {
    (void)t;(void)ty;(void)w;(void)h;(void)ys;draw_count++;dx=x;dy=y;sx=tx;assert(xs>0);
}
/* v140 起实现全部走 tint 孪生，白色 = 原函数；计数与位置记录必须跟着搬到这里。 */
void vita2d_draw_texture_tint_part_scale(const vita2d_texture *t,float x,float y,float tx,float ty,
                                         float w,float h,float xs,float ys,unsigned int tint) {
    (void)t;(void)ty;(void)w;(void)h;(void)ys;(void)tint;
    draw_count++;dx=x;dy=y;sx=tx;assert(xs>0);
}
void vita2d_draw_texture_part_tint_scale_rotate(const vita2d_texture *t,float x,float y,
                                                float tx,float ty,float w,float h,
                                                float xs,float ys,float angle,unsigned int tint) {
    (void)t;(void)x;(void)y;(void)tx;(void)ty;(void)w;(void)h;(void)xs;(void)ys;
    (void)angle;(void)tint;
}
/* 镜像分支只在 facing_left=1 时走；本用例不覆盖，返回 0 让它退回负缩放。 */
void *vita2d_pool_memalign(unsigned int size,unsigned int align) {
    (void)size;(void)align;return 0;
}
void vita2d_draw_array_textured(const vita2d_texture *t,int prim,
                                vita2d_texture_vertex *v,unsigned int n,unsigned int tint) {
    (void)t;(void)prim;(void)v;(void)n;(void)tint;
}
int main(void) {
    assert(!plant_sprite_draw("PlantSunflower",100,200,71,0,0,0));assert(!draw_count);
    assert(plant_sprite_draw("PlantPeaShooterSingle",100,200,71,5.0/12,0,0));
    assert(requested==5 && draw_count==1 && fabsf(dx-64)<.01 && fabsf(dy-129)<.01 && sx==72);
    assert(plant_sprite_draw("PlantPeaShooterSingle",100,200,71,24.0/12,0,0));
    assert(requested==24 && sx==0);
    assert(plant_sprite_draw("PlantPeaShooterSingle",100,200,71,25.0/12,0,0));assert(requested==0);
    assert(plant_sprite_draw("PlantGloompult",100,200,71,7.0/12,0,0));
    assert(requested==7);
    assert(plant_sprite_draw("PlantGloompult",100,200,71,19.0/12,0,0));
    assert(requested==0);
    assert(plant_sprite_draw("PlantPeaShooterSingle",100,200,71,0,1,12.0/36));
    assert(action_selected && requested==12);
    assert(plant_sprite_draw("PlantSplitPea",100,200,71,0,1,8.0/24));
    assert(action_selected && requested==8);
    assert(plant_sprite_draw("PlantGloompult",100,200,71,0,2,10.0/9));
    assert(action_selected && requested==10);
    missing=1;assert(plant_sprite_draw("PlantPeaShooterSingle",100,200,71,0,0,0));
    int before=draw_count; plant_sprite_prefetch("PlantPeaShooterSingle",0);
    assert(requested==0 && draw_count==before);
    before=draw_count;
    assert(plant_sprite_draw_split("PlantPumpkin",100,200,71,0,0,0,0,0));
    assert(draw_count==before); /* No half-shell while the other page is pending. */
    split_ready=1;
    assert(plant_sprite_draw_split("PlantPumpkin",100,200,71,0,0,0,0,0));
    assert(draw_count==before); /* Front is present but back is not. */
    split_rear_ready=1;
    assert(plant_sprite_draw_split("PlantPumpkin",100,200,71,0,0,0,0,0));
    assert(plant_sprite_draw_split("PlantPumpkin",100,200,71,0,0,0,0,1));
    assert(draw_count==before+2);

    return 0;
}
"""

class PlantSprite(unittest.TestCase):
    @unittest.skipUnless(shutil.which(os.environ.get('CC','cc')), 'C compiler unavailable')
    def test_page_selection_loop_and_static_fallback(self):
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)
            (path/'vita2d.h').write_text(HEADER)
            (path/'probe.c').write_text(PROBE)
            subprocess.run([os.environ.get('CC','cc'),'-std=c11','-Wall','-Werror',
                '-I',str(path),'-I',str(ROOT/'native/src/animation'),'-I',str(ROOT/'native/src/rendering'),
                '-I',str(ROOT/'native/generated/animate'),str(path/'probe.c'),
                str(ROOT/'native/src/animation/plant_sprite.c'),
                str(ROOT/'native/src/animation/plant_visual_action.c'),
                str(ROOT/'native/src/animation/sprite_draw_stats.c'),
                str(ROOT/'native/src/animation/animation_clip.c'),'-lm','-o',str(path/'probe')],
                check=True,capture_output=True)
            subprocess.run([str(path/'probe')],check=True,capture_output=True)

if __name__ == '__main__':
    unittest.main()
