#ifndef ACHIEVEMENTS_H
#define ACHIEVEMENTS_H
#include <stdint.h>
#define ACHIEVEMENT_COUNT 20
enum { ACH_ADVENTURE, ACH_GOLD, ACH_IZOMBIE, ACH_VASE, ACH_SPUDOW,
 ACH_CHERRY, ACH_PLANTS, ACH_POOL, ACH_BOWLING, ACH_ROOF, ACH_YETI,
 ACH_COINS, ACH_SUN, ACH_POPCORN, ACH_MORNING, ACH_NO_FUNGUS,
 ACH_MINIGAMES, ACH_IMMORTAL, ACH_TREE, ACH_MUSTACHE };
extern const char *const achievement_names[ACHIEVEMENT_COUNT];
extern const char *const achievement_descriptions[ACHIEVEMENT_COUNT];
void achievements_load(void);
/* Synchronous, nestable and limited to one update on the same profile. */
void achievements_batch_begin(void);
void achievements_batch_end(void);
void achievements_unlock(int id);
int achievements_earned(int id);
int achievements_count(void);
void achievements_sync(void);
/* Cleared rounds in the current endless run: 0=I Zombie, 1=Vasebreaker. */
void achievements_endless_round(int kind,int cleared);
void achievements_update(float dt);
void achievements_draw_toast(void);
void achievements_toggle_mustache(void);
int achievements_mustache(void);
#endif
