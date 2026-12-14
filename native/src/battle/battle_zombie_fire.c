/* T28: standard zombie ranged FireComponent.
 * Staged ownership: eligibility -> activation/burst -> delivery, while
 * Fume/Gloom immediate damage and projectile volleys stay here. The reusable
 * battle_zombie_fire_projectile.c owns the Bullet pool and trajectories.
 * Maintain original row order, effect mutations and timing thresholds. */
#include <string.h>
#include <math.h>
#include "battle_zombie_fire.h"
#include "battle_zombie_row_index.h"
#include "battle_zombie_fire_projectile.h"
#include "zombie_fire_policy.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_plant_life.h"
#include "audio_sfx.h"
#include "zombie_sprite.h"   /* v324c：植物头僵尸开火姿态计时 */

/* ---- 植物僵尸远程开火（v85）-----------------------------------------
 * 原作 FireComponent 与啃食的 AttackComponent 是**并行**的两个组件：
 * 本行前方有植物就按 fireInterval 朝左射弹（BulletField.camp=zombie），
 * 不因为正在走路或啃食而停火。这里负责选目标和开火节奏；
 * Bullet 构造统一由 battle_zombie_fire_projectile.c 负责。飞行与命中植物
 * 由 battle.c 的 battle_zombie_bullets_update() 走独立通道结算 —— 纯弹道模块
 * battle_projectiles.c 只认 zombies[]，不该为了友军弹改成依赖 plants[]。
 * ------------------------------------------------------------------- */
/* FireComponent.CheckRayTarget 的移植口径：从开火者沿 fireDirX（向左）扫，
 * 只认敌对阵营、可被弹丸检测、且不漂浮的植物；返回最靠近僵尸的那一格中心
 * （投手用它当落点，与植物侧 FindCatapultTarget 取「最近目标」同构）。
 * 漂浮植物（咖啡伞等）与空中槽位不吃地面弹：q->floating / TD_SLOT_AIR。 */
static int zombie_fire_row_target(const BattleZombieFireContext *ctx, int row, float zx, float *out_x) {
    const Game *world = ctx->world;
    if (row < 0 || row >= ROWS) return 0;
    float best = -1e9f;
    for (int c = 0; c < COLS; ++c) {
        float cx = terrain_cell_cx(row,c);
        if (cx >= zx - S(12.0f)) continue;
        int ok = 0;
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            const Plant *q = &world->plants[row][c][sl];
            if (!q->used || q->floating || sl == TD_SLOT_AIR) continue;
            if (!ctx->plant_target(q->type)) continue;
            ok = 1;
            break;
        }
        if (ok && cx > best) best = cx;
    }
    if (best < -1e8f) return 0;
    if (out_x) *out_x = best;
    return 1;
}

/* v87：被魅惑的射手僵尸 camp 已翻到 PLANT，FireComponent 按新阵营索敌，
 * 朝右打敌方僵尸。与上面的「找左侧植物」镜像：取同行、在右侧、最近
 * 的一只敌方僵尸；投手用它当落点，直线弹只用它确认「有目标」。 */
int battle_zombie_fire_ally_row_target(const Game *world, int row, float zx, float *out_x) {
    if (row < 0 || row >= ROWS) return 0;
    float best = 1e9f;
    /* T32: same row-indexed candidate scan used by melee. On a direct
     * call outside battle_zombies_update, first/next fall back to all slots,
     * so this API retains its original behavior and tie order. */
    for (int k = battle_zombie_row_index_first(world, row);
         k >= 0; k = battle_zombie_row_index_next(world, row, k)) {
        const Zombie *t = &world->zombies[k];
        if (!t->used || t->hypno || t->dying || t->air) continue;
        if (t->row != row || t->x <= zx + S(12.0f)) continue;
        if (zombie_underground_hidden(t) || zombie_bungi_hidden(t)) continue;
        if (t->x < best) best = t->x;
    }
    if (best > 1e8f) return 0;
    if (out_x) *out_x = best;
    return 1;
}

Plant *battle_zombie_cat_plant_target(const BattleZombieFireContext *ctx,
        float from_x, float from_y, int *row, float *x, float *y) {
    Game *w = ctx->world;
    const int cols = COLS;
    Plant *found = NULL;
    float best = 1e30f;
    for (int r=0; r<w->rows; ++r) for (int c=0; c<cols; ++c) {
        for (int sl=0; sl<TD_SLOT_COUNT; ++sl) {
            Plant *q = &w->plants[r][c][sl];
            if (!q->used || pb_is_elf(q->type) || !ctx->plant_target(q->type)) continue;
            const float cx=terrain_cell_cx(r,c), cy=terrain_cell_shot_y(w,r,c);
            const float dx=cx-from_x, dy=cy-from_y, d=dx*dx+dy*dy;
            if (d < best) {
                found=q; best=d;
                if (row) *row=r;
                if (x) *x=cx;
                if (y) *y=cy;
            }
            /* Same distance for every other slot in this cell. */
            break;
        }
    }
    return found;
}

static int cat_global_target(const BattleZombieFireContext *ctx,const Zombie *z,int ally,int *row,float *x){
    const Game *w=ctx->world;
    float best=1e30f;int found=0;float zy=terrain_shot_y_x(w,z->row,z->x);
    if (!ally) return battle_zombie_cat_plant_target(ctx,z->x,zy,row,x,NULL)!=NULL;
    for(int i=0;i<ZOMBIE_COUNT;i++){
        const Zombie *q=&ctx->world->zombies[i];
        if(!q->used||q->dying||q->hypno||zombie_underground_hidden(q)||zombie_bungi_hidden(q))continue;
        float dx=q->x-z->x,dy=terrain_shot_y_x(w,q->row,q->x)-zy,d=dx*dx+dy*dy;
        if(d<best){best=d;if(row)*row=q->row;if(x)*x=q->x;found=1;}
    }
    return found;
}

/* 一次齐射：三线射手对本行 + 上/下各一行分别发一发，且各行独立索敌
 * （对齐 fireComponent.BindCheckRayToGridRow(1,1) / (2,-1)）。 */
static void zombie_fire_volley(const BattleZombieFireContext *ctx, Zombie *z, const ZombieFireDef *d, int ally) {
    Game *world = ctx->world;
    if(!strcmp(d->zombie,"ZombieCat")){
        int r;float x;if(cat_global_target(ctx,z,ally,&r,&x))battle_zombie_fire_bullet(world,z,d,r,z->row,x,ally);
        return;
    }
    int r0 = d->row_spread ? z->row - 1 : z->row;
    int r1 = d->row_spread ? z->row + 1 : z->row;
    for (int r = r0; r <= r1; ++r) {
        float tx;
        int found = ally ? battle_zombie_fire_ally_row_target(world, r, z->x, &tx)
                         : zombie_fire_row_target(ctx, r, z->x, &tx);
        if (!found) continue;
        battle_zombie_fire_bullet(world, z, d, r, z->row, tx, ally);
    }
}

/* ---- v125：喷气型攻击（FumeShroom 系植物僵尸）------------------------
 * 原作这三个类（Football / FootballBlack / Ladder FumeShroom）都不是
 * 「发射一颗弹丸」，而是挂了第二个 AttackComponent：
 *     _attackComponent2.SetCheckAreaSegmentLengthX(0, gridSize.X * 4.5)
 *     OnAttack -> FumeShroomAttack():
 *         _fireParticles.Restart();  AudioPlay("Fume");
 *         CreateFumeProjectile()  // Puff, penetrateNum = -1, fireLength = 4
 * 即「命中前方 4.5 格线段上的**所有**敌对目标、一次结算」。
 * 旧实现里这些僵尸压根不在 ZOMBIE_FIRE_DEFS 中，场上表现就是
 * 「顶着大喷菇头却只会走到植物面前啃」——本次按原作口径补齐。
 *
 * 结算口径：
 *   · 起点是嘴部（z->x 往前 30 屏幕像素），射程 S(CELL_W * 4.5)；
 *   · 只打本行，漂浮植物 / 空中槽位不吃（同植物侧大喷菇的检测框）；
 *   · 每株只结算一次（同一格多株时由 plant_apply_damage 各自承担）；
 *   · 视觉叠一团向左的喷雾（ImpactVisual kind 20），生命取一整个
 *     fireInterval —— 原作粒子 lifetime 与攻击间隔等长，看起来是连续喷雾
 *     而不是「喷一下停一段」。
 */
static void zombie_fume_attack(const BattleZombieFireContext *ctx, Zombie *z,
                               const ZombieFireDef *d) {
    Game *w = ctx->world;
    if (z->row < 0 || z->row >= ROWS) return;
    float mouth = z->x - S(30.0f);
    float reach = S(CELL_W * ZOMBIE_FUME_CELLS);
    for (int c = 0; c < COLS; ++c) {
        float cx = terrain_cell_cx(z->row,c);
        if (cx >= mouth) continue;              /* 只打前方（左） */
        if (cx < mouth - reach) continue;       /* 超出 4.5 格射程 */
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            Plant *q = &w->plants[z->row][c][sl];
            if (!q->used || q->floating || sl == TD_SLOT_AIR) continue;
            if (!ctx->plant_target(q->type)) continue;
            plant_apply_damage(w, q, d->damage, PLANT_HURT_BULLET, ctx->effects->plants);
        }
    }
    for (int vi = 0; vi < IMPACT_POOL_MAX; ++vi) {
        if (w->impacts[vi].kind) continue;
        w->impacts[vi] = (ImpactVisual){
            mouth,
            terrain_shot_y_x(w,z->row,z->x),
            0.0f, 26, d->interval
        };
        break;
    }
    audio_sfx_play("Fume");
}

/* ---- v125：忧郁菇僵尸（GloomShroom 系）--------------------------------
 * 原作 _Ready(): _attackComponent2.SetCheckAreaGridRadius(Vector2I.One)
 * 半径 1 格 = 以自身所在格为中心的 3x3，范围内所有敌对植物一起结算；
 * 攻击不是朝前发射，所以不能走「本行前方有没有目标」那套索敌。
 * OnAttack -> GloomShroomAttack() 只是 Instantiate 一个
 * TowerDefenseProjectileEffectGroom（就地爆发的紫雾），没有弹丸。
 * 这里用就地的 8 向雾团（ImpactVisual kind 10）+ 逐格结算还原。
 * ------------------------------------------------------------------- */
static int zombie_gloom_any_target(const BattleZombieFireContext *ctx, Zombie *z) {
    int col = terrain_zombie_col(z->row,z->x);
    if (col < 0 || col >= COLS) return 0;
    for (int r = z->row - 1; r <= z->row + 1; ++r) {
        if (r < 0 || r >= ROWS) continue;
        for (int c = col - 1; c <= col + 1; ++c) {
            if (c < 0 || c >= COLS) continue;
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                Plant *q = &ctx->world->plants[r][c][sl];
                if (!q->used || q->floating || sl == TD_SLOT_AIR) continue;
                if (ctx->plant_target(q->type)) return 1;
            }
        }
    }
    return 0;
}

static void zombie_gloom_attack(const BattleZombieFireContext *ctx, Zombie *z,
                                const ZombieFireDef *d) {
    Game *w = ctx->world;
    int col = terrain_zombie_col(z->row,z->x);
    if (col < 0 || col >= COLS) return;
    for (int r = z->row - 1; r <= z->row + 1; ++r) {
        if (r < 0 || r >= ROWS) continue;
        for (int c = col - 1; c <= col + 1; ++c) {
            if (c < 0 || c >= COLS) continue;
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                Plant *q = &w->plants[r][c][sl];
                if (!q->used || q->floating || sl == TD_SLOT_AIR) continue;
                if (!ctx->plant_target(q->type)) continue;
                plant_apply_damage(w, q, d->damage, PLANT_HURT_BULLET,
                                   ctx->effects->plants);
            }
        }
    }
    for (int vi = 0; vi < IMPACT_POOL_MAX; ++vi) {
        if (w->impacts[vi].kind) continue;
        w->impacts[vi] = (ImpactVisual){
            terrain_cell_cx(z->row,col),
            terrain_cell_shot_y(w,z->row,col),
            0.0f, 10, 0.5f
        };
        break;
    }
    audio_sfx_play("Fume");
}

/* Target acquisition and activation clock are deliberately coupled:
 * when no target exists fire_cd is pinned to zero, not allowed to accumulate.
 * A burst already in progress must not rescan or re-roll its activation. */
static int zombie_fire_prepare(const BattleZombieFireContext *ctx,
                               Zombie *z, const ZombieFireDef *d,
                               int ally, float dt) {
    /* 周期从「齐射触发那一帧」起算，连发期间也照常递减，
     * 这样一整轮严格等于 fireInterval，不会被 burst*gap 拉长。 */
    z->fire_cd -= dt;
    if (!z->fire_burst) {
        if (z->fire_cd > 0.0f) return 0;
        /* 没目标时把冷却钉在 0：目标一进场立刻能开火，不会攒出一轮空射。 */
        int any = 0;
        if(!strcmp(d->zombie,"ZombieCat"))any=cat_global_target(ctx,z,ally,NULL,NULL);
        else if (d->gloom && !ally) {
            /* 仅敌方 Gloom 走 3x3 植物判定。魅惑 Gloom 当前按普通
             * 弹丸朝右发射，准备阶段必须同样查右侧敌对僵尸；
             * 否则“有敌人但没植物”时永远不会触发发射。 */
            any = zombie_gloom_any_target(ctx, z);
        } else {
            int r0 = d->row_spread ? z->row - 1 : z->row;
            int r1 = d->row_spread ? z->row + 1 : z->row;
            for (int r = r0; r <= r1; ++r) {
                int found = ally ? battle_zombie_fire_ally_row_target(ctx->world, r, z->x, NULL)
                                 : zombie_fire_row_target(ctx, r, z->x, NULL);
                if (found) { any = 1; break; }
            }
        }
        if (!any) { z->fire_cd = 0.0f; return 0; }
        z->fire_cd = d->interval;
        z->fire_burst = d->burst > 0 ? d->burst : 1;
        z->fire_burst_t = 0.0f;
        /* v196：投掷车每「一轮」消耗一发弹药（Catapow 一轮 4 枚算 1 次）。
         * 打光之后 fire_ammo 归零，函数开头的闸门直接返回 —— 车辆退回
         * 纯碾压，正是原作「弹药耗尽后向前移动、碾压植物」。 */
        if (d->ammo > 0) z->fire_ammo--;
    }
    return 1;
}

/* One attack pulse. Source order is deliberate: spawn-or-projectile,
 * then decrement the burst counter and reset the inter-shot clock.
 * Fume/Gloom do immediate area damage; allies use ordinary projectiles. */
static void zombie_fire_emit(const BattleZombieFireContext *ctx,
                             Zombie *z, const ZombieFireDef *d, int ally) {
    /* v324c：植物头僵尸的开火姿态。放在所有分支之前 —— 生成类（投小鬼）
     * 和喷射类也要有抬头动作，不能只有普通弹丸那一路。
     * 只动表现字段，不影响 fire_cd / 伤害结算。 */
    {
        float pea_sec = zombie_sprite_pea_attack_sec(z->type);
        if (pea_sec > 0.0f) z->pea_atk_t = pea_sec;
    }
    /* v196：生成式投掷（小鬼投石车投小鬼、气球车放气球炸弹）：
     * 不是发弹丸，而是在本行前方落下/放出一只僵尸。 */
    if (d->spawn && d->spawn[0]) {
        int t = ztype_by_name(d->spawn);
        if (t >= 0 && ctx->effects && ctx->effects->plants &&
            ctx->effects->plants->spawn_zombie) {
            float x = z->x - S(CELL_W * 1.2f);
            int slot = ctx->effects->plants->spawn_zombie(t, z->row, x);
            if (slot >= 0 && slot < ZOMBIE_COUNT && z->hypno)
                zombie_hypnotize(&ctx->world->zombies[slot]);
        }
        z->fire_burst--;
        z->fire_burst_t = ZOMBIE_FIRE_BURST_GAP;
        return;
    }
    /* v125：喷射型走范围结算，不走弹丸通道（见 zombie_fume_attack）。
     * 被魅惑（ally）时仍退回普通弹丸：友军喷气要打僵尸，而那套结算
     * 需要 BattleDamageRules，不属于这条通道；退化成单发 Puff 既不会
     * 误伤植物，也不会让友军僵尸变成「只走不打」。 */
    if (d->fume && !ally) zombie_fume_attack(ctx, z, d);
    else if (d->gloom && !ally) zombie_gloom_attack(ctx, z, d);
    else zombie_fire_volley(ctx, z, d, ally);
    z->fire_burst--;
    z->fire_burst_t = ZOMBIE_FIRE_BURST_GAP;
}

void battle_zombie_fire_tick(const BattleZombieFireContext *ctx, Zombie *z, float dt) {
    /* v324c：开火姿态计时。放在所有提前 return 之前 —— 被冰冻/黄油/出土
     * 打断时也要继续走完，否则姿态会卡在最后一帧。 */
    if (z->pea_atk_t > 0.0f) {
        z->pea_atk_t -= dt;
        if (z->pea_atk_t < 0.0f) z->pea_atk_t = 0.0f;
    }
    const ZombieFireDef *d = zombie_fire_of(z->fire_id);
    if (!d) return;
    /* v87：被魅惑的射手僵尸是友军，FireComponent 按新阵营索敌、朝右打
     * 敌方僵尸。此前直接被 `z->hypno` 一票否决，Z 系列植物召唤出来的
     * 豌豆/加特林/三线僵尸全程不开火，只剩走路。 */
    int ally = z->hypno ? 1 : 0;
    /* 死亡 / 冰冻 / 黄油 / 冰封 / 蹦极 / 地下 / 出土演出：不射击 */
    if (z->dying || z->freeze > 0.0f || z->butter ||
        z->seal_t > 0.0f || z->rise_t > 0.0f) return;
    if ((z->zbh & TD_ZBF_BUNGEE) ||
        ((z->zbh & TD_ZBF_DIGGER) && z->dig == 1)) return;
    /* v196：投掷车弹药耗尽 —— 停火，交回碾压车辆本体。 */
    if (d->ammo > 0) return; /* handled by the vehicle animation state machine */

    if (!zombie_fire_prepare(ctx, z, d, ally, dt)) return;
    z->fire_burst_t -= dt;
    if (z->fire_burst_t > 0.0f) return;
    zombie_fire_emit(ctx, z, d, ally);
}

