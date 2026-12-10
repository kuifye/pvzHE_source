"""Exercise production stripe geometry without loading any game assets."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "src/battle/battle_render.c").read_text()
function = source[source.index("static void draw_field_stripe("):source.index("static void draw_izm_field(")]
assert source.index("draw_izm_field(world);") < source.index("draw_craters(world, level);")
assert "draw_field_stripe(world, world->izm_stripe);" in source
assert "battle_render_assets_prewarm_one(BART_IZM_STRIPE);" in source
prefix = r'''
#include <assert.h>
#include <stddef.h>
#include "battle_field_stripe.h"
typedef struct { int rows, cols; } Game;
typedef struct { int width, height; } vita2d_texture;
#define MAX_ROWS 15
#define GRID_X 40.0f
#define CELL_W 80.0f
#define CELL_H 100.0f
#define IZM_ART_STRIPE_W 12
#define IZM_TEX_STRIPE 0
#define W2SX(x) ((x)*0.5f+7.0f)
#define S(x) ((x)*0.5f)
static float cell_bottom(int row) { return 30.0f+(row+1)*S(CELL_H); }
static vita2d_texture texture={12,252};
static int available=1, calls;
static float x,y,sx,sy;
static vita2d_texture *izm_art(int k) { assert(k==IZM_TEX_STRIPE);return available?&texture:NULL; }
static int vita2d_texture_get_width(vita2d_texture *t){return t->width;}
static int vita2d_texture_get_height(vita2d_texture *t){return t->height;}
static void vita2d_draw_texture_scale(vita2d_texture *t,float a,float b,float c,float d){
 assert(t==&texture);calls++;x=a;y=b;sx=c;sy=d;
}
'''
test = r'''
int main(void){
 assert(battle_bowling_stripe_column("Level1_5")==3);
 assert(!battle_bowling_stripe_column(NULL));
 assert(!battle_bowling_stripe_column("Level1_4"));
 assert(!battle_bowling_stripe_column("MiniGames_Level1_5"));
 Game g={5,9}; draw_field_stripe(&g,3);
 assert(calls==1 && x==W2SX(GRID_X+3*CELL_W)-S(10.0f));
 assert(y==30.0f && sx==0.5f && sy==250.0f/252.0f);
 draw_field_stripe(&g,5); assert(calls==2 && x==W2SX(GRID_X+5*CELL_W)-S(10.0f));
 draw_field_stripe(&g,0);draw_field_stripe(&g,-1);draw_field_stripe(&g,9);assert(calls==2);
 g.rows=0;draw_field_stripe(&g,3);assert(calls==2);
 g.rows=20;draw_field_stripe(&g,3);assert(calls==3 && sy==750.0f/252.0f);
 texture.height=0;draw_field_stripe(&g,3);assert(calls==3);
 texture.height=252;available=0;draw_field_stripe(&g,3);assert(calls==3);
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/"stripe.c"
    path.write_text(prefix+function+test)
    binary=Path(tmp)/"stripe"
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(root/"src/battle"), str(path), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS: Level1_5-only selector; shared IZM geometry, layer order, bounds and missing texture")
