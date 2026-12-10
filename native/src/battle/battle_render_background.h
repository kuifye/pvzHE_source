#ifndef BATTLE_RENDER_BACKGROUND_H
#define BATTLE_RENDER_BACKGROUND_H
#include "orig/td_level.h"

/* Called from app update before the Vita2D drawing pass. */
void battle_render_background_prepare(const TowerDefenseLevelConfig *level);
void battle_render_background_release(void);
struct AssetMenuTextureStats;
void battle_render_background_texture_stats(struct AssetMenuTextureStats *out);
/* Draw-only operation; returns whether this level uses sod overlay. */
int battle_render_background_draw(const TowerDefenseLevelConfig *level);

int battle_render_background_draw_at(const TowerDefenseLevelConfig *level, float camera_x);

#endif
