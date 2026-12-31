/* challenge_wave.c —— 挑战关动态波次的具体展开
 *
 * 原作 Wave.Dynamic 不是「把池里每种僵尸各出一只」，而是给一个 Point 预算，
 * 按池内僵尸的点数成本反复抽取直到预算耗尽（TowerDefenseBattleFeatureWave）。
 * 生成器把每种僵尸的点数成本按 td_zombie.h 的 hp/2 预算好写进 costs[]，
 * 这里只负责等权抽取与扣预算。
 *
 * Event 类出怪（蹦极空投 / 格子召唤 / 墓碑冒僵尸）是固定 ZombieNum 只，
 * 从 ZombieNames[] 随机取，并带 SpawnPos 的落点矩形（1-based 闭区间）。
 * 原作 BungiSpawnZombie 的 Value.hypnoses=true 表示空投的是友军。 */
#include <string.h>
#include "challenge_wave.h"
#include "orig/td_minigame_levels.h"   /* 小游戏动态出怪 / 墓碑事件 */

#define CH_MAX_SPAWN_PER_WAVE 64

static int pick(const ChallengeDynamicWave *d, unsigned int (*rnd)(void)) {
    if (!d || d->pool_count < 1 || !rnd) return 0;
    return (int)(rnd() % (unsigned)d->pool_count);
}

static int group_enabled(const ChallengeDynamicWave *d) {
    return d && d->pool && d->pool_count > 0 && d->budget > 0 &&
           (d->mode != 2 || (d->col0 > 0 && d->col1 >= d->col0 &&
                             d->row0 > 0 && d->row1 >= d->row0));
}

static int plan_one(const ChallengeDynamicWave *d, ChallengeWaveSpawn *out, int max,
                    int n, unsigned int (*random)(void)) {
    if (!group_enabled(d)) return n;
    if (d->mode == 0) {
        int left = d->budget, guard = 0;
        while (left > 0 && n < max && guard++ < CH_MAX_SPAWN_PER_WAVE) {
            int k = pick(d, random);
            int cost = d->costs ? d->costs[k] : 100;
            if (cost < 1) cost = 1;
            /* 预算不够时至少保底出一只，否则巨人池（单点 1500）会整波空掉。 */
            if (cost > left && n > 0) break;
            out[n].zombie = d->pool[k];
            out[n].line = -1;
            out[n].col = 0;
            out[n].hypno = d->hypno;
            out[n].mode = 0;
            n++;
            left -= cost;
        }
    } else if (d->mode == 2) {
        /* v337：蹦极空投。原作 BungiSpawnZombieAsync 把 SpawnPos 展开成
         * 一整张格子表，再逐只随机取走一个格子（取走即移除）—— 同一事件
         * 内不会有两批僵尸被丢进同一格。这里照抄这个「不放回抽样」。 */
        int cols = (d->col0 > 0 && d->col1 >= d->col0) ? d->col1 - d->col0 + 1 : 0;
        int rows = (d->row0 > 0 && d->row1 >= d->row0) ? d->row1 - d->row0 + 1 : 0;
        if (cols < 1 || rows < 1) return n;
        int cells[CH_MAX_SPAWN_PER_WAVE];
        int ncells = 0;
        for (int r = 0; r < rows && ncells < CH_MAX_SPAWN_PER_WAVE; r++)
            for (int c = 0; c < cols && ncells < CH_MAX_SPAWN_PER_WAVE; c++)
                cells[ncells++] = ((d->row0 + r) << 8) | (d->col0 + c);
        for (int k = 0; k < d->budget && n < max && ncells > 0; k++) {
            int idx = (int)(random() % (unsigned)ncells);
            int cell = cells[idx];
            cells[idx] = cells[--ncells];
            out[n].zombie = d->pool[pick(d, random)];
            out[n].line = (cell >> 8) & 0xFF;
            out[n].col = cell & 0xFF;
            out[n].hypno = d->hypno;
            out[n].mode = 2;
            n++;
        }
    } else {
        for (int k = 0; k < d->budget && n < max; k++) {
            int j = pick(d, random);
            out[n].zombie = d->pool[j];
            out[n].line = (d->row0 > 0 && d->row1 >= d->row0)
                ? d->row0 + (int)(random() % (unsigned)(d->row1 - d->row0 + 1)) : -1;
            out[n].col = (d->col0 > 0 && d->col1 >= d->col0)
                ? d->col0 + (int)(random() % (unsigned)(d->col1 - d->col0 + 1)) : 0;
            out[n].hypno = d->hypno;
            out[n].mode = 1;
            n++;
        }
    }
    return n;
}

/* A NULL output is a private presence query. Remember only a matched name
 * from the immutable data tables, never a pointer to a transient level. */
static int wave_groups(const char *level, int wave, ChallengeWaveSpawn *out,
                       int max, unsigned int (*random)(void)) {
    static const char *known_level;
    static int known_wave;
    if (!out && known_level && known_wave == wave && !strcmp(known_level,level)) return 1;
    int n = 0;
    for (int i = 0; i < CHALLENGE_DYNAMIC_COUNT; i++) {
        const ChallengeDynamicWave *d = &CHALLENGE_DYNAMIC[i];
        if (d->wave != wave || strcmp(d->level, level)) continue;
        if (!out) {
            if (!group_enabled(d)) continue;
            known_level = d->level; known_wave = wave; return 1;
        }
        n = plan_one(d, out, max, n, random);
    }
    /* 小游戏 58 关的动态出怪表（结构相同、类型前缀不同），逐字段桥接。 */
    for (int i = 0; i < MINIGAME_DYNAMIC_COUNT; i++) {
        const MinigameDynamicWave *m = &MINIGAME_DYNAMIC[i];
        if (m->wave != wave || strcmp(m->level, level)) continue;
        ChallengeDynamicWave d;
        d.level = m->level; d.wave = m->wave; d.mode = m->mode;
        d.budget = m->budget; d.col0 = m->col0; d.row0 = m->row0;
        d.col1 = m->col1; d.row1 = m->row1; d.hypno = m->hypno;
        d.pool = m->pool; d.pool_count = m->pool_count; d.costs = m->costs;
        if (!out) {
            if (!group_enabled(&d)) continue;
            known_level = m->level; known_wave = wave; return 1;
        }
        n = plan_one(&d, out, max, n, random);
    }
    return n;
}

int challenge_wave_has_spawns(const char *level, int wave) {
    return level && wave >= 0 && wave_groups(level, wave, NULL, 0, NULL);
}

int challenge_wave_plan(const char *level, int wave,
                        ChallengeWaveSpawn *out, int max,
                        unsigned int (*random)(void)) {
    if (!level || !out || max < 1 || !random) return 0;
    return wave_groups(level, wave, out, max, random);
}

/* v394：预览专用枚举。与 wave_groups 同一张表、同一条小游戏桥接，
 * 只是不抽随机 —— 池里每个成员出一次（种类全集），不还原只数/落点。 */
static int plan_possible_one(const ChallengeDynamicWave *d, ChallengeWaveSpawn *out,
                             int max, int n) {
    if (!group_enabled(d)) return n;
    for (int k = 0; k < d->pool_count && n < max; k++) {
        out[n].zombie = d->pool[k];
        out[n].line = -1;
        out[n].col = 0;
        out[n].hypno = d->hypno;
        out[n].mode = d->mode;
        n++;
    }
    return n;
}

int challenge_wave_plan_possible(const char *level, int wave,
                                 ChallengeWaveSpawn *out, int max) {
    if (!level || !out || max < 1) return 0;
    int n = 0;
    for (int i = 0; i < CHALLENGE_DYNAMIC_COUNT; i++) {
        const ChallengeDynamicWave *d = &CHALLENGE_DYNAMIC[i];
        if (d->wave != wave || strcmp(d->level, level)) continue;
        n = plan_possible_one(d, out, max, n);
    }
    for (int i = 0; i < MINIGAME_DYNAMIC_COUNT; i++) {
        const MinigameDynamicWave *m = &MINIGAME_DYNAMIC[i];
        if (m->wave != wave || strcmp(m->level, level)) continue;
        ChallengeDynamicWave d;
        d.level = m->level; d.wave = m->wave; d.mode = m->mode;
        d.budget = m->budget; d.col0 = m->col0; d.row0 = m->row0;
        d.col1 = m->col1; d.row1 = m->row1; d.hypno = m->hypno;
        d.pool = m->pool; d.pool_count = m->pool_count; d.costs = m->costs;
        n = plan_possible_one(&d, out, max, n);
    }
    return n;
}

int challenge_grave_events(const char *level, int wave,
                           const TDGraveEvent **out, int max) {
    if (!level || !out || max < 1) return 0;
    int n = 0;
    for (int i = 0; i < CHALLENGE_GRAVE_EVENT_COUNT && n < max; i++) {
        const TDGraveEvent *ev = &CHALLENGE_GRAVE_EVENTS[i];
        if ((int)ev->wave == wave && !strcmp(ev->level, level)) out[n++] = ev;
    }
    for (int i = 0; i < MINIGAME_GRAVE_EVENT_COUNT && n < max; i++) {
        const TDGraveEvent *ev = &MINIGAME_GRAVE_EVENTS[i];
        if ((int)ev->wave == wave && !strcmp(ev->level, level)) out[n++] = ev;
    }
    return n;
}

const ChallengeZombieCard *challenge_zombie_card(const char *name) {
    if (!name || !*name) return 0;
    for (int i = 0; i < CHALLENGE_ZOMBIE_CARD_COUNT; i++)
        if (!strcmp(CHALLENGE_ZOMBIE_CARDS[i].card, name)) return &CHALLENGE_ZOMBIE_CARDS[i];
    return 0;
}
