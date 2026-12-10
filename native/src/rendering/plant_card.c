#include "asset_path.h"
#include <string.h>
#include <vita2d.h>
#include "plant_card.h"
#include "plant_card_art.h"   /* 生成产物（scenes/），按 saveName 索引 */
#include "plant_sprite.h"       /* v267：PLANT_WATER_POT_* / v268：卡图路径 */
#include "plant_tint.h"       /* v229：与 render.c 共用同一份卡面染色判定 */
#include "../gameplay/puff_cluster.h"  /* v246：小喷菇丛卡面 */
#include "orig/td_plant.h"

#define CARD_ATLAS_PATH "app0:assets/game/pick/plant_cards_original.png"
#define CARD_FRAME_PATH "app0:assets/game/pick/PacketNormal.png"
#define CARD_CELL       64.0f

static vita2d_texture *s_atlas;
static vita2d_texture *s_frame;
static int s_load_attempted;

void plant_card_load(void) {
    if (s_load_attempted) return;
    s_load_attempted = 1;
    s_atlas = asset_load_png(CARD_ATLAS_PATH);
    s_frame = asset_load_png(CARD_FRAME_PATH);
}

/* 6 株植物在 pck 里没有 Custom0 图鉴卡面。原作选卡界面用
 * PacketNormal.png 这张空卡框表示「暂无卡面」，等比居中画出来，
 * 比早期把植物图集块/白方块当卡面要正确得多。 */
static int draw_empty_frame(float x, float y, float w, float h) {
    if (!s_frame) return 0;
    float tw = (float)vita2d_texture_get_width(s_frame);
    float th = (float)vita2d_texture_get_height(s_frame);
    if (tw <= 0.0f || th <= 0.0f) return 0;
    float sx = w / tw, sy = h / th;
    float scale = (sx < sy) ? sx : sy;
    float dw = tw * scale, dh = th * scale;
    vita2d_draw_texture_scale(s_frame, x + (w - dw) * 0.5f,
                              y + (h - dh) * 0.5f, scale, scale);
    return 1;
}

/* ---- v250：小喷菇丛卡面（render.c 主路径之外的第二条回退路径）--------
 * 与 render.c::draw_puff_cluster_card 同口径：**只画艺术窗内容**，卡框由
 * 调用方先画（v246 那套自叠 PacketNormal 会出「卡中卡」，已撤）。
 * tint 由调用方给（白 / 半透明灰卡 / 淡出），直接透传。 */
static vita2d_texture *s_puff_art;
static int s_puff_art_tried;
static int draw_puff_cluster_card(const char *save_name,float x,float y,
                                   float w,float h,unsigned int tint) {
    if(!puff_cluster_is(save_name)) return 0;
    if(!s_puff_art_tried) {
        s_puff_art_tried=1;
        s_puff_art=asset_load_png(PUFF_CARD_ART_PATH);
    }
    if(!s_puff_art) return 0;   /* 没加载出来就退到空卡框，别画错图 */
    float tw=(float)vita2d_texture_get_width(s_puff_art);
    float th=(float)vita2d_texture_get_height(s_puff_art);
    if(tw<=0.0f || th<=0.0f) return 0;
    vita2d_draw_texture_tint_part_scale(s_puff_art,x,y,0.0f,0.0f,tw,th,
                                        w/tw,h/th,tint);
    return 1;
}

/* ---- v268：盛水陶盆卡面（用户手绘 pick/water_pot_card.png）------------
 * 与 render.c 主路径共用 PLANT_WATER_POT_CARD_ART 一处真值，口径和
 * draw_puff_cluster_card 一致：整张 PNG 就是艺术窗内容（自带草地 / 天空底），
 * 铺满 w×h，卡框由调用方先画（v246 那套自叠 PacketNormal 会出「卡中卡」）。
 * 不再取 zen_v2/pot_water 首帧 —— 那 13 帧留给战场本体与禅境水盆。 */
static vita2d_texture *s_water_pot_card;
static int s_water_pot_card_tried;
static int draw_water_pot_card(const char *save_name,float x,float y,
                               float w,float h,unsigned int tint) {
    if (!save_name || strcmp(save_name, PLANT_WATER_POT_NAME)) return 0;
    if (!s_water_pot_card_tried) {
        s_water_pot_card_tried = 1;
        s_water_pot_card = asset_load_png(PLANT_WATER_POT_CARD_ART);
    }
    vita2d_texture *t = s_water_pot_card;
    if (!t) return 0;   /* 缺图就退到空卡框，别画错图 */
    float tw = (float)vita2d_texture_get_width(t);
    float th = (float)vita2d_texture_get_height(t);
    if (tw <= 0.0f || th <= 0.0f) return 0;
    vita2d_draw_texture_tint_part_scale(t,x,y,0.0f,0.0f,tw,th,
                                        w/tw,h/th,tint);
    return 1;
}

int plant_card_ready(void) {
    return s_atlas != NULL;
}

int plant_card_draw_name(const char *save_name, float x, float y, float w, float h) {
    if (!save_name || w <= 0.0f || h <= 0.0f) return 0;
    plant_card_load();
    /* v246：小喷菇丛没有生成表卡面，用叠加卡面；tint 与主路径一致（白色）。 */
    if (draw_puff_cluster_card(save_name,x,y,w,h,plant_tint_for(save_name))) return 1;
    /* v267：盛水陶盆没有卡面，用 zen_v2 首帧。 */
    if (draw_water_pot_card(save_name,x,y,w,h,plant_tint_for(save_name))) return 1;
    /* v316：辣椒小喷菇没有图集卡面，用战场本体的 @hue240 色相变体首帧
     * （与 render.c 主路径同一个函数，几何不会漂移）。 */
    if (!strcmp(save_name, "PlantJalaPuffShroom")) {
        (void)plant_draw_jala_puff_card(x,y,w,h,0,plant_tint_for(save_name));
        return 1;
    }
    if (!s_atlas) return 0;
    for (unsigned i = 0; i < sizeof(PLANT_CARD_ART) / sizeof(PLANT_CARD_ART[0]); ++i) {
        const PlantCardArt *a = &PLANT_CARD_ART[i];
        if (strcmp(a->name, save_name)) continue;
        /* v229：这条是 render.c 之外的第二条卡面路径（选卡界面回退等）。
         * 换成带 tint 的绘制并查同一张表，白色 tint 与原无 tint 版逐像素等价，
         * 只有爆炸坚果会变红；避免「主路径红、回退路径棕」。 */
        vita2d_draw_texture_tint_part_scale(s_atlas, x, y,
                (float)a->x, (float)a->y, CARD_CELL, CARD_CELL,
                w / CARD_CELL, h / CARD_CELL,
                plant_tint_for(save_name));
        return 1;
    }
    return draw_empty_frame(x, y, w, h);
}

int plant_card_draw_type(int type, float x, float y, float w, float h) {
    if (type < 1 || type > TD_PLANT_COUNT) return 0;
    return plant_card_draw_name(TD_PLANTS[type - 1].saveName, x, y, w, h);
}

/* v134：与 plant_card_draw_name 同源，只把贴图调用换成 tint 版，让调用方
 * 能给整张卡面指定不透明度。缺图的 6 株也照样画带 tint 的原作空卡框。 */
int plant_card_draw_name_tint(const char *save_name, float x, float y,
                              float w, float h, unsigned int tint) {
    if (!save_name || w <= 0.0f || h <= 0.0f) return 0;
    plant_card_load();
    /* v246：同上，带调用方 tint（半透明 / 飞卡淡出）。 */
    if (draw_puff_cluster_card(save_name,x,y,w,h,tint)) return 1;
    /* v267：同上，带调用方 tint。 */
    if (draw_water_pot_card(save_name,x,y,w,h,tint)) return 1;
    /* v316：辣椒小喷菇 —— 带调用方 tint（半透明 / 飞卡淡出都要它）。 */
    if (!strcmp(save_name, "PlantJalaPuffShroom")) {
        (void)plant_draw_jala_puff_card(x,y,w,h,0,tint);
        return 1;
    }
    if (!s_atlas) return 0;
    for (unsigned i = 0; i < sizeof(PLANT_CARD_ART) / sizeof(PLANT_CARD_ART[0]); ++i) {
        const PlantCardArt *a = &PLANT_CARD_ART[i];
        if (strcmp(a->name, save_name)) continue;
        vita2d_draw_texture_tint_part_scale(s_atlas, x, y,
                (float)a->x, (float)a->y, CARD_CELL, CARD_CELL,
                w / CARD_CELL, h / CARD_CELL, tint);
        return 1;
    }
    if (!s_frame) return 0;
    float tw = (float)vita2d_texture_get_width(s_frame);
    float th = (float)vita2d_texture_get_height(s_frame);
    if (tw <= 0.0f || th <= 0.0f) return 0;
    float sx = w / tw, sy = h / th;
    float scale = (sx < sy) ? sx : sy;
    vita2d_draw_texture_tint_part_scale(s_frame,
            x + (w - tw * scale) * 0.5f, y + (h - th * scale) * 0.5f,
            0.0f, 0.0f, tw, th, scale, scale, tint);
    return 1;
}

int plant_card_draw_type_tint(int type, float x, float y, float w, float h,
                              unsigned int tint) {
    if (type < 1 || type > TD_PLANT_COUNT) return 0;
    return plant_card_draw_name_tint(TD_PLANTS[type - 1].saveName, x, y, w, h, tint);
}
