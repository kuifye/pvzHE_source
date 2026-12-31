/* challenge_wave.h —— 挑战关运行时动态出怪 / 事件 / 僵尸卡查询
 *
 * 只暴露轻量函数声明；CHALLENGE_* 大表由 challenge_wave.c 单独持有，
 * 避免把 1MB 的静态表再塞进 battle_wave.c 的翻译单元。 */
#ifndef CHALLENGE_WAVE_H
#define CHALLENGE_WAVE_H

#include "orig/td_challenge_levels.h"

/* True when the original (uncompressed) wave has a dynamic spawn group.
 * Metadata only: never draw RNG or construct a throwaway spawn plan. */
int challenge_wave_has_spawns(const char *level, int wave);

/* 把 (level, wave) 上的 Dynamic.ZombiePool / BungiSpawnZombie /
 * GridSpawnZombie / GravestoneSpawnZombie 展开成具体出怪列表。
 * out[] 由调用方给栈缓冲；返回条数（0 = 本波没有动态出怪）。 */
int challenge_wave_plan(const char *level, int wave,
                        ChallengeWaveSpawn *out, int max,
                        unsigned int (*random)(void));

/* v394：预览专用 —— 不抽随机，把该波动态池里所有可能出场的僵尸名各枚举
 * 一次（种类全集）。选卡页展示栏若也走随机抽（哪怕固定种子），就会和实机
 * 的真随机偶发不符；预览只关心种类，不关心只数/落点。 */
int challenge_wave_plan_possible(const char *level, int wave,
                                 ChallengeWaveSpawn *out, int max);

/* 该波的 GravestoneCreateRandom 事件；返回写入 out[] 的条数。 */
int challenge_grave_events(const char *level, int wave,
                           const TDGraveEvent **out, int max);

/* 魅惑僵尸卡名 -> 卡配置（费用/冷却）；不是僵尸卡返回 0。 */
const ChallengeZombieCard *challenge_zombie_card(const char *name);

#endif /* CHALLENGE_WAVE_H */
