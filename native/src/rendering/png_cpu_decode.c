#include "png_cpu_decode.h"
#include "indexed_png.h"
#include <string.h>
#include <stdlib.h>

#ifdef PVZ_VITA_BUILD
#include <png.h>
#include <stdint.h>

typedef struct {
    const unsigned char *data;
    size_t length, at;
    png_bytep *rows;
} CpuRead;

static void cpu_read(png_structp png, png_bytep out, png_size_t n) {
    CpuRead *r = png_get_io_ptr(png);
    if (n > r->length - r->at) png_error(png, "truncated indexed PNG");
    memcpy(out, r->data + r->at, n);
    r->at += n;
}

int png_cpu_decode_indexed(const void *data, size_t length, PngCpuImage *out) {
    if (!data || !out || length < 33) return PNG_CPU_DECODE_ERROR;
    memset(out, 0, sizeof(*out));
    const unsigned char *head = data;
    /* Cheap header gate before libpng allocates anything. */
    if (head[25] != PNG_COLOR_TYPE_PALETTE) return PNG_CPU_DECODE_NOT_INDEXED;
    unsigned hw = ((unsigned)head[16] << 24) | ((unsigned)head[17] << 16) |
                  ((unsigned)head[18] << 8) | head[19];
    unsigned hh = ((unsigned)head[20] << 24) | ((unsigned)head[21] << 16) |
                  ((unsigned)head[22] << 8) | head[23];
    if (!sprite_png_uses_indexed(hw, hh, head[25])) return PNG_CPU_DECODE_NOT_INDEXED;

    CpuRead *r = calloc(1, sizeof(*r));
    if (!r) return PNG_CPU_DECODE_ERROR;
    r->data = data;
    r->length = length;
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png) { free(r); return PNG_CPU_DECODE_ERROR; }
    png_infop info = png_create_info_struct(png);
    if (!info) { png_destroy_read_struct(&png, NULL, NULL); free(r); return PNG_CPU_DECODE_ERROR; }
    if (setjmp(png_jmpbuf(png))) {
        free(r->rows);
        free(out->pixels);
        memset(out, 0, sizeof(*out));
        png_destroy_read_struct(&png, &info, NULL);
        free(r);
        return PNG_CPU_DECODE_ERROR;
    }
    png_set_read_fn(png, r, cpu_read);
    png_read_info(png, info);
    unsigned width = png_get_image_width(png, info);
    unsigned height = png_get_image_height(png, info);
    if (!width || !height || width > 4096 || height > 4096 ||
        png_get_color_type(png, info) != PNG_COLOR_TYPE_PALETTE)
        png_error(png, "unsupported indexed PNG");
    png_colorp palette = NULL;
    int colors = 0;
    png_bytep alpha = NULL;
    int alphas = 0;
    if (!png_get_PLTE(png, info, &palette, &colors) || colors < 1 || colors > 256)
        png_error(png, "invalid palette");
    png_get_tRNS(png, info, &alpha, &alphas, NULL);
    /* Keep index samples; only unpack 1/2/4-bit indices to one byte each. */
    if (png_get_bit_depth(png, info) < 8) png_set_packing(png);
    png_set_interlace_handling(png);
    png_read_update_info(png, info);
    if (png_get_rowbytes(png, info) != width) png_error(png, "invalid indexed stride");
    out->pixels_bytes = (size_t)width * height;
    out->pixels = malloc(out->pixels_bytes);
    if (!out->pixels) png_error(png, "indexed pixel allocation failed");
    out->width = width;
    out->height = height;
    r->rows = malloc(height * sizeof(*r->rows));
    if (!r->rows) png_error(png, "indexed rows allocation failed");
    for (unsigned y = 0; y < height; ++y) r->rows[y] = out->pixels + (size_t)y * width;
    png_read_image(png, r->rows);
    png_read_end(png, NULL);
    /* Same palette rule as the direct-to-GPU decoder: a fully transparent
     * entry contributes black so premultiplied sampling cannot bleed. */
    for (int i = 0; i < colors; ++i) {
        unsigned a = i < alphas ? alpha[i] : 255;
        out->palette[i * 4]     = a ? palette[i].red   : 0;
        out->palette[i * 4 + 1] = a ? palette[i].green : 0;
        out->palette[i * 4 + 2] = a ? palette[i].blue  : 0;
        out->palette[i * 4 + 3] = (unsigned char)a;
    }
    free(r->rows);
    free(r);
    png_destroy_read_struct(&png, &info, NULL);
    return PNG_CPU_DECODE_OK;
}

#else

/* Host builds keep the original libvita2d path: no libpng dependency and no
 * behaviour change for the PC harness. */
int png_cpu_decode_indexed(const void *data, size_t length, PngCpuImage *out) {
    (void)data;
    (void)length;
    if (out) memset(out, 0, sizeof(*out));
    return PNG_CPU_DECODE_NOT_INDEXED;
}

#endif

void png_cpu_image_free(PngCpuImage *image) {
    if (!image) return;
    free(image->pixels);
    image->pixels = NULL;
    image->pixels_bytes = 0;
}
