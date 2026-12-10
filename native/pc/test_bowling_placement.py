"""Compile the production boundary and verify placement/preview share its gate."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "src/battle/battle_actions.c").read_text()
start = source.index("    if (pb_is_bowling(sd->plant_type) &&")
end = source.index('\n', source.index('return plant_deny(ctx,', start))
gate = source[start:end]
assert start < source.index("battle_world_spawn_bowling(ctx->world")
preview = source[source.index("int battle_actions_can_plant("):source.index("int battle_actions_plant_forced(")]
assert "return battle_actions_plant(&ctx, row, col);" in preview
program = r'''
#include <assert.h>
#include <stddef.h>
#include "battle_field_stripe.h"
typedef struct { const char *name; } Level;
typedef struct { const Level *level; int denies; } Context;
typedef struct { int plant_type; } Seed;
static int pb_is_bowling(int type) { return type == 1; }
static int plant_deny(Context *ctx, const char *text) { (void)text;ctx->denies++;return 0; }
static int guarded(Context *ctx, Seed *sd, int c) {
''' + gate + r'''
return 1;
}
int main(void) {
 Level level={"Level1_5"};Context ctx={&level,0};Seed ball={1},ordinary={2};
 for(int c=0;c<3;c++)assert(guarded(&ctx,&ball,c));
 for(int c=3;c<9;c++)assert(!guarded(&ctx,&ball,c));
 assert(ctx.denies==6);
 assert(!guarded(&ctx,&ball,-1));
 assert(guarded(&ctx,&ordinary,4));
 level.name="Level1_4";assert(guarded(&ctx,&ball,8));
 level.name="IZombie1";assert(guarded(&ctx,&ball,8));
 ctx.level=NULL;assert(guarded(&ctx,&ball,8));
 return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c = Path(tmp)/"placement.c"
    c.write_text(program)
    binary = Path(tmp)/"placement"
    subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I",
                    str(root/"src/battle"), str(c), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)
print("PASS: production bowling gate; 1-5 columns 1..3 only; preview shares gate; before spawn; other levels unchanged")
