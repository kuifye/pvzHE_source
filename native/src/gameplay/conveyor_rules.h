#ifndef CONVEYOR_RULES_H
#define CONVEYOR_RULES_H
#include "rain_rules.h"
typedef struct { int big_wave; RainPacketConfig packet; } ConveyorWaveEvent;
typedef struct {
 const char *level, *type; double interval; int increase_every; double magnification; int max_count;
 const RainPacketConfig *packets; int packet_count;
 const char *const *priority; int priority_count;
 const ConveyorWaveEvent *events; int event_count;
} ConveyorLevelConfig;
const ConveyorLevelConfig *conveyor_level_config(const char *level);
double conveyor_spawn_interval(const ConveyorLevelConfig *config, int packet_count);
int conveyor_level_supported(const ConveyorLevelConfig *config);
/* First unresolved original plant name, or NULL when all are available. */
const char *conveyor_missing_plant(const ConveyorLevelConfig *config);
/* 排山倒海 2:1 比例判定用的「底座」卡名（屋顶=花盆 / 屋顶夜=荧光花盆 / 水池=睡莲）。 */
int conveyor_is_pot_name(const char *name);
#define CONVEYOR_MAX_POOL 128
typedef struct {
 const ConveyorLevelConfig *config;
 RainPacketConfig pool[CONVEYOR_MAX_POOL];
 int pool_count, priority_index;
 int opening_cards_left;
 double timer;
 double next_interval; /* Delay latched at the previous draw attempt. */
} ConveyorState;
static inline double conveyor_pending_interval(const ConveyorState *state, int count) {
    if (state->opening_cards_left > 0) return 0.35;
    /* Legacy saves may hold the old opening burst remainder in this slot. */
    return state->next_interval >= 3.5 ? state->next_interval :
        conveyor_spawn_interval(state->config,count);
}
/* Keep the full source pool, including temporarily unavailable plants. */
int conveyor_state_init(ConveyorState *state, const ConveyorLevelConfig *config);
int conveyor_add_wave(ConveyorState *state, int big_wave);
/* Counts correspond to current pool entries and include plants on board and
 * cards on the belt. Returns a plant name on a spawn attempt or NULL. */
const char *conveyor_advance(ConveyorState *state, double dt, int belt_count,
                             const int *counts, unsigned random_value);
#endif
