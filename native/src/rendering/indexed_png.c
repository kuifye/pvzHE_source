#include "indexed_png.h"
#include "sprite_desaturate.h"
#ifdef PVZ_VITA_BUILD
#include <png.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef struct { const unsigned char *data;size_t length,at;vita2d_texture *texture;png_bytep *rows; } IndexedRead;
static void indexed_read(png_structp png,png_bytep out,png_size_t n){
 IndexedRead *r=png_get_io_ptr(png);
 if(n>r->length-r->at)png_error(png,"truncated indexed PNG");
 memcpy(out,r->data+r->at,n);r->at+=n;
}
static vita2d_texture *load_indexed(const void *data,size_t length){
 IndexedRead *r=calloc(1,sizeof(*r));if(!r)return NULL;
 r->data=data;r->length=length;
 png_structp png=png_create_read_struct(PNG_LIBPNG_VER_STRING,NULL,NULL,NULL);
 if(!png){free(r);return NULL;}
 png_infop info=png_create_info_struct(png);
 if(!info){png_destroy_read_struct(&png,NULL,NULL);free(r);return NULL;}
 if(setjmp(png_jmpbuf(png))){
  free(r->rows);if(r->texture)vita2d_free_texture(r->texture);
  png_destroy_read_struct(&png,&info,NULL);free(r);return NULL;
 }
 png_set_read_fn(png,r,indexed_read);png_read_info(png,info);
 unsigned w=png_get_image_width(png,info),h=png_get_image_height(png,info);
 if(!w||!h||w>4096||h>4096||png_get_color_type(png,info)!=PNG_COLOR_TYPE_PALETTE)png_error(png,"unsupported indexed PNG");
 png_colorp palette=NULL;int colors=0;png_bytep alpha=NULL;int alphas=0;
 if(!png_get_PLTE(png,info,&palette,&colors)||colors<1||colors>256)png_error(png,"invalid palette");
 png_get_tRNS(png,info,&alpha,&alphas,NULL);
 /* Keep index samples; only unpack 1/2/4-bit indices to one byte each. */
 if(png_get_bit_depth(png,info)<8)png_set_packing(png);
 png_set_interlace_handling(png);png_read_update_info(png,info);
 if(png_get_rowbytes(png,info)!=w)png_error(png,"invalid indexed stride");
 r->texture=vita2d_create_empty_texture_format(w,h,SCE_GXM_TEXTURE_FORMAT_P8_ABGR);
 if(!r->texture)png_error(png,"indexed texture allocation failed");
 unsigned char *pixels=vita2d_texture_get_datap(r->texture);
 unsigned char *gpu_palette=vita2d_texture_get_palette(r->texture);
 unsigned stride=vita2d_texture_get_stride(r->texture);
 if(!pixels||!gpu_palette||stride<w)png_error(png,"invalid indexed texture");
 for(int i=0;i<colors;i++){
  unsigned a=i<alphas?alpha[i]:255;
  gpu_palette[i*4]=a?palette[i].red:0;gpu_palette[i*4+1]=a?palette[i].green:0;
  gpu_palette[i*4+2]=a?palette[i].blue:0;gpu_palette[i*4+3]=(unsigned char)a;
 }
 r->rows=malloc(h*sizeof(*r->rows));if(!r->rows)png_error(png,"indexed rows allocation failed");
 for(unsigned y=0;y<h;y++)r->rows[y]=pixels+(size_t)y*stride;
 png_read_image(png,r->rows);png_read_end(png,NULL);
 vita2d_texture *texture=r->texture;free(r->rows);free(r);png_destroy_read_struct(&png,&info,NULL);return texture;
}
#endif
vita2d_texture *sprite_load_png_buffer(void *data,size_t length){
#ifdef PVZ_VITA_BUILD
 if(data && length>=33 && ((unsigned char*)data)[25]==PNG_COLOR_TYPE_PALETTE){
  const unsigned char *p=data;
  uint32_t w=((uint32_t)p[16]<<24)|((uint32_t)p[17]<<16)|((uint32_t)p[18]<<8)|p[19];
  uint32_t h=((uint32_t)p[20]<<24)|((uint32_t)p[21]<<16)|((uint32_t)p[22]<<8)|p[23];
  /* Both pixel buffers and the palette consume aligned CDRAM blocks.
   * The shared cost comparison retains tiny/equal-cost images as RGBA and
   * enables P8 for medium pages too, without changing their PNG pixels. */
  if(sprite_png_uses_indexed(w,h,p[25]))return load_indexed(data,length);
 }
#endif
 int palette=sprite_clear_png_palette(data,length);
 vita2d_texture *texture=vita2d_load_PNG_buffer(data);
 if(!palette)sprite_clear_transparent_texture(texture);
 return texture;
}
