#ifndef RAIN_RULES_H
#define RAIN_RULES_H
/* 小游戏「种子雨」单关卡池最多 138 项，栈缓冲按此上限开。 */
#define RAIN_MAX_PACKETS 256
#include <stdint.h>
typedef struct { const char *name; int weight, min_count; double min_multiplier; int max_count; double max_multiplier; } RainPacketConfig;
typedef struct { const char *level, *type; float lifetime, interval; const RainPacketConfig *packets; int count; } RainLevelConfig;
/* Same truncation and order as TowerDefenseBattleFeatureRainMode.Spawn.
 * Counts represent living on-board characters, not cards in a player's hand. */
int rain_effective_weight(const RainPacketConfig *entry, int character_count);
int rain_select_packet(const RainPacketConfig *entries, const int *counts, int count, uint32_t random_value);
const RainLevelConfig *rain_level_config(const char *level);
/* Return false if any configured plant is missing from the runtime table. */
int rain_level_supported(const RainLevelConfig *config);
#endif
