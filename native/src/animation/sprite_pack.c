#include "sprite_pack.h"
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
#include "../rendering/indexed_png.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <zlib.h>
#include <errno.h>
#ifndef SPRITE_PACK_PATH
#define SPRITE_PACK_PATH "ux0:data/PVZH/sprite_pages.pak"
#endif
typedef struct {uint64_t hash;uint32_t offset,length;uint16_t width,height;uint32_t crc;} PackEntry;
_Static_assert(sizeof(PackEntry)==24,"PNG pack index layout");
static FILE *pack;
static PackEntry *entries;
static uint32_t count;
/* Each prefix belongs to exactly one FILE cursor. The pack index is immutable
 * until all background readers have been joined and closed. */
typedef struct {
 const PackEntry *entry;
 unsigned char header[26];
} PackProbe;
static PackProbe main_probe;
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
static unsigned long long *gpu_estimates,*resident_models;
#endif
static int attempted;
static uint64_t path_hash(const char *p){
 uint64_t h=UINT64_C(14695981039346656037);
 while(*p){h^=(unsigned char)*p++;h*=UINT64_C(1099511628211);}return h;
}
void sprite_pack_reset(void){
 main_probe.entry=NULL;
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
 free(gpu_estimates);gpu_estimates=NULL;free(resident_models);resident_models=NULL;
#endif
 if(pack)fclose(pack);
 pack=NULL;free(entries);entries=NULL;count=0;attempted=0;
}
static int open_pack(void){
 if(attempted)return pack!=NULL;
 attempted=1;FILE *f=fopen(SPRITE_PACK_PATH,"rb");if(!f){if(errno==ENOENT)return 0;attempted=0;return -1;}
 unsigned char magic[8];uint32_t n=0,crc=0;PackEntry *table=NULL;
 if(fread(magic,1,8,f)!=8 || memcmp(magic,"PVZPNG1\0",8) || fread(&n,4,1,f)!=1 || fread(&crc,4,1,f)!=1 || !n || n>65536)goto fail;
 if(fseek(f,0,SEEK_END))goto fail;
 long size=ftell(f);if(size<0 || size>0x7fffffffL || (unsigned long)size<16u+(unsigned long)n*sizeof(PackEntry))goto fail;
 table=malloc((size_t)n*sizeof(*table));if(!table || fseek(f,16,SEEK_SET) || fread(table,sizeof(*table),n,f)!=n)goto fail;
 if((uint32_t)crc32(0,(const unsigned char*)table,(uInt)(n*sizeof(*table)))!=crc)goto fail;
 for(uint32_t i=0;i<n;i++){
  PackEntry *e=&table[i];
  if((i && table[i-1].hash>=e->hash) || e->offset<16u+n*sizeof(*table) || e->length<33 || e->length>16u*1024u*1024u ||
    (uint64_t)e->offset+e->length>(uint64_t)size || !e->width || !e->height || e->width>2048 || e->height>2048)goto fail;
 }
 pack=f;entries=table;count=n;
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
gpu_estimates=calloc(n,sizeof(*gpu_estimates));resident_models=calloc(n,sizeof(*resident_models));
#endif
return 1;
fail:
#if defined(PVZ_PERF_VITA_BUDGET)
 {long q=fseek(f,0,SEEK_END);long sz=q?-1:ftell(f);fprintf(stderr,"[pack] open fail n=%u size=%ld errno=%d\n",n,sz,errno);}
#endif
 free(table);fclose(f);attempted=0;return -1;
}
static const PackEntry *find_loaded(const char *relative){
 if(!relative || !pack || !entries)return NULL;
 uint64_t key=path_hash(relative);uint32_t lo=0,hi=count;
 while(lo<hi){uint32_t mid=lo+(hi-lo)/2;if(entries[mid].hash<key)lo=mid+1;else hi=mid;}
 return lo<count && entries[lo].hash==key?&entries[lo]:NULL;
}
static const PackEntry *find(const char *relative){if(open_pack()<=0)return NULL;return find_loaded(relative);}
int sprite_pack_probe_cached(const char *relative,unsigned long long *bytes){
 if(!pack || !entries)return -1;
 const PackEntry *e=find_loaded(relative);if(!e)return 0;
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
 unsigned i=(unsigned)(e-entries);if(!gpu_estimates || !gpu_estimates[i])return -1;
 if(bytes)*bytes=gpu_estimates[i];
#else
 if(bytes)*bytes=((e->width+31u)&~31u)*(unsigned long long)((e->height+7u)&~7u)*4u;
#endif
 return 1;
}
int sprite_pack_size_cached(const char *relative,unsigned *width,unsigned *height){
 if(!pack||!entries)return 0;
 const PackEntry *e=find_loaded(relative);if(!e)return 0;
 if(width)*width=e->width;
 if(height)*height=e->height;
 return 1;
}
int sprite_pack_probe(const char *relative,unsigned long long *bytes){ int status=open_pack();if(status<=0)return status;
 const PackEntry *e=find(relative);if(!e)return 0;
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
 unsigned i=(unsigned)(e-entries);
 unsigned long long estimate=gpu_estimates?gpu_estimates[i]:0;
 if(!estimate){
  unsigned char *h=main_probe.header;
  main_probe.entry=NULL;
  if(fseek(pack,(long)e->offset,SEEK_SET) || fread(h,1,sizeof(main_probe.header),pack)!=sizeof(main_probe.header) ||
     memcmp(h,"\211PNG\r\n\032\n",8) || memcmp(h+12,"IHDR",4))return -1;
  unsigned w=((unsigned)h[16]<<24)|((unsigned)h[17]<<16)|((unsigned)h[18]<<8)|h[19];
  unsigned height=((unsigned)h[20]<<24)|((unsigned)h[21]<<16)|((unsigned)h[22]<<8)|h[23];
  if(w!=e->width || height!=e->height)return -1;
  main_probe.entry=e;
  estimate=sprite_png_gpu_bytes(w,height,h[25]);
  if(gpu_estimates)gpu_estimates[i]=estimate;
  if(resident_models)resident_models[i]=sprite_png_resident_model(w,height,h[25]);
 }
 if(bytes)*bytes=estimate;
#else
 if(bytes)*bytes=((e->width+31u)&~31u)*(unsigned long long)((e->height+7u)&~7u)*4u;
#endif
 return 1;
}
int sprite_pack_resident_model_cached(const char *relative,unsigned long long *bytes){
#if defined(PVZ_VITA_BUILD) || defined(PVZ_PERF_VITA_BUDGET)
 const PackEntry *e=find_loaded(relative);if(!e||!resident_models)return 0;unsigned i=(unsigned)(e-entries);if(!resident_models[i])return 0;if(bytes)*bytes=resident_models[i];return 1;
#else
 return sprite_pack_probe_cached(relative,bytes);
#endif
}
static void *read_entry(FILE *file,PackProbe *probe,const PackEntry *e,size_t *length){
 unsigned char *b=malloc(e->length);if(!b)return NULL;
 size_t prefix=0;
 if(e==probe->entry){
  prefix=sizeof(probe->header);memcpy(b,probe->header,prefix);
 }
 /* Consume even on short read/CRC error. A retry must seek from the start. */
 probe->entry=NULL;
 if((!prefix && fseek(file,(long)e->offset,SEEK_SET)) ||
   fread(b+prefix,1,e->length-prefix,file)!=e->length-prefix ||
   (uint32_t)crc32(0,b,e->length)!=e->crc || memcmp(b,"\211PNG\r\n\032\n",8))goto fail;
 /* Bound all chunk reads before passing the buffer to libpng's memory API. */
 size_t at=8;int end=0;
 while(at+12<=e->length){
  uint32_t n=((uint32_t)b[at]<<24)|((uint32_t)b[at+1]<<16)|((uint32_t)b[at+2]<<8)|b[at+3];
  if(n>e->length-at-12)goto fail;
  if(!memcmp(b+at+4,"IEND",4)){if(n || at+12!=e->length)goto fail;end=1;break;}
  at+=(size_t)n+12;
 }
 if(!end)goto fail;
 if(length)*length=e->length;
 return b;
fail:free(b);return NULL;
}
void *sprite_pack_read(const char *relative,size_t *length){
 const PackEntry *e=find(relative);if(!e)return NULL;
 return read_entry(pack,&main_probe,e,length);
}
struct SpritePackReader { FILE *file; PackProbe probe; };
SpritePackReader *sprite_pack_reader_open(void){
 /* Explicit, paced render-thread reopen after a late mount. A cached
  * ENOENT must not defeat every future ensure_reader attempt. */
 if(!pack)attempted=0;
 if(open_pack()<=0)return NULL;
 FILE *f=fopen(SPRITE_PACK_PATH,"rb");if(!f)return NULL;
 SpritePackReader *r=malloc(sizeof(*r));
 if(!r){fclose(f);return NULL;}
 r->file=f;r->probe.entry=NULL;return r;
}
void *sprite_pack_reader_read(SpritePackReader *reader,const char *relative,size_t *length){
 if(!reader||!reader->file)return NULL;
 const PackEntry *e=find_loaded(relative);if(!e)return NULL;
 return read_entry(reader->file,&reader->probe,e,length);
}
/* Reads only the 26 header bytes a PNG IHDR needs and returns the colour type
 * byte, so a caller can reject a non-palette page without pulling the whole
 * entry (up to 1 MiB) off the pack. -1 means absent, unreadable or not a PNG. */
int sprite_pack_reader_color(SpritePackReader *reader,const char *relative){
 if(!reader||!reader->file)return -1;
 const PackEntry *e=find_loaded(relative);if(!e)return -1;
 unsigned char *h=reader->probe.header;
 reader->probe.entry=NULL;
 if(fseek(reader->file,(long)e->offset,SEEK_SET) ||
    fread(h,1,sizeof(reader->probe.header),reader->file)!=sizeof(reader->probe.header))return -1;
 if(memcmp(h,"\211PNG\r\n\032\n",8) || memcmp(h+12,"IHDR",4))return -1;
 reader->probe.entry=e;
 return h[25];
}
void sprite_pack_reader_close(SpritePackReader *reader){
 if(!reader)return;
 if(reader->file)fclose(reader->file);
 free(reader);
}
