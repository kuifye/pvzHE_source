#ifndef MODE_UI_H
#define MODE_UI_H
void mode_ui_load(void);
void mode_ui_unload(void);
/* tab 0..3 = mode tabs, 4 = adventure level selection. */
void mode_ui_prepare_tab(int tab);
void mode_ui_prepare_thumb(int index,int survival);
void mode_ui_prepare_adventure_page(int first,int count);
void mode_ui_background(int kind);
void mode_ui_card(int slot, const char *name, int thumb, int survival, int focused, int completed, int locked);
/* 挑战页专用：缩略图按关卡取图集格子（见 orig/td_challenge_thumbs.h） */
void mode_ui_challenge_card(int slot, const char *name, int level_index, int focused, int completed, int locked);
/* v195 解谜页「我是僵尸」：40 关各取原作插图的图集格子（见 orig/td_izm_art.h） */
void mode_ui_izm_card(int slot, const char *name, int level_index, int focused, int completed, int locked);
void mode_ui_adventure_card(int slot, const char *name, const char *subtitle, int level_index, int focused, int completed, int unavailable);
void mode_ui_footer(int page, int pages);
void mode_ui_trophy(int done, int remaining);
int mode_ui_back_hit(int x, int y);
int mode_ui_page_hit(int x, int y);
#endif
