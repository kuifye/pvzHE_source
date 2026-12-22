#ifndef PVZ_PNG_DECODE_WORKER_H
#define PVZ_PNG_DECODE_WORKER_H
#include "png_cpu_decode.h"
/* Single background decoder for the P8 animation-page path.
 *
 * The worker owns no GPU state: it reads sprite_pages.pak through its own
 * FILE handle (or a loose file) and runs libpng into a CPU buffer. The render
 * thread creates the texture, copies rows in and keeps every budget, eviction
 * and ledger decision exactly where it was. With the worker disabled or not
 * running, every call here is a cheap no-op and the original synchronous
 * decode runs unchanged. */
void png_decode_worker_start(void);
/* Render-thread only: try a failed start once after a cooldown; independently
 * retry missing pack handles at a bounded rate. stop() disarms both paths.
 * No clock or I/O after a successful start with a reader. */
void png_decode_worker_ensure_reader(void);
void png_decode_worker_stop(void);
int  png_decode_worker_running(void);

/* Queue a decode. Duplicates for the same key are dropped. No I/O. */
void png_decode_worker_submit(const char *key, const char *relative, int packed);

/* Mark a queued/active decode for this key as unwanted; the caller is about
 * to decode the page synchronously and the result would be wasted. */
void png_decode_worker_cancel(const char *key);

/* Non-blocking. Returns 1 when a finished job for key was taken. */
int png_decode_worker_take(const char *key, PngCpuImage *out, int *not_indexed);

/* Waits up to timeout_us, but only while the key is queued or decoding.
 * Returns 1 on a taken result, 0 when it is not in flight or the wait
 * expired. Never blocks on a key the worker does not know about. */
int png_decode_worker_wait(const char *key, PngCpuImage *out, int *not_indexed,
                           unsigned long long timeout_us);

void png_decode_worker_stats(unsigned *submitted, unsigned *decoded,
                             unsigned *dropped, unsigned *cancelled,
                             unsigned *not_indexed, unsigned *queue_depth,
                             unsigned long long *decode_us,
                             unsigned long long *decode_max_us);
#endif
