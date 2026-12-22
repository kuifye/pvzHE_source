#ifndef PVZ_DECODED_PAGE_CACHE_H
#define PVZ_DECODED_PAGE_CACHE_H
#include <vita2d.h>
typedef struct {unsigned hits,stores,reused_stores,evictions,allocation_failures;unsigned long long bytes,peak_bytes,budget_bytes,restore_us,restore_max_us,store_us;} DecodedPageStats;
#ifdef PVZ_DECODED_PAGE_CACHE
void decoded_page_cache_reset(void);
/* Scene exit only. UI pixels stay in the same bounded, evictable RAM tier. */
void decoded_page_cache_purge_animation(void);
void decoded_page_cache_drop_matching(int (*match)(const char *, const void *), const void *context);
void decoded_page_cache_unprotect(void);
void decoded_page_cache_set_priority(int (*priority)(const char *));
void decoded_page_cache_budget(unsigned long long bytes);
unsigned long long decoded_page_cache_get_budget(void);
int decoded_page_cache_probe(const char *key,unsigned long long *gpu_bytes);
vita2d_texture *decoded_page_cache_restore(const char *key);
void decoded_page_cache_mark_resident(const char *key);
void decoded_page_cache_store(const char *key,vita2d_texture *texture,unsigned long long gpu_bytes,unsigned long long resident_bytes);
unsigned long long decoded_page_cache_resident_model(const char *key);
void decoded_page_cache_stats(DecodedPageStats *out);
#else
static inline void decoded_page_cache_reset(void){}
static inline void decoded_page_cache_purge_animation(void){}
static inline void decoded_page_cache_drop_matching(int (*match)(const char *, const void *), const void *context){(void)match;(void)context;}
static inline void decoded_page_cache_unprotect(void){}
static inline void decoded_page_cache_set_priority(int (*priority)(const char*)){(void)priority;}
static inline void decoded_page_cache_budget(unsigned long long bytes){(void)bytes;}
static inline unsigned long long decoded_page_cache_get_budget(void){return 0;}
static inline int decoded_page_cache_probe(const char *key,unsigned long long *bytes){(void)key;(void)bytes;return 0;}
static inline vita2d_texture *decoded_page_cache_restore(const char *key){(void)key;return 0;}
static inline void decoded_page_cache_mark_resident(const char *key){(void)key;}
static inline void decoded_page_cache_store(const char *key,vita2d_texture *texture,unsigned long long bytes,unsigned long long resident){(void)key;(void)texture;(void)bytes;(void)resident;}
static inline unsigned long long decoded_page_cache_resident_model(const char *key){(void)key;return 0;}
static inline void decoded_page_cache_stats(DecodedPageStats *out){*out=(DecodedPageStats){0};}
#endif
#endif
