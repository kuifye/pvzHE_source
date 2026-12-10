"""Compile the actual row builder, render-row rule and traversal against the old loop."""
from pathlib import Path
import os
import subprocess
import tempfile

native = Path(__file__).resolve().parents[1]
src = (native / "src/battle/battle_render.c").read_text()
production = src[src.index("static int projectile_render_row("):src.index("/* v88：被砸扁")]
assert src.count("build_projectile_draw_rows(world, &projectile_rows);") == 1
assert src.count("draw_projectiles(world, row, &projectile_rows);") == 1
pre = """
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "battle_internal.h"
static int render_row_at_ground(const Game *w, float x, float y) {
    (void)w; return (int)y+((int)x&1);
}
static int got[BULLET_COUNT], n;
static void draw_one_projectile(const Game *w, const Bullet *b) {
    assert(n<BULLET_COUNT); got[n++]=(int)(b-w->bullets);
}
"""
driver = """
static uint32_t seed=12011;
static uint32_t rnd(void){seed=1664525u*seed+1013904223u;return seed;}
int main(void){
    static Game w; ProjectileDrawRows index;
    for(int r=1;r<=GRID_MAX_ROWS;r++)for(int frame=0;frame<90;frame++){
        w.rows=r;
        for(int i=0;i<BULLET_COUNT;i++){
            Bullet *b=&w.bullets[i];
            b->used=frame%3==0?0:frame%3==1?1:(rnd()>>24)<20;
            b->row=(int)(rnd()%(r+4))-2;b->x=rnd()%10;
            b->y=(int)(rnd()%(r+4))-2;b->target_y=(int)(rnd()%(r+4))-2;
            b->cannon_arc=rnd()>>31;b->cannon_arc_phase=rnd()%4;
        }
        build_projectile_draw_rows(&w,&index);
        for(int row=0;row<r;row++){
            n=0;draw_projectiles(&w,row,&index);int j=0;
            for(int i=0;i<BULLET_COUNT;i++)
                if(w.bullets[i].used && projectile_render_row(&w,&w.bullets[i])==row){
                    assert(j<n && got[j]==i);j++;
                }
            assert(j==n);
        }
    }
    puts("PASS: 1350 frames, exact draw slot order (empty/full/sparse, 1..15 rows, landing arcs, slot reuse)");
}
"""
with tempfile.TemporaryDirectory() as d:
    exe = Path(d) / "draw_rows"
    inc = [native / d for d in ("src","src/battle","src/rendering","src/animation","src/gameplay","pc/perf/platform/include")]
    subprocess.run([os.getenv("CC", "cc"), "-std=gnu11", "-O2", *["-I"+str(d) for d in inc], "-x", "c", "-", "-o", exe],
                   input=pre+production+driver, text=True, check=True)
    subprocess.run([exe], check=True)
