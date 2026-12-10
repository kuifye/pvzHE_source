#include "battle_render_background.h"
#include <vita2d.h>
#include "battle_internal.h"
#include "battle_map.h"
#include "render.h"
#include "asset_path.h"
#include "texture_retire.h"

/* Extracted from battle_render.c without reordering the existing background
 * pass or changing the single highland-texture retirement policy. */
/* High-resolution Dave highland backgrounds use a single texture slot.
 * Keep the existing texture_retire behavior on map changes; move the I/O,
 * decoding and retirement decision outside the drawing pass. */
static vita2d_texture *s_highland_background;
static int s_highland_background_variant;
/* Negative-cache one failed load per requested variant. Retry on a later
 * scene switch rather than probing/decoding a missing file every frame. */
static int s_highland_failed_variant;
void battle_render_background_texture_stats(AssetMenuTextureStats *out){
    asset_texture_stats_add(out,s_highland_background);
}
void battle_render_background_release(void) {
    if (s_highland_background) {
        if (!texture_retire(s_highland_background, 0)) {
            texture_retire_flush();
            (void)texture_retire(s_highland_background, 0);
        }
        s_highland_background = NULL;
    }
    s_highland_background_variant = s_highland_failed_variant = 0;
}

void battle_render_background_prepare(const TowerDefenseLevelConfig *level) {
    int highland = battle_map_dave_highland(level);
    if (!highland) s_highland_failed_variant = 0;
    if (s_highland_background && s_highland_background_variant != highland) {
        unsigned long long bytes =
            (unsigned long long)vita2d_texture_get_width(s_highland_background) *
            vita2d_texture_get_height(s_highland_background) * 4u;
        /* If the retirement queue is full, retain the old texture and retry. */
        if (texture_retire(s_highland_background, bytes)) {
            s_highland_background = NULL;
            s_highland_background_variant = 0;
        }
    }
    if (highland) {
        static const char *const paths[] = {
            "", "app0:assets/game/bg_dave_highland_day_psv.png",
            "app0:assets/game/bg_dave_highland_night_psv.png",
            "app0:assets/game/bg_dave_highland_snow_psv.png"
        };
        if (!s_highland_background &&
            s_highland_background_variant != highland &&
            s_highland_failed_variant != highland) {
            s_highland_background = asset_load_png(paths[highland]);
            s_highland_background_variant = s_highland_background ? highland : 0;
            s_highland_failed_variant = s_highland_background ? 0 : highland;
        }
    }
    /* Required background before the draw pass. Keep the generic fallback
     * ready only when the target is missing, not on every successful map. */
    if(!highland || !s_highland_background ||
       s_highland_background_variant!=highland) {
        int id=battle_map_background_sprite(level);
        render_prewarm_background(id);
        if(!spr(id)->tex)render_prewarm_background(S_BG);
    }
}
int battle_render_background_draw_at(const TowerDefenseLevelConfig *level, float camera_x) {
    /* Only draw: the preparation phase owns highland texture transitions. */
    int is_empty = battle_map_uses_sod(level);
    int highland = battle_map_dave_highland(level);
    if (highland) {
        vita2d_texture *tex = s_highland_background;
        if (tex && s_highland_background_variant==highland &&
            vita2d_texture_get_height(tex) > 0) {
            float scale = 600.0f / (float)vita2d_texture_get_height(tex) * WORLD_SCALE;
            vita2d_draw_texture_scale(tex, S(battle_map_bg_offset_x(level) - camera_x), 0.0f, scale, scale);
            return is_empty;
        }
    }
    Sprite *bg = spr(battle_map_background_sprite(level));
    if (!bg || !bg->tex) bg = spr(S_BG);
    if (bg && bg->tex) {
        /* 背景可能整体带偏移（.tres mapOffset）：宝藏岛地图的背景图要比网格
         * 左移 205 才和格子对齐。偏移量由地图模块给出，这里只负责画。 */
        float bg_wx = battle_map_bg_offset_x(level);
        vita2d_draw_texture_scale(bg->tex, S(bg_wx - camera_x), 0.0f,
                WORLD_SCALE, WORLD_SCALE);
    } else {
        vita2d_draw_rectangle(0, 0, SCREEN_W, SCREEN_H, RGBA8(40, 90, 40, 255));
    }


    return is_empty;
}


int battle_render_background_draw(const TowerDefenseLevelConfig *level) {
    return battle_render_background_draw_at(level, CAM_X);
}
