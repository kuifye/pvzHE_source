/* 由 tools/gen_ui_shell_manifest.py 生成，勿手改。
 * v367：UI 壳清单。启动加载阶段把每条解成像素存进 RAM
 * （decoded_page_cache），进场景只上传不再上解。
 * 表体按 path 全局字典序，ui_shell_cache.c 用二分查找判定
 * 「这张要不要走 RAM 副本」；装载顺序由 UI_SHELL_GROUP_ORDER 决定，
 * 也就是玩家最可能先打开的顺序。 */
#ifndef PVZ_UI_SHELL_MANIFEST_H
#define PVZ_UI_SHELL_MANIFEST_H

typedef struct { const char *group; const char *path; } UiShellEntry;

static const UiShellEntry UI_SHELL_MANIFEST[] = {
    {"MENU", "app0:assets/game/achievements/Achievements_pedestal_press.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_back_highlight.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_bejeweled.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_bookworm.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_china.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_chuzzle.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_hole_tile.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_icons.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_more_button.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_more_button_highlight.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_more_rock.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_peggle.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_pipe.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_top_button.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_top_button_highlight.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/acheesements_zuma.png"},
    {"ACHIEVEMENTS", "app0:assets/game/achievements/selectorscreen_achievements_bg.png"},
    {"ALMANAC", "app0:assets/game/almanac/close_button.png"},
    {"ALMANAC", "app0:assets/game/almanac/ground.png"},
    {"ALMANAC", "app0:assets/game/almanac/index_button.png"},
    {"ALMANAC", "app0:assets/game/almanac/index_user.png"},
    {"ALMANAC", "app0:assets/game/almanac/plant_card.png"},
    {"ALMANAC", "app0:assets/game/almanac/plants_user.png"},
    {"ALMANAC", "app0:assets/game/almanac/zombie_card.png"},
    {"ALMANAC", "app0:assets/game/almanac/zombie_thumbs.png"},
    {"ALMANAC", "app0:assets/game/almanac/zombie_window.png"},
    {"ALMANAC", "app0:assets/game/almanac/zombies_user.png"},
    {"ZEN", "app0:assets/game/char_shadow.png"},
    {"AWARD", "app0:assets/game/menu/CarKeys.png"},
    {"MENU", "app0:assets/game/menu/achievements_pedestal.png"},
    {"MENU", "app0:assets/game/menu/almanac.png"},
    {"MENU", "app0:assets/game/menu/almanac_highlight.png"},
    {"MENU", "app0:assets/game/menu/challenge_rock.png"},
    {"MENU", "app0:assets/game/menu/challenge_rock_highlight.png"},
    {"MENU", "app0:assets/game/menu/classic_adventure.png"},
    {"MENU", "app0:assets/game/menu/classic_adventure_highlight.png"},
    {"MENU", "app0:assets/game/menu/classic_store.png"},
    {"MENU", "app0:assets/game/menu/help.png"},
    {"MENU", "app0:assets/game/menu/help_highlight.png"},
    {"MENU", "app0:assets/game/menu/main_front_960x544.png"},
    {"MENU", "app0:assets/game/menu/mode_minigames.png"},
    {"MENU", "app0:assets/game/menu/mode_minigames_highlight.png"},
    {"MENU", "app0:assets/game/menu/mode_puzzle.png"},
    {"MENU", "app0:assets/game/menu/mode_puzzle_highlight.png"},
    {"MENU", "app0:assets/game/menu/mode_survival.png"},
    {"MENU", "app0:assets/game/menu/mode_survival_highlight.png"},
    {"MENU", "app0:assets/game/menu/options.png"},
    {"MENU", "app0:assets/game/menu/options_highlight.png"},
    {"MENU", "app0:assets/game/menu/plantspeechbubble.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_bottomleft.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_bottommiddle.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_bottomright.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_button_left.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_button_middle.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_button_right.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_centerleft.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_centermiddle.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_centerright.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_full.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_header.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_topleft.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_topmiddle.png"},
    {"PROFILES", "app0:assets/game/menu/profile_dialog_topright.png"},
    {"MENU", "app0:assets/game/menu/quit_0.png"},
    {"MENU", "app0:assets/game/menu/quit_1.png"},
    {"AWARD", "app0:assets/game/menu/victory_moneybag.png"},
    {"MENU", "app0:assets/game/menu/waterdrop.png"},
    {"MENU", "app0:assets/game/menu/wide_background_960x544.png"},
    {"MENU", "app0:assets/game/menu/woodsign.png"},
    {"MENU", "app0:assets/game/menu/woodsign2.png"},
    {"MENU", "app0:assets/game/menu/woodsign2_press.png"},
    {"MENU", "app0:assets/game/menu/woodsign3.png"},
    {"MENU", "app0:assets/game/menu/woodsign3_press.png"},
    {"MENU", "app0:assets/game/menu/zen_garden.png"},
    {"MENU", "app0:assets/game/menu/zen_garden_highlight.png"},
    {"AWARD", "app0:assets/game/mode_ui/ZombieNote1.png"},
    {"AWARD", "app0:assets/game/mode_ui/award_background.png"},
    {"AWARD", "app0:assets/game/mode_ui/award_button.png"},
    {"ZEN", "app0:assets/game/mode_ui/wisdom_speechbubble.png"},
    {"ZEN", "app0:assets/game/pick/GridArrow.png"},
    {"ZEN", "app0:assets/game/pick/GridFocus.png"},
    {"SHOP", "app0:assets/game/shop/CoinCollect.png"},
    {"SHOP", "app0:assets/game/shop/DaveShopBG.png"},
    {"SHOP", "app0:assets/game/shop/DaveShopCar.png"},
    {"SHOP", "app0:assets/game/shop/DaveShopMenuButton.png"},
    {"SHOP", "app0:assets/game/shop/DaveShopNextButton.png"},
    {"SHOP", "app0:assets/game/shop/DaveShopPrevButton.png"},
    {"SHOP", "app0:assets/game/shop/DaveShopPriceTag.png"},
    {"SHOP", "app0:assets/game/shop/DaveShopSign.png"},
    {"SHOP", "app0:assets/game/shop/MowerSun.png"},
    {"SHOP", "app0:assets/game/shop/NutBandaging.png"},
    {"SHOP", "app0:assets/game/shop/PacketSlot.png"},
    {"SHOP", "app0:assets/game/shop/Pitchfork.png"},
    {"SHOP", "app0:assets/game/shop/PitchforkSun.png"},
    {"SHOP", "app0:assets/game/shop/PotReplacement.png"},
    {"SHOP", "app0:assets/game/shop/ShovelDiamond.png"},
    {"SHOP", "app0:assets/game/shop/SunCollect.png"},
    {"SHOP", "app0:assets/game/shop/orig_icons.png"},
    {"ZEN", "app0:assets/game/zen/bg/aquarium.png"},
    {"ZEN", "app0:assets/game/zen/bg/greenhouse.png"},
    {"ZEN", "app0:assets/game/zen/bg/mushroom_garden.png"},
    {"ZEN", "app0:assets/game/zen/icons/Fertilizer.png"},
    {"ZEN", "app0:assets/game/zen/icons/Phonograph.png"},
    {"ZEN", "app0:assets/game/zen/icons/ShovelBank.png"},
    {"ZEN", "app0:assets/game/zen/icons/WateringCan.png"},
    {"ZEN", "app0:assets/game/zen/icons/WateringCanGold.png"},
    {"ZEN", "app0:assets/game/zen/icons/Zen_GardenGlove.png"},
    {"ZEN", "app0:assets/game/zen/icons/Zen_MoneySign.png"},
    {"ZEN", "app0:assets/game/zen/icons/Zen_NextGarden.png"},
    {"ZEN", "app0:assets/game/zen/icons/Zen_WheelBarrow.png"},
    {"ZEN", "app0:assets/game/zen/icons/bug_spray.png"},
    {"ZEN", "app0:assets/game/zen/icons/chocolate.png"},
    {"ZEN", "app0:assets/game/zen/icons/navigation_button.png"},
    {"ZEN", "app0:assets/game/zen/icons/plantspeechbubble.png"},
    {"ZEN", "app0:assets/game/zen/icons/present.png"},
    {"ZEN", "app0:assets/game/zen/icons/present_open.png"},
    {"ZEN", "app0:assets/game/zen/icons/waterdrop.png"},
    {"ZEN", "app0:assets/game/zen/icons/zen_need_icons.png"},
    {"ZEN", "app0:assets/game/zen_v2/Zen_GoldToolReticle.png"},
};

#define UI_SHELL_MANIFEST_COUNT (sizeof(UI_SHELL_MANIFEST) / sizeof(UI_SHELL_MANIFEST[0]))

/* 装载顺序 = 组顺序，不是表顺序。 */
#define UI_SHELL_GROUP_COUNT 7
static const char *const UI_SHELL_GROUP_ORDER[UI_SHELL_GROUP_COUNT] = {
    "MENU", "ALMANAC", "SHOP", "ZEN", "AWARD", "PROFILES", "ACHIEVEMENTS"
};

#define UI_SHELL_GROUP_MENU_COUNT 32
#define UI_SHELL_GROUP_ALMANAC_COUNT 10
#define UI_SHELL_GROUP_SHOP_COUNT 17
#define UI_SHELL_GROUP_ZEN_COUNT 25
#define UI_SHELL_GROUP_AWARD_COUNT 5
#define UI_SHELL_GROUP_PROFILES_COUNT 14
#define UI_SHELL_GROUP_ACHIEVEMENTS_COUNT 16

/* 与 UI_SHELL_GROUP_ORDER 同序，供运行期打印「每组装了几张」。 */
static const int UI_SHELL_GROUP_EXPECTED[UI_SHELL_GROUP_COUNT] = {
    32, 10, 17, 25, 5, 14, 16
};

#endif
