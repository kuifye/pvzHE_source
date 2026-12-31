#ifndef PSV_RENDER_QUAD_TEST_VITA2D_H
#define PSV_RENDER_QUAD_TEST_VITA2D_H
#include <stddef.h>
typedef struct vita2d_texture {
    unsigned width, height;
} vita2d_texture;
typedef struct vita2d_texture_vertex {
    float x, y, z, u, v;
} vita2d_texture_vertex;
#define SCE_GXM_PRIMITIVE_TRIANGLE_STRIP 3
#define SCE_GXM_PRIMITIVE_TRIANGLES 4
unsigned vita2d_texture_get_width(const vita2d_texture *tex);
unsigned vita2d_texture_get_height(const vita2d_texture *tex);
void *vita2d_pool_memalign(size_t size, size_t alignment);
void vita2d_draw_array_textured(vita2d_texture *texture, int primitive,
                               const vita2d_texture_vertex *vertices,
                               size_t count, unsigned int tint);
void vita2d_draw_texture_tint_part_scale(vita2d_texture *texture,
    float x, float y, float tx, float ty, float tw, float th,
    float sx, float sy, unsigned int tint);
#endif
