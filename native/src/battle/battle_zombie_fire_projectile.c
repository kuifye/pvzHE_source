/* T27: bullet slot and trajectory shared by vehicle launch and ordinary
 * zombie shooters. Retains every original field and first-free-slot order. */
#include <math.h>
#include <string.h>
#include "battle_zombie_fire_projectile.h"
#include "battle_geometry.h"
#include "orig/td_plant.h"

int battle_zombie_projectile_index(const char *name) {
    for (int i = 1; i < TD_PROJECTILE_COUNT; ++i)
        if (strcmp(TD_PROJECTILES[i].name, name) == 0) return i;
    return 0;
}

void battle_zombie_fire_bullet(Game *world, const Zombie *z, const ZombieFireDef *d,
                               int row, int src_row, float target_x, int ally) {
    int ptype = battle_zombie_projectile_index(d->projectile);
    /* v334：僵尸豌豆射手召唤的友军豌豆僵尸射 ZombiePea（40 伤僵尸弹图元），
     * 与它自己被僵尸火炬点燃形成闭环。阵营仍是植物（朝右打僵尸），不动。 */
    float dmg = d->damage;
    if (z && z->fire_zombie_pea && !strcmp(d->projectile, "Pea")) {
        int zp = battle_zombie_projectile_index("ZombiePea");
        if (zp) { ptype = zp; dmg = 40.0f; }
    }
    if (!ptype) return;                       /* 表里弹种没进 proj_atlas：静默跳过 */
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &world->bullets[i];
        if (b->used) continue;
        memset(b, 0, sizeof(*b));
        b->used  = 1;
        /* v87：友军射手打的是僵尸，弹归植物阵营，交给 battle_projectiles.c
         * 按常规植物弹结算（该模块的索敌已排除 z->hypno，不会误伤友军）；
         * 敌方射手仍归僵尸阵营，走 battle.c 的独立「对植物」通道。 */
        b->camp  = ally ? BULLET_CAMP_PLANT : BULLET_CAMP_ZOMBIE;
        b->dir   = ally ? 1 : -1;             /* 友军朝右 / 敌军朝左 */
        b->row   = row;
        b->ptype = ptype;
        b->dmg   = dmg;
        b->frozen = d->frozen;
        b->vehicle_projectile=(!strcmp(d->zombie,"ZombieCatapult") || !strcmp(d->zombie,"ZombieCatapow"))?1:(!strcmp(d->zombie,"ZombieZambonipult")?3:0);
        if(!strcmp(d->zombie,"ZombieCat")){b->vehicle_projectile=4;b->track=1;}
        b->aoe   = d->aoe;                    /* 西瓜/冰瓜落地溅射格半径 */
        b->hit_radius = S(d->lob ? 34.0f : 20.0f);
        b->x = z->x + (ally ? S(30.0f) : -S(30.0f));  /* 从植物头（嘴）出膛 */
        /* Cat spikes can target a different row. Launch altitude belongs to
         * the shooter, not to the chosen victim. */
        int muzzle_row = b->vehicle_projectile==4 ? z->row : row;
        b->y = terrain_shot_y_x(world, muzzle_row, z->x);
        if(d->ammo>0){
            b->x=z->x+(ally?-S(70.0f):S(70.0f));
            b->y=cell_foot(z->row)+S(terrain_surface_dy_x(world,z->row,z->x))-S(120.0f);
        }
        /* v86：三线僵尸同植物侧 —— 三颗都从僵尸所在行出膛，上下两颗
         * 随后扩散到目标行。抛射弹自带 y 轨迹，不参与。 */
        if (src_row >= 0 && src_row != row && !d->lob && b->vehicle_projectile!=4) {
            b->spread = 1;
            b->spread_y0 = terrain_shot_y_x(world, src_row, z->x);
            b->spread_y1 = b->spread_y0 + cell_shot_y(row) - cell_shot_y(src_row);
            b->spread_t  = 0.0f;
            b->y = b->spread_y0;
        }
        b->fly_z = projectile_launch_z(b->spread ? src_row : muzzle_row, b->y);
        b->ox = b->x;
        b->oy = b->y;
        b->speed = S(d->speed);
        if(b->vehicle_projectile==4){
            b->target_row=row;b->target_x=target_x;
            b->target_y=ally ? terrain_shot_y_x(world,row,target_x)
                             : terrain_cell_shot_y(world,row,terrain_point_grid_col(row,target_x));
            b->visual_rotation=atan2f(b->target_y-b->y,b->target_x-b->x);
            b->vx=cosf(b->visual_rotation)*b->speed;b->vy=sinf(b->visual_rotation)*b->speed;
        }
        if (d->lob) {
            /* 对称抛物线：与植物侧 catapult 共用 PROJECTILE_GRAVITY。
             * 起点即落地高度，T 秒后正好落回 target_y 且 x 到 target_x。 */
            float h = S(d->ammo>0 ? (!strcmp(d->zombie,"ZombieZambonipult")?400.0f:200.0f) : 300.0f);
            float g = S(PROJECTILE_GRAVITY);
            float T = 2.0f * sqrtf(2.0f * h / g);
            b->lob = 1;
            b->vx = (target_x - b->x) / T;
            b->vy = -sqrtf(2.0f * g * h);
            b->target_x = target_x;
            b->target_y = ally ? terrain_shot_y_x(world,row,target_x)
                               : terrain_cell_shot_y(world,row,terrain_point_grid_col(row,target_x));
            /* Moving zombies and cell-bound plants use distinct anchors. */
            b->vy=(b->target_y-b->y-0.5f*g*T*T)/T;
            b->target_row = row;
        }
        return;
    }
}

