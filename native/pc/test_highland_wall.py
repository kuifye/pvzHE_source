from pathlib import Path
import subprocess,tempfile
R=Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/"wall.c";p.write_text(r'''#include <assert.h>
#include <math.h>
#include "battle_projectile_wall.h"
static int hit(float x,float y,float xx,float yy,float want){float t=-1;int h=battle_segment_rect_entry(x,y,xx,yy,10,20,30,40,&t);if(h)assert(fabsf(t-want)<1e-5f);return h;}
int main(void){
 assert(hit(0,30,20,30,.5)); /* left */
 assert(hit(20,50,20,30,.5)); /* bottom, previously missed */
 assert(hit(40,30,20,30,.5)); /* right */
 assert(hit(20,0,20,30,2.0f/3)); /* top */
 assert(hit(0,60,40,20,.5)); /* angled lower edge */
 assert(hit(0,30,40,30,.25)); /* both endpoints outside, crosses whole platform */
 assert(hit(10,30,20,30,0)); /* begins on left edge, entering */
 assert(hit(20,40,20,30,0)); /* begins on lower edge, entering */
 assert(hit(0,30,10,30,1)); /* reaches boundary this tick */
 assert(!hit(20,30,40,30,0)); /* from highland, leave */
 assert(!hit(10,30,0,30,0)); /* on edge, moving out */
 assert(!hit(20,40,20,50,0));
 assert(!hit(0,40,40,40,0)); /* tangent */
 assert(!hit(0,30,20,50,0)); /* corner touch */
 assert(!hit(0,50,40,50,0)); /* below */
 assert(!hit(0,30,0,30,0)); /* stationary */
 return 0;
}''');out=Path(d)/"wall"
 subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-I"+str(R/"native/src/battle"),str(p),"-lm","-o",str(out)],check=True)
 subprocess.run([str(out)],check=True)
s=(R/"native/src/battle/battle_projectiles.c").read_text()
f=s[s.index("static int highland_wall_hit("):s.index("static void update_pierce(")]
assert "float old_y" in f and "b->row > 2" not in f
for exemption in ["b->lob","b->nutpult","b->mag_lob","b->terrain_lock","b->air_first"]:assert exemption in f
assert "highland_wall_hit(world, b, px, py)" in s
assert "highland_wall_hit(&world,b,b->x,spread_old_y)" in s
print("PASS swept platform entry from all faces, diagonal/big steps, edge/tangent/exit semantics, shared trajectory wiring and exemptions; geometry host only")
