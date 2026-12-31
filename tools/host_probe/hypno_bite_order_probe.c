/* hypno_bite_order_probe.c —— v157/v160 宿主探针：魅惑必须晚于首次有效啃食。
 *
 * 用户 2026-11-09 报：「诱惑菇可能在第一次啃食动画前触发魅惑」。
 * 旧执行顺序是 reaction -> 置 eating -> 推进 Eat 动画 -> 算伤害，
 * 等于接触当帧就 Hypnoses()，一口没咬。原作 AttackDeal("Eat") 是
 * AttackComponent 一次啃食攻击的事件回调：先咬一口，再播放被魅惑效果。
 *
 * 锁住顺序的关键判据是「魅惑大蒜」(PlantHypnoGarlic)：它不是一次性植物，
 * 被魅惑后仍留在场上，因此能直接读到 hp。
 *   · v157 之前：reaction 抢在 plant_apply_damage() 之前 return，hp 恒为初值；
 *   · v157：先结算常规啃食伤害（hp 下降），再魅惑。
 *
 * v160（用户第二轮反馈）：v157 用 `hurt > 0` 当门控仍然不对 —— 普通僵尸
 * 的伤害是连续 DPS（hurt = zdps(z) * dt），接触首帧就 > 0，等于没等咬合帧。
 * 现在魅惑改由 chomp_now（Eat 动画的咬合拍事件）触发。本探针因此新增
 * 「接触首帧必须还没魅惑、跑到咬合拍才魅惑」的断言，并把驱动改成多帧。
 *
 * 复用 zombies_probe.c 的 host 桩集合；编译命令见
 * tools/pvztool/tests/test_hypno_bite_order_v157.py。
 */
#define main frozen_zombie_probe_main
#include "zombies_probe.c"
#undef main

#include <stdio.h>
#include "plant_behavior.h"
#include "battle_plant_life.h"   /* plant_apply_damage / plant_destroy / PLANT_DIE_EATEN */

/* ---- zombies_probe.c 桩集合缺的符号（--gc-sections 下仍要能链接）------
 * plant_apply_damage 必须是「忠实的最小实现」而不是空桩：本探针正是靠
 * 「魅惑大蒜的 hp 有没有下降」来证明伤害先于魅惑结算的。
 * plant_destroy 与真实现一致：只置 used=0，不清 type/asleep。 */
float GRID_X = 260.0f;

void audio_sfx_play_names(const char *const *names, int count) {
    (void)names; (void)count;
}
unsigned int zombie_sprite_global_visual(void) { return 0; }
/* v155 气球飞行：battle_damage.c 新增依赖，老 zombies_probe.c 桩没跟上。
 * 本探针不涉及气球，恒「不飞行 / 无 Pop 时长」即可。 */
int zombie_sprite_has_balloon_flight(int type) { (void)type; return 0; }
float zombie_sprite_balloon_pop_sec(int type) { (void)type; return 0.0f; }

/* v155+ 蹦极僵尸：battle_zombies.c 的 bungi_steal_plants / battle_zombies_update
 * 新增依赖，老 zombies_probe.c 桩没跟上。本探针不涉及蹦极，恒 0 即可。 */
float zombie_sprite_bungi_sec(int type, int st) { (void)type; (void)st; return 0.0f; }

/* COLS 宏已改成运行时 battle_grid_cols()（battle.c 实现，支持 9/11/27 列）。
 * 探针不链接 battle.c，直接给普通关 9 列。 */
int battle_grid_cols(void) { return 9; }

void plant_destroy(Game *w, Plant *p, PlantDeathCause cause,
                   const BattlePlantEffects *fx) {
    (void)w; (void)cause; (void)fx;
    if (p && p->used) p->used = 0;
}
float plant_apply_damage(Game *w, Plant *p, float dmg, PlantHurtKind kind,
                         const BattlePlantEffects *fx) {
    (void)kind;
    if (!w || !p || !p->used || dmg <= 0.0f) return 0.0f;
    p->hp -= dmg;
    if (p->hp > 0.0f) return dmg;
    plant_destroy(w, p, PLANT_DIE_EATEN, fx);
    return dmg;
}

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

/* 音效：探针只关心「有没有播」，不关心混音。 */
static const char *last_sfx;
void audio_sfx_play(const char *name) { last_sfx = name; }
const char *audio_sfx_explode_for(const char *plant, int fire_method) {
    (void)plant; (void)fire_method; return "";
}

/* battle_geometry 的坐标常量在正式工程里定义在 battle.c；探针必须自己给。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f;
float CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;

/* zombies_probe.c 的差分 main 会调它，探针用不到实体残肢。 */
void legacy_zombies_throw_part(Zombie *z, int which) { (void)z; (void)which; }

static int plant_type(const char *name) {
    for (int i = 0; i < TD_PLANT_COUNT; i++)
        if (!strcmp(TD_PLANTS[i].saveName, name)) return i + 1;
    return 0;
}

static void reset_world(void) {
    memset(&production, 0, sizeof production);
    production.state = ST_PLAY;
    for (int r = 0; r < ROWS; r++) production.mower_alive[r] = 1;
    active = &production;
}

/* 单帧推进。dt=0.1s、Eat 动画倍速 2.0：z->anim 每帧 +0.2 动画秒，
 * 普通僵尸 Eat 一拍 = (40/12)/2 ≈ 1.667 动画秒，半拍对齐闭嘴帧，
 * 所以第一次咬合拍落在第 5 帧左右（anim≈1.0 ≥ beat*0.5）。 */
static void step_world(void) {
    TowerDefenseLevelConfig level = {0};
    level.lineMask = 31;
    const BattleZombieEffects effects = {&plants, zombie_start_death, zombie_land};
    battle_zombies_update(&production, &level, 0.1f, &effects);
}

/* 一路推进到「僵尸被魅惑」，返回用掉的帧数（1 起算）；超时返回 0。 */
static int step_until_hypno(Zombie *z, int max_frames) {
    for (int i = 1; i <= max_frames; ++i) {
        step_world();
        if (z->hypno) return i + 1;   /* +1：bite_plant 已经跑掉第 1 帧 */
    }
    return 0;
}

/* 在 (row,col) 摆一株植物，再让一只普通僵尸贴上去走一帧。 */
static Zombie *bite_plant(int ztype, int row, int col, int ptype, float hp,
                          int asleep, Plant **out_plant) {
    int i = battle_zombies_spawn(active, rndf, ztype, row, cell_cx(col));
    assert(i >= 0);
    Zombie *z = &production.zombies[i];
    Plant *p = &production.plants[row][col][TD_SLOT_GROUND];
    p->used = 1;
    p->type = ptype;
    p->hp = p->max_hp = hp;
    p->asleep = asleep;
    z->x = cell_cx(col);
    step_world();
    if (out_plant) *out_plant = p;
    return z;
}

int main(void) {
    const TowerDefenseZombieDef *nd = td_zombie_find("ZombieNormal");
    assert(nd);
    int ztype = (int)(nd - TD_ZOMBIE_DEFS);

    int shroom = plant_type("PlantHypnoShroom");
    int garlic = plant_type("PlantHypnoGarlic");
    int garg   = plant_type("PlantGargantuarShroom");
    assert(shroom && garlic && garg);

    /* ---- 1) 普通魅惑菇：接触首帧不许魅惑，跑到咬合拍才魅惑 ------------ */
    reset_world();
    Plant *p = NULL;
    Zombie *z = bite_plant(ztype, 2, 4, shroom, 300.0f, 0, &p);
    /* v160 核心：bite_plant 已经跑完接触首帧，此刻还不能魅惑。
     * v157 的 `hurt > 0` 门控这里就是 1 —— 正是用户第二轮报的问题。 */
    int touch_frame_hypno = z->hypno;
    assert(touch_frame_hypno == 0);   /* v157 的 `hurt > 0` 门控在这里是 1 */
    int first = step_until_hypno(z, 40);
    assert(first > 1);
    assert(z->hypno == 1);
    assert(!p->used);
    printf("case1 shroom hypno=%d plant_used=%d touch_frame_hypno=%d first_chomp_frame=%d\n",
           z->hypno, p->used, touch_frame_hypno, first);

    /* ---- 2) 一次性：同一格第二只僵尸不会再被魅惑 ---------------------- */
    {
        int i = battle_zombies_spawn(active, rndf, ztype, 2, cell_cx(4));
        assert(i >= 0);
        Zombie *z2 = &production.zombies[i];
        z2->x = cell_cx(4);
        for (int k = 0; k < 20; ++k) step_world();
        assert(z2->hypno == 0);
        printf("case2 second_zombie hypno=%d\n", z2->hypno);
    }

    /* ---- 3) 核心：魅惑大蒜先掉血再魅惑，且留在场上 -------------------- */
    reset_world();
    z = bite_plant(ztype, 2, 4, garlic, 4000.0f, 0, &p);
    int garlic_touch_expect_0 = z->hypno;
    assert(garlic_touch_expect_0 == 0);   /* 同上：首帧不许魅惑 */
    first = step_until_hypno(z, 40);
    assert(first > 1);
    assert(z->hypno == 1);
    assert(p->used);
    assert(p->hp < 4000.0f);   /* v157 之前 hp 恒 4000：reaction 抢在伤害前 return */
    printf("case3 garlic hypno=%d plant_used=%d hp=%.1f bite_landed_first=%d touch=%d\n",
           z->hypno, p->used, p->hp, p->hp < 4000.0f, garlic_touch_expect_0);

    /* ---- 4) v145 睡眠惰性保留：不魅惑，但啃食照常结算 ----------------- */
    reset_world();
    z = bite_plant(ztype, 2, 4, shroom, 300.0f, 1, &p);
    /* 10 帧 = 100 伤害（撑得住 300 血），已跨过第 5 帧的咬合拍 —— 足以证明
     * 「睡着的蘑菇在咬合拍上也不魅惑」。跑满 30 帧会把它直接啃死。 */
    for (int k = 0; k < 10; ++k) step_world();
    assert(z->hypno == 0);
    assert(p->used);
    assert(p->hp < 300.0f);
    printf("case4 asleep hypno=%d plant_used=%d hp=%.1f\n",
           z->hypno, p->used, p->hp);

    /* ---- 5) 致死那口若正踩在咬合拍上，魅惑照常 ------------------------
     * hp 必须撑过第一次咬合拍（第 5 帧），否则植物先被啃死、Eat 事件根本
     * 不会来 —— 那是「事件未到达」，不是被人加了 used 门控。 */
    reset_world();
    z = bite_plant(ztype, 2, 4, shroom, 60.0f, 0, &p);
    first = step_until_hypno(z, 40);
    assert(first > 1);
    assert(z->hypno == 1);
    assert(!p->used);
    printf("case5 lethal_bite hypno=%d plant_used=%d first_chomp_frame=%d\n",
           z->hypno, p->used, first);

    /* ---- 6) 红眼菇仍换巨人 + 自毁（原有分支没被拆分顶掉）-------------- */
    reset_world();
    z = bite_plant(ztype, 2, 4, garg, 150.0f, 0, &p);
    first = step_until_hypno(z, 40);
    assert(first > 1);
    assert(z->hypno == 1);
    assert(!p->used);
    assert(z->type != ztype);
    printf("case6 garg hypno=%d plant_used=%d type_changed=%d first_chomp_frame=%d\n",
           z->hypno, p->used, z->type != ztype, first);

    puts("PASS v160 hypno waits for the Eat chomp event (not hurt > 0)");
    return 0;
}
