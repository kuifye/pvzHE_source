#ifndef PVZ_NAV_BUTTON_H
#define PVZ_NAV_BUTTON_H
#include <vita2d.h>
#include "render.h"
static void pvz_nav_button(float x,float y,float w,float h,const char *text,int focused) {
    static vita2d_texture *image;
    static int loaded;
    if(!loaded) {
        image=asset_load_png("app0:assets/game/zen/icons/navigation_button.png");loaded=1;
    }
    /* v272：字体改用 render.c 的全局单例（原来每个包含本头的 TU 都各自
     * vita2d_load_font_file 一次 1.5MB 的 pvz_fzjz.ttf）。 */
    vita2d_font *font=pvz_font_fzjz();
    if(image) vita2d_draw_texture_tint_scale(image,x,y,w/vita2d_texture_get_width(image),h/vita2d_texture_get_height(image),focused?RGBA8(255,255,255,255):RGBA8(210,210,210,255));
    if(font) {
        unsigned int size=20;float tx=x+w*.5f-vita2d_font_text_width(font,size,text)*.5f;
        int baseline=(int)(y+h*.5f+7);
        vita2d_font_draw_text(font,(int)tx+1,baseline+1,RGBA8(0,0,0,255),size,text);
        vita2d_font_draw_text(font,(int)tx,baseline,RGBA8(255,232,140,255),size,text);
    } else draw_text_center(x+w*.5f,y+10,2,RGBA8(255,232,140,255),text);
}
#endif
