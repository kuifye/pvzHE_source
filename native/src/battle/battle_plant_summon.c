#include "battle_plant_summon.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_night_rules.h"

/* 生成一只友方（被魅惑）僵尸。
 * 原作 TowerDefensePlant*Z.SpawnZombie：
 *   CreateCharacter(对应僵尸, 脚下) + Hypnoses() + Rise(2.5)。
 * Hypnoses 在 TowerDefenseCharacterBuffHypnoses.cs:207 Enter() 里把
 * character.camp 从 ZOMBIE 翻成 PLANT，所以这是**帮玩家打僵尸**的友军，
 * 不是掉头离场的摆设（v38~v86 的移植版一直当成后者）。
 * rise：周期召唤 2.5s（Rise(2.5)）；WallnutZ 死亡出的巨人是 0.5s
 * 缩放登场（DestroySet 的 Tween），复用同一段出土演出近似。 */
#define NIGHT_PLANT_ALLY_LIMIT 8

static int night_plant_ally_limit_reached(const Game *world) {
    int count = 0;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        const Zombie *z = &world->zombies[i];
        if (z->used && z->hypno && z->plant_summoned_ally && !z->dying && z->hp > 0.0f &&
            ++count >= NIGHT_PLANT_ALLY_LIMIT) return 1;
    }
    return 0;
}

void battle_plant_summon_ally_at(Game *world, const BattlePlantEffects *effects,
                                 int type, int row, float x, float rise) {
    if (type <= 0 || (battle_is_dave_chapter_six(g_level) && night_plant_ally_limit_reached(world))) return;
    int idx = effects->spawn_zombie(type, row, x);
    if (idx < 0) return;
    Zombie *z = &world->zombies[idx];
    zombie_hypnotize(z);
    z->plant_summoned_ally = 1;
    z->rise_t = rise;
    /* v334：只给「僵尸豌豆射手召唤的友军豌豆僵尸」打弹种覆盖标记。
     * 关卡里自然出场的同名敌方僵尸不经过这里，仍是普通 Pea。 */
    z->fire_zombie_pea = 0;
    if (type > 0 && type < TD_ZOMBIE_DEF_COUNT &&
        !strcmp(TD_ZOMBIE_DEFS[type].name, "ZombieNormalPeaShooterSingle"))
        z->fire_zombie_pea = 1;
}

void battle_plant_summon_ally_type(Game *world, const BattlePlantEffects *effects,
                                 int type, int r, int c, float rise) {
    battle_plant_summon_ally_at(world, effects, type, r, cell_cx(c), rise);
}

void battle_plant_summon_ally_named(Game *world, const BattlePlantEffects *effects, const char *name, int r, int c, float rise) {
    int t = ztype_by_name(name);
    if (t <= 0) return;
    battle_plant_summon_ally_type(world, effects, t, r, c, rise);
}

