/* 增压大喷菇（PlantStressShroom）攻击演出探针。
 *
 * 目的：确认真实 battle_plants_update 在十字范围内有僵尸时，是否会启动
 * PLANT_VISUAL_FIRE、从第几帧开始、播放多久、以及伤害发生在哪个时刻。
 * 输出一条时间线，用于和原作 AttackComponent（Fire1..Fire4，30 帧
 * @12fps × timeScale 3.0，fire 事件在第 10 帧）逐项对表。 */
#define main frozen_zombie_probe_main
#include "zombies_probe.c"
#undef main

int zombie_sprite_native_event_time(int t,int s,int v,const char *c,double *x,double *d)
{ (void)t;(void)s;(void)v;(void)c;(void)x;(void)d;return 0; }
int zombie_sprite_native_events(int t,int s,int v,double f,double to,int st,const char *c,uint64_t *n,double *d)
{ (void)t;(void)s;(void)v;(void)f;(void)to;(void)st;(void)c;(void)n;(void)d;return 0; }

static int plant_type(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i].saveName, name)) return i + 1;
    return 0;
}

int main(void) {
    memset(&g, 0, sizeof g);
    g.state = ST_PLAY;
    g.rows = 5;   /* ROWS 宏读的是全局 g.rows，探针不跑 battle_start 需手动给 */
    active = &g;

    int type = plant_type("PlantStressShroom");
    assert(type);
    const TowerDefensePlantRow *d = &TD_PLANTS[type - 1];
    int flags = 0;
    for (int i = 0; i < TD_PLANT_META_COUNT; i++)
        if (!strcmp(TD_PLANT_META[i].name, d->saveName)) { flags = TD_PLANT_META[i].flags; break; }
    printf("type=%d name=%s fireInterval=%.2f projectile=%d flags=%#x\n",
           type, d->saveName, d->fireInterval, d->projectile, flags);

    PbMelee ml;
    assert(pb_melee(type, &ml));
    printf("melee interval=%.3f dmg=%d fume=%d cross=%d forward=%d grid=%dx%d\n",
           ml.interval, ml.damage, ml.fume, ml.stress_cross, ml.forward,
           ml.gridCols, ml.gridRows);

    const PlantActionProfile *fire = plant_visual_profile("PlantStressShroom", PLANT_VISUAL_FIRE);
    assert(fire);
    printf("profile frames=%d event=%d fps=%.1f (duration=%.3fs, pre-event=%.3fs)\n",
           fire->frames, fire->event, fire->fps, fire->frames / fire->fps,
           fire->event / fire->fps);

    Plant *p = &g.plants[2][3][TD_SLOT_GROUND];
    p->used = 1;
    p->type = type;
    p->hp = p->max_hp = 300.0f;

    const TowerDefenseZombieDef *zdef = td_zombie_find("ZombieNormal");
    assert(zdef);
    assert(battle_zombies_spawn(active, rndf, (int)(zdef - TD_ZOMBIE_DEFS), 2, cell_cx(6)) >= 0);
    Zombie *z = &g.zombies[0];
    float hp0 = z->hp;

    /* 十字范围应命中第 6 列僵尸（同行、dx≈3 格 < 6.5 格）。 */
    float dx = fabsf(z->x - cell_cx(3));
    assert(z->row == 2 && dx <= S(6.5f * CELL_W) + S(30.0f));

    float dt = 1.0f / 50.0f;
    int prev_kind = -1, fire_starts = 0, fire_ends = 0;
    float t = 0.0f, start_t = -1.0f, end_t = -1.0f, first_hit_t = -1.0f;
    for (int step = 0; step < 50 * 14; step++) {
        battle_plants_update(&g, dt, &plants);
        t += dt;
        int k = p->visual_action.kind;
        if (k != prev_kind) {
            printf("  t=%6.2f kind %d -> %d (melee_timer=%.2f, zombie hp=%.0f)\n",
                   t, prev_kind, k, p->melee_timer, z->hp);
            if (k == PLANT_VISUAL_FIRE) { if (fire_starts == 0) start_t = t; fire_starts++; }
            if (prev_kind == PLANT_VISUAL_FIRE) { if (fire_ends == 0) end_t = t; fire_ends++; }
            prev_kind = k;
        }
        if (first_hit_t < 0.0f && z->hp < hp0) first_hit_t = t;
    }
    printf("first fire start=%.2fs end=%.2fs first damage=%.2fs\n", start_t, end_t, first_hit_t);
    printf("fire starts=%d ends=%d zombie hp %.0f -> %.0f\n", fire_starts, fire_ends, hp0, z->hp);

    /* 断言：攻击动画确实启动、播放结束、且对僵尸造成伤害。 */
    assert(fire_starts > 0);
    assert(fire_ends > 0);
    assert(first_hit_t >= 0.0f && z->hp < hp0);
    /* fire 事件在第 10 帧（pre-event 0.278s），动画应在攻击瞬间前启动。 */
    assert(start_t >= 0.0f && start_t < first_hit_t + 0.05f);
    printf("STRESS_SHROOM_OK\n");
    return 0;
}
