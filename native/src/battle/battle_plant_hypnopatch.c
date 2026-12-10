/* 魅惑菇丛的「被啃捕获」和「帧更新生命周期」同属此模块。
 * 僵尸更新中只记账，不销毁植物；吃满 3 只在下一次植物更新首先处理，
 * 不会中途回收僵尸尚在引用的植物槽位，也不会再触发一次周期召唤。 */
#include "battle_plant_hypnopatch.h"
#include "battle_plant_summon.h"
#include "battle_plant_life.h"
#include <string.h>

/* ---- v222：魅惑菇丛 = 被啃即魅惑 + 记录 3 只 + 每 30 秒召唤一只 ----------
 * 原作 TowerDefensePlantHypnoPatch.cs
 *   AttackDeal("Eat")（:150）: character.Hypnoses()；若这只**刚**被翻阵营，
 *       eatTime++，并在 totalHitPoint > maxHitpoint 时把它的 packet 记下来、
 *       更新 maxHitpoint；eatTime >= 3 -> Destroy()。
 *   IdleProcessing（:85）  : eatTime > 0 且 spawnTimer >= 30 时，按记下的
 *       spawnPacket 在原位 Create 一只、Hypnoses()、walkAfterSpawn，
 *       然后 spawnTimer 归零（每 30 秒一只，直到吃满 3 只自毁）。
 *
 * 移植版拆两半：
 *   · 被啃那一口由 battle_zombies.c 的通用魅惑分支处理（PBOV_HYPNO），
 *     那里调用本模块的 battle_plants_hypnopatch_capture() 公开入口记账；
 *   · 计时 / 召唤 / 自毁放在 battle_plant_hypnopatch_try()，每帧推进。
 * 召唤用的是原作同一只僵尸类型（不是重新抽），只是翻成友军 —— 与魅惑海草
 * 生成骷髅那条一样走 battle_plant_summon_ally_type()。 */
#define HYPNO_PATCH_MAX_CAPTURES 3
#define HYPNO_PATCH_SUMMON_SEC  30.0f

void battle_plants_hypnopatch_capture(Game *w, Plant *p, int ztype, float zmax_hp) {
    (void)w;
    if (!p || !p->used || ztype <= 0) return;
    p->patch_eat++;
    /* 原作只在「血更厚」时换掉记录的那只；第一次必然记录。 */
    if (p->patch_packet <= 0 || zmax_hp > p->patch_hp) {
        p->patch_packet = ztype;
        p->patch_hp = zmax_hp;
    }
}

int battle_plant_hypnopatch_try(Game *world, const BattlePlantEffects *effects,
                                Plant *p, int r, int c,
                                const TowerDefensePlantRow *d, float dt) {
    if (!d->saveName || strcmp(d->saveName, "PlantHypnoPatch")) return 0;
    /* 吃满 3 只 -> Destroy()。放在组件里而不是被啃的那一帧，是为了避免
     * 在僵尸更新中途销毁僵尸正指着的植物（槽位立刻被复用会很难查）。 */
    if (p->patch_eat >= HYPNO_PATCH_MAX_CAPTURES) {
        plant_destroy(world, p, PLANT_DIE_EATEN, effects);
        return 1;
    }
    if (p->patch_eat <= 0 || p->patch_packet <= 0) return 1;   /* 还没记录到僵尸 */
    p->patch_spawn_t += dt;
    if (p->patch_spawn_t >= HYPNO_PATCH_SUMMON_SEC) {
        p->patch_spawn_t = 0.0f;
        battle_plant_summon_ally_type(world, effects, p->patch_packet, r, c, 0.4f);
    }
    return 1;
}

