/* T34: Polevaulter's state machine is now a dedicated animation/action
 * module: Run -> Jump(check event / tall-blocker Bonk) -> normal Walk.
 * It does not own target collision rules or ordinary movement/house phases. */
#include <math.h>
#include <string.h>
#include "battle_zombie_pole.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "plant_behavior.h"
#include "zombie_sprite.h"
#include "audio_sfx.h"

/* Jump is animation-driven: native check/jumpOver events have priority,
 * with PNG event frame fallback; logical x is committed only on landing. */
static int pole_jump_tick(const BattleZombiePoleContext *ctx,
                          Zombie *z, float dt, int col) {
            /* ---- 撑杆跳中：逻辑位置不动，位移全在动画里 ----
             * Jump 精灵条逐帧保留角色在画布内的原始位置：43 帧里角色
             * 从画布 x≈316 移到 x≈163（-153 美术像素）。播完把逻辑 x
             * 减掉同样的距离，最后一帧的视觉位置与走路第 0 帧正好衔接
             * （原作 AnimeCompleted("Jump") 里那句 x -= 148 同理）。 */
            int nf = 0, ev = -1;
            float afps = 12.0f, jdur = 1.79f, tev = 0.88f;
            if (zombie_sprite_anim_ev(z->type, ZS_JUMP, 0, &nf, &afps, &ev) && nf > 0) {
                jdur = (float)nf / (afps * 2.0f);              /* timeScale ×2 */
                tev = (ev >= 0 && ev < nf)
                    ? ((float)ev + 1.0f) / (afps * 2.0f) : jdur;
            }
            double source_check=0.0, source_duration=0.0;
            if(zombie_sprite_native_event_time(z->type,ZS_JUMP,0,"check",
                                               &source_check,&source_duration)) {
                tev=(float)(source_check/2.0);
                jdur=(float)(source_duration/2.0);
            }
            double source_jump_over=0.0, jump_over_duration=0.0;
            int has_jump_over=zombie_sprite_native_event_time(z->type,ZS_JUMP,0,"jumpOver",
                                               &source_jump_over,&jump_over_duration);
            z->eating = 0;
            z->attacking = 0;
            /* T38: \"check\" is a one-shot animation event, not a
             * persistent per-frame tall-plant scan. Evaluate the collision
             * at the instant the timeline CROSSES the event boundary.
             * A new blocker planted later in mid-air must not retroactively
             * cancel an already-passed vault. */
            float previous_jt = z->pole_jt;
            z->pole_jt += dt;
            z->anim += dt * 2.0f;
            if(has_jump_over && z->pole_jt >= source_jump_over/2.0)
                z->pole_done=1;
            if (previous_jt < tev && z->pole_jt >= tev) {
                /* "check" 帧之后才可能被高个植物拦下。
                 * 【v101】这里原来只对 4 株名字白名单生效，高坚果本体
                 * （PlantTallnut）不在名单里，于是撑杆跳僵尸直接跳过它 ——
                 * 用户反馈的「机制不正确」就是这个。现在 pb_is_tall()
                 * 查 orig/td_plant_height.h 的 height >= TALL，7 株全中。
                 * 原作（00525dc0_Zombie_UpdateZombiePolevaulter.diff）撞墙时
                 * 还给 PlayFoley(FOLEY_BONK)，这里一并补上。 */
                int pcol = col;
                Plant *blk = ctx->lookahead(ctx->opaque, z, col, &pcol);
                if (blk && pb_is_tall(blk->type)) {
                    z->x = cell_cx(pcol) + S(40.0f);
                    z->pole_done = 1;
                    z->pole_state = 0;
                    z->anim = 0.0f;
                    /* v160：撞上高个植物也算跳完，步速降回普通组。
                     * 原版 StartWalkAnim()->PickRandomSpeed() 在
                     * PHASE_POLEVAULTER_POST_VAULT 落回 0.23~0.37。 */
                    z->speed = S(zdef(z)->speed);
                    audio_sfx_play("Bonk");
                    return 1;
                }
            }
            if (z->pole_jt >= jdur) {
                z->x -= S(POLE_JUMP_ADVANCE);
                z->pole_done = 1;
                z->pole_state = 0;
                z->anim = 0.0f;
                /* v160：撑杆跳落地后变普通僵尸步速，实现原版
                 * 「跳前快（0.66~0.68）、跳后慢（0.23~0.37）」。 */
                z->speed = S(zdef(z)->speed);
            }
            return 1;
        }

/* Run state: keep the original one-shot jump trigger and extra
 * animation speed. If no blocker, the general walker still runs this tick. */
static int pole_run_tick(const BattleZombiePoleContext *ctx,
                          Zombie *z, float dt, int col, Plant **target) {
        /* ---- 助跑（含出生即跑）：动画 3 倍速 + 原版快速组步速 ----
         * 杂交版原作 RunProcessing 只改 sprite.timeScale（×3），位移不变；
         * 但 v160 按原版逆向（Zombie.cpp:1110 PHASE_POLEVAULTER_PRE_VAULT
         * 属 0.66~0.68 快速组）把助跑步速也提到普通僵尸的 ≈2.436 倍。
         * 腿 ×3 / 步速 ×2.436 保留了「小碎步冲过来」的观感；跳完在上方
         * 两处入口把 speed 降回表值，实现「跳前快、跳后慢」。 */
        z->eating = 0;
        z->attacking = 0;
        /* 起跳判定 = 当前格检测区里出现可攻击植物（v166 收紧）。
         * 原作这条 AttackComponent 的格半径是 0，不是「前方一格」：
         * 提前一格起跳时，151 世界单位的跳跃落点仍停在植物所在格，
         * 落地后回头啃同一株，看起来就是没跳过去。收紧后起跳点在
         * 植物跟前约 0.8 格，跳完正好落在植物左边一格。 */
        int pcol0 = col;
        Plant *ahead = ctx->lookahead(ctx->opaque, z, col, &pcol0);
        (void)pcol0;
        if (ahead) {
            /* T38: Raker/RakerWallnut carry the POLE behavior flag but
             * have no Jump clip in ZSPR. Old code defaulted to 1.79s
             * and teleported 151 units without any jump animation.
             * Do not enter a phantom vault. Return to ordinary contact
             * and bite with the normal post-run walk speed. */
            int jump_frames = 0;
            if (!zombie_sprite_anim_ev(z->type, ZS_JUMP, 0,
                                       &jump_frames, NULL, NULL) ||
                jump_frames <= 0) {
                z->pole_done = 1;
                z->pole_state = 0;
                z->speed = S(zdef(z)->speed);
                return 0;
            }
            /* 前方有植物：起跳。本帧不再前进，下一帧开始播 Jump。 */
            z->pole_state = 2;
            z->pole_jt = 0.0f;
            z->anim = 0.0f;      /* Jump clip 从第 0 帧开始 */
            return 1;
        }
        /* 没贴到植物就继续跑：置空 target 让它走下方 else 分支前进，
         * 但仍要经过冰冻/击退/割草机判定 —— 这里不能 continue，
         * 否则撑杆跳僵尸会被三叶草吹不动、被冰冻也不减速。 */
        z->anim += dt * 2.0f;    /* 加上 else 里的 dt，合计 3 倍速 */
        *target = NULL;
        return 0;
}


int battle_zombie_pole_tick(const BattleZombiePoleContext *ctx, Zombie *z, float dt, int col, Plant **target) {
    /* ---- 撑杆跳（TD_ZBF_POLE）：Walk -> Run 助跑 -> Jump 撑杆跳（v60）----
     * 原作 TowerDefenseZombiePolevaulter 是显式状态机：
     *   Walk()        -> jumpOver ? ToWalk : ToRun   （出生就进 Run）
     *   RunEntered    -> SetAnimation("Run", loop:true)，timeScale ×3
     *   RunProcessing -> 当前格检测区出现可攻击植物 -> 事件 ToJump
     *                  （HasAttackGridTargetCandidates，格半径 0；
     *                    v166 收紧依据见 pole_lookahead() 上方注释）
     *   JumpEntered   -> SetAnimation("Jump", loop:false)，timeScale ×2，
     *                    影子隐藏、collisionFlags/maskFlags 清零（对植物隐形）
     *   Jump 第 21 帧 -> 事件 "check"，此后才检测高个植物：
     *                    撞上坚果/高坚果 -> StopAtTallJumpBlocker：
     *                      x = blocker.X + 40、Bonk、转 Walk（jumpOver = true）
     *   Jump 播完     -> x -= 148、转 Walk（之后就是普通僵尸，会正常啃）
     *
     * 这一段必须放在 target 判定**之外**：跳跃途中已经越过植物，
     * target 会变 NULL，挂在 if (target && ...) 里就永远跳不完。
     * 早先的实现是「贴上植物 -> 0.4 秒平移一格」，播的还是走路动画，
     * 所以看着既不助跑、也不撑杆 —— 用户反馈的「动画和行为都不对」。 */
    if ((z->zbh & TD_ZBF_POLE) && (!z->pole_done || z->pole_state == 2)) {
        if (z->pole_state == 2)
            return pole_jump_tick(ctx, z, dt, col);
        return pole_run_tick(ctx, z, dt, col, target);
    }


    return 0;
}

