#include "asset_path.h"
#include "asset_diagnostics.h"
#include "ui_shell_cache.h"
#include "animation_data_path.h"
#include "sprite_pack.h"
#include "sprite_desaturate.h"
#include <stdlib.h>
#include <stdio.h>
#include "indexed_png.h"
#include "texture_memory.h"
#include <string.h>
#ifdef PVZ_VITA_BUILD
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/processmgr.h>
#endif
static const char *relative_asset(const char *path){
 if(!path)return NULL;
 if(!strncmp(path,"app0:assets/",12))return path+5;
 static const char data[]="ux0:data/PVZH/";
 if(!strncmp(path,data,sizeof(data)-1) && !strncmp(path+sizeof(data)-1,"assets/",7))return path+sizeof(data)-1;
 if(!strncmp(path,"assets/",7))return path;
 return NULL;
}
static const char *resolve(char *out,size_t capacity,const char *path){
 const char *relative=relative_asset(path);
 return relative && animation_data_path(out,capacity,relative)?out:path;
}
static vita2d_texture *asset_load_png_impl(const char *path,AssetLoadSample *sample){
 /* v367：清单内的 UI 壳在启动加载阶段就解好像素存进 RAM，这里命中只需
  * create_texture + memcpy 上传。没命中（不在清单 / 预算或空闲 RAM 让它
  * 退场）就照旧走下面的文件解码，所以装不完也不会坏。 */
 {
  vita2d_texture *ram=ui_shell_restore(path);
  if(ram){
   asset_diag_source(sample,"ui_shell_ram");
   asset_diag_read_done(sample,asset_diag_now(sample));
   return ram;
  }
 }
 unsigned long long read_start=asset_diag_now(sample);
 if(!path)return NULL;
 const char *relative=relative_asset(path);
 if(relative){
  unsigned long long bytes=0;
  if(sprite_pack_probe(relative,&bytes)>0){
   asset_diag_source(sample,"pack_buffer");asset_diag_resolved(sample,relative);
   size_t length=0;void *png=sprite_pack_read(relative,&length);
   asset_diag_read_done(sample,read_start);
   if(!png)return NULL;
   unsigned long long decode_start=asset_diag_now(sample);
#ifdef PVZ_VITA_BUILD
   vita2d_texture *texture=sprite_load_png_buffer(png,length);
#else
   int palette=sprite_clear_png_palette(png,length);
   vita2d_texture *texture=vita2d_load_PNG_buffer(png);
   if(!palette)sprite_clear_transparent_texture(texture);
#endif
   free(png);asset_diag_decode_done(sample,decode_start);return texture;
  }
 }
 char full[512];const char *resolved=resolve(full,sizeof(full),path);
 asset_diag_resolved(sample,resolved);
#ifdef PVZ_VITA_BUILD
 /* UI PNGs use the same indexed path as animation pages. */
 FILE *f=fopen(resolved,"rb");
 if(f){
  if(!fseek(f,0,SEEK_END)){
   long n=ftell(f);
   if(n>=33 && n<=16*1024*1024 && !fseek(f,0,SEEK_SET)){
    void *data=malloc((size_t)n);
    if(data){size_t got=fread(data,1,(size_t)n,f);fclose(f);
     asset_diag_source(sample,"loose_buffer");asset_diag_read_done(sample,read_start);
     unsigned long long decode_start=asset_diag_now(sample);
     vita2d_texture *t=got==(size_t)n?sprite_load_png_buffer(data,(size_t)n):NULL;
     free(data);asset_diag_decode_done(sample,decode_start);return t;}
   }
  }
  fclose(f);
 }
#endif
 asset_diag_read_done(sample,read_start);
 /* Legacy file API combines its own I/O with decode/GPU work: label it
  * explicitly instead of pretending that this fallback is phase-separated. */
 asset_diag_source(sample,"file_api_combined");
 unsigned long long decode_start=asset_diag_now(sample);
 vita2d_texture *texture=vita2d_load_PNG_file(resolved);
 sprite_clear_transparent_texture(texture);asset_diag_decode_done(sample,decode_start);return texture;
}
/* These counters deliberately require no file writes or timing API calls from
 * inside the draw path. They expose remaining synchronous callers at runtime. */
static int s_png_draw_phase;
static unsigned s_png_draw_attempts;
static unsigned long long s_png_frame_load_us;
void asset_png_begin_frame(void){s_png_frame_load_us=0;}
unsigned long long asset_png_frame_load_us(void){return s_png_frame_load_us;}
void asset_png_set_draw_phase(int active) { s_png_draw_phase = active != 0; }
int asset_png_is_drawing(void) { return s_png_draw_phase; }
unsigned asset_png_draw_attempts_reset(void) {
    unsigned count = s_png_draw_attempts;
    s_png_draw_attempts = 0;
    return count;
}
vita2d_texture *asset_load_png(const char *path){
 if (s_png_draw_phase) ++s_png_draw_attempts;
#ifdef PVZ_VITA_BUILD
 unsigned long long started=sceKernelGetProcessTimeWide();
#endif
 AssetLoadSample sample;asset_diag_begin(&sample,path);
 vita2d_texture *texture=asset_load_png_impl(path,&sample);
 asset_diag_end(&sample,texture);
 texture_ledger_observe(texture,TEX_LEDGER_ASSET);
#ifdef PVZ_VITA_BUILD
 s_png_frame_load_us+=sceKernelGetProcessTimeWide()-started;
#endif
 return texture;
}
vita2d_font *asset_load_font(const char *path){
 if(!path)return NULL;
 char full[512];vita2d_font *font=vita2d_load_font_file(resolve(full,sizeof(full),path));
 texture_ledger_font_observe(font);
 return font;
}

/* Scoped allocation policy. All callers are on the render/main thread.
 * Keep per-texture ownership records so scene teardown refunds the USER
 * allocation quota and makes both CDRAM and USER consumption visible. */
#define MENU_TEXTURE_SLOTS 64
typedef struct {
 vita2d_texture *texture;
 TextureMemory memory;
 unsigned long long charged_user_bytes;
 char path[160];
} MenuTextureRecord;
static MenuTextureRecord menu_textures[MENU_TEXTURE_SLOTS];
static unsigned long long menu_user_bytes;
static unsigned menu_user_textures,menu_user_fallbacks;

static void menu_track(vita2d_texture *texture,const char *path,unsigned long long charged) {
 if(!texture)return;
 texture_ledger_observe(texture,TEX_LEDGER_MENU);
 for(unsigned i=0;i<MENU_TEXTURE_SLOTS;i++)if(!menu_textures[i].texture) {
  MenuTextureRecord *e=&menu_textures[i];
  e->texture=texture;
  e->memory=texture_memory_allocation(texture);
  e->charged_user_bytes=charged;
  snprintf(e->path,sizeof(e->path),"%s",path?path:"?");
  if(charged){menu_user_bytes+=charged;++menu_user_textures;}
  return;
 }
 /* 64 exceeds the current menu's ~33 resources. An overflow must never
  * allocate untracked quota; the returned texture is still caller-owned. */
 ++menu_user_fallbacks;
}
void asset_menu_memory_stats(unsigned long long *bytes,unsigned *textures,unsigned *fallbacks) {
 if(bytes)*bytes=menu_user_bytes;
 if(textures)*textures=menu_user_textures;
 if(fallbacks)*fallbacks=menu_user_fallbacks;
}
void asset_texture_stats_add(AssetMenuTextureStats *out,const vita2d_texture *texture) {
 if(!out||!texture)return;
 texture_ledger_scene_observe(texture);
 TextureMemory m=texture_memory_allocation(texture);
 out->cdram_bytes+=m.cdram;out->other_gpu_bytes+=m.other;
 out->total_bytes+=m.total;++out->textures;
 out->estimated+=(unsigned)(m.estimated!=0);
}
void asset_menu_texture_stats(AssetMenuTextureStats *out) {
 if(!out)return;
 memset(out,0,sizeof(*out));
 for(unsigned i=0;i<MENU_TEXTURE_SLOTS;i++)if(menu_textures[i].texture) {
  const TextureMemory *m=&menu_textures[i].memory;
  out->cdram_bytes+=m->cdram;out->other_gpu_bytes+=m->other;
  out->total_bytes+=m->total;++out->textures;
  out->estimated+=(unsigned)(m->estimated!=0);
 }
}
void asset_menu_texture_report(FILE *out,unsigned top) {
 if(!out)return;
 AssetMenuTextureStats s;asset_menu_texture_stats(&s);
 fprintf(out,"TEXTURE_OWNER owner=MENU resident=%llu cdram=%llu user_gpu=%llu textures=%u estimated=%u charged_user=%llu\n",
  s.total_bytes,s.cdram_bytes,s.other_gpu_bytes,s.textures,s.estimated,menu_user_bytes);
 unsigned char seen[MENU_TEXTURE_SLOTS]={0};
 if(top>MENU_TEXTURE_SLOTS)top=MENU_TEXTURE_SLOTS;
 for(unsigned rank=0;rank<top;rank++) {
  int best=-1;
  for(unsigned i=0;i<MENU_TEXTURE_SLOTS;i++)if(menu_textures[i].texture&&!seen[i]) {
   if(best<0||menu_textures[i].memory.total>menu_textures[best].memory.total)best=(int)i;
  }
  if(best<0)break;
  seen[best]=1;
  const MenuTextureRecord *e=&menu_textures[best];
  fprintf(out,"TEXTURE_TOP owner=MENU rank=%u cdram=%llu user_gpu=%llu bytes=%llu path=%s\n",
   rank+1,e->memory.cdram,e->memory.other,e->memory.total,e->path);
 }
}
void asset_free_png_menu(vita2d_texture **slot) {
 if(!slot||!*slot)return;
 vita2d_texture *texture=*slot;
 for(unsigned i=0;i<MENU_TEXTURE_SLOTS;i++)if(menu_textures[i].texture==texture) {
  MenuTextureRecord *e=&menu_textures[i];
  if(e->charged_user_bytes) {
   if(menu_user_bytes>=e->charged_user_bytes)menu_user_bytes-=e->charged_user_bytes;
   else menu_user_bytes=0;
   if(menu_user_textures)--menu_user_textures;
  }
  memset(e,0,sizeof(*e));
  break;
 }
 vita2d_free_texture(texture);
 *slot=NULL;
}
vita2d_texture *asset_load_png_menu(const char *path) {
#ifdef PVZ_VITA_BUILD
 const unsigned long long menu_user_budget = 24ULL * 1024 * 1024;
 static int checked,enabled=1;
 if(!checked){checked=1;FILE *f=fopen("ux0:data/PVZH/ui_memory.txt","rb");if(f){char mode[16]={0};fgets(mode,sizeof(mode),f);fclose(f);if(!strncmp(mode,"cdram",5))enabled=0;}}
 SceKernelFreeMemorySizeInfo memory={0};memory.size=sizeof(memory);
 if(enabled&&menu_user_bytes<menu_user_budget&&sceKernelGetFreeMemorySize(&memory)>=0&&memory.size_user>=64u*1024*1024) {
  SceKernelMemBlockType previous=vita2d_texture_get_alloc_memblock_type();
  vita2d_texture_set_alloc_memblock_type(SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE);
  vita2d_texture *texture=asset_load_png(path);
  vita2d_texture_set_alloc_memblock_type(previous);
  if(texture) {
   TextureMemory allocation=texture_memory_allocation(texture);
   if(menu_user_bytes+allocation.total<=menu_user_budget) {
    menu_track(texture,path,allocation.total);
    return texture;
   }
   /* Never drawn: immediate destruction needs no GPU fence. */
   vita2d_free_texture(texture);
  }
 }
 ++menu_user_fallbacks;
#endif
 vita2d_texture *texture=asset_load_png(path);
 menu_track(texture,path,0);
 return texture;
}
