#ifndef TEXTURE_RETIRE_H
#define TEXTURE_RETIRE_H
#include <vita2d.h>
/* Retire only after the submitted frame has finished on the GPU. */
/* Caller hint is used only when mapping info cannot be established. The
 * queued byte count is based on the actual GPU allocation where possible. */
int texture_retire(vita2d_texture *texture, unsigned long long estimated_bytes);
typedef struct {
    unsigned queued,queue_full,flushes,freed_textures,estimated_allocations;
    unsigned long long wait_us,wait_max_us,freed_bytes;
} TextureRetireStats;
void texture_retire_stats(TextureRetireStats *out);
unsigned long long texture_retire_pending_bytes(void);
void texture_retire_flush(void);
/* Detach a scene-owned texture, making room in the retire queue if needed. */
void texture_retire_owned(vita2d_texture **texture);
/* Run between prepare and start_drawing, never during an open draw pass. */
void texture_retire_before_draw(void);
void texture_retire_finish_frame(void);
#endif
