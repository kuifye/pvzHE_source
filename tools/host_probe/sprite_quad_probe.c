/* Host contract test for the immediate sprite quad backend.
 * Does not model GPU scheduling, render target blending or Vita memory. */
#include <assert.h>
#include <math.h>
#include <string.h>
#include "sprite_quad.h"

static int draws_array, draws_tint, pool_exhausted;
static vita2d_texture_vertex pool[4], observed[4];
static struct {
    vita2d_texture *tex;
    float x,y,tx,ty,tw,th,sx,sy;
    unsigned tint;
} last;
static int last_primitive;

unsigned vita2d_texture_get_width(const vita2d_texture *tex) { return tex->width; }
unsigned vita2d_texture_get_height(const vita2d_texture *tex) { return tex->height; }
void *vita2d_pool_memalign(size_t size, size_t alignment) {
    (void)alignment;
    assert(size == sizeof(pool));
    return pool_exhausted ? NULL : pool;
}
void vita2d_draw_array_textured(vita2d_texture *t, int prim,
    const vita2d_texture_vertex *v, size_t count, unsigned tint) {
    assert(count == 4);
    draws_array++;
    last.tex=t;last.tint=tint;last_primitive=prim;
    memcpy(observed,v,sizeof(observed));
}
void vita2d_draw_texture_tint_part_scale(vita2d_texture *t,
    float x,float y,float tx,float ty,float tw,float th,
    float sx,float sy,unsigned tint) {
    draws_tint++;
    last.tex=t;last.x=x;last.y=y;
    last.tx=tx;last.ty=ty;last.tw=tw;last.th=th;
    last.sx=sx;last.sy=sy;last.tint=tint;
}
static int eq(float a, float b) { return fabsf(a-b)<0.00001f; }
static void reset(void){
    draws_array=draws_tint=pool_exhausted=0;
    memset(pool,0,sizeof(pool));memset(observed,0,sizeof(observed));
    memset(&last,0,sizeof(last));
}
int main(void) {
    vita2d_texture tex={200,100};
    SpriteQuadCommand q={&tex,100,13,40,20,30,10,2,3,0x80eeccffu,0};
    reset(); sprite_quad_submit(&q);
    assert(draws_tint==1 && draws_array==0 && last.tex==&tex);
    assert(eq(last.x,100)&&eq(last.y,13));
    assert(eq(last.tx,40)&&eq(last.ty,20));
    assert(eq(last.tw,30)&&eq(last.th,10));
    assert(eq(last.sx,2)&&eq(last.sy,3)&&last.tint==q.tint);

    reset();q.mirrored=1;sprite_quad_submit(&q);
    assert(draws_tint==0 && draws_array==1);
    assert(last.tex==&tex && last.tint==q.tint);
    assert(last_primitive==SCE_GXM_PRIMITIVE_TRIANGLE_STRIP);
    assert(eq(observed[0].x,40)&&eq(observed[0].y,13));
    assert(eq(observed[1].x,100)&&eq(observed[1].y,13));
    assert(eq(observed[2].x,40)&&eq(observed[2].y,43));
    assert(eq(observed[3].x,100)&&eq(observed[3].y,43));
    assert(eq(observed[0].u,.35f)&&eq(observed[1].u,.20f));
    assert(eq(observed[2].u,.35f)&&eq(observed[3].u,.20f));
    assert(eq(observed[0].v,.20f)&&eq(observed[2].v,.30f));
    for(int i=0;i<4;i++) assert(eq(observed[i].z,.5f));

    reset();pool_exhausted=1;sprite_quad_submit(&q);
    assert(draws_array==0 && draws_tint==1);
    assert(eq(last.x,100)&&eq(last.y,13)&&eq(last.sx,-2));
    assert(eq(last.sy,3)&&last.tint==q.tint);

    reset();q.tex_w=0;sprite_quad_submit(&q);
    assert(!draws_array && !draws_tint);
    q.tex_w=30;q.texture=NULL;sprite_quad_submit(&q);
    assert(!draws_array && !draws_tint);
    return 0;
}
