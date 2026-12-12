#ifndef PVZ_PNG_CPU_DECODE_H
#define PVZ_PNG_CPU_DECODE_H
#include <stddef.h>
/* CPU-side P8 decode: libpng -> tightly packed 8-bit indices + RGBA palette.
 *
 * Deliberately free of vita2d / GXM / arena / cache bookkeeping so it can run
 * on a worker thread. Only the indexed (P8) path lives here; every other PNG
 * keeps the original libvita2d path on the render thread.
 *
 * pixels is width*height bytes with row stride == width. The GPU texture
 * stride is wider than width, so the render thread copies row by row; the
 * padding tail stays uninitialised, exactly as it was when libpng wrote
 * straight into the texture. */
typedef struct {
    unsigned width, height;
    unsigned char *pixels;
    size_t pixels_bytes;
    unsigned char palette[1024];
} PngCpuImage;

#define PNG_CPU_DECODE_ERROR       (-1)
#define PNG_CPU_DECODE_NOT_INDEXED 0
#define PNG_CPU_DECODE_OK          1

/* Returns PNG_CPU_DECODE_NOT_INDEXED without touching out when this image
 * would not take the P8 path, so callers can fall back cheaply. */
int png_cpu_decode_indexed(const void *data, size_t length, PngCpuImage *out);
void png_cpu_image_free(PngCpuImage *image);
#endif
