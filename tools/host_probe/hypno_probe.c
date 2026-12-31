/* hypno_probe.c —— 魅惑系植物「被啃」分支的宿主探针（不依赖 vitasdk）。
 *
 * 覆盖用户 2026-11-06 报的两个问题里的第一个：
 *   「僵尸吃了诱惑菇会被魅惑，但魅惑菇不消失，可以无限魅惑」
 * 原作依据（PVZ_Hybrid/pvz_src_decompiled/pvz_src）：
 *   TowerDefensePlantHypnoShroom.cs:46-53
 *     if (type == "Eat") { over = true; character.Hypnoses(); Destroy(); }
 *   魅惑大蒜 TowerDefensePlantHypnoGarlic.cs:35 只有 Garlic()+Hypnoses()，
 *   植物留着继续魅惑（只有 Smash / Chomp 才 Destroy）。
 *
 * 复用 zombies_probe.c 的 host 桩集合（plants / effects / rnd / 精灵桩），
 * 编译命令见 tools/pvztool/tests/test_hypno_shroom.py。
 */
#define main frozen_zombie_probe_main
#include "zombies_probe.c"
#undef main

#include <stdio.h>
#include "plant_behavior.h"

int zombie_sprite_native_event_time(int type,int st,int var,const char *command,
                                    double *time,double *duration) {
    (void)type;(void)st;(void)var;(void)command;(void)time;(void)duration;return 0;
}
int zombie_sprite_native_events(int type,int st,int var,double from,double to,
                                int start,const char *command,uint64_t *count,double *duration) {
    (void)type;(void)st;(void)var;(void)from;(void)to;(void)start;
    (void)command;(void)count;(void)duration;return 0;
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

/* 在 (row,col) 摆一株植物，再让一只普通僵尸贴上去啃一口。
 * 返回啃食后的僵尸指针。 */
static Zombie *bite_plant(int ztype, int row, int col, int ptype, float hp) {
    int i = battle_zombies_spawn(active, rndf, ztype, row, cell_cx(col));
    assert(i >= 0);
    Zombie *z = &production.zombies[i];
    Plant *p = &production.plants[row][col][TD_SLOT_GROUND];
    p->used = 1;
    p->type = ptype;
    p->hp = p->max_hp = hp;
    z->x = cell_cx(col);
    TowerDefenseLevelConfig level = {0};
    level.lineMask = 31;
    const BattleZombieEffects effects = {&plants, zombie_start_death, zombie_land};
    battle_zombies_update(&production, &level, 0.1f, &effects);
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

    /* ---- 0) 分类：只有魅惑菇系是「一次性」 -------------------------- */
    assert(pb_is_hypno(shroom) && pb_hypno_oneshot(shroom));
    assert(pb_is_hypno(garlic) && !pb_hypno_oneshot(garlic));
    assert(pb_is_hypno(garg) && !pb_hypno_oneshot(garg));
    /* 其余三种魅惑菇：数据表里有没有都只影响是否断言，不影响分类逻辑 */
    const char *more[] = { "PlantHypnoShroomIce", "PlantHypnoShroomSun", "PlantHypnoShroomLight" };
    int more_ok = 0;
    for (unsigned k = 0; k < sizeof(more)/sizeof(more[0]); k++) {
        int t = plant_type(more[k]);
        if (!t) continue;
        assert(pb_hypno_oneshot(t));
        more_ok++;
    }
    {
        int pea = plant_type("PlantPeaShooterSingle");
        if (pea) assert(!pb_hypno_oneshot(pea));
    }
    printf("case0 classify shroom=%d garlic=%d garg=%d extra_oneshot=%d\n",
           pb_hypno_oneshot(shroom), pb_hypno_oneshot(garlic),
           pb_hypno_oneshot(garg), more_ok);

    /* ---- 1) 魅惑菇：僵尸倒戈，菇本体消失 ---------------------------- */
    reset_world();
    Zombie *z = bite_plant(ztype, 2, 4, shroom, 300.0f);
    Plant *p = &production.plants[2][4][TD_SLOT_GROUND];
    assert(z->hypno == 1);
    assert(!p->used);
    printf("case1 shroom hypno=%d plant_used=%d\n", z->hypno, p->used);

    /* ---- 2) 同一格第二只僵尸：菇已经没了，不会再被魅惑（无限魅惑已封） */
    {
        int i = battle_zombies_spawn(active, rndf, ztype, 2, cell_cx(4));
        assert(i >= 0);
        Zombie *z2 = &production.zombies[i];
        z2->x = cell_cx(4);
        TowerDefenseLevelConfig level = {0};
        level.lineMask = 31;
        const BattleZombieEffects effects = {&plants, zombie_start_death, zombie_land};
        battle_zombies_update(&production, &level, 0.1f, &effects);
        assert(z2->hypno == 0);
        printf("case2 second_zombie hypno=%d\n", z2->hypno);
    }

    /* ---- 3) 魅惑大蒜：僵尸倒戈，大蒜留在场上继续魅惑 ---------------- */
    reset_world();
    z = bite_plant(ztype, 2, 4, garlic, 4000.0f);
    p = &production.plants[2][4][TD_SLOT_GROUND];
    assert(z->hypno == 1);
    assert(p->used);
    printf("case3 garlic hypno=%d plant_used=%d\n", z->hypno, p->used);

    /* ---- 4) 红眼菇：换红眼巨人 + 自毁（原有分支不能被新逻辑顶掉） ---- */
    reset_world();
    z = bite_plant(ztype, 2, 4, garg, 150.0f);
    p = &production.plants[2][4][TD_SLOT_GROUND];
    const TowerDefenseZombieDef *gd = td_zombie_find("ZombieGargantuar");
    assert(gd);
    assert(z->hypno == 1);
    assert(!p->used);
    assert(z->type == (int)(gd - TD_ZOMBIE_DEFS));
    printf("case4 garg shroom hypno=%d plant_used=%d type_is_garg=%d\n",
           z->hypno, p->used, z->type == (int)(gd - TD_ZOMBIE_DEFS));

    puts("PASS hypno shroom is one-shot, hypno garlic survives, garg shroom still converts");
    return 0;
}
