/* Boss-specific zombie FSM and effects, moved out of battle_zombies.c.
 * Behavioural refactor: original switch order, thresholds and callbacks stay.
 * Keep the Classic/Dave and Edgar II branches in this module, not the general
 * zombie contact/animation pipeline. */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "battle_zombie_boss.h"
#include "battle_internal.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_plant_life.h"
#include "boss_classic.h"
#include "boss_projectile_policy.h"
#include "audio_sfx.h"
#include "orig/td_zombie.h"

/* ---- v172 僵王博士（ZombieBoss*）演出时序，对齐原作常量 ----
 *   BOSS_IDLE_SEC     原作 IdleDuration = 10.0（每 10 秒 roll 一次技能）
 *   BOSS_FLIGHT_SEC   原作 FlightDuration = 0.75（飞过去 / 飞回来各 0.75s）
 *   BOSS_SMASH_SEC    砸地前摇（原作 Smash clip 播到 smash 事件帧，约 0.4s）
 *   BOSS_SKILL_SEC    Fire/Pulse/Summon 的一次性前摇（原作单次 clip 时长）
 *   PULSE_SLOW_SEC    脉冲减速持续（原作 AttackSpeedDown.time = 15.0） */
#define BOSS_IDLE_SEC    10.0f
#define BOSS_FLIGHT_SEC  0.75f
#define BOSS_SMASH_SEC   0.4f
#define BOSS_SKILL_SEC   0.5f
#define PULSE_SLOW_SEC   15.0f


/* ---- v172：僵王博士（ZombieBoss / ZombieBossDave / ZombieBossEdgarII）----
 * 原作 TowerDefenseZombieBossEdgarII 是 10 秒节奏的 Boss 状态机，完全不吃
 * 啃食 / 索敌 / 跳跳那套通用路径。移植版此前把它当普通僵尸：血厚、无攻击
 * 组件，于是「站着不动、什么都不做」。这里按原作补一个最小闭环的演出状态机：
 *   Entering  从右缘走进来，走到最右列（home）停下
 *   Idle      站桩 10 秒，期间每 3~6 秒随机换一行（上下飘移）
 *   每 10 秒 roll 一次技能（Smash / Fire / Pulse / Summon，同技能最多连发 2 次）
 *   FlyToSmash 飞到砸车目标格上方（0.75s Lerp）-> Smash
 *   Smash      砸地，2×3 范围植物即死（复用巨人砸击的冲击环 + 压扁残影）
 *   FlyHome    飞回原位（Walk2 -> Idle）
 * 素材层只有 Idle + Death 两图，缺 Walk/Smash/Fire/Summon/Electronic 整套 clip，
 * 这里一律用 Idle 顶替，动作靠「位置插值 + 现有特效 + 音效」表现。
 * Boss 无攻击组件（原作 attackComponent.alive=false），永不啃植物、不触发推车。 */
int battle_zombie_boss_is_boss(const Zombie *z) {
    const char *n = zdef(z)->name;
    return !strcmp(n, "ZombieBoss") || !strcmp(n, "ZombieBossDave") ||
           !strcmp(n, "ZombieBossEdgarII");
}

/* 一次砸车结算：对 (smash_row, smash_col) 左向 2 列、上下 1 行的矩形内
 * 所有非漂浮、可被啃的目标植物各扣一次致命伤害（原作 SmashHurt 10000000），
 * 并留压扁残影 + 冲击环 + 音效。复用巨人砸击的 zombie_smash_impact()。 */
static void boss_resolve_smash(const BattleZombieBossContext *ctx, Zombie *z) {
    Game *w = ctx->world;
    int cr = z->boss_smash_row, cc = z->boss_smash_col;
    audio_sfx_play("GargantuarThump");
    ctx->smash_impact(w, terrain_cell_cx(cr, cc), cr);
    for (int r = cr - 1; r <= cr + 1; ++r) {
        if (r < 0 || r >= ROWS) continue;
        for (int c = cc; c >= cc - 2 && c >= 0; --c) {
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                Plant *q = &w->plants[r][c][sl];
                if (!q->used || q->floating || sl == TD_SLOT_AIR) continue;
                if (!ctx->plant_target(q->type)) continue;
                plant_apply_damage(w, q, 10000000.0f, PLANT_HURT_SMASH, ctx->effects->plants);
            }
        }
    }
}

/* 一次火球结算：原作 ResolveFireball 发射 ZombieBossEdgarIIFireball 弹，
 * 范围一整行即死。移植版没有该弹种数据，直接对本行所有目标植物结算
 * 致命伤害（PLANT_HURT_BULLET），并叠一团火焰冲击视觉。 */
static void boss_resolve_fireball(const BattleZombieBossContext *ctx, Zombie *z) {
    Game *w = ctx->world;
    if (!strcmp(zdef(z)->name,"ZombieBossEdgarII")) {
        int ptype=ctx->projectile_index("FirePea");
        if (!ptype) return;
        for (int i=0;i<BULLET_COUNT;++i) {
            Bullet *b=&w->bullets[i];
            if (b->used) continue;
            memset(b,0,sizeof(*b));
            b->used=1; b->camp=BULLET_CAMP_ZOMBIE; b->dir=-1;
            b->row=z->row; b->ptype=ptype; b->dmg=2000.0f;
            b->x=z->x+S(BOSS_HEAD_ATTACK_SHIFT_W + BOSS_HEAD_ATTACK_MOUTH_W);
            b->y=terrain_shot_y_x(w,z->row,z->x);
            b->ox=b->x; b->oy=b->y; b->speed=S(300.0f);
            b->hit_radius=S(40.0f); b->boss_edgar_fireball=1;
            audio_sfx_play("ReverseExplosion");
            return;
        }
        return;
    }
    audio_sfx_play("ReverseExplosion");
    /* 火焰冲击视觉：kind 10 是火焰爆（battle_render.c draw_impacts）。 */
    for (int i = 0; i < IMPACT_POOL_MAX; ++i)
        if (!w->impacts[i].kind) {
            w->impacts[i] = (ImpactVisual){ z->x, terrain_shot_y_x(w,z->row,z->x), 0.0f, 10, 0.5f };
            break;
        }
    for (int c = 0; c < COLS; ++c) {
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            Plant *q = &w->plants[z->row][c][sl];
            if (!q->used || q->floating || sl == TD_SLOT_AIR) continue;
            if (!ctx->plant_target(q->type)) continue;
            plant_apply_damage(w, q, 10000000.0f, PLANT_HURT_BULLET, ctx->effects->plants);
        }
    }
}

/* 一次脉冲结算：原作 ResolvePulse 给全场植物挂 AttackSpeedDown（攻速减半
 * 15 秒，BowlingBase 除外）。移植版用 Plant.attack_slow_t 表达，火力计时
 * 在 battle_plants.c 按 plant_fire_rate_mult() 折半推进。 */
static void boss_resolve_pulse(const BattleZombieBossContext *ctx, Zombie *z) {
    Game *w = ctx->world;
    audio_sfx_play("2XSpeedDown");
    for (int r = 0; r < ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                Plant *q = &w->plants[r][c][sl];
                if (!q->used || q->floating) continue;
                q->attack_slow_t = PULSE_SLOW_SEC;
            }
}

/* 一次召唤结算：原作 ResolveSummon 从 16 只巨人池随机挑一种，在每一行
 * 最右列各召 1 只。这里复用同一套巨人池（与 td_zombie.h 实际存在的名字
 * 对齐），每行最右列刷一只。 */
static void boss_resolve_summon(const BattleZombieBossContext *ctx, Zombie *z) {
    static const char *const GIANT_POOL[] = {
        "ZombieGargantuar", "ZombieGargantuarRedEyes", "ZombieGargantuarGloompult",
        "ZombieGargantuarPresentBox", "ZombieGargantuarWallnutZ", "ZombieSkeletuar",
        "ZombieGargantuarBucket", "ZombieGargantuarHelmet", "ZombieGargantuarScreendoor",
        "ZombieGargantuarShield", "ZombieGargantuarBlackHelmet",
        "ZombieGargantuarSpecialHelmet", "ZombieFootballGargantuar",
        "ZombieGargantuarZamboni", "ZombieGargantuarDiamond", "ZombieDiscoGargantuar"
    };
    const int N = (int)(sizeof(GIANT_POOL) / sizeof(GIANT_POOL[0]));
    audio_sfx_play("DirtRise");
    for (int r = 0; r < ROWS; ++r) {
        if (!line_ok(ctx->level, r)) continue;
        int gi = (int)(ctx->effects->plants->rnd() % (unsigned)N);
        int bt = ztype_by_name(GIANT_POOL[gi]);
        if (bt <= 0) continue;
        /* 最右列（col = COLS-1）中心，略往右一点从边缘进场。 */
        ctx->effects->plants->spawn_zombie(bt, r, cell_cx(COLS - 1) + S(CELL_W));
    }
}

/* 每 10 秒 roll 一次技能。原作 StartNextSkill：同技能连发 >=2 次时强制换，
 * 否则在 {Smash, Fire, Pulse, Summon} 里按权重（Smash/Fire/Pulse 各 1、
 * Summon 补余）随机。这里简化为等权随机 + 防连发 2 次。 */
static void boss_start_next_skill(const BattleZombieBossContext *ctx, Zombie *z) {
    int skill;
    if (!strcmp(zdef(z)->name, "ZombieBossEdgarII")) {
        /* 原版权重 5/12/8/15；连续两次后排除上一项。 */
        static const int weights[4] = {5,12,8,15};
        int exclude = z->boss_repeat >= 2 ? z->boss_last_skill : -1;
        int sum = 40 - (exclude >= 0 && exclude < 4 ? weights[exclude] : 0);
        int roll = (int)(ctx->effects->plants->rnd() % (unsigned)sum);
        for (skill=0; skill<4; ++skill) {
            if (skill==exclude) continue;
            if (roll < weights[skill]) break;
            roll -= weights[skill];
        }
        if (skill>3) skill=3;
        z->boss_repeat = skill == z->boss_last_skill ? z->boss_repeat + 1 : 1;
    } else {
        skill = (int)(ctx->effects->plants->rnd() % 4u);
        if (skill == z->boss_last_skill) {
            if (++z->boss_repeat >= 2) skill = (skill + 1) & 3;
        } else z->boss_repeat = 0;
    }
    z->boss_last_skill = skill;
    z->boss_effect_done = 0;
    switch (skill) {
    case 0: /* Smash：飞到随机目标格上方（列在 [min(4,COLS), COLS-1]，行随机）
             * 原作 StartSmashFlight：num=min(4,mapCols)，_smashGrid.X=RandRange(num,mapCols)
             * （1-based），即最右 6 列里随机挑一格砸。 */
        {
            int lo = 3;                 /* 0-based 列 3 = 原作 1-based 列 4 */
            if (COLS - 1 < lo) lo = COLS - 1;
            int cc = lo + (int)(ctx->effects->plants->rnd() % (unsigned)(COLS - lo));
            int cr = (int)(ctx->effects->plants->rnd() % (unsigned)ROWS);
            z->boss_smash_col = cc;
            z->boss_smash_row = cr;
            z->boss_fx = z->x; z->boss_fy = z->row;
            z->boss_tx = terrain_cell_cx(cr, cc); z->boss_ty = (float)cr;
            z->boss_action = 2; /* FlyToSmash */
            z->boss_t = 0.0f;
        }
        break;
    case 1: z->boss_action = 5; z->boss_t = 0.0f; break; /* Fire */
    case 2: z->boss_action = 6; z->boss_t = 0.0f; break; /* Pulse */
    case 3: z->boss_action = 7; z->boss_t = 0.0f; break; /* Summon */
    }
}

static void boss_classic_start(Zombie *z,int action) {
    z->boss_action=action;
    z->boss_t=0.0f;
    z->boss_effect_done=0;
}

static void boss_classic_spawn(const BattleZombieBossContext *ctx, Zombie *z) {
    static const char *const normal[]={"ZombieNormal","ZombieNormalCone","ZombieNormalBucket"};
    static const char *const pool[]={"ZombieNormalScreendoor","ZombiePolevaulter","ZombieSleeper",
        "ZombieFootball","ZombieJackbox","ZombiePogo","ZombieLadder","ZombieGargantuar",
        "ZombieZamboni","ZombieCatapult"};
    const char *name;
    if (!z->boss_classic_stage && z->boss_classic_spawn_round<3)
        name=normal[z->boss_classic_spawn_round];
    else name=pool[ctx->effects->plants->rnd()%(sizeof(pool)/sizeof(pool[0]))];
    int type=ztype_by_name(name);
    if(type>0) ctx->effects->plants->spawn_zombie(type,z->boss_smash_row,
                                                  cell_cx(COLS-1));
}

static void boss_classic_spawn_ball(const BattleZombieBossContext *ctx,Zombie *z) {
    int ptype=ctx->projectile_index("FirePea");
    if(!ptype)return;
    for(int i=0;i<BULLET_COUNT;++i){
        Bullet *b=&ctx->world->bullets[i];
        if(b->used)continue;
        memset(b,0,sizeof(*b));
        b->used=1;b->camp=BULLET_CAMP_ZOMBIE;b->dir=-1;b->ptype=ptype;
        b->row=z->boss_smash_row;b->dmg=1800.0f;
        b->x=z->x+S(BOSS_HEAD_ATTACK_SHIFT_W + BOSS_HEAD_ATTACK_MOUTH_W);
        b->y=terrain_shot_y_x(ctx->world,b->row,b->x);
        b->ox=b->x;b->oy=b->y;
        /* v379：火球/冰球滚动速度降低 70%（110 -> 33 世界单位/秒）。 */
        b->speed=S(33.0f);b->hit_radius=S(36.0f);
        b->boss_classic_ball=z->boss_classic_ball_fire?BOSS_BALL_FIRE:BOSS_BALL_ICE;
        return;
    }
}

static void boss_dave_missile(const BattleZombieBossContext *ctx,Zombie *z) {
    int rows[GRID_MAX_ROWS*GRID_MAX_COLS],cols[GRID_MAX_ROWS*GRID_MAX_COLS],count=0;
    for(int r=0;r<ROWS;++r)for(int c=0;c<COLS;++c){
        for(int sl=0;sl<TD_SLOT_COUNT;++sl){
            Plant *p=&ctx->world->plants[r][c][sl];
            if(p->used && ctx->plant_target(p->type)){rows[count]=r;cols[count++]=c;break;}
        }
    }
    int r=z->row,c=COLS/2;
    if(count){int k=(int)(ctx->effects->plants->rnd()%(unsigned)count);r=rows[k];c=cols[k];}
    int ptype=ctx->projectile_index("FirePea");
    if(!ptype)return;
    for(int i=0;i<BULLET_COUNT;++i){
        Bullet *b=&ctx->world->bullets[i];if(b->used)continue;
        memset(b,0,sizeof(*b));b->used=1;b->camp=BULLET_CAMP_ZOMBIE;
        b->ptype=ptype;b->boss_dave_missile=1;b->dmg=1800.0f;
        b->row=r;b->target_row=r;b->target_x=terrain_cell_cx(r,c);
        b->target_y=terrain_cell_shot_y(ctx->world,r,c);
        b->x=z->x+S(BOSS_HEAD_ATTACK_SHIFT_W + BOSS_HEAD_ATTACK_MOUTH_W);
        b->y=terrain_shot_y_x(ctx->world,z->row,z->x)-S(100.0f);
        b->vx=(b->target_x-b->x)/1.2f;b->vy=-S(450.0f);
        b->boss_missile_gravity=2.0f*(b->target_y-b->y-b->vy*1.2f)/(1.2f*1.2f);
        return;
    }
}

static void boss_dave_doom(const BattleZombieBossContext *ctx) {
    audio_sfx_play("DoomShroom");
    for(int r=0;r<ROWS;++r)for(int c=0;c<COLS;++c)for(int sl=0;sl<TD_SLOT_COUNT;++sl){
        Plant *p=&ctx->world->plants[r][c][sl];
        if(p->used && ctx->plant_target(p->type))
            plant_apply_damage(ctx->world,p,1800.0f,PLANT_HURT_BULLET,ctx->effects->plants);
    }
}

/* 原版僵王固定在场地右侧：进场、分批投放、探头攻击，再按受损阶段
 * 穿插踩踏/蹦极/砸车；与埃德加二世的飞行状态机分开。 */
static int zombie_try_classic_boss(const BattleZombieBossContext *ctx,Zombie *z,float dt) {
    const char *name=zdef(z)->name;
    if(strcmp(name,"ZombieBoss") && strcmp(name,"ZombieBossDave"))return 0;
    if(!z->boss_classic) {
        z->boss_classic=1; z->boss_classic_spawn_left=5; z->boss_classic_spawn_batches=2;
        z->boss_classic_next=BOSS_CLASSIC_SPAWN;
        z->boss_home_col=COLS-1; z->x=cell_cx(COLS-1); z->row=ROWS/2;
        boss_classic_start(z,BOSS_CLASSIC_ENTER);
    }
    z->anim+=dt; z->boss_t+=dt;
    z->eating=0; z->attacking=0;
    float fraction=z->max_hp>0.0f ? z->hp/z->max_hp : 0.0f;
    z->boss_classic_stage=fraction<=0.1f?3:fraction<=0.5f?2:fraction<=0.8f?1:0;
    switch(z->boss_action) {
    case BOSS_CLASSIC_ENTER:
        if(z->boss_t>=40.0f/12.0f){boss_classic_start(z,BOSS_CLASSIC_IDLE);z->boss_idle_t=0;}
        break;
    case BOSS_CLASSIC_IDLE: {
        float wait=z->boss_classic_stage>=2?4.0f:z->boss_classic_stage==1?4.5f:5.0f;
        if(z->boss_t>=wait) {
            int next=z->boss_classic_next;
            if(next==BOSS_CLASSIC_SPAWN) z->boss_smash_row=(int)(ctx->effects->plants->rnd()%(unsigned)ROWS);
            if(next==BOSS_CLASSIC_STOMP) z->boss_classic_stomp=(int)(ctx->effects->plants->rnd()%4u);
            boss_classic_start(z,next);
        }
        break;
    }
    case BOSS_CLASSIC_SPAWN:
        if(!z->boss_effect_done && z->boss_t>=10.0f/12.0f){boss_classic_spawn(ctx,z);z->boss_effect_done=1;}
        if(z->boss_t>=22.0f/12.0f){
            if(--z->boss_classic_spawn_left<=0){
                z->boss_classic_spawn_round++;
                if(--z->boss_classic_spawn_batches>0){z->boss_classic_spawn_left=5;z->boss_classic_next=BOSS_CLASSIC_SPAWN;}
                else z->boss_classic_next=BOSS_CLASSIC_HEAD_ENTER;
            }
            boss_classic_start(z,BOSS_CLASSIC_IDLE);
        }
        break;
    case BOSS_CLASSIC_HEAD_ENTER:
        if(z->boss_t>=57.0f/12.0f){z->boss_classic_head_attacked=0;boss_classic_start(z,BOSS_CLASSIC_HEAD_IDLE);}
        break;
    case BOSS_CLASSIC_HEAD_IDLE:
        if(z->boss_t >= (z->boss_classic_head_attacked ? BOSS_HEAD_POST_SPIT_SEC : 10.0f)){
            int dave=!strcmp(name,"ZombieBossDave");
            unsigned choice=dave ? ctx->effects->plants->rnd() %
                (unsigned)(2+(z->boss_classic_stage>=1)+(z->boss_classic_stage>=2)) : 0;
            if(z->boss_classic_head_attacked) boss_classic_start(z,BOSS_CLASSIC_HEAD_EXIT);
            else if(dave && z->boss_classic_stage>=1 && (!(z->boss_classic_showcases&1) || choice==2)) {
                z->boss_classic_showcases|=1;boss_classic_start(z,BOSS_CLASSIC_DAVE_MISSILE);
            } else if(dave && z->boss_classic_stage>=2 && (!(z->boss_classic_showcases&2) || choice==3)) {
                z->boss_classic_showcases|=2;z->shield_hp=10000.0f;z->boss_classic_doom_t=0.0f;
                boss_classic_start(z,BOSS_CLASSIC_DAVE_DOOM_START);
            } else {z->boss_smash_row=(int)(ctx->effects->plants->rnd()%(unsigned)ROWS);
                  z->boss_classic_ball_fire=(int)(ctx->effects->plants->rnd()%2u);
                  boss_classic_start(z,BOSS_CLASSIC_HEAD_ATTACK);}
        }
        break;
    case BOSS_CLASSIC_HEAD_ATTACK:
        if(!z->boss_effect_done && z->boss_t>=23.0f/12.0f){
            boss_classic_spawn_ball(ctx,z);z->boss_effect_done=1;
        }
        /* headAttack 事件让原版动画暂停一秒，再继续到末帧。 */
        if(z->boss_t>=40.0f/12.0f+1.0f){z->boss_classic_head_attacked=1;boss_classic_start(z,BOSS_CLASSIC_HEAD_IDLE);}
        break;
    case BOSS_CLASSIC_HEAD_EXIT:
        if(z->boss_t>=BOSS_HEAD_EXIT_SEC){
            z->boss_classic_spawn_left=5;z->boss_classic_spawn_batches=1;
            z->boss_classic_next=z->boss_classic_stage>=2?BOSS_CLASSIC_STOMP:BOSS_CLASSIC_SPAWN;
            boss_classic_start(z,BOSS_CLASSIC_IDLE);
        }
        break;
    case BOSS_CLASSIC_STOMP:
        if(!z->boss_effect_done && z->boss_t>=17.0f/12.0f){
            z->boss_smash_row=(z->boss_classic_stomp*ROWS)/4;
            z->boss_smash_col=COLS-1;boss_resolve_smash(ctx,z);z->boss_effect_done=1;
        }
        if(z->boss_t>=(z->boss_classic_stomp<2?31.0f:29.0f)/12.0f){
            z->boss_classic_next=(ctx->effects->plants->rnd()%4u)?BOSS_CLASSIC_BUNGEE_ENTER:BOSS_CLASSIC_RV;
            boss_classic_start(z,BOSS_CLASSIC_IDLE);
        }
        break;
    case BOSS_CLASSIC_BUNGEE_ENTER:
        if(!z->boss_effect_done && z->boss_t>=8.0f/12.0f){
            int bt=ztype_by_name("ZombieBungi");
            if(bt>0)for(int r=0;r<ROWS && r<4;++r)ctx->effects->plants->spawn_zombie(bt,r,cell_cx(COLS/2));
            z->boss_effect_done=1;
        }
        if(z->boss_t>=25.0f/12.0f)boss_classic_start(z,BOSS_CLASSIC_BUNGEE_WAIT);
        break;
    case BOSS_CLASSIC_BUNGEE_WAIT: {
        int active=0;
        for(int i=0;i<ZOMBIE_COUNT;++i){Zombie *b=&ctx->world->zombies[i];
            if(b->used && !b->dying && (b->zbh&TD_ZBF_BUNGEE)){active=1;break;}}
        if(!active)boss_classic_start(z,BOSS_CLASSIC_BUNGEE_EXIT);
        break;
    }
    case BOSS_CLASSIC_BUNGEE_EXIT:
        if(z->boss_t>=19.0f/12.0f){z->boss_classic_next=BOSS_CLASSIC_SPAWN;boss_classic_start(z,BOSS_CLASSIC_IDLE);}
        break;
    case BOSS_CLASSIC_RV:
        if(!z->boss_effect_done && z->boss_t>=25.0f/12.0f){
            z->boss_smash_row=ROWS>1?ROWS-2:0;z->boss_smash_col=COLS/2;
            boss_resolve_smash(ctx,z);z->boss_effect_done=1;
        }
        if(z->boss_t>=39.0f/12.0f){z->boss_classic_next=BOSS_CLASSIC_SPAWN;boss_classic_start(z,BOSS_CLASSIC_IDLE);}
        break;
    case BOSS_CLASSIC_DAVE_MISSILE: {
        static const int event_frame[4]={26,30,34,38};
        for(int i=0;i<4;++i)if(!(z->boss_effect_done&(1<<i)) && z->boss_t>=event_frame[i]/12.0f){
            boss_dave_missile(ctx,z);z->boss_effect_done|=1<<i;
        }
        if(z->boss_t>=50.0f/12.0f){z->boss_classic_head_attacked=1;boss_classic_start(z,BOSS_CLASSIC_HEAD_IDLE);}
        break;
    }
    case BOSS_CLASSIC_DAVE_DOOM_START:
        z->boss_classic_doom_t+=dt;
        if(z->boss_t>=22.0f/12.0f)boss_classic_start(z,BOSS_CLASSIC_DAVE_DOOM_IDLE);
        break;
    case BOSS_CLASSIC_DAVE_DOOM_IDLE:
        z->boss_classic_doom_t+=dt;
        if(z->boss_classic_doom_t>=20.0f){z->shield_hp=0;boss_classic_start(z,BOSS_CLASSIC_DAVE_DOOM_END);}
        break;
    case BOSS_CLASSIC_DAVE_DOOM_END:
        if(!z->boss_effect_done && z->boss_t>=11.0f/12.0f){boss_dave_doom(ctx);z->boss_effect_done=1;}
        if(z->boss_t>=15.0f/12.0f){z->boss_classic_head_attacked=1;boss_classic_start(z,BOSS_CLASSIC_HEAD_IDLE);}
        break;
    case BOSS_CLASSIC_DAVE_DOOM_CANCEL:
        if(z->boss_t>=15.0f/12.0f){z->boss_classic_head_attacked=1;boss_classic_start(z,BOSS_CLASSIC_HEAD_IDLE);}
        break;
    default: z->boss_classic_next=BOSS_CLASSIC_SPAWN;boss_classic_start(z,BOSS_CLASSIC_IDLE);break;
    }
    return 1;
}

/* Boss 状态机主入口。返回 1 表示本帧已被 Boss 独占（其余通用分支跳过）。 */
int battle_zombie_boss_try(const BattleZombieBossContext *ctx, Zombie *z, float dt) {
    if (!battle_zombie_boss_is_boss(z)) return 0;
    if (zombie_try_classic_boss(ctx,z,dt)) return 1;
    /* 首次进入：定 home 列（原作 ResolveHomeGridPosition clamp(9,1,mapCols)，
     * 即最右列），并进入 Entering。 */
    if (!z->boss_home_col) {
        z->boss_home_col = COLS - 1;
        z->boss_action = 0; /* Entering */
        z->boss_t = 0.0f;
        z->boss_idle_t = 0.0f;
        z->boss_wait_t = ctx->effects->plants->rndf(3.0f, 6.0f);
        z->boss_repeat = 0;
    }

    /* 所有非死亡 Boss 状态都用 Idle 顶替播放（素材无 Walk/Smash 等 clip），
     * 这里统一推进动画时间轴，让 Boss 全程有「呼吸/摇摆」的姿态。 */
    z->anim += dt;

    switch (z->boss_action) {
    case 0: { /* Entering：从右缘走到 home 列停下 */
        float home_x = cell_cx(z->boss_home_col);
        if (z->x > home_x) {
            z->x -= S(zdef(z)->speed) * dt;   /* Boss speed 12，慢慢踱进去 */
        } else {
            z->x = home_x;
            z->boss_action = 1; /* Idle */
            z->boss_idle_t = 0.0f;
        }
        z->eating = 0; z->attacking = 0;
        return 1;
    }
    case 1: { /* Idle：站桩，每 10 秒 roll 技能；期间随机换行 */
        z->boss_idle_t += dt;
        /* 换行飘移：原作 StartIdleRowMove 每 3~6 秒上下随机飘一行。 */
        z->boss_wait_t -= dt;
        if (z->boss_wait_t <= 0.0f) {
            if (ROWS > 1) {
                int nr = z->row;
                int t = 0;
                do { nr = (int)(ctx->effects->plants->rnd() % (unsigned)ROWS); }
                while (nr == z->row && ++t < 8);
                if (line_ok(ctx->level, nr)) z->row = nr;
            }
            z->boss_wait_t = ctx->effects->plants->rndf(3.0f, 6.0f);
        }
        if (z->boss_idle_t >= BOSS_IDLE_SEC) {
            z->boss_idle_t = 0.0f;
            boss_start_next_skill(ctx, z);
            if (z->boss_action == 1) z->boss_idle_t = 0.0f; /* 极端 case 兜底 */
        }
        z->eating = 0; z->attacking = 0;
        return 1;
    }
    case 2: { /* FlyToSmash：0.75s Lerp 到目标格上方 */
        z->boss_t += dt;
        float k = z->boss_t / BOSS_FLIGHT_SEC;
        if (k > 1.0f) k = 1.0f;
        z->x = z->boss_fx + (z->boss_tx - z->boss_fx) * k;
        z->row = (int)z->boss_fy;   /* 行保持，落地只砸目标行 */
        if (z->boss_t >= BOSS_FLIGHT_SEC) {
            z->x = z->boss_tx;
            if (!strcmp(zdef(z)->name,"ZombieBossEdgarII")) z->row = z->boss_smash_row;
            z->boss_action = 3; /* Smash */
            z->boss_t = 0.0f;
        }
        z->eating = 0; z->attacking = 0;
        return 1;
    }
    case 3: { /* Smash：0.4s 砸地前摇，到点结算并飞回 */
        z->boss_t += dt;
        int edgar = !strcmp(zdef(z)->name, "ZombieBossEdgarII");
        float event_t = edgar ? 28.0f/12.0f : BOSS_SMASH_SEC;
        float end_t = edgar ? 67.0f/12.0f : BOSS_SMASH_SEC;
        if (!z->boss_effect_done && z->boss_t >= event_t) {
            boss_resolve_smash(ctx, z);
            z->boss_effect_done = 1;
        }
        if (z->boss_t >= end_t) {
            /* FlyHome：飞回 home 列 */
            z->boss_fx = z->x; z->boss_fy = (float)z->row;
            z->boss_tx = cell_cx(z->boss_home_col); z->boss_ty = (float)z->row;
            z->boss_action = 4;
            z->boss_t = 0.0f;
        }
        z->eating = 0; z->attacking = 0;
        return 1;
    }
    case 4: { /* FlyHome：0.75s Lerp 回 home，落回 Idle */
        z->boss_t += dt;
        float k = z->boss_t / BOSS_FLIGHT_SEC;
        if (k > 1.0f) k = 1.0f;
        z->x = z->boss_fx + (z->boss_tx - z->boss_fx) * k;
        if (z->boss_t >= BOSS_FLIGHT_SEC) {
            z->x = z->boss_tx;
            z->boss_action = 1; /* Idle */
            z->boss_idle_t = 0.0f;
        }
        z->eating = 0; z->attacking = 0;
        return 1;
    }
    case 5: { /* Fire：0.5s 前摇，到点结算火球，回 Idle */
        z->boss_t += dt;
        int edgar = !strcmp(zdef(z)->name, "ZombieBossEdgarII");
        if (!z->boss_effect_done && z->boss_t >= (edgar ? 31.0f/12.0f : BOSS_SKILL_SEC)) {
            boss_resolve_fireball(ctx, z);
            z->boss_effect_done = 1;
        }
        if (z->boss_t >= (edgar ? 67.0f/12.0f : BOSS_SKILL_SEC)) {
            z->boss_action = 1; z->boss_idle_t = 0.0f;
        }
        z->eating = 0; z->attacking = 0;
        return 1;
    }
    case 6: { /* Pulse：0.5s 前摇，到点结算脉冲，回 Idle */
        z->boss_t += dt;
        int edgar = !strcmp(zdef(z)->name, "ZombieBossEdgarII");
        if (!z->boss_effect_done && z->boss_t >= (edgar ? 13.0f/12.0f : BOSS_SKILL_SEC)) {
            boss_resolve_pulse(ctx, z);
            z->boss_effect_done = 1;
        }
        if (z->boss_t >= (edgar ? 45.0f/12.0f : BOSS_SKILL_SEC)) {
            z->boss_action = 1; z->boss_idle_t = 0.0f;
        }
        z->eating = 0; z->attacking = 0;
        return 1;
    }
    case 7: { /* Summon：0.5s 前摇，到点结算召唤，回 Idle */
        z->boss_t += dt;
        int edgar = !strcmp(zdef(z)->name, "ZombieBossEdgarII");
        if (!z->boss_effect_done && z->boss_t >= (edgar ? 11.0f/12.0f : BOSS_SKILL_SEC)) {
            boss_resolve_summon(ctx, z);
            z->boss_effect_done = 1;
        }
        if (z->boss_t >= (edgar ? 45.0f/12.0f : BOSS_SKILL_SEC)) {
            z->boss_action = 1; z->boss_idle_t = 0.0f;
        }
        z->eating = 0; z->attacking = 0;
        return 1;
    }
    }
    return 1;
}

