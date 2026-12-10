#ifndef BATTLE_RENDER_ASSETS_H
#define BATTLE_RENDER_ASSETS_H
#include <vita2d.h>
#include "battle_internal.h"

/* Fixed render-art ownership is separate from animation-page cache ownership.
 * The draw pass only reads pointers: no path probing or GPU creation allowed. */
typedef enum {
    BART_JACK_MISSILE,
    BART_SPIKE_MAGIC,
    BART_DUCK_TUBE,
    BART_CARD_SLOT,
    BART_SUN_BAR,
    BART_PACKET_FRAME,
    BART_FLAG_METER,
    BART_FLAG_METER_PARTS,
    BART_FLAG_METER_LEVEL,
    BART_CONVEYOR_BELT,
    BART_CANNON_MARK,
    BART_CANNON_SHADOW,
    BART_IZM_BRAIN,
    BART_IZM_SUNBRAIN,
    BART_IZM_STRIPE,
    BART_GRID_FOCUS, BART_GRID_ARROW,
    BART_SHOVEL,
    BART_INSPIRATION,
    BART_RAKE,
    BART_RAKE_SUN,
    BART_REWARD_KEY,
    BART_REWARD_BAG,
    BART_REWARD_ARROW,
    BART_REWARD_NOTE,
    BART_SLOT_OVERLAY,
    BART_BOSS_FALLBACK,
    BART_BOSS_DAVE_FALLBACK,
    BART_BOSS_EXIT_FALLBACK,
    BART_BOSS_DAVE_EXIT_FALLBACK,
    BART_DAVE_SHIELD_1,
    BART_DAVE_SHIELD_2,
    BART_DAVE_SHIELD_3,
    BART_PLACED_LADDER,
    BART_PICKER_SUN_PANEL,
    BART_REWARD_SILVER_SUNFLOWER,
    BART_COUNT
} BattleRenderArtId;

void battle_render_assets_prepare(const Game *world);
void battle_render_assets_release(void);
struct AssetMenuTextureStats;
void battle_render_assets_texture_stats(struct AssetMenuTextureStats *out);
/* Explicit single-item prewarm (outside the draw pass). Idempotent, including
 * failed/missing assets, and shares ownership with the regular battle loader. */
void battle_render_assets_prewarm_one(BattleRenderArtId id);
vita2d_texture *battle_render_assets_get(BattleRenderArtId id);

#endif
