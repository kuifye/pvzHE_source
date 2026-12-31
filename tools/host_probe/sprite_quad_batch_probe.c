/* T11 host contract for actual sprite_quad_submit_ordered implementation.
 * Tests exact GPU submission order, mirrored coordinates, barrier handling,
 * and vertex-pool failure fallback with the same production .c. */
#include <assert.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "sprite_quad.h"

static int exhausted, call_count;
static vita2d_texture_vertex pool[6u*32u], vertices[6u*32u];
struct Event { int prim; size_t n; vita2d_texture *tex; unsigned tint; };
static struct Event events[128];
static int eq(float a,float b) { return fabsf(a-b)<.00001f; }
unsigned vita2d_texture_get_width(const vita2d_texture *p){return p->width;}
unsigned vita2d_texture_get_height(const vita2d_texture *p){return p->height;}
void *vita2d_pool_memalign(size_t n,size_t alignment) {
    (void)alignment;
    assert(n<=sizeof(pool));
    return exhausted?NULL:pool;
}
void vita2d_draw_array_textured(vita2d_texture *texture,int prim,
    const vita2d_texture_vertex *v,size_t n,unsigned tint) {
    assert(call_count<128);
    events[call_count++]=(struct Event){prim,n,texture,tint};
    assert(n<=sizeof(vertices)/sizeof(vertices[0]));
    memcpy(vertices,v,n*sizeof(v[0]));
}
void vita2d_draw_texture_tint_part_scale(vita2d_texture *texture,
    float x,float y,float tx,float ty,float w,float h,
    float sx,float sy,unsigned tint) {
    (void)x;(void)y;(void)tx;(void)ty;(void)w;(void)h;(void)sx;(void)sy;
    assert(call_count<128);
    events[call_count++]=(struct Event){0,0,texture,tint};
}
static void reset(void) {
    call_count=exhausted=0;memset(events,0,sizeof(events));
    memset(vertices,0,sizeof(vertices));
}
int main(void) {
    vita2d_texture a={200u,100u}, b={400u,300u};
    SpriteQuadCommand q[]={
        {&a,20,30,10,5,20,10,1,1,0xFFFFFFFFu,0},
        {&a,80,40,10,5,20,10,2,3,0xFFFFFFFFu,1},
        {&b,2,7,0,0,50,30,1,1,0xFFFFFFFFu,0},
        {&a,50,5,0,0,15,15,1,1,0xFFFFFFFFu,0}
    };
    reset();
    assert(sprite_quad_submit_ordered(q,4,1)==3);
    assert(call_count==3);
    assert(events[0].prim==SCE_GXM_PRIMITIVE_TRIANGLES);
    assert(events[0].n==12 && events[0].tex==&a);
    assert(events[1].tex==&b && events[2].tex==&a);
    /* 2nd quad was mirrored, with right edge x=80, left x=40. */
    assert(eq(vertices[6].x,40) && eq(vertices[7].x,80));
    assert(eq(vertices[6].u,.15f) && eq(vertices[7].u,.05f));
    assert(eq(vertices[6].y,40) && eq(vertices[8].y,70));
    assert(eq(vertices[0].x,20) && eq(vertices[1].x,40));
    assert(eq(vertices[0].u,.05f) && eq(vertices[1].u,.15f));

    /* Transparent orders cannot merge across a tint or texture barrier. */
    reset();q[1].tint=0xA0FFFFFFu;
    assert(sprite_quad_submit_ordered(q,4,1)==4);
    assert(call_count==4);
    assert(events[0].tint==0xFFFFFFFFu);
    assert(events[1].tint==0xA0FFFFFFu);
    assert(events[2].tex==&b && events[3].tex==&a);
    q[1].tint=q[0].tint;

    /* Pool exhaustion gracefully returns to per-quad immediate draw calls. */
    reset();exhausted=1;
    assert(sprite_quad_submit_ordered(q,2,1)==2);
    assert(call_count==2);
    assert(events[0].tex==&a && events[1].tex==&a);

    /* Default/non-opt-in behavior stays exactly immediate, even same texture. */
    reset();
    assert(sprite_quad_submit_ordered(q,2,0)==2);
    assert(call_count==2 && events[0].n==0);
    assert(events[1].prim==SCE_GXM_PRIMITIVE_TRIANGLE_STRIP);

    /* Invalid geometry is not submitted or counted. */
    reset();q[1].tex_w=0;
    assert(sprite_quad_submit_ordered(q,2,1)==1);
    assert(call_count==1);
    assert(sprite_quad_submit_ordered(NULL,2,1)==0);
    assert(sprite_quad_submit_ordered(q,0,1)==0);

    /* 300 sprites in one safe contiguous same-texture run: bounded groups
     * of at most 32, 10 submissions, and no intermediate array overflow. */
    SpriteQuadCommand stress[300];
    for (int i=0;i<300;i++) {
        stress[i]=q[0];
        stress[i].x=(float)(i*3);
    }
    reset();
    assert(sprite_quad_submit_ordered(stress,300,1)==10u);
    assert(call_count==10);
    for(int i=0;i<9;i++) {
        assert(events[i].prim==SCE_GXM_PRIMITIVE_TRIANGLES);
        assert(events[i].n==6u*32u && events[i].tex==&a);
    }
    assert(events[9].n==6u*12u);
    assert(eq(vertices[0].x,864.0f));
    assert(eq(vertices[1].x,884.0f));
    assert(eq(vertices[6].x,867.0f));

    puts("T11 ordered optional quad batching contract PASS");
    return 0;
}
