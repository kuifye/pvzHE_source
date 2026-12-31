#include "audio_settings.h"
#include "audio.h"
#include "audio_sfx.h"
#include "profile.h"
#include "input.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct {uint32_t magic,generation,volumes,checksum;} Record;
static int music=255,sfx=180,difficulty=2,face_swap,dirty;
static uint32_t generation;
static uint32_t hash(const Record *r){
 uint32_t h=2166136261u;const unsigned char *p=(const unsigned char*)r;
 for(int i=0;i<12;i++){h^=p[i];h*=16777619u;}return h;
}
static void path(char *out,size_t cap){
 const char *p=profile_path(0),*slash=strrchr(p,'/');
 if(slash)snprintf(out,cap,"%.*s/audio_settings.dat",(int)(slash-p),p);
 else snprintf(out,cap,"audio_settings.dat");
}
static void apply(void){audio_bgm_set_volume(music);audio_sfx_set_volume(sfx);input_set_face_swap(face_swap);}
void audio_settings_load(void){
 music=255;sfx=180;difficulty=2;face_swap=0;generation=0;dirty=0;
 char p[300];path(p,sizeof(p));FILE *f=fopen(p,"rb");
 if(f){for(int i=0;i<2;i++){Record r={0};if(fread(&r,sizeof(r),1,f)!=1)break;
  if(r.magic==0x31545541u && r.checksum==hash(&r) && !(r.volumes&0xfff80000u)
    &&r.generation>=generation){
   generation=r.generation;
   music=r.volumes&255;
   sfx=(r.volumes>>8)&255;
   /* Older records left these bits zero, which decodes to tier 1. */
   difficulty=((r.volumes>>16)&3)^1;
   face_swap=(r.volumes>>18)&1;
  }}
  fclose(f);}
 apply();
}
int audio_settings_volume(int c){return c?sfx:music;}
void audio_settings_set(int c,int v){
 if(v<0)v=0;if(v>255)v=255;int *value=c?&sfx:&music;
 if(*value==v)return;*value=v;dirty=1;apply();
}
int audio_settings_difficulty(void){int tier=profile_setup_tier();return tier>=0?tier:difficulty;}
void audio_settings_set_difficulty(int tier){
 if(tier<0 || tier>3 || difficulty==tier)return;
 difficulty=tier;
 dirty=1;
}
int audio_settings_face_swap(void){return face_swap;}
void audio_settings_set_face_swap(int enabled){
 enabled=enabled?1:0;
 if(face_swap==enabled)return;
 face_swap=enabled;dirty=1;apply();
}
int audio_settings_save(void){
 if(!dirty)return 1;
 char p[300];path(p,sizeof(p));FILE *f=fopen(p,"r+b");if(!f)f=fopen(p,"w+b");if(!f)return 0;
 Record r={0x31545541u,generation+1,(uint32_t)(music|(sfx<<8)|((difficulty^1)<<16)|(face_swap<<18)),0};r.checksum=hash(&r);
 int ok=fseek(f,(long)((r.generation&1)*sizeof(r)),SEEK_SET)==0
   &&fwrite(&r,sizeof(r),1,f)==1&&fflush(f)==0;
 if(fclose(f)!=0)ok=0;if(ok){generation=r.generation;dirty=0;}return ok;
}
