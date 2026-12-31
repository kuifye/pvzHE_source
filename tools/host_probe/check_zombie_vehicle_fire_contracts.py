#!/usr/bin/env python3
"""T27 vehicle release / projectile shared emitter ownership contracts."""
from pathlib import Path
r=Path(__file__).resolve().parents[2]
read=lambda p:(r/p).read_text(encoding="utf-8")
z=read("native/src/battle/battle_zombies.c")
v=read("native/src/battle/battle_zombie_vehicle_fire.c")
p=read("native/src/battle/battle_zombie_fire_projectile.c")
f=read("native/src/battle/battle_zombie_fire.c")
vh=read("native/src/battle/battle_zombie_vehicle_fire.h")
ph=read("native/src/battle/battle_zombie_fire_projectile.h")
imp=read("native/src/battle/zombie_imp_flight.h")
cm=read("native/CMakeLists.txt")
assert all("src/battle/"+s in cm for s in ("battle_zombie_vehicle_fire.c",
                                            "battle_zombie_fire_projectile.c"))
assert "battle_zombie_vehicle_fire_try(&fire, z, dt)" in z
# T28 moved ordinary volley delivery into the dedicated FireComponent TU.
# T27's shared emitter is still used by both ordinary and vehicle callers.
assert "battle_zombie_fire_bullet(world, z, d, r, z->row, tx, ally)" in f
assert ".projectile_index = battle_zombie_projectile_index," in z
assert "static void zombie_vehicle_release(" not in z
assert "static void zombie_fire_bullet(" not in z
assert "static int zombie_projectile_index(" not in z
assert "int battle_zombie_vehicle_fire_try(" in v
assert "static int zombie_vehicle_target(" in v
assert "static void zombie_vehicle_release(" in v
assert "ctx->ally_row_target(w,z->row,z->x,tx)" in v
assert "ctx->plant_target(p->type)" in v
assert "battle_zombie_fire_bullet(w,z,d,row,z->row,tx,z->hypno);" in v
assert "if(prev<release && z->vehicle_t>=release)" in v
assert v.index("zombie_vehicle_release(ctx,z,d);") < v.index("z->fire_ammo--;")
assert "if(z->vehicle_t>=end)" in v
assert "if(d->spawn && d->spawn[0])" in v
assert 'if(!strcmp(d->zombie,"ZombieCatapow") && !z->hypno)' in v
assert "rndf(0.0f,0.99999f)" in v
assert "zombie_sprite_vehicle_fire_info(" in v
assert "BattleZombieVehicleFireContext" in vh
assert "ZombieFireDef" in ph
assert "int battle_zombie_projectile_index(" in p
assert "void battle_zombie_fire_bullet(" in p
assert "for (int i = 0; i < BULLET_COUNT; ++i)" in p
assert "b->camp  = ally ? BULLET_CAMP_PLANT : BULLET_CAMP_ZOMBIE;" in p
assert "b->vehicle_projectile=" in p
assert "b->vx = (target_x - b->x) / T;" in p
assert "GARG_IMP_START_Z" in imp and "GARG_IMP_ARC_SEC" in imp
assert z.index("if(zombie_try_vehicle_fire(ctx,z,dt))return 0;") < z.index("zombie_try_fire(ctx, z, dt);")
print("T27 vehicle fire + shared bullet emitter: PASS (source only)")
