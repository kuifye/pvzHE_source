/* Extracted intact from battle_render.c to isolate night geometry from
 * battle simulation, sprites and world ordering (T03).
 * Preserve Vita mesh and PC fallback paths exactly. */
#include <math.h>
#include <stdint.h>
#include <vita2d.h>
#include "battle_render_night.h"
#include "battle_geometry.h"
#include "battle_plant_auras.h"
#include "plant_behavior.h"
#include "battle_night_light.h"
#include "battle_night_rules.h"
#include "battle_map.h"
#include "render.h"

/* Low-resolution interpolated darkness mesh: light is evaluated on the CPU,
 * then the GPU blends it over the world and fog in a single draw. */
typedef struct { float x, y, radius, power; int kind; } NightLight;
#define NIGHT_LIGHT_MAX 128
#define NIGHT_GRID_X 30
#define NIGHT_GRID_Y 17
static float night_dark_alpha(float x, float y, const NightLight *lights, int count, float darkness) {
    float best = 0.0f;
    for (int i = 0; i < count; ++i) {
        float dx = (x - lights[i].x) / lights[i].radius;
        float dy = (y - lights[i].y) / lights[i].radius;
        float d = dx * dx + dy * dy;
        if (d >= 1.0f) continue;
        float v = (1.0f - d); v = v * v * lights[i].power;
        if (v > best) best = v;
    }
    return darkness * (1.0f - best);
}
#ifdef PVZ_PC_VITA2D_H
/* PC has no interpolated color-vertex backend. A tiny linear-filtered alpha
 * texture reproduces a continuous field in one draw. Its texel centers map
 * to the same world-space grid nodes as the Vita mesh, including the edges.
 * The old flat rectangles (+1px overlap) produced both block steps and seams. */
static void draw_night_mask_pc(const NightLight *lights,int n,float darkness){
    static vita2d_texture *mask;
    const unsigned width=NIGHT_GRID_X+1,height=NIGHT_GRID_Y+1;
    if(!mask){
        mask=vita2d_create_empty_texture_format(width,height,SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR);
        if(mask)vita2d_texture_set_filters(mask,SCE_GXM_TEXTURE_FILTER_LINEAR,SCE_GXM_TEXTURE_FILTER_LINEAR);
    }
    unsigned char *pixels=mask?vita2d_texture_get_datap(mask):NULL;
    unsigned stride=mask?vita2d_texture_get_stride(mask):0;
    if(!pixels || stride<width*4){
        vita2d_draw_rectangle(0,0,SCREEN_W,SCREEN_H,RGBA8(3,6,20,160));return;
    }
    for(unsigned y=0;y<height;y++)for(unsigned x=0;x<width;x++){
        unsigned char *pixel=pixels+y*stride+x*4;
        pixel[0]=3;pixel[1]=6;pixel[2]=20;
        pixel[3]=(unsigned char)night_dark_alpha((float)SCREEN_W*x/NIGHT_GRID_X,
                    (float)SCREEN_H*y/NIGHT_GRID_Y,lights,n,darkness);
    }
    float sx=(float)SCREEN_W/NIGHT_GRID_X,sy=(float)SCREEN_H/NIGHT_GRID_Y;
    vita2d_draw_texture_scale(mask,-sx*.5f,-sy*.5f,sx,sy);
}
#endif

void battle_render_night_draw(const Game *world, const TowerDefenseLevelConfig *level) {
    if(!world)return;
    /* v318（2026-12-12）：运行期天亮（6-14 终波切 DaveHighlandDay）后暗度必须立刻归零。
     * battle_night_darkness() 只看关卡原始 map（DaveHighlandSnow），天亮后仍返回 240；
     * 以运行期地图为准，否则「天亮了！」只有提示、画面照旧全黑。 */
    float darkness=battle_map_is_night(level)?battle_night_darkness(level):0.0f;
    if(darkness<=0)return;
    NightLight lights[NIGHT_LIGHT_MAX];
    int n = 0;
    /* House-side ambient light is permanent but never wakes plants. Row 4
     * anchors a soft pool over column 1, rows 3..5, and the house itself. */
    int house_row=world->rows>3?3:world->rows-1;
    if(house_row>=0){
        float x=cell_cx(0),y=cell_bottom(house_row)+S(terrain_dy_cell(house_row,0))-S(42.0f);
        lights[n++]=(NightLight){x,y,200.0f,0.65f,NIGHT_LIGHT_HOUSE};
        lights[n++]=(NightLight){x-S(CELL_W*1.5f),y,220.0f,0.65f,NIGHT_LIGHT_HOUSE};
    }
    for (int r = 0; r < world->rows && r < GRID_MAX_ROWS; ++r)
        for (int c = 0; c < world->cols && c < GRID_MAX_COLS; ++c)
            for (int sl = 0; sl < TD_SLOT_COUNT && n < NIGHT_LIGHT_MAX; ++sl) {
                const Plant *p = &world->plants[r][c][sl];
                if (!p->used || p->type < 1 || p->type > TD_PLANT_COUNT) continue;
                int kind = battle_night_light_kind(TD_PLANTS[p->type - 1].saveName);
                if (!kind) continue;
                float radius = kind == NIGHT_LIGHT_LANTERN ? 170.0f :
                               kind == NIGHT_LIGHT_CAT ? 118.0f : 135.0f;
                lights[n++] = (NightLight){cell_cx(c), cell_bottom(r) + S(terrain_dy_cell(r,c)) - S(42.0f), radius, 0.96f, kind};
            }
    for (int i = 0; i < SUN_POOL_MAX && n < NIGHT_LIGHT_MAX; ++i) {
        const Sun *s = &world->suns[i];
        /* v305：灵感不是发光体，别把它当夜光光源。 */
        if (s->used && !s->brain && !s->flying && !s->insp)
            lights[n++] = (NightLight){s->x, s->y, 100.0f, 0.92f, 0};
    }
    for (int i = 0; i < BULLET_COUNT && n < NIGHT_LIGHT_MAX; ++i) {
        const Bullet *b = &world->bullets[i];
        if (b->used && b->mote)
            lights[n++] = (NightLight){b->x, b->y, 58.0f, 0.78f, 0};
    }
#ifndef PVZ_PC_VITA2D_H
    const int count = NIGHT_GRID_X * NIGHT_GRID_Y * 6;
    vita2d_color_vertex *vertices = vita2d_pool_malloc((unsigned int)(count * sizeof(*vertices)));
    if (vertices) {
        unsigned int colors[NIGHT_GRID_Y + 1][NIGHT_GRID_X + 1];
        for (int y = 0; y <= NIGHT_GRID_Y; ++y)
            for (int x = 0; x <= NIGHT_GRID_X; ++x)
                colors[y][x] = RGBA8(3,6,20,(int)night_dark_alpha(
                    (float)SCREEN_W*x/NIGHT_GRID_X,
                    (float)SCREEN_H*y/NIGHT_GRID_Y,lights,n,darkness));
        int k = 0;
        for (int y = 0; y < NIGHT_GRID_Y; ++y) for (int x = 0; x < NIGHT_GRID_X; ++x) {
            float x0 = (float)SCREEN_W * x / NIGHT_GRID_X, x1 = (float)SCREEN_W * (x + 1) / NIGHT_GRID_X;
            float y0 = (float)SCREEN_H * y / NIGHT_GRID_Y, y1 = (float)SCREEN_H * (y + 1) / NIGHT_GRID_Y;
            vita2d_color_vertex a = {x0,y0,0,colors[y][x]};
            vita2d_color_vertex b = {x1,y0,0,colors[y][x+1]};
            vita2d_color_vertex c = {x0,y1,0,colors[y+1][x]};
            vita2d_color_vertex d = {x1,y1,0,colors[y+1][x+1]};
            vertices[k++]=a; vertices[k++]=b; vertices[k++]=c;
            vertices[k++]=b; vertices[k++]=d; vertices[k++]=c;
        }
        vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES, vertices, (size_t)count);
    } else {
        /* Keep the night readable if the shared transient vertex pool fills. */
        vita2d_draw_rectangle(0,0,SCREEN_W,SCREEN_H,RGBA8(3,6,20,160));
    }
#else
    draw_night_mask_pc(lights,n,darkness);
#endif
    vita2d_set_blend_mode_add(1);
    for (int i = 0; i < n; ++i) {
        if(lights[i].kind==NIGHT_LIGHT_HOUSE)continue;
        float pulse = 0.90f + 0.10f * sinf(world->t * 3.0f + lights[i].x * 0.02f);
        float radius = lights[i].radius * 0.45f * pulse;
#ifndef PVZ_PC_VITA2D_H
        /* Interpolated radial fan, transparent at its boundary. Unlike filled
         * circles this does not leave two visible rings in the dark scene. */
        const int segments = 20;
        static float halo_unit_x[21], halo_unit_y[21];
        static int halo_units_ready;
        if (!halo_units_ready) {
            for (int j = 0; j <= segments; ++j) {
                float angle = 6.2831853f * j / segments;
                halo_unit_x[j] = cosf(angle);
                halo_unit_y[j] = sinf(angle);
            }
            halo_units_ready = 1;
        }
        vita2d_color_vertex *halo = vita2d_pool_malloc(
            (unsigned int)(segments * 3 * sizeof(*halo)));
        if (halo) {
            for (int j = 0; j < segments; ++j) {
                halo[j*3] = (vita2d_color_vertex){lights[i].x,lights[i].y,0,RGBA8(255,205,105,56)};
                halo[j*3+1] = (vita2d_color_vertex){lights[i].x+halo_unit_x[j]*radius,
                    lights[i].y+halo_unit_y[j]*radius,0,RGBA8(255,155,65,0)};
                halo[j*3+2] = (vita2d_color_vertex){lights[i].x+halo_unit_x[j+1]*radius,
                    lights[i].y+halo_unit_y[j+1]*radius,0,RGBA8(255,155,65,0)};
            }
            vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES,halo,(size_t)(segments*3));
        }
#else
        vita2d_draw_fill_circle(lights[i].x, lights[i].y, radius, RGBA8(255,155,65,13));
        vita2d_draw_fill_circle(lights[i].x, lights[i].y, radius*0.52f, RGBA8(255,205,105,20));
#endif
    }
    vita2d_set_blend_mode_add(0);
}


/* Chapter-six weather is a screen-space overlay. Stable seeds and simulation
 * time keep the flakes moving independently of frame rate and gameplay RNG. */
#define NIGHT_SNOW_FAR_COUNT 112
#define NIGHT_SNOW_NEAR_COUNT 22

static float snow_seed(uint32_t n) {
    n = (n ^ (n >> 16)) * UINT32_C(0x7feb352d);
    n = (n ^ (n >> 15)) * UINT32_C(0x846ca68b);
    return (float)((n ^ (n >> 16)) & 0xffffu) / 65536.0f;
}

static void draw_snow(float time, float left, float top, float width, float height,
                      unsigned far_count, unsigned near_count, uint32_t seed_base) {
    const unsigned int clear = RGBA8(213, 229, 249, 0);
    Sprite *sprite = spr(S_SPLAT_SNOWDOT);
#ifndef PVZ_PC_VITA2D_H
    vita2d_color_vertex *vertices = vita2d_pool_malloc(
        far_count * 12u * sizeof(*vertices));
    size_t count = 0;
#endif
    for (unsigned i = 0; i < far_count + near_count; ++i) {
        uint32_t seed = seed_base + (i + 1u) * 7u;
        int near = i >= far_count;
        float size = snow_seed(seed + 1u);
        float speed = near ? 34.0f + size * 32.0f : 19.0f + size * 21.0f;
        float y = top + fmodf(snow_seed(seed + 2u) * height + time * speed, height);
        float wind = (near ? 14.0f : 8.0f) + snow_seed(seed + 3u) * 8.0f;
        float phase = snow_seed(seed + 4u) * 6.2831853f;
        float x = left + fmodf(snow_seed(seed) * width + time * wind +
                               sinf(time * 1.35f + phase) * (near ? 8.0f : 4.0f) + width,
                               width);
        int opacity = (int)((near ? 150.0f : 94.0f) + snow_seed(seed + 5u) * 64.0f);
        unsigned int color = RGBA8(224, 238, 255, opacity);
        if (near && sprite && sprite->tex && sprite->frames > 0 && sprite->h > 0) {
            float sw = (float)sprite->w / sprite->frames;
            float sh = (float)sprite->h;
            float scale = (5.5f + size * 4.0f) / sh;
            int frame = (int)(i % (unsigned)sprite->frames);
            vita2d_draw_texture_tint_part_scale(sprite->tex, x - sw * scale * 0.5f,
                y - sh * scale * 0.5f, frame * sw, 0, sw, sh, scale, scale, color);
            continue;
        }
        if (near) continue;
        float radius = 1.1f + size * 1.7f;
#ifndef PVZ_PC_VITA2D_H
        if (!vertices) continue;
        const vita2d_color_vertex center = {x, y, 0, color};
        const vita2d_color_vertex edge[] = {
            {x - radius, y, 0, clear}, {x, y - radius, 0, clear},
            {x + radius, y, 0, clear}, {x, y + radius, 0, clear},
        };
        for (int j = 0; j < 4; ++j) {
            vertices[count++] = center;
            vertices[count++] = edge[j];
            vertices[count++] = edge[(j + 1) & 3];
        }
#else
        (void)clear;
        vita2d_draw_fill_circle(x, y, radius * 0.7f, color);
#endif
    }
#ifndef PVZ_PC_VITA2D_H
    if (count) vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES, vertices, count);
#endif
}

void battle_render_night_snow(const Game *world, const TowerDefenseLevelConfig *level) {
    if (!world) return;
    /* v318：雪粒子原本只看关卡名，6-14 终波切白天后仍会继续飘雪。
     * 以运行期地图为准：天亮了就停雪（后半段的寒冰光环地面霜不受影响）。 */
    if (battle_is_dave_chapter_six(level) && battle_map_is_night(level))
        draw_snow(world->t, -14.0f, -14.0f, SCREEN_W + 28.0f, SCREEN_H + 28.0f,
                  NIGHT_SNOW_FAR_COUNT, NIGHT_SNOW_NEAR_COUNT, 0);
    if (world->izm_mode) return;
    unsigned char cells[GRID_MAX_ROWS][GRID_MAX_COLS] = {{0}};
    for (int r = 0; r < world->rows; ++r) {
        for (int c = 0; c < COLS; ++c) {
            for (int slot = 0; slot < TD_SLOT_COUNT; ++slot) {
                const Plant *p = &world->plants[r][c][slot];
                if (!p->used || p->hp <= 0.0f ||
                    !battle_plant_has_cold_aura(pb_save_name(p->type))) continue;
                for (int rr = r > 0 ? r - 1 : 0; rr < world->rows && rr <= r + 1; ++rr)
                    for (int cc = c > 0 ? c - 1 : 0; cc < COLS && cc <= c + 1; ++cc)
                        cells[rr][cc] = 1;
                break;
            }
        }
    }
    for (int r = 0; r < world->rows; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (!cells[r][c]) continue;
            float width = S(terrain_is_highland_cell(r, c) ? DAVE_HIGHLAND_COL_W : CELL_W);
            float height = S(terrain_is_highland_cell(r, c) ? DAVE_HIGHLAND_ROW_H : CELL_H);
            float left = terrain_cell_cx(r, c) - width * 0.5f;
            float top = cell_bottom(r) + S(roof_dy_col(world, c) + terrain_dy_cell(r, c) + 6.0f) - height;
            draw_snow(world->t, left, top, width, height, 2, 1, 131u * (1u + r * COLS + c));
        }
    }
}
