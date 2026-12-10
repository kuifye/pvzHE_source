/* T30: Target-specific contact exceptions, not the main walker.
 * Extracted without altering the order of effects or target invalidation.
 * In particular, only the selected ChomperBlow owner freezes its victim;
 * gardener uses PLANT_DIE_REPLACE, and dancer speed inherits owner's draw. */
#include <string.h>
#include "battle_zombie_contact_special.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_entities.h"
#include "battle_plant_life.h"
#include "plant_behavior.h"
#include "audio_sfx.h"

void battle_zombie_contact_filter_holo(Zombie *z, int col, Plant **target_slot) {
    Plant *target = *target_slot;
    /* v303 全息系列：已经嫌弃过的那一格不再当目标，直接走过去。
     * 走出该格（列号变小）后清标志，之后若它退回来可以重新啃。 */
    if (z->holo_skip && col < z->holo_skip_col) z->holo_skip = 0;
    if (target && z->holo_skip &&
        target->row == z->holo_skip_row && target->col == z->holo_skip_col)
        target = NULL;
    *target_slot = target;
}

int battle_zombie_contact_sucked(const BattleZombieContactSpecialContext *ctx,
                                Zombie *z, Plant *target, float dt) {
    /* v229（维护者 2026-11-12）：被三叶草大嘴花吸住的僵尸整帧停摆。
     * 用户报「吸别人的时候不是无敌的，会把自己吸过来的人啃掉」。
     *
     * 原作口径（resources/pvz_src/ChomperComponent.cs）：
     *   :385 AttackEntered -> SetSuckedTargetInteraction(target, true)
     *   :738 AttackProcessing 中距离 > 80 时再次锁定
     *   :457-468 锁定的内容是 character.SetMainStateMachineDispatchEnabled(false)
     *            + instance.canCollection = false，即**整只僵尸的状态机停止派发**，
     *            不走路、不啃、不攻击；:449 ReleaseSuckedTarget 才解锁并 Walk()。
     * 移植版没有状态机派发开关，等价做法是这一帧直接 return：
     * 它既不结算伤害、也不自己 walk（位置仍由 battle_plants.c 的
     * chomper_pull_target() 每帧搬到嘴前），直到 Bite 事件把它吞下。
     *
     * 只拦「正在吸我的那一株」，不做整株免啃 —— 否则路过它的其它僵尸会
     * 找不到目标，直接从这株植物身上穿过去。 */
    if (target && target->bite_pending &&
        !strcmp(pdef(target->type)->saveName, "PlantChomperBlow") &&
        battle_zombie_resolve(ctx->world->zombies, target->bite_target) == z) {
        z->eating = 0;
        z->attacking = 0;
        z->atk_t = 0.0f;
        z->atk_started = 0;
        z->anim += dt;   /* 仍是走路动画：被吸过去的那段看着不僵 */
        return 1;
    }
    return 0;
}

/* Placing the ladder transfers the armor prop to the plant; it is neither
 * a damage break nor a magnet pickup. Total hp includes remaining armor_hp,
 * so remove that segment from BOTH hp and max_hp without touching body hp.
 * Do not queue armor_drop_pending: the ladder is already on the plant. */
static void zombie_ladder_placed(Zombie *z) {
    float carried = z->armor_hp;
    if (carried > 0.0f) {
        z->hp -= carried;
        z->max_hp -= carried;
        if (z->max_hp < 1.0f) z->max_hp = 1.0f;
        if (z->hp > z->max_hp) z->hp = z->max_hp;
        if (z->hp < 0.0f) z->hp = 0.0f;
    }
    z->armor_hp = 0.0f;
    z->armor = 0; /* no longer magnet-targetable or an absorbing shield */
    z->ladder_used = 1;
    z->zvar = 1;  /* zs_pick: Walk/Eat without the carried ladder */
}

void battle_zombie_contact_obstacles(const BattleZombieContactSpecialContext *ctx,
                                    Zombie *z, Plant **target_slot) {
    Plant *target = *target_slot;
    /* ---- v198：园丁偷植物 / 扶梯搭梯（都挂在「已经找到目标」这一刻）------
     * 园丁：「当搬运车未被破坏时，偷取碰到的第一株植物、并转身离场；
     *        被偷取的植物不会触发亡语」-> PLANT_DIE_REPLACE 正好是不跑亡语那条。
     * 扶梯：「在防御植物身上放置梯子，帮助僵尸翻越该植物」-> 给植物打
     *        ladder 标记，之后所有僵尸在 zombie_find_plant 里都会跳过它。 */
    if (target && !strcmp(zdef(z)->name, "ZombieGardener") && !z->steal_done) {
        plant_destroy(ctx->world, target, PLANT_DIE_REPLACE, ctx->effects->plants);
        z->steal_done = 1;
        target = NULL;
        audio_sfx_play("Shovel");
    }
    if (target && !strcmp(zdef(z)->name, "ZombieLadder") &&
        !z->ladder_used && z->armor_hp > 0.0f && (pb_plant_height(target->type)>=3 ||
         target->slot==TD_SLOT_SURROUND || target->shield ||
         strstr(pdef(target->type)->saveName,"nut") || strstr(pdef(target->type)->saveName,"Nut"))) {
        /* Mark every protected body in this cell, so removing the shell
         * does not make later zombies forget the ladder that is still there. */
        for(int sl=0;sl<TD_SLOT_COUNT;sl++){
            Plant *p=&ctx->world->plants[target->row][target->col][sl];
            if(p->used&&!p->floating)p->ladder=1;
        }
        zombie_ladder_placed(z);
        /* No tile teleport: the plant's ladder flag already makes the cell
         * passable. A one-tile X snap also jolts Y on roof/sloped terrain. */
        target = NULL;
        audio_sfx_play("ShovelDig");
    }
    *target_slot = target;
}

int battle_zombie_contact_dancer(const BattleZombieContactSpecialContext *ctx,
                                Zombie *z, Plant *target, float *speed) {
    Zombie *owner = battle_zombie_resolve(ctx->world->zombies, z->dancer_owner);
    if (owner && !owner->dying && !strcmp(zdef(owner)->name, "ZombieDisco") &&
        !strcmp(zdef(z)->name, "ZombieBackup") && !target) {
        if (owner->dance_state == 2) {
            z->dancer_dancing = 1;
            z->anim = owner->dance_t;
            z->eating = z->attacking = 0;
            return 1;
        }
        if (owner->dance_state != 0 || owner->dancer_hold || owner->eating || owner->attacking ||
            owner->freeze > 0.0f || owner->butter_time > 0.0f) {
            z->eating = z->attacking = 0;
            return 1;
        }
        /* Same displacement as the owner keeps the spawned grid formation. */
        /* v-next：伴舞原样继承舞王的个体步速，队形才不会被随机量拉散。 */
        *speed = owner->speed * ctx->walk_var(owner)
              * (owner->slow > 0.0f ? FREEZE_SLOW_MULT : 1.0f);
    }
    return 0;
}
