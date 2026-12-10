#include "sprite_quad.h"
#include "sprite_draw_stats.h"

/* T04: Actual Vita2D submission is owned here, not by the zombie animation
 * state machine. The negative-scale fallback on vertex-pool exhaustion is
 * intentionally kept identical to the established zombie draw path. */
void sprite_quad_submit(const SpriteQuadCommand *cmd) {
    if (!cmd || !cmd->texture || cmd->tex_w <= 0.0f || cmd->tex_h <= 0.0f)
        return;
    vita2d_texture *tex = cmd->texture;
    if (!cmd->mirrored) {
        vita2d_draw_texture_tint_part_scale(tex, cmd->x, cmd->y,
            cmd->tex_x, cmd->tex_y, cmd->tex_w, cmd->tex_h,
            cmd->scale_x, cmd->scale_y, cmd->tint);
        return;
    }
    float tw = (float)vita2d_texture_get_width(tex);
    float th = (float)vita2d_texture_get_height(tex);
    if (tw <= 0.0f || th <= 0.0f) return;
    vita2d_texture_vertex *vt = (vita2d_texture_vertex *)vita2d_pool_memalign(
        4 * sizeof(vita2d_texture_vertex), sizeof(vita2d_texture_vertex));
    if (!vt) {
        vita2d_draw_texture_tint_part_scale(tex, cmd->x, cmd->y,
            cmd->tex_x, cmd->tex_y, cmd->tex_w, cmd->tex_h,
            -cmd->scale_x, cmd->scale_y, cmd->tint);
        return;
    }
    unsigned long long quad_timer = sprite_profile_begin(SDS_PHASE_QUAD_MATH);
    float tu0 = cmd->tex_x / tw, tu1 = (cmd->tex_x + cmd->tex_w) / tw;
    float tv0 = cmd->tex_y / th, tv1 = (cmd->tex_y + cmd->tex_h) / th;
    float w = cmd->tex_w * cmd->scale_x, hh = cmd->tex_h * cmd->scale_y;
    float x0 = cmd->x - w, x1 = cmd->x;
    vt[0].x = x0; vt[0].y = cmd->y;      vt[0].z = 0.5f; vt[0].u = tu1; vt[0].v = tv0;
    vt[1].x = x1; vt[1].y = cmd->y;      vt[1].z = 0.5f; vt[1].u = tu0; vt[1].v = tv0;
    vt[2].x = x0; vt[2].y = cmd->y + hh; vt[2].z = 0.5f; vt[2].u = tu1; vt[2].v = tv1;
    vt[3].x = x1; vt[3].y = cmd->y + hh; vt[3].z = 0.5f; vt[3].u = tu0; vt[3].v = tv1;
    sprite_profile_end(SDS_PHASE_QUAD_MATH, quad_timer);
    vita2d_draw_array_textured(tex, SCE_GXM_PRIMITIVE_TRIANGLE_STRIP, vt, 4, cmd->tint);
}

/* Opt-in T11 batching. Even when enabled, the default draw path remains
 * immediate. Every contiguous run is kept in original order, never sorted.
 * An explicit array boundary is also a barrier: external Vita2D calls may
 * change clipping, blending or pipeline state between arrays. */
#define SPRITE_QUAD_BATCH_MAX 32u

static int quad_valid(const SpriteQuadCommand *c) {
    return c && c->texture && c->tex_w > 0.0f && c->tex_h > 0.0f;
}
static int quad_batchable(const SpriteQuadCommand *c) {
    return quad_valid(c) && c->scale_x > 0.0f && c->scale_y > 0.0f;
}
static void quad_vertices(vita2d_texture_vertex *out,
                          const SpriteQuadCommand *c,
                          float texture_w, float texture_h) {
    const float scaled_w=c->tex_w*c->scale_x, scaled_h=c->tex_h*c->scale_y;
    const float x0=c->mirrored ? c->x-scaled_w : c->x;
    const float x1=x0+scaled_w, y0=c->y, y1=y0+scaled_h;
    const float low_u=c->tex_x/texture_w;
    const float high_u=(c->tex_x+c->tex_w)/texture_w;
    const float u0=c->mirrored ? high_u : low_u;
    const float u1=c->mirrored ? low_u : high_u;
    const float v0=c->tex_y/texture_h;
    const float v1=(c->tex_y+c->tex_h)/texture_h;
    /* GL/GXM triangle list in exact original quad order:
     * TL,TR,BL and BL,TR,BR. Adjacent semi-transparent quads are never
     * reordered or grouped with another tint or texture. */
    out[0]=(vita2d_texture_vertex){x0,y0,0.5f,u0,v0};
    out[1]=(vita2d_texture_vertex){x1,y0,0.5f,u1,v0};
    out[2]=(vita2d_texture_vertex){x0,y1,0.5f,u0,v1};
    out[3]=out[2];
    out[4]=out[1];
    out[5]=(vita2d_texture_vertex){x1,y1,0.5f,u1,v1};
}

size_t sprite_quad_submit_ordered(const SpriteQuadCommand *commands,
                                  size_t count, int allow_batch) {
    if (!commands || !count) return 0;
    size_t issued=0;
    for (size_t i=0;i<count;) {
        if (!quad_valid(&commands[i])) { ++i; continue; }
        if (!allow_batch || !quad_batchable(&commands[i])) {
            sprite_quad_submit(&commands[i++]);
            ++issued;
            continue;
        }
        const SpriteQuadCommand *first=&commands[i];
        size_t n=1;
        while (i+n<count && n<SPRITE_QUAD_BATCH_MAX) {
            const SpriteQuadCommand *q=&commands[i+n];
            if (!quad_batchable(q) || q->texture!=first->texture ||
                q->tint!=first->tint) break;
            ++n;
        }
        if (n<2) {
            sprite_quad_submit(&commands[i]);
            ++issued; ++i;
            continue;
        }
        vita2d_texture *tex=first->texture;
        float tw=(float)vita2d_texture_get_width(tex);
        float th=(float)vita2d_texture_get_height(tex);
        vita2d_texture_vertex *verts=NULL;
        if (tw>0.0f && th>0.0f) {
            verts=(vita2d_texture_vertex *)vita2d_pool_memalign(
                n*6u*sizeof(vita2d_texture_vertex),
                sizeof(vita2d_texture_vertex));
        }
        if (!verts) {
            /* Allocation failure is a strict no-reordering fallback.
             * Count all immediate calls; no partial batched submissions. */
            for(size_t j=0;j<n;++j) {
                sprite_quad_submit(&commands[i+j]);
                ++issued;
            }
        } else {
            unsigned long long timer=sprite_profile_begin(SDS_PHASE_QUAD_MATH);
            for(size_t j=0;j<n;++j)
                quad_vertices(&verts[j*6u],&commands[i+j],tw,th);
            sprite_profile_end(SDS_PHASE_QUAD_MATH,timer);
            vita2d_draw_array_textured(tex,SCE_GXM_PRIMITIVE_TRIANGLES,
                                       verts,n*6u,first->tint);
            ++issued;
        }
        i+=n;
    }
    return issued;
}
