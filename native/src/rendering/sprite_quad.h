#ifndef SPRITE_QUAD_H
#define SPRITE_QUAD_H
#include <vita2d.h>
#include <stddef.h>

/* T04: Immutable presentation command. The animation system decides which
 * page, frame, armor layer and tint are correct; this backend only submits
 * the resolved quad. Commands are deliberately issued immediately until a
 * verified, order-preserving batching system is in place. */
typedef struct {
    vita2d_texture *texture;
    float x, y;                /* normal: top-left; mirror: right edge */
    float tex_x, tex_y, tex_w, tex_h;
    float scale_x, scale_y;
    unsigned int tint;
    int mirrored;
} SpriteQuadCommand;

/* Returns without touching the GPU when the input rectangle is invalid.
 * Emits exactly one textured draw; no sorting, caching or delayed submission. */
void sprite_quad_submit(const SpriteQuadCommand *cmd);

/* T11 explicit ordered batch, disabled unless the caller opts in. NEVER
 * collects commands across calls: shader/scissor/blend changes outside this
 * array cannot be observed here. The array's order is the compositing order.
 * Only adjacent commands with identical texture+tint are batchable; barriers
 * (different texture/tint, invalid geometry, unsupported transforms) flush.
 * Returns the actual number of immediate/batched backend calls.
 *
 * Callers must not change GPU state between elements of an array. Until
 * PSV blend and layer-order acceptance, normal production drawing continues
 * to call sprite_quad_submit() and remains byte-for-byte unchanged. */
size_t sprite_quad_submit_ordered(const SpriteQuadCommand *commands,
                                  size_t count, int allow_batch);

#endif
