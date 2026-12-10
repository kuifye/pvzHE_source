/* 海草拖拽：索敌、僵尸代际句柄、持续抓取和最终离场。
 * BOSS 排除判定与阳光魅惑菇孢子共享，不维护第二份易漂移的名单。 */
#include "battle_plant_kelp.h"
#include "battle_zombie_row_index.h"
#include "battle_plant_summon.h"
#include "battle_plant_life.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_entities.h"
#include "audio_sfx.h"
#include <math.h>
#include <string.h>

/* ---- ③ 海草系：把僵尸拖下水 ------------------------------------------
 * 原作两株走的是同一个组件 TanglekelpComponent.cs：
 *   IdleProcessing：attackComponent.CanAttackOnce() 成立 -> SendStateEvent("ToDrag")
 *   Drag -> DragAsync()：播 Grab 动画、owner.invincible = true、
 *            WaitDragDelayAsync(dragDelay) -> ApplyTargetResult() -> owner.Destroy()
 *   （两株都是 grabNum=1 / destroyUse=true：抓一只就消失）
 * 差别只在本体脚本的 OnDrag 回调：
 *   TanglekelpH（魅惑海草，TowerDefensePlantTanglekelpH.cs:53）
 *       -> character.Hypnoses() 把被拖的僵尸翻成友军，并拉到自己这一列；
 *   Tanglekelp （缠绕海草，TowerDefensePlantTanglekelp.cs 是空类）
 *       -> 没有回调，脏活就是「拖下水淹死」。
 * 移植版把「拖下水」做成状态机，并且**接管**这两株的整段更新
 * （battle_plant_kelp_try 返回 1），数据表里那套通用近战（1.5s / 20 点）对它们
 * 不再生效 —— 它们原本就不该一下一下咬。 */
#define KELP_GRAB_SEC  0.55f

/* 抓取窗口（格宽的倍数）。
 *
 * 必须 ≥ 僵尸自己的啃食判定窗口，否则会「僵尸都咬上了，海草还没把它拖下去」。
 * battle_zombies.c::zombie_find_plant 的接触判据是
 *     zombie_col(z->x) == c 且 z->x - 24px < cell_cx(c) + 26px
 * 一旦成立僵尸就 eating=1 站住不再往里走，中心差不多停在 cell_cx(c) + 50px
 * （锚点 24 + 前伸 26）。旧值 0.62 格 = 72.5*0.62 ≈ 45px，比这个停点还小
 * 5px —— 于是僵尸咬得到它、它永远等不到目标进窗，只有被别的僵尸推挤时
 * 才偶尔抓到（维护者 2026-11-11 报的现象）。
 * 取 0.78 格 ≈ 56.6px：盖住 50px 停点 + 6px 余量，同时仍在一格（72.5px）
 * 之内，不会隔着一格把远处的僵尸拽下来。 */
#define KELP_REACH     0.78f

/* 原作 Drag() 明确排除 BOSS（TanglekelpComponent.cs:364 的 zombiePhysique==BOSS）
 * 与 IsHardControlImmune。移植版把 BOSS 这一条按名字判，与
 * battle_zombies.c::zombie_is_boss() 同源。 */
int battle_plant_kelp_is_undragable(const Zombie *z) {
    const char *n = zdef(z)->name;
    return n && !strncmp(n, "ZombieBoss", 10);
}

/* 只在本格选最近的可拖地面目标；相等距离仍按原池下标先到先得。 */
static Zombie *kelp_find_target(Game *world, int r, int c) {
    /* 索敌：本格范围内的地面僵尸，取最近的一只。 */
    float px = cell_cx(c);
    float best = 1e9f;
    Zombie *pick = NULL;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *q = &world->zombies[i];
        if (!q->used || q->hypno || q->dying) continue;
        if (q->air) continue;                  /* 空中单位拽不下来 */
        if (zombie_blown_hidden(q) || zombie_underground_hidden(q)) continue;
        if (q->row != r) continue;
        if (battle_plant_kelp_is_undragable(q)) continue;    /* 原作 BOSS 拽不动 */
        /* 只抓「已经走进本格」的僵尸：与 zombie_find_plant 的格判定
         * 同口径（含矿工翻身后的 +48 前移），见 KELP_REACH 注释。 */
        int qrev = (q->zbh & TD_ZBF_DIGGER) && q->dig == 2 && q->dig_reversed;
        if (zombie_col(q->x + (qrev ? 48.0f : 0.0f)) != c) continue;
        float dx = fabsf(q->x - px);
        if (dx > S(CELL_W) * KELP_REACH) continue;
        if (dx < best) { best = dx; pick = q; }
    }
    return pick;
}

/* 结算顺序不能改变：先伤害原目标，再按变体生成魅惑骷髅，
 * 再清理句柄，最后经 plant_destroy(TIMEOUT) 回收本体。 */
static void kelp_finish_drag(Game *world, const BattlePlantEffects *effects,
                             Plant *p, Zombie *z, int r, int c, int hypno_variant) {
    /* 拽下去了：
     *   魅惑海草 -> 秒杀后在同一个地点生成一只被魅惑的骷髅（维护者 2026-11-10 口径）；
     *   缠绕海草 -> 只是把人拖进水里淹死，不生成任何东西（原作该株没有 OnDrag 回调）。
     * 两株都随手下场：原作 grabNum=1 / destroyUse=true，抓一只就消失。 */
    effects->damage_zombie(z, 99999.0f);
    if (hypno_variant) battle_plant_summon_ally_named(world, effects, "ZombieSkeleton", r, c, 0.4f);
    p->kelp_t = 0.0f;
    p->kelp_target = (ZombieHandle){0};
    plant_destroy(world, p, PLANT_DIE_TIMEOUT, NULL);
}

int battle_plant_kelp_try(Game *world, const BattlePlantEffects *effects,
                          Plant *p, int r, int c,
                          const TowerDefensePlantRow *d, float dt) {
    if (!d->saveName) return 0;
    int hypno_variant = !strcmp(d->saveName, "PlantTanglekelpH");
    if (!hypno_variant && strcmp(d->saveName, "PlantTanglekelp")) return 0;

    if (p->kelp_t <= 0.0f) {
        Zombie *pick = kelp_find_target(world, r, c);
        if (!pick) return 1;
        p->kelp_target = battle_zombie_handle(world->zombies,
                                              (int)(pick - world->zombies));
        p->kelp_t = KELP_GRAB_SEC;
        p->visual_action.kind = PLANT_VISUAL_ATTACK;
        p->visual_action.elapsed = 0.0f;
        audio_sfx_play("Gulp");
        return 1;
    }

    Zombie *z = battle_zombie_resolve(world->zombies, p->kelp_target);
    if (!z || !z->used || z->dying) {
        p->kelp_t = 0.0f;
        p->kelp_target = (ZombieHandle){0};
        return 1;
    }
    /* 拖拽中：钉在本格中心，不许啃食、不许挪步。 */
    battle_zombie_row_index_moved(z->row, r);
    z->row = r;
    z->eating = 0;
    z->x = cell_cx(c) + 24.0f;
    p->kelp_t -= dt;
    if (p->kelp_t > 0.0f) return 1;

    kelp_finish_drag(world, effects, p, z, r, c, hypno_variant);
    return 1;
}

