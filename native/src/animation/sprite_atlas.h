#ifndef SPRITE_ATLAS_H
#define SPRITE_ATLAS_H
#include <stddef.h>
#include <stdint.h>
/* PVA2 metadata is an offline representation of baked PNG frames. */
typedef struct { int atlas,x,y,w,h,offset_x,offset_y; } SpriteAtlasFrame;
typedef struct { const uint8_t *data; size_t size; unsigned count,canvas_w,canvas_h,atlas_size,page_count; size_t frame_offset; } SpriteAtlas;
int sprite_atlas_open(SpriteAtlas *atlas,const void *data,size_t size);
unsigned sprite_atlas_page_crc32(const SpriteAtlas *atlas,unsigned page);
int sprite_atlas_frame(const SpriteAtlas *atlas,unsigned index,SpriteAtlasFrame *frame);
/* canvas_x is the untrimmed cell origin; scale_x can be negative for mirroring. */
void sprite_atlas_position(const SpriteAtlasFrame *frame,float canvas_x,float canvas_y,
                           float scale_x,float scale_y,float *x,float *y);
#endif
