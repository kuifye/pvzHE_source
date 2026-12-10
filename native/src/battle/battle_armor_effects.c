#include <math.h>
#include <stdio.h>
#include <string.h>

#include "battle_world.h"
#include "battle_render.h"
#include "png_sprite_cache.h"
#include "battle_geometry.h"
#include "orig/td_zombie.h"
#include "zombie_pogo.h"
#include "zombie_sprite.h"

/* Detach the baked armor layer for magnet capture or an armor break. */
int battle_world_spawn_armor_fly(Game *w, const Zombie *z, int stage, int mode,
                                 float tx, float ty) {
    if (!w || !z || !z->used) return 0;
    char path[160];
    int frames = 0, fw = 0, fh = 0;
    if (!zombie_armor_sprite_info(z->type, stage, path, sizeof(path),
                                  &frames, &fw, &fh))
        return 0;
    ArmorFly *af = NULL;
    for (int i = 0; i < ARMOR_FLY_MAX; ++i)
        if (!w->armor_fly[i].used) { af = &w->armor_fly[i]; break; }
    if (!af) return 0;

    float hs = S(zombie_sprite_world_h(z->type));
    if (z->visual_scale > 0.0f) hs *= z->visual_scale;
    float cx = z->x;
    float foot = cell_bottom(z->row) + S(roof_dy_x(w, cx) + terrain_dy_x(z->row, cx));
    float top = foot - hs;
    if(z->zbh&TD_ZBF_POGO)top-=S(zombie_pogo_lift(z));
    float ox = cx, oy = top;
    zombie_sprite_cell_origin(z->type, cx, top, hs, &ox, &oy);
    /* Use the same cell scale as the attached layer. */
    float scale = zombie_sprite_scale_for(z->type, hs);
    if (!(scale > 0.0f)) scale = 1.0f;
    float ws = (float)fw * scale;
    float wh = (float)fh * scale;

    memset(af, 0, sizeof(*af));
    af->used = 1;
    af->mode = mode;
    af->row = z->row;
    af->frames = frames;
    af->fw = fw;
    af->fh = fh;
    af->w = ws;
    af->h = wh;
    snprintf(af->page, sizeof(af->page), "%s", path);

    af->x0 = ox;
    af->y0 = oy;
    float bottom_frac = zombie_armor_bottom_frac(z->type);
    zombie_armor_pivot(z->type, &af->piv_x, &af->piv_y);

    if (mode == 0) {
        af->x1 = tx - ws * af->piv_x;
        /* Bucket art sits left of the magnet target anchor. */
        if (strstr(path, "armor_bucket")) af->x1 -= 60.0f;
        af->y1 = ty - wh * bottom_frac;
        af->dur = MAGNET_ARMOR_FLY_SEC;
        af->hold = MAGNET_ARMOR_HOLD_SEC - MAGNET_ARMOR_FLY_SEC;
    } else {
        af->vx = S(96.0f);
        af->vy = S(125.0f);
        af->fall_top = oy;
        af->frac = bottom_frac;
        af->ground = foot + S(8.0f);
        af->dur = 1.2f;  /* Fade time after contact. */
    }
    return 1;
}

/* v181：消费「护甲刚被打爆」标记，生成掉落演出。
 * 放在僵尸更新之后跑：这一帧的位置/朝向才是玩家看到的那个。 */
static void armor_drop_consume(Game *world) {
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &world->zombies[i];
        if (!z->used || !z->armor_drop_pending) continue;
        z->armor_drop_pending = 0;
        /* stage 2 = 最破的那一层（护甲刚要碎，视觉上就该是残破态） */
        battle_world_spawn_armor_fly(world, z, 2, 1, 0.0f, 0.0f);
    }
}

void battle_world_update_armor_fly(Game *world, float dt) {
    armor_drop_consume(world);
    for (int i = 0; i < ARMOR_FLY_MAX; ++i) {
        ArmorFly *a = &world->armor_fly[i];
        if (!a->used) continue;
        a->age += dt;
        if (a->mode != 1) {
            /* 吸附动画结束后，在目标处停留到回收。 */
            if (a->age >= a->dur + a->hold) a->used = 0;
            continue;
        }
        if (!a->landed) {
            a->vy += S(620.0f) * dt;
            a->x0 += a->vx * dt;
            /* 往 +x（僵尸背后）飞，最右列的僵尸会把它甩出屏幕 —— 夹在屏内。
             * 头碎片往 +x 飞时也是同一处理（那边靠出屏即回收，见 prt_x）。 */
            if (a->x0 + a->w > SCREEN_W) {
                a->x0 = SCREEN_W - a->w;
                a->vx = 0.0f;
            }
            a->y0 += a->vy * dt;
            /* At a half turn the vertical extent about the armor center is
             * the same. Finish the rotation as the armor reaches the ground. */
            float landing_y = a->ground - a->h * a->frac;
            float fall_distance = landing_y - a->fall_top;
            float progress = fall_distance > 0.0f
                           ? (a->y0 - a->fall_top) / fall_distance : 1.0f;
            a->rot = 3.14159265f * fminf(progress, 1.0f);
            if (a->y0 >= landing_y) {
                a->y0 = landing_y;
                a->landed = 1;
                a->land_t = 0.0f;
                a->vy = 0.0f;
                a->vx *= 0.45f;               /* 落地擦地滑一小段 */
            }
        } else {
            a->land_t += dt;
            a->x0 += a->vx * dt;
            a->vx *= (1.0f - 3.5f * dt);
            if (a->land_t >= a->dur) a->used = 0;
        }
    }
}


void battle_render_armor_fly_row(const Game *world, int row) {
    for (int i = 0; i < ARMOR_FLY_MAX; ++i) {
        const ArmorFly *armor = &world->armor_fly[i];
        /* A whole strip must never be submitted as one cell. */
        if (!armor->used || armor->row != row || armor->fw <= 0 || armor->fh <= 0 ||
            armor->fw > 400 || armor->fh > 400) continue;

        int local = 0, count = 0;
        vita2d_texture *texture = png_sprite_page(armor->page, armor->frames, 0, &local, &count);
        if (!texture || count <= 0) continue;

        float x = armor->x0, y = armor->y0, rotation = 0.0f;
        int alpha = 255;
        if (armor->mode == 0) {
            /* Ease toward the magnet, then keep the attached armor at its original size. */
            float t = armor->dur > 0.0f ? fminf(armor->age / armor->dur, 1.0f) : 1.0f;
            float blend = 1.0f - (1.0f - t) * (1.0f - t);
            x += (armor->x1 - x) * blend;
            y += (armor->y1 - y) * blend;
        } else {
            rotation = armor->rot;
            if (armor->landed)
                alpha = (int)(255.0f * fmaxf(0.0f, 1.0f - armor->land_t / armor->dur));
        }
        if (alpha <= 0) continue;

        /* Vita2D rotates around the texture center. Move that center around the
         * armor pixels' pivot to account for the transparent space in the cell. */
        float w = armor->w, h = armor->h;
        float fw = (float)armor->fw, fh = (float)armor->fh;
        float du = (0.5f - armor->piv_x) * w;
        float dv = (0.5f - armor->piv_y) * h;
        float cs = cosf(rotation), sn = sinf(rotation);
        float cx = x + w * armor->piv_x + (cs * du - sn * dv);
        float cy = y + h * armor->piv_y + (sn * du + cs * dv);
        vita2d_draw_texture_part_tint_scale_rotate(texture, cx, cy,
            (float)armor->frame * fw, 0.0f, fw, fh,
            w / fw, h / fh, rotation, RGBA8(255, 255, 255, alpha));
    }
}
