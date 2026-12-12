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
 # battle_internal.h 现在把 animation/、gameplay/、orig/ 的头都包含进来，
 # 只给 battle/ 一个 -I 会缺文件；这里把 native/src 下所有目录都挂上。
 inc=["-I"+str(R/"native/src")]+["-I"+str(x) for x in sorted((R/"native/src").rglob("*")) if x.is_dir()]
 subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror"]+inc+[str(p),"-lm","-o",str(out)],check=True)
 subprocess.run([str(out)],check=True)
s=(R/"native/src/battle/battle_projectiles.c").read_text()
f=s[s.index("static int highland_wall_hit("):s.index("static void update_pierce(")]
assert "float old_y" in f and "b->row > 2" not in f
# 2026-11-28 的 7b27f63（维护者提交「撤掉 v284 的飞行弹贴地与高台矩形挡墙」）
# 把 v284 那套内联豁免表拆了：lob / nutpult / mag_lob / terrain_lock / air_first
# 不再在 highland_wall_hit() 里逐个查，豁免改成**结构性**的。这里按现在的结构钉死，
# 比记字段名更难糊弄：
#   · 抛射（lob）在 battle.c 走另一条分支，根本不调地面命中；
#   · nutpult / mag_lob 各走自己的 update_*()，函数体里不出现任何地块命中调用；
#   · 地面命中统一按「弹体下沿」body_radius = clamp(hit_radius/WORLD_SCALE, 0, 14) 判。
wall_h=(R/"native/src/battle/battle_projectile_wall.h").read_text()
assert "body_radius" in wall_h and "hit_radius / WORLD_SCALE" in wall_h
c=(R/"native/src/battle/battle.c").read_text()
assert c.count("battle_projectile_ground_hit(")==1
lob_at=c.index("if (!basketball_waited && b->lob)")
hit_at=c.index("battle_projectile_ground_hit(")
assert lob_at < hit_at < c.index("/* Lobbed shots cannot hit", lob_at)
proj=(R/"native/src/battle/battle_projectiles.c").read_text()
for fn in ("update_nutpult","update_magnet_lob"):
    i=proj.index("static void "+fn+"(")
    body=proj[i:proj.index("\n}\n",i)]
    assert "ground_hit" not in body and "highland_wall_hit" not in body, fn
assert "highland_wall_hit(world, b, px, py)" in s
assert "battle_projectile_ground_hit(world.map, b, b->x, spread_old_y)" in s
print("PASS swept platform entry from all faces, diagonal/big steps, edge/tangent/exit semantics, shared trajectory wiring and exemptions; geometry host only")
