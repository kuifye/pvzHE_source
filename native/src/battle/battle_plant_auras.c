/* 范围类附加特效：保持火焰、弱冰冻、骄阳睡莲三个独立调用阶段。
 * 调度器仍在电磁路灯花之后执行 SunPad，不合并循环或改动出手顺序。
 * 攻速倍率只由 battle_plants.c 计算，再作为 fire_rate 传入。 */
#include "battle_plant_auras.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_fog.h"
#include "battle_plant_life.h"
#include "gameplay/plant_element.h"
#include "plant_behavior.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ---- 组件：H. 火焰区域 PeriodicAreaEventComponent ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
void battle_plant_aura_firepatch(Game *world, const BattlePlantEffects *effects,
                                 Plant *p, int r, int c, const TowerDefensePlantRow *d,
                                 float dt, float fire_rate) {
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- H. 火焰区域（火焰南瓜壳，v20）----
 * TowerDefensePlantPumpkinFire.scn 挂的是
 * PeriodicAreaEventComponent（不是 BatchUpdate 里那段旧逻辑）：
 *   attackMethod = "StaticTime", staticTime = 1.5 秒
 *   eventList    = [ { num = 40.0, damageFlags = 6 } ]
 *   checkShape   = null -> 区域取本体命中框（自身一格）
 * 即「每 1.5 秒烧自己格里的僵尸 40 点」。
 * 它是南瓜壳（SURROUND 槽），可以罩在别的植物上，
 * 所以这里只做区域伤害，不影响槽位/护盾逻辑。 */
if (pb_is_firepatch(p->type)) {
    p->patch_timer += dt * fire_rate;
    if (p->patch_timer >= 1.5f) {
        p->patch_timer = 0;
        int ice = pb_is_fireice(p->type);
        float px = cell_cx(c);
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &world->zombies[i];
            if (!z->used || z->hypno || z->row != r) continue;
            if (z->air && !pb_can_hit_air(p->type)) continue;
            if (fabsf(z->x - px) > S(CELL_W * 0.6f)) continue;
            /* v200：火焰南瓜壳（PBOV_FIREPATCH）的区域火也是火焰攻击，先解冻。
             * 冰焰南瓜壳（PBOV_FIREICE）下面会重新挂 slow，等于自带冰属性。 */
            battle_zombies_fire_thaw(z);
            effects->damage_zombie(z, 40.0f);
            /* 冰焰南瓜壳：第二个事件是冰系 buff，
             * 这里用 3 秒减速近似（不用 freeze，
             * 否则每 1.5 秒一次会形成永久冰冻）。 */
            if (ice && !z->air) z->slow = FREEZE_SLOW_SEC;
        }
    }
}
}

/* ---- 组件：I. 6号路灯花光环（范围减速）----
 * v141 逆向核对：PlanternSix.scn 的 eventList 是 AddBuff，buffList 只有
 * TowerDefenseCharacterBuffIceSpeedDown(time=0.5) —— Step() 里
 * `character.timeScale *= 0.5`，即半速、持续 0.5 秒。IdleProcessing 每
 * 3 帧（coldCheckInterval=2 递减）在 1.5x1.5 格放一次，buff 可刷新，
 * 所以光环内近似恒定半速、离开后 0.5s 恢复。
 *
 * 这里每帧把 z->slow（剩余秒数，见 battle_zombies.c 的 dt 衰减）刷到 0.5f，
 * 等价于 buff 的 Refresh 语义；范围 ±1 行 / 1.5 格与 CreateExplode 的
 * RectFromCenter(pos, gridSize*2*Vector2(1.5,1.5)) 一致。
 * 伤害不在这里：走 TD_AF_MELEE|MELEE_ALL 近战 AOE（每 1.5s / 20 点 /
 * 3x3 格 / damageFlags=2 穿盾），详见 plant_behavior_overrides.h。
 * PBOV 32 位位域已用满，减速仍按名接管。 */
/* v303：3x3 冰霜光环的植物名单 —— 6 号路灯花 + 冰炬系四株。 */
int battle_plant_has_cold_aura(const char *n) {
    if (!n) return 0;
    return !strcmp(n, "PlantPlanternSix") ||
           !strcmp(n, "PlantSnowwood") ||
           !strcmp(n, "PlantFireTallnut") ||
           !strcmp(n, "PlantPumpkinFireIce") ||
           !strcmp(n, "PlantWinterMelonX");
}

void battle_plant_aura_cold(Game *world, Plant *p, int r, int c,
                            const TowerDefensePlantRow *d, float dt) {
    (void)dt;
    /* v303：这套 3x3 冰霜光环扩到「冰炬」系四株（维护者 2026-11-15：
     * 「这三个植物，还有一个叫作极寒冰瓜投手的植物，周围的 3x3 ……
     *   和六号路灯花一样，植物也会弱减速」）。
     * 僵尸侧挂 weak_freeze、植物侧挂 cold_weak_t，范围 / 免疫 / 覆盖
     * 规则全部沿用下面的 6 号路灯花实现，不另起一套。 */
    if (!battle_plant_has_cold_aura(d->saveName)) return;
    float px = cell_cx(c);
    /* v175：6号路灯花改为给光环内僵尸挂「弱冰冻」（而非原来的冰减速）。
     * 不覆盖更强的冰/冻，离开光环后由计时自然消退。 */
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &world->zombies[i];
        if (!z->used || z->hypno) continue;
        if (z->air && !pb_can_hit_air(p->type)) continue;
        if (abs(z->row - r) > 1) continue;
        if (fabsf(z->x - px) > S(CELL_W * 1.5f)) continue;
        if (!ZOMBIE_HAS_STRONG_FREEZE(z) && z->weak_freeze < WEAK_FREEZE_SLOW_SEC)
            z->weak_freeze = WEAK_FREEZE_SLOW_SEC;
    }
    /* v209 用户：3x3 光环同样覆盖友军植物，持续弱冷冻。
     * 僵尸侧上面的 ±1 行 / ±1.5 格矩形本来就是 3x3 格（中心格 + 左右
     * 各一格，半宽 1.5 格），保持不变；植物侧用格坐标精确取同一片 3x3。
     * 每帧刷到 WEAK_FREEZE_SLOW_SEC，离开光环后由计时自然消退 —— 与
     * 僵尸侧的 Refresh 语义一致。免疫名单同 plants_deep_cold()。 */
    for (int rr = r - 1; rr <= r + 1; rr++) {
        if (rr < 0 || rr >= world->rows) continue;
        for (int cc = c - 1; cc <= c + 1; cc++) {
            if (cc < 0 || cc >= COLS) continue;
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                Plant *q = &world->plants[rr][cc][sl];
                if (!q->used) continue;
                if (pb_deep_cold_immune(q->type) & PB_DEEPCOLD_IMMUNE_STATE) continue;
                if (plant_cold_guard_active(q)) continue;   /* v340 免疫窗口 */
                /* 已有强冷冻时不覆盖，避免把 20s 强冷冻挤成弱冷冻。 */
                if (q->cold_t > 0.0f) continue;
                if (q->cold_weak_t < WEAK_FREEZE_SLOW_SEC)
                    q->cold_weak_t = WEAK_FREEZE_SLOW_SEC;
            }
        }
    }
}

/* SunPad uses the standard sunlight producer and Fire projectile group.
 * Its standing flame burns the plant mounted above it and nearby enemies. */
void battle_plant_aura_sunpad(Game *world, const BattlePlantEffects *effects,
                              Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    if (strcmp(d->saveName, "PlantSunPad") != 0) return;
    /* v204：每帧推进清雾，不跟下面 1 秒的伤害节拍 —— 雾浓度是连续量，
     * 按秒跳变会看到明显的台阶。非雾关里 battle_fog_clear_box 是空操作。 */
    battle_fog_clear_box(world, c, r, 1, dt);
    p->patch_timer += dt;
    if (p->patch_timer < 1.0f) return;
    p->patch_timer -= 1.0f;
    Plant *rider = &world->plants[r][c][TD_SLOT_GROUND];
    if (rider->used && !rider->floating) {
        const TowerDefensePlantRow *rd = pdef(rider->type);
        /* v380（用户）：礼物盒种在骄阳莲叶上只出冰火系植物，「就是不会被烧灼」——
         * 冰系同样豁免本格灼烧（原先只豁免火系）。 */
        if (rd && !plant_is_fire_element(rd->saveName) &&
            !plant_is_ice_element(rd->saveName))
            plant_apply_damage(world,rider,10.0f,PLANT_HURT_SCORCH,effects);
    }
    float px = cell_cx(c);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &world->zombies[i];
        if (!z->used || z->hypno || z->dying) continue;
        if (abs(z->row - r) > 1) continue;
        if (fabsf(z->x - px) > S(CELL_W * 0.95f)) continue;
        if (z->air && !pb_can_hit_air(p->type)) continue;
        /* 烧灼属火焰攻击：命中即解冻（与 v200 火焰解冻口径一致）。 */
        battle_zombies_fire_thaw(z);
        effects->damage_zombie(z, 10.0f);
    }
}

