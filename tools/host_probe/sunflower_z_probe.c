/* sunflower_z_probe.c —— v146 回归探针：僵尸向日葵（PlantSunFlowerZ）
 * 与小向日葵僵尸（ZombieNormalSunflower）的产阳光。
 *
 * 原作链路（PVZ_Hybrid/pvz_src_decompiled/pvz_src）：
 *   TowerDefensePlantSunFlowerZ.cs: Timeout("Spawn") 每 25s 生一只
 *     ZombieNormalSunflower 并 Hypnoses()（友方）；同时挂了 ProduceComponent，
 *     produceInterval=25 / sunNum=25。OnHypnosisStateChanged() 把
 *     produceType 在 Sun / BrainSun 之间切。
 *   TowerDefenseZombieNormalSunflower.cs: produceInterval=25 / sunNum=25，
 *     被魅惑（hypnoses）时 produceType="Sun"，否则 "BrainSun"。
 */
#define main frozen_zombie_probe_main
#include "zombies_probe.c"
#undef main

#include <stdio.h>
#include <string.h>
#include "battle_plants.h"
#include "battle_zombies.h"
#include "orig/td_plant.h"

/* battle_geometry 的坐标常量在正式工程里定义在 battle.c；探针必须自己给。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, GRID_X = 260.0f;
float CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;

/* 音效：探针只关心有没有触发，不关心播放。 */
void audio_sfx_play(const char *name) { (void)name; }
void audio_sfx_play_pick(const char *base, int count) { (void)base; (void)count; }
void battle_actions_preplant(Game *w, int type, int row, int col) {
    (void)w; (void)type; (void)row; (void)col;
}
int zombie_sprite_has_balloon_flight(int type) { (void)type; return 0; }
float zombie_sprite_balloon_pop_sec(int type) { (void)type; return 0.0f; }
void audio_sfx_play_names(const char **names, int count, int max_at_once) {
    (void)names; (void)count; (void)max_at_once;
}
const char *audio_sfx_explode_for(const char *plant, int fire_method) {
    (void)plant; (void)fire_method; return "";
}

/* zombies_probe.c 的差分 main 会调它，探针用不到实体残肢。 */
void legacy_zombies_throw_part(Zombie *z, int which) { (void)z; (void)which; }

/* 精灵层：探针不读动画时长/事件，全部返回 0。 */
unsigned int zombie_sprite_global_visual(void) { return 0; }
int zombie_sprite_native_event_time(int type, int st, int var, const char *command,
                                    double *time, double *duration) {
    (void)type; (void)st; (void)var; (void)command; (void)time; (void)duration;
    return 0;
}
int zombie_sprite_native_events(int type, int st, int var, double from, double to,
                                int start, const char *command, uint64_t *count,
                                double *duration) {
    (void)type; (void)st; (void)var; (void)from; (void)to; (void)start;
    (void)command; (void)count; (void)duration;
    return 0;
}

static int plant_type_of(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i].saveName, name)) return i + 1;
    return 0;
}

static int count_sun(int *total) {
    int n = 0; *total = 0;
    for (int i = 0; i < SUN_POOL_MAX; i++)
        if (g.suns[i].used) { n++; *total += g.suns[i].value; }
    return n;
}

int main(void) {
    /* ---- 1) 植物本体：僵尸向日葵 vs 普通向日葵对照 ---- */
    const char *names[] = { "PlantSunFlower", "PlantSunFlowerZ" };
    for (unsigned k = 0; k < sizeof(names) / sizeof(names[0]); k++) {
        int pt = plant_type_of(names[k]);
        if (!pt) { printf("%s MISSING\n", names[k]); continue; }
        const TowerDefensePlantRow *pd = &TD_PLANTS[pt - 1];
        memset(&g, 0, sizeof g);
        g.state = ST_PLAY; g.rows = 5; active = &g;
        Plant *p = &g.plants[2][3][TD_SLOT_GROUND];
        p->used = 1; p->type = pt; p->row = 2; p->col = 3;
        p->slot = TD_SLOT_GROUND; p->hp = p->max_hp = pd->hitpoints;
        p->spawn_timer = pb_is_ally_spawn(pt) ? 25.0f : 0.0f;
        int spawned = 0;
        for (int i = 0; i < 1600; i++) battle_plants_update(&g, 0.05f, &plants);
        for (int i = 0; i < ZOMBIE_COUNT; i++) if (g.zombies[i].used) spawned++;
        int n, tot; n = count_sun(&tot);
        printf("%-16s iv=%4.1f -> suns=%d total=%d ally_spawned=%d\n",
               names[k], pd->produceInterval, n, tot, spawned);
    }

    /* ---- 2) 僵尸侧：敌方 / 友方（含 2.5s 出土） ---- */
    for (int mode = 0; mode < 3; mode++) {
        memset(&g, 0, sizeof g);
        g.state = ST_PLAY; g.rows = 5; g.zombie_sequence = 128;
        for (int r = 0; r < 5; r++) { g.mower_alive[r] = 1; g.mower_x[r] = W2SX(MOWER_WORLD_X); }
        active = &g;
        TowerDefenseLevelConfig level = {0}; g_level = &level;
        const BattleZombieEffects zfx = { &plants, zombie_start_death, zombie_land };
        int zt = (int)(td_zombie_find("ZombieNormalSunflower") - TD_ZOMBIE_DEFS);
        int idx = battle_zombies_spawn(&g, rndf, zt, 2, cell_cx(3));
        Zombie *z = &g.zombies[idx];
        if (mode >= 1) zombie_hypnotize(z);
        if (mode == 2) z->rise_t = 2.5f;
        printf("start mode=%d produce_id=%d produce_t=%.2f rise=%.2f\n",
               mode, z->produce_id, z->produce_t, z->rise_t);
        for (int i = 0; i < 600; i++) battle_zombies_update(&g, &level, 0.05f, &zfx);
        int n, tot; n = count_sun(&tot);
        printf("  after 30s mode=%d suns=%d total=%d used=%d rise=%.2f x=%.1f eating=%d\n",
               mode, n, tot, z->used, z->rise_t, z->x, z->eating);
    }
    return 0;
}
