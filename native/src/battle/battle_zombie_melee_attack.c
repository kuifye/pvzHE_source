/* T29: melee damage stage. Preserve animation event threshold,
 * smashHurt per-hit caps, plant shield ownership, husk pose ordering,
 * thorn reflection, lifesteal and the final bite/Hypno reaction phase. */
#include <math.h>
#include <string.h>
#include "battle_zombie_melee_attack.h"
#include "battle_zombie_melee_target.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_plant_life.h"
#include "battle_render.h"
#include "battle_world.h"
#include "plant_behavior.h"
#include "zombie_sprite.h"
#include "audio_sfx.h"
#include "orig/td_zombie.h"

#define ZOMBIE_SMASH_INTERVAL 1.5f

static inline float zdps(const Zombie *z) {
    const TowerDefenseZombieDef *d = zdef(z);
    return (d->attack > 0.0f) ? d->attack : 100.0f;
}
float battle_zombie_melee_smash_damage(const Zombie *z) {
	const TowerDefenseZombieDef *d = zdef(z);
	/* v90：只返回 config.smashAttack 原值。
	 * 先前这里对 CAR / 袋鼠硬编码 10000，是把
	 * AttackComponent.cs:3853 ResolveVehicleSmashDamage() 的「车类砸植物
	 * 用 10000」错误地套到了**所有**目标上。原作那 10000 只在
	 * `character is TowerDefensePlant` 分支生效，而植物走的是
	 * SmashHurtApply() 的 100000 + smashHurt 封顶，根本用不到 smashAttack；
	 * 敌对阵营僵尸被砸时仍应吃 smashAttack（通常 1800 / 1500）。
	 */
	/* v111：砸击是**手工白名单**（TD_ZBF_SMASH），不是按体型推出来的规则。
	 * 原作里「砸击」根本不是一种统一实现：
	 *   巨人系 = 攻击前摇（Smash clip 33 帧）+ AnimeEvent("smash") 事件帧砸下；
	 *   冰车/投石车类 = 直接碾过去，无前摇、周期轮询；
	 * 两者都播压扁演出，但攻击判定完全两套。数据表里海豚系（DolphinDC/MJ/
	 * rider/DolphiSN）、ZombieAxe、ZombieGardener、ZombieWitch 的 smashAttack
	 * 字段同样 >0（150/300），原作却从不走砸击分支——字段存在≠行为存在。
	 * 之前移植版把「smash>0」当砸击开关，海豚于是白拿巨人的整套砸击行为
	 * （提前一整格索敌、整格砸、压扁残影、巨人闷响），就是用户看到的
	 * 「海豚能碾压」。现在砸击资格只认 behave 里的 TD_ZBF_SMASH 位。 */
	/* v119：这道门本身没错，错的是数据表 —— v111 只给 1 条僵尸标了位，
	 * 36 条该砸的里 35 条被判成「无砸击」，连普通巨人砸植物都退化成啃食。
	 * 现在 td_zombie.h 的白名单已由 tools/gen_smash_whitelist.py 补齐并
	 * 逐条校验；被魅惑的友军巨人（z->hypno=1）走的是同一张 zdef 表，
	 * 因此拿到 1800 之后 zombie_attack_damage() 会置 z->attacking=1、
	 * 渲染层切到 ZS_ATTACK(Smash)，再在 "smash" 事件帧结算整格敌对僵尸。 */
	if (!(d->behave & TD_ZBF_SMASH)) return 0.0f;
	return (d && d->smash > 0.0f) ? d->smash : 0.0f;
}
/* ---- v88：阵营互殴 / 巨人砸击 / 砸扁 ------------------------------------
 * 原作依据：
 *  - TowerDefenseCharacter.cs:4776 CanTarget -> CheckDifferentCamp(camp)，
 *    即「敌对」只看阵营，被魅惑的僵尸（camp 已翻到 PLANT）对普通僵尸
 *    是合法攻击目标；反之亦然。
 *  - AttackComponent.cs:3830 FillOpposingZombiesOnCell 明确把
 *    camp != parent.camp 的僵尸塞进砸击目标列表（:3771 调用）。
 *  - AttackComponent.cs:3744 SmashAttackCellCore 遍历整格 characterList，
 *    一锤子砸**该格所有**目标，不是只砸当前 target 一个。
 *  - GargantuarSmashComponent.cs:88 SmashAttack() 在 Smash clip 的
 *    "smash" 动画事件帧触发（Base.cs:349），伤害 = config.smashAttack。
 *  - 原版 PVZ: Zombie::SquishAllInSquare() / Plant::Squish()：
 *    被砸死的角色压成一张饼贴地（mSquished + mDisappearCountdown），
 *    不播普通死亡动画。
 *
 * 移植版用 z->hypno 表示「阵营 = PLANT」（见 battle_common.h 的
 * zombie_are_hostile）。砸击伤害仍走原有 zombie_attack_damage() 的
 * 动画事件帧分支，因此友军巨人会真的播 ZS_ATTACK(Smash) 再结算。 */
static float zombie_attack_damage(Zombie *z, float dt);

/* 啃咬音效变体（原作 AudioStreamRandomizer：Chomp / Chomp2 / Chompsoft）。 */
const char *const battle_zombie_melee_chomp_variants[3] = { "Chomp", "Chomp2", "Chompsoft" };

/* ---- 啃咬音效锁相（v113）------------------------------------------------
 * 原作的 Chomp / Chomp2 / Chompsoft 由 AudioStreamRandomizer 挑变体，触发点
 * 钉在啃食动画的咬合帧上。移植版以前用自由跑的 0.32s 倒计时，和 z->anim
 * 毫无关系：普通僵尸的 Eat 是 40 帧 @12fps、timeScale 2（一遍 1.67s），
 * 逐帧核对只有两次张嘴/合拢（f8->f11、f28->f31），倒计时却要响 5 次以上
 * 且每遍相位都在漂 —— 听感就是「音效和啃食动作对不上」。
 *
 * 现在直接用渲染层的同一个时钟 z->anim 锁相：一条 Eat 循环等分成
 * EAT_CHOMPS_PER_LOOP 拍，相位回绕就是拍点；再整体挪半拍，让出声落在
 * 下颌合拢那两帧，而不是循环起点的张嘴帧。帧率变化、减速、换僵尸类型
 * 都不会失步，也不积累漂移。拍长由 clip 的帧数/fps 推出，无需逐类型表。
 */
#define EAT_CHOMPS_PER_LOOP 2
#define EAT_CHOMP_PHASE     0.5f

/* 一条 Eat 循环里「一拍」的长度（单位同 z->anim，即动画秒）。
 * 状态选择与 battle_render.c::draw_zombie_body 一致，才能拿到屏幕上真在播
 * 的那条 clip；缺专属 clip 时退回基础 Eat，再退回普通僵尸的 40 帧 @12fps。 */
static float zombie_eat_beat(const Zombie *z) {
    int st = z->paper_angry ? ZS_ANGEREAT : (z->arm_off ? ZS_EAT_NOARM : ZS_EAT);
    int frames = 0;
    float fps = 0.0f;
    if (!zombie_sprite_anim(z->type, st, z->zvar, &frames, &fps) ||
        frames < 1 || fps <= 0.0f)
        (void)zombie_sprite_anim(z->type, ZS_EAT, z->zvar, &frames, &fps);
    if (frames < 1 || fps <= 0.0f) { frames = 40; fps = 12.0f; }
    return ((float)frames / fps) / (float)EAT_CHOMPS_PER_LOOP;
}

/* 每个咬合拍响一次；相位从大跳回 0 就是拍点。
 * EAT_CHOMP_PHASE 把拍点对齐到闭嘴帧（循环起点是张嘴帧）。
 *
 * v160：返回值 = 本帧是否**踩在咬合拍上**。这就是原作
 * `AttackDeal("Eat")` 事件帧的移植对应物 —— 它由 z->anim 这个渲染时钟
 * 推出，减速/冻结/换类型都不会失步，而且只在「下颌合拢」那一下为真，
 * 接触当帧必然为假。被啃反制（魅惑菇）必须等这个事件，不能用
 * `hurt > 0` 代替：普通僵尸的伤害是连续 DPS，接触首帧 hurt 就 > 0。 */
int battle_zombie_melee_eat_sfx(Zombie *z) {
    float beat = zombie_eat_beat(z);
    float phase = fmodf(z->anim + beat * EAT_CHOMP_PHASE, beat);
    int chomp = (phase < z->chomp_phase) ? 1 : 0;
    if (chomp) audio_sfx_play_names(battle_zombie_melee_chomp_variants, 3);
    z->chomp_phase = phase;
    return chomp;
}

/* 纯视觉残影池：h 同时充当占用标记（battle_start 会 memset(&g,0)）。
 * 目前只有植物需要——植物死亡即 used=0 出池；僵尸死亡期间仍留在
 * zombies[] 里，改由 z->squashed 让渲染层直接把它压扁。
 * v313：入池统一走 battle_render.h 的 battle_squash_submit()（原来这里是
 * zombie_squash_push()，只记 type/x/h、由渲染侧按图集立绘重画，画面跟
 * 植物死前的样子完全不是一张），锚点与帧参数都在死亡前抓进 PlantSquashSnap。 */

void battle_zombie_melee_smash_impact(Game *w, float x, int row) {
    for (int i = 0; i < IMPACT_POOL_MAX; ++i)
        if (!w->impacts[i].kind) {
            /* kind 12 = 砸地冲击环（battle_render.c draw_impacts） */
            int col = terrain_point_grid_col(row, x);
            float ground = cell_bottom(row) + S(terrain_surface_dy_cell(w, row, col));
            w->impacts[i] = (ImpactVisual){x, ground - S(18.0f), 0.0f, 12, 0.38f};
            return;
        }
}

/* v90：一次 Smash clip 可能跨过多个 "smash" 事件帧（掉帧时 dt 很大），
 * zombie_attack_damage() 会把伤害乘上 hits。植物侧必须按**次数**扣
 * smashHurt，而不是把乘好的总数当成一次伤害（Hurt 的 damageLimit 是
 * 每次调用封顶，不是每帧总量）。 */
static int zombie_smash_hit_count(const Zombie *z, float hurt) {
    float base = zdef(z)->smash;
    if (base <= 0.0f) return 1;
    if (z->weaken_t > 0.0f) base *= 0.5f;
    int n = (int)(hurt / base + 0.5f);
    if (n < 1) n = 1;
    if (n > 8) n = 8;
    return n;
}

/* 一次砸击：对**攻击目标所在格**的所有敌对目标各结算一次 SmashHurt。
 * focus_x 必须传当前锁定的目标坐标：原作 SmashAttackCell(num, target.gridPos)
 * 用的是 target 的格子，不是攻击者前方固定偏移，否则巨人贴脸时砸空。
 * 植物只在攻击者是 ZOMBIE 阵营时结算（友军巨人是 PLANT 阵营，不能砸己方）。
 *
 * v90：植物伤害不再用僵尸的 smashAttack。反编译
 *   TowerDefenseCharacterInstance.cs:1484 SmashHurtApply()：
 *     amount = (character is TowerDefensePlant) ? 100000.0 : num;
 *     Hurt(amount, ..., damageLimit: smashHurt);
 * 即植物默认**一锤必杀**，只有 config.smashHurt > 0 的植物每次砸击扣
 * 固定额度、扛若干下才死。之前把 1800 直接扣到植物 HP 上，结果：
 *   - 坚果墙 4000 HP 要砸 3 下（原作 1 下）
 *   - 地刺王 450 HP 被 1800 一下砸死（原作 9 下）
 *   - 高冰果 8000 HP 要砸 5 下（原作 8 下，每次 1000）
 * 且车类被硬编码成 10000 后更是一击全灭。 */
/* v136：foe != NULL 表示这一锤锁定的目标是**敌对阵营僵尸**。
 * 原作 AttackComponent.cs:3699 SmashAttackCell(num) 里
 *   `target is TowerDefenseZombie -> target.SmashHurt(...)` 是单体分支，
 *   只有 `target is TowerDefensePlant` 才走 SmashAttackCell(num, grid)
 *   整格遍历。移植版以前不区分，普通巨人打被魅惑僵尸时把 foe 所在格的
 *   己方植物也按 100000 一锤砸扁 —— 打僵尸反而砸死了自己的植物。
 * hit_plants=0 时跳过植物侧，僵尸侧照常结算（v88 的整格敌对目标语义）。*/
static void zombie_smash_resolve(const BattleZombieMeleeContext *ctx, Zombie *z, float hurt,
                                 float focus_x, const Zombie *foe, int hit_plants) {
    Game *w = ctx->world;
    w->smash_husk_n = 0;   /* 本帧暂存从空开始 */
    /* A plant is passed as cell_cx(tcol), an unprojected logical centre.
     * A foe is a live screen-space zombie anchor, including its foot offset.
     * Convert each exactly once before projecting the impact and damage. */
    int col = hit_plants ? grid_col_of_x(focus_x) : terrain_zombie_col(z->row,focus_x);
    if (col < 0) col = 0;
    if (col >= COLS) col = COLS - 1;
    float cx = terrain_cell_cx(z->row,col);
    /* v136：锁定的敌对僵尸可能与 target 植物不在同一格。僵尸侧判定同时
     * 看两个格中心，取更近的那个，避免「砸了植物格却漏掉 foe」。 */
    int fcol = -1;
    float fcx = 0.0f;
    if (foe) {
        fcol = terrain_zombie_col(foe->row,foe->x);
        if (fcol < 0) fcol = 0;
        if (fcol >= COLS) fcol = COLS - 1;
        fcx = terrain_cell_cx(foe->row,fcol);
    }
    int hits = zombie_smash_hit_count(z, hurt);
    battle_zombie_melee_smash_impact(w, cx, z->row);
    /* v198：巨人砸击把落点附近的完整带刺残留物打碎成破损瓜皮。
     * 车类走 v156 的边走边碾分支，不进这里；只有 physique>=HUGE 的
     * 巨型僵尸才打碎。残留物不是植物，不能靠索敌触发，只能在这里挂钩。 */
    {
        const TowerDefenseZombieDef *zd = zdef(z);
        if (zd->physique >= TD_ZP_HUGE && !td_zombie_is_vehicle(zd))
            battle_world_spikerind_smash(w, cx, z->row);
    }

    if (hit_plants && !z->hypno && z->row >= 0 && z->row < ROWS) {
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            Plant *q = &w->plants[z->row][col][sl];
            if (!q->used || q->floating || sl == TD_SLOT_AIR) continue;
            /* 巨人 coll=41 命中 mask=8 的地刺王；普通啃食目标判定写死
             * coll=1，会把地刺挡在门外，砸击必须用自己的 coll。 */
            if (!battle_zombie_melee_plant_target_for(z, q->type)) continue;
            /* ---- v289：砸到「上膛土豆雷」= 踩进接触框，就地引爆 ----------
             * 原版 Plant.cpp:2346 Squish()：被砸/被碾的土豆雷只要不是
             * NOTREADY，就走 DoSpecial() 引爆，而不是 mSquished 压扁。
             * 移植版的接触引爆在植物侧每帧扫（plant_try_explosion），但巨人
             * 按 v91 的前向索敌停在**右侧一格**挥锤，锤子落在本格、人却不
             * 在本格，单格接触框永远等不到它 —— 不显式触发就会变成「巨人
             * 反复砸一株无敌土豆雷」的死锁。
             * 做法：把 explode_timer 置一个极小正值，下一帧植物侧走「引信
             * 归零 -> trigger=1」分支，完整复用 explode_settle() 的爆炸音 /
             * 特效 / 阳光 / 自毁，不另写一份结算。土豆雷的 pb_explode_fuse()
             * 恒 0，正常流程里 explode_timer 一直是 0，这个哨兵值不会与真实
             * 引信撞车，也天然防重入（只在 <= 0 时置一次）。
             * 爆炸窗口只有单格、打不到停在右侧一格的砸击者，这里按同一份
             * ex.hurt 补一发；若它本来就在窗口内（贴脸砸）则不重复结算。 */
            if (battle_plants_magnet_mine_explode(w, ctx->effects->plants, q, z->row, col)) {
                if (z->dying) return;
                continue;
            }
            if (pb_is_potato_mine(q->type) && q->armed && !q->exploding) {
                if (q->explode_timer <= 0.0f) {
                    PbExplode ex;
                    if (pb_explode(q->type, &ex)) {
                        q->explode_timer = 0.0001f;
                        if (!battle_zombie_in_grid_window(z->row, col,
                                (int)ex.rangeY, (int)ex.rangeX, z))
                            ctx->effects->plants->damage_zombie(z, ex.hurt);
                    }
                }
                continue;   /* 免伤：这一锤不结算到植物身上 */
            }
            /* 其余免伤目标（引爆演出/引信中的灰烬、起跳倭瓜）：能被砸、
             * 但不掉血也不压扁，等各自的演出走完自己结算。 */
            if (ctx->plant_immune(q)) continue;
            /* v110：宿主已把这层壳登记成 shield 时跳过壳体本身，
             * 否则一锤会先打宿主（护盾吃掉）再打壳（再吃一次），
             * 等于南瓜头被砸两遍。 */
            if (sl == TD_SLOT_SURROUND) {
                int shielded_by_host = 0;
                for (int hs = 0; hs < TD_SLOT_COUNT; ++hs) {
                    Plant *h = &w->plants[z->row][col][hs];
                    if (h->used && h != q && h->shield == q->type) {
                        shielded_by_host = 1;
                        break;
                    }
                }
                if (shielded_by_host) continue;
            }
            float limit = pb_smash_hurt(q->type);
            if (limit == 0.0f) continue;   /* invincibleSmash / smashHurt=0：免砸 */
            float pdmg;
            if (limit < 0.0f) {
                pdmg = 100000.0f;         /* 默认：一锤必杀 */
            } else {
                pdmg = limit * (float)hits;
                if (z->weaken_t > 0.0f) pdmg *= 0.5f;   /* BuffSquid 攻速减半 */
            }
            /* v302：受击反冲。原版 SmashHurtApply 之外，尖刺类会把这一锤
             * 的伤害按段反射回去（单段上限 1000）。名单从「只认雷果子」
             * 扩到雷果子 + 原始钢刺果，pb_is_impact_thorn() 统一维护。 */
            int spike_reflect = pb_is_impact_thorn(q->type);
            plant_apply_damage(w, q, pdmg, PLANT_HURT_SMASH, ctx->effects->plants);
            if (spike_reflect && hurt > 0.0f) {
                float per_hit = hurt / (float)hits;
                ctx->effects->plants->damage_zombie(z,
                    (per_hit < 1000.0f ? per_hit : 1000.0f) * hits);
            }
        }
        /* 压扁残影：谁被砸扁由 plant_destroy() 记账（宿主 + 被连带摘掉的壳），
         * 这里统一推成视觉再把暂存清空 —— 壳也有自己的一张饼了。
         * v313：画面参数在记账那一刻已经抓进 hk->snap（那时 Plant 还活着），
         * 这里只负责入池，不再拼 cell_cx / S(70) 这类「按格重算」的锚点。 */
        for (int i = 0; i < w->smash_husk_n; ++i) {
            SmashHusk *hk = &w->smash_husks[i];
            battle_squash_submit(w, hk->type, hk->row, &hk->snap);
        }
    }
    w->smash_husk_n = 0;
    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        Zombie *t = &w->zombies[k];
        if (!t->used || t == z || t->dying || t->air) continue;
        if (!zombie_are_hostile(z, t) || t->row != z->row) continue;
        float dz = fabsf(t->x - cx);
        if (fcol >= 0) {
            float dz2 = fabsf(t->x - fcx);
            if (dz2 < dz) dz = dz2;
        }
        /* v157：锁定目标的**真实坐标**才是这一锤的落点，不能只信钳制后的
         * 格中心。cx 来自目标列夹到 [0,COLS) 后的地形格心；被魅惑的巨人
         * （camp=PLANT）朝右走，迎面打的是 camp=ZOMBIE 的普通僵尸，它们
         * 一出生就在草坪右缘外（spawnColStart=10），col 统统被夹成最后一列，
         * cx 于是钉在最右格。目标离这个假落点约一整格 S(CELL_W)
         * ≈72px，命中阈值只有 S(CELL_W*0.6)≈43px —— 每锤都砸空，表现就是
         * 「巨人播了 Smash、敌方僵尸却一点血不掉」。普通巨人朝左砸草坪内的
         * 植物时 cx 与植物中心重合，所以这个洞只在异阵营互殴时暴露。
         * 补上 foe->x 这个锚点后，被锁定的那一只 dz=0 必中；同格其它敌对
         * 僵尸仍按原有格中心口径结算，整格范围没有被放大。 */
        if (foe) {
            float dz3 = fabsf(t->x - foe->x);
            if (dz3 < dz) dz = dz3;
        }
        if (dz > S(CELL_W * 0.6f)) continue;
        if (zombie_underground_hidden(t) || zombie_bungi_hidden(t)) continue;
        /* 僵尸侧没有 100000 特例：SmashHurtApply 对非植物用 num =
         * config.smashAttack，所以仍按事件帧累计的 hurt 结算。
         * v112：砸击致死的僵尸**不压扁**——压扁演出只属于植物。
         * 被魅惑的巨人砸普通僵尸 = 纯伤害 + 常规死亡动画；
         * 之前这里给致死的僵尸置 squashed，把「对植物的砸击演出」
         * 错误地套到了僵尸身上。 */
        ctx->effects->plants->damage_zombie(t, hurt);
    }
}

/* 啃咬一只敌对僵尸：普通僵尸咬友军、被魅惑的友军反击共用这一个入口。
 * 与啃植物完全同一套攻击计时和音效规则，只是伤害落在僵尸身上。 */
void battle_zombie_melee_bite_foe(const BattleZombieMeleeContext *ctx, Zombie *z, Zombie *foe, float dt) {
    float hurt = zombie_attack_damage(z, dt);
    if (hurt <= 0.0f) return;
    if (battle_zombie_melee_smash_damage(z) > 0.0f) {
        /* 砸击音跟着 Smash 事件帧响一下，不再每帧往音效队列里灌。 */
        audio_sfx_play("GargantuarThump");
        zombie_smash_resolve(ctx, z, hurt, foe->x, foe, 0);
        return;
    }
    (void)battle_zombie_melee_eat_sfx(z);   /* 咬僵尸不需要咬合拍语义，只借音效 */
    /* 常规啃食致死走正常死亡动画，不压扁（压扁只属于砸击）。 */
    ctx->effects->plants->damage_zombie(foe, hurt);
    /* v129 Vampire：对友军僵尸的啃食同样走地图吸血。 */
    if (hurt > 0.0f && ctx->world->map_lifesteal > 0.0f) {
        z->hp += hurt * ctx->world->map_lifesteal;
        if (z->hp > z->max_hp) z->hp = z->max_hp;
    }
}

static float zombie_attack_damage(Zombie *z, float dt) {
                /* 本帧造成的伤害：
                 *   有独立攻击动画的砸击型（巨人 Smash）= 打在**动画事件帧**上；
                 *   其它砸击型（车类/袋鼠）= 周期轮询，到间隔结算一次；
                 *   啃食型 = dps * dt 连续掉血。
                 *
                 * 巨人为什么要按动画事件：原作 AttackEntered 把动画切成
                 * "Smash" 且 loop=true，AnimeEvent("smash") 在第 21 帧回调
                 * GargantuarSmashComponent.SmashAttack()。33 帧 @12fps = 每
                 * 2.75s 砸一下。之前移植成固定 1.5s 轮询，比原作快近一倍，
                 * 而且完全没有攻击动画。 */
                float hurt = 0.0f;
                float smash_dmg = battle_zombie_melee_smash_damage(z);
                int has_atk = (smash_dmg > 0.0f) && zombie_sprite_has_attack(z->type);
                if (has_atk) {
                    z->attacking = 1;
                    int nf = 0, ev = -1;
                    float afps = 12.0f;
                    if (zombie_sprite_anim_ev(z->type, ZS_ATTACK, 0, &nf, &afps, &ev)
                        && nf > 0) {
                        uint64_t native_hits=0;
                        double native_duration=0.0;
                        if(zombie_sprite_native_events(z->type,ZS_ATTACK,0,z->atk_t,
                            (double)z->atk_t+dt,!z->atk_started,"smash",
                            &native_hits,&native_duration)) {
                            z->atk_started=1;
                            z->atk_t=(float)fmod((double)z->atk_t+dt,native_duration);
                            hurt = smash_dmg * (float)native_hits;
                            return z->weaken_t > 0.0f ? hurt * 0.5f : hurt;
                        }
                        float dur = (float)nf / afps;      /* 一遍动画时长 */
                        if (dur < 0.05f) dur = 0.05f;
                        /* Consume all smash events crossed by this step, including
                         * loop boundaries. Keep only the bounded drawing phase. */
                        const AnimClip *meta = zombie_sprite_clip(z->type, ZS_ATTACK, 0);
                        AnimClip attack = *meta;
                        attack.loop = 1; /* preserve existing sustained attack policy */
                        int has_smash = 0;
                        for (size_t i = 0; i < attack.event_count; ++i)
                            if (!strcmp(attack.events[i].command, "smash")) has_smash = 1;
                        AnimEvent fallback;
                        if (!has_smash) {
                            /* Legacy fallback only; do not turn unrelated source
                             * commands into damage callbacks. */
                            if (ev >= 0 && ev < nf) fallback.frame = ev;
                            else { attack.frames = 5; attack.fps = 5.0 / dur; fallback.frame = 3; }
                            fallback.command = "smash"; fallback.argument = NULL;
                            attack.events = &fallback; attack.event_count = 1;
                        }
                        AnimStep step = {&attack, z->atk_t, (double)z->atk_t + dt,
                                         !z->atk_started, 0};
                        uint64_t hits = anim_step_events(&step, "smash", NULL, NULL);
                        z->atk_started = 1;
                        z->atk_t = fmod(step.to, anim_clip_duration(&attack));
                        hurt = smash_dmg * (float)hits;
                    } else {
                        z->attacking = 0;
                        hurt = smash_dmg;              /* 取不到动画参数：即时结算 */
                    }
                } else if (smash_dmg > 0.0f) {
                    z->attacking = 0;
                    z->smash_timer += dt;
                    if (z->smash_timer >= ZOMBIE_SMASH_INTERVAL) {
                        z->smash_timer -= ZOMBIE_SMASH_INTERVAL;
                        hurt = smash_dmg;
                    }
                } else {
                    z->attacking = 0;
                    hurt = zdps(z) * dt;
                }

    /* v74 削弱（章鱼忧郁菇 BuffSquid）：攻速减半 -> 本帧伤害减半。
     * 原作 SetAttackNum(num*2) 把「受击次数」翻倍、timeScale *= 0.5，
     * 对啃食/砸击都是等效的「输出砍半」。 */
    if (z->weaken_t > 0.0f) hurt *= 0.5f;
    if (z->morph_done && !strcmp(zdef(z)->name, "ZombieMagicYeti")) hurt *= 2.0f;

    return hurt;
}
float battle_zombie_melee_eat_anim_speed(const Zombie *z) {
    const char *name = zdef(z)->name;
    /* v135：反编译 TowerDefenseZombie.cs:1371 的 AttackProcessing() 每帧
     * 无条件 `sprite.timeScale = timeScale * 2.0`；唯一 override 是
     * TowerDefenseZombieFootball.cs:40 的 *3.0。所有植物僵尸
     * （ZombieNormalPeaShooter / Wallnut / Firenut ...，各有独立贴图目录）
     * 都继承这个基类，同样是 2 倍速。
     *
     * 旧实现用名字白名单只放行 4 个 ZombieNormal* + 撑杆，其余一律回落
     * 1.0，于是整批植物僵尸的啃食动画比原作慢一倍（40 帧 @12fps 要
     * 3.33s 才走完一遍，原作 1.67s）。用户报的「进食速度特别慢」即此。
     * 默认改成 2.0；读报暴走仍按 3.0（与走路倍速一致）。 */
    if (!strcmp(name, "ZombieFootball")) return 3.0f;
    if (z->morph_done && !strcmp(name, "ZombieMagicYeti")) return 4.0f;
    if (z->paper_angry) return 3.0f;
    return 2.0f;
}
/* T14：植物接触攻击单独收口。与上层“实体是否继续本帧”分开：
 * 返回 1 表示矿工触雷、被大蒜驱赶、巨人被弹走或魅惑等独占本帧；
 * 返回 0 表示普通啃食/砸击已结算，但仍须由上层处理 push/入屋。
 * 函数保留原始回调顺序，不能把伤害和咬合动画事件交换。 */
int battle_zombie_melee_bite_plant(const BattleZombieMeleeContext *ctx, Zombie *z,
                             Plant *target, int tcol, Zombie *foe, float dt) {
    /* 土豆雷矿工（v64）：上膛完成（mine_t 递减到 0）接触植物即单格 1800 自爆 + 自毁。
     * 原作 PotatoComponent.ChargeProcessing：CanAttackOnContact() -> Explode() -> Destroy()。 */
    /* mine_t 语义（见 battle_internal.h）：
     *   -1.0f  = 尚在地下（出土动画/钻地中），绝不可触发自爆；
     *   > 0    = 出土后上膛倒计时，每帧递减，期间接触植物也不炸；
     *   <= 0   = 已上膛，接触植物即炸。
     * 浮点递减会越过 0 变成小负值，故用 `!= -1.0f` 排除地下哨兵、
     * 用 `<= 0.0f` 包容越过 0 的负值——不能用 `>= 0.0f`（永不可达）。 */
    if ((z->zbh & TD_ZBF_MINE) && z->mine_t <= 0.0f && z->mine_t != -1.0f) {
        z->mine_t = -1.0f;   /* 标记已炸（同时充当地下哨兵），防重入 */
        plant_apply_damage(ctx->world, target, 1800.0f,
                           PLANT_HURT_BITE, ctx->effects->plants);
        z->used = 0;         /* destroyAfterExplode：炸完自毁 */
        return 1;
    }
    /* v157：这株若在啃后要触发魅惑，接触帧就跳过「接触即反应」，
     * 维持旧顺序里魅惑优先于同格蒜盆驱赶的优先级。
     * v173（用户 2026-11-10）：但魅惑大蒜同时挂 HYPNO + GARLIC，
     * 换行（garlic_trigger）只存在于 zombie_try_plant_reaction() 里。
     * 旧版用 hypno_pending 把整条分支跳过，结果「僵尸被魅惑却不换行」。
     * 因此对「本身既是魅惑株又是驱赶株」放行；该函数内部 hypno_on_bite
     * 已把 0.8s 魅惑一并结掉，返回 1 即独占本帧，不会再走到下面的
     * 啃后魅惑分支。若它返回 0（演出冷却中 / 单行图无合法目标行），
     * 则回落常规啃食，下面 zombie_try_hypno_reaction 仍照常魅惑。
     * 纯魅惑菇（非驱赶株）保持 v157 的优先级不变。 */
    int hypno_pending = (!target->asleep && pb_is_hypno(target->type)) ? 1 : 0;
    int garlic_on_self = !target->asleep && pb_is_garlic_repeller(target->type);
    if ((!hypno_pending || garlic_on_self) &&
        ctx->contact_reaction(ctx->reaction_ctx, z, target)) return 1;
    if (!z->eating) { z->anim = 0.0f; z->chomp_phase = 0.0f; }
    /* v175：啃咬寒冰磁力菇的僵尸被反上一层弱冰冻（特型「被啃反伤」）。 */
    if (!z->air && !strcmp(pdef(target->type)->saveName, "PlantMagnetShroomIce")) {
        if (!ZOMBIE_HAS_STRONG_FREEZE(z) && z->weak_freeze < WEAK_FREEZE_SLOW_SEC)
            z->weak_freeze = WEAK_FREEZE_SLOW_SEC;
    }
    z->eating = 1;
    z->anim += dt * battle_zombie_melee_eat_anim_speed(z);
    float hurt = zombie_attack_damage(z, dt);
    /* 音效跟着攻击动画走：砸击型在 Smash 事件帧出闷响，
     * 啃食型在 Eat 的咬合拍出 Chomp 变体（见 zombie_eat_sfx）。
     * v160：顺手留下「本帧是不是咬合拍」，魅惑就用它当触发事件。
     * 砸击型没有 Eat 动画，chomp_now 恒 0 —— 与原作一致：巨人砸碎
     * 魅惑菇只走 Smash，不触发 Eat 回调，不会被魅惑。 */
    int chomp_now = 0;
    if (battle_zombie_melee_smash_damage(z) > 0.0f) {
        if (hurt > 0.0f) audio_sfx_play("GargantuarThump");
    } else {
        chomp_now = battle_zombie_melee_eat_sfx(z);
    }
    /* v88：砸击型（巨人 / 车类）不再只砸当前 target 一个，
     * 而是在动画事件帧上砸整格所有敌对目标 + 压扁残影。 */
    /* v286（维护者 2026-11-14）：QQ弹弹大喷菇面对巨人不是「被一锤砸扁」，
     * 而是把巨人连同它自己一起弹开 —— 每砸一次掉 1/3 血，砸三次才死。
     * 走 plant_apply_damage 而不是直接改 hp，死亡演出 / 亡语走既有通道。
     * v298（维护者 2026-11-15）：可弹开巨人的次数 3 → 2，改成每砸
     * 一次掉 1/2 血，第二次砸完枯死。普通僵尸那边的 4 次上限见
     * battle_plants.c::comp_spring_try() 的 v298 段；两条路径共用
     * 同一条 hp，不各自维护计数器。 */
    if (battle_zombie_melee_smash_damage(z) > 0.0f && hurt > 0.0f &&
        pb_is_spring(target->type)) {
        plant_apply_damage(ctx->world, target, target->max_hp / 2.0f,
                           PLANT_HURT_BITE, ctx->effects->plants);
        z->launch_x0 = z->x;
        z->launch_dx = S(CELL_W * 2.0f);
        z->launch_t  = 2.0f;
        z->spring_cd = 0.5f;
        z->eating = 0;
        z->attacking = 0;
        z->anim = 0.0f;
        return 1;
    }
    if (battle_zombie_melee_smash_damage(z) > 0.0f && hurt > 0.0f)
        zombie_smash_resolve(ctx, z, hurt, cell_cx(tcol), foe, 1);
    else {
        /* AttackDpsExecute calls AttackDeal with each frame's Eat damage.
         * v302：尖刺类被啃时把牙碜回去。名单与反弹数值统一走
         * plant_behavior.c，原先这里只认雷果子、原始钢刺果毫无反冲。 */
        if (hurt > 0.0f && pb_is_impact_thorn(target->type)) {
            float reflected = pb_impact_bite_reflect(target->type, hurt);
            ctx->effects->plants->damage_zombie(z, reflected);
        }
        plant_apply_damage(ctx->world, target, hurt,
                           PLANT_HURT_BITE, ctx->effects->plants);
        if (z->dying) return 1;
        /* v312 水晶蜗牛：每吃一口把它冻住 2 秒。用 chomp_now（咬合拍，
         * 对应原作 AttackDeal("Eat") 事件帧）而不是 hurt>0 —— 啃食伤害
         * 是连续 DPS，按帧判等于接触即冻、蜗牛永远啃不掉。冻结期间
         * zombie_try_frozen() 会清 eating，解冻后重新起啃，因此实际的
         * 啃食节奏是「一口 -> 冻 2 秒 -> 再一口」。
         * 只延长不缩短：已经吃了更长的冰冻（冰菇王 3 秒）保持不变。 */
        if (chomp_now && hurt > 0.0f) {
            float bf = pb_bite_freeze_sec(target->type);
            if (bf > 0.0f && !z->dying && z->freeze < bf) z->freeze = bf;
        }
        /* v303 全息系列：这一口咬完之后，若已满三口就演一次嫌弃并
         * 独占本帧（之后 holo_skip 会让它无视这一株继续走）。 */
        if (chomp_now && pb_is_hologram(target->type) &&
            ctx->holo_grossout(ctx->reaction_ctx, z, target)) return 1;
        /* v129 Vampire.tres：attackDpsLifestealRatio=1.0。
         * 原作 AttackComponent.AttackDpsExecute() 结算 DPS 伤害后
         * ApplyMapAttackDpsLifesteal(parent, num2) 给攻击者回等量血。 */
        if (hurt > 0.0f && ctx->world->map_lifesteal > 0.0f) {
            z->hp += hurt * ctx->world->map_lifesteal;
            if (z->hp > z->max_hp) z->hp = z->max_hp;
        }
    }
    /* v157：魅惑是 AttackDeal("Eat") 回调，必须晚于首次有效啃食。
     * v160：v157 用 `hurt > 0` 当门控是错的 —— 普通僵尸伤害是连续
     * DPS（hurt = zdps(z) * dt），接触首帧就成立，等于没等咬合帧。
     * 现在改由 chomp_now（Eat 动画的咬合拍事件）触发：接触帧为假，
     * 第一下真正合嘴时才为真。减速/冻结会一起推后拍点，不靠墙钟。
     * 这一口可能已把植物啃死，但攻击事件已经发出，魅惑仍照常结算
     * —— plant_destroy() 只置 used=0（type/asleep 不变），reaction
     * 里再调它对空槽会早退，不会二次销毁。触发即独占本帧，与旧实现
     * return 0 的口径一致。 */
    if (hypno_pending && chomp_now && hurt > 0.0f && !z->hypno &&
        ctx->hypno_reaction(ctx->reaction_ctx, z, target)) return 1;
    return 0;
}

