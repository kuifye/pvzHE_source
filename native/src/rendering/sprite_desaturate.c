#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <zlib.h>
#include "sprite_desaturate.h"

/* 与 tools/bake_pick_gray.py::desaturate() 逐像素一致：
 *   L = (hi + lo) >> 1      （向下取整，不加 1，保证和离线版同值）
 *   C' = (C*(256-s) + L*s + 128) >> 8
 * 全部用无符号整数，避免负数除法向零截断带来的偏色。 */
void sprite_desaturate_rgba(unsigned char *rgba, unsigned int width,
                            unsigned int height, unsigned int stride,
                            int strength) {
    if (!rgba || !width || !height) return;
    if (strength <= 0) return;
    if (strength > SPRITE_DESATURATE_FULL) strength = SPRITE_DESATURATE_FULL;
    /* get_stride() 返回字节数：真实 vita2d 为 ((w+7)&~7)*4。
     * 太小的步长说明不是 4 字节/像素的字节步长，太大的说明数据异常，
     * 两种情况都直接放弃转换，绝不越界写显存。 */
    if (stride < width * 4u || stride > width * 8u) return;
    {
        unsigned int keep = (unsigned int)(SPRITE_DESATURATE_FULL - strength);
        for (unsigned int y = 0; y < height; ++y) {
            unsigned char *p = rgba + (size_t)y * stride;
            for (unsigned int x = 0; x < width; ++x, p += 4) {
                unsigned int r = p[0], g = p[1], b = p[2];
                if (r == g && g == b) continue;   /* 已经是灰的，省掉极值运算 */
                unsigned int hi = r > g ? r : g;
                if (b > hi) hi = b;
                unsigned int lo = r < g ? r : g;
                if (b < lo) lo = b;
                unsigned int l = (hi + lo) >> 1;
                p[0] = (unsigned char)((r * keep + l * (unsigned int)strength + 128) >> 8);
                p[1] = (unsigned char)((g * keep + l * (unsigned int)strength + 128) >> 8);
                p[2] = (unsigned char)((b * keep + l * (unsigned int)strength + 128) >> 8);
                /* p[3] alpha 原样 */
            }
        }
    }
}

unsigned int sprite_desaturate_texture(vita2d_texture *texture, int strength) {
    if (!texture || strength <= 0) return 0;
#ifdef PVZ_VITA_BUILD
    if(vita2d_texture_get_format(texture)==SCE_GXM_TEXTURE_FORMAT_P8_ABGR){
        /* Palette RGBA entries can be desaturated without expanding indices. */
        sprite_desaturate_rgba(vita2d_texture_get_palette(texture),256,1,1024,strength);
        return vita2d_texture_get_width(texture)*vita2d_texture_get_height(texture);
    }
#endif
    {
        unsigned char *data = (unsigned char *)vita2d_texture_get_datap(texture);
        unsigned int w = vita2d_texture_get_width(texture);
        unsigned int h = vita2d_texture_get_height(texture);
        unsigned int stride = vita2d_texture_get_stride(texture);
        if (!data || !w || !h) return 0;
        if (stride < w * 4u || stride > w * 8u) return 0;
        sprite_desaturate_rgba(data, w, h, stride, strength);
        return w * h;
    }
}

/* Additive blending on Vita reads RGB even when alpha is zero. Indexed PNG
 * palettes may contain colored transparent entries; clear only invisible RGB. */
void sprite_clear_transparent_rgba(unsigned char *rgba,unsigned int width,unsigned int height,unsigned int stride){
 if(!rgba || !width || width>16384 || !height || stride<width*4u)return;
 for(unsigned y=0;y<height;y++){
  unsigned char *p=rgba+(size_t)y*stride;
  for(unsigned x=0;x<width;x++,p+=4)if(!p[3])p[0]=p[1]=p[2]=0;
 }
}
unsigned int sprite_clear_transparent_texture(vita2d_texture *texture){
 if(!texture || vita2d_texture_get_format(texture)!=SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR)return 0;
 unsigned char *p=vita2d_texture_get_datap(texture);
 unsigned w=vita2d_texture_get_width(texture),h=vita2d_texture_get_height(texture),stride=vita2d_texture_get_stride(texture);
 if(!p || !w || !h || stride<w*4u)return 0;
 sprite_clear_transparent_rgba(p,w,h,stride);return w*h;
}

/* Indexed pages need at most 256 palette edits, rather than a full RGBA pass.
 * The caller owns this newly read buffer; the on-disk pack stays unchanged. */
int sprite_clear_png_palette(void *buffer,size_t length){
 unsigned char *png=buffer,*palette=NULL,*alpha=NULL;size_t palette_length=0,alpha_length=0;
 if(!png || length<33 || memcmp(png,"\211PNG\r\n\032\n",8))return 0;
 unsigned type=png[25];if(type!=3)return 0;
 for(size_t at=8;at+12<=length;){
  uint32_t n=((uint32_t)png[at]<<24)|((uint32_t)png[at+1]<<16)|((uint32_t)png[at+2]<<8)|png[at+3];
  if(n>length-at-12)return 0;
  if(!memcmp(png+at+4,"PLTE",4)){palette=png+at+8;palette_length=n;}
  if(!memcmp(png+at+4,"tRNS",4)){alpha=png+at+8;alpha_length=n;}
  at+=(size_t)n+12;
 }
 if(!palette || palette_length%3 || palette_length>768)return 0;
 int changed=0;
 for(size_t i=0;i<alpha_length&&i<palette_length/3;i++)if(!alpha[i]){
  unsigned char *c=palette+i*3;if(c[0]||c[1]||c[2]){c[0]=c[1]=c[2]=0;changed=1;}
 }
 if(changed){
  uint32_t crc=(uint32_t)crc32(0,palette-4,(uInt)palette_length+4);
  unsigned char *p=palette+palette_length;p[0]=crc>>24;p[1]=crc>>16;p[2]=crc>>8;p[3]=crc;
 }
 return 1;
}
