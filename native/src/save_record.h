#ifndef SAVE_RECORD_H
#define SAVE_RECORD_H
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
/* One current schema, strict length/checksum; backup is recovery, not migration. */
typedef struct {uint32_t magic,version,bytes,checksum;} SaveRecordHeader;
static inline uint32_t save_record_hash(const void *data,size_t n){const unsigned char *p=data;uint32_t h=2166136261u;while(n--){h^=*p++;h*=16777619u;}return h;}
/* Read into a private candidate so a truncated/corrupt primary cannot poison
 * the caller's live state before a valid .bak is considered. */
static inline int save_record_read_one(const char *path,uint32_t magic,void *data,size_t n){
 if(!path||!*path||(n&&!data)||n>UINT32_MAX)return 0;
 FILE *f=fopen(path,"rb");if(!f)return 0;
 SaveRecordHeader h;
 int ok=fread(&h,sizeof(h),1,f)==1&&h.magic==magic&&h.version==1&&h.bytes==(uint32_t)n;
 unsigned char *candidate=NULL;
 if(ok){
  candidate=malloc(n?n:1);
  if(!candidate)ok=0;
  else ok=fread(candidate,1,n,f)==n&&fgetc(f)==EOF&&!ferror(f)
         &&h.checksum==save_record_hash(candidate,n);
 }
 if(fclose(f)!=0)ok=0;
 if(ok&&n)memcpy(data,candidate,n);
 free(candidate);
 return ok;
}
static inline int save_record_read_plain(const char *path,uint32_t magic,void *data,size_t n){
 if(!path || !*path)return 0;
 if(save_record_read_one(path,magic,data,n))return 1;
 char bak[288];if(snprintf(bak,sizeof(bak),"%s.bak",path)>=(int)sizeof(bak))return 0;
 return save_record_read_one(bak,magic,data,n);
}
static inline int save_record_write_plain(const char *path,uint32_t magic,const void *data,size_t n){
 if(!path || !*path || n>UINT32_MAX)return 0;
 char tmp[288],bak[288];
 if(snprintf(tmp,sizeof(tmp),"%s.tmp",path)>=(int)sizeof(tmp) || snprintf(bak,sizeof(bak),"%s.bak",path)>=(int)sizeof(bak))return 0;
 SaveRecordHeader h={magic,1,(uint32_t)n,save_record_hash(data,n)};
 FILE *f=fopen(tmp,"wb");if(!f)return 0;
 int ok=fwrite(&h,sizeof(h),1,f)==1 && fwrite(data,1,n,f)==n && fflush(f)==0;if(fclose(f)!=0)ok=0;if(!ok)return 0;
 /* v395：战斗结束时堆可能几乎耗尽（实测 arena 仅剩 14.9KB，而进度记录的
  * 校验缓冲要 ~17.8KB），malloc 失败曾把胜利流程楔死成永久白屏重试。
  * 拿不到校验缓冲时跳过读回校验，直接提交已 fflush/fclose 的 tmp 文件；
  * 旧记录有效性未知时移到 .bak 而不是删除，保证读路径的 .bak 兜底仍可用。 */
 void *check=malloc(n?n:1);
 int previous=0,keep_bak=0;
 if(check){
  ok=save_record_read_one(tmp,magic,check,n) && !memcmp(check,data,n);
  previous=ok && save_record_read_one(path,magic,check,n);free(check);
  if(!ok)return 0;
 }else{
  if(rename(path,bak)==0)keep_bak=1;
  else if(errno!=ENOENT)return 0;
 }
 if(previous){if(remove(bak)!=0 && errno!=ENOENT)return 0;if(rename(path,bak)!=0)return 0;}
 else if(!keep_bak && remove(path)!=0 && errno!=ENOENT)return 0; /* retain any valid backup */
 if(rename(tmp,path)!=0){if(previous||keep_bak)(void)rename(bak,path);return 0;}
 return 1;
}
/* A committed purchase journal is authoritative until BOTH records are saved.
 * Readers overlay it; writers must finish recovery before replacing either file.
 * This handles interrupted record promotion without treating two renames as atomic. */
#define SAVE_PAIR_MAGIC 0x31525053u
typedef struct {char path[2][256];uint32_t magic[2],bytes[2];} SavePair;
static inline int save_pair_path(const char *path,char *out,size_t cap){
 const char *a=path?strstr(path,"_progress_v1.dat"):NULL;
 if(!a&&path)a=strstr(path,"_zen_v1.dat");
 if(!a || (strcmp(a,"_progress_v1.dat")&&strcmp(a,"_zen_v1.dat")))return 0;
 int n=snprintf(out,cap,"%.*s_purchase.txn",(int)(a-path),path);return n>0&&(size_t)n<cap;
}
/* -1: a journal exists but cannot be read safely; 0: no journal; 1: valid. */
static inline int save_pair_load(const char *journal,SavePair **out){
 *out=NULL;FILE *f=fopen(journal,"rb");if(!f)return errno==ENOENT?0:-1;
 SaveRecordHeader h;int ok=fread(&h,sizeof(h),1,f)==1;fclose(f);
 if(!ok||h.magic!=SAVE_PAIR_MAGIC||h.version!=1||h.bytes<sizeof(SavePair)||h.bytes>1024u*1024u)return -1;
 SavePair *p=malloc(h.bytes);if(!p)return -1;
 if(!save_record_read_one(journal,SAVE_PAIR_MAGIC,p,h.bytes)){free(p);return -1;}
 unsigned long long total=sizeof(*p)+(unsigned long long)p->bytes[0]+p->bytes[1];char derived[288];
 for(int i=0;i<2;i++)if(!memchr(p->path[i],0,sizeof(p->path[i]))||!save_pair_path(p->path[i],derived,sizeof(derived))||strcmp(derived,journal)){free(p);return -1;}
 if(total!=h.bytes||!strcmp(p->path[0],p->path[1])){free(p);return -1;}
 *out=p;return 1;
}
static inline int save_pair_recover(const char *journal){
 SavePair *p;int status=save_pair_load(journal,&p);if(status<=0)return status==0;
 const unsigned char *data=(const unsigned char*)(p+1);
 int ok=save_record_write_plain(p->path[0],p->magic[0],data,p->bytes[0])&&save_record_write_plain(p->path[1],p->magic[1],data+p->bytes[0],p->bytes[1]);
 free(p);if(!ok)return 0;
 if(remove(journal)!=0)return 0;
 char bak[304];snprintf(bak,sizeof(bak),"%s.bak",journal);(void)remove(bak);return 1;
}
static inline int save_record_read(const char *path,uint32_t magic,void *data,size_t n){
 char journal[288];if(save_pair_path(path,journal,sizeof(journal))){
  SavePair *p;int status=save_pair_load(journal,&p);if(status<0)return 0;
  if(status>0){int found=-1;for(int i=0;i<2;i++)if(!strcmp(path,p->path[i]))found=i;
   int ok=found>=0&&p->magic[found]==magic&&p->bytes[found]==n;
   if(ok)memcpy(data,(unsigned char*)(p+1)+(found?p->bytes[0]:0),n);
   free(p);return ok;}
 }
 return save_record_read_plain(path,magic,data,n);
}
static inline int save_record_write(const char *path,uint32_t magic,const void *data,size_t n){
 char journal[288];if(save_pair_path(path,journal,sizeof(journal))&&!save_pair_recover(journal))return 0;
 return save_record_write_plain(path,magic,data,n);
}
static inline int save_record_write_pair(const char *a,uint32_t am,const void *ad,size_t an,const char *b,uint32_t bm,const void *bd,size_t bn){
 char journal[288],other[288];if(!save_pair_path(a,journal,sizeof(journal))||!save_pair_path(b,other,sizeof(other))||strcmp(journal,other)||!strcmp(a,b)||strlen(a)>=256||strlen(b)>=256)return 0;
 if(an>1024u*1024u||bn>1024u*1024u||an+bn+sizeof(SavePair)>1024u*1024u||!save_pair_recover(journal))return 0;
 size_t n=sizeof(SavePair)+an+bn;SavePair *p=calloc(1,n);if(!p)return 0;
 strcpy(p->path[0],a);strcpy(p->path[1],b);p->magic[0]=am;p->magic[1]=bm;p->bytes[0]=(uint32_t)an;p->bytes[1]=(uint32_t)bn;
 memcpy(p+1,ad,an);memcpy((unsigned char*)(p+1)+an,bd,bn);
 int committed=save_record_write_plain(journal,SAVE_PAIR_MAGIC,p,n);free(p);
 if(committed)(void)save_pair_recover(journal);
 /* The journal is the commit point. Failure to promote either record is
  * deferred recovery, not a failed purchase that may be charged again. */
 return committed;
}

#endif
