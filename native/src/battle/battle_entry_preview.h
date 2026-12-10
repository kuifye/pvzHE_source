#ifndef BATTLE_ENTRY_PREVIEW_H
#define BATTLE_ENTRY_PREVIEW_H
#include "orig/td_level.h"
#define BATTLE_ENTRY_PREVIEW_MAX 24
typedef struct { int type, row, column; } BattleEntryPreview;
/* Stateless preview, independent of the live battle and its random stream. */
int battle_entry_preview(const TowerDefenseLevelConfig *level,int rows,
                         BattleEntryPreview out[BATTLE_ENTRY_PREVIEW_MAX]);
void battle_request_entry_pages(const TowerDefenseLevelConfig *level);
/* Unique wave types, with no preview-position limit. */
int battle_entry_roster(const TowerDefenseLevelConfig *level, int *types, int *weights, int max);
/* Stable back-to-front row order, with bungees drawn last. */
void battle_entry_preview_sort(BattleEntryPreview *items,int count);
#endif
