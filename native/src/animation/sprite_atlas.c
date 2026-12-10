#include "sprite_atlas.h"
#include <string.h>
static unsigned u16(const uint8_t *p) { return (unsigned)p[0] | ((unsigned)p[1]<<8); }
static int s16(const uint8_t *p) { unsigned v=u16(p); return v>=32768 ? (int)v-65536 : (int)v; }
int sprite_atlas_frame(const SpriteAtlas *a,unsigned index,SpriteAtlasFrame *f) {
    if (!a || !a->data || !f || index>=a->count) return 0;
    const uint8_t *p=a->data+a->frame_offset+index*14;
    f->atlas=s16(p); f->x=s16(p+2); f->y=s16(p+4); f->w=s16(p+6);
    f->h=s16(p+8); f->offset_x=s16(p+10); f->offset_y=s16(p+12);
    if(f->atlas==-1) return f->x==0 && f->y==0 && f->w==0 && f->h==0 && f->offset_x==0 && f->offset_y==0;
    return f->atlas>=0 && (unsigned)f->atlas<a->page_count && f->x>=0 && f->y>=0 && f->w>0 && f->h>0 &&
        f->offset_x>=0 && f->offset_y>=0 && f->x+f->w<=(int)a->atlas_size &&
        f->y+f->h<=(int)a->atlas_size && f->offset_x+f->w<=(int)a->canvas_w &&
        f->offset_y+f->h<=(int)a->canvas_h;
}
unsigned sprite_atlas_page_crc32(const SpriteAtlas *a,unsigned page) {
    if (!a || !a->data || page>=a->page_count) return 0;
    const uint8_t *p=a->data+14+page*4;
    return (unsigned)p[0] | ((unsigned)p[1]<<8) | ((unsigned)p[2]<<16) | ((unsigned)p[3]<<24);
}
int sprite_atlas_open(SpriteAtlas *a,const void *data,size_t size) {
    if(!a || !data || size<14) return 0;
    const uint8_t *p=data;
    if(memcmp(p,"PVA2",4)) return 0;
    SpriteAtlas t={p,size,u16(p+4),u16(p+6),u16(p+8),u16(p+10),u16(p+12),0};
    t.frame_offset=14+(size_t)t.page_count*4;
    if(!t.count || !t.canvas_w || !t.canvas_h || !t.atlas_size || t.atlas_size>2048 ||
       t.page_count>t.count || size!=t.frame_offset+(size_t)t.count*14) return 0;
    SpriteAtlasFrame f;
    for(unsigned i=0;i<t.count;i++) if(!sprite_atlas_frame(&t,i,&f)) return 0;
    *a=t; return 1;
}
void sprite_atlas_position(const SpriteAtlasFrame *f,float canvas_x,float canvas_y,
                           float scale_x,float scale_y,float *x,float *y) {
    if(x) *x=canvas_x+f->offset_x*scale_x;
    if(y) *y=canvas_y+f->offset_y*scale_y;
}
