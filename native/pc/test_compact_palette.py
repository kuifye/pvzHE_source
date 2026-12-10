from pathlib import Path
import tempfile,subprocess
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as name:
 d=Path(name);(d/'psp2/kernel').mkdir(parents=True)
 (d/'vita2d.h').write_text('''#ifndef VITA_STUB
#define VITA_STUB
#include <stddef.h>
typedef int SceUID,SceKernelMemBlockType;typedef unsigned SceGxmTextureFormat;
#define SCE_GXM_TEXTURE_FORMAT_P8_ABGR 1
#define SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW 7
#define SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE 8
#define SCE_GXM_MEMORY_ATTRIB_READ 1
#define SCE_GXM_PALETTE_ALIGNMENT 64
typedef struct {void *palette;} SceGxmTexture;
typedef struct {SceGxmTexture gxm_tex;int data_UID,palette_UID;unsigned format;} vita2d_texture;
unsigned vita2d_texture_get_stride(const vita2d_texture*);
unsigned vita2d_texture_get_height(const vita2d_texture*);
unsigned vita2d_texture_get_format(const vita2d_texture*);
void *vita2d_texture_get_datap(const vita2d_texture*);
void *vita2d_texture_get_palette(const vita2d_texture*);
int sceGxmMapMemory(void*,unsigned,unsigned);int sceGxmUnmapMemory(void*);
int sceGxmTextureSetPalette(SceGxmTexture*,void*);
#endif
''')
 (d/'psp2/kernel/sysmem.h').write_text('''typedef struct {unsigned size;void *mappedBase;unsigned mappedSize,type;} SceKernelMemBlockInfo;
typedef struct {unsigned size,size_user;} SceKernelFreeMemorySizeInfo;
int sceKernelGetMemBlockInfoByAddr(void*,SceKernelMemBlockInfo*);
int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo*);
int sceKernelAllocMemBlock(const char*,unsigned,unsigned,void*);
int sceKernelGetMemBlockBase(int,void**);int sceKernelFreeMemBlock(int);
''')
 (d/'psp2/kernel/processmgr.h').write_text('unsigned long long sceKernelGetProcessTimeWide(void);')
 (d/'test.c').write_text(r'''
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include "texture_memory.c"
static struct {unsigned type,size;unsigned char *p;int mapped;} blocks[64];
static int next=1,fault;static void *old_palette;static unsigned free_user=128u*1024*1024;
static int locate(void *p){for(int i=1;i<next;i++)if(blocks[i].p==p)return i;return 0;}
int sceKernelAllocMemBlock(const char *name,unsigned type,unsigned size,void *opt){(void)name;(void)opt;if(fault==1&&type==8)return -1;assert(next<64);int uid=next++;blocks[uid].p=calloc(1,size);assert(blocks[uid].p);blocks[uid].type=type;blocks[uid].size=size;return uid;}
int sceKernelGetMemBlockBase(int uid,void **p){if(fault==2&&blocks[uid].type==8)return -1;*p=blocks[uid].p;return 0;}
int sceKernelFreeMemBlock(int uid){assert(uid>0&&blocks[uid].p&&!blocks[uid].mapped);free(blocks[uid].p);blocks[uid].p=NULL;return 0;}
int sceKernelGetMemBlockInfoByAddr(void *p,SceKernelMemBlockInfo *out){int i=locate(p);if(!i)return -1;out->mappedBase=p;out->mappedSize=blocks[i].size;out->type=blocks[i].type;return 0;}
int sceKernelGetFreeMemorySize(SceKernelFreeMemorySizeInfo *out){out->size_user=free_user;return 0;}
int sceGxmMapMemory(void *p,unsigned size,unsigned flags){(void)size;(void)flags;int i=locate(p);assert(i);if(fault==3&&blocks[i].type==8)return -1;blocks[i].mapped=1;return 0;}
int sceGxmUnmapMemory(void *p){int i=locate(p);assert(i);if(fault==5&&p==old_palette)return -1;assert(blocks[i].mapped);blocks[i].mapped=0;return 0;}
int sceGxmTextureSetPalette(SceGxmTexture *t,void *p){if(fault==4)return -1;t->palette=p;return 0;}
unsigned vita2d_texture_get_stride(const vita2d_texture*t){(void)t;return 1024;}
unsigned vita2d_texture_get_height(const vita2d_texture*t){(void)t;return 256;}
unsigned vita2d_texture_get_format(const vita2d_texture*t){return t->format;}
void *vita2d_texture_get_datap(const vita2d_texture*t){return blocks[t->data_UID].p;}
void *vita2d_texture_get_palette(const vita2d_texture*t){return t->gxm_tex.palette;}
void *__real_gpu_alloc(int type,unsigned bytes,unsigned alignment,unsigned attrs,int *uid){(void)alignment;unsigned size=type==7?((bytes+262143)&~262143u):((bytes+4095)&~4095u);*uid=sceKernelAllocMemBlock("gpu",type,size,NULL);if(*uid<0)return NULL;void *p=NULL;if(sceKernelGetMemBlockBase(*uid,&p)<0)return NULL;if(sceGxmMapMemory(p,size,attrs)<0)return NULL;return p;}
static void clear(void){for(int i=1;i<next;i++)free(blocks[i].p);memset(blocks,0,sizeof(blocks));next=1;fault=0;}
static vita2d_texture make(void){vita2d_texture t={0};t.format=1;t.data_UID=sceKernelAllocMemBlock("data",7,262144,NULL);t.palette_UID=sceKernelAllocMemBlock("pal",7,262144,NULL);blocks[t.data_UID].mapped=blocks[t.palette_UID].mapped=1;t.gxm_tex.palette=blocks[t.palette_UID].p;old_palette=t.gxm_tex.palette;for(int i=0;i<1024;i++)((unsigned char*)old_palette)[i]=(unsigned char)(i*37);return t;}
int main(void){
 int uid;texture_palette_factory_scope(1);void *direct=__wrap_gpu_alloc(7,1024,64,1,&uid);texture_palette_factory_scope(0);assert(direct&&blocks[uid].type==8&&blocks[uid].size==4096);clear();
 direct=__wrap_gpu_alloc(7,1024,64,1,&uid);assert(direct&&blocks[uid].type==7&&blocks[uid].size==262144);clear();
 texture_palette_factory_scope(1);direct=__wrap_gpu_alloc(7,1024,64,3,&uid);texture_palette_factory_scope(0);assert(direct&&blocks[uid].type==7);clear();
 for(int mode=1;mode<=4;mode++){vita2d_texture t=make();fault=mode;texture_memory_compact_palette(&t);assert(t.palette_UID==2&&t.gxm_tex.palette==old_palette&&blocks[2].mapped);for(int i=3;i<next;i++)assert(!blocks[i].p);clear();}
 vita2d_texture t=make();free_user=1;texture_memory_compact_palette(&t);assert(t.palette_UID==2&&next==3);free_user=128u*1024*1024;clear();
 t=make();unsigned char expected[1024];memcpy(expected,old_palette,1024);texture_memory_compact_palette(&t);assert(t.palette_UID==3&&t.gxm_tex.palette==blocks[3].p);assert(!blocks[2].p);assert(!memcmp(expected,blocks[3].p,1024));assert(blocks[3].mapped&&blocks[3].size==4096&&blocks[t.data_UID].p);
 TextureMemory m=texture_memory_allocation(&t);assert(!m.estimated&&m.total==266240&&m.cdram==262144&&m.other==4096);int count=next;texture_memory_compact_palette(&t);assert(next==count);assert(sceGxmUnmapMemory(blocks[t.palette_UID].p)==0);assert(sceKernelFreeMemBlock(t.palette_UID)==0);assert(sceGxmUnmapMemory(blocks[t.data_UID].p)==0);assert(sceKernelFreeMemBlock(t.data_UID)==0);clear();
 t=make();fault=5;texture_memory_compact_palette(&t);assert(t.palette_UID==3&&blocks[3].mapped&&blocks[2].p);fault=0;count=next;vita2d_texture other=make();count=next;texture_memory_compact_palette(&other);assert(next==count);clear();
 PaletteMemoryStats stats;texture_palette_stats(&stats);assert(stats.direct_requests==1&&stats.migrations==2&&stats.failures==5&&stats.reserve_skips==1&&stats.cdram_reclaimed_total==262144);
 puts("PASS P8 palette migration: exact colors, unchanged pixels, 4KiB USER palette, ownership/destruction, alloc/base/map/bind failures, reserve and bounded cleanup-failure fallback");}
''')
 subprocess.run(['gcc','-std=c11','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-ffunction-sections','-fdata-sections','-DPVZ_VITA_BUILD=1','-DPVZ_COMPACT_PALETTE=1','-I'+str(d),'-I'+str(R/'native/src/rendering'),str(d/'test.c'),'-Wl,--gc-sections','-o',str(d/'test')],check=True)
 subprocess.run([str(d/'test')],check=True)
