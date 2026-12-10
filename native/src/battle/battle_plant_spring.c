/* SpringComponent：独占式控制 + 植物自身耐久损耗。
 * 不使用额外击打计数器；巨人踩踏分支仍用同一个 Plant.hp。
 * 弹射已经不对僵尸造成伤害（v298），且不会触发原大喷菇的喷雾。 */
#include "battle_plant_spring.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_plant_life.h"
#include "plant_behavior.h"
#include <math.h>
#include <string.h>

/* ---- 组件：G. 弹射 SpringComponent：把踩上来的僵尸弹回 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
int battle_plant_spring_try(Game *world, const BattlePlantEffects *effects,
                            Plant *p, int r, int c,
                            const TowerDefensePlantRow *d, float dt) {
    (void)dt;
/* ---- G. 弹射（QQ弹弹大喷菇，v20）----
 * 原作 TowerDefensePlantSpringFumeShroom.cs:133 Hit()
 *   _Ready: SetCheckRectangleSize(GetMapGridSize() * 0.5f)
 *           -> 判定框 40 x 49（半格）
 *   Hit(): Hurt(50.0)；physique >= HUGE 时 Hurt(100.0)
 *          ySpeed = -200（起跳）
 *          Tween 2.0 秒把 x 推到 x + 2 格
 *          （hypnoses 时是 -2 格，即我方植物被魅惑才往反方向弹）
 *          jumpOver = true -> 飞行途中越过其它植物，不啃食
 *   冷却：springList 里同一只僵尸 0.5 秒内只弹一次
 *
 * 语义要点：它是「把踩上来的僵尸弹回去 2 格」的控制型植物，
 * 不是杀伤植物（50 点伤害只是附赠；v298 起这份附赠伤害也已关闭）。
 * 所以这里处理完直接 continue，不让它再走射击/近战分支。
 *
 * v298（维护者 2026-11-15）用户口径三连：
 *   ① 弹射次数上限 10 → 4（每弹一次自损 1/4 血，见下方 v286 段）；
 *   ② 弹射对僵尸的伤害全部关掉（下面不再调 damage_zombie）；
 *   ③ 巨人特例 3 次 → 2 次，在 battle_zombies.c 的 v298 段。
 * 上面原作 Hit() 里的 Hurt(50/100) 只保留作考证，不再是移植版行为。 */
if (pb_is_spring(p->type)) {
    float px = cell_cx(c);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &world->zombies[i];
        if (!z->used || z->hypno || z->row != r) continue;
        if (z->air) continue;          /* 飞过去的踩不到弹床 */
        if (z->spring_cd > 0.0f) continue;
        /* v190：弹射没有对应的 buff 位（杂交版是组件直接改位移），只有
         * 「免疫所有控制和负面效果」（flags == ALL，法师/骷髅/机器人等）
         * 才拦。半免疫（气球等）照常被弹。 */
        if (td_zombie_buff_flags(zdef(z)->name) == TD_BUF_ALL) continue;
    /* v192：弹射判定框对齐僵尸的啃食拦停距离。
     * zombie_find_plant() 的接触判定是 z->x - 24.0f < cx + 26.0f，
     * 即僵尸走到 cx + 50px 就会被拦下开始啃食；旧阈值
     * S(CELL_W * 0.5f) = 40 * 0.9067 ≈ 36.3px 比它窄，普通僵尸
     * 会在框外约 14px 处停住，永远走不进弹射框 —— 表现就是
     * 「弹一下、甚至一次都不弹」。放宽到 S(CELL_W * 0.7f)
     * = 56 * 0.9067 ≈ 50.8px，略大于 50px 拦停线，保证僵尸一被
     * 拦停就落在弹射范围内。原作的矩形命中框重叠本来就是这个
     * 口径（僵尸自带碰撞框宽度），移植简化成「点到格心距离」时
     * 把这部分宽度丢了。伤害 / 0.5s 免疫 / 2 格位移一律不动。 */
        if (fabsf(z->x - px) > S(CELL_W * 0.7f)) continue;
        /* v298（维护者 2026-11-15）：弹射不再对僵尸造成任何伤害。
         * 原作 Hit() 里那发 Hurt(50 / physique>=HUGE 时 100) 在移植版
         * 按用户口径关掉 —— 这株现在纯粹是「控制 + 消耗品」，只负责
         * 把僵尸往右弹 2 格。故不再取 physique 算 sdmg，也不再调
         * effects->damage_zombie()；连带原来那句「伤害打死了就
         * 跳过弹射」的 !z->used 检查也一并去掉（本分支内已无致死调用）。 */
        z->launch_x0 = z->x;
        z->launch_dx = S(CELL_W * 2.0f);   /* 往右弹 2 格 = 远离房子 */
        z->launch_t  = 2.0f;
        z->spring_cd = 0.5f;
        z->eating = 0;
        /* v314 冰冰凉凉大喷菇：SpringFumeShroomIceCold.cs:Hit() 末尾
         *   BuffFrozen { time = 3.0; iceSpeedDownTime = 15.0 }
         * 即冻结 3 秒、解冻后减速 15 秒 —— 后者正好等于移植版的
         * FREEZE_SLOW_SEC（battle_internal.h:371 = 15.0f），所以这里只需
         * 置 freeze，解冻补减速走既有通道。
         * 原版 QQ弹弹大喷菇（PlantSpringFumeShroom）的 Hit() 只有
         * Hurt(50/100) + ySpeed + 2 格位移，**没有** BuffFrozen
         * （已核对 TowerDefensePlantSpringFumeShroom.cs:163-169），
         * 所以按 saveName 只给冰系这一株挂，不动同族的普通弹簧菇。
         * v298 关掉的是弹射伤害，冻结不在那条口径里。 */
        if (d->saveName && !strcmp(d->saveName, "PlantSpringFumeShroomIceCold") &&
            !z->dying && z->freeze < 3.0f)
            z->freeze = 3.0f;
        /* v286（维护者 2026-11-14）：弹一下自己掉 1/10 血，弹满 10 次枯死。
         * 原作是无限弹的控制型植物，这里按维护者口径改成消耗品 —— 只改
         * QQ弹弹大喷菇这一族（pb_is_spring），其它植物不受影响。
         * v298（维护者 2026-11-15）：次数上限 10 → 4，改成每弹一次掉
         * 1/4 血，第 4 次弹完枯死。计数口径仍是「整株植物累计弹射次数」
         * （靠自身 hp 计，不新增字段），所以一株面前来几只僵尸都一样：
         * 总共只弹 4 次。巨人特例那 2 次在 battle_zombies.c，两者共用
         * 同一条 hp、不各自维护计数器。
         * 走 plant_apply_damage 而不是直接改 hp，护盾 / 死亡演出 / 音效
         * 都沿用既有通道。 */
        if (p && p->used && p->max_hp > 0.0f) {
            plant_apply_damage(world, p, p->max_hp / 4.0f,
                               PLANT_HURT_BITE, effects);
            if (!p->used) break;           /* 第四下弹完自己没了 */
        }
    }
    /* v194：弹射型不再喷大喷菇那团雾（QQ弹弹大喷菇本体不喷东西）。
     * 原来这里是 if (is_fume_family_puff(d->saveName)) fume_family_puff(...)，
     * 名单里已摘掉 PlantSpringFumeShroom，调用恒不成立，故直接删除，
     * 避免以后有人把别的弹射株加进名单时莫名多出一段雾。 */
    return 1;
}

    return 0;
}

