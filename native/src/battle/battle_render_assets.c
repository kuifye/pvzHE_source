#include "battle_render_assets.h"
#include "texture_retire.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "boss_classic.h"
#include "orig/td_zombie.h"
#include "asset_path.h"
#include "animation_data_path.h"
#include "battle_internal.h"
#include "orig/td_izm_art.h"
#include "orig/td_story_notes.h"

/* Textures stay resident between battle levels. Large highland
 * backgrounds and animation pages stay outside
 * this registry because they have independent retirement/cache semantics.
 * Attempted is recorded even on a missing file to avoid per-frame retries. */
typedef struct {
    const char *path;
    vita2d_texture *texture;
    unsigned char attempted;
} BattleRenderArtEntry;

static BattleRenderArtEntry s_art[BART_COUNT] = {
    [BART_PLACED_LADDER] = {"app0:assets/game/placed_ladder.png"},
    [BART_JACK_MISSILE]   = {"app0:assets/game/boss_ball/JackMissile.png"},
    [BART_SPIKE_MAGIC]    = {"app0:assets/game/projectile_spike_magic.png"},
    [BART_DUCK_TUBE]      = {"app0:assets/game/duckytube.png"},
    [BART_CARD_SLOT]      = {"app0:assets/game/pick/BattleCardSlot.png"},
    [BART_PICKER_SUN_PANEL] = {"app0:assets/game/pick/PickerSunPanel.png"},
    [BART_SUN_BAR]        = {"app0:assets/game/pick/BattleSunBar.png"},
    [BART_PACKET_FRAME]   = {"app0:assets/game/pick/PacketNormal.png"},
    [BART_FLAG_METER]     = {"app0:assets/game/menu/FlagMeter.png"},
    [BART_FLAG_METER_PARTS] = {"app0:assets/game/menu/FlagMeterParts.png"},
    [BART_FLAG_METER_LEVEL] = {"app0:assets/game/menu/FlagMeterLevelProgress.png"},
    [BART_CONVEYOR_BELT]  = {"app0:assets/game/pick/ConveyorBelt.png"},
    [BART_CANNON_MARK]    = {"app0:assets/game/pick/CobCannonTarget.png"},
    [BART_CANNON_SHADOW]  = {"app0:assets/game/pick/CobCannonTargetShadow.png"},
    [BART_IZM_BRAIN]      = {IZM_ART_BRAIN_PATH},
    [BART_IZM_SUNBRAIN]   = {IZM_ART_SUNBRAIN_PATH},
    [BART_IZM_STRIPE]     = {IZM_ART_STRIPE_PATH},
    [BART_GRID_FOCUS] = {"app0:assets/game/pick/GridFocus.png"},
    [BART_GRID_ARROW] = {"app0:assets/game/pick/GridArrow.png"},
    [BART_SHOVEL]         = {"app0:assets/game/pick/BattleShovel.png"},
    [BART_INSPIRATION]    = {"app0:assets/game/Inspiration.png"},
    [BART_RAKE]           = {"app0:assets/game/rake/Rake.png"},
    [BART_RAKE_SUN]       = {"app0:assets/game/rake/RakeSun.png"},
    [BART_REWARD_SILVER_SUNFLOWER] = {"app0:assets/game/menu/silver_sunflower.png"},
    [BART_REWARD_KEY]     = {"app0:assets/game/menu/CarKeys.png"},
    [BART_REWARD_BAG]     = {"app0:assets/game/menu/victory_moneybag.png"},
    [BART_REWARD_ARROW]   = {"app0:assets/game/menu/victory_angle.png"},
    [BART_REWARD_NOTE]    = {NULL}, /* resolved through animation_data_path */
    [BART_SLOT_OVERLAY]   = {"app0:assets/game/mode_ui/SlotMachine_Overlay.png"},
    [BART_BOSS_FALLBACK] = {NULL}, /* resolved by animation_data_path */
    [BART_BOSS_DAVE_FALLBACK] = {NULL},
    [BART_BOSS_EXIT_FALLBACK] = {NULL},
    [BART_BOSS_DAVE_EXIT_FALLBACK] = {NULL},
    [BART_DAVE_SHIELD_1] = {"app0:assets/game/boss_ball/NanoSheildD1.png"},
    [BART_DAVE_SHIELD_2] = {"app0:assets/game/boss_ball/NanoSheildD2.png"},
    [BART_DAVE_SHIELD_3] = {"app0:assets/game/boss_ball/NanoSheildD3.png"},
};

void battle_render_assets_release(void) {
    for (int id = 0; id < BART_COUNT; ++id) {
        texture_retire_owned(&s_art[id].texture);
        s_art[id].attempted = 0;
    }
}

static void prepare_one(BattleRenderArtId id) {
    BattleRenderArtEntry *art = &s_art[id];
    if (art->attempted) return;
    art->attempted = 1;
    if (id == BART_REWARD_NOTE) {
        char resolved[256];
        if (animation_data_path(resolved, sizeof(resolved),
                                STORY_NOTE_DIR STORY_NOTE_SMALL))
            art->texture = asset_load_png(resolved);
    } else if (id == BART_BOSS_FALLBACK || id == BART_BOSS_DAVE_FALLBACK ||
               id == BART_BOSS_EXIT_FALLBACK || id == BART_BOSS_DAVE_EXIT_FALLBACK) {
        char relative[128], resolved[256];
        int dave = id == BART_BOSS_DAVE_FALLBACK || id == BART_BOSS_DAVE_EXIT_FALLBACK;
        int rising = id == BART_BOSS_EXIT_FALLBACK || id == BART_BOSS_DAVE_EXIT_FALLBACK;
        snprintf(relative, sizeof(relative), "assets/game/zombies/BossHD/%s/%s.png",
                 dave ? "ZombieBossDave" : "ZombieBoss", rising ? "HeadExitFallback" : "Fallback");
        if (animation_data_path(resolved, sizeof(resolved), relative))
            art->texture = asset_load_png(resolved);
        if (art->texture) vita2d_texture_set_filters(
            art->texture, SCE_GXM_TEXTURE_FILTER_LINEAR, SCE_GXM_TEXTURE_FILTER_LINEAR);
    } else if (art->path) {
        art->texture = asset_load_png(art->path);
    }
}

void battle_render_assets_texture_stats(AssetMenuTextureStats *out) {
    for(unsigned i=0;i<BART_COUNT;i++)asset_texture_stats_add(out,s_art[i].texture);
}
void battle_render_assets_prewarm_one(BattleRenderArtId id) {
    if((unsigned)id<BART_COUNT)prepare_one(id);
}

vita2d_texture *battle_render_assets_get(BattleRenderArtId id) {
    if ((unsigned)id >= BART_COUNT) return NULL;
    return s_art[id].texture;
}

void battle_render_assets_prepare(const Game *world) {
    /* This function is called from update, not while vita2d is drawing.
     * The legacy nine assets are deliberately kept first-use identical. */
    for (int id = BART_JACK_MISSILE; id <= BART_FLAG_METER_LEVEL; ++id)
        prepare_one((BattleRenderArtId)id);

    /* Target cursors and inspiration have no reliable early scene hint. They
     * are small fixed assets and were previously lazy inside draw routines. */
    prepare_one(BART_CANNON_MARK);
    prepare_one(BART_CANNON_SHADOW);
    prepare_one(BART_INSPIRATION);

    if (!world) return;
    for (int r=0;r<world->rows;++r) for(int c=0;c<COLS;++c)
        for(int sl=0;sl<TD_SLOT_COUNT;++sl)
            if(world->plants[r][c][sl].used && world->plants[r][c][sl].ladder)
                prepare_one(BART_PLACED_LADDER);
    if (world->conveyor_active) prepare_one(BART_CONVEYOR_BELT);
    if (world->izm_mode) {
        prepare_one(BART_IZM_BRAIN);
        prepare_one(BART_IZM_SUNBRAIN);
        prepare_one(BART_IZM_STRIPE);
    }
    prepare_one(BART_GRID_FOCUS);
    prepare_one(BART_GRID_ARROW);
    if (world->shovel_owned && !world->izm_mode) prepare_one(BART_SHOVEL);
    if (world->rake.active)
        prepare_one(world->rake.sun ? BART_RAKE_SUN : BART_RAKE);
    if (world->slot_mode && world->state == ST_PLAY)
        prepare_one(BART_SLOT_OVERLAY);
    if (world->state == ST_WIN) {
        if (world->victory.kind == VICTORY_SILVER_SUNFLOWER) prepare_one(BART_REWARD_SILVER_SUNFLOWER);
        if (world->victory.kind == VICTORY_CARKEY) prepare_one(BART_REWARD_KEY);
        if (world->victory.kind == VICTORY_BAG) prepare_one(BART_REWARD_BAG);
        if (world->victory.kind == VICTORY_NOTE) prepare_one(BART_REWARD_NOTE);
        if (!world->victory.collected) prepare_one(BART_REWARD_ARROW);
    }
    /* Boss HD fallback is a whole-pose replacement. Load it in update, not
     * in a draw callback, and preserve its original linear filtering. */
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        const Zombie *z = &world->zombies[i];
        if (!z->used || !z->boss_classic ||
            z->type < 0 || z->type >= TD_ZOMBIE_DEF_COUNT) continue;
        const char *name = TD_ZOMBIE_DEFS[z->type].name;
        int dave = name && !strcmp(name, "ZombieBossDave");
        prepare_one(dave ? BART_BOSS_DAVE_FALLBACK : BART_BOSS_FALLBACK);
        prepare_one(dave ? BART_BOSS_DAVE_EXIT_FALLBACK : BART_BOSS_EXIT_FALLBACK);
        if (dave && z->shield_hp > 0.0f &&
            (z->boss_action == BOSS_CLASSIC_DAVE_DOOM_START ||
             z->boss_action == BOSS_CLASSIC_DAVE_DOOM_IDLE)) {
            int stage = z->shield_hp > 6666.667f ? 0 :
                        z->shield_hp > 3333.333f ? 1 : 2;
            prepare_one((BattleRenderArtId)(BART_DAVE_SHIELD_1 + stage));
        }
    }
}
