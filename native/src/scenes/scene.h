/* scene.h —— 各场景入口（统一声明，避免互相 include） */
#ifndef SCENE_H
#define SCENE_H
/* Forward declaration avoids pulling Vita2D into the scene interface. */
typedef struct AssetMenuTextureStats AssetMenuTextureStats;

void almanac_enter(void);
void almanac_leave(void);
int almanac_prewarm_shell(void);
void almanac_release_shell(void);
void almanac_texture_stats(AssetMenuTextureStats *out);
void almanac_update(float dt);
void almanac_draw(void);

void award_enter(void);
void award_leave(void);
void award_texture_stats(AssetMenuTextureStats *out);
void award_update(float dt);
void award_draw(void);

void profiles_enter(void);
void profiles_leave(void);
void profiles_texture_stats(AssetMenuTextureStats *out);
void profiles_update(float dt);
void profiles_draw(void);
void zen_profile_changed(int has_saved_garden);

void achievements_enter(void);
void achievements_leave(void);
void achievements_texture_stats(AssetMenuTextureStats *out);
void achievements_update_scene(float dt);
void achievements_draw(void);

void options_enter(void);
void options_update(float dt);
void options_draw(void);
void player_setup_reset(void);
void player_setup_update(void);
void player_setup_draw(void);
void help_enter(void);
void help_update(float dt);
void help_draw(void);
void settings_scene_leave(void);
void settings_texture_stats(AssetMenuTextureStats *out);

void menu_enter(void);
void menu_leave(void);
void menu_update(float dt);
void menu_draw(void);
int menu_prewarm_adventure(void);
int menu_can_prewarm(void);
int menu_adventure_hand_held(void);

void select_enter(void);
void select_update(float dt);
void select_draw(void);
/* Called from the app update-to-draw boundary; no PNG I/O in select_draw. */
void select_prepare_resources(void);

/* 小游戏 / 解谜 / 生存 / 挑战 模式选择（挑战 1 已接入战斗） */
void modes_request_tab(int tab);
void modes_enter(void);
void modes_update(float dt);
void modes_draw(void);
void modes_prepare_resources(void);
void mode_ui_texture_stats(AssetMenuTextureStats *out);

void lawn_menu_button_draw(int conveyor);
int lawn_menu_button_hit(int x,int y,int conveyor);
void pick_enter(void);
void pick_leave(void);
void pick_texture_stats(AssetMenuTextureStats *out);
/* Recreate picker UI without resetting selected cards on SHOP soft return. */
void pick_resources_ensure(void);
void pick_enter_resume(void);   /* v189 生存续战：保留上一轮卡组重新选卡 */
void pick_update(float dt);
void pick_draw(void);

void shop_enter(void);
int shop_prewarm(void);
void shop_leave(void);
void shop_clear_grey_art(void);
void shop_texture_stats(AssetMenuTextureStats *out);
void shop_update(float dt);
void shop_draw(void);
/* Builds up to four gray icon patches outside of scene drawing. */
void shop_prepare_draw_resources(void);

void gallery_enter(void);
void gallery_update(float dt);
void gallery_draw(void);

void zen_enter(void);
/* GPU resources only: must not alter plant/coin/snail save data. */
void zen_release_art(void);
void zen_texture_stats(AssetMenuTextureStats *out);
void zen_update(float dt);
void zen_draw(void);
void zen_prepare_draw_resources(void);

/* v159 宝石迷阵：mode 见 gameplay/beghouled.h 的 BGH_MODE_*。 */
void beghouled_request(int mode);
void beghouled_enter(void);
void beghouled_update(float dt);
void beghouled_draw(void);

/* v224 启动三段式过场：授权页 → 宝开 LOGO → 标题画面（点击后进主菜单）。
 * boot_active() 为真时 app_update / app_draw 整段短路。 */
void boot_init(void);
void boot_release_art(void);
int  boot_active(void);
void boot_update(float dt);
void boot_draw(void);
int boot_title_ready(void);
void boot_loading_finished(void);
/* v363：当前是否处在过场页的「全亮段」（淡入结束、淡出未开始）。
 * 启动预加载用它决定能不能装解码最贵的图集：静止画面里掉一帧不可见。 */
int boot_static_window(void);
/* v365：全亮段剩余秒数（不在窗口内为 0）。启动预加载用它留出「最后一张
 * 不可中断解码」的余量，避免装到一半越过窗口边界、把淡出段带卡。 */
float boot_static_window_remaining(void);
void boot_loading_overlay(float progress, int complete);

#endif
