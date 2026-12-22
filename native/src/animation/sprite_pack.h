#ifndef SPRITE_PACK_H
#define SPRITE_PACK_H
#include <stddef.h>
/* Optional immutable PNG container; loose PNG and app0 fallback stay supported. */
/* 1 = present, 0 = absent, -1 = retryable index/I/O failure. */
int sprite_pack_probe(const char *relative,unsigned long long *gpu_bytes);
/* No file I/O or initialization. 1=known size, 0=not in loaded index, -1=unknown. */
int sprite_pack_probe_cached(const char *relative,unsigned long long *gpu_bytes);
/* Page dimensions straight from the index. Pure lookup, no I/O, no estimate;
 * lets a caller decide whether a page is worth background work before the
 * first probe has ever priced it. */
int sprite_pack_size_cached(const char *relative,unsigned *width,unsigned *height);
int sprite_pack_resident_model_cached(const char *relative,unsigned long long *bytes);
void *sprite_pack_read(const char *relative,size_t *length);
void sprite_pack_reset(void);
/* Independent read handle for a background thread. The shared FILE* above is
 * not reentrant (fseek+fread), so the worker opens its own descriptor while
 * reusing the already-loaded, read-only entry table. Open on the render
 * thread: it may need to initialize the pack index, which is not reentrant.
 * Each handle has one owner, including its one-use header probe. Stop/join
 * every reader before sprite_pack_reset releases the immutable index. */
typedef struct SpritePackReader SpritePackReader;
SpritePackReader *sprite_pack_reader_open(void);
void *sprite_pack_reader_read(SpritePackReader *reader,const char *relative,size_t *length);
/* PNG colour type from the IHDR only; -1 when absent or unreadable. */
int sprite_pack_reader_color(SpritePackReader *reader,const char *relative);
void sprite_pack_reader_close(SpritePackReader *reader);
#endif
