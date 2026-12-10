#ifndef ASSET_DIAGNOSTICS_H
#define ASSET_DIAGNOSTICS_H
#include <vita2d.h>
#ifndef PVZ_ASSET_LOAD_DIAGNOSTICS
#define PVZ_ASSET_LOAD_DIAGNOSTICS 0
#endif
typedef struct {int valid,user,cdram,phycont;} AssetDiagMemory;
typedef struct {int enabled;const char *path,*source;char resolved[192];unsigned long long started,read_us,decode_gpu_us,total_us,gpu_create_us;unsigned gpu_create_calls;AssetDiagMemory before,after;} AssetLoadSample;
#if PVZ_ASSET_LOAD_DIAGNOSTICS
void asset_diag_init(void);
void asset_diag_shutdown(void);
void asset_diag_begin(AssetLoadSample *sample,const char *path);
unsigned long long asset_diag_now(const AssetLoadSample *sample);
void asset_diag_read_done(AssetLoadSample *sample,unsigned long long start);
void asset_diag_decode_done(AssetLoadSample *sample,unsigned long long start);
void asset_diag_source(AssetLoadSample *sample,const char *source);
void asset_diag_resolved(AssetLoadSample *sample,const char *resolved);
void asset_diag_end(AssetLoadSample *sample,const vita2d_texture *texture);
void asset_diag_almanac(int active);
void asset_diag_focus(int view,int zombie_type);
void asset_diag_animation_request(const char *path,int frames);
unsigned long long asset_diag_prepare_begin(void);
void asset_diag_prepare_end(unsigned long long start,unsigned pages,unsigned queued);
void asset_diag_poll(void);
#else
#define asset_diag_init() ((void)0)
#define asset_diag_shutdown() ((void)0)
#define asset_diag_begin(s,p) ((void)(s),(void)(p))
#define asset_diag_now(s) ((void)(s),0ULL)
#define asset_diag_read_done(s,t) ((void)(s),(void)(t))
#define asset_diag_decode_done(s,t) ((void)(s),(void)(t))
#define asset_diag_source(s,p) ((void)(s),(void)(p))
#define asset_diag_resolved(s,p) ((void)(s),(void)(p))
#define asset_diag_end(s,t) ((void)(s),(void)(t))
#define asset_diag_almanac(a) ((void)0)
#define asset_diag_focus(v,z) ((void)0)
#define asset_diag_animation_request(p,f) ((void)0)
#define asset_diag_prepare_begin() (0ULL)
#define asset_diag_prepare_end(t,p,q) ((void)(t),(void)(p),(void)(q))
#define asset_diag_poll() ((void)0)
#endif
#endif
