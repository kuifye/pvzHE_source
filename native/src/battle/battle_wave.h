#ifndef BATTLE_WAVE_H
#define BATTLE_WAVE_H
#include "battle_internal.h"
#include "orig/td_level.h"
#include "orig/td_survival_levels.h"
#include "battle_level_override.h"

typedef struct {
    unsigned int (*random)(void);
    int (*type_from_name)(const char *name);
    int (*spawn_zombie)(int type, int row, float x);
    /* v129：挑战关动态波可指定友军(hypno)、落点列。NULL 时退回上一行。 */
    int (*spawn_zombie_ex)(int type, int row, float x, int hypno);
    int (*spawn_zombie_frozen)(int type, int row, float x);
    /* v337：蹦极空投（原作 BungiSpawnZombie）。payload_type 是被放下的
     * 僵尸类型，row/col 都是 0-based 目标格。NULL 时该条事件跳过。 */
    int (*spawn_bungi_airdrop)(int payload_type, int row, int col, int hypno);
} BattleWaveEffects;
/* Called after elapsed-time and seed-cooldown updates, before plants.
 * Effects are synchronous and retain the scene RNG and spawn-pool ordering. */
void battle_wave_update(Game *world, const TowerDefenseLevelConfig *level,
                        float dt, const BattleWaveEffects *effects);

/* level_wave_manager() 的声明在 battle_level_override.h（轻量头，
 * 避免渲染/胜利判定这些模块为了一个波数把 565KB 生存表拉进来）。 */

/* v166/v189 生存模式（数据驱动重建）多段式调度接口。
 * 一轮攻势清场 -> battle_survival_round_end() 脉冲 -> app 回选卡界面
 * （不重置 Game 世界）；玩家确认 -> battle_survival_resume() -> 下一轮。 */
void battle_survival_begin(const SurvivalLevel *sl);
void battle_survival_on_start(void);
void battle_survival_reset(void);
TowerDefenseLevelConfig *battle_survival_level(void);
int battle_survival_active_for(const TowerDefenseLevelConfig *lv);
int battle_survival_first_clear(void);
int battle_survival_round_end(void);   /* 读一次即清 */
void battle_survival_resume(void);
/* 当前生存关是否为无尽档。无尽档没有胜利结算，末波清空后由本模块回卷循环；
 * battle_world_update_result() 据此豁免默认的「终波+清场」判胜。 */
int battle_survival_is_endless(void);
#endif
