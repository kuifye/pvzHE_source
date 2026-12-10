#ifndef BATTLE_WAVE_SPAWN_RULES_H
#define BATTLE_WAVE_SPAWN_RULES_H

#include "battle_night_rules.h"
#include "gameplay/wave_spawn_policy.h"

/* Random lane, with the weather-freeze presentation on entry. */
#define WAVE_SPAWN_LINE_FROZEN (-2)

typedef struct { int numerator, denominator; } BattleWaveCountScale;

static inline BattleWaveCountScale battle_wave_count_scale(const TowerDefenseLevelConfig *level,
                                                           int difficulty) {
    static const int numerators[] = {8, 12, 16, 18};
    BattleWaveCountScale scale = {numerators[difficulty >= 0 && difficulty < 4 ? difficulty : 1], 12};
    const char *name = level ? level->name : NULL;
    if (name && !strcmp(name, "Level2_14")) {
        /* Adventure 2-12 after the Chapter 2 cuts. */
        scale.numerator *= 2;
        scale.denominator *= 3;
    } else if (level && level->chapter == 3 && name && !strncmp(name, "Dave3_", 6)) {
        scale.numerator *= 3;
        scale.denominator *= 4;
    }
    return scale;
}

static inline int battle_wave_scaled_count(int count, BattleWaveCountScale scale) {
    return (count * scale.numerator + scale.denominator / 2) / scale.denominator;
}

/* Round cumulative totals so a mix of one-zombie groups still scales. */
static inline int battle_wave_scaled_group(int *base, int count, BattleWaveCountScale scale) {
    int before = battle_wave_scaled_count(*base, scale);
    *base += count;
    return battle_wave_scaled_count(*base, scale) - before;
}

static inline WaveSpawnPolicy battle_wave_spawn_policy(const TowerDefenseLevelConfig *level,
                                                        int (*type_of)(const char *)) {
    static const char *const gatling_names[] = {
        "ZombieNormalGatlingPea", "ZombieDiggerGatlingPea",
        "ZombieDolphinriderGatlingPea", "ZombieZamboniGatlingPea"
    };
    WaveSpawnPolicy policy = {0};
    policy.halve = battle_is_dave_chapter_six(level);
    for (int i = 0; i < 4; ++i) policy.gatling_types[i] = type_of(gatling_names[i]);
    return policy;
}
#endif
