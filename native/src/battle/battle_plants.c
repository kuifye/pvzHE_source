#include "boss_projectile_policy.h"
#include "plant_sprite.h"
#include "battle_night_rules.h"
#include "gameplay/plant_element.h"
#include "battle_achievements.h"
#include "achievements.h"
#include "app.h"          /* app_level_is_minigame()：保龄球成就只在小游戏关判定 */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "battle_internal.h"
#include "boss_classic.h"
#include "battle_hit_flash.h"   /* 受击闪亮每帧递减 */
#include "audio_sfx.h"
#include "battle_geometry.h"
#include "battle_rebound.h"
#include "battle_cold_aura.h"
#include "portal_route.h"          /* v162b：索敌射线按传送门分段 */
#include "plant_anchor_catalog.h"  /* v161 根茎锚点 + 出膛点合成表 */
#include "battle_mount_lift.h"    /* v228 底座挂载抬高：出膛点与立绘共用判定 */
#include "battle_entities.h"
#include "battle_projectiles.h"
#include "plant_behavior.h"
#include "zombie_sprite.h"
#include "orig/td_zombie.h"
#include "battle_plants.h"
#include "battle_zombies.h"   /* v222：大蒜大嘴花咬完把目标赶到相邻行 */
#include "battle_world.h"
#include "shop_rules.h"       /* v215：解锁天空阳光时判断商店「自动收集阳光」开关 */
#include "gameplay/plant_sources.h"   /* v386：坚果模仿者变身池的冒险/挑战渠道过滤 */
#include "battle_plant_life.h"
#include "battle_plant_magnet.h"
#include "battle_plant_replacement.h"
#include "battle_plant_summon.h"
#include "battle_plant_hypnopatch.h"
#include "battle_plant_kelp.h"
#include "battle_plant_grave.h"
#include "battle_plant_blower.h"
#include "battle_plant_auras.h"
#include "battle_plant_lantern.h"
#include "battle_plant_spring.h"
#include "battle_plant_mote_pool.h"
#include "battle_plant_mote_behavior.h"
#include "battle_plant_effect_rng.h"
#include "battle_plant_death_events.h"
#include "battle_actions.h"   /* v125：亡语原地接替复用 battle_actions_preplant */
#include "battle_loot.h"      /* v201：墓碑吞噬掉落 / 埋雷者留土豆雷 */
#include "battle_fog.h"       /* v204：骄阳睡莲 3x3 驱雾 / 三叶草整片吹散 */
#include "battle_map.h"
#include "battle_night_light.h"
#include "battle_highland_cold.h"
#include "../gameplay/puff_cluster.h"  /* v246：小喷菇丛 60 秒退化 */

#include "battle_common.h"
#include "battle_frost.h"   /* v371 章鱼忧郁菇：2dps DOT */
#include "battle_catapult_rows.h"
#include "zombie_pogo.h"

/* v338：战斗判定用的植物像素中心 —— 与渲染 plant_visual_pose() 同源。
 *
 *   渲染 px = grid_plant_cx(c,span) + plant_base_visual_x(...) + S(terrain_dx_cell(r,c))
 *   判定 px = grid_plant_cx(c,span)                                + S(terrain_dx_cell(r,c))
 *
 * 差的只有 plant_base_visual_x：那是「贴图内容对齐格子」的美术微调，
 * 属于画面，不属于碰撞箱。除此之外两者逐值相等。
 *
 * 为什么不能直接用 terrain_cell_cx(r,c)：它只包了单格格心 cell_cx(col)，
 * 多格植物（加农炮 / 热狗射手 span=2）会少算半格 = S(CELL_W*0.5)。
 * 为什么不能直接用 cell_cx(c)：戴夫后院高台那 3x5 格是独立网格，
 * terrain_dx_cell 非 0 时判定圆会偏 41~50 屏幕像素，超过 0.625 格半径。
 *
 * 纯逻辑列号 / 列差判定（zombie_col、abs(zc-c)）**不要**用它 —— 那是网格语义。
 */
static inline float plant_hit_cx(int row, int col, int span) {
    return grid_plant_cx(col, span) + S(terrain_dx_cell(row, col));
}

typedef struct {
    Game *world;
    const BattlePlantEffects *effects;
    Plant *vampire_rider;
    int rider_row, rider_col, rider_slot;
    CatapultRows *lob_rows;
} BattlePlantsContext;

static void vampire_tag_shot(BattlePlantsContext *ctx, Bullet *b) {
    if (!ctx->vampire_rider) return;
    /* Motes and attack projectiles share the existing owner handle fields. */
    b->mote_row = ctx->rider_row;
    b->mote_col = ctx->rider_col;
    b->mote_owner_slot = ctx->rider_slot;
    b->mote_owner_identity = battle_plant_mote_ensure_identity(ctx->world, ctx->vampire_rider);
}

static void plant_deal_damage(BattlePlantsContext *ctx, Zombie *z, float damage,
                              void (*apply)(Zombie *, float)) {
    Plant *rider = ctx->vampire_rider;
    if (!rider) { apply(z, damage); return; }
    float before = z->hp + z->shield_hp;
    apply(z, damage);
    if (!rider->used) return;
    float loss = before - fmaxf(z->hp, 0.0f) - z->shield_hp;
    if (loss > 0.0f) rider->hp = fminf(rider->max_hp, rider->hp + VAMPIRE_POT_HEAL_RATIO * loss);
}

/* ---- v191：大喷菇家族共用喷雾特效（纯视觉，不触碰伤害/范围/弹道）----
 * 原作大喷菇系在 Attack() 里都会 Restart 同一个 _fireParticles；移植里对应
 * ImpactVisual kind=11 的 8 团错峰雾（绘制见 battle_render.c）。此前只有
 * PBOV_FUME 两株会生成，增压大喷菇还被 !ml.stress_cross 排除，冰瓜大喷菇、
 * 大海菇等杂交株完全没有喷雾。这里按精确 saveName 名单复用同一段雾：
 *   - 近战 / 范围攻击：plant_update_melee() 每次 ready 时调用
 *   - 投射攻击（冰瓜大喷菇同时带 melee 与 shooter）：plant_update_shooting()
 *     每轮开火时调用
 * 同格已有 kind=11 时只重启 age（等价于原作 Restart），不新增池位，
 * 因此两条路径同时命中也不会叠加雾团或撑爆 IMPACT_POOL_MAX。
 * 注意：只做视觉。ml.fume 的穿盾 / forward 线段 / 樱桃 buff 等玩法位一律不改。
 *
 * v194：QQ弹弹大喷菇（PlantSpringFumeShroom）已移出名单。
 * 用户 2026-11-10 反馈：这株是「弹飞踩上来的僵尸」的弹簧菇，本体并不喷
 * 任何东西，v191 把它并按名字复用大喷菇那段雾之后，表现成了「一直在
 * 喷大喷菇的攻击特效」。只关视觉：弹射判定 / 50~100 伤害 / 2 格位移
 * 全部不动 —— 也就是从本名单里摘掉名字，没有改任何玩法分支。
 * （同族的冰冰凉凉大喷菇仍保留：它确实是喷冰雾的大喷菇系，用户只要
 *   求关掉 QQ弹弹这一株。） */
static const char *const k_fume_family_names[] = {
    "PlantFumeShroom",                 /* 大喷菇（原版） */
    "PlantFumeShroomC",                /* 樱桃大喷菇 */
    "PlantWinterMelonShroom",          /* 冰瓜大喷菇（冰西瓜版本） */
    "PlantStressShroom",               /* 增压大喷菇 */
    "PlantFumeSeaShroom",              /* 大海菇 */
    "PlantFumeShroomMagic",            /* 魔法大喷菇（C# 里有 PlayFume） */
    "PlantSpringFumeShroomIceCold",    /* 冰冰凉凉大喷菇 */
    /* v296（维护者 2026-11-15）：「辣椒大炮菇加上大喷菇的同款特效」。
     * 这株本来就同时挂 TD_AF_MELEE|MELEE_AREA 与 TD_AF_SHOOT（2 秒一轮
     * 近战 AOE + 一发炮弹），只是没有喷雾 —— 两条攻击路径都走
     * is_fume_family_puff()，所以只加名字，不加任何玩法位。 */
    "PlantPowShroom",                  /* 辣椒大炮菇 */
    NULL
};
static int is_fume_family_puff(const char *name) {
    if (!name) return 0;
    for (int i = 0; k_fume_family_names[i]; i++)
        if (!strcmp(name, k_fume_family_names[i])) return 1;
    return 0;
}
/* ---- v193：大喷菇雾气的攻击位置 / 时长 / 射程 --------------------------
 * 用户 2026-11-10 反馈：① 攻击距离只剩一格；② 全家族喷雾位置要整体
 * 向右上移动 (34,27) 像素；③ 特效 1 秒后消失（时长参考原版 PVZ）。
 * 1) 攻击位置：雾团锚点从「格中心 / cell_shot_y」整体右移 34px、
 *    上移 27px（屏幕像素），即菌盖喷口。名单内的株都走
 *    fume_family_puff()，改这一处各攻击路径同时生效
 *    （v194 起名单 7 株：QQ弹弹大喷菇已摘出）。
 * 2) 时长：原版 PVZ-XPLAT Resources/particles/FumeCloud.xml
 *    <SystemDuration>100</SystemDuration>，游戏逻辑 100Hz
 *    （SexyAppFramework/SexyAppBase.cpp:291 mSyncRefreshRate=100）
 *    → 100 tick = 1.0 秒；<ParticleDuration>[50 60]</ParticleDuration>
 *    是单颗粒 0.5~0.6 秒。所以整团雾活 1 秒，不再喷满整个
 *    fireInterval(1.5/2.0s)。
 * 3) 射程：原版 Plant.cpp:5266 GetPlantAttackRect(SEED_FUMESHROOM)
 *    = Rect(mX+60, mY, 340, mHeight)。mX 是格左缘、CELL_W=80，
 *    换算到以格中心为原点 = +20 .. +360 世界单位（≈4.25 格）。
 *    杂交版 .tres 的线段 b=(100,0) 只有 1.25 格，就是「只剩一格」；
 *    右端按原版恢复，左端仍留 -30 容差让贴脸啃食的僵尸也吃雾。 */
#define FUME_PUFF_LIFE_SEC   1.0f
#define FUME_PUFF_OFFX_PX    34.0f
#define FUME_PUFF_OFFY_PX   (-27.0f)
#define FUME_REACH_RIGHT_W  360.0f
/* v325 大海菇：逆向 TowerDefensePlantFumeSeaShroom.cs:67
 *   _attackComponent.SetCheckAreaSegmentLengthX(0, GetMapGridSize().X * 6.5f);
 * 格宽 80 × 6.5 = 520 世界单位。大喷菇那条是 * 4.5f = 360，
 * 所以这株本来就比大喷菇远 2 格 —— 不是移植误差，别把它并回 360。 */
#define FUME_REACH_SEA_W    520.0f
/* ---- v195：雾团朝向 --------------------------------------------------
 * 大喷菇本体只会朝右喷，一直是 dir 0；增压大喷菇是十字索敌，四个方向
 * 各成一团（同一 attacking 回合里可以同时有 2~4 团）。
 * 编码按屏幕坐标顺时针：0 右 / 1 下 / 2 左 / 3 上，与 battle_render.c
 * 里 kind 11 的旋转公式一一对应。 */
#define FUME_DIR_RIGHT  0
#define FUME_DIR_DOWN   1
#define FUME_DIR_LEFT   2
#define FUME_DIR_UP     3
/* 喷口锚点：以菌盖中心 (0, FUME_PUFF_OFFY_PX) 为原点，沿喷射方向再推出
 * FUME_PUFF_OFFX_PX 像素。dir 0 时正好等于历史的 (34, -27)，所以大喷菇
 * 家族现有的喷雾位置一分不差；另外三个方向只是同一套几何转过去：
 *   右 (34,-27)  左 (-34,-27)  上 (0,-61)  下 (0,7) */
static void fume_anchor_of_dir(int dir, float *ox, float *oy) {
    float d = FUME_PUFF_OFFX_PX;
    *ox = 0.0f;
    *oy = FUME_PUFF_OFFY_PX;
    switch (dir) {
    case FUME_DIR_DOWN: *oy += d; break;
    case FUME_DIR_LEFT: *ox -= d; break;
    case FUME_DIR_UP:   *oy -= d; break;
    default:            *ox += d; break;   /* FUME_DIR_RIGHT */
    }
}
static void fume_puff_dir(BattlePlantsContext *ctx, int r, int c, float life, int dir) {
    float ox, oy;
    fume_anchor_of_dir(dir, &ox, &oy);
    float x = terrain_cell_cx(r,c) + ox;
    float y = cell_shot_y(r) + oy + S(roof_dy_col(ctx->world,c)+terrain_dy_cell(r,c));
    float seconds = life > 0.0f ? life : FUME_PUFF_LIFE_SEC;
    /* 一次攻击 = 一团持续 1 秒的雾（原版 FumeCloud SystemDuration=100）。
     * 同格再次攻击只重启 age，不新增池位；life 直接写回 1 秒，
     * 避免沿用旧 fireInterval 的长 life 让雾拖到下一次攻击之后。
     * v195：重启键加上 dir —— 增压大喷菇四向的锚点各不相同，本来也不会
     * 撞车，但显式比较 dir 可以防止以后某个方向锚点被调成重合时，
     * 「下」把「右」那团雾吞掉（视觉上就是少喷了一个方向）。 */
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
        ImpactVisual *v = &ctx->world->impacts[i];
        if (v->kind == 11 && v->dir == dir &&
            fabsf(v->x - x) < 1.0f && fabsf(v->y - y) < 1.0f) {
            v->age = 0.0f;
            v->life = seconds;   /* v193：重启时一并重置为 1 秒 */
            return;
        }
    }
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) if (!ctx->world->impacts[i].kind) {
        ctx->world->impacts[i] = (ImpactVisual){x, y, 0.0f, 11, seconds, dir};
        return;
    }
}
/* 历史入口：大喷菇家族的喷雾一律朝右。 */
static void fume_family_puff(BattlePlantsContext *ctx, int r, int c, float life) {
    fume_puff_dir(ctx, r, c, life, FUME_DIR_RIGHT);
}

/* 植物火力计时的推进倍率。
 * 加速（haste，咖啡 buff 攻速 x3）始终是独立倍率；
 * 减速类状态有 v172 僵王脉冲（x0.5）与 v209 冷冻（强 x0.5 / 弱 x0.75）。
 * 减速之间只取最慢的一个，不叠乘；没有减速时返回 haste 倍率。 */
static inline float plant_fire_rate_mult(const Plant *p) {
    float m = (p->haste > 0.0f) ? 3.0f : 1.0f;
    /* v301 魔法树根（MagicRootHaste buff）：被树根托起来的升级植物 ×2 攻速。
     * 原作 TowerDefenseCharacterBuffMagicRootHaste 走 BuffComponent 的
     * GetTimeScaleMultiplier() —— 与咖啡 buff（×3）是两条独立倍率，故相乘。
     * 施加点见 battle_plants_apply_magic_root_haste()。 */
    if (p->root_t > 0.0f) m *= MAGIC_ROOT_HASTE_MULT;
    /* v382 禁忌咖啡豆 BuffTabooBean：character.timeScale *= 5.0（攻速 ×5）。 */
    if (p->taboo_t > 0.0f) m *= PLANT_TABOO_ATTACK_MULT;
    /* v209：减速类状态取「最慢的那一个」，不连乘 —— 否则 v172 脉冲
     * + 强冷冻会叠成 x0.25，超出任一单独状态的口径。haste 仍是独立倍率。 */
    float slow = 1.0f;
    if (p->attack_slow_t > 0.0f) slow = 0.5f;   /* v172 僵王脉冲 */
    if (p->cold_t > 0.0f) {
        if (slow > PLANT_COLD_SLOW_MULT) slow = PLANT_COLD_SLOW_MULT;
    } else if (p->cold_weak_t > 0.0f) {
        if (slow > PLANT_COLD_WEAK_SLOW_MULT) slow = PLANT_COLD_WEAK_SLOW_MULT;
    }
    return m * slow;
}

static int pj_frozen(BattlePlantsContext *ctx, int pj) {
    (void)ctx;
    if (pj <= 0 || pj >= TD_PROJECTILE_COUNT) return 0;
    const char *nm = TD_PROJECTILES[pj].name;
    /* v111：WinterMelon（冰瓜）名字里不含 Snow/Ice，但命中应挂冰冻减速
     * （原作 WinterMelon*.tres 的 hitCharacterEventList = IceSpeedDown）。
     * 漏掉它会让冰瓜投手/冰瓜大喷菇只掉血不减速。 */
    return (strstr(nm, "Snow") || strstr(nm, "Ice") ||
            strstr(nm, "WinterMelon")) ? 1 : 0;
}

static int pj_lob(BattlePlantsContext *ctx, int pj) {
    (void)ctx;
    if (pj <= 0 || pj >= TD_PROJECTILE_COUNT) return 0;
    const char *nm = TD_PROJECTILES[pj].name;
    /* v116：原作 registry 把玉米粒拼作 "Kernal"，旧代码这里写成
     * "Kernel"（拼写不同，永远匹配不到）。本函数当前无调用点，
     * 但留着错的拼写迟早会再咬人，顺手改正。 */
    if (strstr(nm, "Melon") || strstr(nm, "Cabbage") || strstr(nm, "Kernal") ||
        strstr(nm, "Corn") || strstr(nm, "Cob") || strstr(nm, "Butter") ||
        strstr(nm, "Cask") || strstr(nm, "Cupid"))
        return 1;
    return 0;
}

/* v196：按名字取弹种下标（0 = 找不到）。
 * 磁力玉米投手要按分支换弹丸图元（磁吸 -> Magnet / 平射 -> MagnetDisable），
 * 而 pb_proj_index() 是 plant_behavior.c 的 static，battle 侧没有对外接口。 */
static int proj_by_name(const char *name) {
    if (!name) return 0;
    for (int i = 1; i < TD_PROJECTILE_COUNT; ++i)
        if (TD_PROJECTILES[i].name && !strcmp(TD_PROJECTILES[i].name, name)) return i;
    return 0;
}


/* v203：标准投手弹道（所有 trajectory=LOB 的植物共用这一份实现）。
 *
 * 抽出来的原因：磁力玉米投手的「普通投掷」不再自己造一条低平抛曲线，
 * 而是和玉米投手 / 西瓜投手走同一条曲线（维护者 2026-11-10 要求：
 * 「把这个普通投掷的投掷曲线改成和其他标准投掷物一样」），所以把原本
 * 写在 fire_bullet_proj 的 else-if 分支里的这段搬到函数外部，两处调用
 * 同一份实现，避免以后再出现「曲线各自实现、越改越偏」。 */
static void setup_catapult_lob(BattlePlantsContext *ctx, Bullet *b, int r, int c, float lift_px) {
    /* 投手找最远目标的上限：对齐 groundRight（草坪右缘 + 1 列）。
     * 原作 FindCatapultTarget 走 GetCharacterTarget(checkCollision)，
     * 同样受 groundRight 约束 —— 僵尸一出生（第 10 列）即可被投手
     * 锁定并抛射，而不是等它踩进草坪。
     *
     * v162b：投手也要按穿门路径找目标。射线侧已经放行门后另一行的
     * 僵尸，若这里仍只扫本行，就会「开了火却把瓜抛到最右边」。
     * 落点按沿路径的累计飞行距离换算（tx = b->x ± d），因为
     * portal_teleport 会把弹丸 x 瞬移一段，直接取 z->x 会落过头。
     * 没有门时 d == z->x - b->x，与旧行为完全一致。 */
    float tx = GROUND_RIGHT_S + S(60.0f);
    Zombie *catapult_target = NULL;
    int rdir = b->dir >= 0 ? 1 : -1;
    PortalRouteSeg segs[PORTAL_ROUTE_MAX_SEG];
    float bound = rdir > 0 ? tx : W2SX(GRID_X);
    int nseg = portal_route_build(ctx->world, r, b->x, rdir, bound,
                                  cell_shot_y(r), segs,
                                  PORTAL_ROUTE_MAX_SEG);
    float best_d = 1e9f;
    int first;
    const int16_t *next = catapult_row_chain(ctx->lob_rows,ctx->world,r,&first);
    for (int k = first; k >= 0 && k < ZOMBIE_COUNT; k = next ? next[k] : k+1) {
        Zombie *z = &ctx->world->zombies[k];
        if (!ctx->world->portal_count && z->row != r) continue;
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        float d = 0.0f;
        if (!portal_route_locate(segs, nseg, rdir, z->row, z->x, &d)) continue;
        if (d < best_d) {
            best_d = d;
            tx = b->x + (rdir > 0 ? d : -d);
            catapult_target = z;
        }
    }
    /* v228：站在花盆/莲叶上时，整条抛物线（起点 + 落点）一起上移。
     * 必须两点同时抬：vy/T 是按「回到同高所需时间」反解的，只抬起点
     * 会让落点飞过头。索敌射线仍用未抬升的 cell_shot_y(r)。 */
    float start_y = cell_shot_y(r) - lift_px + S(terrain_surface_dy_cell(ctx->world,r,c));
    float ty = cell_shot_y(r) - lift_px + S(terrain_surface_dy_x(ctx->world,r,catapult_target ? catapult_target->x : tx));
    /* ---- 原作投手弹道（Plant::Fire，反编译 Plant.cpp:6205-6226）----
     * 原作按 100Hz 逻辑帧逐帧积分：
     *   mVelZ = aRangeY/120 - 7，mAccZ = 0.115
     * 换算成每秒即初速 700px/s 向上、重力 1150px/s²，顶点 ≈213px。
     * 水平速度用「回到同高所需时间」反解，落点正好落在锁定列。
     * 此前用的是「600 世界单位顶点」（≈544 屏幕像素）这个猜测值，
     * 弹道直接飞出屏幕，就是用户说的「西瓜投手曲线特别高」。 */
    float velocity=S(CATAPULT_LAUNCH_VY), gravity=S(CATAPULT_GRAVITY);
    float discriminant=velocity*velocity-2.0f*gravity*(start_y-ty);
    float T = discriminant>0.0f ? (velocity+sqrtf(discriminant))/gravity : 2.0f*velocity/gravity;
    b->lob = 1;
    b->catapult_physics = 1;
    b->target_row = r;
    b->target_y = ty;
    b->y = start_y;
    b->vx = (tx - b->x) / T;
    b->vy = -S(CATAPULT_LAUNCH_VY);
    if (catapult_target) {
        b->has_target = 1;
        b->target_id = battle_zombie_handle(ctx->world->zombies,
                              (int)(catapult_target - ctx->world->zombies));
    }
}

/* v283：仙人掌族打「高处单位」时的高弹道（屏幕像素）。
 * 维护者口径（2026-11-14）：「仙人掌攻击高处的单位时，那个仙人掌子弹弹道
 * 会抬升 63 像素，并且不会再因为地形变化而导致子弹位置发生改变」；
 * 「骄阳仙人掌的子弹抬升高度可以到 77」。
 *
 * 原来是出膛后由 battle_projectiles.c::highland_wall_hit() 在跨过高台台阶
 * 那一帧把刺整体上抬 S(DAVE_HIGHLAND_RISE)=39px —— 玩家看到的是「刺先贴身
 * 低飞，一过台阶忽然跳高」，这正是要消掉的突兀感。
 * 现在改成：发射瞬间就按 63/77px 抬高，并置 Bullet.terrain_lock，
 * 让这一发直穿台阶、飞行高度恒定。 */
#define CACTUS_HIGHLAND_LIFT      63.0f
#define SUN_CACTUS_HIGHLAND_LIFT  77.0f
/* Shared by the three needles of one IceCactus burst, not persistent state. */
enum { CACTUS_LOW, CACTUS_UP, ICE_CACTUS_DECK };

/* v285：骄阳仙人掌的骄阳尖刺一发最多结算 4 个单位（第一个 + 穿透后面 3 个）。
 * pierce_left 的语义是「还能命中几次」（见 battle_internal.h），
 * 每命中一只减 1，减到 0 销毁；普通仙人掌/双发仙人掌是 3。 */
#define SUNCACTUS_PIERCE_HITS     4
/* v303 全息仙人掌：刺一次最多结算 5 个单位（第一个 + 穿透 4 个），
 * 另有 10% 概率「分裂到上下两路」——把这一发原样复制到相邻两行。 */
#define QXCACTUS_PIERCE_HITS      5
#define QXCACTUS_SPLIT_CHANCE     0.10f

/* 本行前方高台上有没有活僵尸 —— 仙人掌「高弹道」的判据。
 * 与 v281 的索敌口径同源：高台本体 = 第 5~9 列 × 第 1~3 行，左缘取第 5 列
 * 左边界。必须再用 terrain_on_highland_x() 复核一次：只看 x 落没落在高台带里，
 * 会把「同一 x 但在第 4 行之后（不是高台）」的僵尸也算进来。
 * v284：判据从「terrain_dy_x() != 0」改成「站在台面上」——两侧加了坡道
 * 之后，正在爬坡/下坡的僵尸高度也不为 0，但它们还没上台，不该按台面
 * 高度把那 63 像素的高弹道抬起来。 */
static int row_has_highland_zombie(const Game *w, int row) {
    /* Rows 4/5 share the highland x interval but remain low ground.
     * A low firing pose must not inherit the raised shot's 63/77px lift. */
    if (!w || !terrain_is_highland_cell(row,DAVE_HIGHLAND_C0)) return 0;
    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        const Zombie *z = &w->zombies[k];
        if (!z->used || z->hypno || z->dying) continue;
        if (z->row != row) continue;
        if (!terrain_on_highland_x(z->x / WORLD_SCALE + CAM_X)) continue;
        return 1;
    }
    return 0;
}

/* v323：齐射高度不再用文件级变量传递。玉米卷重炮手第 q 发的
 * 额外抛射高度由 ProjectileSpawnSpec 明确保存，其余植物恒为 0。
 * 早退或其他植物插入发射时，不会泄漏上一次发射的高度。 */

/* v314 辅助函数（定义在文件后部的射击组件段，这里前向声明：
 * fire_bullet_proj 在 331 行就要用 cell_has_plant，
 * plant_shot_targets / plant_fire_lane 也要用另外两个）。 */
static int  cell_has_plant(Game *w, int r, int c, const char *name);
static int  row_span_has_target(BattlePlantsContext *ctx, int r, int span, int air_ok);
static void threecactus_blow_line(BattlePlantsContext *ctx, int r);

/* v322: Keep the firing contract in one immutable request. The returned PbShot
 * is captured once, before any RNG or bullet-pool allocation. This preserves
 * projectile mix, special-case ordering, save format and PSV frame behavior.
 * These helpers are deliberately local to battle_plants.c in phase 1: moving
 * gameplay/terrain dependencies between translation units is a separate step. */
typedef struct {
    const TowerDefensePlantRow *plant;
    PbShot shot;
    int row, col, ptype, dir, proj, butter, src_row, raised_cactus;
    float dmg;
    float lob_lift_extra; /* per-shot world units, never shared between plants */
} ProjectileSpawnSpec;

static int projectile_spawn_build_spec(ProjectileSpawnSpec *spec,
        int r, int c, const TowerDefensePlantRow *d, int ptype,
        int dir, int proj, float dmg, int butter, int src_row,
        float lob_lift_extra, int raised_cactus) {
    memset(spec, 0, sizeof(*spec));
    spec->plant = d;
    spec->row = r;
    spec->col = c;
    spec->ptype = ptype;
    spec->dir = dir;
    spec->proj = proj;
    spec->dmg = dmg;
    spec->butter = butter;
    spec->src_row = src_row;
    spec->lob_lift_extra = lob_lift_extra;
    spec->raised_cactus = raised_cactus;
    return pb_shot(ptype, &spec->shot);
}

static Bullet *projectile_spawn_find_slot(BattlePlantsContext *ctx) {
    for (int i = 0; i < BULLET_COUNT; ++i)
        if (!ctx->world->bullets[i].used) return &ctx->world->bullets[i];
    return NULL;
}

/* Shooter-specific projectile mutations. Keep this exact order:
 * fixed shooter flags -> Jalapult RNG -> Sunfire pierce RNG -> IcePopcorn
 * substitution. Changing the order changes the deterministic plant RNG stream.
 * Follow-up policies are applied later by trajectory setup, as before. */
static void projectile_spawn_apply_shooter_overrides(
        BattlePlantsContext *ctx, Bullet *b, const ProjectileSpawnSpec *spec) {
    const int r = spec->row, c = spec->col, ptype = spec->ptype, proj = spec->proj;
    /* v208：两条按发射者标记的命中修正（读法见 battle_internal.h 的
     * Bullet.air_double / sunfire 注释）。
     *   · 阳光南瓜掌：打气球时伤害翻倍（维护者：更容易破坏气球）；
     *   · 骄阳豌豆射手：骄阳火球，命中按「有没有手持盾」分 40 / 20 两档，
     *     无盾那份额外挂 20 点持续烧灼。 */
    {
        const char *shooter = pdef(ptype)->saveName;
        if (shooter && !strcmp(shooter, "PlantPumpkinSun")) b->air_double = 1;
        /* v318（用户 2026-11-17）：「双发仙人掌每发子弹对气球伤害提高
         * 5 点」。按发射者静态置位，命中侧见 battle.c::bullet_hit。 */
        if (shooter && !strcmp(shooter, "PlantReCactus")) b->balloon_bonus = 1;
        /* v399（用户）：普通仙人掌 / 寒冰仙人掌对飞行单位 2 倍伤害。
         * 走 air_double 通道（battle.c::bullet_hit 对空中单位 ×2），
         * 取代 v386 的对空 +10 固定加伤。 */
        if (shooter && (!strcmp(shooter, "PlantCactus") ||
                        !strcmp(shooter, "PlantIceCactus"))) b->air_double = 1;
        if (shooter && !strcmp(shooter, "PlantSunPeashooter")) b->sunfire = 1;
        /* v375 寒冰投射手：每发黄油 40 伤，1 秒纯定身 + 结束后 3 秒强减速。 */
        if (shooter && !strcmp(shooter, "PlantSnowCornpult")) b->snow_butter = 1;
        /* v285：骄阳仙人掌的骄阳尖刺（维护者 2026-11-14：贴图换成新给的
         * 骄阳子弹、伤害 40、穿透 4 个单位、被穿透的单位烧 5 秒 ×10dps、
         * 价格 350、免疫冰冻）。这里只打「换贴图 + 挂灼烧」的标记；
         * 穿透在下面仙人掌穿刺块里配，伤害读表里的 projectileDamage。 */
        if (shooter && !strcmp(shooter, "PlantSunCactus")) b->sunspike = 1;
        /* v313 魅惑菇射手：Cupid 原作 penetrateNum=10000 —— 无限穿透。
         * 刻意**不**置 b->pierce（那会切到 update_pierce 弹道，
         * 而那条弹道走 effects->damage_body，不经过 bullet_hit，
         * 魅惑就挂不上）。只借 pierce_left 让 update_straight 维护
         * hitmask 去重，并在命中后把 b->used 恢复成 1。 */
        if (shooter && !strcmp(shooter, "PlantHypnoShroomShooter")) b->pierce_left = 10000;
        /* v296：辣椒大炮菇的炮弹 —— 命中走 3x3 火焰溅射 + 烧灼，
         * 10% 再炸 100 点（灰烬通道）。见 battle.c::powshroom_after_hit()。 */
        if (shooter && !strcmp(shooter, "PlantPowShroom")) b->pow_blast = 1;
        /* v213：西瓜坚果的西瓜弹画成半尺寸（弹种与西瓜投手共用 Melon，
         * 只能按单发缩，见 battle_internal.h 的 Bullet.half_art）。 */
        if (shooter && !strcmp(shooter, "PlantMelonnut")) b->half_art = 1;
        /* v217：传送猫尾草的弹丸走「飞行 0.18s -> 0.12s 渐隐 ->
         * 在目标附近 2 格内渐现 0.1s -> 命中」。
         * 阶段推进与瞬移在 battle_projectiles.c::tp_exclusive()。
         * v221：tp_zap 另记一笔「命中时抽 10% 把僵尸送回 1.5 格」，
         * 它必须活到命中那一刻，所以与 tp 分开存。 */
        if (shooter && !strcmp(shooter, "PlantCatTailTP")) {
            b->tp = 1;
            b->tp_zap = 1;
            b->tp_alpha = 1.0f;
        }
        /* v215：川菜投手每发独立抽 10%，抽中的这发落地时在落点格
         * 放一次 500 伤的火爆辣椒火焰（见 battle.c::projectile_impact）。
         * v279（维护者 2026-11-14）：「普通攻击都投球，只有触发烧灼的
         * 那一下才出辣椒，会爆炸一下」。所以抽中的这一发在这里**换弹**
         * 成 Jala（辣椒）贴图 —— 平时 pb_shot_mix 恒定给 JalaCabbage，
         * 不再有「球 / 辣椒」随机两种飞行物。换弹只改 b->ptype：
         *   · 两者都不是冰弹，frozen / frozen_weak / butter 无需重算；
         *   · air_hit 按发射者判定（川菜投手 coll=43 带 OFF_GROUND），
         *     与弹种无关，也不用改；
         *   · 伤害沿用这一发已经算好的 dmg（20），辣椒的爆炸伤害在
         *     projectile_impact() 里另结 500，两者不冲突。
         * 玉米卷迫击炮每发都标记「落点格全体结算」。 */
        if (shooter && !strcmp(shooter, "PlantJalapult") &&
            ctx->effects->rndf(0.0f, 1.0f) < JALAPULT_FIRE_CHANCE) {
            int jala = proj_by_name("Jala");
            if (jala > 0) b->ptype = jala;
            b->jala_fire = 1;
        }
        /* v316（用户 2026-12-03）：辣椒小喷菇 —— 「攻击方法和小喷菇一样，
         * 但是有 5% 概率造成 50 点辣椒伤害」。落点火焰整套复用川菜投手那条
         * 通道（battle.c::projectile_impact 的 jala_fire 分支：只烧落点那一格、
         * ImpactVisual kind=14 的火爆辣椒火、ExplodeJalapeno 音效），
         * 只有伤害换成 50 —— 用 b->jala_fire_dmg 单独携带。
         *
         * 刻意**不换弹种**：这株打的是小喷菇的孢子（Puff），把飞行物换成
         * 一颗辣椒会跟外观完全脱节；命中瞬间的那团火就是给玩家的反馈。
         * 抽签位置放在川菜投手之后、sunfire 之前以外的独立分支里，
         * 两边各自消耗一次 rndf —— 与任何既有植物的随机流都不共用，
         * 不会改变别人已经确定的序列。 */
        if (shooter && !strcmp(shooter, "PlantJalaPuffShroom") &&
            ctx->effects->rndf(0.0f, 1.0f) < JALA_PUFF_FIRE_CHANCE) {
            b->jala_fire = 1;
            b->jala_fire_dmg = JALA_PUFF_FIRE_DMG;
        }
        if (shooter && !strcmp(shooter, "PlantCabbageCob"))
            b->land_cell_all = 1;
        /* v214：骄阳子弹 30% 概率穿透一个单位（共命中 2 只）。
         * 只置 pierce_left，**不置 pierce** —— pierce 会把弹丸改走
         * update_pierce 的无限穿刺路径（那是刺雨的），语义不同。
         * update_straight 里 pierce_left 每命中一只减 1，减到 0 才销毁，
         * 所以「穿透 1 个」= pierce_left 2。 */
        if (b->sunfire && ctx->effects->rndf(0.0f, 1.0f) < 0.30f)
            b->pierce_left = 2;
        /* v315 爆米花投手：Popcornpult.cs::PrepareProjectileData(:139) ——
         * 本格种着冰焰南瓜壳（PlantPumpkinFireIce）且这一发抽中的是
         * Popcorn 时，整颗弹换成 IcePopcorn（真实弹种，见 td_plant.h
         * 表尾与 tools/bake_icepopcorn.py）。
         * v314 曾因弹种表缺项只挂 b->frozen、贴图仍是普通爆米花；
         * v315 按原作全量对齐：图元、抛射自转、冰减速、3x3 范围伤
         * 全部跟 IcePopcorn.tres 走（范围伤在 battle_projectiles.c
         * 的 update_lob popcorn 分支，这里只负责换 ptype）。
         * 条件与 C# 完全一致：只判 projectileName=="Popcorn"，
         * 所以 25% 的 Butter 弹不换（但 butter 仍定身、不炸范围）。
         * 换弹后 b->frozen 必须手动置 1 —— pj_frozen() 在发射时按
         * **原**弹种 Popcorn 算过一次，这里不会重算；置位后主目标
         * 与 3x3 内每个溅射拷贝都会各自挂 z->slow。 */
        if (shooter && !strcmp(shooter, "PlantPopcornpult") &&
            proj > 0 && proj < TD_PROJECTILE_COUNT &&
            !strcmp(TD_PROJECTILES[proj].name, "Popcorn") &&
            cell_has_plant(ctx->world, r, c, "PlantPumpkinFireIce")) {
            int ice = proj_by_name("IcePopcorn");
            if (ice > 0) b->ptype = ice;
            b->frozen = 1;
            b->frozen_weak = 0;
        }
    }
}

static void projectile_spawn_init_payload(BattlePlantsContext *ctx, Bullet *b, const ProjectileSpawnSpec *spec) {
    const int r = spec->row, ptype = spec->ptype;
    const int dir = spec->dir, proj = spec->proj, butter = spec->butter;
    const float dmg = spec->dmg;
    memset(b, 0, sizeof(*b));
    vampire_tag_shot(ctx, b);
    b->used = 1;
    b->row = r;
    b->ptype = proj;
    b->dmg = dmg;
    /* v175：弱冰冻植物（海冰菇/寒冰仙人掌/冰冻坚果）的冰弹挂弱冰冻，
     * 其余冰弹仍挂普通冰减速。两者互斥。 */
    int weak = pj_frozen(ctx, proj) && pb_causes_weak_freeze(ptype);
    b->frozen = pj_frozen(ctx, proj) && !weak;
    b->frozen_weak = weak;
    b->butter = butter;
    if (proj > 0 && proj < TD_PROJECTILE_COUNT &&
        strstr(TD_PROJECTILES[proj].name, "Butter")) {
        b->butter = 1;
    }
    b->dir = dir < 0 ? -1 : 1;
    /* 这一发能不能打到空中单位（气球）：
     * 由**发射者**的 collisionFlags 决定（原作 bullet 继承 fireCharacter
     * 的 collisionFlags），带 OFF_GROUND 位的植物（仙人掌 11 / 投手 43 /
     * 香蒲 11 / 忧郁菇 43 …）才打得到。 */
    b->air_hit = pb_shot_can_hit_air(ptype);
    /* v138：猫蒲类的气球第一优先级按发射者判定（不按实际弹种，
     * 加权树换弹后仍算同一株植物）。0 = 普通追踪弹，行为不变。 */
    b->balloon_first = pb_track_balloon_first(ptype);
    /* v158：仙人掌族的对空优先弹。按发射者静态判定（不按实际弹种，
     * 与 balloon_first 同理）；命中侧 update_straight() 每帧重算
     * 「前方还有没有气球」，气球落地后这颗刺会自动恢复打地面。
     * 追踪弹交给 balloon_first；寒冰仙人掌是三行直线刺。 */
    b->air_first = pb_cactus_air_first(ptype) && b->air_hit;
    projectile_spawn_apply_shooter_overrides(ctx, b, spec);
}

static float projectile_spawn_init_muzzle(BattlePlantsContext *ctx, Bullet *b, const ProjectileSpawnSpec *spec) {
    const int r = spec->row, c = spec->col, ptype = spec->ptype, src_row = spec->src_row;
    const PbShot shot = spec->shot;
    /* v79：两格植物（热狗射手左右两头、加农炮）从自己那一半的边缘
     * 出膛，而不是从本体格中心 ±22px —— 否则子弹会从炮身中间冒出来。
     *
     * v161：单格植物改用每株自己的 Marker2D 出膛点（杂交版场景
     * firePosMarkerPaths + followSlot 图层仿射）。
     * V162C：表里的 muzzle_x/y 已是「相对格心」成品值，C 侧不做平移。
     * gen_plant_muzzle.py 按父子链分别换算：AdobeAnimateSlot
     * (followSlotId) 补 sprite.offset；Head(followParentSpriteLayerId)
     * 与纯父链不补。v162 对所有株统一 +offset 会把豌豆射手 (+30,-16)
     * 错算成 (-10,-56)，子弹从格心左侧冒出。
     * y 必须夹取 ±28：
     * cell_shot_y 同时是弹道命中判定的水平基准线（battle.c /
     * battle_projectiles.c 用 |cell_shot_y(row)-b->y| 判行），偏离
     * 超过半格 CELL_H/2=49 会把子弹判到隔壁行。
     * 两格植物走 grid_plant_cx(span) 的另一套居中、向左射的裂荚射手
     * 有独立 HeadLeft，这两类先保留旧口径，避免顺带改坏。 */
    /* v190：本株自己的出膛点相对「行弹道线」的 y 偏移（世界单位）。
     * 多路植物要靠它把上下两发的点对到同一个出膛口——
     * 三线射手的 Marker 在中间那个头（+27.4），旧代码只有本行那发用它，
     * 另两发回落到 cell_shot_y，于是三发一出来就差了约 25 屏幕像素。
     * v227：三线射手的这个 +27.4 本身也偏低，已在下面按名字覆盖成
     * 豌豆射手的高度；三条弹道（本行 + 上下两发的起止点）一起抬高。 */
    float muzzle_dy = 0.0f;
    /* v228：站在花盆 / 莲叶等底座上时，出膛点必须跟着立绘一起上移。
     * 判定与 plant_visual_pose() 共用 battle_mount_lift.h，值来自
     * pb_slot_mount_lift()（当前所有底座统一 24 世界单位）。
     * 只把它折进 muzzle_dy 一次，本行弹与扩散弹的起止点自然全跟随。 */
    const int ice_cactus = !strcmp(spec->plant->saveName, "PlantIceCactus");
    const int plant_row = ice_cactus && src_row >= 0 ? src_row : r;
    const float fire_lift = plant_fire_lift_at(ctx->world, plant_row, c);
#if PLANT_ROOT_ANCHOR_ENABLE
    {
        const char *sname = pdef(ptype)->saveName;
        const PlantAnchor *pa = plant_anchor_of(sname);
        if (pa && pa->has_muzzle && pb_plant_col_span(ptype) == 1 && b->dir > 0) {
            /* v227：三线射手的三条弹道统一改用豌豆射手的出膛高度。
             * 生成表把它的 Marker 定在中间那颗头（muzzle_y = +27.400，
             * 即行弹道线下方 27.4 世界单位），而豌豆射手是 -15.890；
             * v190 又让本行弹与上下两发的 spread 起止点共用同一个
             * muzzle_dy，于是三条线一起比豌豆射手低 43.29 世界单位。
             * plant_anchor_catalog.h 由 tools/gen_plant_anchor.py 生成、
             * 不能手改，这里按名字做运行期覆盖：只换 y，
             * muzzle_x(21.162) 仍用三线自己的；目标值同样查表，
             * 以后重生成表会自动跟随豌豆射手，不会写死一个魔数。 */
            const PlantAnchor *pea =
                (sname && !strcmp(sname, "PlantThreePeater"))
                    ? plant_anchor_of("PlantPeaShooterSingle") : 0;
            float my = (pea && pea->has_muzzle) ? pea->muzzle_y : pa->muzzle_y;
            if (my >  28.0f) my =  28.0f;
            if (my < -28.0f) my = -28.0f;
            muzzle_dy = my;
            b->x = cell_cx(c) + S(pa->muzzle_x);
        } else {
            b->x = grid_plant_muzzle_x(c, pb_plant_col_span(ptype), b->dir);
        }
    }
#else
    b->x = grid_plant_muzzle_x(c, pb_plant_col_span(ptype), b->dir);
#endif
    /* v282：高台格整体右移，出膛点跟着格子走（平地该项恒 0）。 */
    int muzzle_row = (src_row >= 0 && !shot.lob && !shot.track) ? src_row : r;
    b->x += S(terrain_dx_cell(muzzle_row, c));
    /* v228：把底座抬升折进出膛偏移（向上 = 负 y 偏移）。
     * 判行保护：cell_shot_y 同时是命中判定的水平基准线，|总偏移|
     * 必须小于半格 CELL_H/2 = 49，留 2 世界单位余量。无底座时
     * fire_lift = 0，且 muzzle_dy 已被 ±28 夹过，这次夹取不改变
     * 任何既有数值 —— 只有站在底座上时才可能生效。 */
    muzzle_dy -= fire_lift;
    {
        const float lim = CELL_H * 0.5f - 2.0f;
        if (muzzle_dy >  lim) muzzle_dy =  lim;
        if (muzzle_dy < -lim) muzzle_dy = -lim;
    }
    /* v228：b->y 只在这里算一次（原来分散在三个条件编译分支里），
     * 与 spread_y0 / spread_y1 共用同一个 muzzle_dy，不会漂移。 */
    b->y = cell_shot_y(r) + S(muzzle_dy) + S(terrain_surface_dy_cell(ctx->world,r,c));
    /* v86：多路发射的每一颗都从**射手所在行**出膛，目标行 != 射手行
     * 的那两颗再在弹道更新里渐近扩散过去（原版 MOTION_THREEPEATER）。
     * 抛射/追踪弹自带 y 轨迹，不参与扩散；src_row < 0 表示单路植物。
     *
     * v190：起止两点都带上 muzzle_dy。原版是把三颗都放在
     * Plant.cpp LaunchThreepeater 的 mY+25 上，只有 mVelY 不同
     *（±3、每帧 ×0.97，总位移 ≈ 一行）；也就是三颗**同一个点出膛**，
     * 终点也各自相对本行保持同一偏移。旧代码只给本行那发加了
     * muzzle 偏移，上下两发按弹道线出膛 —— 用户看到的就是
     *「中间那一发位置偏了」。 */
    if (src_row >= 0 && src_row != r && !shot.lob && !shot.track) {
        b->spread = 1;
        b->spread_y0 = cell_shot_y(src_row) + S(muzzle_dy) + S(terrain_surface_dy_cell(ctx->world,src_row,c));
        b->spread_y1 = b->spread_y0 + cell_shot_y(r) - cell_shot_y(src_row);
        b->spread_t  = 0.0f;
        b->y = b->spread_y0;
    }
    /* v283：仙人掌族打高台僵尸 —— 出膛就抬到高处，并锁死飞行高度。
     * 口径见文件上方 CACTUS_HIGHLAND_LIFT 注释（63 / 骄阳 77，屏幕像素）。
     * 只在这两种情况下抬：目标踩在高台格上、且自己不在高台格上。
     *   · 自己也在高台：出膛高度本来就跟着格子走，没有台阶可跳，抬了反而偏高；
     *   · 目标在低处：保持原样，不做任何变化。
     * 寒冰仙人掌三路共用一个炮口，不能按目标行逐颗决定是否长高。
     * 普通扩散沿用行基线。高姿态寒冰刺从真实炮口向各路目标展开。 */
    if (spec->raised_cactus == ICE_CACTUS_DECK ||
        (!ice_cactus && pb_cactus_air_first(ptype) && !shot.track &&
         !terrain_is_highland_cell(r, c) && row_has_highland_zombie(ctx->world, r))) {
        const char *cshooter = pdef(ptype)->saveName;
        b->y -= (cshooter && !strcmp(cshooter, "PlantSunCactus"))
                    ? SUN_CACTUS_HIGHLAND_LIFT : CACTUS_HIGHLAND_LIFT;
        b->terrain_lock = 1;
    } else if (spec->raised_cactus) {
        /* Difference between the Idle and raised firing event in the source
         * animation's Marker2D. Keep the platform and pot offsets in b->y. */
        const char *name = spec->plant->saveName;
        float rise = 70.0f;
        if (!strcmp(name, "PlantSunCactus")) rise = 63.36f;
        else if (!strcmp(name, "PlantIceCactus")) rise = 65.94f;
        else if (!strcmp(name, "PlantCactus")) rise = 71.74f;
        b->y -= S(rise);
    }
    /* v286：豌豆向日葵（PlantSunflowerPea，中文名「豌豆向日葵」、初始植物、
     * 发射普通豌豆子弹）的豌豆子弹整体抬高 35 设计像素
     * （维护者 2026-11-14：用户要求「高度上升 35 像素」）。屏幕 y 轴向下为正，
     * 抬高即减 y。该株在 plant_anchor_catalog.h 里 has_muzzle=1、muzzle_y=3.981，
     * 当前出膛点本就在行线下方约 4px；叠加本处 -35 后净偏移 ≈ -31px，仍落在
     * 行判定容差 S(CELL_H)*0.5≈49px 之内，不会误判到相邻行。放在高台抬高之后、
     * oy 记录之前，使 b->oy 同步跟随（terrain follow 仍按地形增量平移，
     * 这一常量偏移始终叠加在其上）。 */
    if (!strcmp(pdef(ptype)->saveName, "PlantSunflowerPea"))
        b->y -= S(35.0f);
    b->fly_z = projectile_launch_z(b->spread ? src_row : r, b->y);
    return fire_lift;
}

static void projectile_spawn_setup_nutpult(BattlePlantsContext *ctx, Bullet *b, const ProjectileSpawnSpec *spec, float fire_lift) {
    const int r = spec->row, c = spec->col;
    b->nutpult = 1;
    b->nutpult_crit = (ctx->effects->rndf(0.0f, 1.0f) < NUTPULT_CRIT_RATE);
    b->nutpult_hits = 0;
    b->nutpult_t = 0.0f;
    b->lob = 0;
    b->catapult_physics = 0;
    b->track = 0;
    b->angle = 0;
    b->spread = 0;
    b->has_target = 0;
    /* 从投手上方一点出膛，给「下坠」留出 75 世界单位落差；
     * target_y 用相对量，后院/屋顶 CELL_H 不同也不改射程。 */
    b->y = cell_shot_y(r) - S(NUTPULT_LAUNCH_DY_W) - S(fire_lift) +
           S(roof_dy_col(ctx->world, c)+terrain_dy_cell(r,c));
    b->ox = b->x;
    b->oy = b->y;
    b->target_y = b->y + S(NUTPULT_DROP_W);
    b->target_row = r;
    b->vx = S(NUTPULT_VX_W) * (float)b->dir;
    if (b->nutpult_crit) b->vx *= NUTPULT_CRIT_SPEED;
    b->vy = S(NUTPULT_VY0_W);
    b->speed = fabsf(b->vx);
    b->hit_radius = S(28.0f);
    b->travel_limit = S(CELL_W * NUTPULT_RANGE_CELLS);
    b->dmg = NUTPULT_BEAN * 4.0f;
}

static Zombie *projectile_spawn_find_magnet_target(BattlePlantsContext *ctx, Bullet *b) {
    Zombie *mag = NULL;
    float mag_d = 1e9f;
    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        Zombie *z = &ctx->world->zombies[k];
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        /* 磁力认铁器；v386 起血量 > 500 的高血量目标也能触发高空磁吸特效。 */
        if (!z->armor && z->hp <= MAG_HEAVY_HP) continue;
        if (abs(z->row - b->row) > 1) continue;   /* 上 / 中 / 下三行 */
        float dx = (z->x - b->x) * (float)b->dir;
        if (dx < -S(CELL_W) * 0.5f) continue;     /* 身后半格内的不算 */
        float dd = fabsf(dx) +
                   fabsf(cell_shot_y(z->row) - cell_shot_y(b->row));
        if (dd < mag_d) { mag_d = dd; mag = z; }
    }
    return mag;
}

static void projectile_spawn_setup_magnet(BattlePlantsContext *ctx, Bullet *b, const ProjectileSpawnSpec *spec, float fire_lift) {
    const int r = spec->row, c = spec->col;
    /* v196 磁力玉米投手（语义与常量见 battle_internal.h）。
     *
     * ① 「受到磁力影响」= 带铁器：z->armor 正是原作 MagnetComponent
     *    认定的「铁桶 / 铁门 / 梯子 / 头盔」那一层，不含纯血量的皮肉。
     * ② v203 起强磁状态检索**上中下三行**（本行 ±1，不限左右列）：
     *    这三行里只要有带铁器的僵尸就一定会攻击 —— 维护者 2026-11-10
     *    「如果附近三行有受到磁力影响的敌人，他都会攻击」。取离植物
     *    最近的那只当目标。
     *    · 找到 -> 高空抛到目标格上空（顶点略过冲），顶点蓄磁后由
     *      弹道模块磁吸冲向它：60 伤；抽中 20% 则改成先把护甲整层
     *      扯走、只打 20 点本体；
     *    · 没找到 -> v203 起不再低平抛：改走 setup_catapult_lob()
     *      的标准投手抛物线（与玉米投手 / 西瓜投手同一条曲线，
     *      同样锁定本行最远目标、同样按 700 / 1150 积分），弹种仍是
     *      它自己的消磁磁铁，20 点伤害。
     * 剥甲抽签放在开火处：弹道模块不持 RNG，结果写进 b->mag_strip，
     * 命中时由 battle.c::bullet_hit 结算（护甲要先扯掉，60 才进本体）。 */
    Zombie *mag = projectile_spawn_find_magnet_target(ctx, b);
    if (mag) {
        /* 分支 A：上中下三行里有受到磁力影响的僵尸 -> 高空抛 + 磁吸 */
        b->mag_lob = 1;
        b->lob = 0;
        b->catapult_physics = 0;
        b->track = 0;
        b->spread = 0;
        b->angle = 0;
        b->has_target = 0;
        b->mag_t = 0.0f;
        b->target_row = mag->row;
        b->target_x = mag->x;
        b->target_y = terrain_shot_y_x(ctx->world,mag->row,mag->x);
        b->hit_radius = S(18.0f);
        int pj = proj_by_name("Magnet");
        if (pj) { b->ptype = pj; b->frozen = pj_frozen(ctx, pj); }
        b->mag_phase = 0;
        b->mag_strip = (ctx->effects->rndf(0.0f, 1.0f) < MAG_STRIP_RATE);
        /* v386：铁器目标沿用 60 砸击 / 20% 剥甲；无铁器但血量 > 500 的
         * 高血量目标同样触发高空磁吸，只造成 40 点伤害、不剥甲。 */
        if (mag->armor) {
            b->dmg = MAG_DMG_STRIKE;
        } else {
            b->mag_strip = 0;
            b->dmg = MAG_DMG_HEAVY;
        }
        b->has_target = 1;
        b->target_id = battle_zombie_handle(ctx->world->zombies,
                            (int)(mag - ctx->world->zombies));
        /* 顶点落在锚点上方再往外 6%：先飞过头，再被磁力拽回来。 */
        float tup = S(MAG_LAUNCH_VY_W) / S(MAG_GRAVITY_W);
        b->vx = (b->target_x - b->x) * 1.06f / tup;
        b->vy = -S(MAG_LAUNCH_VY_W);
        b->travel_limit = 0.0f;
        b->ox = b->x;
        b->oy = b->y;
        b->speed = fabsf(b->vx);
    } else {
        /* 分支 B：普通投掷（v203）—— 3x3 里没有铁器，或者本行没有僵尸。
         * 曲线与标准投手完全一致，只保留本株自己的消磁磁铁图元与 20 伤。 */
        int pj = proj_by_name("MagnetDisable");
        if (pj) { b->ptype = pj; b->frozen = pj_frozen(ctx, pj); }
        b->dmg = MAG_DMG_FLAT;
        setup_catapult_lob(ctx, b, r, c, S(fire_lift + spec->lob_lift_extra));
    }
}

static void projectile_spawn_acquire_track_target(BattlePlantsContext *ctx, Bullet *b, const ProjectileSpawnSpec *spec) {
    const int r = spec->row;
    const PbShot shot = spec->shot;
    /* 追踪弹：全屏搜索目标（跨行！）
     * 原作 FireComponent.cs:1901 -> CheckTrackTarget -> HasTrackTarget，
     * 初始锁定走 TargetSystem.GetProjectileInitialTrackTarget：
     *   - 遍历全场景，取「距离最近」（TARGET_NEAR_METHOD.POSITION，
     *     欧氏距离，不分前后）；
     *   - 过滤 X > edgeZ（edgeZ = mapFeature.confictx->world->edge.Z，即 groundRight
     *     = 草坪右缘 + 1 列），僵尸一出生（第 10 列）即可被锁定。
     * 旧实现只按 |dx| 取「前方最近」+ 手动本行偏好 + 排除身后，
     * 既少了 groundRight 边界，又偏离了原作的欧氏最近语义。 */
    float best = 1e9f;
    int   best_row = r;
    for (int k = 0; k < ZOMBIE_COUNT; k++) {
        Zombie *z = &ctx->world->zombies[k];
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        if (z->x > GROUND_RIGHT_S) continue;   /* 对齐 groundRight 边界 */
        /* 欧氏距离（含 Y），取最近 —— 与 POSITION 方法一致 */
        float dx = z->x - b->x;
        float dy = terrain_shot_y_x(ctx->world,z->row,z->x) - b->y;
        float score = dx * dx + dy * dy;
        if (score < best) {
            best = score;
            best_row = z->row;
            b->target_x = z->x;
            b->target_id = battle_zombie_handle(ctx->world->zombies, k);
        }
    }
    if (best < 1e8f) {
        b->has_target = 1;
        b->target_row = best_row;
        b->target_y = terrain_shot_y_x(ctx->world,best_row,b->target_x);
        /* 朝目标方向发射（不是水平向右） */
        float dx = b->target_x - b->x;
        float dy = b->target_y - b->y;
        float len = sqrtf(dx * dx + dy * dy);
        if (len > 0.001f) {
            b->vx = dx / len * shot.speed;
            b->vy = dy / len * shot.speed;
            b->visual_rotation = atan2f(b->vy, b->vx);
        } else {
            b->vx = shot.speed;
        }
    } else {
        b->vx = shot.speed;
    }
}

static void projectile_spawn_init_trajectory(BattlePlantsContext *ctx, Bullet *b, const ProjectileSpawnSpec *spec, float fire_lift) {
    const int r = spec->row, c = spec->col, ptype = spec->ptype;
    const TowerDefensePlantRow *d = spec->plant;
    const PbShot shot = spec->shot;
    b->speed = shot.speed;
    if (b->tp) { b->vx = b->speed; b->vy = 0.0f; }  /* v217：无目标时也照常往前飞 */
    b->track = shot.track;
    b->hit_radius = shot.hitRadius;
    /* v171：仙人掌 / 双发仙人掌的刺可以穿透 3 只僵尸后消失。
     * v223：打到飞行单位（气球）这一发直接被消耗，不再穿透 ——
     * 由 balloon_stop 标记，判据在 update_straight。 */
    if (d->saveName && (!strcmp(d->saveName, "PlantCactus") ||
                        !strcmp(d->saveName, "PlantReCactus"))) {
        /* 仍走 update_straight（保留护甲结算/命中特效），
         * pierce_left 由 update_straight 在命中后递减。 */
        b->pierce_left = 3;
        b->balloon_stop = 1;
    } else if (d->saveName && !strcmp(d->saveName, "PlantCactusQX")) {
        /* v303：全息仙人掌穿透 5 个单位；打气球与仙人掌同口径，
         * 这一发被气球消耗、不再继续穿。 */
        b->pierce_left = QXCACTUS_PIERCE_HITS;
        b->balloon_stop = 1;
    } else if (d->saveName && !strcmp(d->saveName, "PlantSunCactus")) {
        /* v285：骄阳尖刺穿透 4 个单位。
         * v321（用户 2026-11-17）：「打气球的那一发不会被消耗，反而会对
         * 气球造成 1.5 倍伤害」。两个位一起置，别只留一个：
         *   balloon_stop = 1  保留 v223 的通用口径 —— 打到天使 / 小鬼云 /
         *                     飞行器这类**非气球**的空中单位仍然消耗穿透；
         *   balloon_pass = 1  只给「仍在飞的气球」开例外：扣一次穿透，
         *                     刺继续往后飞（判据在 update_straight）。
         * 1.5 倍在 battle.c::bullet_hit 里按同一判据（空中 + ZombieBalloon*）
         * 结算。普通仙人掌 / 双发 / 全息仙人掌只置 balloon_stop，行为不变。 */
        b->pierce_left = SUNCACTUS_PIERCE_HITS;
        b->balloon_stop = 1;
        b->balloon_pass = 1;
    }
    /* 射程：原作 checkDistance = 地图格宽 * fireLength（世界单位），
     * 这里换算成屏幕像素；cells <= 0 表示不限（fireLength = -1）。 */
    b->ox = b->x;
    b->oy = b->y;
    /* 出膛点的地形高度。现在只剩坚果球用它贴地滚动（nutpult_terrain_follow）：
     * 每帧按「新值 - 这个旧值」平移 y 与 target_y，初值取在出膛点才不会第一帧移位。
     * 平地恒 0；普通弹道不再参与地形跟随（v358 撤销 v284 的飞行弹贴地）。 */
    b->terrain_y = S(terrain_dy_x(r, b->x));
    /* The firing pose belongs to the plant; a route over the deck belongs
     * to one needle. A low volley can have an empty upper lane over a wall. */
    if (b->air_first && d->saveName) {
        const int ice = !strcmp(d->saveName,"PlantIceCactus");
        const int deck = terrain_is_highland_cell(r,DAVE_HIGHLAND_C0);
        const int source = spec->src_row >= 0 ? spec->src_row : r;
        const int arc = ice ? (spec->raised_cactus || terrain_is_highland_cell(source,c) || deck)
                            : (!strcmp(d->saveName,"PlantCactus") &&
                               (deck || (ctx->world->is_roof && spec->raised_cactus)));
        if (arc) {
            if (deck) b->terrain_lock = 1;
            b->air_first = AIR_FIRST_TERRAIN_ARC;
            b->ice_arc_seconds = 0.0f;
            b->spread_t = 0.0f;
        }
    }
    {
        float cells = pb_shot_range(ptype);
        b->travel_limit = (cells > 0.0f) ? S(CELL_W) * cells : 0.0f;
    }

    if (!strcmp(d->saveName, "PlantNutpult")) {
        projectile_spawn_setup_nutpult(ctx, b, spec, fire_lift);
    } else if (!strcmp(d->saveName, "PlantCornpultM")) {
        projectile_spawn_setup_magnet(ctx, b, spec, fire_lift);
    } else if (shot.lob) {
        setup_catapult_lob(ctx, b, r, c, S(fire_lift + spec->lob_lift_extra));
    } else if (shot.track) {
        projectile_spawn_acquire_track_target(ctx, b, spec);
    } else {
        /* Straight projectile: speed and direction are unchanged. */
        b->vx = shot.speed * (float)b->dir;
    }
}

static void projectile_spawn_split_cactus(BattlePlantsContext *ctx, Bullet *b, const ProjectileSpawnSpec *spec) {
    const int r = spec->row;
    const TowerDefensePlantRow *d = spec->plant;
    /* v303 全息仙人掌：10% 概率分裂到上下两路。把这一发（弹种 / 伤害 /
     * 穿透 / 出膛 x）原样复制到相邻行各一发；只改 row / y / 命中表。 */
    if (d->saveName && !strcmp(d->saveName, "PlantCactusQX") &&
        ctx->effects->rndf(0.0f, 1.0f) < QXCACTUS_SPLIT_CHANCE) {
        for (int k = 0; k < 2; ++k) {
            int rr = r + (k == 0 ? -1 : 1);
            if (rr < 0 || rr >= ROWS) continue;
            for (int j = 0; j < BULLET_COUNT; ++j) {
                if (ctx->world->bullets[j].used) continue;
                Bullet *nb = &ctx->world->bullets[j];
                *nb = *b;
                nb->row = rr;
                nb->y  = b->y + (cell_shot_y(rr) - cell_shot_y(r));
                nb->oy = nb->y;
                nb->terrain_y = S(terrain_dy_x(rr, nb->x));
                memset(nb->hitmask, 0, sizeof(nb->hitmask));
                break;
            }
        }
    }
}

/* Public firing entry for the rest of the plant attack system. The sequence
 * is intentional: pb_shot -> sound -> slot -> payload/RNG -> muzzle -> target/
 * flight/RNG -> optional cactus duplication/RNG. Never reorder it casually. */
static void fire_bullet_proj_lift(BattlePlantsContext *ctx, int r, int c, const TowerDefensePlantRow *d, int ptype,
                                  int dir, int proj, float dmg, int butter, int src_row,
                                  float lob_lift_extra, int raised_cactus) {
    ProjectileSpawnSpec spec;
    if (!projectile_spawn_build_spec(&spec, r, c, d, ptype, dir, proj, dmg, butter,
                                     src_row, lob_lift_extra, raised_cactus))
        return;
    audio_sfx_play_pick("ProjectileThrow", 2);
    Bullet *b = projectile_spawn_find_slot(ctx);
    if (!b) return;
    projectile_spawn_init_payload(ctx, b, &spec);
    float fire_lift = projectile_spawn_init_muzzle(ctx, b, &spec);
    projectile_spawn_init_trajectory(ctx, b, &spec, fire_lift);
    projectile_spawn_split_cactus(ctx, b, &spec);
}

/* Default entry: non-volley callers get no extra lob lift. */
static void fire_bullet_proj(BattlePlantsContext *ctx, int r, int c, const TowerDefensePlantRow *d, int ptype,
                             int dir, int proj, float dmg, int butter, int src_row) {
    fire_bullet_proj_lift(ctx, r, c, d, ptype, dir, proj, dmg, butter, src_row, 0.0f, 0);
}

/* Visual effects and scene adapters; numeric rules live in battle_damage.c. */

static int clip_axis(BattlePlantsContext *ctx, float o, float d, float lo, float hi, float *t0, float *t1) {
    (void)ctx;
    /* 线段：o + d*t，t∈[0,1]；区间 [lo,hi]。
     * 返回 0 = 无交；返回 1 = 交到，t 区间收窄进 t0 与 t1。 */
    if (fabsf(d) < 1e-6f) {
        return (o >= lo && o <= hi);
    }
    float ta = (lo - o) / d;
    float tb = (hi - o) / d;
    if (ta > tb) { float t = ta; ta = tb; tb = t; }
    if (ta > *t0) *t0 = ta;
    if (tb < *t1) *t1 = tb;
    return *t0 <= *t1;
}

/* 单只僵尸的碰撞矩形（AABB），返回 1 = 有效。 */
static int zombie_ray_rect(BattlePlantsContext *ctx, const Zombie *z, float *x0, float *x1, float *y0, float *y1) {
    (void)ctx;
    if (!z->used) return 0;
    /* 地下矿工整段不存在于地面：射线/近战/点选都取不到它（v68）。
     * 用户 2026-11-05 反馈「植物一直打地下矿工，其实没有目标」——
     * 子弹侧本来就有这条过滤（battle_projectile_target_allowed），
     * 缺的正是索敌侧这一份。磁力吸镐不走这里（MagnetComponent 自判）。 */
    if (zombie_underground_hidden(z)) return 0;
    /* v75 蹦极：原作 Drop/Grab/Rise 三段 SetHitBoxSuppressed + invincible
     * + maskFlags=0，对射线/子弹/点选完全不存在；只有落地 Wait 段能被打。
     * 本函数是所有命中判定的统一入口，在这里挡一层即可覆盖绝大部分路径。 */
    if (zombie_bungi_hidden(z)) return 0;
    /* 撑杆跳中：原作 JumpEntered 把 collisionFlags / maskFlags 全清零，
     * 整段跳跃对植物和子弹都「不存在」，落地 JumpExited 才恢复 1。
     * 本作所有命中判定（子弹、射线、点选）都走这个函数，在这里失效即可
     * —— 否则撑杆跳到半空还能被打掉，是行为和原作最明显的差异之一。 */
    if ((z->zbh & TD_ZBF_POLE) && z->pole_state == 2) return 0;
    const TowerDefenseZombieDef *zd = zdef(z);
    /* 命中盒高度优先取烘焙出来的真实站立高 —— 与 draw_zombie 同一来源，
     * 否则点选/射线判定框和屏幕上的贴图对不上（巨人贴图 258 而判定框
     * 只有 172，打头会打空）。没有独立贴图的才退回体型档位值。 */
    float bh = zombie_sprite_world_h(z->type);
    if (bh <= 0.0f) {
        bh = 166.0f;
        if (zd->physique >= TD_ZP_HUGE)        bh = 258.0f;
        else if (zd->physique == TD_ZP_VEHICLE) bh = 140.0f;
        else if (zd->physique == TD_ZP_SMALL)   bh = 100.0f;
    }
    float lift = z->air ? S(54.0f) : 0.0f;
    float foot = cell_bottom(z->row) - lift;
    float h = S(bh);
    float hw = S(CELL_W) * 0.5f;
    *x0 = z->x - hw;  *x1 = z->x + hw;
    *y0 = foot - h;   *y1 = foot;
    return 1;
}

/* 植物主动索敌的共同资格闸门；只决定“能不能选为目标”，不决定
 * 攻击距离、索敌顺序、弹道或实际命中。射线/全屏两条路径必须共用。
 * 磁力菇地下吸铁器、灰烬波及地下目标等专属通道不使用本闸门。
 * v323：修复全屏索敌把死亡演出、吹飞无碰撞箱的僵尸当活靶。 */
static int plant_target_eligible(const Zombie *z, int air_ok, int air_only) {
    if (!z || !z->used || z->hypno || z->dying) return 0;
    if (z->air && !air_ok) return 0;
    if (air_only && !z->air) return 0;
    if (zombie_underground_hidden(z) || zombie_bungi_hidden(z) ||
        zombie_blown_hidden(z)) return 0;
    /* 撑杆跳的 JumpEntered 会销毁碰撞箱（原有射线矩形判定亦如此）。 */
    if ((z->zbh & TD_ZBF_POLE) && z->pole_state == 2) return 0;
    if (z->boss_classic && !boss_classic_vulnerable(z->boss_action, z->boss_t)) return 0;
    return 1;
}

/* checkRay 射线索敌：从 (ox,oy) 向 (tx,ty) 打射线，返回最近命中的僵尸下标，
 * 没命中返回 -1。
 *   air_ok  = 0 时跳过空中单位（打不到气球的植物不该锁气球）
 *   all_line = 1 时全屏搜索（checkAllLine），否则只搜射线所在行
 *   row      = 发射者所在行（all_line=0 时限制搜索范围）
 * 命中判据与 RayAttackGridSelector.CanConsider 对齐：
 *   非魅惑、非空中(若 air_ok=0)、行匹配、碰撞矩形与射线相交。
 * v153：air_ok=1 时空中单位（气球）不做 y 轴裁剪，见函数内注释。
 *
 * v162b：保护传送门 —— 射线也要被门传送。原作 PortalZone : IProjectileZone
 * (TowerDefensePortal.cs:14) 让弹丸进门换行，移植版 wave_events.c 的
 * portal_teleport() 也改了 Bullet.row；索敌若只按射手本行，就会出现
 * 「门后另一行有僵尸却不开火」和「本行门后有僵尸、子弹却被传走打空」。
 * 这里按 portal_route_build() 把射线拆成若干水平段：本行只到门框近边，
 * 之后从对门出膛点沿同一方向继续，段的 y = cell_shot_y(该段行)。
 * 没有门时退化为单段，与非传送门关卡的原行为完全一致。
 */
static int check_ray_hit(BattlePlantsContext *ctx, float ox, float oy, float tx, float ty,
        int air_ok, int all_line, int row, int air_only) {
    int dir = (tx >= ox) ? 1 : -1;
    PortalRouteSeg segs[PORTAL_ROUTE_MAX_SEG];
    /* 现有调用（plant_shot_lane_has_target / comp_fan_try）都是水平射线，
     * oy == ty；分段后每段按行平移该 y，故 y 方向增量为 0。 */
    (void)ty;
    int nseg = portal_route_build(ctx->world, row, ox, dir, tx, oy,
                                  segs, PORTAL_ROUTE_MAX_SEG);
    int best = -1;
    float best_d = 1e9f;
    /* 仅缩小本行射线的候选集，不缓存目标或阵营。传送门、全行攻击保留原遍历；
     * 首次查询、独立查询和跨行僵王走全池，但仍可先筛行再算碰撞框。 */
    const int single_row = !all_line && !ctx->world->portal_count;
    int first = 0;
    const int16_t *next = single_row
        ? plant_ray_row_chain(ctx->lob_rows, ctx->world, row, &first) : NULL;
    for (int i = first; i >= 0 && i < ZOMBIE_COUNT; i = next ? next[i] : i + 1) {
        Zombie *z = &ctx->world->zombies[i];
        if (single_row && (!z->used || (z->row != row && !z->boss_classic))) continue;
        if (!plant_target_eligible(z, air_ok, air_only)) continue;
        /* v158：airFirst 仙人掌第 0 轮 priority pass 只跑 OFF_GROUND 那条
         * check（FireComponent.cs:773）。这一轮专供「有没有气球」判定。 */
        float rx0, rx1, ry0, ry1;
        if (!zombie_ray_rect(ctx, z, &rx0, &rx1, &ry0, &ry1)) continue;
        for (int s = 0; s < nseg; ++s) {
            const PortalRouteSeg *sg = &segs[s];
            /* all_line（checkAllLine 宽植物）仍保持「任意行都算」的 v86
             * 语义，只是 x 区间也被门裁过；普通植物则严格按段所在行判定。 */
            if (z->boss_classic && !boss_classic_vulnerable(z->boss_action, z->boss_t)) continue;
            if (!all_line && z->row != sg->row && !z->boss_classic) continue;
            float x0 = rx0, x1 = rx1, y0 = ry0, y1 = ry1;
            if (z->boss_classic) { y0=sg->oy-S(1.0f); y1=sg->oy+S(1.0f); }
            /* v153：气球「能被打到、却不主动开火」的成因是气球判定框被
             * 整体抬 S(54)，下沿高于 cell_shot_y 水平射线，y 轴裁剪判无交。
             * 对本株能打气球的空中目标把矩形纵向扩到覆盖本段射线即可。
             * 仙人掌族 ComponentSet.res 只有一条 forward checkRay，
             * air/ground 两个 Check 靠 collisionFlags 区分而非飞行高度。 */
            if (z->air && air_ok) {
                if (y0 > sg->oy) y0 = sg->oy - S(1.0f);
                if (y1 < sg->oy) y1 = sg->oy + S(1.0f);
            }
            float t0 = 0.0f, t1 = 1.0f;
            if (!clip_axis(ctx, sg->x_from, sg->x_to - sg->x_from, x0, x1, &t0, &t1))
                continue;
            if (!clip_axis(ctx, sg->oy, 0.0f, y0, y1, &t0, &t1))
                continue;
            /* 用「沿整条穿门路径的累计飞行距离」取代原来的单段 t0，
             * 这样门后的目标也能按远近正确排序。 */
            float d = sg->dist + fabsf(sg->x_to - sg->x_from) * t0;
            if (d < best_d) { best_d = d; best = i; }
        }
    }
    return best;
}

/* 全屏有无可用僵尸（追踪弹索敌用）：air_ok=0 时跳过空中单位。
 * 与 check_ray_hit 的 all_line 语义一致，但不局限于某条水平射线——
 * 屏幕上存在任意行的僵尸即可开火，追踪弹随后自行全屏锁定
 * （见 bullet update 的 track 分支）。旧实现对追踪类也用「本行水平射线」，
 * 只有本行有僵尸才开火，等同于没放开行限制。
 * v63：加 groundRight 边界 —— 原作 HasTrackTarget 过滤 X <= groundRight，
 * 僵尸在草坪右缘 + 1 列（spawnColStart=10）以内才算「有追踪目标」。 */
static int zombie_anywhere(BattlePlantsContext *ctx, int air_ok, int air_only) {
    for (int k = 0; k < ZOMBIE_COUNT; k++) {
        Zombie *z = &ctx->world->zombies[k];
        if (!plant_target_eligible(z, air_ok, air_only)) continue;
        if (z->x > GROUND_RIGHT_S) continue;   /* 对齐 groundRight 边界 */
        return 1;
    }
    return 0;
}

/* v305：杂交三线射手 —— 三行三种火力（用户 2026-11-15 指定）
 *
 *   上一行 1 颗豌豆 / 本行 1 颗冰豌豆 / 下一行 2 颗豌豆
 *
 * 通用多路机制表达不了这个口径：lane_offsets() 只决定「打哪几行」，
 * pb_shot_per_lane() 是**全局**发数，弹种统一取 d->projectile ——
 * 没法让三行各用不同弹种、不同发数。所以像热狗射手 / 汉堡射手那样
 * 在 plant_fire_lane() 里单独接管一路的发射。
 *
 * 表里 shotCount=3 / offsetLineMask=0x5 仍然有用：plant_shot_layout()
 * 靠它给出 {-1,0,+1} 三条索敌射线，删掉的话本行外两行不会触发开火。
 *
 * 下一行那两颗同帧出膛，第二颗起点沿弹道后退
 * S(QX_THREEPEATER_STAGGER)，视觉上前后两颗；y 不动，行判定基准线
 * （cell_shot_y + muzzle）保持原值，不会误判到相邻行。 */
#define QX_THREEPEATER_STAGGER 20.0f

static int first_free_bullet_slot(const Game *world) {
    for (int i = 0; i < BULLET_COUNT; i++)
        if (!world->bullets[i].used) return i;
    return -1;
}

static void fire_bullet_proj_back(BattlePlantsContext *ctx, int r, int c,
                                  const TowerDefensePlantRow *d, int ptype,
                                  int proj, float dmg, float back_px, int src_row) {
    int slot = first_free_bullet_slot(ctx->world);
    fire_bullet_proj(ctx, r, c, d, ptype, 1, proj, dmg, 0, src_row);
    if (slot >= 0 && ctx->world->bullets[slot].used)
        ctx->world->bullets[slot].x -= S(back_px);
}

/* 普通发射：弹种/伤害取植物行 */
static void fire_bullet_dir_dmg(BattlePlantsContext *ctx, int r, int c, const TowerDefensePlantRow *d,
                                 int ptype, int dir, float dmg_ov, int src_row,
                                 float lob_lift_extra, int raised_cactus) {
    float dmg = dmg_ov > 0.0f ? dmg_ov : d->projectileDamage;
    fire_bullet_proj_lift(ctx, r, c, d, ptype, dir, d->projectile, dmg, 0,
                          src_row, lob_lift_extra, raised_cactus);
}

static void fire_bullet_dir(BattlePlantsContext *ctx, int r, int c, const TowerDefensePlantRow *d,
                            int ptype, int dir, int src_row) {
    fire_bullet_dir_dmg(ctx, r, c, d, ptype, dir, 0.0f, src_row, 0.0f, 0);
}

/* 成长后的飞弹伤害：原作 ScaredySunShroom 的 GowUp 把 projectileData.baseDamage
 * 从 20 改成 40（TowerDefensePlantScaredySunShroom.cs GowUp），但 v256 维护者
 * 要求「长大的阳光胆小菇攻击降回20点」，因此 TD_PLANT_GROW 里这条的 dmg_after
 * 现在是 20 —— 与幼体同值。这里不做特判：仍照表返回覆盖值，谁改表谁生效。
 * 返回 0 = 不覆盖（走植物行 projectileDamage）。 */
static float plant_grown_damage(Plant *p) {
    if (!p->grown) return 0.0f;
    PbGrow gw;
    if (!pb_grow(p->type, &gw)) return 0.0f;
    return gw.dmg_after;
}

/* 默认向右发射的便捷包装 */
static void fire_bullet(BattlePlantsContext *ctx, int r, int c, const TowerDefensePlantRow *d, int ptype) {
    (void)ctx;
    fire_bullet_dir(ctx, r, c, d, ptype, 1, -1);
}

/* ---------------- 加农炮弹（CannonComponent）----------------
 *
 * 原作 CannonComponent（CannonComponent.cs:40）
 *   mode = "Marker"        点地选点后朝该点抛射
 *   restTime = 35.0        装填时间（TowerDefensePlantCobCannon.cs:34）
 *   markerProjectileHeight = 600   抛射最高点
 *   markerProjectileFallSpeed = 800
 *   markerProjectileHitBoxScale = (2,1)  命中框 2 格 x 1 格
 *
 * v91：回归原作「玩家手动选点」。以前因为「PSV 没有鼠标」退化成自动
 * 瞄准僵尸最密集格，用户指出这不对：原作是点一下加农炮、鼠标变成瞄准
 * 准星、再点落点才开炮。现在 tx/ty/trow 直接来自玩家点下的目标格，
 * 弹体参数（装填 35s / 豌豆大炮 30s、1800 伤害、落点范围爆炸）照旧。
 * 瞄准准星按钮/贴图暂不做（维护者明确可以先不做），改用场上装填指示 +
 * 瞄准中炮身高亮提示，见 battle_render.c draw_cursor()。
 *
 * aoe = 1 表示落点周围 ±1 格（3x3），与忧郁菇同口径。
 */
/* v164：炮弹用哪个弹种。7 门炮各有一个专属弹（名字来自
 * gameplay/plant_behavior.c 的 s_cannon_specs[]，图元见 td_plant.h 表尾）。
 * v162b 只修了豌豆炮（其余仍写死 8=CabbageCob），用户 2026-11-09 指出
 * 「玉米大炮就有问题」—— 玉米炮原本射出的其实是卷心菜炮弹。 */
static int cannon_shell_ptype(int type) {
    PbCannonSpec spec;
    if (pb_cannon_spec(type, &spec) && spec.shell) {
        for (int i = 1; i < TD_PROJECTILE_COUNT; i++)
            if (!strcmp(TD_PROJECTILES[i].name, spec.shell)) return i;
    }
    return 8;   /* 图集没同步（漏跑 bake 脚本）：退回旧行为而不是不出弹 */
}

/* v164：伤害 / 落点半径 / 附加效果全部来自 spec，调用方不再逐参数传。
 * 逐株差异（3x3 vs 5x5 vs 单格、1800 vs 3000、冰冻/弹坑/阳光/南瓜/花瓶）
 * 的依据见 plant_behavior.h 的 PbCannonSpec 注释。 */
static int fire_cannon_shell(BattlePlantsContext *ctx, int r, int c, int span,
                             float tx, float ty, int trow, int type, int air_hit) {
    PbCannonSpec spec;
    if (!ctx || !ctx->world || !pb_cannon_spec(type, &spec)) return 0;
    int ptype = cannon_shell_ptype(type);
    (void)ctx;
    for (int i = 0; i < BULLET_COUNT; i++) {
        if (ctx->world->bullets[i].used) continue;
        Bullet *b = &ctx->world->bullets[i];
        memset(b, 0, sizeof(*b));
        vampire_tag_shot(ctx, b);
        b->used = 1;
        b->row = r;
        b->ptype = ptype;        /* 该株专属炮弹（见 s_cannon_specs） */
        b->dmg = spec.dmg;
        /* 寒冰炮：原作落点是 CreateColdEffect(camp, gridPos) —— 全场冰冻，
         * 而不是给单只僵尸挂减速。这里只打标记，真正结算在落点
         * （battle.c::projectile_cannon_land -> battle_plants_cold_all）。 */
        b->frozen = (spec.land == PB_LAND_FREEZE_ALL);
        b->dir = 1;
        /* v79：加农炮占两格，炮管在右半格；炮弹从两格中点的炮口抛出。 */
        b->x = terrain_plant_cx(r,c,span);
        /* v228：加农炮也能种在花盆上（v210 两格底座），炮口跟着抬。 */
        b->y = cell_shot_y(r) - S(30.0f) - S(plant_fire_lift_at(ctx->world, r, c))
               + S(roof_dy_col(ctx->world, c)+terrain_dy_cell(r,c));   /* 炮口：植物躯干再往上一点（炮管） */
        /* v180：手动炮上升终点按「炮口上方 600」算，必须记住起点。
         * 旧实现用绝对屏外常量，这里补 ox/oy（其它发射点都已设）。 */
        b->ox = b->x;
        b->oy = b->y;
        b->lob = 1;
        b->air_hit = air_hit;
        b->aoe = spec.aoe;       /* 落点格半径：1=3x3、2=5x5、0=单格 */
        /* v162b：豌豆大炮落地后再喷一轮豌豆炸弹（见 battle.c 的
         * projectile_pea_bomb）。v164 起由 spec.land 派生。 */
        b->pea_bomb = (spec.land == PB_LAND_PEA_BOMB) ? 1 : 0;
        b->cannon_land = (spec.land == PB_LAND_PEA_BOMB) ? PB_LAND_NONE : spec.land;
        b->hit_radius = S(CELL_W);

        /* v169/v170：手动炮专属弹道 = 垂直上升出屏 -> 屏外停 0.2s -> 瞬移到
         * 落点正上方（仍屏外）-> 按重力加速坠下，不是抛物线。轨迹由
         * battle_projectiles.c::update_lob 的 cannon_arc 分支驱动；这里只存
         * 「像素落点」（与格子解耦，tx/ty 就是玩家点的那一点）供瞬移 / 落地
         * 判定，并把相位开关清零。vx/vy 留 0，由弹道分支每帧接管。 */
        b->target_x = tx;
        b->target_y = ty;
        b->target_row = trow;
        b->vx = 0.0f;
        b->vy = 0.0f;
        b->cannon_arc = 1;
        b->cannon_arc_phase = 0;   /* v170：0=上升 -> 1=屏外悬停 -> 2=加速下坠 */
        b->cannon_arc_wait = 0.0f;
        /* 落点就是玩家点的那一格：弹道末端严格对齐，见 Bullet.snap_x。 */
        b->snap_x = 1;

        return 1;
    }
    return 0;   /* 弹池满：不消耗装填，下一帧玩家可以再点一次落点 */
}

/* ---- v91：玩家手动开火入口 -------------------------------------------
 * 动作层只负责「选了哪门炮 / 点了哪一格」，这里校验装填、把落点换算成屏幕
 * 坐标并真正生成弹体。fire_cannon_shell 不触碰 effects 回调（伤害在弹道落地
 * 时由 battle_projectiles.c 结算），所以 ctx.effects 传 NULL 是安全的。
 *
 * 屋顶关：炮口高度已按发射列补偿 roof_dy，落点也必须按目标列补偿，
 * 否则炮弹会停在比地面高一截的空中触发爆炸。 */
/* v170：真正建弹的公共实现。tx/ty 是**屏幕像素**落点（已夹到草坪内），
 * trow 是 AOE 行窗口中心（调用方给：格路径给显式行，像素路径从 ty 反算）。
 * 与格子解耦：落点就是 tx/ty，不再回填格心。 */
static int cannon_fire_at(Game *world, int row, int col, int slot,
                          float tx, float ty, int trow) {
    if (!world || world->state != ST_PLAY) return 0;
    if (row < 0 || row >= world->rows || col < 0 || col >= COLS) return 0;
    if (!battle_cannon_ready(world, row, col, slot)) return 0;

    Plant *p = &world->plants[row][col][slot];
    if (p->cannon_pending) return 0;
    int span = pb_plant_col_span(p->type);
    int air_ok = pb_shot_can_hit_air(p->type);
    /* 记录像素落点：pending（Fire 动画事件）走完时直接用它建弹。 */
    p->cannon_target_x = tx;
    p->cannon_target_y = ty;
    p->cannon_target_px = 1;
    /* CannonComponent.FireEntered starts the Fire clip; its "fire" event
     * creates the projectile later (the source event is frame 24/42).
     * Keep the selected landing point, so a second tap cannot retrigger the
     * same cannon while the barrel animation is still running. */
    if (plant_visual_profile(pdef(p->type)->saveName, PLANT_VISUAL_FIRE)) {
        p->cannon_pending = 1;
        p->cannon_target_row = trow;
        p->cannon_target_col = terrain_point_grid_col(trow, tx);
        p->visual_action = (PlantVisualAction){PLANT_VISUAL_FIRE, 0.0f};
        return 1;
    }
    const Plant *pot = &world->plants[row][col][TD_SLOT_POT];
    BattlePlantsContext ctx = {.world = world, .rider_row = row, .rider_col = col,
                               .rider_slot = slot};
    if (slot != TD_SLOT_POT && pot->used && !strcmp(pdef(pot->type)->saveName, "PlantPotVampire"))
        ctx.vampire_rider = p;
    int fired = fire_cannon_shell(&ctx, row, col, span, tx, ty, trow,
                                  p->type, air_ok);
    if (fired) { audio_sfx_play("CobLaunch"); p->act_timer = 0.0f; }
    return fired;
}

/* 格路径（键盘 / 探针）：把 (trow,tcol) 换回格心再交给统一实现。 */
int battle_plants_cannon_fire(Game *world, int row, int col, int slot,
                              int trow, int tcol) {
    if (!world) return 0;
    int tc = tcol < 0 ? 0 : (tcol >= COLS ? COLS - 1 : tcol);
    int tr = trow < 0 ? 0 : (trow >= world->rows ? world->rows - 1 : trow);
    float tx = terrain_cell_cx(tr, tc);
    float ty = terrain_cell_shot_y(world, tr, tc);
    return cannon_fire_at(world, row, col, slot, tx, ty, tr);
}

/* v170：像素落点入口（触屏 / 鼠标）。原版发射位置与格子解耦 —— 点哪落哪，
 * 可落在两格之间甚至草坪边缘外；这里只把坐标夹进草坪矩形，再按 ty 反算 AOE 行。 */
int battle_plants_cannon_fire_px(Game *world, int row, int col, int slot,
                                 float tx, float ty) {
    if (!world) return 0;
    cannon_clamp_target(world, &tx, &ty);
    int trow = cannon_row_at(world, tx, ty);
    return cannon_fire_at(world, row, col, slot, tx, ty, trow);
}

/* ---------------- 初始化 ---------------- */

/* v199：ExplodeComponent 的结算伤害**全部**走「灰烬通道」。
 * 原作 TowerDefenseCharacterInstance 在爆炸伤害致死时置 isExplode=true，
 * DestroyComponent / TowerDefenseManager 据此创建 ashScene 一次性动画；
 * 不是只有地下矿工才化灰。此前 v81 只给地下矿工开灰烬口子，导致场上
 * 绝大多数被樱桃/毁灭菇/辣椒炸死的僵尸既不进黑剪影、也没有化灰掉脑袋
 * 演出 —— 用户 2026-11-12 反馈「剪黑只是一部分，后面才是有化灰」。
 *
 * 灰烬通道不等于「必死」：battle_damage_ash() 只在 hp<=0 时进
 * start_death_impl(ash)，没打死照样走 check_arm_loss()。所以整条爆炸
 * 伤害都改走这里是安全的，且顺带修正两条口径：
 *   · 地下矿工 ExplodeHurt() 不看碰撞掩码（原作 HurtComponent），能炸到；
 *   · ZombieGhost 图鉴「不会受到爆炸以外的伤害」——爆炸现在能打到它；
 *   · ZombieShieldArmor 门还在时免疫爆炸，仍在 damage_common 里生效。
 * 蹦极无敌段、防爆门免伤也在 battle_damage_ash() 里保持不变。 */
static void explode_damage(BattlePlantsContext *ctx, const PbExplode *ex,
                           Zombie *z, float dmg) {
    /* v394（用户报）：友军（魅惑）僵尸不吃己方爆炸伤害。这里是全部爆炸
     * 伤害的唯一出口（apply_explode 的 Line/Row/Cross/Slash/Range 五条
     * 路径都汇到这），跳过 hypno 一处即全覆盖 —— 原作爆炸按敌我阵营
     * 结算，魅惑僵尸属植物阵营。魅惑菇爆炸 apply_explode_hypno 在调用
     * 前已单独跳过 hypno，仅剩的 buff 免疫分支也都是非魅惑目标。 */
    if (z->hypno) return;
    /* v200：辣椒类火焰爆炸（Line/Row/Cross/Slash 都是 CreateJalapenoFire*，
     * 见 pb_explode_is_fire）命中即解冻；樱桃 / 毁灭菇这类非火焰爆炸不碰冰。 */
    if (pb_explode_is_fire(ex->method)) battle_zombies_fire_thaw(z);
    plant_deal_damage(ctx, z, dmg, ctx->effects->damage_zombie_ash);
}

/* v132：灰烬（ExplodeComponent）取目标的统一口径 —— 按**格窗口**收集，
 * 不裁剪草坪边界，对齐原版 TowerDefenseExplode.ExplosionCollect()。
 *
 * 旧移植用「以格中心为原点的连续像素矩形」：
 *   fabsf(z->x - cell_cx(c)) <= S(rangeX * CELL_W)
 * 问题有二：z->x 是绘制锚点、比逻辑格位置偏右 24 屏幕像素，判定框因此
 * 相对原版格窗口整体错位约 1/3 格；到草坪边缘，本该被格窗口整列收进来的
 * 僵尸就落在矩形外，出现「明明在爆炸范围里却炸不死」。另外触发 / 伤害 /
 * 魅惑 / 阳光炸弹四条路径各写了一份公式，apply_explode_sun 还漏了 S()，
 * 彼此口径并不一致。
 *
 * 现在四条路径共用本 helper：半径按原版 (Vector2I)Size.Abs() 截断
 * （1.5->1 => 3x3 格、2.5->2 => 5x5 格、0.5->0 => 单格），目标列取
 * zombie_grid_col()，窗口本身不做 [0,COLS) / [0,ROWS) 裁剪。 */
static int explode_grid_hit(const PbExplode *ex, int r, int c, const Zombie *z) {
    int range_rows = (int)ex->rangeY;
    int range_cols = (int)ex->rangeX;
    if (range_rows < 0) range_rows = 0;
    if (range_cols < 0) range_cols = 0;
    /* v279：载具（冰车等）按包围盒的格列区间判，车头压进窗口就算命中。 */
    return battle_zombie_in_grid_window(r, c, range_rows, range_cols, z);
}

static void counter_classic_boss_balls(Game *world, int counter, int row) {
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &world->bullets[i];
        if (b->used && b->camp == BULLET_CAMP_ZOMBIE &&
            boss_ball_counter_matches(b->boss_classic_ball, b->row, counter, row))
            b->used = 0;
    }
}

/* Distance along the fire pattern also controls the visual propagation delay. */
static int jalapeno_path_distance(const PbExplode *ex, int dr, int dc) {
    switch (ex->method) {
    case PB_EXP_LINE: {
        int bit = dr + PB_JALA_BIAS;
        return bit >= 0 && bit < (int)(8 * sizeof(ex->jalaMask)) &&
               (ex->jalaMask & (1u << bit)) ? abs(dc) : -1;
    }
    case PB_EXP_ROW: return dc == 0 ? abs(dr) : -1;
    case PB_EXP_CROSS: return dc == 0 || dr == 0 ? abs(dr) + abs(dc) : -1;
    case PB_EXP_SLASH: return abs(dr) == abs(dc) ? abs(dr) : -1;
    default: return -1;
    }
}

static void heat_jalapeno_path(Game *world, const PbExplode *ex, int r, int c) {
    if (!pb_explode_is_fire(ex->method) || !battle_is_dave_chapter_six(g_level)) return;
    for (int row = 0; row < world->rows; ++row)
        for (int col = 0; col < world->cols; ++col)
            if (jalapeno_path_distance(ex, row - r, col - c) >= 0)
                battle_plants_heat_cell(world, row, col);
}

static void apply_explode(BattlePlantsContext *ctx, const PbExplode *ex, int r, int c, int air_ok) {
    heat_jalapeno_path(ctx->world, ex, r, c);
    if (ex->method == PB_EXP_LINE) {
        /* 烧整行：该行**所有**僵尸
         * （原作 CreateJalapenoFire 是沿整行的火焰，不是某个矩形） */
        for (unsigned m = ex->jalaMask; m; m &= m - 1) {
            int bit = __builtin_ctz(m);
            int rr = r + bit - PB_JALA_BIAS;
            if (rr < 0 || rr >= ROWS) continue;
            /* v197：火爆辣椒顺手把这一行的冰道烧掉（原作
             * TowerDefenseCharacter.CreateExplodeLine 在放完火焰之后
             * `mapIceCapList[line].QueueFree()`）——图鉴里雪橇车僵尸的
             * 弱点就写着「火爆辣椒效果」。 */
            battle_world_clear_ice_row(ctx->world, rr);
            counter_classic_boss_balls(ctx->world, BOSS_BALL_ICE, rr);
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used || z->row != rr) continue;
                if (z->air && !air_ok) continue;   /* 火再高也烧不到飞过去的气球 */
                explode_damage(ctx, ex, z, ex->hurt);
            }
        }
        return;
    }

    if (ex->method == PB_EXP_ROW || ex->method == PB_EXP_CROSS) {
        /* 烧整列（Cross 额外再烧整行） */
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            if (z->air && !air_ok) continue;
            if (battle_zombie_spans_col(z, c)) explode_damage(ctx, ex, z, ex->hurt);
        }
        if (ex->method == PB_EXP_CROSS) {
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used || z->row != r) continue;
                if (z->air && !air_ok) continue;
                explode_damage(ctx, ex, z, ex->hurt);
            }
        }
        return;
    }

    if (ex->method == PB_EXP_SLASH) {
        /* 斜线：两条对角线上的格子 */
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            if (z->air && !air_ok) continue;
            int dr = z->row - r;
            int zc0 = 0, zc1 = 0;
            battle_zombie_body_cols(z, &zc0, &zc1);
            for (int zc = zc0; zc <= zc1; ++zc) {
                int dc = zc - c;
                if (dr - dc != 0 && dr + dc != 0) continue;
                explode_damage(ctx, ex, z, ex->hurt);
                break;
            }
        }
        return;
    }

    /* Range：以 (r,c) 为中心的格窗口，详见 explode_grid_hit() 的原版考证。
     * 与触发判定 / 魅惑 / 阳光炸弹共用同一个 helper，天然不会「判定框炸到了、
     * 伤害框没炸到」；列行索引都不裁剪，草坪边缘外的僵尸照收。 */
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used) continue;
        if (z->air && !air_ok) continue;
        if (explode_grid_hit(ex, r, c, z))
            explode_damage(ctx, ex, z, ex->hurt);
    }
}

/* 爆炸范围是否覆盖某只僵尸。
 *
 * 判定口径与 apply_explode() 的形态分派逐条对齐（Line 烧行 / Row 烧列 /
 * Cross 行列都烧 / Slash 双斜线 / 其余按半径矩形），这样「掉血的」和
 * 「被附带效果命中的」永远是同一批僵尸，不会出现炸到了却没魅惑、
 * 或者半屏倒戈的鬼影。只给附带效果用，伤害仍走 apply_explode。 */
static int explode_covers(const PbExplode *ex, int r, int c, int air_ok, const Zombie *z) {
    if (!z->used || z->dying || z->hp <= 0.0f) return 0;
    /* v75：空中/抓取/升回的蹦极不该被魅惑（原作这几段 hitbox 被抑制）。 */
    if (zombie_bungi_hidden(z)) return 0;
    if (z->air && !air_ok) return 0;

    switch (ex->method) {
    case PB_EXP_LINE:
        for (unsigned m = ex->jalaMask; m; m &= m - 1) {
            int bit = __builtin_ctz(m);
            int rr = r + bit - PB_JALA_BIAS;
            if (rr == z->row) return 1;
        }
        return 0;
    case PB_EXP_ROW:
        return battle_zombie_spans_col(z, c);
    case PB_EXP_CROSS:
        return battle_zombie_spans_col(z, c) || z->row == r;
    case PB_EXP_SLASH: {
        int dr = z->row - r;
        int zc0 = 0, zc1 = 0;
        battle_zombie_body_cols(z, &zc0, &zc1);
        for (int zc = zc0; zc <= zc1; ++zc) {
            int dc = zc - c;
            if (dr - dc == 0 || dr + dc == 0) return 1;
        }
        return 0;
    }
    default:
        return explode_grid_hit(ex, r, c, z);
    }
}

/* v312 大蒜辣椒：蒜味驱赶的**爆炸版**（原作 explodeEvent =
 * TowerDefenseCharacterEventGarlic）。
 *
 * ExplodeDefinition 的 explodeEvent 是**逐目标**派发的：每命中一只僵尸就
 * 跑一次 Run(target, fliterCar=true, probability=1)，而 Run() 里只有一句
 * `target.Garlic()` -> GarlicComponent.Garlic() -> 相邻行换行演出。
 * 所以口径是「这一发炸到的**每一只**活僵尸各换一次行」，不是挑一只，
 * 也不是「整行只演一次」。probability=1 表示不掷骰。
 *
 * 判定框直接复用 explode_covers()，与伤害 / 魅惑 / 阳光炸弹四条路径同源
 * （同一批僵尸既掉血又被驱赶，不会出现「炸到了却没驱赶」）：
 *   · 已经被这一发打死的跳过（hp<=0 / dying）—— 原作 Garlic() 对
 *     nearDie 的目标走的是 zombie.Die()，本移植 500 伤已经足够清残血，
 *     没必要再给尸体排一段换行演出；
 *   · 车类跳过 —— fliterCar=true，Run() 里是
 *     `zombiePhysique != ZOMBIE_PHYSIQUE.CAR` 才驱赶。
 * 换行方向（首行必向下 / 末行必向上 / 中间 50% 随机）、冷却、演出时长
 * 全在 battle_zombies_garlic_repel_one()，与「僵尸啃大蒜」「大蒜三线
 * 射手」共用同一条 garlic 状态机，不另立一套。
 *
 * ⚠ 顺序：必须在 apply_explode() **之后**调 —— 先结算伤害再驱赶，
 *   才能自然吃到「被打死的不用换行」这条。 */
static void explode_garlic_repel(BattlePlantsContext *ctx, const PbExplode *ex,
                                 int r, int c, int air_ok) {
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!explode_covers(ex, r, c, air_ok, z)) continue;
        if (td_zombie_is_vehicle(zdef(z))) continue;   /* fliterCar */
        battle_zombies_garlic_repel_one(z);
    }
}

/* 魅惑毁灭菇：这一发爆炸的**唯一**结算（v217，用户 2026-11-11）。
 *
 * 旧口径是「先 apply_explode() 打 1800，再给**还活着**的僵尸补魅惑」：
 * 999 费 / CD150 与 125 费 / CD50 的普通毁灭菇同为 2.5 格 / 1800 伤，
 * 而 1800 会把绝大多数僵尸直接秒掉，只有巨人 / 车 / 高血量精英能扛住，
 * 于是「魅惑」几乎永远看不到 —— 这就是它被普通毁灭菇完全完爆的根因。
 *
 * 新口径按用户「被炸到的僵尸同时全部被魅惑」：
 *   · 范围内**能被魅惑**的僵尸全部倒戈，且不吃这一发的 1800 伤害
 *     （否则刚倒戈就死，魅惑没有意义）；
 *   · 免疫魅惑的僵尸（法师 / 骷髅 / 机械等，v190 的 TD_BUF_HYPNOSES）
 *     照常吃满 1800，与普通毁灭菇一致；
 *   · 已经是友军的跳过，不重复结算。
 * 判定框仍复用 explode_covers() —— 与爆炸视觉 / 其它三条伤害路径同源。
 * 本函数由 explode_settle() 取代 apply_explode() 单独调用，不再事后补挂。 */
static void apply_explode_hypno(BattlePlantsContext *ctx, const PbExplode *ex, int r, int c, int air_ok) {
    heat_jalapeno_path(ctx->world, ex, r, c);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!explode_covers(ex, r, c, air_ok, z)) continue;
        if (z->hypno) continue;
        if (zombie_buff_immune(z, TD_BUF_HYPNOSES)) {
            explode_damage(ctx, ex, z, ex->hurt);
            continue;
        }
        zombie_hypnotize(z);   /* 掉头向右走，且不再是植物的索敌目标 */
    }
}

/* 阳光炸弹版爆炸（v32，PBOV_EXPLODE_SUN）：
 * 原作 SunBombExplodeDefinition 的 explodeEvent =
 *   [ExplodeHurt 1800（默认）, SunCreate num=25 dieCreate=True]
 * SunCreate.Run 里 dieCreate 的语义是「目标已死才掉阳光」：
 *   if ((_dieCreate && !flag) ...) return;   // flag = target.IsDie()
 *   target.ReplicatedEventSunCreate(pos, 25, ...)
 * 即**每炸死一只僵尸**在尸体位置掉 25 阳光，没炸死的一只不掉。
 * v203（用户指定）：移植值改为 **15** —— 上面的 25 是原作 SunCreate 的
 * 序列化值，保留备查；这是主动偏离原作的平衡改动。
 *
 * 击杀判据用 dying 的跳变，不能用 used：本移植僵尸血量归零走
 * battle_damage_start_death（battle_damage.c:142），只置 dying=1，
 * used 要等死亡动画播完（battle_damage_update_death 到 die_dur）才清零。
 * 旧实现记 was_alive=z->used、炸完查 !z->used，在爆炸这一帧恒为假
 * （used 还是 1），所以阳光炸弹「炸死了僵尸却一只阳光都不掉」。
 * 已 dying 的僵尸先跳过，避免给正在倒地的目标重复掉阳光。 */
static void apply_explode_sun(BattlePlantsContext *ctx, const PbExplode *ex, int r, int c, int air_ok) {
    if (ex->method != PB_EXP_RANGE) {
        apply_explode(ctx, ex, r, c, air_ok);
        return;
    }
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->dying) continue;
        if (z->air && !air_ok) continue;
        /* v132：旧实现把世界单位的 CELL_W 直接和屏幕坐标 z->x 比较（漏了 S()），
         * 且用像素矩形；与 apply_explode 统一走格窗口，草坪边缘外不再漏。 */
        if (!explode_grid_hit(ex, r, c, z)) continue;
        explode_damage(ctx, ex, z, ex->hurt);
        if (z->dying)
            battle_world_spawn_sun(ctx->world, z->x, cell_cy(z->row) - 10.0f, 15);
    }
}

/* ================= v38 组件型植物辅助 ================= */

/* 舞王召唤伴舞（v50）：在舞王身边 4 个槽位各生成一只伴舞。
 * 原作 DancingComponent.SpawnDancer 槽位（相对舞王 grid 位置）：
 *   槽 0 = 上一行同 x        槽 1 = 下一行同 x
 *   槽 2 = 同行 x - 1.25 格  槽 3 = 同行 x + 1.25 格
 * （1.25 格 = gridSizeX * 1.25，原作用「舞王脚底往前/往后 1.25 格」放伴舞，
 *   让 4 只伴舞把舞王围成一个菱形，而不是四只叠在同一格。）
 * 行越界（第 0 行往上 / 第 4 行往下）的槽位不生成；x 偏移不越草坪边。
 * 伴舞生成为独立的 backup 类型僵尸，带 rise_t（出土动画），
 * 出土期间不啃食、原地不动（对应 RiseComponent.Rise 1.5s）。 */

/* 原始卡池分类：备用物资只抽取白卡和原版卡、价格不超过 100，
 * 且（v306 起）排除所有升级替换卡 —— 它们必须坐在底座上，白送也种不下去。 */
typedef struct { const char *bank, *category, *name; } PacketCategoryEntry;
#include "orig/td_packet_categories.h"
static int s_drop_catalog[TD_PLANT_COUNT];
static int s_drop_catalog_n = -1;
static void ensure_drop_catalog(void) {
    if (s_drop_catalog_n >= 0) return;
    s_drop_catalog_n = 0;
    for (int i = 0; i < TD_PLANT_COUNT; ++i) {
        const TowerDefensePlantRow *d = &TD_PLANTS[i];
        if (d->cost < 0 || d->cost > 100) continue;
        /* v306（用户 2026-11-15）：所有升级替换卡一律不进备用物资卡池。
         * 判据直接查 s_upgrade_base[] / s_dual_base[] 的公开查询，不另写名单，
         * 以后新增升级卡自动生效。注意这两个接口收的是 1-based type。 */
        if (pb_is_upgrade_plant(i + 1)) continue;
        { int dual_n = 0; if (pb_dual_bases(i + 1, &dual_n)) continue; }
        for (unsigned j = 0; j < sizeof(PACKET_CATEGORY_ENTRIES)/sizeof(PACKET_CATEGORY_ENTRIES[0]); ++j) {
            const PacketCategoryEntry *e = &PACKET_CATEGORY_ENTRIES[j];
            if (!strcmp(e->bank,"Total") &&
                (!strcmp(e->category,"White") || !strcmp(e->category,"Original")) &&
                !strcmp(e->name,d->saveName)) {
                s_drop_catalog[s_drop_catalog_n++] = i + 1;
                break;
            }
        }
    }
}

static void drop_packet_pickup(BattlePlantsContext *ctx, int r, int c) {
    ensure_drop_catalog();
    if (!s_drop_catalog_n) return;
    int n = (int)ctx->effects->rndf(0.0f, (float)s_drop_catalog_n);
    if (n < 0) n = 0;
    if (n >= s_drop_catalog_n) n = s_drop_catalog_n - 1;
    battle_world_spawn_packet(ctx->world, s_drop_catalog[n],
        cell_cx(c) + ctx->effects->rndf(-20.0f,20.0f), cell_cy(r), 15.0f);
}

/* 植物死亡时的生成钩子（原作 DestroySet / death_explode 一族）。
 * 目前：备用物资掉卡、**只有** 僵尸坚果（WallnutZ.cs:144 DestroySet）出友方巨人。
 * v87：以前这里用 pb_is_ally_spawn() 兜底，整套 Z 系列都会在死亡时白送一只
 * 巨人 —— 原作只有 WallnutZ override 了 DestroySet，已收窄到单株。
 * ⚠ 只挂在「被啃死」路径；被铲掉（玩家主动）不触发——原作铲子走
 * dig 路径，语义上玩家不该为铲掉奖励物白拿一只巨人。 */
/* ================= v125 亡语事件（DestroySet 一族）=================
 * 表在 gameplay/plant_behavior.c 的 DEATH_EVENTS[]（20 株 + VIP 坚果），这里只分派。
 * 唯一入口是下面 plant_death_spawn()，也就是 plant_destroy() 跑亡语的那条路：
 * 被啃 / 被砸 / 被碾 / 被子弹打死。铲除、覆盖、变形、自爆引信走完都不经过。
 *
 * 「原地接替」为什么要排队：plant_destroy() 在 used 归零**之前**跑亡语，
 * 此刻同格槽位还占着，plant_place_init 的占位检查会把新株挡掉。所以这类
 * 亡语只登记 DeathRespawn，由 battle_plants_update() 开头消费。
 */

/* 全场冰冻（原作 CreateColdEffect）：3 秒冻结 + 20 伤害 + Frozen 音。
 * 冰壳 / 寒冰炸弹 / 寒冰地刺的亡语和冰菇王 / 寒光菇的收尾是同一段逻辑
 * （原作都调 TowerDefenseCharacter.CreateColdEffect），统一走这里，
 * 不要再各写一份循环。
 *
 * v154：原作 CreateColdEffect(camp) 遍历 GetCampTarget(camp)，判据是
 * `item.camp != camp`（TowerDefenseManager.cs:851）——只打**敌方**。
 * 被魅惑的僵尸 camp 已翻成 PLANT（BuffHypnoses.Enter():226），是友军，
 * 既不该被冻，也不该吃那 20 点伤害。移植版此前按「所有僵尸」扫，
 * 于是寒冰菇/冰菇王会把己方魅惑僵尸一起冻住并打掉血。 */
/* v147：sun_each > 0 时，每只**真的被冻住**的僵尸再各掉一颗 sun_each
 * 阳光（寒光菇的 eventList，口径见 plant_behavior.c::pb_freeze_sun）。
 * 顺序照原作 [Forzen -> Hurt -> SunCreate]：先冻、再扣血、最后掉阳光；
 * 位置取僵尸自身而不是格心（SunCreate 用的是 target 的逻辑坐标），
 * 垂直偏移沿用僵尸产阳光的 cell_cy(row)-10。 */
/* v175：强冰冻事件入队（寒冰菇 / 寒冰炮等全场 Frozen 触发时调用）。
 * 单调序号 + 最近 FREEZE_EVENT_RING 次的触发时刻（g.t），供海洋星按 5 秒
 * 窗口、寒冰磁力菇按序号读取。 */
static void battle_freeze_event_push(BattlePlantsContext *ctx) {
    Game *w = ctx->world;
    if (!w) return;
    int seq = ++w->freeze_event_seq;
    int h = w->freeze_event_head;
    w->freeze_event_ring[h] = seq;
    w->freeze_event_time[h] = w->t;
    w->freeze_event_head = (h + 1) % FREEZE_EVENT_RING;
}

/* v175 的「按最近 5 秒冻结事件给海洋星连发」已按用户要求废弃（2026-11-10）：
 * 海洋星现在与杨桃一致、固定五向齐发，不再统计冻结事件。 */

static void cold_effect_all_ex(BattlePlantsContext *ctx, int sun_each) {
    if (!ctx || !ctx->world || !ctx->effects) return;
    counter_classic_boss_balls(ctx->world, BOSS_BALL_FIRE, -1);
    audio_sfx_play("Frozen");
    int any_frozen = 0;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        /* GetCampTarget 的完整判据是 `!die && !nearDie && camp != camp`：正在
         * 演死亡动画的不再吃冰冻/伤害，也不再掉寒光菇的阳光。寒光土豆雷
         * 尤其需要这条 —— 它自己的 1800 爆炸伤害先结算，被炸死的触发者
         * 不能又冻一次还掉一颗阳光。 */
        if (!z->used || z->dying || z->hypno) continue;
        /* 原作的 CreateSnowEventList() 是 [EventForzen(3s) -> EventHurt(20)
         * -> 调用方追加的事件（寒光菇的 SunCreate）]，三者对同一个 target
         * **顺序各跑一次**。免疫位只在 EventForzen 那一层拦（BuffComponent
         * 直接拒绝挂 buff），Hurt 照常执行。
         *
         * v191：冻结判定改走通用免疫表 —— 死灵法师 / 骷髅 / 机器人这些
         * unUseBuffFlags 里带 FROZEN 的也不再被寒冰菇冻住；气球飞行时
         * （unUseBuffFlags=6）照旧不冻。
         *
         * 用户 2026-11-10 明确：**免疫的话阳光也不给** —— 阳光是挂在这记
         * 冻结上的奖励，没冻住就不该产。所以 SunCreate 与冻结同条件；
         * 20 点伤害是和免疫位无关的 EventHurt，照吃。 */
        int targetable = !z->air;
        /* 伤害可能把僵尸打死并回收槽位，产阳光的位置必须先取下来。 */
        float sx = z->x;
        int srow = z->row;
        int frozen_ok = targetable && !zombie_buff_immune(z, TD_BUF_FROZEN);
        if (frozen_ok) { z->freeze = 3.0f; any_frozen = 1; }
        plant_deal_damage(ctx, z, 20.0f, ctx->effects->damage_zombie);
        if (frozen_ok && sun_each > 0)
            battle_world_spawn_sun(ctx->world, sx, cell_cy(srow) - 10.0f, sun_each);
    }
    if (any_frozen) battle_freeze_event_push(ctx);   /* v175：入队强冰冻事件 */
}

static void cold_effect_all(BattlePlantsContext *ctx) {
    cold_effect_all_ex(ctx, 0);
}

/* ---- 深寒 / 冷系友军影响（用户 2026-11-11）----------------------------
 * 对全场**所有植物实体**结算伤害与冷冻状态。参数是按株给的一组数值：
 *   damage     友军伤害（雪花寒冰菇 40 / 寒冰菇王 60，其余 0）
 *   freeze_sec 完全静止秒数（寒冰菇王 1s）
 *   cold_sec   强冷冻秒数（攻速 x0.5）
 *   weak_sec   弱冷冻秒数（攻速 x0.75，6号路灯花同款）
 * 遍历口径与 battle_zombies.c 的 zombie_try_coldfield() 一致：全格全槽。
 *
 * 护盾去重：TD_SLOT_SURROUND 的壳若已被同格宿主认领，plant_apply_damage
 * 会把伤害重定向到宿主，而宿主自己在本循环里还要结算一次 —— 不跳过的
 * 话一株植物会挨两遍。这里只跳过「有宿主的壳」的**伤害**，冷冻状态照挂；
 * v137 允许单独种在空地上的孤壳没有宿主，仍按独立植物全额结算。
 *
 * 顺序：先挂状态再打伤害。伤害可能当场打死这株并回收槽位，先挂状态
 * 就不会往已失效的实体上写；打死后状态随销毁一起清掉。
 */
static void plants_deep_cold(BattlePlantsContext *ctx, float damage,
                             float freeze_sec, float cold_sec, float weak_sec) {
    if (!ctx || !ctx->world || !ctx->effects) return;
    Game *w = ctx->world;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                Plant *p = &w->plants[r][c][sl];
                if (!p->used) continue;
                int imm = pb_deep_cold_immune(p->type);
                /* v340：烈焰毁灭菇的 5 秒冷冻免疫窗口内，任何来源的减速 /
                 * 冰冻都不挂（伤害仍按下面的口径结算）。 */
                if (!(imm & PB_DEEPCOLD_IMMUNE_STATE) && !plant_cold_guard_active(p)) {
                    /* 取较长的一份（Refresh 语义），别让后一次短冷冻
                     * 把前一次 20s 强冷冻覆盖成 10s。 */
                    if (freeze_sec > 0.0f && p->freeze < freeze_sec) p->freeze = freeze_sec;
                    if (cold_sec > 0.0f && p->cold_t < cold_sec) p->cold_t = cold_sec;
                    if (weak_sec > 0.0f && p->cold_weak_t < weak_sec) p->cold_weak_t = weak_sec;
                }
                if (damage <= 0.0f || (imm & PB_DEEPCOLD_IMMUNE_DAMAGE)) continue;
                if (p->slot == TD_SLOT_SURROUND) {
                    int bound = 0;
                    for (int k = 0; k < TD_SLOT_COUNT; k++) {
                        const Plant *host = &w->plants[r][c][k];
                        if (host != p && host->used && host->shield == p->type) {
                            bound = 1; break;
                        }
                    }
                    if (bound) continue;
                }
                plant_apply_damage(w, p, damage, PLANT_HURT_BITE, ctx->effects);
            }
        }
    }
}

/* 「深寒!!」屏幕拟声字：只有雪花寒冰菇与寒冰菇王触发。
 * 与 cold_screen_flash 分开，是因为寒光菇 / 普通寒冰菇 / 寒冰倭瓜
 * 也有冰蓝闪，但用户只要这两株出字。 */
static void deep_cold_text(BattlePlantsContext *ctx) {
    if (!ctx || !ctx->world) return;
    ctx->world->deep_cold_txt_t = DEEP_COLD_TXT_SEC;
}

/* v191：冷效果附带的冰蓝屏闪（用户 2026-11-10 要求）。
 * 与毁灭菇的紫闪同一套表演（0.5s 线性衰减 + 四分衰减震屏），只有颜色换成蓝。
 * scale 只调染色峰值，不调震屏：1.0 = 标准，COLD_FLASH_WEAK = 寒冰炮那种
 * 「一局要打好几十发」的弱化版。
 *
 * 刻意不放进 cold_effect_all_ex 里自动触发 —— 调用它的路径要分强度，
 * 逐个显式调用比在公共函数里猜调用方更清楚。当前四处：
 *   寒冰菇类植物本体（雪花寒冰菇 / 冰菇王 / 寒光菇 / 寒冰菇） 1.0
 *   冰壳 / 寒冰炸弹 / 寒冰地刺亡语（PB_DEATH_COLD）          1.0
 *   寒光土豆雷引爆                                           1.0
 *   寒冰炮落点（battle_plants_cold_all）                     0.5 */
static void cold_screen_flash(BattlePlantsContext *ctx, float scale) {
    if (!ctx || !ctx->world) return;
    ctx->world->cold_flash_t = COLD_FLASH_SEC;
    ctx->world->cold_flash_scale = scale;
}

/* v164：寒冰炮落点的全场冰冻（对外入口）。
 * v191：附带弱化版冰蓝屏闪 —— 炮是常规输出手段，一局要打几十发，
 * 满强度闪屏会糊脸，所以染色峰值只取一半（COLD_FLASH_WEAK）。 */
void battle_plants_cold_all(Game *world, const BattlePlantEffects *effects) {
    if (!world || !effects) return;
    BattlePlantsContext ctx = {world, effects};
    cold_effect_all(&ctx);
    cold_screen_flash(&ctx, COLD_FLASH_WEAK);
}

/* 亡语掉卡：按卡池名抽一张**数据表里真实存在**的植物卡。
 * spec 写法（与 DEATH_EVENTS[] 的注释一致）：
 *   "<bank>/<category>"  bank 精确匹配，category = "*" 不限稀有度
 *   "@<prefix>"          按植物名前缀取（罐子一类的「同家族随机」）
 * min_cost / max_cost 传 -1 表示不限（升值豆用来筛「更贵的卡」）。
 * 卡池有 2400+ 行而 TD_PLANTS 只有 351 株 —— 不按 pb_type_of_name() 过滤
 * 就会抽出名字对不上、种下去是空卡的条目。 */
/* v380（用户）：礼物盒（抽奖盒子）双特性需要的过滤位。
 *   DEATH_PICK_ADVENTURE 只留「冒险模式里能获得的植物」（app_plant_obtainable）
 *   DEATH_PICK_ELEMENT   只留冰 / 火系植物（不会被骄阳莲叶烧灼） */
#define DEATH_PICK_ADVENTURE 1
#define DEATH_PICK_ELEMENT   2
static int death_pick_type_ex(BattlePlantsContext *ctx, const char *spec,
                              int min_cost, int max_cost, int filters) {
    static int picks[512];
    int n = 0;
    if (!ctx || !ctx->effects || !spec) return 0;
    const char *slash = strchr(spec, '/');
    size_t blen = slash ? (size_t)(slash - spec) : strlen(spec);
    const char *cat = slash ? slash + 1 : "*";
    int any_cat = (strcmp(cat, "*") == 0);
    int prefix_mode = (blen > 0 && spec[0] == '@');
    for (unsigned i = 0; i < sizeof(PACKET_CATEGORY_ENTRIES) / sizeof(PACKET_CATEGORY_ENTRIES[0]); i++) {
        const PacketCategoryEntry *e = &PACKET_CATEGORY_ENTRIES[i];
        if (!any_cat && strcmp(e->category, cat)) continue;
        int hit;
        if (prefix_mode) hit = !strncmp(e->name, spec + 1, blen - 1);
        else hit = (strlen(e->bank) == blen && !strncmp(e->bank, spec, blen));
        if (!hit) continue;
        int t = pb_type_of_name(e->name);
        if (t <= 0) continue;
        if (filters & DEATH_PICK_ADVENTURE) {
            if (!app_plant_obtainable(TD_PLANTS[t - 1].saveName)) continue;
        }
        if (filters & DEATH_PICK_ELEMENT) {
            const char *pn = TD_PLANTS[t - 1].saveName;
            if (!plant_is_fire_element(pn) && !plant_is_ice_element(pn)) continue;
        }
        int cost = TD_PLANTS[t - 1].cost;
        if (min_cost >= 0 && cost < min_cost) continue;
        if (max_cost >= 0 && cost > max_cost) continue;
        /* 同一株会在多个卡池里重复出现（@前缀模式会跨池命中），
         * 不去重等于给重复项加权。n 很小（<300），线性查一遍够用。 */
        int dup = 0;
        for (int k = 0; k < n; k++) if (picks[k] == t) { dup = 1; break; }
        if (dup) continue;
        if (n < (int)(sizeof(picks) / sizeof(picks[0]))) picks[n++] = t;
    }
    if (n <= 0) return 0;
    return picks[(int)(ctx->effects->rnd() % (unsigned)n)];
}

static int death_pick_type(BattlePlantsContext *ctx, const char *spec,
                           int min_cost, int max_cost) {
    return death_pick_type_ex(ctx, spec, min_cost, max_cost, 0);
}

/* v380（用户）礼物盒（抽奖盒子 PlantPresentBox / PresentBoxGreen）亡语抽卡：
 *   ① 只随机出「冒险模式里能获得的植物」（复用 app_plant_obtainable 的获取途径表）；
 *   ② 礼物盒种在骄阳莲叶上时，只随机出冰 / 火系植物（它们不会被烧灼）。
 * ②的骄阳莲叶按「同格任意槽位有 PlantSunPad」认。 */
int battle_plants_pick_present_box(const BattlePlantEffects *effects,
                                   const char *spec, const Game *world, int r, int c) {
    BattlePlantsContext ctx = {NULL, effects};
    int filters = DEATH_PICK_ADVENTURE;
    if (world && r >= 0 && r < world->rows && c >= 0 && c < COLS) {
        for (int s = 0; s < TD_SLOT_COUNT; ++s) {
            const Plant *q = &world->plants[r][c][s];
            if (!q->used || q->type < 1 || q->type > TD_PLANT_COUNT) continue;
            const TowerDefensePlantRow *qd = &TD_PLANTS[q->type - 1];
            if (qd->saveName && !strcmp(qd->saveName, "PlantSunPad")) {
                filters |= DEATH_PICK_ELEMENT;
                break;
            }
        }
    }
    return death_pick_type_ex(&ctx, spec, -1, -1, filters);
}

/* 卡池表由 battle_plants.c 独占（模仿坚果同样使用该表），
 * 新亡语 TU 只调用挑选接口，避免 Vita 的 rodata 重复一份 2400+ 条表。 */
int battle_plants_pick_death_type(const BattlePlantEffects *effects,
                                  const char *spec, int min_cost, int max_cost) {
    BattlePlantsContext ctx = {NULL, effects};
    return death_pick_type(&ctx, spec, min_cost, max_cost);
}

/* ================= v138 一次性咖啡豆（Crumble）=========================
 * 原作 TowerDefensePlantCoffeebean 挂 ExplodeComponent，参数取自 pck：
 *   explodeUse           = false      —— 不造成任何伤害
 *   explodeAnimeClips    = "Crumble"  —— 崩解成灰的演出
 *   explodeAnimeTimeScale= 2.0        —— 1.16667s 的剪辑按 2 倍速播 ≈ 0.583s
 * 流程：播完 Crumble -> CompleteExplode() -> OnExplode 事件 -> Coffeebean.Explode()
 *       （唤醒同格）-> DestorySet 消失。
 * 移植版此前只在落位时唤醒一次，之后把它当普通植物留在 AIR 槽里：不崩解、
 * 不消失，要等僵尸啃掉才走亡语 —— 表现就是「豆子先变成灰烬，然后才唤醒」，
 * 而一次性路径（EXPLODE / TIMEOUT）又根本跑不到亡语。
 * 这里补上「崩解播完就消失」这一段：计时到点 plant_destroy(TIMEOUT)，
 * 唤醒交给 plant_destroy() 入口的唤醒类亡语，严格早于 used 归零。
 *
 * v140 扩充为「崩解豆子表」：太阳神咖啡豆（SunGodBean）的 ExplodeComponent
 * 参数与咖啡豆逐字段相同（pck 的 TowerDefensePlantSunGodBeanExplodeDefinition.res
 * 实测 explodeUse=false / explodeAnimeClips="Crumble" / explodeAnimeTimeScale=2.0），
 * 只是剪辑更长：clips['Crumble'] = 帧 17..41（25 帧 @12fps = 2.08333s）÷ 2.0
 * ≈ 1.0417s。它此前完全没有出口 —— 不崩解、不消失、也不爆炸，就静静占着
 * AIR 槽，所以「种在蘑菇上 → 唤醒」这条原作表现整条缺失（唤醒与全场产阳光
 * 都挂在 Explode() 上，见 PB_DEATH_SUN_ALL）。 */
#define PB_COFFEE_CRUMBLE_TIME 0.583f
#define PB_SUNGOD_CRUMBLE_TIME 1.0417f
/* v375 魅惑咖啡豆：Crumble 帧 9..23（15 帧 @12fps）÷ explodeAnimeTimeScale 2.0 = 0.625s */
#define PB_HYPNO_CRUMBLE_TIME 0.625f
/* v382 禁忌咖啡豆：pck TabooBean.res clips['Crumble'] = 帧 14..28（15 帧 @12fps），
 * TowerDefensePlantTabooBeanExplodeDefinition.explodeAnimeTimeScale = 2.0 → 0.625s。 */
#define PB_TABOO_CRUMBLE_TIME 0.625f
/* v157 落位停顿（依据原版 PVZ-XPLAT 逆向，**不是杂交版**）：
 * Plant.cpp:416 SEED_INSTANT_COFFEE 落位设 mDoSpecialCountdown = 100；
 * 游戏逻辑 100Hz（SexyAppBase.cpp:291 mSyncRefreshRate = 100）→ 1.0s。
 * Plant.cpp:2610 每帧递减、归零才 DoSpecial()（唤醒同格 + 播 anim_crumble），
 * 这 1 秒里只播 anim_idle。杂交版 pck 的 ExplodeComponent 没有这段前置
 * 停顿（种下即 Crumble），移植版此前照它实现，所以「一落地立刻化灰、太快」。 */
#define PB_COFFEE_HOLD_TIME 1.0f

static int coffee_once_type(void) {
	static int cached = -1;
	if (cached < 0) cached = pb_type_of_name("PlantCoffeebean");
	return cached;
}

static int sungod_once_type(void) {
	static int cached = -1;
	if (cached < 0) cached = pb_type_of_name("PlantSunGodBean");
	return cached;
}

static int hypno_once_type(void) {
	static int cached = -1;
	if (cached < 0) cached = pb_type_of_name("PlantHypnoBean");
	return cached;
}

/* v380（用户）：成长咖啡豆 —— 与普通咖啡豆同一套「停顿 1s 后化灰消失」节奏。 */
static int growbean_once_type(void) {
	static int cached = -1;
	if (cached < 0) cached = pb_type_of_name("PlantGrowCoffeebean");
	return cached;
}

/* v382（用户报「禁忌咖啡豆无法正确爆炸」）：禁忌咖啡豆也是崩解豆 ——
 * 原作挂 ExplodeComponent（explodeAnimeClips=Crumble, timeScale=2.0,
 * explodeUse=false），播完 Crumble 才 Explode()。此前它既不在崩解表里，
 * 也没有对应的 PB_DEATH 亡语，所以种下去既不化灰也不触发效果。 */
static int taboo_once_type(void) {
	static int cached = -1;
	if (cached < 0) cached = pb_type_of_name("PlantTabooBean");
	return cached;
}

/* 崩解时长（秒）；0 = 不是崩解型豆子，不进那一段分支。
 * 秒数与 plant_visual_action.c 的 Crumble 条目同源：那里的 fps 略高于
 * 剪辑源帧率，保证销毁那一帧仍停在灰烬末帧，不会先闪回待机。 */
static float once_bean_crumble_time(int type) {
	if (type <= 0) return 0.0f;
	if (type == coffee_once_type()) return PB_COFFEE_CRUMBLE_TIME;
	if (type == sungod_once_type()) return PB_SUNGOD_CRUMBLE_TIME;
	if (type == hypno_once_type()) return PB_HYPNO_CRUMBLE_TIME;
	if (type == growbean_once_type()) return PB_COFFEE_CRUMBLE_TIME;
	if (type == taboo_once_type()) return PB_TABOO_CRUMBLE_TIME;
	return 0.0f;
}

/* 落位停顿（秒）；0 = 无停顿、直接化灰。只给原版就有的普通咖啡豆加：
 * 太阳神咖啡豆 SunGodBean 是杂交版独创、原版无对应物，用户明确要求按
 * 「原版逆向（不是杂交版）」修，因此它保持原来的节奏不动。 */
static float once_bean_hold_time(int type) {
	if (type <= 0) return 0.0f;
	if (type == coffee_once_type()) return PB_COFFEE_HOLD_TIME;
	if (type == growbean_once_type()) return PB_COFFEE_HOLD_TIME;
	return 0.0f;
}

/* ================= v127 睡眠 / 金卡 / 封印卡 共用动作 =====================
 * 四条留口共用这一层：WakeUp 是三个咖啡豆类植物都要调的动作，入睡则由
 * 所有「把植物放到格子上」的路径共用。玩法分支只负责"什么时候调"。
 *
 * v130 收口：asleep 置 1 只走 plant_apply_day_sleep()；清 0 只走
 * plant_wake_one()（唤醒者）或金卡落位（新株不入睡）。睡眠不自减、不随
 * 冻结/时间恢复。v131 起唤醒者 = 反编译里带 WakeUp() 的 16 个植物：
 * v127 的 3 个豆子走各自既有挂点，其余 13 个走 pb_wake_rule() 总表。
 * 表外没有任何东西能清 asleep。 */

/* ---- v141 阳光豆 / 咖啡伞的「同格有咖啡就不睡」---------------------------
 * 原作 SleepComponent.CanSleep()（SleepComponent.cs:452 起）除了昼夜，还有一条
 * 常驻判定：
 *     if (definition.coffeePreventsSleep && character.cell.HasCoffee(camp)) {
 *         result = false;
 *         if (flag) character.buff.DeleteBuff(text);   // 身上有 Sleep buff 也当场删
 *     }
 * 而 TowerDefenseCellInstance.HasCoffee(cell:1834) 的判据**不是**名字里带咖啡，
 * 是 `character.instance.physiqueTypeFlags & 8`（CHARACTER_PHYSIQUE_TYPE.COFFEE）。
 * td_plant.h 里这一位在各株之间并不一致，这正是两种手感的分界：
 *     PlantSunBean        阳光豆      physique = 8   -> 它在格子里，那格就睡不着
 *     PlantCoffeeleaf     咖啡伞      physique = 8   -> 同上
 *     PlantCoffeebean     咖啡豆      physique = 0   -> 不参与，只能靠 Explode() 唤醒
 *     PlantCoffeebeanSale 促销豆      physique = 0
 *     PlantMoonGodBean    月神咖啡豆  physique = 0
 * 所以「咖啡豆化灰播完才唤醒」与「阳光豆种在蘑菇上蘑菇就醒」在原作本来就是
 * 两条不同路径，不是同一件事的两种写法。移植版此前只做了前者（plant_destroy
 * 入口的唤醒类亡语），后者一条都没做 —— 阳光豆种在睡着的蘑菇上，蘑菇照睡。
 *
 * 对应到原作的上层行为：往格子里放任何角色都会 ScheduleSleepEnvironmentRefresh()
 * （TowerDefenseCellInstance.cs:371 / 673 / 1401），延后一帧把该格所有角色重跑
 * 一次 CanSleep()。移植版 asleep 只在落位时定一次，所以拆成两半覆盖两个顺序：
 *   · 先有咖啡、后落睡眠植物 -> plant_apply_day_sleep() 里判一次（见下）
 *   · 先有睡眠植物、后落咖啡 -> battle_plants_on_placed() 主动唤醒同格
 * 原作在咖啡植物被移除后会重算、让蘑菇重新睡回去；移植版 asleep 不自增，铲掉
 * 阳光豆后蘑菇保持醒着 —— 有意简化，免得玩家看到蘑菇莫名又睡过去（原作那边
 * instance.wakeUp 一旦置真也永久不再入睡）。 */
#define PB_PHYS_COFFEE 0x008

static int cell_has_coffee(const Game *w, int r, int c, const Plant *self) {
	if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return 0;
	for (int s = 0; s < TD_SLOT_COUNT; s++) {
		const Plant *q = &w->plants[r][c][s];
		if (q == self || !q->used) continue;
		if (q->type < 1 || q->type > TD_PLANT_COUNT) continue;
		if (TD_PLANTS[q->type - 1].physiqueTypeFlags & PB_PHYS_COFFEE) return 1;
	}
	return 0;
}

/* v203：这一格有没有活着的骄阳睡莲（PlantSunPad）。
 * 骄阳睡莲"温暖植物"，同格植物免疫冻结；判定必须含睡莲自己 ——
 * 否则它被冻住后 plant_update_one 会在冻结分支 early-return，救不了自己。 */
static int cell_has_sunpad(const Game *w, int r, int c) {
	if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return 0;
	for (int s = 0; s < TD_SLOT_COUNT; s++) {
		const Plant *q = &w->plants[r][c][s];
		if (!q->used || q->type < 1 || q->type > TD_PLANT_COUNT) continue;
		if (strcmp(TD_PLANTS[q->type - 1].saveName, "PlantSunPad") == 0) return 1;
	}
	return 0;
}

/* 白天入睡：SleepComponentDefinition.daySleepValue = "Day"，名单是 pck 里
 * 带 sleep 动画的 24 株（pb_sleeps_at_day）。任何落位路径都得过这里 ——
 * 否则用模仿卡 / 保龄球变出来的蘑菇会绕开咖啡豆直接醒着。 */
int battle_plants_dark_sleep(const TowerDefenseLevelConfig *level,int type){
    /* v318：天亮后（6-14 终波切白天图）不再有深夜入睡。
     * 原判据只看关卡原始 map，Dave6_20 的 darkness 恒为 240，
     * 会令天亮后新种的植物继续睡。统一改用运行期地图。 */
    if (!battle_map_is_night(level)) return 0;
    if ((!battle_is_dave_chapter_six(level) && battle_night_darkness(level)<=0) ||
        type<1 || type>TD_PLANT_COUNT) return 0;
    const TowerDefensePlantRow *d=pdef(type);
    if(!d || (d->physiqueTypeFlags&8))return 0;
    if (battle_is_dave_chapter_six(level)) {
        if (plant_is_fire_element(d->saveName) || plant_is_ice_element(d->saveName) ||
            pb_freeze_immune(type) || strstr(d->saveName,"Coffee") ||
            !strcmp(d->saveName,"PlantPot") || !strcmp(d->saveName,"PlantWaterPot") ||
            !strcmp(d->saveName,"PlantLilyPad") || !strcmp(d->saveName,"PlantLilyPadMagic"))
            return 0;
    } else if (battle_night_sleep_exempt(d->saveName,d->cnName)) return 0;
    PbWakeRule wake;
    if(pb_wake_rule(type,&wake))return 0;
    return 1;
}
static void plant_apply_day_sleep(Game *w, Plant *p) {
	if (!w || !p || !p->used) return;
    /* Judge an Imitater after it becomes the chosen plant, not its disguise. */
    if(p->imitater_target>0)return;
	if (!(w->is_day && pb_sleeps_at_day(p->type)) &&
        !(!w->izm_mode && battle_plants_dark_sleep(g_level,p->type))) return;
	/* v141：这一格已经躺着咖啡类（阳光豆 / 咖啡伞）就不入睡 —— 原作
	 * CanSleep() 的 HasCoffee 分支，详见上面 cell_has_coffee 的注释。 */
	if (cell_has_coffee(w, p->row, p->col, p)) return;
    if (!w->izm_mode && battle_is_dave_chapter_six(g_level) &&
        battle_plants_dark_sleep(g_level,p->type)) {
        p->night_frost_t = NIGHT_FROST_SEC;
        return;
    }
	p->asleep = 1;
}

/* v214：骄阳豌豆射手（PlantSunPeashooter）落位即睡。
 * 与蘑菇的白天睡眠不同 —— 它**不分昼夜**，只要是新种下的就睡；
 * IZM（我是僵尸）里植物全是预置的、场上没有天空阳光，睡了就醒不来，故跳过。
 * 唤醒规则见 sunpea_wake_tick()：天上掉的阳光 / 同格骄阳睡莲 /
 * 附近小猫向日葵的环绕小向日葵，都要等 1 秒才醒；咖啡豆等既有唤醒源
 * 仍走 plant_wake_one()，落位/化灰那一刻直接醒，没有延迟。
 *
 * v283（维护者 2026-11-14）：「让骄阳仙人掌机制和骄阳豌豆一样，必须被天上
 * 掉下来的阳光叫醒，或者被小猫向日葵叫醒，或者下面是骄阳莲叶也可以被叫醒。」
 * 于是把 PlantSunCactus 并进同一份名单 —— 落位即睡 / 三种吸收式唤醒 /
 * 咖啡豆直唤 / 模仿者变身同样入睡，全部走下面同一套代码，不另起一份实现。 */
static void plant_apply_sungun_sleep(Game *w, Plant *p) {
    if (!w || !p || !p->used) return;
    if (w->izm_mode) return;
    if (!plant_is_solar_sleeper(pdef(p->type)->saveName)) return;
    p->asleep = 1;
    battle_plant_mote_release_claim(w, p);
    p->sunwake_t = 0.0f;
    p->sunwake_sun = 0;
}

/* 原作 TowerDefenseCharacter.cs:5676 → buff.DeleteBuff("Sleep")。
 * 移植版睡眠就是 Plant.asleep 一位，清掉即唤醒。
 * v128：只有真的「睡 -> 醒」才起 0.75s 的 PlayWakeTween 补间；重复唤醒
 * 同一株时不重置演出，也不会给本来醒着的植物凭空来一下。
 * 调用者白名单（场上唯一能清 asleep 的路径）共 16 个植物，分两批：
 *   v127 既有 3 个豆子（带降价 / 阳光 / GOLD 卡副作用，不能重复触发）：
 *     PlantCoffeebean       同格，种下 + 死亡（PB_DEATH_WAKE_CELL）
 *     PlantCoffeebeanSale   同格，PreSpawn + 死亡（PB_DEATH_COST_DOWN）
 *     PlantSunGodBean       全场，崩解播完后销毁即触发（PB_DEATH_SUN_ALL，
 *                           v140 起才有崩解出口；此前根本没有销毁时机）
 *   v131 新增 13 个：见 plant_behavior.c 的 WAKE_SOURCES[]，
 *     由 wake_dispatch() 按 on_place / on_death / periodic 统一执行纯唤醒。
 * 金卡（sd->gold）走的是「落位时不入睡」，不经过这里；魔术豆 30s 复原
 * 在 v128 改成全量存档写回，睡着封印的回来仍睡着，也不经过这里。 */
static void plant_wake_one(Game *w, Plant *p) {
	if (!p || !p->used) return;
	/* v152：催眠蹦极造成的沉睡是**永久**的（用户口径：无论是不是蘑菇，
	 * 咖啡豆也唤不醒），只有被偷走才结束。所有唤醒源都从这里进，挡一次就够。 */
	if (p->hypno_sleep) return;
	if (p->asleep) p->wake_t = PLANT_WAKE_TOTAL;
	/* v214：骄阳豌豆射手被咖啡豆等既有唤醒源直接叫醒时，把没走完的吸收
	 * 倒计时和锁定引用一起清掉 —— 那枚阳光 / 小向日葵留在场上给玩家捡，
	 * 不能让它挂着一个随时会被阳光池复用的旧下标。 */
	if (p->sunwake_t > 0.0f) {
        /* Coffee or a second wake source cancels this Mote without destroying it. */
        battle_plant_mote_release_claim(w, p);
		p->sunwake_t = 0.0f;
		p->sunwake_sun = 0;
	}
	p->asleep = 0;
    p->night_frost_t = 0.0f;
}

static void plant_wake_cell(Game *w, int r, int c, const Plant *self) {
	if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return;
	for (int s = 0; s < TD_SLOT_COUNT; s++) {
		Plant *q = &w->plants[r][c][s];
		if (q != self) plant_wake_one(w, q);
	}
}

static void plant_wake_all(Game *w) {
	if (!w) return;
	for (int r = 0; r < w->rows; r++)
		for (int c = 0; c < COLS; c++)
			for (int s = 0; s < TD_SLOT_COUNT; s++)
				plant_wake_one(w, &w->plants[r][c][s]);
}

/* v131：表驱动的统一唤醒出口。all=1 走全场（Apple / CoffeeBlover /
 * MoonGodBean），否则同格且排除自己 —— cell.characterList 里的大多数豆子
 * 都不该把自己这个即将销毁的角色再唤醒一次。 */
static void wake_dispatch(Game *w, int r, int c, const Plant *self, int all) {
	if (all) plant_wake_all(w);
	else plant_wake_cell(w, r, c, self);
}

/* 促销豆 CoffeebeanSale.PreSpawn(cs:58) / Explode(cs:91)：
 * 同格每个「其它植物」WakeUp + packet.ChangeCostAdd(changeCost)；
 * ChangeCostAdd 返回 false（费用已降到底）或魅惑态 → 补 50 阳光。
 * 移植版没有植物魅惑态，只做「降不动就补阳光」这一半。
 * PreSpawn 与 Explode 是同一段逻辑，所以种下时和死亡时都调这里。 */
static int coffee_sale_effect(Game *w, int r, int c, const Plant *self) {
	if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return 0;
	int compensated = 0;
	for (int s = 0; s < TD_SLOT_COUNT; s++) {
		Plant *q = &w->plants[r][c][s];
		if (!q->used || q == self) continue;
		plant_wake_one(w, q);
		int changed = 0;
		for (int i = 1; i < P_KIND_COUNT; i++) {
			Seed *sd = &w->seeds[i];
			if (sd->plant_type != q->type) continue;
			if (sd->cost > 0) {
				sd->cost -= 25;      if (sd->cost < 0) sd->cost = 0;
				sd->base_cost -= 25; if (sd->base_cost < 0) sd->base_cost = 0;
				changed = 1;
			}
			break;
		}
		if (!changed) {
			/* 原作 SunCreate(50) / BrainSunCreate(50)；移植版统一普通阳光。 */
			battle_world_spawn_sun(w, cell_cx(c), cell_cy(r) - 6.0f, 50);
			compensated++;
		}
	}
	return compensated;
}

/* 太阳神咖啡豆 SunGodBean.Explode(cs:53)：把卡槽 + 传送带里除自己外的
 * 每张卡 Cover 成 GOLD；已是 GOLD 的叠加一层（ChangePacket.count++）。
 * 移植版没有 packet override / spawnEvent，用 Seed.gold 层数表示，
 * 实际效果在「用这张卡种下时」结算（battle_plants_on_placed）。 */
static void gold_mark_all_seeds(Game *w, int own_type) {
	if (!w) return;
	for (int i = 1; i < P_KIND_COUNT; i++) {
		Seed *sd = &w->seeds[i];
		if (sd->plant_type <= 0 || sd->plant_type == own_type) continue;
		if (sd->gold < 8) sd->gold++;
	}
}

/* ---- 魔术咖啡豆：封印 / 复原 -------------------------------------------- */
static int s_magic_tag = 1;

/* v128：snap 指向封印瞬间的 Plant / Zombie 实体，整块拷进存档。
 * 用 memcpy 而不是逐字段列举，是为了让以后新加的组件状态自动进存档。 */
static void magic_restore_push(Game *w, int packet_slot, int tag,
                               int is_plant, int type, int row, int col, int slot,
                               float x, const void *snap) {
	if (!w || !snap) return;
	for (int i = 0; i < MAGIC_RESTORE_MAX; i++) {
		MagicRestore *m = &w->magic_restore[i];
		if (m->used) continue;
		memset(m, 0, sizeof(*m));
		m->used = 1; m->packet_slot = packet_slot; m->tag = tag;
		m->is_plant = is_plant; m->type = type;
		m->row = row; m->col = col; m->slot = slot; m->x = x;
		memcpy(&m->snap, snap,
		       is_plant ? sizeof(m->snap.plant) : sizeof(m->snap.zombie));
		m->timer = MAGIC_RESTORE_TIME;
		return;
	}
	/* 队列满：放弃复原，卡仍归玩家（与"用掉卡"同结果），不扩池。 */
}

/* 每帧消费。卡被玩家用掉（plant_consume_card 把 used=0）或槽被复用
 * （spawn_packet 的 memset 把 magic_tag 清 0）⇒ 取消计划，角色永久消失；
 * 30s 到了卡还在 ⇒ 撤卡 + 原地重建角色（原作 RestoreCardTarget）。
 * v128：重建后不是补几个字段，而是把整块角色存档写回（ApplySavedState）。 */
static void magic_restore_consume(Game *w, float dt, const BattlePlantEffects *fx) {
	if (!w) return;
	for (int i = 0; i < MAGIC_RESTORE_MAX; i++) {
		MagicRestore *m = &w->magic_restore[i];
		if (!m->used) continue;
		int idx = m->packet_slot - 1;
		Packet *pk = (idx >= 0 && idx < PACKET_POOL_MAX) ? &w->packets[idx] : NULL;
		if (!pk || !pk->used || pk->magic_tag != m->tag) { m->used = 0; continue; }
		m->timer -= dt;
		if (m->timer > 0.0f) continue;
		/* 到期还原：先撤卡（原作会 Release 掉正被选中的那张）。 */
		pk->used = 0;
		if (w->selected_packet == m->packet_slot) w->selected_packet = 0;
		if (m->is_plant) {
			if (m->row >= 0 && m->row < w->rows && m->col >= 0 && m->col < COLS) {
				int sl = pb_slot_of(m->type);
				if (sl < 0 || sl >= TD_SLOT_COUNT) sl = TD_SLOT_GROUND;
				/* v137 特例：魔术豆复原不允许在空地上还原出孤壳。
				 * v128 的「整块 Plant 存档回写」会绕过落位门禁，所以
				 * 在撤卡之后、回写之前直接取消这次复原。 */
				if (sl == TD_SLOT_SURROUND &&
				    !battle_plant_cell_has_shield_host(w, m->row, m->col)) {
					m->used = 0;
					continue;
				}
				Plant *dst = &w->plants[m->row][m->col][sl];
				if (!dst->used) {
					battle_actions_preplant(w, m->type, m->row, m->col);
					Plant *np = &w->plants[m->row][m->col][sl];
					if (np->used && np->type == m->type) {
						/* v128 全量回写：血量 / 护盾 / 冻结 / 加速 / 成长 /
						 * 各类组件计时 / 动画进度 / die_stage / asleep /
						 * wake_t 一次性全回来，不再只补 hp。 */
						*np = m->snap.plant;
                        plant_sprite_new_instance(np);
						np->used = 1;
						np->row = m->row; np->col = m->col; np->slot = sl;
                        /* Restored plant is a new life. Its 30-second-old
                         * Mote ownership/claim may refer to recycled slots. */
                        np->mote_identity = 0;
                        np->sunwake_mote_generation = 0;
                        np->sunwake_mote = 0;
                        np->sunwake_sun = 0;
                        np->sunwake_t = 0.0f;
						/* 跨实体的代际句柄 30 秒后必然失效或指向别人，
						 * 连带清掉「进行中的一次性动作」，避免卡死。 */
						np->bite_pending = 0;
						np->bite_target = (ZombieHandle){0};
						np->magnet_pull_t = 0.0f;
						/* v208：磁力土豆雷的吸附目标从单只改成最多 4 只的数组，
						 * 回写时整组清空（句柄 30 秒后必然失效）。 */
						memset(np->magnet_pull_target, 0, sizeof(np->magnet_pull_target));
						np->magnet_pull_count = 0;
						np->squash_phase = 0;
						np->squash_elapsed = 0.0f;
						np->squash_target = (ZombieHandle){0};
						np->roll_pending = 0;
					}
				}
			}
		} else if (fx && fx->spawn_zombie && m->type > 0) {
			int zi = fx->spawn_zombie(m->type, m->row, m->x);
			if (zi >= 0 && zi < ZOMBIE_COUNT) {
				Zombie *z = &w->zombies[zi];
				/* 槽位复用后身份必须取新值：子弹 / 窝瓜靠 generation
				 * 辨认目标，把存档里的旧 generation 写回来会误伤。 */
				uint64_t new_gen = z->generation;
				*z = m->snap.zombie;   /* 护甲阶段 / buff / 计时 / 动画全量 */
				z->generation = new_gen;
				z->used = 1;
				z->row = m->row;
				z->x = m->x;
				/* 舞王 / 伴舞的代际句柄同样不能跨 30 秒复活：指向的
				 * 僵尸早已消失或换了身份，留着会让新僵尸去追旧目标。 */
				for (unsigned k = 0;
				     k < sizeof(z->dancer_slots) / sizeof(z->dancer_slots[0]); k++)
					z->dancer_slots[k] = (ZombieHandle){0};
				z->dancer_owner = (ZombieHandle){0};
				z->dancer_hold = 0;
			}
		}
		m->used = 0;
	}
}

/* ---- v208 坑洞坚果：塌坑 + 埋掉本格其它植物 ----------------------------
 * 维护者 2026-11-10：「坑道坚果，被铲掉或者死亡时，会在地上留下一个大坑，
 * 并摧毁该格子里的所有植物（可以复用毁灭菇死亡的效果）」。
 *
 * 「复用毁灭菇」在这里落成两件事：
 *   ① 弹坑本身直接用毁灭菇那套 GridItem —— battle_world_add_crater()，
 *      180 秒寿命、同格禁种（battle_actions 里 battle_world_crater_at 挡
 *      种植）、draw_craters 画同一张 crater 贴图。既有池、既有渲染，不加新东西。
 *   ② 「摧毁该格所有植物」用 REPLACE 死法 —— 和升值豆 / 魔术咖啡豆同口径，
 *      被埋掉的植物不跑自己的亡语（否则套在向日葵上会连爆一地阳光卡）。
 * self 是正在死亡 / 正在被铲的那一株：它的 used 还是 1，必须跳过，
 * 不然 plant_destroy 会在同一次销毁里跑两遍它的亡语。 */
void battle_plants_wallnuthole_pit(Game *w, int r, int c, Plant *self) {
    if (!w) return;
    if (r < 0 || r >= w->rows || c < 0 || c >= COLS) return;
    battle_world_add_crater(w, r, c);
    for (int slot = 0; slot < TD_SLOT_COUNT; slot++) {
        Plant *q = &w->plants[r][c][slot];
        if (!q->used || q == self) continue;
        if (q->type < 1 || q->type > TD_PLANT_COUNT) continue;
        plant_destroy(w, q, PLANT_DIE_REPLACE, NULL);
    }
    /* 泥土塌陷声（sfx_pcm_table 里已有的 DirtRise，无新素材）。 */
    audio_sfx_play("DirtRise");
}

/* v380（用户）成长咖啡豆的 Explode 结算：唤醒同格 + 成长表（TD_PLANT_GROW）
 * 里的植物立即长成。与 plant_update_grow 的自然长成口径一致：置 grown、
 * 补 hp_add、grow_anim 归零启动 1 秒体型补间；不在表里的植物不受影响。 */
static void grow_cell_effect(Game *w, int r, int c, Plant *self) {
	if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return;
	plant_wake_cell(w, r, c, NULL);
	for (int s = 0; s < TD_SLOT_COUNT; ++s) {
		Plant *q = &w->plants[r][c][s];
		if (!q->used || q == self) continue;
		if (q->type < 1 || q->type > TD_PLANT_COUNT || q->grown) continue;
		PbGrow gw;
		if (!pb_grow(q->type, &gw)) continue;
		q->grown = 1;
		q->grow_anim = 0.0f;
		q->grow_timer = gw.grow_time;
		if (gw.hp_add > 0.0f) { q->max_hp += gw.hp_add; q->hp += gw.hp_add; }
	}
}

/* 亡语分派。p 已经在本帧被判定死亡（hp <= 0），但 used 仍为 1 —— 所以
 * 这里能安全读 p->row/col/type/grown，也能"顺便"读同格其它植物。 */
static void death_event_run(BattlePlantsContext *ctx, Plant *p, int r, int c,
                            const PbDeathEvent *ev) {
    Game *w = ctx->world;
    if (!w || !p || !ev || !ctx->effects) return;
    /* 常规奖励/召唤/接替由独立事件 TU 结算；魔术豆与冻结保留旧生命期。 */
    if (battle_plant_death_event_try(w, ctx->effects, p, r, c, ev)) return;
    switch (ev->kind) {
    case PB_DEATH_COLD:
        cold_effect_all(ctx);
        cold_screen_flash(ctx, 1.0f);   /* v191：寒冰地刺 / 寒冰炸弹亡语的冰蓝屏闪 */
        break;
    case PB_DEATH_COST_DOWN:
        /* v127 促销豆亡语：与 PreSpawn 同一段逻辑（唤醒 + 降价 + 兜底 50 阳光）。 */
        coffee_sale_effect(w, r, c, p);
        break;
    case PB_DEATH_WAKE_CELL:
        /* 普通咖啡豆：同格所有角色 WakeUp（白天睡眠的解锁手段）。 */
        plant_wake_cell(w, r, c, NULL);
        break;
    case PB_DEATH_GROW_CELL:
        /* v380 成长咖啡豆：唤醒同格 + 成长表植物立即长成。 */
        grow_cell_effect(w, r, c, p);
        break;
    case PB_DEATH_ZOMBIE_CARD: {
        /* v127 魔术咖啡豆（MagicBean.Explode, cs:56）：PickTarget 优先同格
         * 僵尸，否则退而取同格植物；skipDestroySet 式移除，生成一张卡，
         * 30s 内没被玩家用掉就原地满状态还原（RestoreCardTarget, cs:112）。 */
        Zombie *z = NULL;
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *q = &w->zombies[i];
            if (!q->used || q->dying || q->hypno) continue;
            if (q->row != r || zombie_col(q->x) != c) continue;
            z = q; break;
        }
        int t = death_pick_type(ctx, "Total/White", -1, -1);
        if (t <= 0) break;
        if (!battle_world_spawn_packet(w, t, cell_cx(c), cell_cy(r),
                                       MAGIC_RESTORE_TIME + 1.0f)) break;
        /* spawn_packet 不返回槽位，按「life 比复原计时长 + 还没打标记」认领。 */
        int slot = -1;
        for (int i = 0; i < PACKET_POOL_MAX; i++) {
            Packet *pk = &w->packets[i];
            if (pk->used && pk->plant_type == t && pk->magic_tag == 0 &&
                pk->life > MAGIC_RESTORE_TIME) { slot = i; break; }
        }
        if (slot < 0) break;
        int tag = ++s_magic_tag;
        if (tag <= 0) { s_magic_tag = 1; tag = 1; }
        w->packets[slot].magic_tag = tag;
        if (z) {
            /* v128：整只僵尸（护甲 / buff / 动画相位 / 各类计时）原样存档。 */
            magic_restore_push(w, slot + 1, tag, 0, z->type, z->row, c, -1,
                               z->x, z);
            z->used = 0;   /* skipDestroySet：不走死亡结算、不掉币、不播音效 */
        } else {
            Plant *q = NULL; int qs = -1;
            for (int k = 0; k < TD_SLOT_COUNT; k++) {
                Plant *cand = &w->plants[r][c][k];
                if (!cand->used || cand == p) continue;
                q = cand; qs = k; break;
            }
            if (!q) { w->packets[slot].used = 0; break; }
            /* v128：整株植物（成长 / 护盾 / 冷却 / 睡眠 / 亡语阶段）原样存档。 */
            magic_restore_push(w, slot + 1, tag, 1, q->type, r, c, qs,
                               0.0f, q);
            plant_destroy(w, q, PLANT_DIE_REPLACE, NULL);  /* 不跑它自己的亡语 */
        }
        break;
    }
    case PB_DEATH_SUN_ALL:
        /* v127 太阳神咖啡豆（SunGodBean.Explode, cs:53）：
         * ① 全场同阵营 WakeUp + 产阳光植物 ImmediateProduct()
         * ② 卡槽 / 传送带里除自己外的每张卡变 GOLD（已是则叠加一层）。
         *    金卡的实际效果在用卡种下时结算，见 battle_plants_on_placed。 */
        plant_wake_all(w);
        gold_mark_all_seeds(w, p->type);
        for (int rr = 0; rr < w->rows; rr++)
            for (int cc = 0; cc < COLS; cc++)
                for (int slot = 0; slot < TD_SLOT_COUNT; slot++) {
                    Plant *q = &w->plants[rr][cc][slot];
                    if (!q->used || q->type < 1 || q->type > TD_PLANT_COUNT) continue;
                    const TowerDefensePlantRow *d = &TD_PLANTS[q->type - 1];
                    if (d->produceInterval <= 0.0f || d->sunNum <= 0) continue;
                    battle_world_spawn_sun(w, cell_cx(cc), cell_cy(rr) - 10.0f, d->sunNum);
                }
        break;
    default:
        break;
    }
}

static void plant_death_spawn(BattlePlantsContext *ctx, Plant *p, int r, int c) {
    (void)ctx;
    if (pb_is_packet_drop(p->type)) drop_packet_pickup(ctx, r, c);
    if (pb_ally_death_gargantuar(p->type))
        battle_plant_summon_ally_named(ctx->world, ctx->effects, "ZombieGargantuar", r, c, 0.5f);
    /* v125：DestroySet 一族（DEATH_EVENTS[]，20 株 + VIP 坚果）。
     * 只在这里挂一次 —— 上表里没有的植物连查表都不会命中，零额外开销。 */
    PbDeathEvent ev;
    if (pb_death_event(p->type, &ev)) {
        /* v138：唤醒类亡语已经在 plant_destroy() 入口前置执行过（见
         * battle_plants_death_wake_early），这里跳过，免得一次性豆子
         * 重复降价 / 重复产阳光。 */
        if (ev.kind != PB_DEATH_WAKE_CELL && ev.kind != PB_DEATH_COST_DOWN &&
            ev.kind != PB_DEATH_SUN_ALL && ev.kind != PB_DEATH_TABOO_CELL)
            death_event_run(ctx, p, r, c, &ev);
    }
    /* v302：缠绕灯草 DestroySet() 的「致命拖拽」。不进 DEATH_EVENTS 表，
     * 因为它要读本格是否水面 + 攻击组件目标列表，表驱动项装不下。 */
    if (p->type > 0 && !strcmp(pb_save_name(p->type), "PlantPlanternTanglekelp"))
        battle_plant_lantern_tangle_death(ctx->world, ctx->effects, g_level, p, r, c);
}

/* 并列弹幕的独立随机源（原作 RandfRange(200,800) 每颗独立随机）。
 * 单独用一个 LCG，不污染主 ctx->effects->rnd() 的确定性序列。 */
static unsigned s_burst_rng = 0x5EED1234u;
static float burst_randf(BattlePlantsContext *ctx, float lo, float hi) {
    (void)ctx;
    s_burst_rng = s_burst_rng * 1664525u + 1013904223u;
    float t = (float)(s_burst_rng >> 8) / (float)0x00FFFFFFu;
    return lo + (hi - lo) * t;
}

/* ---- 并列弹幕通用发射器（v41，projectileDataList 多弹并列统一抽象）----
 * 一次生成多颗任意角弹丸。方向由 PbVolley.dirs 描述（NULL=全圆均分 count 向），
 * 速度 speed<0 时每颗 200~800 随机（原作 RandfRange）。弹种/dmg/air_hit
 * 由调用侧按植物行补全（proj/dmg/air_hit 字段在本函数内覆盖为最终值）。
 * v37 豌豆炸弹爆发 / v38 狂野机枪扇形 / v38 豌豆许愿池径向都收敛到这里。 */
/* Both launchers below accept projected screen coordinates. A freely aimed
 * impact also needs an explicit altitude: aiming lower on the same tile is
 * movement in lane depth, not a request to fire underground. */
static void fire_volley_at_z(BattlePlantsContext *ctx, float bx, float by, int row, float launch_z,
                           const PbVolley *v, int proj, float dmg, int air_ok, int weak) {
    if (!v || proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    /* dirs==NULL = 全圆均分 count 向（360*i/count 度）。
     * count=36 时与旧版写死的 i*10 度逐像素等价（樱桃豌豆 / 豌豆炸弹不变）；
     * 豌豆许愿池改成 27 向后自动均分成每 13.333 度一颗。 */
    int cnt = (v->dirs == NULL && v->count <= 0) ? 36 : v->count;
    for (int i = 0; i < cnt; i++) {
        float deg = (v->dirs == NULL)
            ? 360.0f * (float)i / (float)cnt : v->dirs[i];
        float ang = deg * 3.14159265f / 180.0f;
        float sp = (v->speed < 0.0f)
            ? S(burst_randf(ctx, 200.0f, 800.0f)) : v->speed;
        for (int j = 0; j < BULLET_COUNT; j++) {
            if (ctx->world->bullets[j].used) continue;
            Bullet *b = &ctx->world->bullets[j];
            memset(b, 0, sizeof(*b));
            vampire_tag_shot(ctx, b);
            b->used = 1;
            b->row = row;
            b->ptype = proj;
            b->dmg = dmg;
            b->dir = 1;
            b->air_hit = air_ok;
            b->frozen_weak = weak;   /* v175：弱冰冻弹（海洋星）命中挂弱冰冻 */
            b->pierce = v->pierce;
            b->angle = 1;
            b->x = bx;
            b->y = by;
            b->fly_z = launch_z;
            b->vx = cosf(ang) * sp;
            b->vy = sinf(ang) * sp;
            b->hit_radius = v->hit_radius;
            b->life = v->life;
            b->lifetime_limited = 1; /* explicit legacy volley timer; source parity pending */
            break;
        }
    }
}

static void fire_volley_at(BattlePlantsContext *ctx, float bx, float by, int row,
                           const PbVolley *v, int proj, float dmg, int air_ok, int weak) {
    fire_volley_at_z(ctx,bx,by,row,projectile_launch_z(row,by),v,proj,dmg,air_ok,weak);
}

/* ---- v301：单发任意角弹丸（巫师南瓜 / 魔法睡莲） ----------------------
 * 和 fire_volley_at 的区别：这个只发一颗，方向按 (dx,dy) 现算，并且把
 * Bullet 指针交回调用方 —— 两株新魔法植物都要在读一下「这一颗是谁的」
 * 之后才能定命中行为（变形 / 整格冲击），而不是靠弹种名反查。
 * 速度沿用 pb_shot 的口径（世界单位，投手/直射弹都这么传），
 * 命中半径/寿命由调用方给。 */
static Bullet *plant_spawn_bullet_angled(BattlePlantsContext *ctx, float bx, float by,
                                        int row, int proj, float dmg, float speed,
                                        float dx, float dy, float hit_radius,
                                        float life, int air_ok) {
    if (!ctx || proj <= 0 || proj >= TD_PROJECTILE_COUNT) return NULL;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f) { dx = 1.0f; dy = 0.0f; len = 1.0f; }
    for (int j = 0; j < BULLET_COUNT; j++) {
        if (ctx->world->bullets[j].used) continue;
        Bullet *b = &ctx->world->bullets[j];
        memset(b, 0, sizeof(*b));
        vampire_tag_shot(ctx, b);
        b->used = 1;
        b->row = row;
        b->ptype = proj;
        b->dmg = dmg;
        b->camp = BULLET_CAMP_PLANT;   /* 显式写，别依赖 memset 的 0 恰好等于常量 */
        b->dir = 1;
        b->air_hit = air_ok;
        b->angle = 1;
        b->x = bx;
        b->y = by;
        b->fly_z = projectile_launch_z(row, b->y);
        b->vx = dx / len * speed;
        b->vy = dy / len * speed;
        b->hit_radius = hit_radius;
        b->life = life;
        b->lifetime_limited = 1;
        return b;
    }
    return NULL;
}

/* 以格中心为出膛点的常规入口（豌豆炸弹 / 狂野机枪 / 豌豆许愿池）。 */
static void fire_volley(BattlePlantsContext *ctx, int r, int c, const PbVolley *v,
                        int proj, float dmg, int air_ok) {
    if (!v) return;
    /* 同一轮弹幕共享爆心的世界高度；方向角只作用在草坪平面内。 */
    float by = terrain_cell_shot_y(ctx->world,r,c) - v->spawn_dy
               - S(plant_fire_lift_at(ctx->world, r, c));
    fire_volley_at(ctx, terrain_cell_cx(r,c), by, r, v, proj, dmg, air_ok, v->weak);
}

/* ---- v185：原版杨桃五方向（PVZ-XPLAT-main/src/Lawn/Plant.cpp:911
 *   Plant::StarFruitFire()）--------------------------------------------
 * 原版一次开火生成 5 颗 PROJECTILE_STAR，全部按 3.33 像素/逻辑帧
 * （逻辑 100Hz，见 SexyAppBase.cpp:291）的物理速度直飞，方向是：
 *   i=0  mVelX=-3.33,         mVelY= 0             -> 正左   180 度
 *   i=1  mVelX= 0,            mVelY=+3.33          -> 正下   +90 度
 *   i=2  mVelX= 0,            mVelY=-3.33          -> 正上   -90 度
 *   i=3  mVelX=cos30*3.33,    mVelY=+sin30*3.33    -> 右下   +30 度
 *   i=4  mVelX=cos30*3.33,    mVelY=-sin30*3.33    -> 右上   -30 度
 * 注意：不是「正右 + 四个斜角」，原版是往身后打一颗、上下各一颗、
 * 右前方斜 30 度各一颗。杂交版的杨桃系各有自己的方向配置，这里按用户
 * 要求统一回这套原版口径。
 *
 * 移植此前把这 6 株当成 shotCount=5 / checkAllLine=1 的「5 条水平车道
 * 全向右」（lane -2..+2），弹道与原版完全不同。现在只替换发射方向：
 * 弹种、伤害、弹速、开火节奏与动画全部沿用各株原有数据，索敌仍走
 * 原有的全场射线 + 下方补的 zombie_anywhere 兜底。
 *
 * 复用 v37 的任意角弹道（Bullet.angle=1 / update_angle 的 2D 线段命中），
 * 因此斜向弹能真正打到上下相邻行，正左那颗能打到身后的僵尸。
 * 精确 saveName 匹配，其它星类变体（流星、杨桃三线、杨桃保护伞等）不受影响。 */
static const char *const k_starfruit_five_names[] = {
    "PlantStarfruit", "PlantSeaStar", "PlantFeverStar",
    "PlantStarCaltrop", "PlantStarRobot", "PlantPotatoStar",
};
/* 角度制：0 度 = 正右，正角 = 向下（屏幕 y 向下），fire_volley_at 用 cos/sin 换算。 */
static const float k_starfruit_five_dirs[5] = {
    180.0f, 90.0f, -90.0f, 30.0f, -30.0f
};

static int is_starfruit_five(const char *name) {
    if (!name) return 0;
    for (unsigned i = 0; i < sizeof(k_starfruit_five_names) / sizeof(k_starfruit_five_names[0]); i++)
        if (strcmp(name, k_starfruit_five_names[i]) == 0) return 1;
    return 0;
}

static void fire_starfruit_five(BattlePlantsContext *ctx, int r, int c,
                                Plant *p, const TowerDefensePlantRow *d) {
    PbShot shot;
    int ptype = p->type;
    if (!pb_shot(ptype, &shot)) return;
    int proj = d->projectile;
    if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    PbVolley v;
    memset(&v, 0, sizeof(v));
    v.proj = proj;
    v.dmg = d->projectileDamage > 0.0f ? d->projectileDamage : 20.0f;
    v.air_hit = pb_shot_can_hit_air(ptype);
    v.spawn_dy = 0.0f;
    v.hit_radius = shot.hitRadius > 0.0f ? shot.hitRadius : 20.0f;
    v.life = 4.0f;
    v.dirs = k_starfruit_five_dirs;
    v.speed = shot.speed;   /* 各株原弹速，不硬改手感 */
    /* 用户 2026-11-10：海洋星改为与杨桃完全一致的五向齐发 —— 放弃 v175 的
     * 「平时只发 1 枚、遇冻结事件再连发」，也不再参考杂交版原作。子弹仍是
     * 它自己的冰弹：weak=1 挂弱冰冻，弹种/伤害/弹速沿用各株原数据。 */
    v.count = 5;
    v.weak = (!strcmp(pdef(ptype)->saveName, "PlantSeaStar")) ? 1 : 0;
    /* 与 fire_bullet_proj 一致：屋顶关的格子有 y 偏移。
     * v228：还有底座挂载抬高，五向弹幕共用同一个出膛点。 */
    float by = terrain_cell_shot_y(ctx->world,r,c) - S(plant_fire_lift_at(ctx->world, r, c));
    fire_volley_at(ctx, terrain_cell_cx(r,c), by, r, &v, proj, v.dmg, v.air_hit, v.weak);
}

/* 豌豆许愿池：v-next 起 fireInterval=2.5s、27 向全圆弹幕（均分，每 13.333 度）。
 * 是否发射由 comp_radial_try 的索敌结果决定（v-next 起不再无条件）。
 * 原作 PeaWell.Timeout("Fire")：每 3s、for i in 0..35：FromAngle(i*10 度)
 * x 速度 200，出膛高度 = 地面+10，checkAllOverride=true（碰撞全屏物理判定，
 * 不分行）。间隔/颗数是用户 2026-11-10 指定的**主动偏离**，见 td_plant.h
 * 数据表与 pb_volley 表；原作资料注释保留在 plant_behavior_overrides.h。
 * Pea collisionFlags=1：地面弹，打不到气球。 */
static void fire_radial_ring(BattlePlantsContext *ctx, int r, int c, int ptype, const TowerDefensePlantRow *d) {
    (void)ctx;
    int proj = d->projectile;
    if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    int air_ok = pb_shot_can_hit_air(ptype);
    float dmg = d->projectileDamage > 0.0f ? d->projectileDamage : 20.0f;
    /* v41：走通用并列弹幕发射器（全圆 count 向，速度 200） */
    PbVolley v;
    if (!pb_volley(ptype, &v)) return;
    fire_volley(ctx, r, c, &v, proj, dmg, air_ok);
}

/* 狂野机枪射手：5 连发扇形。
 * 原作 WildPeaFireComponentDefinition.res：
 *   checkRayResources 5 条（0 / ±7.5 / ±15 度），fireProjectileList 5 条
 *   dir 覆写（-15/-7.5/0/7.5/15），弹丸 catapultHeight=400（抛射），
 *   弹种 Pea 20 伤、fireInterval=2.0。
 * 移植版用 v37 任意角弹道直接喷扇形（直弹近似抛射弧，
 * ±15 度的弹自然飞进相邻行，跨行命中由 angle 分支结算）。 */
static void fire_fan(BattlePlantsContext *ctx, int r, int c, int ptype, const TowerDefensePlantRow *d) {
    (void)ctx;
    PbShot shot;
    if (!pb_shot(ptype, &shot)) return;
    int proj = d->projectile;
    if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    int air_ok = pb_shot_can_hit_air(ptype);
    float dmg = d->projectileDamage > 0.0f ? d->projectileDamage : 20.0f;
    /* v41：走通用并列弹幕发射器（5 向扇形，速度取 pb_shot） */
    PbVolley v;
    if (!pb_volley(ptype, &v)) return;
    v.speed = shot.speed;
    if (shot.hitRadius > 0.0f) v.hit_radius = shot.hitRadius;
    fire_volley(ctx, r, c, &v, proj, dmg, air_ok);
}

/* 魔法石坚果 CastHaste()：给全场植物上 5 秒「攻速 x3」的 coffee buff。
 * 原作 TowerDefensePlantMagicStoneNut.cs:113
 *   timeScaleValue = 3.0, time = 5.0
 * 只对 IsMagicPhysique 生效；本引擎没有 physique 分类，暂对全场生效。 */
static void cast_haste(BattlePlantsContext *ctx) {
    (void)ctx;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                Plant *q = &ctx->world->plants[r][c][sl];
                if (q->used) q->haste = 5.0f;
            }
}

/* ---- 豌豆炸弹爆发弹幕（v37，PB_EXP_BURST）----
 * 原作 TowerDefenseProjectileEffectCherryPea.AttackCreateAsync：
 *   for wave in 0..num(10):
 *     TryPrepareProjectileBurstPositionByConfig(..., 10.0, 爆心, ...)
 *     for i in 0..35:
 *       dir = Vector2.FromAngle(i * 10 度)      全向 36 向
 *       spd = random.RandfRange(200, 800)       每颗独立随机
 *       SpawnPreparedProjectileBurstItem(dir * spd, ...)
 *     await PhysicsFrame                        波间仅 1 物理帧（~16ms）
 *   弹种 = BuildTemplateConfig("Pea", "Default") 普通豌豆
 *   （PeaDefault: collisionFlags=1 打不到空中，20 伤，命中消失）。
 *
 * 移植差异：原作 10 波在 10 个物理帧内发完（0.16s），弹幕形态上
 * 近似于同时喷出，这里一次性生成全部 360 颗，不再建波次状态机。
 * 每发伤害取覆写表的 hurt 字段（默认 20）——想调强弱改那一个数。 */

static int pea_proj_index(BattlePlantsContext *ctx) {
    (void)ctx;
    for (int i = 1; i < TD_PROJECTILE_COUNT; i++)
        if (strcmp(TD_PROJECTILES[i].name, "Pea") == 0) return i;
    return 0;
}

static void apply_explode_burst(BattlePlantsContext *ctx, const PbExplode *ex, int r, int c, int air_ok, int ptype) {
    (void)ctx;
    static int cached_pea = -1;
    if (cached_pea < 0) cached_pea = pea_proj_index(ctx);
    if (cached_pea == 0) return;
    /* v41：走通用并列弹幕发射器（36 向 x 10 波，速度 200~800 随机）。
     * 豌豆炸弹的 volley 参数在 pb_volley 表里（speed=-1 表示随机）。 */
    PbVolley v;
    if (pb_volley(ptype, &v)) {
        v.dmg = ex->hurt > 0.0f ? ex->hurt : 20.0f;
        /* 豌豆炸弹 PeaDefault collisionFlags=1：地面豌豆打不到气球 */
        for (int wave = 0; wave < 10; wave++)
            fire_volley(ctx, r, c, &v, cached_pea, v.dmg, air_ok);
        return;
    }
    /* 兜底（不应走到）：保留原硬编码语义。屋顶偏移照 fire_volley 补上，
     * 否则万一 pb_volley 表缺项，弹幕又会浮在坡面上方。 */
    float bx = terrain_cell_cx(r,c);
    /* v228：兜底弹幕也按同一口径抬（原作参数 10.0 之外再叠底座）。 */
    float by = cell_cy(r) - S(10.0f) - S(plant_fire_lift_at(ctx->world, r, c))
               + S(roof_dy_col(ctx->world, c)+terrain_dy_cell(r,c));   /* 出膛抬升（原作参数 10.0） */
    for (int wave = 0; wave < 10; wave++) {
        for (int i = 0; i < 36; i++) {
            float ang = (float)i * 10.0f * 3.14159265f / 180.0f;
            float sp = S(burst_randf(ctx, 200.0f, 800.0f));
            for (int j = 0; j < BULLET_COUNT; j++) {
                if (ctx->world->bullets[j].used) continue;
                Bullet *b = &ctx->world->bullets[j];
                memset(b, 0, sizeof(*b));
                vampire_tag_shot(ctx, b);
                b->used = 1;
                b->row = r;
                b->ptype = cached_pea;
                b->dmg = ex->hurt > 0.0f ? ex->hurt : 20.0f;
                b->dir = 1;
                b->air_hit = air_ok;
                b->angle = 1;
                b->x = bx;
                b->y = by;
                b->fly_z = projectile_launch_z(r, by);
                b->vx = cosf(ang) * sp;
                b->vy = sinf(ang) * sp;
                b->hit_radius = 20.0f;
                b->life = 4.0f;
                b->lifetime_limited = 1; /* preserve the existing temporary burst policy */
                break;
            }
        }
    }
}

/* ---- v162b 豌豆大炮落点散射（豌豆炸弹）-------------------------------
 * 原作 Prefab/ProjectileEffect/PeaCobCannonExplode/
 *      TowerDefenseProjectileEffectPeaCobCannonExplode.cs:34
 *   _Ready(): CreateExplode(pos, (1.5,1.5), Eventlist[ExplodeHurt 1800]);
 *             AttackCreateAsync();     // 继承自 TowerDefenseProjectileEffectCherryPea
 * AttackCreateAsync（CherryPea.cs:60）：
 *   num = 10 波，每波 36 个方向（FromAngle(i*10 度)），
 *   速度 RandfRange(200,800)、波间隔 1 物理帧，
 *   弹种 = BuildTemplateConfig("Pea","Default") 普通豌豆（20 伤、打不到气球）。
 * 和豌豆炸弹（PlantCherryPea）共用上面那个发射器，只有两处不同：
 *   爆心不在格中心（炮弹落在哪里就从哪里喷），以及波数/伤害取本函数的常量。 */
void battle_plants_pea_bomb(Game *world, float x, float y, int row) {
    if (!world) return;
    BattlePlantsContext ctx = {world, NULL};
    int proj = pea_proj_index(&ctx);
    if (proj <= 0) return;
    PbVolley v = { proj, 20.0f, 0, 0, 10.0f, 20.0f, 4.0f, 36, NULL, -1.0f };
    /* 出膛高度 = 爆心向上 10 世界单位（TryPrepareProjectileBurstPositionByConfig
     * 的 height 参数）。 */
    const float by = y - S(v.spawn_dy);
    const float launch_z = projectile_launch_z(row, terrain_shot_y_x(world,row,x) - S(v.spawn_dy));
    for (int wave = 0; wave < 10; wave++)
        fire_volley_at_z(&ctx, x, by, row, launch_z, &v, proj, v.dmg, 0, v.weak);
}

/* ---------------- 近战 / 范围攻击的公共判定 ----------------
 *
 * AttackComponent 的两种检测口径（AttackComponent.cs:1102）：
 *   UsesGridArea = false -> checkShapeResources（矩形/胶囊像素框）
 *   UsesGridArea = true  -> SetCheckAreaGridRadius(radius)，
 *                           以自身格为中心 ±radius 格
 * 忧郁菇家族走后者（Vector2I.One -> 3x3）。
 *
 * checkLine（原作 TargetingChecksLine）：
 *   0 -> 跨行搜索（AOE，忧郁菇就属于这种）
 *   1 -> 只打本行（土豆雷这类接触触发型）
 */
static int melee_in_range(BattlePlantsContext *ctx, const PbMelee *ml, int r, int c, const Zombie *z) {
    (void)ctx;
    if ((ml->checkLine || ml->smash) && z->row != r) return 0;
    /* v380（用户）：辣椒大炮菇（TD_AF_MELEE_ALL）可以打到一整行 ——
     * 本行内不分距离全部命中，其它行不碰。 */
    if (ml->allRow) return z->row == r;
    if (ml->gridCols > 0 || ml->gridRows > 0) {
        int zc = terrain_zombie_col(z->row,z->x);
        return (abs(zc - c) <= ml->gridCols) &&
               (abs(z->row - r) <= ml->gridRows);
    }
    {
        const float px = terrain_cell_cx(r,c);
        /* Height is not lane depth. The same row on a slope stays in range;
         * an adjacent row does not become closer just because it is raised. */
        const float py = cell_cy(r);
        if (ml->stress_cross) {
            float dx=fabsf(z->x-px);
            float dy=fabsf(cell_cy(z->row)-py);
            /* Six original segments form a horizontal and vertical cross.
             * A small horizontal tolerance accounts for zombie body width. */
            return (z->row==r && dx<=S(6.5f*CELL_W)+S(30.0f)) ||
                   (dx<=S(30.0f) && dy<=S(6.5f*CELL_H));
        }
        /* v193：射程按原版 Plant.cpp:5266 恢复（推导见文件头 v193 注释）。
         * 杂交版 .tres 的线段 b=(100,0) 只有 1.25 格，实测「只剩一格」；
         * 右端换成 S(360) 世界单位 ≈ 4.25 格，左端 -S(30) 仍是
         * 「正在啃它的僵尸也吃雾」的容差，不要收紧。 */
        if (ml->forward == 2) {
            float dx = z->x - px;
            return dx >= -S(30.0f) && dx <= S(2000.0f);
        }
        /* v306 全息激光坚果：只打身前 width 像素（表里 160 = 两格），
         * 身后只留 S(30) 容差给「正在啃它的僵尸」。
         * 必须排在下面的 `if (ml->forward)` 之前 —— 3 也是真值，
         * 否则会掉进大喷菇那条固定射程。 */
        if (ml->forward == 3) {
            float dx = z->x - px;
            return dx >= -S(30.0f) && dx <= S(ml->width);
        }
        /* v325 魔法大喷菇：同一条前向线段，长度 6.0 格。
         * 同样是真值，必须排在上面的 `if (ml->forward)` 之前。
         * v371 起大海菇不再用档位 4，而是同大喷菇走下面通用 forward=1。 */
        if (ml->forward == 5) {
            float dx = z->x - px;
            return dx >= 0.0f && dx <= S(6.0f * CELL_W);
        }
        if (ml->forward) {
            float dx = z->x - px;
            return dx >= -S(30.0f) && dx <= S(FUME_REACH_RIGHT_W);
        }
        float half_w = ml->width * 0.5f;
        float half_h = ml->height * 0.5f;
        /* 纵向按整格放宽半格：形状高 33，小于格高 98 */
        return (fabsf(z->x - px) <= half_w) &&
               (fabsf(cell_cy(z->row) - py) <= half_h + CELL_H * 0.5f);
    }
}

/* ---- v195 增压大喷菇：按「实际有敌人的方向」出雾 ----------------------
 * 原作 TowerDefensePlantStressShroom.SetAttackAreaDimensions() 设了 6 段检测区
 * （0/3 是水平 6.5 格，1/2/4/5 是纵向 6.5 格），Attack() 里 Restart 的是
 * 4 个固定朝向的 GPUParticles2D（FireParticles 1~4）—— 表现就是「哪个方向
 * 有敌人，那个方向就在喷」。移植版此前只有一团朝右的雾，所以四向喷射时
 * 看起来完全不匹配（用户 2026-11-10 报）。
 * 这里不改判定（melee_in_range 的十字范围原样），只按命中僵尸的实际方位
 * 返回位掩码：bit0 右 / bit1 下 / bit2 左 / bit3 上。 */
static int stress_hit_dirs(BattlePlantsContext *ctx, const PbMelee *ml, int r, int c, int air_ok) {
    int mask = 0;
    float px = terrain_cell_cx(r,c);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        if (z->air && !air_ok) continue;
        if (zombie_underground_hidden(z) &&
            !(ml->can_hit_aquatic && zombie_aquatic_submerged(z))) continue;
        if (!melee_in_range(ctx, ml, r, c, z)) continue;
        int d;
        if (z->row == r) {
            d = (z->x >= px) ? FUME_DIR_RIGHT : FUME_DIR_LEFT;
        } else {
            d = z->row > r ? FUME_DIR_DOWN : FUME_DIR_UP;
        }
        mask |= 1 << d;
    }
    return mask;
}

/* 结算一次范围伤害（范围里**每一只**僵尸都吃一遍，原作 foreach Hurt）。
 * 跳砸型（窝瓜）按原作「压死」= 1800 灰烬伤害。
 * 返回命中的僵尸数。 */
static void magic_fume_split(BattlePlantsContext *ctx, float x, int row, int air_ok) {
    int projectile = proj_by_name("Puff");
    for (int offset = -2; offset <= 2; ++offset) {
        int destination = row + offset;
        if (destination < 0 || destination >= ctx->world->rows) continue;
        float dx = offset == 0 ? 1.0f : 0.0f;
        float dy = offset < 0 ? -1.0f : offset > 0 ? 1.0f : 0.0f;
        Bullet *spore = plant_spawn_bullet_angled(ctx, x, terrain_shot_y_x(ctx->world,destination,x),
            destination, projectile, 20.0f, S(300.0f), dx, dy,
            S(CELL_W * 0.5f), 0.4f * CELL_W / 300.0f, air_ok);
        if (spore) spore->pierce_left = 6;
    }
}

/* v371 章鱼忧郁菇：2 DPS × 3 秒 DOT；每发速度 ×0.99（可累积）。 */
#define SQUID_DOT_DPS    2.0f
#define SQUID_DOT_SEC    3.0f
#define SQUID_SLOW_STEP  0.99f

static int melee_apply(BattlePlantsContext *ctx, const PbMelee *ml, int r, int c, int air_ok) {
    (void)ctx;
    int n = 0;
    int dmg = ml->smash ? 1800 : ml->damage;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        /* 空中单位：贴地范围攻击打不到（v69b，判据见 pb_melee_can_hit_air）。 */
        if (z->air && !air_ok) continue;
        if (zombie_underground_hidden(z) &&
            !(ml->can_hit_aquatic && zombie_aquatic_submerged(z))) continue;
        if (!melee_in_range(ctx, ml, r, c, z)) continue;
        /* damageFlags=2 (HITBODY)：手持盾（铁门/梯子/报纸）不吸收，
         * 伤害绕过盾直接进本体；头戴盔（路障/铁桶）走常规先扣护甲。
         * v32 大喷菇雾气走 fume；v141 6号路灯花的 EventHurt 走 hit_body，
         * 两者共用这条穿盾路径，但 hit_body 不改范围判定。 */
        if (ml->forward == 5 && (z->dying || z->hp <= 0.0f || z->invuln_t > 0.0f ||
                                 zombie_bungi_hidden(z) || zombie_blown_hidden(z))) continue;
        /* v371：大海菇（can_hit_aquatic）改走允许水下潜水僵尸的本体伤害回调。 */
        void (*body_apply)(Zombie*,float) =
            (ml->can_hit_aquatic && ctx->effects->damage_zombie_body_aquatic)
                ? ctx->effects->damage_zombie_body_aquatic
                : ctx->effects->damage_zombie_body;
        void (*normal_apply)(Zombie*,float) =
            (ml->can_hit_aquatic && ctx->effects->damage_zombie_aquatic)
                ? ctx->effects->damage_zombie_aquatic
                : ctx->effects->damage_zombie;
        if ((ml->fume || ml->hit_body) && td_zombie_armor_is_shield(zdef(z)))
            plant_deal_damage(ctx, z, (float)dmg, body_apply);
        else if (ml->forward == 2) {
            /* Armor takes 2x, with leftover damage continuing to the body. */
            float shield = z->shield_hp > 0.0f ? z->shield_hp : 0.0f;
            float to_armor = (float)dmg > shield ? (float)dmg - shield : 0.0f;
            float bonus = z->armor_hp * 0.5f;
            if (bonus > to_armor) bonus = to_armor;
            plant_deal_damage(ctx, z, (float)dmg + bonus, ctx->effects->damage_zombie);
        } else
            plant_deal_damage(ctx, z, (float)dmg, normal_apply);
        if (ml->forward == 5) magic_fume_split(ctx, z->x, z->row, air_ok);
        /* v371 章鱼忧郁菇：每发子弹（4 连爆的每一记）造成 2 DPS DOT，
         * 并让僵尸步速乘数 ×0.99（可累积）。walk_var 是每只僵尸独立于
         * z->speed 的步速乘数，不动存档布局，且与冰冻减速天然叠乘。 */
        if (ml->squid_dot && z->used && !z->dying) {
            zombie_apply_frost_vals(z, SQUID_DOT_DPS, SQUID_DOT_SEC);
            float wv = z->walk_var > 0.0f ? z->walk_var : 1.0f;
            z->walk_var = fmaxf(0.05f, wv * SQUID_SLOW_STEP);
        }
        /* 樱桃大喷菇（BuffCherry time=3.0）：命中挂上 3 秒自爆倒计时，
         * 重复命中 time=max(3.0, 现值)，这里等价于「不满 3 秒就补满」。 */
        /* SpikeShroom balance: independent 10% chance per hit, with the source
         * Dizziness immunity and target-mask checks. Refresh, do not stack. */
        if (ml->forward == 2 && z->used && !z->dying && z->hp > 0.0f &&
            zdef(z)->mask != 0 && !(zdef(z)->mask & 2) &&
            !zombie_buff_immune(z, TD_BUF_DIZZINESS) &&
            battle_plant_effect_randf( 0.0f, 1.0f) < 0.10f)
            z->dizziness_t = 1.0f;
        if (ml->cherry && z->used && !z->air && z->cherry < 3.0f)
            z->cherry = 3.0f;
        n++;
    }
    return n;
}

/* WallnutSquash 亡语砸击（TowerDefensePlantWallnutSquash.cs 的 ToSquash deathrattle）。
 * 活着当坚果被啃；被啃死/砸死时由 battle_plant_life.c 在 plant_destroy 里调用本函数，
 * 对所在格僵尸结算一次跳砸（smash 口径，伤害固定 1800，见 melee_apply），并保留
 * roll_pending 让 WallnutSquash/Roll 动画播完，再由 battle_plants_update 的 roll
 * 消费点移除本体。fx 为空时调用方不会进来（见 battle_plant_life.c）。 */
void battle_plants_wallnutsquash_death_smash(Game *w, const BattlePlantEffects *fx,
                                            Plant *p, int r, int c) {
    if (!w || !p || !p->used || !fx) return;
    BattlePlantsContext ctx = { w, fx };
    PbMelee ml = {0};
    ml.smash    = 1;        /* 跳砸口径：伤害固定 1800（melee_apply） */
    ml.width    = 224.0f;   /* 来自 td_plant.h 的 meleeWidth（约 2.8 格） */
    ml.height   = 34.0f;    /* meleeHeight */
    ml.interval = 1.5f;
    ml.damage   = 1800;
    (void)melee_apply(&ctx, &ml, r, c, 0);   /* air_ok=0：贴地砸，不命中气球 */
    /* 保留本体播放 Roll 动画，由 plant_update 的 roll_pending 消费点移除 */
    p->visual_action.kind    = PLANT_VISUAL_ATTACK;
    p->visual_action.elapsed = 0.0f;
    p->roll_pending = 1;
    audio_sfx_play("GargantuarThump");
}

/* ---- v304 宝石炸弹的击杀彩蛋 ----------------------------------------
 *
 * 用户口径（2026-11-15）：宝石炸弹**每炸死一只僵尸**，各自独立抽 5 个 1%：
 *     掉一枚随机货币 / 再爆炸一次 / 给 50 阳光 /
 *     生成一只【友军】财主僵尸 / 一个树肥（TreeFood）
 * 另有 0.3%：若宝石炸弹【自己那一格】没有别的植物，原地长一株宝藏树桩。
 * 爆炸本体维持现状（3x3 / 1.5s / 20 伤，不是原版「同类凑 3 个消掉」）。
 *
 * 判定挂在「这一下打死」上（damage_zombie 之后比 hp/dying），不是「进了
 * 范围」—— 同一只僵尸不会被同一个彩蛋重复抽签。宝石炸弹的 ml 不带
 * fume / hit_body / 穿盾标记，所以这里直接用 damage_zombie()，与
 * melee_apply() 的默认分支完全同口径。
 *
 * 「再爆炸一次」会递归回本函数（同一范围再结算一遍，可能再打死僵尸、
 * 再抽签），因此深度封顶 JEWEL_REBLAST_MAX，避免 1% 套娃把帧时间拖爆。 */
#define JEWEL_DROP_CHANCE      0.01f    /* 掉一枚随机货币 */
#define JEWEL_REBLAST_CHANCE   0.01f    /* 再爆炸一次 */
#define JEWEL_SUN_CHANCE       0.01f    /* 给 50 阳光 */
#define JEWEL_FAT_GOLD_CHANCE  0.01f    /* 生成友军财主僵尸 */
#define JEWEL_TREEFOOD_CHANCE  0.01f    /* 一个树肥 */
#define JEWEL_STUMP_CHANCE     0.003f   /* 宝藏树桩 */
#define JEWEL_REBLAST_MAX      3        /* 连环爆炸最多再炸 3 层 */

static int  melee_apply_jewel(BattlePlantsContext*,const PbMelee*,int,int,int,Plant*,int);
static int  jewel_bomb_kill_reward(BattlePlantsContext*,Plant*,int,int,Zombie*,int,int*);

/* 这一格除了 self 之外还有没有别的植物（宝藏树桩的落位条件）。 */
static int jewel_cell_has_other_plant(Game *w, int r, int c, const Plant *self) {
    if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return 1;
    for (int s = 0; s < TD_SLOT_COUNT; s++) {
        const Plant *o = &w->plants[r][c][s];
        if (o->used && o != self) return 1;
    }
    return 0;
}

/* 0.3%：原地（= 宝石炸弹自己那一格）换成宝藏树桩。
 * 返回 1 表示 self 已被顶替 —— 调用方必须立刻收手，p 已失效。 */
static int jewel_bomb_stump_try(BattlePlantsContext *ctx, Plant *self, int r, int c) {
    if (!self || !self->used) return 0;
    if (jewel_cell_has_other_plant(ctx->world, r, c, self)) return 0;
    if (battle_plant_effect_randf( 0.0f, 1.0f) >= JEWEL_STUMP_CHANCE) return 0;
    int pt = pb_type_of_name("PlantRichwood");
    if (pt <= 0) return 0;
    return battle_actions_plant_replace(ctx->world, pt, r, c);
}

/* 一只僵尸被炸死后的抽签。返回 1 = 请求再炸一次（由 melee_apply_jewel 递归）；
 * *stump_req 置 1 = 本次结算里有僵尸抽中了宝藏树桩。 */
static int jewel_bomb_kill_reward(BattlePlantsContext *ctx, Plant *self,
                                  int r, int c, Zombie *z, int depth, int *stump_req) {
    (void)r;
    if (!ctx || !ctx->effects) return 0;
    Game *w = ctx->world;
    float zx = z->x;
    float zy = cell_cy(z->row);

    /* 1% 掉一枚随机货币：直接用财主那张必掉表（银 70 / 金 29.5 / 钻 0.5）。 */
    if (battle_plant_effect_randf( 0.0f, 1.0f) < JEWEL_DROP_CHANCE)
        (void)battle_loot_drop(w, &LOOT_TABLE_FAT_GOLD_DEATH, zx, zy, ctx->effects->rnd());

    /* 1% 给 50 阳光 */
    if (battle_plant_effect_randf( 0.0f, 1.0f) < JEWEL_SUN_CHANCE)
        battle_world_spawn_sun(w, zx, zy - 10.0f, 50);

    /* 1% 生成一只**友军**财主僵尸（走魅惑僵尸卡那条落位链路，落点在死者格）。 */
    if (battle_plant_effect_randf( 0.0f, 1.0f) < JEWEL_FAT_GOLD_CHANCE) {
        int zt = (int)(td_zombie_find("ZombieFatGold") - TD_ZOMBIE_DEFS);
        int col = grid_col_of_x(zx);
        if (col < 0) col = 0;
        if (col >= COLS) col = COLS - 1;
        if (zt >= 0 && zt < TD_ZOMBIE_DEF_COUNT && battle_actions_spawn_ally)
            (void)battle_actions_spawn_ally(w, zt, z->row, col);
    }

    /* 1% 一个树肥（禅境花园道具，上限跟商店一致 = 10） */
    if (battle_plant_effect_randf( 0.0f, 1.0f) < JEWEL_TREEFOOD_CHANCE)
        (void)app_shop_orig_grant("TreeFood", 1);

    /* 0.3% 宝藏树桩：这里只登记，替换动作等本次爆炸全部结算完再做，
     * 免得 self 在遍历中途失效。 */
    if (stump_req && battle_plant_effect_randf( 0.0f, 1.0f) < JEWEL_STUMP_CHANCE)
        *stump_req = 1;

    /* 1% 再爆炸一次（深度受限） */
    if (depth < JEWEL_REBLAST_MAX && battle_plant_effect_randf( 0.0f, 1.0f) < JEWEL_REBLAST_CHANCE)
        return 1;
    return 0;
}

/* 宝石炸弹版的范围结算：与 melee_apply() 同形，额外挂击杀彩蛋。
 * 返回 1 = self 已被宝藏树桩顶替，调用方必须立刻 return。 */
static int melee_apply_jewel(BattlePlantsContext *ctx, const PbMelee *ml,
                             int r, int c, int air_ok, Plant *self, int depth) {
    int dmg = ml->damage > 0 ? ml->damage : 20;
    int stump_req = 0;
    int reblast = 0;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        if (z->air && !air_ok) continue;
        if (zombie_underground_hidden(z)) continue;
        if (!melee_in_range(ctx, ml, r, c, z)) continue;
        int alive_before = (!z->dying && z->hp > 0.0f);
        plant_deal_damage(ctx, z, (float)dmg, ctx->effects->damage_zombie);
        if (alive_before && (z->dying || z->hp <= 0.0f))
            reblast |= jewel_bomb_kill_reward(ctx, self, r, c, z, depth, &stump_req);
    }
    if (reblast) {
        if (melee_apply_jewel(ctx, ml, r, c, air_ok, self, depth + 1)) return 1;
    }
    /* 树桩只在最外层判定一次：它是「宝石炸弹这一格」的落位，与哪只僵尸无关。 */
    if (depth == 0 && stump_req)
        return jewel_bomb_stump_try(ctx, self, r, c);
    return 0;
}

/* 黄油忧郁菇的版本：攻击方式与普通忧郁菇完全一致（同一套 AOE 结算），
 * 附加 100% 黄油冻结——v397（用户 2026-12-31）：每次攻击命中的僵尸
 * 都冻结 0.1 秒（BUTTER_GLOOM_STUN_SEC），不再 15% 抽签。原作
 * TowerDefensePlantButterGloomShroom 的每一爆都挂 BuffButter。 */
static int melee_apply_butter(BattlePlantsContext *ctx, const PbMelee *ml, int r, int c, int air_ok) {
    int n = 0;
    int dmg = ml->smash ? 1800 : ml->damage;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        if (z->air && !air_ok) continue;
        if (zombie_underground_hidden(z)) continue;   /* v69b：地下的矿工不在框里 */
        if (!melee_in_range(ctx, ml, r, c, z)) continue;
        plant_deal_damage(ctx, z, (float)dmg, ctx->effects->damage_zombie);
        /* v397：100% 必冻，4 连爆的每一爆都刷新 0.1 秒定身
         * （与 GroomButter 每爆挂一次 Buff 的语义一致）。 */
        if (!z->air) {
            z->butter = 1;
            z->butter_time = BUTTER_GLOOM_STUN_SEC;
        }
        n++;
    }
    return n;
}

/* 范围内有没有可打的僵尸（AttackComponent 只在检测框里有目标时才 OnAttack） */
static int melee_has_target(BattlePlantsContext *ctx, const PbMelee *ml, int r, int c, int air_ok) {
    (void)ctx;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        /* v69b：地下矿工在贴地检测框里也「看不见」。
         * 伤害入口早就会拦下他（zombie_underground_hidden），但如果不在这
         * 里拦，忧郁菇会把每次 4 连爆都对着地底下的矿工放完再重新蓄力，
         * 表现就是「有开火动作、永远没有伤害」。
         * v371：大海菇（can_hit_aquatic）例外放行水下潜水僵尸。 */
        if (zombie_underground_hidden(z) &&
            !(ml->can_hit_aquatic && zombie_aquatic_submerged(z))) continue;
        if (z->air && !air_ok) continue;
        if (melee_in_range(ctx, ml, r, c, z)) return 1;
    }
    return 0;
}


/* 墓碑主动组件在原独占动作阶段调用，不调整事件先后。 */
static int comp_grave_try(BattlePlantsContext *ctx, Plant *p, int r, int c,
                          const TowerDefensePlantRow *d, float dt) {
    return battle_plant_grave_try(ctx->world, ctx->effects, p, r, c, d, dt);
}

/* ---- v215 大嘴花一族的口径（维护者 2026-11-11 定案）--------------------
 *   · 三叶大嘴花（PlantChomperBlow）能吃**正前方 3 格**的单位，**含空中单位**；
 *   · 它张嘴（bite_pending）时把目标**迅速拉到嘴前**，Bite 事件到点再吞下；
 *   · 大嘴花（PlantChomper）与三叶大嘴花的消化 CD 都改成 14 秒
 *     （「每 14 秒就可以攻击一次」）。同族其它株保持原作的 1.4 格 / 只吃地面 /
 *     咀嚼 30 秒。
 *
 * 拖拽不是新发明：原作 ChomperComponent.AttackProcessing 的 suckUse 分支就是
 * 「目标离嘴 > 80 就按 200/s 往自己拉，进到 80 内才播 BiteEnd，Bite 事件到点
 * 才吞」。移植版此前只有「1.75 格内隔空判死」，所以三格外的僵尸看着像被空气
 * 吃掉，也吸不动人。 */
#define CHOMPER_BLOW_RANGE_CELLS   3.0f    /* 三叶大嘴花射程（格） */
#define CHOMPER_MELEE_RANGE_CELLS  1.4f    /* 其它大嘴花射程（格，原值） */
#define CHOMPER_PULL_CELLS_PER_SEC 9.0f    /* 吸拽速度：3 格约 0.33 秒到位 */
#define CHOMPER_MOUTH_CELLS        0.55f   /* 拉到格心前 0.55 格 = 嘴前 */
#define CHOMP_CHEW_SEC_FAST        14.0f   /* 大嘴花 / 三叶大嘴花 */
#define CHOMP_CHEW_SEC_ORIG        30.0f   /* 原作 ChomperComponent.chewTime */

/* Giant physique is shared by all Gargantuar variants. Check at acquisition,
 * pull and bite commit: a pending target may transform during wind-up. */
static int chomp_can_swallow(const Zombie *z) {
    return z && z->type >= 0 && z->type < TD_ZOMBIE_DEF_COUNT &&
           TD_ZOMBIE_DEFS[z->type].physique != TD_ZP_HUGE &&
           TD_ZOMBIE_DEFS[z->type].physique != TD_ZP_BOSS;
}

static int chomp_target_available(const Zombie *z, int row) {
    return z && z->used && !z->hypno && !z->dying && z->row == row &&
           !zombie_blown_hidden(z) && !zombie_underground_hidden(z) &&
           !zombie_bungi_hidden(z);
}

static Zombie *chomp_find_target(BattlePlantsContext *ctx, int row, float x,
                                 const char *plant_name) {
    int pull = !strcmp(plant_name, "PlantChomperBlow");
    int classic = !strcmp(plant_name, "PlantChomper");
    float back = S(CELL_W * 0.35f);
    float front = S(CELL_W * (pull ? CHOMPER_BLOW_RANGE_CELLS : CHOMPER_MELEE_RANGE_CELLS));
    Zombie *ground = NULL, *air = NULL;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &ctx->world->zombies[i];
        if (!chomp_target_available(z, row) || (!classic && !chomp_can_swallow(z))) continue;
        float dx = z->x - x;
        if (dx < -back || dx > front) continue;
        if (z->air) {
            if (pull && (!air || z->x < air->x)) air = z;
        } else if (!ground || z->x < ground->x) {
            ground = z;
        }
    }
    return air ? air : ground;
}

static int chomp_target_evades(const Zombie *z) {
    if (z->freeze > 0.0f || z->butter || z->seal_t > 0.0f) return 0;
    return ((z->zbh & TD_ZBF_POLE) && (z->pole_state == 1 || z->pole_state == 2)) ||
           ((z->zbh & TD_ZBF_POGO) && z->pogo);
}

static int chomp_is_fast(int type) {
    const char *n = pdef(type)->saveName;
    return !strcmp(n, "PlantChomper") || !strcmp(n, "PlantChomperBlow");
}

static float chomp_chew_sec(int type) {
    return chomp_is_fast(type) ? CHOMP_CHEW_SEC_FAST : CHOMP_CHEW_SEC_ORIG;
}

/* ---- v384 大嘴花盆（PlantChomperPot）：管道连通 ----
 * 原作 TowerDefensePlantChomperPot.cs：
 *   _Ready 里把本体加入 "ChomperPot" 组，attackComponent2 是
 *   attackType=Default + useParentHitBox（覆盖盆自己的格子），
 *   ChomperComponent.OnChewProcessing -> ChewProcessing() -> Teleport()。
 *   Teleport()：仅当自己正在咀嚼（isChew）时，取 attackComponent2 的
 *   目标列表（站在盆上的僵尸），再在组里找**其它同样正在咀嚼**的
 *   大嘴花盆，随机挑一只，把列表里 physique <= NORMAL 且还没越过盆心
 *   左侧 10px 的僵尸搬过去（行改成目标盆所在行，横向保留相对盆心的偏移）。
 *   表现就是：一只盆在嚼东西时，走上去的小僵尸会被管道甩到另一只正在
 *   嚼的盆那里。盆本体仍走 comp_chomper_try 的吞食 / 30 秒咀嚼逻辑。 */
#define CHOMPER_POT_RELAY_HALF S(CELL_W * 0.5f)
static void chomperpot_relay(BattlePlantsContext *ctx, Plant *p, int r, int c) {
    Game *w = ctx->world;
    float px = plant_hit_cx(r, c, 1);
    int any = 0;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &w->zombies[i];
        if (!z->used || z->dying || z->hypno || z->air || z->row != r) continue;
        if (z->type < 0 || z->type >= TD_ZOMBIE_DEF_COUNT) continue;
        if (TD_ZOMBIE_DEFS[z->type].physique > TD_ZP_NORMAL) continue;
        float dx = z->x - px;
        if (dx < -S(10.0f) || dx > CHOMPER_POT_RELAY_HALF) continue;
        any = 1;
        break;
    }
    if (!any) return;
    int tr[64], tc[64], n = 0;
    for (int rr = 0; rr < w->rows; ++rr) {
        for (int cc = 0; cc < COLS; ++cc) {
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                Plant *q = &w->plants[rr][cc][sl];
                if (!q->used || q == p) continue;
                if (q->type < 1 || q->type > TD_PLANT_COUNT) continue;
                if (strcmp(pdef(q->type)->saveName, "PlantChomperPot")) continue;
                if (q->chew_timer <= 0.0f) continue;   /* 只认正在咀嚼的盆 */
                if (n < 64) { tr[n] = rr; tc[n] = cc; ++n; }
                break;
            }
        }
    }
    if (n <= 0) return;
    int pick = (int)ctx->effects->rndf(0.0f, (float)n);
    if (pick < 0) pick = 0;
    if (pick >= n) pick = n - 1;
    int nr = tr[pick], nc = tc[pick];
    float nx = plant_hit_cx(nr, nc, 1);
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &w->zombies[i];
        if (!z->used || z->dying || z->hypno || z->air || z->row != r) continue;
        if (z->type < 0 || z->type >= TD_ZOMBIE_DEF_COUNT) continue;
        if (TD_ZOMBIE_DEFS[z->type].physique > TD_ZP_NORMAL) continue;
        float dx = z->x - px;
        if (dx < -S(10.0f) || dx > CHOMPER_POT_RELAY_HALF) continue;
        z->row = nr;
        z->x = nx + dx;
    }
}

/* ---- 组件：C. 大嘴花 ChomperComponent：一口吞 + 咀嚼 ----
 * 阶段 2-a 从 battle_tick 原样搬出，v215 起咀嚼时长按株区分。 */
static int comp_chomper_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)r;
/* ---- C. 吞食（ChomperComponent）----
 * 原作 ChomperComponent.cs:40-46
 *   chewTime = 30.0   咀嚼时长（期间不能再咬，也是它的空窗期）
 *   biteAttack = -1   一口即吞，不走伤害结算
 * 数据表里 PlantGarlicChomper 只有 meleeWidth=100 / meleeDamage=0，
 * 落到通用近战分支就是「每 1.5 秒造成 0 伤害」。 */
if (pb_is_chomper(p->type)) {
    if (p->bite_pending) return 1;
    if (p->chew_timer > 0) {
        p->chew_timer -= dt;
        /* v384 大嘴花盆：咀嚼期间把盆上的小僵尸甩到另一只正在咀嚼的盆。 */
        if (p->chew_timer > 0.0f && p->type >= 1 && p->type <= TD_PLANT_COUNT &&
            !strcmp(pdef(p->type)->saveName, "PlantChomperPot"))
            chomperpot_relay(ctx, p, p->row, p->col);
        if (p->chew_timer <= 0.0f) {
            /* v193c：原作 chew 状态计时到点就 SendStateEvent(ToSwallow)，
             * 播 Swallow[28]，第 15 帧 AnimeEvent("blow") 才吹风。
             * v193 把吹风放在「咬到的那一帧」，等于吞下去立刻刮风。 */
            p->chew_timer = 0.0f;
            if (plant_visual_profile(d->saveName, PLANT_VISUAL_SWALLOW)) {
                p->visual_action = (PlantVisualAction){PLANT_VISUAL_SWALLOW, 0.0f};
                p->blow_pending = 1;
            }
            /* v215：14 秒档的两株咀嚼一结束就进入「可咬」状态，不再额外等
             * 1.5 秒的扫描节拍 —— 否则 30 -> 14 的收益会被这段等待吃掉。
             * 扫描本身还要等 Swallow 演完，见下面那道 guard。 */
            if (chomp_is_fast(p->type)) p->melee_timer = 1.5f;
        }
        return 1;
    }
    /* v215：吞咽演出没放完不开始下一次咬。三叶大嘴花的 blow 事件挂在
     * Swallow 第 15 帧，提前进入下一次 ATTACK 会把它截断 —— 而吹风是它
     * 唯一的对空手段。 */
    if (p->visual_action.kind == PLANT_VISUAL_SWALLOW) return 1;
    p->melee_timer += dt;
    if (p->melee_timer >= 1.5f) {
        p->melee_timer = 0;
        float px = plant_hit_cx(r, c, 1);
        /* 只吃身前：原作 ChomperComponent 的 suckShape 在正前方，
         * 且 BiteForwardSideTolerance=4 表明是严格的「朝前」判定。
         * v193c：三叶大嘴花 suckUse=true（ChomperBlowDefinition.res），
         * 原作 _Ready 里把它自己的攻击判定框拉长到 1.75 格
         * （SetCheckAreaSegmentLengthX(0, gridSize.X * 1.75f)）；
         * v215 维护者把它的射程指定为 **3 格**，并且要求能吸空中单位。 */
        Zombie *victim = chomp_find_target(ctx, r, px, d->saveName);
        if (victim) {
            p->bite_pending = 1;
            p->bite_target = battle_zombie_handle(ctx->world->zombies,
                                                  (int)(victim - ctx->world->zombies));
            p->visual_action = (PlantVisualAction){PLANT_VISUAL_ATTACK, 0.0f};
        }
    }
    return 1;   /* 不进入通用近战分支 */
}

    return 0;
}

/* ---- v222：大蒜大嘴花 = 咬一口 + 把被咬的那只赶到相邻行 ----------------
 * 维护者 2026-11-11：「把大蒜大嘴花可以吃别的僵尸的功能关掉，他的功能只有
 *   咬一口，然后让僵尸换行。（别的僵尸咬他也会换行。）」
 *
 * 它原来挂在 PBOV_CHOMP 上，走的是「一口吞 + 30 秒咀嚼」——那是 ChomperComponent
 * 的语义，但它同时是蒜系，另一条链路（僵尸主动啃它 -> Garlic 驱赶）本来就已经
 * 存在。现在把吞食摘掉，补上植物主动咬过去的那一半：
 *   · 每 meleeInterval（数据表 1.5s）扫身前 GARLIC_CHOMPER_RANGE_CELLS 格；
 *   · 有目标就咬一口（伤害取 meleeDamage，0 按引擎默认 20），播 Bite；
 *   · 咬完把**这只**僵尸送到相邻行（复用 garlic_trigger 那套演出，
 *     与「被啃换行」完全同一份实现，不另立口径）。
 * 不吃、不咀嚼、不占用 chew_timer，同族其它大嘴花不受影响。 */
#define GARLIC_CHOMPER_RANGE_CELLS 1.75f   /* 原作 _Ready:SetCheckAreaSegmentLengthX(grid*1.75) */
#define GARLIC_CHOMPER_BITE_DAMAGE 20.0f   /* 数据表 meleeDamage=0 -> 引擎默认 20 */

static int comp_garlicchomper_try(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                  const TowerDefensePlantRow *d, float dt) {
    if (!d->saveName || strcmp(d->saveName, "PlantGarlicChomper")) return 0;

    float interval = d->meleeInterval > 0.0f ? d->meleeInterval : 1.5f;
    p->melee_timer += dt * plant_fire_rate_mult(p);
    if (p->melee_timer < interval) return 1;   /* 未到点：仍不进入通用近战 */

    /* 索敌：身前同一行、贴地、最近的一只。蒜系咬不到飞行单位
     * （原作 AttackComponent 的线段判定是贴地的，与其余大嘴花同口径）。 */
    float px = plant_hit_cx(r, c, 1);
    float back = S(CELL_W * 0.35f);
    float front = S(CELL_W * GARLIC_CHOMPER_RANGE_CELLS);
    int pick = -1;
    float best = 1e9f;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno || z->dying || z->row != r) continue;
        if (z->air) continue;
        if (zombie_blown_hidden(z) || zombie_underground_hidden(z)) continue;
        float dx = z->x - px;
        if (dx < -back || dx > front) continue;
        if (dx < best) { best = dx; pick = i; }
    }
    if (pick < 0) {
        /* 原作 AttackComponent 只在检测框里有目标时回调 OnAttack：
         * 空放不如停在满值等着，目标一进范围立刻咬。 */
        p->melee_timer = interval;
        return 1;
    }

    p->melee_timer = 0.0f;
    p->visual_action = (PlantVisualAction){PLANT_VISUAL_ATTACK, 0.0f};
    audio_sfx_play("BigChomp");

    Zombie *z = &ctx->world->zombies[pick];
    float dmg = d->meleeDamage > 0.0f ? d->meleeDamage : GARLIC_CHOMPER_BITE_DAMAGE;
    plant_deal_damage(ctx, z, dmg, ctx->effects->damage_zombie);
    /* 先咬再赶：若这一口把它咬死了就不用换行（换行演出会占住一只已死的僵尸）。 */
    if (z->used && !z->dying) battle_zombies_garlic_repel(ctx->world, pick);
    return 1;
}

/* 雪花寒冰菇「冰豌豆雨」：给全场每个格子各撒一发从屏幕上方匀速下落的
 * SnowPea 落雪弹（对齐原作 PlantSnowShroom.cs:148 每波 useFall 撒满全场）。
 * 落雪弹的命中 / 减速 / 伤害由 battle_damage_projectile_hit 统一结算。 */
static void snowshroom_spawn_wave(BattlePlantsContext *ctx, Plant *p) {
	(void)p;
	static int snow_pj = -1;
	if (snow_pj < 0) {
		for (int i = 1; i < TD_PROJECTILE_COUNT; i++)
			if (!strcmp(TD_PROJECTILES[i].name, "SnowPea")) { snow_pj = i; break; }
	}
	Game *w = ctx->world;
	for (int r = 0; r < w->rows; r++) {
		for (int c = 0; c < COLS; c++) {
			/* v126：每波按 65%~95% 概率撒格，不再每格必出。
			 * 随机撒格顺带降低弹池压力（原来一波 45 发）。 */
			if (ctx->effects->rndf(0.0f, 1.0f) > ctx->effects->rndf(0.65f, 0.95f))
				continue;
			Bullet *b = NULL;
			for (int i = 0; i < BULLET_COUNT; i++) {
				if (!w->bullets[i].used) { b = &w->bullets[i]; break; }
			}
			if (!b) break;   /* 弹池满则本波不再生成，避免挤掉其它弹种 */
			memset(b, 0, sizeof(*b));
			vampire_tag_shot(ctx, b);
			b->used = 1;
			b->row = r;
			b->ptype = snow_pj;
			b->dmg = 50.0f;
			b->frozen = 1;    /* 命中挂减速（battle_damage_projectile_hit） */
			b->air_hit = 0;   /* SnowPea 不打气球，与 pb_shot_can_hit_air 一致 */
			b->fall = 1;      /* 走 update_fall 匀速下落 */
			b->camp = BULLET_CAMP_PLANT;
			b->dir = 1;
			b->hit_radius = S(22.0f);
			/* v126：x 放宽到 ±0.7 格（允许视觉跨格），起始高度与下落速度各自
			 * 独立随机 —— 原来 x 只有 ±半格、y 恒 -40、vy 恒 400，一排排像点名。 */
			b->x = plant_hit_cx(r, c, 1) + ctx->effects->rndf(-S(CELL_W) * 0.7f, S(CELL_W) * 0.7f);
			b->y = -S(ctx->effects->rndf(10.0f, 220.0f));
			b->vy = S(ctx->effects->rndf(320.0f, 520.0f));
			b->ox = b->x; b->oy = b->y;
		}
	}
}

/* ---- 组件：F. 一次性冰冻系：全场冰冻 + 消失 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static int comp_freezer_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- F. 一次性冰冻系（v19）----
 * 冰菇王 PlantIceKinctx->world->cs:118 / 寒光菇 PlantIceSunShroom.cs:117
 * 雪花寒冰菇 PlantSnowShroom.cs:150
 *
 * 三者收尾都调 TowerDefenseCharacter.CreateColdEffect(camp, gridPos)：
 *   CreateSnowEventList():6402
 *       EventForzen { time = 3.0 }   全场冰冻 3 秒
 *       EventHurt   { num  = 20.0 }  20 点伤害
 * 然后 Destroy() 消失，是**一次性消耗品**。
 *
 * 雪花寒冰菇多一段前戏：SNOWSHROOM_WAVES 轮（v208 起 8 轮 = 原 25 轮的 1/3），
 * 每轮按概率给格子撒雪弹（baseDamage=50），撒完才冰冻。波间隔与每波撒格
 * 都是随机的，见 v126 / v208 说明。 */
if (pb_is_freezer(p->type)) {
    if (pb_is_snowrain(p->type)) {
        /* v93：按原作 PlantSnowShroom.cs:148-181 恢复「冰豌豆雨」。
         * 每波给格子撒从天而降的 SnowPea 落雪弹（useFall），
         * 命中本列僵尸 50 伤害 + 减速；撒完后全场冰冻（freeze=3s）+ 20 伤害
         * + Frozen 音，植物消失。 */
        /* v126：波间隔改为 0.18~0.42s 随机（原作每波独立计时，固定 0.3 会
         * 呈现出「整屏一波一波」的网格感）。
     * v208（维护者 2026-11-10）：波数降到原来的 1/3（25 -> 8），
     * 但整段豌豆雨的**总时长不变** -> 波间隔同步放大 3 倍
     * （0.54~1.26s），观感就是「豌豆雨变稀疏」。收尾的
     * 全场冰冻 + 20 伤 + 屏闪一行未改。 */
        p->fire_timer += dt;
        if (p->burst_next <= 0.0f) p->burst_next = ctx->effects->rndf(0.54f, 1.26f);
        if (p->fire_timer >= p->burst_next && p->burst_left < SNOWSHROOM_WAVES) {
            p->fire_timer = 0.0f;
            p->burst_next = ctx->effects->rndf(0.54f, 1.26f);
            p->burst_left++;
            snowshroom_spawn_wave(ctx, p);
        }
        if (p->burst_left >= SNOWSHROOM_WAVES) {
            /* v97：原作收尾调 CreateColdEffect()（TowerDefenseCharacter.cs:6623）。
             * 冰冻 + 20 伤害 + Frozen 音统一在 cold_effect_all 里 ——
             * 和冰壳 / 寒冰炸弹的亡语走同一段实现，别在这儿另写一份。 */
            cold_effect_all(ctx);
            cold_screen_flash(ctx, 1.0f);   /* v191：雪花寒冰菇的冰蓝屏闪 */
            /* v209 用户：下完最后一波雪、造成全场冰冻的这一瞬间出「深寒!!」，
             * 并对全场植物 40 伤害 + 10s 强冷冻 -> 5s 弱冷冻（按顺序转化）。 */
            deep_cold_text(ctx);
            plants_deep_cold(ctx, 40.0f, 0.0f, 10.0f, 5.0f);
            plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, NULL);
        }
        return 1;
    }

    /* 冰菇王 / 寒光菇：播完出场动画直接全场冰冻 */
    p->act_timer += dt;
    if (p->act_timer >= 1.2f) {
        /* v147：寒光菇的 eventList 让每只被冻住的僵尸各掉 15 阳光；
         * 冰菇王 / 雪花寒冰菇 / 寒冰菇 pb_freeze_sun() 返回 0，行为不变。 */
        cold_effect_all_ex(ctx, pb_freeze_sun(p->type));
        cold_screen_flash(ctx, 1.0f);   /* v191：冰菇王 / 寒光菇 / 寒冰菇的冰蓝屏闪 */
        /* v209 按株友军影响（用户口径）：
         *   寒冰菇王：出「深寒!!」，全场植物冻结 1s + 20s 强冷冻
         *             -> 10s 弱冷冻，并造成 60 点伤害；
         *   普通寒冰菇 / 寒光菇：全场植物弱冷冻 5s，无伤害。 */
        if (!strcmp(d->saveName, "PlantIceKing")) {
            deep_cold_text(ctx);
            plants_deep_cold(ctx, 60.0f, 1.0f, 20.0f, 10.0f);
        } else if (!strcmp(d->saveName, "PlantIceShroom") ||
                   !strcmp(d->saveName, "PlantIceSunShroom")) {
            plants_deep_cold(ctx, 0.0f, 0.0f, 0.0f, 5.0f);
        }
        /* 冰菇王额外：把其它卡片的冷却清零
         * （原作 seedBank.coldDownTimer = 0，
         *  而自己那张卡 +50 作为代价） */
        if (pb_is_card_reset(p->type)) {
            for (int i = 1; i < P_KIND_COUNT; i++) {
                /* v305：灵感菇的 CD 只能靠发现灵感减 —— 冰菇王这种
                 * 「全场清零 + 自己 +50」的重置也不许碰它，否则 6 次供能
                 * 的整套节奏会被一张卡直接绕过。 */
                if (battle_inspiration_lamp_type() > 0 &&
                    ctx->world->seeds[i].plant_type == battle_inspiration_lamp_type() &&
                    ctx->world->seeds[i].zombie_type <= 0) continue;
                if (ctx->world->seeds[i].plant_type == p->type) {
                    ctx->world->seeds[i].cd += 50.0f;
                } else {
                    ctx->world->seeds[i].cd = 0;
                }
            }
        }
        plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, NULL);
    }
    return 1;
}

    return 0;
}

/* ---- 组件：D. 加农炮 CannonComponent：只推进装填，不再自动开火 ----
 * v91：原作是「点炮 -> 准星 -> 点落点」的手动开火（mode="Marker"）。
 * 此前这里装填一满就 densest_zombie() 自动挑最密集格发射，用户指出不对。
 * 现在本组件只负责把 act_timer 推到装填上限并夹住（避免长时间不点炮时
 * 无限累加），真正的发射由 battle_actions_cannon_tap() 经
 * battle_plants_cannon_fire() 触发。伤害 / AOE / 冰弹参数全部搬到那边，
 * 仍取自同一批 pb_* 查询，没有第二份口径。 */
static void comp_cannon_update(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
if (pb_is_cannon(p->type)) {
    float rest = pb_cannon_reload(p->type);
    if (p->act_timer < rest) {
        p->act_timer += dt;
        if (p->act_timer > rest) p->act_timer = rest;
    }
    /* v162：待发射高光的相位。判据与 battle_cannon_ready() 完全一致
     * （装填满 + 未被冻结），这样「闪着的炮」= 「点下去真能开炮的炮」。
     * 发射后 act_timer 归零 -> 这里清零 -> 高光熄灭，等下一次装填。 */
    if (p->freeze <= 0.0f && p->act_timer >= rest) p->cannon_glow_t += dt;
    else p->cannon_glow_t = 0.0f;
    /* 相位只用来算周期，绕一圈就回头，避免长时间挂机后浮点精度掉光。 */
    if (p->cannon_glow_t > 100.0f) p->cannon_glow_t = 0.0f;
}
}

/* 磁力组件独立 TU：沿用原更新阶段，不能移到死亡/爆炸结算之后。 */
static void comp_magnet_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                               const TowerDefensePlantRow *d, float dt) {
    battle_plant_magnet_update(ctx->world, p, r, c, d, dt);
}

/* 只在真实 firepatch 上计算攻速；其它植物不额外执行一次倍率公式。 */
static void comp_firepatch_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                  const TowerDefensePlantRow *d, float dt) {
    if (!pb_is_firepatch(p->type)) return;
    battle_plant_aura_firepatch(ctx->world, ctx->effects, p, r, c, d, dt,
                                plant_fire_rate_mult(p));
}

/* 6号路灯花与冰炬系；保持在缠绕灯草/电磁路灯花之前。 */
static void comp_planternsix_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                    const TowerDefensePlantRow *d, float dt) {
    battle_plant_aura_cold(ctx->world, p, r, c, d, dt);
}

/* SunPad 仍位于电磁光环之后、萤火虫之前。 */
static void comp_sunpad_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                               const TowerDefensePlantRow *d, float dt) {
    battle_plant_aura_sunpad(ctx->world, ctx->effects, p, r, c, d, dt);
}

/* ---- 组件：豌豆许愿池：27 向全圆弹幕 @2.5s（v-next 起需索敌）----
 * 阶段 2-a 从 battle_tick 原样搬出，供调度器按序调用。
 * v-next（用户 2026-11-10）：改成「全场有僵尸才喷」，不再无条件空转；
 * 间隔与颗数按用户指定改为 2.5s / 27 向（数据表 + pb_volley 表）。 */
static int comp_radial_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- v38 豌豆许愿池：当前 27 向全圆弹幕（fireInterval=2.5s）----
 * 原作 PeaWell.Timeout("Fire") 每 3s 从地面+10 处 FromAngle(i*10 度)
 * x 速度 200 喷一圈 36 颗，**不看索敌**（有怪没怪都喷）；以下原作资料保留备查。
 * 必须在通用射击分支之前接管——否则会被「前方本行有僵尸才开火」
 * 的本行射线索敌挡成摆件。
 * v-next（用户 2026-11-10）：按用户要求改为索敌后才喷。全圆弹幕不能用
 * 本行射线，改用 zombie_anywhere() 全场判定（与 queen_ring_update 同口径）：
 * 没目标时保持满计时值、不发射，出现目标当帧即可喷。对原作的主动偏离。 */
if (pb_is_radial(p->type)) {
    p->fire_timer += dt * plant_fire_rate_mult(p);
    if (p->fire_timer >= pb_fire_interval(p->type, d->fireInterval)) {
        /* v-next：索敌 —— 全场有可打僵尸才发射；没目标保持满计时值，
         * 下一帧继续判定，出现目标当帧即可喷（同 queen_ring_update）。
         * air_ok 取本株 pb_shot_can_hit_air：Pea 打不到气球，只有气球时不白喷。 */
        if (!zombie_anywhere(ctx, pb_shot_can_hit_air(p->type), 0)) {
            /* 没目标：计时保持「已到点」即可，别让它无限累加（挂机久了数值过大），
             * 下一帧出现目标仍是当帧即喷。 */
            p->fire_timer = pb_fire_interval(p->type, d->fireInterval);
            return 1;
        }
        /* v40：开火后预置随机偏移，对齐原作 fireIntervalOffset */
        float off = pb_fire_interval_offset(p->type);
        p->fire_timer = ctx->effects->rndf(off, off * 2.0f);
        fire_radial_ring(ctx, r, c, p->type, d);
    }
    return 1;
}

    return 0;
}

/* ---- 组件：狂野机枪射手：全屏索敌 + 5 连发 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
static int comp_fan_try(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx;
    (void)p; (void)r; (void)c; (void)d; (void)dt;
/* ---- v38 狂野机枪射手：全屏索敌 + 5 连发扇形 ----
 * WildPeaFireComponentDefinition.res：checkAllLine=true
 * （5 条 ±15 度 checkRay 全场索敌），fireProjectileList
 * 5 条 dir 覆写（-15/-7.5/0/7.5/15 度），catapultHeight=400。
 * 移植版用 v37 任意角弹道喷扇形（±15 度的弹自然飞进邻行）。 */
if (pb_is_fan(p->type)) {
    int air_ok = pb_shot_can_hit_air(p->type);
    /* v39：狂野机枪射手原作就是 checkAllLine + 5 条 checkRay
     * 全场索敌，这里改用通用 check_ray_hit 打一条全屏水平射线
     * （all_line=1），命中即开火，语义对齐原作。 */
float oy = cell_shot_y(r);
int has = check_ray_hit(ctx, terrain_cell_cx(r,c), oy, GROUND_RIGHT_S, oy,
    air_ok, 1, r, 0) >= 0;
/* v49：上面这条射线是水平的（oy 固定在本行高度），
     * 只能命中本行；补全屏判定，扇形本该探到邻行。 */
    if (!has && zombie_anywhere(ctx, air_ok, 0)) has = 1;
    if (has) {
        p->fire_timer += dt * plant_fire_rate_mult(p);
        if (p->fire_timer >= pb_fire_interval(p->type, d->fireInterval)) {
            /* v40：开火后预置随机偏移，对齐原作 fireIntervalOffset */
            float off = pb_fire_interval_offset(p->type);
            p->fire_timer = ctx->effects->rndf(off, off * 2.0f);
            /* v375b：原先只发弹不触发动作 profile，39 帧 HeadFire 从未启动，
             * 画面永远停在 Idle。与 radial/queen/marigold 分支同口径补上。 */
            plant_visual_prepare(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE, 0.0f);
            fire_fan(ctx, r, c, p->type, d);
        }
    } else {
        /* 没目标：计时器停在满值，目标一进屏立刻打 */
        p->fire_timer = pb_fire_interval(p->type, d->fireInterval);
    }
    return 1;
}

    return 0;
}


static void plant_update_timers(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    (void)ctx; (void)p; (void)r; (void)c; (void)d; (void)dt;
    /* 加速增益倒计时（魔法石坚果触发） */
    if (p->haste > 0.0f) p->haste -= dt;
    /* v301 魔法树根的 buff 倒计时（MagicRootHaste.time = 30s） */
    if (p->root_t > 0.0f) {
        p->root_t -= dt;
        if (p->root_t < 0.0f) p->root_t = 0.0f;
    }
    /* v332 坚果护卫免疫秒杀 3 秒冷却：所有植物都会走这里，非护卫恒 0。 */
    if (p->guard_lethal_cd > GUARD_NUT_BLOCK_SEC) p->guard_lethal_cd = 0.0f;
    if (p->guard_lethal_cd > 0.0f) {
        p->guard_lethal_cd -= dt;
        if (p->guard_lethal_cd < 0.0f) p->guard_lethal_cd = 0.0f;
    }
    /* v172 僵王博士脉冲：攻速减半倒计时（AttackSpeedDown 15s） */
    if (p->attack_slow_t > 0.0f) p->attack_slow_t -= dt;
    /* v209 深寒 / 冷冻：强冷冻走完才轮到弱冷冻（按顺序转化）。
     * freeze > 0 时 plant_update_one 会提前 return，这里的计时自然暂停，
     * 所以「冻结 1s -> 强冷冻 20s -> 弱冷冻 10s」就是依次生效。 */
    if (p->cold_t > 0.0f) {
        p->cold_t -= dt;
        if (p->cold_t < 0.0f) p->cold_t = 0.0f;
    } else if (p->cold_weak_t > 0.0f) {
        p->cold_weak_t -= dt;
        if (p->cold_weak_t < 0.0f) p->cold_weak_t = 0.0f;
    }

    /* ---- 土豆雷上膛倒计时（v25）----
     * 原作 PotatoComponent.ReadyEntered -> StartReadyTimer(readyTime)，
     * 15 秒走完才 ReadyRise -> Rise 动画 -> ToCharge（isCharge = true）。
     * 上膛前：普通植物，能被啃（300 血 / 僵尸 100 dps，3 秒啃光）。
     * 上膛后：plant_blocks_bite() 让僵尸不再把它当目标，
     *         僵尸只能往前走，踩进接触框即引爆。 */
    if (p->arm_timer > 0.0f) {
        p->arm_timer -= dt;
        if (p->arm_timer <= 0.0f) {
            p->arm_timer = 0.0f;
            p->armed = 1;
        }
    }

    /* ---- Z 系列：每 25s 生成对应的被魅惑僵尸（v87）----
     * 原作 CharacterTimerComponent timerDictionary={"Spawn":25.0}，
     * BatchUpdate 里计时器不在跑就重开；到点 SpawnZombie()。
     * SpawnZombie() 开头有 `characterDisabled || sprite.pause` 早退：
     * 植物被冰封/暂停时这一轮跳过生成（battle_plants_update 顶层已经
     * 因 freeze 整体 return，这里再挡一层作为保险）。 */
    if (p->spawn_timer > 0.0f) {
        p->spawn_timer -= dt;
        if (p->spawn_timer <= 0.0f) {
            p->spawn_timer = pb_ally_spawn_interval(p->type); /* v311 */
            if (p->freeze <= 0.0f)
                battle_plant_summon_ally_named(ctx->world, ctx->effects, pb_ally_zombie_name(p->type), r, c,
                                  pb_ally_rise_time(p->type));
        }
    }


}

/* ---- ② 骄阳豌豆射手：自身照亮 3x3 迷雾 --------------------------------
 * 火球命中的那一下另有一小段照亮，写在 battle.c::bullet_hit（Bullet.sunfire
 * 分支）；这里只负责「站在场上就一直照亮身边 3x3」。
 * 和骄阳睡莲同口径用正方块（9 格），不是路灯花那种扁平菱形。 */
static void comp_sunpea_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                               const TowerDefensePlantRow *d, float dt) {
    (void)p;
    if (!d->saveName || strcmp(d->saveName, "PlantSunPeashooter")) return;
    battle_fog_clear_box(ctx->world, c, r, 1, dt);
}

/* ================= v301 第 10 章魔法系的三个组件 =================
 *
 * 这三株的数据行里攻击字段全是 0（坚果护卫 flags=0 / 巫师南瓜 flags=0 /
 * 魔法睡莲只有 WATER 位），行为 100% 写在各自的 C# 与 ComponentSet 里，
 * 所以和 v19 那批（三叶草 / 大嘴花 / 加农炮）一样走组件层。
 * 逐条依据见 docs-开发日志/V301_MAGIC_PLANTS_20261115.md。
 */

/* ---- ① 坚果护卫（PlantGuardNut）：盾 + 长枪 --------------------------
 * GuardNut.cs:79 Attack()：AttackComponent.OnAttack -> AttackEventExecute()，
 *   音效 "Stab"；ComponentSet 里 attackInterval = 3.0、
 *   attackAnimeClips = "Shooting"、checkShape = RectangleShape2D size(150,49.5)
 *   + LocalTransform(37.5, 0.75) —— 以植株为原点、**向前偏 37.5** 的矩形，
 *   eventList 的 EventHurt num = 100，checkLine = true（只打本行）。
 * GuardNut.cs:85/95 ArmorHitpointsEmpty -> attackInterval × 0.5（3.0 -> 1.5）。
 * 盾牌本身的承伤在 battle_plant_life.c::plant_apply_damage。 */
static void comp_guardnut_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                 const TowerDefensePlantRow *d, float dt) {
    if (!pb_is_guard_nut(p->type)) return;
    if (p->guard_hp < 0.0f || p->guard_hp > GUARD_NUT_MAX_LAYERS) p->guard_hp = 0.0f;
    p->guard_hp = fminf(GUARD_NUT_MAX_LAYERS, p->guard_hp + dt / GUARD_NUT_RECHARGE_SEC);
    const float interval = GUARD_NUT_ATTACK_SEC;
    p->melee_timer += dt * plant_fire_rate_mult(p);
    if (p->melee_timer < interval) return;
    p->melee_timer = 0.0f;

    float px = plant_hit_cx(r, c, 1);
    float x0 = px + S(GUARD_NUT_BOX_OFF_X - GUARD_NUT_BOX_W * 0.5f);
    float x1 = px + S(GUARD_NUT_BOX_OFF_X + GUARD_NUT_BOX_W * 0.5f);
    float half_h = S(GUARD_NUT_BOX_H) * 0.5f;
    int hit = 0;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno || z->dying) continue;
        if (z->row != r) continue;            /* checkLine = true */
        if (z->air) continue;                 /* 长枪戳地面单位 */
        if (zombie_underground_hidden(z)) continue;
        /* 判定框按「僵尸中心点 + 半个体宽」放宽一点，否则贴着框边的僵尸
         * 会因为中心差几像素而漏戳。 */
        if (z->x < x0 - S(20.0f) || z->x > x1 + S(20.0f)) continue;
        if (fabsf(cell_cy(z->row) - cell_cy(r)) > half_h + CELL_H * 0.5f) continue;
        plant_deal_damage(ctx, z, GUARD_NUT_ATTACK_DMG, ctx->effects->damage_zombie);
        hit = 1;
    }
    if (hit) {
        audio_sfx_play("Stab");
        /* v309：remaining 必须传 0.0f。plant_visual_prepare 的实现是
         *   before = event/(fps*scale); if (remaining <= before) 才播
         * GuardNut/Shooting 的 event 是 0（见 plant_extra_actions.h），
         * 之前传 interval(3.0/1.5) 恒大于 0，条件不成立 —— 长枪戳了
         * 这么久一帧 Shooting 都没播过。0.0f 表示「事件就在此刻」，
         * elapsed=before=0，从第 0 帧起播。 */
        plant_visual_prepare(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE, 0.0f);
    }
}

/* ---- ② 巫师南瓜（PlantPumpkinWizard）：20 秒三连变形魔法 ------------
 * 计时：TimerComponent timerDictionary = {"Magic": 20.0}，BatchUpdate 里
 *   `if (!IsRunning("Magic")) Run("Magic", 20.0)` —— 即每 20 秒一轮。
 * 一轮：ThrowThreeMagic()（PumpkinWizard.cs:165）
 *   FindTargets() 收集 CanTransform(...) 的敌方僵尸（excludeImpFamily=true，
 *   已经是小鬼的不再变）+ 敌方可变植物，然后**最多抽 3 个不同目标**各投一发；
 *   目标不够时原作往随机空格扔（本引擎没有敌方植物阵营，只对僵尸结算）。
 * 弹：PumpkinWizard.tres，baseDamage 0 / scale 0.6，
 *   hitTargetEventList = CharacterEventTransform{ transformName=ZombieImp,
 *   plantTransformName=PlantPuffShroom } —— 也就是「命中即变小鬼」，
 *   伤害完全是 0，判定只看命中。 */
#define WIZARD_CAST_SEC      20.0f
#define WIZARD_SHOTS         3
#define WIZARD_BULLET_SPEED  S(200.0f)

static int wizard_target_ok(const Zombie *z) {
    if (battle_zombie_magic_morph_immune(z)) return 0;
    if (zombie_underground_hidden((Zombie *)z)) return 0;
    const char *n = zdef(z)->name;
    if (n && strstr(n, "Imp")) return 0;   /* excludeImpFamily = true */
    return 1;
}

static void comp_wizard_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                               const TowerDefensePlantRow *d, float dt) {
    if (!pb_is_wizard(p->type)) return;
    if (p->wizard_t <= 0.0f) p->wizard_t = WIZARD_CAST_SEC;
    p->wizard_t -= dt * plant_fire_rate_mult(p);
    if (p->wizard_t > 0.0f) return;
    p->wizard_t = WIZARD_CAST_SEC;

    int proj = proj_by_name("PumpkinWizard");
    if (proj <= 0) return;
    float bx = terrain_cell_cx(r,c);
    float by = cell_cy(r) - S(40.0f) + S(terrain_surface_dy_cell(ctx->world,r,c));
    unsigned char picked[ZOMBIE_COUNT];
    memset(picked, 0, sizeof(picked));
    int fired = 0;
    for (int k = 0; k < WIZARD_SHOTS; k++) {
        /* 蓄水池抽样：每轮随机且不重样（原作也是 RandRange 取一个再 RemoveAt） */
        int cand = -1, n = 0;
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            if (picked[i] || !wizard_target_ok(&ctx->world->zombies[i])) continue;
            n++;
            if ((int)(ctx->effects->rnd() % (unsigned)n) == 0) cand = i;
        }
        if (cand < 0) break;
        picked[cand] = 1;
        Zombie *z = &ctx->world->zombies[cand];
        Bullet *b = plant_spawn_bullet_angled(ctx, bx, by, r, proj, 0.0f,
                                              WIZARD_BULLET_SPEED,
                                              z->x - bx, cell_cy(z->row) - by +
                                              S(terrain_surface_dy_x(ctx->world,z->row,z->x)),
                                              24.0f, 5.0f, 1);
        if (b) fired++;
    }
    if (fired) {
        /* v310：动作表已补 FIRE 条目（event 记 0，见 plant_action_catalog.h），
         * Attack 页也重烘成 156x124 —— 与 Idle 同高、左右对称留白，绘制侧
         * 不用任何几何补偿。prepare(…,0.0f) 因此从第 0 帧起播完整 1.75s
         * 的施法（起手 / 抬手放魔法阵 / 收势），弹在同一帧就出去了。 */
        plant_visual_prepare(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE, 0.0f);
        audio_sfx_play("ProjectileThrow1");
    }
}

/* ---- ③ 魔法睡莲（PlantLilyPadMagic）：同格有魔法植物才启动 ----------
 * LilyPadMagic.cs:48 BatchUpdate：
 *   bool flag = HasMagicPlant();          // 同格有 physique & 0x1000 的植物
 *   _fireComponent.SetAlive(flag);        // 没就整体停火
 *   idleAnimeClip = flag ? "IdleUp" : "Idle";
 * 开火参数（ComponentSet）：fireIntervalBase = 5.0、fireDirect = true、
 *   出膛点 = PotSlot/FireMarker（盆位中心），弹种 MagicShock。
 * MagicShock.tres：baseDamage 50、hitBody、isMagic，
 *   hitTargetEventList = MagicCellImpact{ blowBack = 0.1 } —— 命中时**同格
 *   所有僵尸**各吃 50 并后退 0.1 格（判定与结算见 battle.c::bullet_hit）。 */
#define LILY_MAGIC_SEC  5.0f
#define LILY_SHOCK_DMG  50.0f

static int lily_magic_cell_armed(Game *w, int r, int c, const Plant *self) {
    for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
        const Plant *q = &w->plants[r][c][sl];
        if (q == self || !q->used) continue;
        if (pb_is_magic_physique(q->type)) return 1;
    }
    return 0;
}

static void comp_lily_magic_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                   const TowerDefensePlantRow *d, float dt) {
    (void)d;
    if (!pb_is_lily_magic(p->type)) return;
    if (!lily_magic_cell_armed(ctx->world, r, c, p)) {
        p->fire_timer = 0.0f;   /* SetAlive(false)：计时清空，架上魔法植物后从头来 */
        return;
    }
    p->fire_timer += dt * plant_fire_rate_mult(p);
    if (p->fire_timer < LILY_MAGIC_SEC) return;
    int proj = proj_by_name("MagicShock");
    if (proj <= 0) return;
    float px = terrain_cell_cx(r,c);
    Zombie *best = NULL;
    float best_dx = 1e9f;
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno || z->dying) continue;
        if (z->row != r) continue;
        if (zombie_underground_hidden(z)) continue;
        float dx = z->x - px;
        if (dx < -S(20.0f)) continue;      /* 身后的不打 */
        if (dx < best_dx) { best_dx = dx; best = z; }
    }
    if (!best) return;   /* FireComponent 也是没有目标就不射，计时留着 */
    p->fire_timer = 0.0f;
    plant_spawn_bullet_angled(ctx, px, terrain_cell_shot_y(ctx->world,r,c) - S(8.0f), r, proj,
                              LILY_SHOCK_DMG, S(300.0f), 1.0f, 0.0f,
                              20.0f, 4.0f, 0);
}

/* ---- ④ 魔法海蘑菇（PlantSeaShroomMagic）：v347 改为概率替换 ----------
 * 原作链路（TowerDefensePlantSeaShroomMagic.cs）：
 *   BatchUpdate  `if (!timer.IsRunning("Seal")) timer.Run("Seal", 10.0);`
 *   Timeout      `timer.Run("Seal", 10.0);`
 *                `if (!_sealReady && fire.CanFireCheckOnceByName("MagicBubbleSeal"))`
 *                `    { _sealReady = true; fire.Fire(); }`
 *   PrepareProjectile  弹名 = _sealReady ? "MagicBubbleSeal" : "MagicBubbleShot"，
 *                      之后 _sealReady = false。
 * —— 每 10 秒把**下一发普通攻击换成**封印泡，不是额外补发一枚。
 *
 * 维护者 2026-11-26 定的移植口径：
 *   ① 射速回原作 1.5s（数据行 fireInterval 3.0 -> 1.5，图鉴也写 1.5s）；
 *   ② 不再走 10 秒计时器，改成**每次普通开火按概率**把这一发换成封印泡；
 *   ③ 不加价（仍 50 阳光），伤害下调做平衡：普通泡 40 -> 25、
 *      封印泡 80 -> 50（见 td_plant.h 表行与本文件的 SEA_MAGIC_SEAL_DMG）。
 *
 * 概率取 15%：1.5 秒一发 => 平均 6.67 秒开一次火，15% 约等于平均
 * 10 秒吃到一枚封印泡，与原作 10 秒一轮的控制频率基本一致。
 *
 * 替换点在 plant_fire_lane() 的正向发射循环（见 sea_magic_roll_seal），
 * 本组件只剩空占位 —— comp_* 的调用次序是 v301 定的契约，保留不动。
 *
 * MagicBubbleSeal 的实际效果（tres baseDamage 80，这里平衡到 50）：
 *   命中时同格其它僵尸各吃一次（battle.c::bullet_hit 的 MagicCellImpact
 *   分支），并给命中目标本人挂 BuffMagicAnchor：time=3.0，Step 里
 *   `character.timeScale *= 0.0` —— 原地完全定住 3 秒（非 BOSS 才生效）。 */
#define SEA_MAGIC_SEAL_CHANCE 0.15f
#define SEA_MAGIC_SEAL_DMG    50.0f /* 原作 tres baseDamage 80，v347 平衡下调 */

/* 每次普通开火调用一次：返回 1 表示这一发换成封印泡（不追加第二发）。
 * 睡着的植株走不到发射路径（battle_plants_update_one 的 asleep 早退），
 * 这里不重复判 asleep。 */
static int sea_magic_roll_seal(BattlePlantsContext *ctx, Plant *p) {
    if (!ctx || !ctx->effects || !p || !pb_is_sea_magic(p->type)) return 0;
    return ctx->effects->rndf(0.0f, 1.0f) < SEA_MAGIC_SEAL_CHANCE;
}

static void comp_sea_magic_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                  const TowerDefensePlantRow *d, float dt) {
    (void)ctx; (void)p; (void)r; (void)c; (void)d; (void)dt;
}

/* ---- ⑤ 荧光魅惑菇（PlantHypnoShroomLight）：种植共鸣闪光 --------------
 * 这株**不做常规射击**（数据行 fireInterval=0 / projectile=0），
 * 全部火力来自下面这一条：
 *
 *   _Ready -> CallDeferred(AnnouncePlanted)
 *   AnnouncePlanted：`GetNodesInGroup(config.name)` 找出场上**所有**同类同阵营
 *     的活着的个体（含刚种下的自己），逐个 TryFireFlash()。
 *   TryFireFlash：CanFireFlash() 通过才 flashNum++；
 *     CanFireFlash = inGame && !die && !isDestroy && !IsSleep() && flashNum < 3
 *     -> 每株一辈子最多 3 发（MaxFlashNum = 3）。
 *   FireFlashBall：在 (方向 x20, 上 30) 处生成 MagicFlashBall，速度 300。
 *
 * MagicFlashBall.tres：baseDamage 0 / rangeType Bomb / useRange /
 *   rangeSize(1.5, 1.5) / hitCharacterEventList = AddBuff(Dizziness{time=5.0})
 *   —— 纯控制零伤害：命中点周围 3x3 格内所有敌方僵尸眩晕 5 秒
 *   （结算见 battle.c::bullet_hit）。
 *
 * 也就是说：场上每多一株荧光魅惑菇，**所有**已存在的（含新的）各打一发，
 * 直到谁把 3 发用完就彻底变成路灯花。 */
#define HYPNO_LIGHT_MAX_FLASH 3
#define HYPNO_LIGHT_FLASH_SPEED S(300.0f)

void battle_plants_hypno_light_announce(Game *w, int r, int c) {
    if (!w) return;
    int proj = proj_by_name("MagicFlashBall");
    if (proj <= 0) return;
    BattlePlantsContext ctx = {w, NULL};
    int fired = 0;
    for (int rr = 0; rr < w->rows; rr++) {
        for (int cc = 0; cc < COLS; cc++) {
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                Plant *q = &w->plants[rr][cc][sl];
                if (!q->used || !pb_is_hypno_light(q->type)) continue;
                if (q->asleep || q->flash_n >= HYPNO_LIGHT_MAX_FLASH) continue;
                float bx = terrain_cell_cx(rr,cc) + S(20.0f);
                float by = cell_cy(rr) - S(30.0f) + S(terrain_surface_dy_cell(w,rr,cc));
                if (!plant_spawn_bullet_angled(&ctx, bx, by, rr, proj, 0.0f,
                                               HYPNO_LIGHT_FLASH_SPEED,
                                               1.0f, 0.0f, 24.0f, 6.0f, 1))
                    continue;
                q->flash_n++;
                /* v309：remaining 传 0.0f（原来传 1.0f）。
                 * HypnoShroomLight/Shooting 的 event=0（plant_extra_actions.h），
                 * before=0；1.0 <= 0 不成立 → prepare 直接 return，上一版
                 * 这株「登记了 Shooting 页、也从没播过」。 */
                plant_visual_prepare(&q->visual_action, pdef(q->type)->saveName,
                                     PLANT_VISUAL_FIRE, 0.0f);
                fired++;
            }
        }
    }
    if (fired) audio_sfx_play("ProjectileThrow0");
    (void)r; (void)c;
}

/* 组件分发的语义边界（v328）：独占分支会短路当帧后续玩法；
 * 附加分支允许植物继续普通射击、生产、地刺和近战。
 * 不改成函数指针表：固定调用顺序更易审计，也避免 PSV 端额外间接分发。 */

/* 前置独占组件：必须按原顺序先命中先接管。
 * 共享 act_timer / fire_timer，禁止按照组件类型重新排序。 */
static int plant_components_try_early(BattlePlantsContext *ctx, Plant *p, int r, int c,
        const TowerDefensePlantRow *d, float dt) {
    if (battle_plant_blower_try(ctx->world, p, r, c, d, dt)) return 1;
    if (comp_grave_try(ctx, p, r, c, d, dt))      return 1;
    if (comp_chomper_try(ctx, p, r, c, d, dt))    return 1;
    if (comp_garlicchomper_try(ctx, p, r, c, d, dt)) return 1;  /* v222 大蒜大嘴花：咬一口 + 换行 */
    if (battle_plant_hypnopatch_try(ctx->world, ctx->effects, p, r, c, d, dt))    return 1;  /* v222 魅惑菇丛：记录 / 召唤 / 自毁 */
    if (comp_freezer_try(ctx, p, r, c, d, dt))    return 1;
    if (battle_plant_kelp_try(ctx->world, ctx->effects, p, r, c, d, dt))   return 1;   /* v208 海草系拖拽（缠绕 / 魅惑） */
    return 0;
}

/* 定时组件：先加农炮、后磁力。两者执行后继续检查弹簧组件。 */
static void plant_components_update_timed(BattlePlantsContext *ctx, Plant *p, int r, int c,
        const TowerDefensePlantRow *d, float dt) {
    comp_cannon_update(ctx, p, r, c, d, dt);
    comp_magnet_update(ctx, p, r, c, d, dt);
}

/* ---- v349 治愈花盆（PlantMedicPot）：同格友方植物 1%/秒 --------------
 * 原作 TowerDefensePlantMedicPot.cs（CharacterTimerComponent "Spawn"）：
 *   BatchUpdate  计时器没在跑就 Run("Spawn", 1.0)
 *   Timeout      遍历 cell.GetCharacterList()：
 *                  !die && !nearDie && 非坑洞 / 道具 / 墓碑 / 保龄球底座
 *                  && 同阵营 && 非 BOSS && hitpoints < hitpointsSave
 *                    -> Health(0.01 * hitpointsSave)，再夹回上限
 *                第二遍补 extendGrid：自身格不在这一格、但有 extendGrid
 *                落在这一格的多格植物，同样回 1%，且只回一次。
 *
 * 移植口径（维护者 2026-11-26）：只治「友方植物」，不治被魅惑的僵尸 ——
 * 原作里同阵营的魅惑僵尸也会回血，这里按需求收窄到植物。
 * 同格 = plants[r][c][0..TD_SLOT_COUNT)，含花盆自己与被它托着的植物；
 * 两种陆地/水面底座（莲叶、猫砂盆）同样吃这一口。
 * 多格植物在本移植版只有 extendGrid=[[1,0]]（td_plant_extend_grid.h），
 * 所以第二遍只看左邻一格、col_span >= 2 的那株。
 * 计时走独立字段 Plant.medic_t：act_timer / fire_timer 都被同格植物
 * 的射击与装填占用，不能共用；冻结期间 plant_update_one 整体提前返回，
 * 计时自然暂停，与原作 characterDisabled 口径一致。 */
#define MEDIC_POT_PERIOD   1.0f
#define MEDIC_POT_HEAL_PCT 0.01f

static void medic_pot_heal_plant(Plant *q) {
    if (!q->used || q->hp <= 0.0f || q->max_hp <= 0.0f) return;
    if (q->hp >= q->max_hp) return;
    q->hp += q->max_hp * MEDIC_POT_HEAL_PCT;
    if (q->hp > q->max_hp) q->hp = q->max_hp;
}

static void comp_medicpot_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                   const TowerDefensePlantRow *d, float dt) {
    (void)d;
    static int medic_type = -1;
    if (medic_type < 0) medic_type = pb_type_of_name("PlantMedicPot");
    if (!medic_type || p->type != medic_type) return;
    /* 种下那一刻起算，1.0s 后结算第一轮（原作计时器也是 Run 一次再等）。 */
    p->medic_t += dt;
    if (p->medic_t < MEDIC_POT_PERIOD) return;
    p->medic_t -= MEDIC_POT_PERIOD;

    Game *w = ctx->world;
    if (r < 0 || r >= w->rows) return;
    for (int slot = 0; slot < TD_SLOT_COUNT; ++slot)
        medic_pot_heal_plant(&w->plants[r][c][slot]);

    /* extendGrid 第二遍：只可能是左邻一格那株两格植物（[[1,0]]）。 */
    if (c > 0) {
        for (int slot = 0; slot < TD_SLOT_COUNT; ++slot) {
            Plant *q = &w->plants[r][c - 1][slot];
            if (!q->used || pb_plant_col_span(q->type) < 2) continue;
            medic_pot_heal_plant(q);
        }
    }
}

/* ---- v350 治愈路灯花（PlantMedicPlantern）：3x3 友方植物 1%/秒 ----------
 * 原作 TowerDefenseMedicPlantern.cs：
 *   _Ready        character.aabb_area.0 的 SetGridRadius(Vector2I.One)
 *   BatchUpdate   CharacterTimerComponent "Spawn" 没在跑就 Run("Spawn", 1.0)
 *   Timeout       遍历 GetCampFriendly(camp)，过滤规则：
 *                   !(is TowerDefensePlantBowlingBase) && 非 BOSS
 *                   && hitpoints < hitpointsSave
 *                   && IsInGridArea(self.gridPos, Vector2I.One)
 *                     -> Health(0.01 * hitpointsSave)，再夹回上限
 *
 * 范围口径：TowerDefenseCharacter.IsInGridArea 只比较 gridPos 差值
 * （|dr| <= 1 且 |dc| <= 1），即**锚点格**落在 3x3 内；多格植物的
 * extendGrid 伸进范围也不额外补治（与 v349 花盆的 extendGrid 补治不同，
 * 那条是 MedicPot 原作遍历 cell.GetCharacterList() 的第二遍）。
 *
 * 移植口径同 v349：只治「友方植物」，不治被魅惑的僵尸；计时复用
 * Plant.medic_t，不抢 act_timer / fire_timer；冻结期间整株提前返回，
 * 计时自然暂停。 */
#define MEDIC_PLANTERN_PERIOD   1.0f
#define MEDIC_PLANTERN_HEAL_PCT 0.01f
#define MEDIC_PLANTERN_RADIUS   1

static void medic_plantern_heal_plant(Plant *q) {
    if (!q->used || q->hp <= 0.0f || q->max_hp <= 0.0f) return;
    if (q->hp >= q->max_hp) return;
    q->hp += q->max_hp * MEDIC_PLANTERN_HEAL_PCT;
    if (q->hp > q->max_hp) q->hp = q->max_hp;
}

static void comp_medicplantern_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                      const TowerDefensePlantRow *d, float dt) {
    (void)d;
    static int plantern_type = -1;
    if (plantern_type < 0) plantern_type = pb_type_of_name("PlantMedicPlantern");
    if (!plantern_type || p->type != plantern_type) return;
    p->medic_t += dt;
    if (p->medic_t < MEDIC_PLANTERN_PERIOD) return;
    p->medic_t -= MEDIC_PLANTERN_PERIOD;

    Game *w = ctx->world;
    for (int dr = -MEDIC_PLANTERN_RADIUS; dr <= MEDIC_PLANTERN_RADIUS; ++dr) {
        int rr = r + dr;
        if (rr < 0 || rr >= w->rows) continue;
        for (int dc = -MEDIC_PLANTERN_RADIUS; dc <= MEDIC_PLANTERN_RADIUS; ++dc) {
            int cc = c + dc;
            if (cc < 0 || cc >= w->cols) continue;
            for (int slot = 0; slot < TD_SLOT_COUNT; ++slot)
                medic_plantern_heal_plant(&w->plants[rr][cc][slot]);
        }
    }
}

/* 附加组件：灯草光环、骄阳睡莲、萤火虫、魔法植物等。
 * 可以与射击或近战共同运行，不返回独占标志，也不改变原次序。 */
static void plant_components_update_additive(BattlePlantsContext *ctx, Plant *p, int r, int c,
        const TowerDefensePlantRow *d, float dt) {
    comp_firepatch_update(ctx, p, r, c, d, dt);
    comp_planternsix_update(ctx, p, r, c, d, dt);
    /* v302：两条「路灯花系」组件。都不 return 1 —— 缠绕灯草的本行 3 列
     * 普通近战仍要留给 plant_update_melee()，这里只补 3x3 光环 + 亡语；
     * 电磁路灯花本身没有近战位，返回 0 也不会命中别的分支。 */
    battle_plant_lantern_tangle_update(ctx->world, ctx->effects, p, r, c, d, dt);
    battle_plant_lantern_em_update(ctx->world, ctx->effects, p, r, c, d, dt);
    comp_sunpad_update(ctx, p, r, c, d, dt);   /* v203 骄阳睡莲：3x3 弱灼烧（免冻在更新入口） */
    battle_plant_mote_update(ctx->world, ctx->effects, p, r, c, d, dt);  /* v208 小猫向日葵 / v291 阳光魅惑菇：萤火虫阳光 / 阳光孢子 */
    comp_sunpea_update(ctx, p, r, c, d, dt);   /* v208 骄阳豌豆射手：常驻 3x3 照雾 */
    /* v301 第 10 章魔法系：坚果护卫（盾+长枪）/ 巫师南瓜（三连变形）/
     * 魔法睡莲（同格魔法植物才启动的冲击法阵）。三株互不重叠，附加在
     * 既有分发链末尾，不改变前面各条的顺序契约。 */
    comp_guardnut_update(ctx, p, r, c, d, dt);
    comp_wizard_update(ctx, p, r, c, d, dt);
    comp_lily_magic_update(ctx, p, r, c, d, dt);
    /* v307：魔法海蘑菇的 10 秒封印泡泡（普通弹由常规射击分支照常发）。 */
    comp_sea_magic_update(ctx, p, r, c, d, dt);
    comp_medicpot_update(ctx, p, r, c, d, dt);   /* v349 治愈花盆：同格友方植物 1%/秒 */
    comp_medicplantern_update(ctx, p, r, c, d, dt);  /* v350 治愈路灯花：3x3 友方植物 1%/秒 */
}

/* 后置独占组件：在附加效果之后，先 Radial 后 Fan。 */
static int plant_components_try_late(BattlePlantsContext *ctx, Plant *p, int r, int c,
        const TowerDefensePlantRow *d, float dt) {
    if (comp_radial_try(ctx, p, r, c, d, dt))     return 1;
    if (comp_fan_try(ctx, p, r, c, d, dt))        return 1;

    return 0;
}

static int plant_try_components(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    /* ================= 组件级机制（v19）=================
     *
     * 一部分独占组件（如三叶草、清墓碑、大嘴花）无法仅从攻击字段重建：
     * 即使 flags / fireInterval / projectile 为空，实际行为仍写在 C# 组件里。
     * 另一些是附加组件（光环、魔法状态、封印泡泡），可以与常规射击或近战
     * 同时运行。因此必须在普通三段战斗更新之前先完成组件分发，
     * 但只有明确返回 1 的独占分支才能中断后续普通更新。
     *
     *   三叶草   BloverComponent      一次性吹飞/击退
     *   清墓碑   GravebusterComponent 一次性清墓碑
     *   大嘴花   ChomperComponent     一口吞一只 + 咀嚼
     *   加农炮   CannonComponent      装填 35s 后抛射范围弹
     *   磁力     MagnetComponent      吸走铁器
     */

    /* 顺序契约：前置独占 -> 定时加成 -> 弹簧独占 -> 附加效果 -> 后置独占。
     * 不得将全部 try 移到前面：弹簧是在 Cannon/Magnet 之后、光环组件之前。
     * 返回 1 表示停掉此帧的后续射击、产阳光、爆炸、地刺和近战。 */
    if (plant_components_try_early(ctx, p, r, c, d, dt)) return 1;
    plant_components_update_timed(ctx, p, r, c, d, dt);
    if (battle_plant_spring_try(ctx->world, ctx->effects, p, r, c, d, dt)) return 1;
    plant_components_update_additive(ctx, p, r, c, d, dt);
    if (plant_components_try_late(ctx, p, r, c, d, dt)) return 1;
    return 0;
}
typedef struct {
    int lanes, lane_off[5], per_lane, wide, can_back, air_ok;
    int span;    /* v79：横向占几格（索敌射线起点要跟着两格植物往右挪） */
    /* v223：射击最大飞行距离（格），<=0 = 不限。
     * 数据来源是 pb_shot_range()（原作 FireComponent.fireLength），
     * 只有小喷菇 / 海蘑菇 / 小盆菇 等 7 株非 -1。
     * 以前只把它当子弹的 travel_limit，**索敌射线仍打到屏幕右端** ——
     * 于是远处有僵尸时小喷菇照样开火，子弹飞到 3 格就消失，
     * 表现出来就是「射程只有 3 格却一直试图攻击」。 */
    float range_cells;
    /* v341：本行前方有宝箱也开火（只有海盗三线会置 1）。 */
    int chest_buster, rebound;
} PlantShotLayout;
typedef struct { int front, back, air_only, ice_highland; } PlantShotTargets;

static PlantShotLayout plant_shot_layout(int type, int row) {
    PlantShotLayout shot = {0};
    shot.span = pb_plant_col_span(type);
    shot.lanes = pb_shot_lane_count(type);
    if (shot.lanes < 1) shot.lanes = 1;
    if (shot.lanes > 5) shot.lanes = 5;
    for (int i = 0; i < shot.lanes; i++)
        shot.lane_off[i] = pb_shot_row_offset(type, i, row);
    shot.per_lane = pb_shot_per_lane(type);
    if (shot.per_lane < 1) shot.per_lane = 1;
    shot.wide = pb_is_track(type) || pb_check_all_line(type);
    shot.can_back = pb_can_shoot_back(type);
    shot.air_ok = pb_shot_can_hit_air(type);
    shot.range_cells = pb_shot_range(type);
    shot.chest_buster = pb_is_chest_buster(type);
    PbShot trajectory;
    shot.rebound = pb_shot(type, &trajectory) && !trajectory.lob && !trajectory.track &&
                   strcmp(pdef(type)->saveName, "PlantNutpult") != 0;
    return shot;
}

/* v86：all_line 对齐原作 checkAllLine（射线允许命中任意行的僵尸），
 * 但**射线本身**仍要按每条能打到的 lane 各打一条 —— 只打射手本行
 * 那一条水平射线，等于只索敌本行。 */
static int plant_shot_lane_has_target(BattlePlantsContext *ctx, int r, int c,
                                      const PlantShotLayout *shot, int direction, int all_line,
                                      int air_only) {
    for (int lane = 0; lane < shot->lanes; lane++) {
        int row = r + shot->lane_off[lane];
        if (row < 0 || row >= ROWS) continue;
        float y = cell_shot_y(row);
        float end = direction > 0 ? GROUND_RIGHT_S : W2SX(GRID_X);
        /* 两格植物：射线从自己占地区域的边缘起算，别把右半格里的
         * 「正在啃自己的僵尸」误判成前方目标（也别从炮身中间扫起）。 */
        float sx = grid_plant_muzzle_x(c, shot->span, direction) + S(terrain_dx_cell(r,c));
        /* v223：有射程上限的植物（fireLength 非 -1）索敌射线也要截断，
         * 否则「3 格外还有僵尸」照样会让它开火 —— 子弹飞到 limit 就没了，
         * 等于空放。截断点与 fire_bullet_proj 的 travel_limit 同一口径
         * （都从枪口 sx 起算 S(CELL_W)*cells）。 */
        if (direction > 0 && shot->range_cells > 0.0f) {
            float lim = sx + S(CELL_W) * shot->range_cells;
            if (lim < end) end = lim;
        }
        float turn = end;
        int reflector = shot->rebound
            ? battle_rebound_first(ctx->world, row, sx, end, -1, &turn) : -1;
        if (check_ray_hit(ctx, sx, y, turn, y, shot->air_ok, all_line, row, air_only) >= 0)
            return 1;
        if (reflector >= 0) {
            float reflected_end = direction < 0 ? GROUND_RIGHT_S : W2SX(GRID_X);
            if (shot->range_cells > 0.0f) {
                float reach = S(CELL_W) * shot->range_cells;
                reflected_end = direction < 0 ? fminf(reflected_end, sx + reach)
                                              : fmaxf(reflected_end, sx - reach);
            }
            float next_turn = reflected_end;
            (void)battle_rebound_first(ctx->world, row, turn, reflected_end, reflector, &next_turn);
            if (check_ray_hit(ctx, turn, y, next_turn, y, shot->air_ok, all_line, row, air_only) >= 0)
                return 1;
        }
        /* v341 海盗三线射手：本行前方有宝箱也算「有目标」。原作宝箱是
         * TowerDefenseCharacterInstance（isChests），本来就进 checkRay；
         * 移植里它只是占格障碍，射线打不到，不补这一条海盗永远不会
         * 朝宝箱开火。只对 chest_buster 生效。 */
        if (direction > 0 && shot->chest_buster &&
            battle_world_chest_ahead(ctx->world->graves, row, sx))
            return 1;
    }
    return 0;
}

/* v203：磁力玉米投手专用索敌 —— 上中下三行里有没有带铁器（受磁力影响）
 * 的僵尸。强磁状态会跨行磁吸，所以开火判定也要放行相邻两行；否则
 * 「只有本行有僵尸才开火」会让三行检索形同虚设。
 * 判据与 check_ray_hit 一致：非魅惑 / 非濒死 / 非地下 / 非蹦极，且在前方。 */
static int magnet_cornpult_in_rows(BattlePlantsContext *ctx, int r, int c) {
    float sx = terrain_cell_cx(r,c);
    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        Zombie *z = &ctx->world->zombies[k];
        if (!z->used || z->hypno || z->dying) continue;
        if (zombie_underground_hidden(z)) continue;
        if (zombie_bungi_hidden(z)) continue;
        /* v386：铁器或血量 > 500 的高血量目标都算可开火目标。 */
        if (!z->armor && z->hp <= MAG_HEAVY_HP) continue;
        if (abs(z->row - r) > 1) continue;          /* 上 / 中 / 下三行 */
        if (z->x < sx - S(CELL_W) * 0.5f) continue; /* 身后半格内的不算 */
        return 1;
    }
    return 0;
}

static PlantShotTargets plant_shot_targets(BattlePlantsContext *ctx, int type,
                                            int r, int c, const PlantShotLayout *shot) {
    PlantShotTargets targets = {0};
    /* v79 热狗射手：官方 FireComponentDefinition 里 forward / backward 两条
     * checkRay 同时存在（backward 的 TargetPosition = -2000），左右两个头
     * 各占一格，所以前后**各自独立**索敌，而不是「前方没僵尸才回头」。
     *
     * v351（用户 2026-11-27）：原来这里要求 span > 1，于是只有热狗算独立，
     * 单格裂荚族退回「前方没僵尸才回头」—— 冰火裂荚因此永远不往后打，
     * 玩家看到的就是「后面那个头不索敌」。
     * 原版 Plant::UpdateShooter()（PVZ-XPLAT-main/src/Lawn/Plant.cpp:953/982）
     * 对 SEED_SPLITPEA 是 FindTargetAndFire(WEAPON_PRIMARY) 与
     * (WEAPON_SECONDARY) 各调一次，两个武器分别用 GetPlantAttackRect()
     * 的前/后两张检测区独立索敌，互不排斥。所以这里对所有 can_back
     * 植物一律独立索敌（普通裂荚、冰火裂荚、冰火裂荚机枪、热狗）。 */
    int both = shot->can_back;

    /* 追踪弹是全屏锁定，本来就不分 lane（v63 口径）。 */
    if (shot->wide && pb_is_track(type)) {
        targets.front = zombie_anywhere(ctx, shot->air_ok, 0) ? 1 : 0;
        /* Only tracking variants use this path. IceCactus fires three lanes. */
        if (targets.front && pb_cactus_air_first(type) && shot->air_ok &&
            zombie_anywhere(ctx, shot->air_ok, 1)) targets.air_only = 1;
        return targets;
    }

    /* v86：旧实现对所有 checkAllLine=1 的植物只在**射手本行**打一条
     * 水平射线，于是三线射手（lane -1/0/+1）与杨桃/星星（lane -2..+2）
     * 明明能打到相邻行，却只有本行有僵尸时才开火。
     * 原版依据：
     *   Plant.cpp:808 LaunchThreepeater() 对本行 + 上下两行分别
     *     FindTargetZombie(row) 索敌；
     *   Plant.cpp:847 FindStarFruitTarget() 遍历全场景僵尸，按 5 个
     *     发射方向的角度窗口判断（本行左右 / 上下 / 斜 30°）。
     * 杂交版 FireComponent 的 BindCheckRayToGridRow(1,1)/(2,-1) 也是
     * 把 checkRay 绑到相邻两条 gridRow 上。
     * 因此这里按 shot->lanes 逐行打射线，宽植物保留 all_line=1。 */
    int all_line = shot->wide ? 1 : 0;

    /* Match the visible deck, not the flat grid's column-four boundary.
     * A target on any covered high lane raises the whole volley. Air-first
     * collision filtering still runs independently for each needle. */
    const int ice_cactus = shot->lanes == 3 && !strcmp(pdef(type)->saveName, "PlantIceCactus");
    /* Keep the raised pose along the uphill part of either roof. Raising
     * alone is not an attack request: front/back still need a real target. */
    if (ctx->world->is_roof && (ice_cactus || !strcmp(pdef(type)->saveName,"PlantCactus")) &&
        roof_dy_col(ctx->world,c) > roof_dy_col(ctx->world,c+1))
        targets.air_only = 1;
    if (ice_cactus && terrain_is_dave_highland() && r <= DAVE_HIGHLAND_ROWS &&
        !terrain_is_highland_cell(r,c)) {
        /* The fourth row fires diagonally up through the south rim even
         * when the shooter is right of the west rim. Ignore enemies behind. */
        const PlantAnchor *pa = plant_anchor_of(pdef(type)->saveName);
        const float muzzle = terrain_cell_cx(r,c) + (pa && pa->has_muzzle ? S(pa->muzzle_x) : 22.f);
        for (int k = 0; k < ZOMBIE_COUNT; ++k) {
            const Zombie *z = &ctx->world->zombies[k];
            if (!z->used || z->row < 0 || z->row >= ctx->world->rows || z->row >= DAVE_HIGHLAND_ROWS ||
                z->x < muzzle - S(20.f) ||
                abs(z->row-r) > 1 || !plant_target_eligible(z,shot->air_ok,0) ||
                !terrain_on_highland_x(z->x / WORLD_SCALE + CAM_X)) continue;
            targets.front = targets.air_only = targets.ice_highland = 1;
            return targets;
        }
    }

    /* v158：仙人掌族「优先攻击气球僵尸」+ 长高。
     * 原作 FireComponent.cs:3616 GetIdleFireCheckPriorityPassCount(airFirst,
     * checkUse) 返回 2，第 0 轮只跑 collisionFlags & 2（OFF_GROUND）那条
     * check（IsIdleFireCheckInPriorityPass:773），有气球就直接 return，
     * 根本不进地面那轮；同时 FireComponentExtendCactus.IdleProcessing 用
     * CanFireCheckPairOnce(2, 9) 判出 hasPrimaryTarget -> ToUp -> UpFire。
     * 移植版这里同样先单独打一轮「只看气球」的射线：命中即进入对空模式
     * （targets.air_only 供动画选型，Bullet.air_first 供命中过滤）。
     * 气球全部落地 / 打爆后自动回落到下面的普通地面索敌，即 ToDown。 */
    if (pb_cactus_air_first(type) && shot->air_ok &&
        plant_shot_lane_has_target(ctx, r, c, shot, 1, all_line, 1)) {
        targets.front = 1;
        targets.air_only = 1;
        return targets;
    }

    /* 前三行低处的仙人掌面对高台僵尸也保持高姿态。
     * v281：原来只判 r==2，第 1、2 行的仙人掌会被 highland_wall_hit() 的
     * 台阶判定吃掉刺（低地直线弹撞台阶），玩家看到「只有第三行的仙人掌打得着」。 */
    if (!ice_cactus && pb_cactus_air_first(type) && battle_map_dave_highland(g_level) && r < 3 && c < 4) {
        float edge = W2SX(GRID_X + 4.0f * CELL_W);
        for (int k = 0; k < ZOMBIE_COUNT; ++k) {
            const Zombie *z = &ctx->world->zombies[k];
            if (z->used && !z->hypno && !z->dying && z->row == r && z->x >= edge &&
                !zombie_underground_hidden(z) && !zombie_bungi_hidden(z)) {
                targets.front = 1; targets.air_only = 1; return targets;
            }
        }
    }
    targets.front = plant_shot_lane_has_target(ctx, r, c, shot, 1, all_line, 0);
    /* v203：磁力玉米投手 —— 本行没有目标时，上中下三行里只要有带铁器的
     * 僵尸也开火（强磁状态跨行磁吸，目标挑选见 fire_bullet_proj 的
     * PlantCornpultM 分支）。维护者 2026-11-10：「如果附近三行有受到磁力
     * 影响的敌人，他都会攻击」。 */
    if (!targets.front && !strcmp(pdef(type)->saveName, "PlantCornpultM"))
        targets.front = magnet_cornpult_in_rows(ctx, r, c);
    /* v314 爆米花投手：三行索敌（本行 ±1）。原作把检查区绑到相邻两行，
     * 所以上下行有怪也会开火；弹丸落点仍由 setup_catapult_lob 按命中的
     * 那只僵尸所在行取（target_row），不会把本行弹打到隔壁行去。 */
    if (!targets.front && !strcmp(pdef(type)->saveName, "PlantPopcornpult"))
        targets.front = row_span_has_target(ctx, r, 1, shot->air_ok);
    if (shot->can_back && (both || !targets.front))
        targets.back = plant_shot_lane_has_target(ctx, r, c, shot, -1, all_line, 0);
    /* v213（维护者 2026-11-11）：热狗射手改成「自动两面开火」——只要任一侧
     * 索到目标，前后两个方向都在同一轮里发射；后向没有僵尸就让子弹空飞，
     * 与原版「两面发射子弹」一致。v351 起 both 恒等于 can_back，裂荚族
     * 仍是被 pb_is_hotdog() 这一道门排除在外，行为不变。 */
    if (both && pb_is_hotdog(type) && (targets.front || targets.back)) {
        targets.front = 1;
        targets.back = 1;
    }
    return targets;
}

/* ---- v314：三株植物按逆向补接用的小工具 ---- */

/* 本格（含叠种槽）里是否种着指定植物。爆米花投手 -> 冰焰南瓜壳 的
 * 换弹判定用；原作是 cell.HasCharacter("PlantPumpkinFireIce")。 */
static int cell_has_plant(Game *w, int r, int c, const char *name) {
    if (!w || !name) return 0;
    if (r < 0 || r >= GRID_MAX_ROWS || c < 0 || c >= GRID_MAX_COLS) return 0;
    for (int s = 0; s < TD_SLOT_COUNT; s++) {
        const Plant *q = &w->plants[r][c][s];
        if (!q->used || q->type <= 0 || q->type > TD_PLANT_COUNT) continue;
        const char *sn = TD_PLANTS[q->type - 1].saveName;
        if (sn && !strcmp(sn, name)) return 1;
    }
    return 0;
}

/* 「本行 + 上下 span 行里有没有能打的目标」。
 * 爆米花投手用：Popcornpult.cs:_Ready 把 fire 的检查区绑到上下各一行
 * （BindCheckAreaShapeToGridRow(0,-1) / (2,+1)），弹丸仍从本行抛出。 */
static int row_span_has_target(BattlePlantsContext *ctx, int r, int span, int air_ok) {
    int lo = r - span, hi = r + span;
    if (lo < 0) lo = 0;
    if (hi >= ROWS) hi = ROWS - 1;
    for (int rr = lo; rr <= hi; rr++) {
        for (int k = 0; k < ZOMBIE_COUNT; k++) {
            const Zombie *z = &ctx->world->zombies[k];
            if (!z->used || z->hypno || z->dying || z->row != rr) continue;
            if (z->air && !air_ok) continue;
            if (zombie_underground_hidden(z) || zombie_bungi_hidden(z)) continue;
            return 1;
        }
    }
    return 0;
}

/* 三叶仙人掌（ThreeCactus.cs:192）：开火进 Jump，头部动画事件 "blow" 调
 *   _bloverComponent.ExecuteLine(base.gridPos.Y)
 * 只处理**本行**，参数取 BloverComponentDefinition 里
 * PlantThreeCactusBlover 那一档（plant_behavior.c::s_blovers）：
 *   length 0.2 / hugeLength 0.0（巨人推不动）/ airLength 0.3 /
 *   blowTime 0.5 / hugeAllowed 0 / airOut 0 / checkLine 1
 * 与三叶草的区别：它**不 Destroy 自己**，每次开火都吹一遍。 */
static void threecactus_blow_line(BattlePlantsContext *ctx, int r) {
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno || z->dying || z->row != r) continue;
        if (td_zombie_is_crush(zdef(z))) continue;          /* hugeAllowed=0 */
        float dist = z->air ? S(CELL_W * 0.3f) : S(CELL_W * 0.2f);
        if (dist <= 0.0f) continue;
        /* BlowBackComponent：距离 / blowTime(0.5s) 的持续推力 */
        z->push_v = dist / 0.5f;
        z->push_t = 0.5f;
    }
    audio_sfx_play("Blover");
}

int battle_cactus_is_raised(const Game *world, const Plant *p) {
    if (!world || !p || !p->used || !pb_cactus_air_first(p->type)) return 0;
    BattlePlantsContext ctx = {(Game *)world, NULL};
    PlantShotLayout shot = plant_shot_layout(p->type, p->row);
    return plant_shot_targets(&ctx, p->type, p->row, p->col, &shot).air_only;
}

/* v324: Independent per-lane fire policies. Keep RNG and spawn ordering
 * inside each policy; plant_fire_lane only selects one and returns. */
static void plant_fire_lane_hamburger(BattlePlantsContext *ctx, Plant *p, int row,
                                       int src_row, int c, const TowerDefensePlantRow *d) {
    /* 汉堡射手：单头 8 连发，每发从 10 弹池抽签（保持 v24 原行为）。 */
    int damage = 20, butter = 0;
    int projectile = pb_hamburger_pick(&ctx->world->plant_rng_state, &damage, &butter);
    if (projectile > 0)
        fire_bullet_proj(ctx, row, c, d, p->type, 1, projectile, (float)damage, butter, src_row);
    return;
}

static void plant_fire_lane_hotdog(BattlePlantsContext *ctx, Plant *p, int row,
                                    int src_row, int c, const TowerDefensePlantRow *d,
                                    PlantShotTargets targets) {
    /* v152 热狗射手：fireProjectileList 的前后 2 个发射头各自独立索敌，
     * 后向头原版 speed=-300 / projectileFlip=true，这里由
     * fire_bullet_proj 的 dir=-1 表达，出膛点自动走
     * grid_plant_muzzle_x(c, span, -1) 从左半格边缘出。
     *
     * v208（维护者 2026-11-10）：弹丸口径改成固定组合，不再走 v152
     * 的加权抽签。
     * v213（维护者 2026-11-11）：口径收敛为「左右两边同时 4 发豌豆
     * + 2 个黄油」，一轮由 6 个 fire 事件驱动（pb_hotdog_burst=6），
     * 剩余发数从 6 到 1：6、3 为黄油，其余为豌豆；即每侧依次
     * 黄油、豌豆、豌豆、黄油、豌豆、豌豆。两侧同一档，保证同时。
     * 开火间隔由植物行 fireInterval=3.0 控制。 */
    int butter = (p->burst_left == 6 || p->burst_left == 3);
    int projectile = proj_by_name(butter ? "Butter" : "Pea");
    float damage = butter ? 40.0f : 20.0f;
    if (projectile <= 0) return;
    if (targets.front)
        fire_bullet_proj(ctx, row, c, d, p->type, 1, projectile, damage, butter, src_row);
    if (targets.back)
        fire_bullet_proj(ctx, row, c, d, p->type, -1, projectile, damage, butter, src_row);
    return;
}

/* v305：杂交三线射手 —— 三行三种火力（上一行豌豆 / 本行冰豌豆 /
 * 下一行两颗豌豆）。每行的弹种与发数都不同，走不了下面那条
 * per_lane 通用循环，这里直接按 row - src_row 分派。 */
static void plant_fire_lane_hybrid_three(BattlePlantsContext *ctx, Plant *p, int row,
                                          int src_row, int c, const TowerDefensePlantRow *d,
                                          PlantShotTargets targets) {
    if (!targets.front) return;
    int off   = row - src_row;
    int pea   = proj_by_name("Pea");
    int snow  = proj_by_name("SnowPea");
    float dmg = d->projectileDamage;
    if (off < 0) {
        if (pea > 0)
            fire_bullet_proj(ctx, row, c, d, p->type, 1, pea, dmg, 0, src_row);
    } else if (off == 0) {
        if (snow > 0)
            fire_bullet_proj(ctx, row, c, d, p->type, 1, snow, dmg, 0, src_row);
    } else if (pea > 0) {
        fire_bullet_proj(ctx, row, c, d, p->type, 1, pea, dmg, 0, src_row);
        fire_bullet_proj_back(ctx, row, c, d, p->type, pea, dmg,
                              QX_THREEPEATER_STAGGER, src_row);
    }
    return;
}

/* v314 玉米旋转机：CornRotater.cs:FireVolley(:163) ——
 *   for i in 0..fireNum(4): CreateProjectileByData(
 *       0, new Vector2(RandfRange(300,400), 0), projectile,
 *       -1, camp, new Vector2(0, RandfRange(-50,50)), overrides)
 * 也就是「一轮 4 颗，每颗初速 300~400 随机、出膛点 y 随机上下偏 50，
 * 全部朝本行直飞」。移植表 fireNum=0、trajectory=3(TRACK)，通用
 * per_lane 循环只会发 1 颗追踪弹，与原作完全是两回事，故整段接管。
 * 弹道走任意角直飞（angle=1），不用 update_track —— 原作这 4 颗
 * 不会拐弯去找目标。 */
static void plant_fire_lane_corn_rotater(BattlePlantsContext *ctx, Plant *p, int row,
                                          int c, const TowerDefensePlantRow *d,
                                          PlantShotTargets targets) {
    if (!targets.front) return;
    int proj = d->projectile;
    if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    PbShot ps;
    if (!pb_shot(p->type, &ps)) return;
    float dmg = d->projectileDamage > 0.0f ? d->projectileDamage : 20.0f;
    float bx = terrain_cell_cx(row,c);
    float by = terrain_cell_shot_y(ctx->world,row,c) - S(plant_fire_lift_at(ctx->world, row, c));
    int air_ok = pb_shot_can_hit_air(p->type);
    audio_sfx_play_pick("ProjectileThrow", 2);
    for (int i = 0; i < 4; i++) {
        float oy = ctx->effects->rndf(-S(50.0f), S(50.0f));
        float sp = ctx->effects->rndf(300.0f, 400.0f);
        /* The random vertical fan is spread on the lawn, not a change in
         * muzzle altitude. In particular the lowest shots must clear a pot. */
        Bullet *kernel = plant_spawn_bullet_angled(ctx, bx, by + oy, row, proj, dmg, sp,
                                                  1.0f, 0.0f, ps.hitRadius, 4.0f, air_ok);
        if (kernel) kernel->fly_z = projectile_launch_z(row,by);
    }
    return;
}
static void plant_fire_lane(BattlePlantsContext *ctx, Plant *p, int row, int src_row, int c,
                            const TowerDefensePlantRow *d, const PlantShotLayout *shot,
                            PlantShotTargets targets, int hamburger, int hotdog) {
    if (hamburger) {
        plant_fire_lane_hamburger(ctx, p, row, src_row, c, d);
        return;
    }
    if (hotdog) {
        plant_fire_lane_hotdog(ctx, p, row, src_row, c, d, targets);
        return;
    }
    if (d->saveName && !strcmp(d->saveName, "PlantThreeHybirdPeater")) {
        plant_fire_lane_hybrid_three(ctx, p, row, src_row, c, d, targets);
        return;
    }

    if (d->saveName && !strcmp(d->saveName, "PlantCornRotater")) {
        plant_fire_lane_corn_rotater(ctx, p, row, c, d, targets);
        return;
    }

    if (targets.front) {
        float dmg_ov = plant_grown_damage(p);
        int raised_cactus = targets.ice_highland ? ICE_CACTUS_DECK :
            (targets.air_only && pb_cactus_air_first(p->type) ? CACTUS_UP : CACTUS_LOW);
        for (int q = 0; q < shot->per_lane; q++) {
            /* v314 玉米卷重炮手：齐射的抛物线高度按发序**递增**阶梯，
             * CabbageCobX.cs:PrepareVolleyProjectileData(:163)：
             *   catapultHeight = Math.Max(100, catapultHeight + num2 * 120)
             *   num2 = currentFireNum - (fireNum - 1) * 0.5
             * 3 发时 num2 = -1 / 0 / +1，相对量是 0 / +120 / +240 的递增台阶
             * （Math.Max 只是兜底，不改变相对错开）。这里直接用 q * 120。
             * 其它植物恒 0，见文件顶部 ProjectileSpawnSpec 的说明。 */
            const float lob_lift_extra =
                (d->saveName && !strcmp(d->saveName, "PlantCabbageCobX") && shot->per_lane > 1)
                    ? (float)q * 120.0f : 0.0f;
            /* v347 魔法海蘑菇：这一发有 15% 概率换成封印泡（50 伤 +
             * 同格扩散 + 目标 3 秒定身），不额外多打一发。 */
            if (sea_magic_roll_seal(ctx, p)) {
                int seal_proj = proj_by_name("MagicBubbleSeal");
                if (seal_proj > 0) {
                    fire_bullet_proj_lift(ctx, row, c, d, p->type, 1, seal_proj,
                                          SEA_MAGIC_SEAL_DMG, 0, src_row,
                                          lob_lift_extra, raised_cactus);
                    continue;
                }
            }
            int projectile = 0, butter = 0;
            float damage = 0.0f;
            /* v117：原版大蒜三线射手的中行发射头不走加权树（恒定
             * GarlicP），上下两行才按 70/30 抽 Garlic / GarlicP。 */
            if (!pb_shot_mix_skip_lane(p->type, row - src_row) &&
                pb_shot_mix(&ctx->world->plant_rng_state, p->type, q, &projectile, &damage, &butter))
                fire_bullet_proj_lift(ctx, row, c, d, p->type, 1, projectile,
                                      damage, butter, src_row, lob_lift_extra, raised_cactus);
            else
                fire_bullet_dir_dmg(ctx, row, c, d, p->type, 1, dmg_ov, src_row,
                                    lob_lift_extra, raised_cactus);
        }
    }
    if (shot->can_back && targets.back) {
        /* v302（维护者 2026-11-15）：冰火裂荚家族的后向头在原版是**另一颗弹**。
         * FireDefinition.fireProjectileList 两条：
         *   [0] HeadRight  checkProjectileId=0 -> FirePea（.res 里 baseDamage 40）
         *   [1] HeadLeft   checkProjectileId=1 / speed=-300 / projectileFlip=true
         *                  -> SnowPea
         * 移植表每行只有一个 d->projectile(=FirePea)，所以此前后向也在打火
         * 豌豆。这里只换后向弹种：方向仍由 dir=-1 反向，减速由
         * pj_frozen("SnowPea") 自动挂上，伤害沿用 d->projectileDamage。
         * 普通裂荚射手（PlantSplitPea）前后都是 Pea，不在特判内。 */
        int back_proj = 0;
        if (d->saveName && (!strcmp(d->saveName, "PlantFireSnowPea") ||
                            !strcmp(d->saveName, "PlantFireSnowPeaG")))
            back_proj = proj_by_name("SnowPea");
        if (back_proj > 0)
            fire_bullet_proj(ctx, row, c, d, p->type, -1, back_proj,
                             d->projectileDamage, 0, src_row);
        else
            fire_bullet_dir(ctx, row, c, d, p->type, -1, src_row);
    }

    /* v314 三叶仙人掌：这一轮真的开火了，才跟着吹一次本行
     * （原作的吹风挂在 Jump 动画的 blow 事件上，与 FireReady 同一拍）。
     * 放在末尾，正向/后向分支都已处理完，不影响发射逻辑。 */
    if (targets.front && d->saveName && !strcmp(d->saveName, "PlantThreeCactus"))
        threecactus_blow_line(ctx, row);
}

/* ---- 向日葵女王：60° 环形追踪弹幕（2026-11-07，按反编译原版还原）----
 * 原版 TowerDefensePlantQueenSunFlower.IdleProcessing（:245-258）：
 * CanFireByData 通过后（FireComponent.cs:1772 CanFire —— 检查存活/对局
 * 进行中/timer 归零/未越过右缘，再 CheckTarget：全场"有没有目标"，
 * **不看发射方向射线**），先 Refresh() 清零计时，再同帧
 * for i in 0..fireNum-1: CreateProjectileByData(0, (600,0), FirePea, ...)
 *   方向 val = FromAngle(360/fireNum*i 度)（fireNum=6，C# 类默认 :85，
 *   场景 .res 未覆盖——旧移植表记 1 是生成器 derive 的连带错误）
 *   overrides.spawnTweenOffset = val*50（出膛点从中心 0.5s 外扩到 +val*50）
 * 弹：Resource_cg625 —— FirePea、baseDamage 40、collisionFlags 11、
 * fireMethodFlags 32 = TRACK 追踪（td_plant.h 女王行 trajectory=3）。
 *
 * 移植侧没有 spawnTween 通道，且弹丸运动是 vx/vy + update_track 重定向
 * （初方向只当"种子"），所以本函数做三点近似，其余逐字段对齐通用分支
 * fire_bullet_proj（:53-105）：
 *   1) 出膛位置直接放 中心+dir*50（对应原版 tween 终点，缺 0.5s 扩散动画）；
 *   2) 初速 dir*600（原版模长 600；追踪更新会重定向并渐近 pb_shot 的 300）；
 *   3) b->track=1 复用通用 update_track 全屏索敌，追踪语义不变。
 * 女王的 .res flags 没有 TD_AF_SHOOT（0x0D00208 里没有 0x4 位），
 * 通用发射分支又要求"前方射线有怪"——语义与原版 CheckTarget（全场任意
 * 目标、不限方向）不符，故在 plant_update_shooting 入口前专用接管；
 * pb_shot() 需要的 SHOOT 位由覆盖表 PBOV_SHOOT 补（海冰菇同套路）。 */
static void fire_queen_ring(BattlePlantsContext *ctx, int r, int c, int ptype,
                            const TowerDefensePlantRow *d) {
    int proj = d->projectile;
    if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    PbShot shot;
    if (!pb_shot(ptype, &shot)) return;   /* TRACK: speed 300, hitRadius 30 */
    int n = (d->fireNum > 0) ? d->fireNum : 1;
    float dmg = d->projectileDamage > 0.0f ? d->projectileDamage : 20.0f;
    int air_ok = pb_shot_can_hit_air(ptype);   /* 仅 Spike 弹种能打气球；纯追踪(FirePea)不再能 */
    float bx = terrain_cell_cx(r,c);
    /* v228：环射（女王/全圆弹幕）的出膛点同样跟随底座。 */
    float by = terrain_cell_shot_y(ctx->world,r,c) - S(plant_fire_lift_at(ctx->world, r, c));
    audio_sfx_play_pick("ProjectileThrow", 2); /* 与通用枪口一致 */
    for (int i = 0; i < n; i++) {
        float ang = (360.0f / (float)n) * (float)i * 3.14159265f / 180.0f;
        float dx = cosf(ang), dy = sinf(ang);
        for (int j = 0; j < BULLET_COUNT; j++) {
            if (ctx->world->bullets[j].used) continue;
            Bullet *b = &ctx->world->bullets[j];
            memset(b, 0, sizeof(*b));
            vampire_tag_shot(ctx, b);
            b->used = 1;
            b->row = r;
            b->ptype = proj;
            b->dmg = dmg;
            b->frozen = pj_frozen(ctx, proj);
            b->dir = 1;
            b->air_hit = air_ok;
            b->x = bx + S(50.0f) * dx;   /* 原版 spawnTweenOffset = dir*50 */
            b->y = by + S(50.0f) * dy;
            b->fly_z = projectile_launch_z(r, by);
            b->vx = dx * 600.0f;         /* 原版初速模长 600 */
            b->vy = dy * 600.0f;
            b->speed = shot.speed;
            b->track = 1;                /* update_track 全屏重定向 */
            b->hit_radius = shot.hitRadius;
            b->ox = b->x;
            b->oy = b->y;
            b->travel_limit = 0.0f;      /* fireLength 缺省 -1 = 不限 */
            break;
        }
    }
}

/* 女王发射推进。返回 1 = 本株由环形弹幕接管，调用方跳过通用发射分支。
 * 原版 CanFire: timer 未到就返回 false，**不做索敌也不清计时**；
 * 到点 CheckTarget 全场有目标 -> Refresh() 清零并同帧 6 发。
 * 注意：接管只跳过通用发射，产阳光（update_sun）与
 * 3s 近战脉冲（update_melee）仍在主更新链继续跑。 */
static int queen_ring_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                             const TowerDefensePlantRow *d, float dt) {
    if (!pb_is_queen_ring(p->type)) return 0;
    p->fire_timer += dt * plant_fire_rate_mult(p);
    if (p->fire_timer < pb_fire_interval(p->type, d->fireInterval)) return 1;
    /* 全场有可打目标才开火（对齐 CheckTarget）。不满足则保持计时值，
     * 出现目标即可发射——与原版"timer 已过、下次判定立刻可发"一致。 */
    if (!zombie_anywhere(ctx, pb_shot_can_hit_air(p->type), 0)) return 1;
    p->fire_timer = 0.0f;               /* Refresh() */
    plant_visual_prepare(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE, 0.0f);
    fire_queen_ring(ctx, r, c, p->type, d);
    return 1;
}

/* ---- v313 财神金盏花：环形金币弹幕 --------------------------------
 * 原作的发射口径见 gameplay/plant_behavior.c::pb_marigold_pick 的注释：
 * 6 秒一轮、同帧 8 发；出膛点从中心沿 FromAngle(360/8*i) 外扩 50
 * （spawnTweenOffset，移植侧直接放到位），初速固定 (600, 0) 朝右。
 * v366（用户 2026-12-05）：金币弹是**全屏追踪弹**，与女王环射同一条
 * update_track 通道。v313 曾误判成「直线散射」（走 b->angle），表现是
 * 8 发金币各自朝外飞、打不到侧面和身后的僵尸。
 * 原作 CreateProjectileByData(0, new Vector2(600f, 0f), ...) 的初速是
 * **固定朝右水平 600**，val*50 只是 spawnTweenOffset（出膛点偏移），
 * 不是发射方向 —— 转向全靠弹丸自身的 track。 */
static void fire_marigold_ring(BattlePlantsContext *ctx, int r, int c, int ptype,
                               const TowerDefensePlantRow *d) {
    int n = (d->fireNum > 0) ? d->fireNum : 8;
    float bx = terrain_cell_cx(r,c);
    /* v228：环射出膛点同样跟随底座。 */
    float by = terrain_cell_shot_y(ctx->world,r,c) - S(plant_fire_lift_at(ctx->world, r, c));
    int air_ok = pb_shot_can_hit_air(ptype);
    audio_sfx_play_pick("ProjectileThrow", 2);
    for (int i = 0; i < n; i++) {
        int proj = 0;
        float dmg = 0.0f;
        if (!pb_marigold_pick(&ctx->world->plant_rng_state, &proj, &dmg)) continue;
        if (proj <= 0) continue;
        float ang = (360.0f / (float)n) * (float)i * 3.14159265f / 180.0f;
        float dx = cosf(ang), dy = sinf(ang);
        for (int j = 0; j < BULLET_COUNT; j++) {
            if (ctx->world->bullets[j].used) continue;
            Bullet *b = &ctx->world->bullets[j];
            memset(b, 0, sizeof(*b));
            vampire_tag_shot(ctx, b);
            b->used = 1;
            b->row = r;
            b->ptype = proj;
            b->dmg = dmg;
            b->camp = BULLET_CAMP_PLANT;
            b->dir = 1;
            b->air_hit = air_ok;
            b->track = 1;                    /* v366：全屏追踪（同女王环射） */
            b->x = bx + S(50.0f) * dx;       /* spawnTweenOffset = dir*50 */
            b->y = by + S(50.0f) * dy;
            b->fly_z = projectile_launch_z(r, by);
            b->vx = dx * S(600.0f);
            b->vy = dy * S(600.0f);
            b->speed = S(600.0f);
            b->hit_radius = S(20.0f);
            b->ox = b->x;
            b->oy = b->y;
            break;
        }
    }
}

/* 财神金盏花发射推进。返回 1 = 已接管，调用方跳过通用发射分支。
 * 与 queen_ring_update 同口径：到点且全场有目标才发，缺目标时保留
 * 计时值，僵尸一出现当帧即可开火。 */
static int marigold_ring_update(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                const TowerDefensePlantRow *d, float dt) {
    if (!pb_is_marigold_ring(p->type)) return 0;
    p->fire_timer += dt * plant_fire_rate_mult(p);
    if (p->fire_timer < pb_fire_interval(p->type, d->fireInterval)) return 1;
    if (!zombie_anywhere(ctx, pb_shot_can_hit_air(p->type), 0)) return 1;
    p->fire_timer = 0.0f;
    plant_visual_prepare(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE, 0.0f);
    fire_marigold_ring(ctx, r, c, p->type, d);
    return 1;
}

/* Target acquisition, burst timing and emission stay separate. A missing
 * target resets fire_timer but does not consume or clear an existing burst. */
/* 普通发射索敌修正：
 * 先按植物布局完成常规索敌，再覆盖坚果投手的 4 格射程与杨桃全场触发。
 * 这一步不消耗任何 RNG，必须早于火力计时和动作准备。 */
static PlantShotTargets plant_shooting_find_targets(BattlePlantsContext *ctx, Plant *p,
        int r, int c, const TowerDefensePlantRow *d, const PlantShotLayout *shot) {
    PlantShotTargets targets = plant_shot_targets(ctx, p->type, r, c, shot);
    /* v194：坚果投手只在身前 4 格内索敌。通用索敌是整行到 groundRight 的
     * 长射线，而弹丸只有 4 格射程，不对远处空气开火才符合手感。 */
    if (!strcmp(d->saveName, "PlantNutpult")) {
        float sx = grid_plant_muzzle_x(c, 1, 1) + S(terrain_dx_cell(r,c));
        float end = sx + S(CELL_W * NUTPULT_RANGE_CELLS);
        if (end > GROUND_RIGHT_S) end = GROUND_RIGHT_S;
        targets.front = check_ray_hit(ctx, sx, cell_shot_y(r), end,
                                      cell_shot_y(r), shot->air_ok, 0, r, 0) >= 0;
        targets.back = 0;
    }
    /* v185：原版 Plant.cpp:847 FindStarFruitTarget() 遍历全场僵尸，本行
     * 左侧（正左那颗星）与上下相邻行（正上/正下两颗）同样会触发开火；
     * 常规射线只朝右扫，故这里补一次全场判定。 */
    if (is_starfruit_five(d->saveName) && !(targets.front || targets.back) &&
        zombie_anywhere(ctx, shot->air_ok, 0)) targets.front = 1;
    return targets;
}

/* 齐射开始：只有 fire_timer 达阈值且 burst_left 未装填时才执行。
 * 重置计时 -> 设置发数 -> 大喷菇雾团 -> 招财猫金币概率，顺序不可随意交换；
 * 尤其招财猫只在“一轮齐射”的起手抽签，不能放到逐发发射里。 */
static void plant_shooting_begin_burst(BattlePlantsContext *ctx, Plant *p, int r, int c,
        const TowerDefensePlantRow *d, int hamburger, int hotdog) {
    if (p->burst_left <= 0 && p->fire_timer >= pb_fire_interval(p->type, d->fireInterval)) {
        float offset = pb_fire_interval_offset(p->type);
        p->fire_timer = ctx->effects->rndf(offset, offset * 2.0f);
        /* v351（用户 2026-11-27）：裂荚族的 fireNum 数的是「发射头个数」
         * （fireProjectileList 里 HeadRight + HeadLeft 两条），不是同一个
         * 头要连发几颗。每跑一拍 plant_fire_lane 已经前后各发一颗，所以
         * 2 头的那两株必须按 fireNum / 2 装填，否则会变成「前 2 后 2」。
         *   普通裂荚 2 -> 1 拍（前 1 + 后 1）
         *   冰火裂荚 2 -> 1 拍（前 1 火 + 后 1 冰）
         * v352（用户 2026-11-27 改回）：冰火裂荚机枪是特例，它的 4 不是
         * 头数而是「同一对头连打 4 拍」，所以不减半 —— 4 拍 x（前 1 火 +
         * 后 1 冰）= 前后各 4。 */
        int volley = (d->fireNum > 0) ? d->fireNum : 1;
        if (pb_can_shoot_back(p->type) && volley > 1 &&
            (!d->saveName || strcmp(d->saveName, "PlantFireSnowPeaG")))
            volley /= 2;
        /* v380（用户）：阳光胆小菇长大后一次攻击发射三枚子弹。 */
        if (p->grown && d->saveName &&
            !strcmp(d->saveName, "PlantScaredySunShroom"))
            volley = 3;
        p->burst_left = hamburger ? pb_hamburger_burst(p->type)
                      : hotdog   ? pb_hotdog_burst(p->type)
                                 : volley;
        p->burst_timer = 0;
        /* v191：投射型大喷菇（冰瓜大喷菇）每轮开火也喷同一段雾；
         * 与近战分支同格复用槽位，不会叠出两份。 */
        if (is_fume_family_puff(d->saveName))
            fume_family_puff(ctx, r, c, FUME_PUFF_LIFE_SEC);
        /* v312 招财猫：一轮齐射抽一次 50% 掉一枚银币（掉在脚边，走
         * 通用金币拾取链）。原作 TowerDefensePlantGoldCat 是每 30 秒
         * 「Timeout("Spawn") -> CreateProjectile」撒一次钱，用户口径改
         * 成挂在攻击动作上，所以计数点放在齐射起手（burst_left 重装）
         * 而不是每颗弹、也不是每次 update。 */
        if (d->saveName && !strcmp(d->saveName, "PlantGoldCat") &&
            ctx->effects->rndf(0.0f, 1.0f) < 0.5f) {   /* 50% */
            battle_world_spawn_coin(ctx->world,
                                    cell_cx(c) + ctx->effects->rndf(-8.0f, 8.0f),
                                    cell_cy(r) - 6.0f,
                                    COIN_KIND_SILVER, COIN_VALUE_SILVER);
        }
    }
}

/* 齐射逐发推进：
 * 保留原有 burst_timer 扣减、杨桃五方向发射和 lane 顺序；
 * 命中这一帧才扣 burst_left，并按汉堡/热狗两头与普通植物设置间隔。
 * 不把整个 burst 一次性展开，否则同屏帧峰值与动画节奏都会改变。 */
static void plant_shooting_emit_burst(BattlePlantsContext *ctx, Plant *p, int r, int c,
        const TowerDefensePlantRow *d, const PlantShotLayout *shot,
        PlantShotTargets targets, int hamburger, int hotdog, float dt) {
    if (!(p->burst_left > 0)) return;
    p->burst_timer -= dt;
    if (!(p->burst_timer <= 0)) return;
    /* v185：原版杨桃系五方向弹，替换掉「5 条水平车道全向右」。 */
    if (is_starfruit_five(d->saveName)) {
        fire_starfruit_five(ctx, r, c, p, d);
    } else {
        for (int lane = 0; lane < shot->lanes; lane++) {
            int row = r + shot->lane_off[lane];
            /* v341 边路补偿：三线系图鉴每株都写着「种植于最上或最下行时，
             * 向前多发射一枚子弹」。种在边行时总有一个发射头指向草坪外，
             * 原作把那一发改打本行前方 —— 于是本行变成两发。旧实现直接
             * continue，边行反而比中间行少一发，正好是图鉴那条的反面。
             *
             * v317 流星：它是「五行各一发」（lanes == ROWS），场外那几路
             * 没有对应的行可补，补回本行会变成种在边行时 3 发全砸本行，
             * 边行反而最强。这种整场覆盖型直接丢弃场外路。 */
            if (row < 0 || row >= ROWS) {
                if (shot->lanes >= ROWS) continue;
                row = r;
            }
            plant_fire_lane(ctx, p, row, r, c, d, shot, targets, hamburger, hotdog);
        }
    }
    p->burst_left--;
    p->burst_timer = (hamburger || hotdog) ? 0.042f : 0.15f;
}

static void plant_update_shooting(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                  const TowerDefensePlantRow *d, float dt) {
    if (!(pb_fire_interval(p->type, d->fireInterval) > 0.0f && pb_is_shooter(p->type))) return;
    /* 2026-11-07 向日葵女王：环形追踪弹幕专用接管（见上方 queen_ring_update） */
    if (queen_ring_update(ctx, p, r, c, d, dt)) return;
    /* v313：财神金盏花的环形金币弹幕（同帧 8 发，见 fire_marigold_ring）。 */
    if (marigold_ring_update(ctx, p, r, c, d, dt)) return;
    PlantShotLayout shot = plant_shot_layout(p->type, r);
    PlantShotTargets targets = plant_shooting_find_targets(ctx, p, r, c, d, &shot);
    /* v158：本轮在对空模式且有长高版贴图时，用 UpFire / ShootingHigh。
     * 原作由 FireComponentExtendCactus.UpEntered() 把 fireAnimeClips 换成
     * upFireAnimeClips；这里按索敌结果逐轮选 kind。表外植物（没有
     * FIRE_UP profile）自动退回普通 Fire，行为不变。 */
    int fire_kind = (targets.air_only &&
                     plant_visual_profile(d->saveName, PLANT_VISUAL_FIRE_UP))
                    ? PLANT_VISUAL_FIRE_UP : PLANT_VISUAL_FIRE;
    if (!(targets.front || targets.back)) {
        plant_visual_cancel_pending(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE);
        plant_visual_cancel_pending(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE_UP);
        p->fire_timer = 0; return;
    }
    p->fire_timer += dt * plant_fire_rate_mult(p);
    if (p->burst_left <= 0) {
        float remaining = pb_fire_interval(p->type, d->fireInterval) - p->fire_timer;
        plant_visual_prepare(&p->visual_action, d->saveName, fire_kind,
                             remaining > 0.0f ? remaining : 0.0f);
    }
    int hamburger = pb_is_hamburger(p->type);
    /* 热狗射手每侧按固定顺序发射 6 发。 */
    int hotdog = pb_is_hotdog(p->type);
    plant_shooting_begin_burst(ctx, p, r, c, d, hamburger, hotdog);
    plant_shooting_emit_burst(ctx, p, r, c, d, &shot, targets, hamburger, hotdog, dt);
}

#define SUN_GLOW_LEAD 0.8f   /* v167：阳光植物出阳光前多早开始辉光（秒） */

/* ---- 向日葵女王：独立产阳光节奏（用户 2026-11-11 平衡性调整）----------
 * 首产：种下后 20 秒，产 50 点，明确拆成 25 + 25 两颗。
 * 之后：每 50 秒一轮，单轮 115 点，按通用 sunOnceMax=50 拆成
 *       50 + 50 + 15 三颗。
 * 通用 plant_update_sun() 只有「固定 5 秒首产 + 单一周期 / 单一产量」，
 * 表达不了「首产与后续的周期、产量都不同」，故女王单独接管；
 * 前导辉光（SUN_GLOW_LEAD）与产出时的视觉动作沿用通用口径。
 * p->sun_seeded 三态：0=未初始化 / 1=等待首产 / 2=首产已完成。 */
#define QUEEN_FIRST_SUN_SEC   20.0f
#define QUEEN_FIRST_SUN_VALUE 25    /* 每颗 25，首产共两颗 = 50 */
static void queen_update_sun(BattlePlantsContext *ctx, Plant *p, int r, int c,
                             const TowerDefensePlantRow *d, float dt) {
    if (!p->sun_seeded) { p->sun_seeded = 1; p->sun_timer = 0.0f; }
    int first = (p->sun_seeded == 1);
    float interval = first ? QUEEN_FIRST_SUN_SEC
                  : (d->produceInterval > 0.0f ? d->produceInterval : QUEEN_FIRST_SUN_SEC);
    p->sun_timer += dt;
    {
        float remain = interval - p->sun_timer;
        float u = (SUN_GLOW_LEAD - remain) / SUN_GLOW_LEAD;
        if (u < 0.0f) u = 0.0f;
        if (u > 1.0f) u = 1.0f;
        p->sun_glow_t = u;
    }
    if (p->sun_timer < interval) return;
    if (first) {
        p->sun_seeded = 2;
        p->sun_timer = 0.0f;
    } else {
        p->sun_timer -= interval;
        if (p->sun_timer >= interval) p->sun_timer = 0.0f;  /* 卡顿最多补一轮 */
    }
    const PlantActionProfile *produce_profile =
        plant_visual_profile(d->saveName, PLANT_VISUAL_FIRE);
    if (produce_profile && !p->visual_action.kind) {
        p->visual_action.kind = PLANT_VISUAL_FIRE;
        p->visual_action.elapsed = 0.0f;
    }
    if (first) {
        for (int i = 0; i < 2; ++i)
            battle_world_spawn_sun(ctx->world,
                    cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f,
                    QUEEN_FIRST_SUN_VALUE);
    } else {
        int num = d->sunNum;
        while (num > 50) {
            battle_world_spawn_sun(ctx->world,
                    cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f, 50);
            num -= 50;
        }
        if (num > 0)
            battle_world_spawn_sun(ctx->world,
                    cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f, num);
    }
}

/* 生产结果分派：这里的判定顺序来自 ProduceComponent，不能把特殊株
 * 合入“产阳光”默认分支。每次 spawn 自己抽掉落位置的 RNG：
 * 例如成长阳光菇按 15+20 两颗产物依次调用，不能为了省代码复用一个随机 x；
 * 产灵感、产卡和产金币都只发本类产物，不额外生成阳光。 */
static void plant_sun_emit_output(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                  const TowerDefensePlantRow *d, int num) {
    /* ---- 产出物按 produceType 分派（v76）----------------------
     * 数据表只有 produceInterval / sunNum，产物类型写在 .res 的
     * ProduceComponentDefinition 里：
     *   NutFlowerProduceComponentDefinition.res:
     *       produceType="Packet", packetName=["PlantNutSeed"]
     *   TowerDefensePlantMariGoldMagnet: produceType="Coin", num=10
     * 原作 ProduceComponent.CreatePacket() 调
     * SpawnPacket(config, pos, 15.0, isFall:false)，卡活 15 秒。
     *
     * PlantNutSeed 的 _Ready/BatchUpdate：timer 到 changeTime 后
     * Destroy() -> DestroySet() 吐 25 阳光 -> Change() 直接
     * Plant("PlantNutFlower")。也就是说「坚果籽」的最终形态就是
     * 另一株坚果向日葵；移植版主表只有 120 株、没有这株中间植物，
     * 因此产出的 Packet 直接指向自己（捡起来免费再种一株），
     * 终局等价，也复用了已有的 selected_packet 种植通路。
     *
     * 产卡/产币时 num（阳光价值）不参与，不能再顺手吐那颗 25 阳光。 */
    if (!strcmp(d->saveName, "PlantLampShroom")) {
        /* v305：灵感菇不产阳光，产出的是一枚「灵感」（金色感叹号）。
         * 生产节奏 / 前导辉光 / 掉落动画全部复用上面那套产阳光特效，
         * 只把产物换成 Inspiration.png 实体（见 battle_world.c）。 */
        battle_world_spawn_inspiration(ctx->world,
                cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f);
    } else if (!strcmp(d->saveName, "PlantNutFlower")) {
        battle_world_spawn_packet(ctx->world, p->type,
                cell_cx(c) + ctx->effects->rndf(-8, 8),
                cell_cy(r) - 10.0f, 15.0f);
    } else if (!strcmp(d->saveName, "PlantMariGoldMagnet")) {
        battle_world_spawn_coin(ctx->world,
                cell_cx(c) + ctx->effects->rndf(-8, 8),
                cell_cy(r) - 10.0f, COIN_KIND_GOLD, 10);
    } else if (!strcmp(d->saveName, "PlantSunFlowerMagic")) {
        battle_world_spawn_magic_sun(ctx->world, r, c, num);
    } else if (!strcmp(d->saveName, "PlantSunFlowerQX")) {
        /* v303：全息向日葵产「科技阳光」。收集后不进阳光栏，而是飞进
         * 卡槽变成下一张卡的 -25（可叠加，见 Game.tech_discount）；
         * 产阳光的前导辉光 / 动作页仍走上面那套通用逻辑。 */
        battle_world_spawn_tech_sun(ctx->world,
                cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f,
                TECH_SUN_VALUE);
    } else if (p->grown && !strcmp(d->saveName, "PlantSunShroom")) {
        /* v223（维护者 2026-11-12）：阳光向日葵长成后一轮 35 阳光，
         * 明确拆成**两颗** 15 + 20（不是一颗 35）。
         * 通用「超过 sunOnceMax=50 才拆」的规则表达不了这个口径。 */
        battle_world_spawn_sun(ctx->world,
                cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f, 15);
        battle_world_spawn_sun(ctx->world,
                cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f, 20);
    } else {
        while (num > 50) {
            battle_world_spawn_sun(ctx->world,
                    cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f, 50);
            num -= 50;
        }
        if (num > 0)
            battle_world_spawn_sun(ctx->world,
                    cell_cx(c) + ctx->effects->rndf(-8, 8), cell_cy(r) - 10.0f, num);
    }
}

/* 通用 ProduceComponent：
 * 首产预置 -> 单个计时器推进 -> 0.8 秒辉光 -> 最多补一轮 ->
 * 生产动画 -> 成长产量 -> 唯一的产物分派。此顺序与原实现一致。
 * 不要给 Coin/Packet 另设第二个 sun_timer += dt：会使周期减半。 */
static void plant_sun_tick_generic(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                   const TowerDefensePlantRow *d, float dt) {
    /* ---- 产阳光：produceInterval 秒一个，价值 sunNum ----
     *
     * 原作的三个细节（ProduceComponent），旧实现一个都没照：
     *   1) 首产固定为种下后第 5 秒（杂交版口径：大部份阳光植物
     *      种下 5 秒掉第一颗，之后才按整周期 produceInterval 走）。
     *      实现：种下首帧把 sun_timer 预置成 interval-5 的「已过时间」，
     *      首次跨越阈值恰好落在第 5 秒，见 sun_seeded。
     *   2) maxCatchUpProductions = 1
     *      掉帧/卡顿最多补 1 次，不会一口气吐一屏阳光。
     *      旧实现每次把计时器清零，长时间卡顿会直接吞掉一整轮产量。
     *   3) sunOnceMax = 50
     *      一次产量超过 50 必须拆成多颗（成长后的双子 100 = 2 颗 50）。
     *
     * 产物类型（produceType）不在这张表里，靠 saveName 分派：
     * Sun（默认）/ Coin（金盏吸金磁）/ Packet（坚果向日葵）。
     * 数据里 sunNum=0 的株以前会照吐一颗 0 值假阳光
     * —— 能捡、捡起来什么都不加，现在归到各自的分派里。
     */
    if (d->produceInterval > 0.0f) {
        float interval = d->produceInterval;
        if (!p->sun_seeded) {
            p->sun_seeded = 1;
            /* 首产固定为种下后第 5 秒（杂交版口径），之后按整周期 produceInterval 走。
             * 预置 interval-5 秒「已过时间」：首次跨越阈值恰好落在第 5 秒，
             * 之后 sun_timer 相对 interval 循环（见下方 -= interval）。
             * interval <= 5 的极端情形直接预置 0（首产即第 interval 秒）。 */
            /* v305 灵感菇：首产也严格是种下后第 10 秒（不像阳光提前到
             * 第 5 秒），用户口径「每 10 秒产生一次灵感」。 */
            p->sun_timer = !strcmp(d->saveName, "PlantLampShroom")
                         ? 0.0f
                         : ((interval > 5.0f) ? (interval - 5.0f) : 0.0f);
        }
        p->sun_timer += dt;
        /* v167：产阳光前导辉光相位。在真正出阳光前的 SUN_GLOW_LEAD 秒内，
         * sun_glow_t 从 0 线性爬到 1；出阳光那一帧 sun_timer>=interval -> u>=1
         * -> 恰好满辉光，出完 sun_timer 归零、下一帧辉光熄灭，下一轮再爬。
         * 休眠（asleep）的植物走不到这里（battle_plants_update_one 早退），
         * 所以睡着的蘑菇不会提前亮，与「不产阳光」一致。 */
        {
            float lead = SUN_GLOW_LEAD;
            float remain = interval - p->sun_timer;   /* 距本次出阳光的剩余时间 */
            float u = (lead - remain) / lead;          /* 进入前导窗前为负，窗内 0..1 */
            if (u < 0.0f) u = 0.0f;
            if (u > 1.0f) u = 1.0f;
            p->sun_glow_t = u;
        }
        if (p->sun_timer >= interval) {
            p->sun_timer -= interval;
            /* 最多补一次：卡顿后剩余时间仍然超出一个周期就直接归零，
             * 否则会连着好几帧每帧吐一颗。 */
            if (p->sun_timer >= interval) p->sun_timer = 0.0f;
            const PlantActionProfile *produce_profile =
                plant_visual_profile(d->saveName, PLANT_VISUAL_FIRE);
            if (produce_profile && !p->visual_action.kind) {
                p->visual_action.kind = PLANT_VISUAL_FIRE;
                p->visual_action.elapsed = 0.0f;
            }
            /* 成长后的产量：阳光向日葵 15->35（拆 15+20）、双子阳光向日葵
             * 25->50、辣椒菇 15->25、胆小小阳光菇 15->25、VIP 坚果 25->50
             * （TD_PLANT_GROW）。 */
            int num = d->sunNum;
            if (p->grown) {
                PbGrow gw;
                if (pb_grow(p->type, &gw) && gw.sun_after >= 0) num = gw.sun_after;
            }
            plant_sun_emit_output(ctx, p, r, c, d, num);
        }
    }
    /* v74 曾把「产币」写成第二个独立的计时块，和上面共用 sun_timer
     * 却又各自 `+= dt` —— 金盏吸金磁的产币周期被悄悄减半（12.5s）。
     * v76 合并成同一个产出周期，Coin / Packet / Sun 只差产物分派。 */
}

static void plant_update_sun(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    /* v197 我是僵尸（用户口径：向日葵不会自己产阳光）：
     * ProduceComponent.cs:333-341 在 IZM 下 PhysicsProcessValidated 直接 return，
     * 根本不进 ProcessTimedProduction。改走 ProcessHealthProduction —— 满血分
     * 6 段，每被僵尸啃掉一段血才产一次 BrainSun；植物被啃死时补齐剩余段。
     * 移植版把这套经济集中在 battle_izm.c::izm_tick()，这里必须早退，且连
     * sun_timer / sun_glow_t 都不能碰：否则预置向日葵仍会每 25 秒白送一颗
     * 阳光、还提前亮起「要产阳光了」的辉光。 */
    if (ctx->world->izm_mode) {
        p->sun_glow_t = 0.0f;
        return;
    }
    /* v212：坚果向日葵「幼体不产卡」——必须长成成体（grown）才开始产卡。
     * 幼体期间连 sun_timer / 辉光都不推进；长成那一帧起从首产相位重新计。
     * 产出的卡是 p->type（自身）的 Packet，种下后走 plant_place_init 重新成为幼体。 */
    if (!p->grown && !strcmp(d->saveName, "PlantNutFlower")) {
        p->sun_glow_t = 0.0f;
        return;
    }
    /* v216：向日葵女王的产阳光节奏与通用规则不同，单独接管（见上方
     * queen_update_sun）。放在 izm_mode / 幼体早退之后，保证我是僵尸
     * 模式下女王同样不产阳光。 */
    if (pb_is_queen_ring(p->type)) {
        queen_update_sun(ctx, p, r, c, d, dt);
        return;
    }
    plant_sun_tick_generic(ctx, p, r, c, d, dt);
}

/* ---- v76 生命重塑者：同格植物折成阳光 --------------------------------
 * 官方「生命重塑者可以将植物转化为阳光」。反编译
 * TowerDefensePlantRelife.cs 的 AnimeStarted() / Explode()：播爆炸动画时
 * 把**同格**所有植物（排除自己、保龄球类、全息投影、异阵营）缩到 0
 * 并标记，Explode() 时对每一个调
 *     character.Recycle(1.0)
 * RecycleComponent.Recycle(percentage=1.0) 再算
 *     sun = (long)(owner.cost * max(0, percentage))
 * 用 SunCreate 上抛一颗等额阳光，然后 destroyAfterRecycle 销毁该植物。
 *
 * 注意范围是「同格」，不是 3×3：3×3 / 1800 伤是它另一条
 * ExplodeComponent 结算（本函数下面的 apply_explode），两件事别混。
 * 移植版用数据表 cost 作为 owner.cost，保龄球/全息没有对应载体，
 * 只排除自身。 */
static void plant_relife_recycle(BattlePlantsContext *ctx, int r, int c, Plant *self) {
    /* v215：整次演出只回收一次。提前触发点与动画结束的兜底结算都会
     * 调到这里；亡语里若又在同一格生成新植物，不能被二次回收。 */
    if (self->relife_recycled) return;
    self->relife_recycled = 1;
    for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
        Plant *q = &ctx->world->plants[r][c][sl];
        if (!q->used || q == self) continue;
        int value = (q->type >= 1 && q->type <= TD_PLANT_COUNT)
                  ? pdef(q->type)->cost : 0;
        /* 被回收：触发该植物的亡语（爆炸/死亡生成等），同时解绑它挂着的壳。
         * 原实现用 PLANT_DIE_RECYCLE 跳过亡语，但生命重塑者按设计应当让
         * 被回收植物也跑一次亡语——用 CRUSH 这一「跑亡语」死法即可。 */
        plant_destroy(ctx->world, q, PLANT_DIE_CRUSH, ctx->effects);
        if (value > 0)
            battle_world_spawn_sun(ctx->world,
                    cell_cx(c) + ctx->effects->rndf(-8, 8),
                    cell_cy(r) - 10.0f, value);
    }
}

/* Presentation lives in the impact pool after the plant is removed. The
 * original line fire expands from its source one cell every 0.025 seconds;
 * damage itself is applied immediately on commit, not by these effects. */
static void explosion_visual_cell(Game *world, int row, int col, float delay, int kind) {
    /* v132：草坪边缘外各多铺一列 —— 伤害窗口已不裁剪边界（见
     * explode_grid_hit），整行火焰/斜线得一路画到格子外才对得上表现。 */
    if (row<0 || row>=ROWS || col<-1 || col>COLS) return;
    for (int i=0;i<IMPACT_POOL_MAX;++i) if (!world->impacts[i].kind) {
        world->impacts[i]=(ImpactVisual){terrain_cell_cx(row,col),
            cell_foot(row)+S(30.0f+roof_dy_col(world,col)+terrain_dy_cell(row,col)), -delay, kind,
            kind==16 ? 13.0f/12.0f : 57.0f/60.0f};
        break;
    }
}
/* 2026-12-12：僵尸侧整行火焰视觉入口（辣椒僵尸自爆 / 冰炬魅惑菇亡语）。
 * 与植物侧 explosion_visual() 的 LINE 分支走同一套铺法：从源列向两侧
 * 每格延迟 0.025s 展开；kind 14 = 火爆辣椒 Fire，15 = 冰焰 IceFire。
 * 伤害早已在调用方一次性结算，这里只补画面，池满静默丢弃。 */
void battle_plants_fire_line_visual(Game *world, int row, int col, int kind) {
    for (int cc = -1; cc <= COLS; ++cc)
        explosion_visual_cell(world, row, cc, 0.025f * (float)abs(cc - col), kind);
}
/* v218：爆炸视觉按植物名查 kind 的公共表。
 *
 * 抽成独立函数是为了让「爆炸坚果（保龄球）复用樱桃炸弹那一发」不用把
 * 数字 13 硬编码到球的命中钩子里：那边传同一个 "PlantCherryBomb" 进来，
 * 拿到的就是樱桃本尊的 kind。以后樱桃在渲染端换特效编号，球自动跟随。
 * 返回 0 = 这株没有云团视觉（调用方据此跳过）。 */
static int explosion_cloud_kind(const char *name) {
    return !strcmp(name,"PlantCherryBomb") ? 13 :
                   /* v320 磁力樱桃炸弹：ExplodeDefinition 的 explodeEffect 就是
                    * CherryBombExplosion.tscn，直接用樱桃那一套云团（13）。
                    * 它没有独立 Explode 动作素材（数据包只有 Idle），所以走
                    * 「引信到点立即结算」那条路，这一份云团就是全部演出。 */
                   !strcmp(name,"PlantMagnetBomb") ? 13 :
                   !strcmp(name,"PlantCherryPea") ? 17 :
                   !strcmp(name,"PlantSunBomb") ? 18 :
                   !strcmp(name,"PlantImitaterW") ? 19 :
                   !strcmp(name,"PlantDoomShroom") ? 20 :
                   !strcmp(name,"PlantDoomShroomF") ? 21 :
                   !strcmp(name,"PlantDoomShroomGar") ? 22 :
                   !strcmp(name,"PlantHypnoDoomShroom") ? 23 :
                   !strcmp(name,"PlantTabooDoomShroom") ? 24 :
                   /* v308：寒冰炸弹没有 Explode 动作素材（plant_extra_actions.h
                    * 里没有它的 PLANT_VISUAL_EXPLODE 条目），不补云团就是
                    * 「闪一下就没了」。复用寒冰加农炮落点那套冰爆云（kind 31）。 */
                   !strcmp(name,"PlantIceBomb") ? IMPACT_EXPLODE_ICE_COB :
                   /* v205：毁灭海草复用**毁灭菇本尊**那一套蘑菇云（用户
                    * 2026-11-10 规格）。它的数据表条目 explodeRange 2.5×2.5 /
                    * explodeHurt 1800 就是毁灭菇那一发，音效也早就在
                    * sfx_plant_table.h 里指向 ExplodeDoomShroom，唯独这份
                    * 视觉表没有它 -> cloud_kind=0 -> 函数直接 return，
                    * 炸完只有一把音效、画面全空（维护者报「没加上特效」）。 */
                   !strcmp(name,"PlantDoomTanglekelp") ? 20 :
                   /* v179：地雷类落点爆炸。原版这三株各有独立粒子场景：
                    *   PotatoMine    -> MineExplosion（土块 + 土豆泥 + 唏噗!!）
                    *   PotatoMineQX  -> MineQXExplosion（冰色碎块）
                    *   CherryMine    -> CherryMineExplosion（果酱 + POWIE!）
                    * 旧实现里它们不在表内 → cloud_kind=0 → 直接 return，
                    * 炸完只有音效、画面全空。 */
                   !strcmp(name,"PlantPotatoMine")   ? IMPACT_EXPLODE_MINE :
                   !strcmp(name,"PlantPotatoMineQX") ? IMPACT_EXPLODE_MINE_QX :
                   !strcmp(name,"PlantCherryMine")   ? IMPACT_EXPLODE_CHERRY_MINE :
                   /* v197：其余土豆雷补上「唏噗!!」。原作这五株的
                    * TowerDefensePlant*ExplodeDefinition.res 里 explodeEffect
                    * 全部指向同一个
                    *   res://Prefab/Particles/Explosion/MineExplosion/MineExplosion.tscn
                    * —— 和土豆雷 / 土豆加农炮落地是**同一套**（16 碎片 +
                    * MineMashed + ExplosionSpudow「唏噗!!」）。此前它们不在
                    * 这张表里，cloud_kind=0 -> 直接 return，炸完只有音效、
                    * 画面全空（维护者 2026-11-10 报「蹼唏！特效没接上」）。 */
                   !strcmp(name,"PlantSunMine")      ? IMPACT_EXPLODE_MINE :
                   !strcmp(name,"PlantIceSunMine")   ? IMPACT_EXPLODE_MINE :
                   !strcmp(name,"PlantMagnetMine")   ? IMPACT_EXPLODE_MINE :
                   !strcmp(name,"PlantWildMine")     ? IMPACT_EXPLODE_MINE :
                   !strcmp(name,"PlantPotatoMineR")  ? IMPACT_EXPLODE_MINE :
                   0;
}

/* kind -> ImpactVisual.life。毁灭菇系 2s（蘑菇云整段）、地雷爆炸 0.95s
 * （碎片 + 拟声字 + 淡出）、其余 1s。抽出来与 explosion_visual_at()
 * 共用，免得保龄球那条路另写一份数字。 */
static float explosion_visual_life(int kind) {
    return kind==19 ? 0.75f
         : (kind>=20 && kind<=24) ? 2.0f
         : (kind>=IMPACT_EXPLODE_COB) ? IMPACT_EXPLODE_LIFE_SEC
         : 1.0f;
}

/* v218：在任意像素锚点上压一条爆炸视觉。
 * 格坐标版本（explosion_visual）与保龄球的自由坐标路径共用这里，
 * 池上限 / 延迟 / 寿命口径只有一处。池满静默丢弃 —— 视觉丢了不影响伤害。 */
static void explosion_visual_at(Game *world, float x, float y, int kind) {
    if (!world || kind <= 0) return;
    for (int i=0;i<IMPACT_POOL_MAX;++i) if (!world->impacts[i].kind) {
        world->impacts[i]=(ImpactVisual){x,y,0.0f,kind,explosion_visual_life(kind)};
        return;
    }
}

static void explosion_visual(Game *world, const PbExplode *ex, int r, int c,
                             const char *name) {
    int cloud_kind=explosion_cloud_kind(name);
    if (cloud_kind) {
        /* v318：地雷系（土豆雷 / 寒光 / 磁力 / 狂野 / 火爆 / 阳光 / 全息 /
         * 樱桃雷 = kind 33..35）的碎片 + 土豆泥 + 唏噗!! 整体再下沉 90
         * 屏幕像素。维护者 2026-12-04 实测：只挪爆炸演出，植物本体不动；
         * 炮弹落点那条（battle.c::projectile_impact）不加，见常量注释。 */
        float mine_dy = (cloud_kind >= IMPACT_EXPLODE_MINE &&
                         cloud_kind <= IMPACT_EXPLODE_CHERRY_MINE)
                      ? MINE_EXPLODE_VISUAL_DY : 0.0f;
        explosion_visual_at(world, terrain_cell_cx(r,c),
            cell_foot(r)+S(roof_dy_col(world,c)+terrain_dy_cell(r,c)-(cloud_kind==19 ? 0.0f : 30.0f)) + mine_dy,
            cloud_kind);
    }
    /* v162b：毁灭菇系（kind 20..24）爆炸后在原地留一个弹坑。
     * 原版 Plant.cpp:4395 的 SEED_DOOMSHROOM 分支在 DoSpecial 里
     * AddACrater(mPlantCol, mRow)->mGridItemCounter = 18000。
     * 自爆结算（explode_settle）与亡语爆炸（battle_plants_explode_visual）
     * 两条路径都汇到本函数，所以在这里统一补上，不会漏掉亡语那一路。
     *
     * v205：毁灭海草走 kind 20，也吃这一行 —— 它只能种在水格，而
     * draw_craters() 的水面分支画的就是 crater_water_day|night.png
     * （原版 GridItem::DrawCrater 的「破碎荷叶」贴图），于是「毁灭菇留坑、
     * 毁灭海草留莲叶」是同一套数据、同一套 180s 寿命，不需要第二套池子。
     * 注意别把这里拆成两个池：水面荷叶与地面弹坑本来就只是同一 GridItem
     * 在不同地形的两套贴图。 */
    if (cloud_kind >= 20 && cloud_kind <= 24)
        battle_world_add_crater(world, r, c);
    if (!pb_explode_is_fire(ex->method)) return;
    int kind=!strcmp(name,"PlantHypnoShroomIce") ? 15 :
             !strcmp(name,"PlantJalaPurify") ? 16 : 14;
    for (int rr=0;rr<ROWS;++rr) for (int cc=-1;cc<=COLS;++cc) {
        int distance = jalapeno_path_distance(ex, rr - r, cc - c);
        if (distance >= 0) explosion_visual_cell(world, rr, cc, 0.025f * (float)distance, kind);
    }
}

/* ImitaterW's Explode callback replaces itself with a random eligible
 * plant from the original ImitaterWallnut packet bank; it deals no damage.
 * Only entries implemented by this port and fitting the occupied slot can be
 * selected, preserving any surrounding shell already protecting this cell. */
/* ImitaterWallnut 卡池里按槽位挑一株（模仿者变身 / 保龄球复活节彩蛋共用）。
 * 返回 0 = 卡池里没有该槽位能用的条目。 */
static int imitater_wallnut_pick(BattlePlantsContext *ctx, int slot) {
    int candidates[64],count=0;
    for(unsigned i=0;i<sizeof(PACKET_CATEGORY_ENTRIES)/sizeof(PACKET_CATEGORY_ENTRIES[0]);++i) {
        const PacketCategoryEntry *e=&PACKET_CATEGORY_ENTRIES[i];
        if(strcmp(e->bank,"ImitaterWallnut")) continue;
        /* v386（用户 2026-12-31）：「只会随机出冒险模式和挑战模式里能获得的
         * 卡。不要随机出其他的坚果。」变身池按冒险/挑战渠道过滤（判定在
         * gameplay/plant_sources.c::plant_has_advchallenge_source，含初始 /
         * 冒险奖励 / 戴夫奖励 / 戴夫原版整批 / 挑战 Packet 奖励，商店货架
         * 不算）—— 掉出去的是 WallnutSale（无任何登记）、MoneyNut
         * （坚果存钱罐，无冒险/挑战登记）与 WallnutABC_A（只在挑战关
         * CH_L0xx_CARDS 出场卡组里、不是通关奖励），共 17 -> 14 种。
         * v390 审计注：ABC_A 恰好也是全卡池唯一没有贴图的
         * （plants_anim/WallnutABC_A 为空、pck 里只有 THJG 自定义皮肤
         * PNG，无标准 Idle 动画）——真被抽到会画成隐形坚果。 */
        if(!plant_has_advchallenge_source(e->name)) continue;
        for(int t=1;t<=TD_PLANT_COUNT;++t) {
            if(strcmp(pdef(t)->saveName,e->name) || pb_slot_of(t)!=slot) continue;
            int duplicate=0;for(int j=0;j<count;++j)if(candidates[j]==t)duplicate=1;
            if(!duplicate && count<(int)(sizeof(candidates)/sizeof(candidates[0])))candidates[count++]=t;
            break;
        }
    }
    if(!count) return 0;
    return candidates[ctx->effects->rnd()%(unsigned)count];
}

static void imitater_wallnut_transform(BattlePlantsContext *ctx,Plant *p,int r,int c) {
    int type=imitater_wallnut_pick(ctx,p->slot);
    if(!type) { plant_destroy(ctx->world, p, PLANT_DIE_REPLACE, NULL); return; }
    int slot=p->slot, shield=p->shield, shield_hp=p->shield_hp;
    float base=pdef(p->type)->hitpoints;
    float hp_scale=base>0.0f ? p->max_hp/base : 1.0f;
    memset(p,0,sizeof(*p)); plant_sprite_new_instance(p);
    p->used=1;p->type=type;p->row=r;p->col=c;p->slot=slot;
    p->shield=shield;p->shield_hp=shield_hp;
    p->hp=p->max_hp=pdef(type)->hitpoints*hp_scale;
    p->floating=pb_is_floating(type) || pb_is_relife(type);
    p->arm_timer=pb_mine_arm_time(type);p->armed=p->arm_timer<=0.0f;
    p->explode_timer=pb_explode_fuse(type);
    p->spawn_timer=pb_is_ally_spawn(type)?pb_ally_spawn_interval(type):0.0f; /* v311 */
}

/* ---- v192 引爆产阳光的「颗数 / 单颗面值」-------------------------------
 * 原作这两种地雷都只调一次 SunCreate(pos, 50)，但项目对数值做过调整，
 * 而且两者口径不同，所以这里按植物名区分：
 *   PlantSunMine     阳光土豆雷   3 × 25 = 75   （v192，用户 2026-11-10 定）
 *   PlantIceSunMine  寒光土豆雷   2 × 50 = 100  （v113，2026-11-07 定）
 * 只影响「炸完掉多少阳光」，不碰爆炸伤害 / 范围 / 寒光土豆雷的全屏冰冻。 */
static void mine_sun_drop_spec(const char *name, int *count, int *value) {
    if (name && !strcmp(name, "PlantSunMine")) {
        *count = 3;
        *value = 25;
        return;
    }
    *count = 2;
    *value = 50;
}

/* ---- v205：毁灭菇系的爆炸 = 炸平本格 -------------------------------------
 *
 * 维护者规格（2026-11-10）：毁灭菇经常被种在**载体**上（花盆 / 莲叶），
 * 自爆后只把自己抹掉、底下的花盆莲叶原样留着，跟「那一格被炸平」不是
 * 一回事。这里在自爆结算的尾巴上把同格除自己以外的植物全部摘掉。
 *
 * 名单 == explosion_visual() 里 kind 20..24 的那 5 株 + 毁灭海草：
 * 它们爆炸都会留坑（水面自动画成破碎荷叶），本格自然也该一起清空，
 * 两处名单必须同步，所以判定只写在这一处、由两边共用。
 *
 * 死法取 PLANT_DIE_REPLACE（「被连带摘除」）：不跑亡语、不播 Gulp、
 * 不留压扁残影 —— 语义是「被爆炸抹掉」而不是「被打死」；
 * 壳 <-> 宿主的关联由 plant_destroy 自己解绑，槽位顺序无依赖。 */
static int is_doom_blast(const char *name) {
    return name &&
           (!strcmp(name, "PlantDoomShroom")      ||
            !strcmp(name, "PlantDoomShroomF")     ||
            !strcmp(name, "PlantDoomShroomGar")   ||
            !strcmp(name, "PlantHypnoDoomShroom") ||
            !strcmp(name, "PlantTabooDoomShroom") ||
            !strcmp(name, "PlantDoomTanglekelp"));
}

/* 清空 (r,c) 上除 self 以外的全部槽位：地面 / 空中 / 花盆 / 莲叶 /
 * 水生 / 南瓜壳，一次扫完。self 之后由 explode_settle 自己走销毁，
 * 所以这里跳过它（先销毁自己会让后面的 q 指针意义变味，也不必要）。 */
static void doom_blast_clear_cell(Game *world, Plant *self, int r, int c) {
    if (!world || r < 0 || r >= world->rows || c < 0 || c >= GRID_MAX_COLS)
        return;
    for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
        Plant *q = &world->plants[r][c][sl];
        if (!q->used || q == self) continue;
        plant_destroy(world, q, PLANT_DIE_REPLACE, NULL);
    }
}

/* ---- v340：烈焰毁灭菇的额外效果（维护者 2026-11-26）--------------------
 * 「烈焰毁灭菇爆炸还会清除掉所有的冰道，并让所有的己方植物暂时免疫
 *  五秒减速和冰冻。」两条都在爆炸结算里一次做完，不新增实体：
 *   · 冰道：整场「所有行」一起烧掉。火爆辣椒只烧自己那一行（见
 *     apply_explode() 的 PB_EXP_LINE 分支），这里是全场口径。清掉之后
 *     雪橇小队 / 雪人雪橇按 v197 的「冰道消失即散架」逻辑在下一帧处理，
 *     不需要在这里补。
 *   · 冷冻免疫：先清掉已有的 freeze / cold_t / cold_weak_t（否则刚被冻住
 *     的植物「免疫」了却还冻在原地），再挂 PLANT_COLD_GUARD_SEC 窗口。
 *     护盾壳与宿主各占一个槽位，各自独立挂表，互不影响。 */
static void doom_f_melt_ice_and_guard(BattlePlantsContext *ctx) {
    if (!ctx || !ctx->world) return;
    Game *w = ctx->world;
    /* v340b：冰道和僵王的冰球一起清。火爆辣椒烧整行时也会顺手
     * counter_classic_boss_balls(BOSS_BALL_ICE)（见 apply_explode 的
     * PB_EXP_LINE 分支），这里对全场每一行做一遍。 */
    for (int r = 0; r < ROWS; ++r) {
        battle_world_clear_ice_row(w, r);
        counter_classic_boss_balls(w, BOSS_BALL_ICE, r);
    }
    for (int r = 0; r < w->rows; ++r)
        for (int c = 0; c < w->cols; ++c)
            battle_plants_heat_cell(w, r, c);
}

/* The conversion covers the whole board. Bosses retain the normal blast rules. */
static void doom_garg_convert(BattlePlantsContext *ctx, const PbExplode *ex,
                              int r, int c, int air_ok) {
    Game *world = ctx->world;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &world->zombies[i];
        if (!z->used || z->dying || z->hypno || z->hp <= 0.0f) continue;
        if (zdef(z)->physique == TD_ZP_BOSS) {
            if (explode_covers(ex, r, c, air_ok, z)) explode_damage(ctx, ex, z, ex->hurt);
            continue;
        }
        if (!battle_zombie_transform_type(world, z, "ZombieGargantuarRedEyes")) continue;
        zombie_hypnotize(z);
        z->hypno_t = 0.0f;
        z->hypno_buff = 0;
        z->shield_hp = 0.0f;
        z->night_frozen = z->night_frozen_arrival = 0;
        z->night_arrival_stop_x = 0.0f;
        z->night_cold_age = z->night_cold_damage_t = 0.0f;
    }
}

/* ---- v387：消消乐糖果（PlantPinata）爆炸结算 --------------------------
 * 原作 TowerDefensePlantPinata.Explode()（cs:41-80）**没有任何伤害**：
 *   1. 攻击组件 SetCheckAreaGridRadius(1,1)（3x3 格窗口）里的非魅惑僵尸
 *      逐个 ArmorClear()（TowerDefenseCharacterInstance.cs:2098）——
 *      对每件护甲 Hurt(1e7)，护甲血池打空、护甲飞脱；本体血量不动。
 *   2. 若自身未被魅惑，以本格为中心的 3x3 里逐格 Destroy 三类地面实体：
 *      TowerDefenseGravestone（墓碑）、TowerDefenseCrater（弹坑）、
 *      名为 ItemLadder 的 TowerDefenseItem —— 扶梯僵尸搭在植物上的
 *      梯子架，移植层即 Plant.ladder 位（v198）。
 *   3. packet.overrideCost = 100：本工程 Sun 传送带按植物表价格扣费，
 *      Pinata 表价本来就是 100，无需额外处理。
 * 覆盖表里 hurt 填 0 会被 explode_resolve 兜成 1800，本结算全程不用
 * ex->hurt（自建 3x3 窗口），无影响。 */
static void pinata_settle(BattlePlantsContext *ctx, Plant *p, int r, int c,
                          const TowerDefensePlantRow *d) {
    PbExplode ex3;
    memset(&ex3, 0, sizeof(ex3));
    ex3.method = PB_EXP_RANGE;
    ex3.rangeX = 1.5f;   /* 与覆盖表一致：3x3 格窗口 */
    ex3.rangeY = 1.5f;
    ex3.hurt   = 0.0f;
    audio_sfx_play(audio_sfx_explode_for(d->saveName, 0));
    explosion_visual(ctx->world, &ex3, r, c, d->saveName);
    /* 1) 3x3 僵尸：只清护甲不掉血。护甲剥离口径与磁力菇一致：
     *    剩余护甲血从 hp / max_hp 两条血里一起扣掉（见磁力吸附实现）。 */
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno || z->dying) continue;
        if (!explode_grid_hit(&ex3, r, c, z)) continue;
        float left = z->armor_hp;
        if (left > 0.0f) {
            z->hp -= left;
            z->max_hp -= left;
            if (z->max_hp < 1.0f) z->max_hp = 1.0f;
            if (z->hp > z->max_hp) z->hp = z->max_hp;
        }
        z->armor = 0;
    }
    /* 2) 3x3 地面实体：墓碑 / 弹坑 / 梯子架，逐格清。 */
    for (int rr = r - 1; rr <= r + 1; ++rr) {
        if (rr < 0 || rr >= ctx->world->rows) continue;
        for (int cc = c - 1; cc <= c + 1; ++cc) {
            if (cc < 0 || cc >= COLS) continue;
            if (battle_world_grave_at(ctx->world, rr, cc))
                battle_world_clear_grave(ctx->world, rr, cc);
            for (int k = 0; k < CRATER_POOL_MAX; ++k) {
                Crater *cr = &ctx->world->craters[k];
                if (cr->used && cr->row == rr && cr->col == cc) cr->used = 0;
            }
            for (int slot = 0; slot < TD_SLOT_COUNT; ++slot) {
                Plant *m = &ctx->world->plants[rr][cc][slot];
                if (m->used && m->ladder) m->ladder = 0;
            }
        }
    }
    plant_destroy(ctx->world, p, PLANT_DIE_EXPLODE, NULL);
}

/* ---- v90 爆炸结算（从 plant_try_explosion 抽出的公共尾部）----
 * 灰烬型自爆引信走完后，如果这株有 Explode 演出动画，就先播动画、
 * 播完再走到这里结算伤害并消失；没有动画的仍立即结算。 */
static void explode_settle(BattlePlantsContext *ctx, const PbExplode *ex,
                           Plant *p, int r, int c, int air_ok,
                           const TowerDefensePlantRow *d) {
    /* v387：消消乐糖果专属结算（见 pinata_settle）：无伤害，只清护甲 +
     * 摧毁墓碑/弹坑/梯子架。必须在其它分派之前拦截。 */
    if (!strcmp(d->saveName, "PlantPinata")) {
        pinata_settle(ctx, p, r, c, d);
        return;
    }
    /* v320 磁力樱桃炸弹：每吸到一只带铁器的僵尸爆炸伤害 +100（原作无上限）。
     * 吸引发生在落位当帧（battle_plant_magnet_bomb_pull），这里只读计数。
     * 用局部副本，不改调用方传进来的 PbExplode。 */
    PbExplode ex_bonus;
    if (p->magnet_pull_n > 0 && !strcmp(d->saveName, "PlantMagnetBomb")) {
        ex_bonus = *ex;
        ex_bonus.hurt += MAGNET_BOMB_PULL_DMG * (float)p->magnet_pull_n;
        ex = &ex_bonus;
    }
    int fullsize=!strcmp(d->saveName,"PlantCherryBomb");
    int living_before=achievements_living(ctx->world,fullsize);
    int imitater=!strcmp(d->saveName,"PlantImitaterW");
    if (!imitater) audio_sfx_play(audio_sfx_explode_for(d->saveName, pb_explode_is_fire(ex->method)));
    explosion_visual(ctx->world,ex,r,c,d->saveName);
    if (imitater) { imitater_wallnut_transform(ctx,p,r,c); return; }
    /* v217：魅惑毁灭菇不再「先炸死再给幸存者补魅惑」，改走上面那条
     * 专属结算（全部倒戈 + 可魅惑者免伤）。 */
    if (!strcmp(d->saveName, "PlantDoomShroomGar"))
        doom_garg_convert(ctx, ex, r, c, air_ok);
    else if (pb_explode_hypno(p->type))
        apply_explode_hypno(ctx, ex, r, c, air_ok);
    else if (ex->method == PB_EXP_BURST)
        apply_explode_burst(ctx, ex, r, c, air_ok, p->type);
    else if (pb_explode_sun(p->type))
        apply_explode_sun(ctx, ex, r, c, air_ok);
    else if (ex->method == PB_EXP_COLD) {
        /* v308 寒冰炸弹：原作 Explode() 只调 CreateColdEffect，没有任何范围
         * 伤害。cold_effect_all() 就是 CreateColdEffect 的移植实现（全场冻结
         * 3s + 20 伤害 + Frozen 音），再补一发冰蓝屏闪。
         * ⚠ 别改成走 apply_explode：那会把 hurt（PB_EXP_COLD 无意义，被
         *   explode_resolve 兜成 1800）当成范围伤害打出去。 */
        cold_effect_all(ctx);
        cold_screen_flash(ctx, 1.0f);
    }
    else
        apply_explode(ctx, ex, r, c, air_ok);
    /* v340：烈焰毁灭菇 —— 全场冰道烧掉 + 己方植物 5 秒冷冻免疫。 */
    if (!strcmp(d->saveName, "PlantDoomShroomF"))
        doom_f_melt_ice_and_guard(ctx);
    /* v312 大蒜辣椒：整行烧完，被波及的活僵尸各被蒜味顶到相邻行。
     * 其它带 PBOV_GARLIC 的植物（大蒜 / 大蒜花盆 / 魅惑大蒜 / 大蒜大嘴花 /
     * 大蒜三线射手）都没有爆炸，pb_explode() 恒 0，走不到这里。 */
    if (pb_is_garlic_repeller(p->type))
        explode_garlic_repel(ctx, ex, r, c, air_ok);
    achievements_battle_explosion(d->saveName,living_before-achievements_living(ctx->world,fullsize));
    /* 寒光土豆雷：原作 Explode()（IceSunMine.cs:125）先调
     *   CreateColdEffect(camp, gridPos, eventList)
     * 再做下面那颗 50 —— 也就是**全屏**冻 3s + 20 伤害 + 每只被冻住的
     * 僵尸各 15 阳光（与寒光菇同一份 eventList，口径见 pb_freeze_sun）。
     * 阳光土豆雷的 eventList 为空，pb_freeze_sun 返回 0，只走下面那段。
     * 排在自身阳光之前，与原作「先冷后阳光」的顺序一致。 */
    if (pb_explode_mine_sun(p->type) && pb_freeze_sun(p->type) > 0) {
        cold_effect_all_ex(ctx, pb_freeze_sun(p->type));
        cold_screen_flash(ctx, 1.0f);   /* v191：寒光土豆雷引爆的冰蓝屏闪 */
    }
    /* 阳光土豆雷 / 寒光土豆雷：引爆后产阳光。
     *   · 阳光土豆雷  3 颗 × 25 = 75（v192，用户 2026-11-10 定）
     *   · 寒光土豆雷  2 颗 × 50 = 100（v113，2026-11-07 定）
     * 颗数 × 面值由 mine_sun_drop_spec() 给，位置在格子中心附近轻微错开，
     * 避免完全重叠；与炸没炸到僵尸无关，走 PBOV_MINE_SUN 覆盖位，
     * 和阳光炸弹的 dieCreate 通道（apply_explode_sun）是两套语义。 */
    if (pb_explode_mine_sun(p->type)) {
        int cnt = 0, val = 0;
        mine_sun_drop_spec(d->saveName, &cnt, &val);
        for (int i = 0; i < cnt; ++i)
            battle_world_spawn_sun(ctx->world,
                    cell_cx(c) + ctx->effects->rndf(-8, 8),
                    cell_cy(r) - (float)i * 6.0f, val);
    }
    /* v205：毁灭菇系 / 毁灭海草炸平本格（花盆、莲叶、叠种、南瓜壳一齐清），
     * 自己留给下面这行 plant_destroy，见 doom_blast_clear_cell 的头注释。 */
    if (is_doom_blast(d->saveName))
        doom_blast_clear_cell(ctx->world, p, r, c);
    /* v303 全息土豆雷：炸完不消失，钻回地下重新上膛（35 秒后再出土）。
     * 其余地雷 / 灰烬仍是一次性销毁。重新上膛必须清掉 exploding 与动作页，
     * 否则演出分支会一直占着这一帧。 */
    if (!strcmp(d->saveName, "PlantPotatoMineQX")) {
        p->armed = 0;
        p->arm_timer = pb_mine_arm_time(p->type);
        p->explode_timer = 0.0f;
        p->exploding = 0;
        p->visual_action.kind = 0;
        p->visual_action.elapsed = 0.0f;
        p->melee_timer = 0.0f;
        return;
    }
    plant_destroy(ctx->world, p, PLANT_DIE_EXPLODE, NULL);
}

/* 接触引爆判定：与原伤害结算保持同一 explode_grid_hit 窗口。
 * LINE 用 jalaMask 逐行，ROW/CROSS 判断是否跨列，SLASH 看任意有效目标；
 * 不加入新过滤条件（例如 dying/hypno），避免改变旧版触发范围。
 * 本函数只判断是否触发，不执行伤害，不消耗随机数。 */
static int plant_explode_contact_trigger(BattlePlantsContext *ctx,
        int type, const PbExplode *ex, int r, int c, int air_ok) {
    int trigger = 0;

    /* v358（2026-12-12，用户报「火爆地雷一出土就炸」）：
     * 土豆雷家族的**接触框**一律是自身所在格（v359 起再加 0.25 格微容差），
     * v316 把 ex.method==PB_EXP_LINE 的触发窗放宽到「本格 ±1 列」，
     * 依据是 ExplodePreviewRectangle 的 160x49 预览框 —— 那是**伤害预览**，
     * 不是 PotatoComponent 的 CanAttackOnContact 触发框。原作
     * TowerDefensePlantPotatoMineR.cs 只是把 readyTime=15 交给 PotatoComponent，
     * 触发走的就是普通土豆雷那套；LINE 只决定引爆后伤害铺满整行。
     * 后果：僵尸还在隔壁格、甚至只是从右侧接近，上膛一完成就炸，
     * 看起来像「一出土就直接爆炸」。这里提前分流到「本格 + 0.25 格微容差」窗口。 */
    /* v371：土豆雷触发窗口与 apply_explode() 的伤害窗口严格共用
     * explode_grid_hit()。此前 v359 的 0.25 格亚格容差把触发框放宽到
     * [c-0.25, c+1.25]，而 0.5 格爆炸半径被 (int) 截断成单格 [c, c+1]，
     * 于是僵尸身体刚蹭进容差就引爆、却不在伤害窗口里（「提前引爆却炸不到」）。
     * 去掉容差后触发与伤害命中同一批僵尸；整行伤害的火爆土豆雷不受影响。 */
    if (pb_is_potato_mine(type)) {
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            if (z->air && !air_ok) continue;
            if (z->row != r) continue;
            if (explode_grid_hit(ex, r, c, z)) { trigger = 1; break; }
        }
        return trigger;
    }

    /* ---- 接触引爆（其余形态）：上膛后踩进判定框才炸 ---- */
    if (ex->method == PB_EXP_LINE) {
        /* 非地雷的 LINE 形态（辣椒系）本来就走引信无条件自爆，
         * 不会进到这条接触分支；这里保留 row 内 ±1 列的旧兜底，
         * 土豆雷家族已在上面提前按本格窗口返回。 */
        for (unsigned m = ex->jalaMask; m; m &= m - 1) {
            int bit = __builtin_ctz(m);
            int rr = r + bit - PB_JALA_BIAS;
            if (rr < 0 || rr >= ROWS) continue;
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used) continue;
                if (z->air && !air_ok) continue;
                if (z->row != rr) continue;
                int zc = zombie_grid_col(z->x);
                if (zc < c - 1 || zc > c + 1) continue;
                trigger = 1; break;
            }
            if (trigger) break;
        }
    } else if (ex->method == PB_EXP_ROW || ex->method == PB_EXP_CROSS) {
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            if (z->air && !air_ok) continue;
            if (battle_zombie_spans_col(z, c)) { trigger = 1; break; }
        }
    } else if (ex->method == PB_EXP_SLASH) {
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            if (z->air && !air_ok) continue;
            trigger = 1; break;
        }
    } else {
        /* v132：与 apply_explode() 共用 explode_grid_hit()。原版的触发框和
         * 伤害框本来就是同一个格窗口，分开写像素公式只会在草坪边缘错开。 */
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used) continue;
            if (z->air && !air_ok) continue;
            if (explode_grid_hit(ex, r, c, z)) { trigger = 1; break; }
        }
    }
    return trigger;
}

/* 已确认引爆：先选择原 Explode 演出（有动画则只设置状态），
 * 无素材则立即结算。不得提前调用 explode_settle：
 * 伤害/亡语与植物销毁必须等原动画播完后由 exploding 分支完成。
 * 爆炸音效也属于 settle，不能在进入演出时提前播放。 */
static void plant_explode_commit(BattlePlantsContext *ctx, Plant *p, int r, int c,
        const TowerDefensePlantRow *d, const PbExplode *ex, int air_ok) {
    /* v97 爆炸音。原作 ExplodeComponent.CommitExplode()
     * （ExplodeComponent.cs:475）里 if (explodeAudio != "") AudioPlay(explodeAudio)，
     * 默认 ExplodeCherrybomb、毁灭菇系 ExplodeDoomShroom、土豆雷系 MineExplosion；
     * 火焰型另有 ExplodeJalapeno（见 pb_explode_is_fire 注释）。 */

    /* ---- v90：有 Explode 演出的先播动画，播完再结算 ----
     * 原作 ExplodeComponent：引信走完 -> explodeAnimeClips(loop=false)
     * -> 动画播完 CompleteExplode() 才结算伤害并消失。旧实现引信一归零
     * 就 p->used=0，植物「嘭」地凭空消失，玩家看不到任何爆炸演出。
     * 现在对有 Explode 动作素材的灰烬植物：进入演出阶段，把结算推迟到
     * 动画播完（见 plant_update_one 的 exploding 早退分支）。 */
    if (plant_visual_profile(d->saveName, PLANT_VISUAL_EXPLODE)) {
        p->exploding = 1;
        p->visual_action.kind = PLANT_VISUAL_EXPLODE;
        p->visual_action.elapsed = 0.0f;
        return;   /* 演出期间由 plant_update_one 早退接管，跳过其余逻辑 */
    }
    /* 无 Explode 素材：保持旧行为，立即结算 */
    explode_settle(ctx, ex, p, r, c, air_ok, d);
    return;
}

int battle_plants_magnet_mine_explode(Game *world, const BattlePlantEffects *effects,
                                     Plant *p, int r, int c) {
    if (!p->used || !effects || !battle_plant_is_magnet_mine(p->type)) return 0;
    /* v380（用户）：「没就绪也能爆炸」—— 僵尸砸 / 碾与 plant_apply_damage 都
     * 直接调本函数，绕过了 plant_try_explosion 的 armed 门。未上膛时直接拒绝，
     * 与普通土豆雷「嫩芽不炸、照常被啃」的口径一致。 */
    if (!p->armed) return 0;
    PbExplode ex;
    if (!pb_explode(p->type, &ex)) return 0;
    BattlePlantsContext ctx = {world, effects};
    battle_plant_magnet_mine_collect(world, r, c);
    explode_settle(&ctx, &ex, p, r, c, pb_can_hit_air(p->type), pdef(p->type));
    return 1;
}

static int plant_try_explosion(BattlePlantsContext *ctx, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {
    /* ---- 一次性爆炸（ExplodeComponent）----
     * 原作五种形态（ExplodeComponent.cs:484），由 ex.method 分派：
     *   PB_EXP_RANGE -> 以自身为中心的矩形（毁灭菇 2.5x2.5 格、土豆雷 0.5x0.5）
     *   PB_EXP_LINE  -> 沿 jalaMask 每行烧**整行**（辣椒类）
     *   PB_EXP_ROW   -> 沿 jalaMask 每列烧**整列**
     *   PB_EXP_CROSS -> 整列 + 整行
     *   PB_EXP_SLASH -> 斜线（近似：本行 + 相邻行各一格）
     *
     * 【为什么以前一半灰烬植物没反应】
     *   辣椒类的 .res 里 explodeRange 是 null（只有预览框 size），
     *   pb_explode() 见到 range=0 就直接返回 0，整棵植物变摆件。
     *   现在这些参数由 plant_behavior_overrides.h 补齐。
     */
    PbExplode ex;

    /* 土豆雷没上膛时**没有**任何引爆能力（原作 PotatoComponent
     * 只在 Charge 状态的 ChargeProcessing 里调 CanAttackOnContact）。
     * 上膛前它就是一片嫩芽：僵尸照常啃，啃光就没了，它自己也不会炸。 */
    int mine = pb_is_potato_mine(p->type);
    if (mine && !p->armed) return 0;
    if (!pb_explode(p->type, &ex)) return 0;

    /* 这株的爆炸能不能波及空中单位（气球）：由植物 collisionFlags
     * 的 OFF_GROUND 位决定。土豆雷/窝瓜这类 1、9 打不到。 */
    int air_ok = pb_can_hit_air(p->type);
    int trigger = 0;

    if (battle_plant_is_magnet_mine(p->type)) {
        if (p->explode_timer <= 0.0f) {
            /* v385：原作的磁力土豆雷在 armed 后就绪状态每帧做两件事
             *   PotatoComponent.ChargeProcessing：任何僵尸踩到本格 -> Explode
             *   TowerDefensePlantMagnetMine.BatchUpdate：磁力组件（checkRange
             *     = 2.5 格）里出现带金属的目标 -> 进 Fire 态，把它们吸到本格
             *     后再爆。
             * 旧实现只认第一种（接触），于是带铁的僵尸站在 2 格外不触发，
             * 「吸周围敌人过来引爆」实战里几乎看不到。现在两条都认：
             * 接触（任意僵尸）或磁力范围内有可吸目标（金属护甲/载具/矿工/
             * 撑杆），都开始 1 秒引信，引信到点 collect 全员吸过来再结算。 */
            for (int i = 0; i < ZOMBIE_COUNT; ++i) {
                const Zombie *z = &ctx->world->zombies[i];
                if (!z->used || z->hypno || z->dying || (!air_ok && z->air)) continue;
                if (zombie_blown_hidden(z) || zombie_underground_hidden(z)) continue;
                if (explode_grid_hit(&ex, r, c, z) ||
                    (battle_plant_magnet_mine_eligible(z) &&
                     battle_plant_magnet_mine_in_range(z, r, c))) {
                    p->explode_timer = 1.0f;
                    break;
                }
            }
            return 0;
        }
        p->explode_timer -= dt;
        if (p->explode_timer > 0.0f) return 0;
        return battle_plants_magnet_mine_explode(ctx->world, ctx->effects, p, r, c);
    }

    if (p->explode_timer > 0.0f) {
        /* ---- 灰烬型：种下即进入引信，到点无条件自爆（v66）----
         *
         * 【旧实现错在哪】以前这里要求「爆炸圈里有僵尸」才炸，于是：
         *   · 种在空地上永远不炸，成了纯摆件；
         *   · 圈里本来就有僵尸时又立刻炸，等于没有引信；
         *   · 整行型（辣椒）要看本行有没有僵尸，僵尸从别行走过去也不炸。
         * 原作根本没有索敌这一步：ExplodeComponent.IdleProcessing()
         * 可运行就发 explode 事件，播 explodeAnimeClips(loop=false)，
         * 动画播完 CompleteExplode() 结算伤害。所以「引信走完就炸」，
         * 炸空也是玩家自己的事。引信时长见 pb_explode_fuse()。 */
        p->explode_timer -= dt;
        if (p->explode_timer > 0.0f) return 0;
        p->explode_timer = 0.0f;
        trigger = 1;
    } else {
        trigger = plant_explode_contact_trigger(ctx, p->type, &ex, r, c, air_ok);
    }

    if (trigger) {
        plant_explode_commit(ctx, p, r, c, d, &ex, air_ok);
        return 1;
    }

    return 0;
}

/* ---- 地刺踩踏后的贴地散粒（v114，玉米地刺专属）------------------------
 *
 * 原版 TowerDefensePlantCorntrop.Attack() 在 AttackAllFlag 之后，一次抽签
 * 生成 4 颗 "Kernal"/"Butter"。但**它们不是「发射出去的子弹」**：
 *   TowerDefenseProjectile.cs:801  isShooter = (fireMethodFlags & 1) &&
 *                                  !useGravity && !useFall → false；
 *   BulletField.cs:8798            useGravity 时 catapultOpen = false；
 *   TowerDefenseProjectile.cs:943  useGravity 只走 PhysiceUpdate() 的 z 轴，
 *     :959  下落且离地 <60 才 SetMonitoring(true)；
 *     :1049 上升期 / 离地 >60 时 CanHitCharacter() 直接 false。
 * 速度 (RandfRange(-20,20), 0) + ySpeedOverride=-200 + gridYOverride=本行，
 * 语义是「脚下原地小跳、落回本行地面才糊到踩在地刺上的僵尸」。
 *
 * v112 曾把它们做成 update_lob() 抛射弹（会自转、会找落点、会画溅射），
 * 玩家看到的是「地刺在抛射子弹」，与原版不符，现按原版重做：
 * 移植版没有 z 高度轴 / BulletField 落地碰撞，等价实现为
 * 「一次抽签 + 4 次落点命中」，全程不进 Bullet 池、不索敌、不飞行。
 *
 * 命中后黄油沿用既有字段（与 battle_damage_projectile_hit 完全一致）：
 *   z->butter=1 / z->butter_time=BUTTER_STUN_SEC(2.5，v213 全局口径)
 *   -> zombie_try_butter() 让 timeScale 归零
 *   -> S_BUTTER_SPLAT 画在僵尸身上。气球免疫（!z->air）。 */
static void spike_scatter_resolve(BattlePlantsContext *ctx, int r, int c,
                                  int ptype, float px, float half) {
    PbSpikeScatter sc;
    if (!pb_spike_scatter(ptype, &sc)) return;
    int proj = 0, butter = 0;
    float dmg = 0.0f;
    if (!pb_spike_scatter_pick(&ctx->world->plant_rng_state, &sc,
                               &proj, &dmg, &butter)) return;
    (void)proj;   /* 仅用于校验弹种表里有 Kernal / Butter */

    /* 每颗散粒取一个原版 ±30 世界单位的落点，只在**本次踩踏判定框内**
     * 找落点附近的僵尸结算；框外的僵尸不吃这一下，和原版落地碰撞一致。 */
    for (int n = 0; n < sc.count; n++) {
        float land_x = px + S(ctx->effects->rndf(-sc.spread_x, sc.spread_x));
        Zombie *hit = NULL;
        float best = 1e9f;
        for (int i = 0; i < ZOMBIE_COUNT; i++) {
            Zombie *z = &ctx->world->zombies[i];
            if (!z->used || z->hypno || z->air) continue;
            if (zombie_underground_hidden(z)) continue;
            if (z->row != r) continue;
            float d = fabsf(z->x - land_x);
            if (d > half || d > S(sc.hit_radius)) continue;
            if (d < best) { best = d; hit = z; }
        }
        if (!hit) continue;
        plant_deal_damage(ctx, hit, dmg, ctx->effects->damage_zombie);
        if (butter) {
            hit->butter = 1;
            hit->butter_time = BUTTER_STUN_SEC;
        }
    }

    /* 贴地碎粒（不飞行）：原版弹丸是可见的玉米粒/黄油块，这里补一个
     * 只在本格脚下原地淡出的短特效（kind 25，battle_render.c draw_impacts）。
     * 一次攻击一个特效，4 片由渲染层铺开。 */
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
        ImpactVisual *v = &ctx->world->impacts[i];
        if (v->kind) continue;
        *v = (ImpactVisual){px,
                            cell_bottom(r) + S(roof_dy_col(ctx->world, c)) - S(18.0f),
                            0.0f, 25, 0.30f};
        break;
    }
}

/* 目标判据：索敌与伤害结算共用这一份过滤。
 * 必须同时排除无效/魅惑、空中、地下矿工、跨行和脚下框外的僵尸。
 * 只统一谓词，不缓存命中列表：实际造成伤害时还要重新扫僵尸池。 */
static int plant_spike_zombie_in_box(const Zombie *z, int r, float px, float half) {
    if (!z->used || z->hypno) return 0;
    if (z->air) return 0;               /* 气球等飞行单位不踩地刺 */
    if (zombie_underground_hidden(z)) return 0; /* 矿工地下穿过时免伤 */
    if (z->row != r) return 0;
    if (fabsf(z->x - px) > half) return 0;
    return 1;
}

/* 只回答当前脚下是否至少有一只目标。
 * 这里不伤害，不播放音效；确认命中只触发后续动作准备与结算。 */
static int plant_spike_has_target(BattlePlantsContext *ctx, int r, float px, float half) {
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &ctx->world->zombies[i];
        if (plant_spike_zombie_in_box(z, r, px, half)) return 1;
    }
    return 0;
}

/* 敌人踩入判定框才准备 Attack；离开后取消待播页。
 * 无目标时也保留计时器饱和的规则，不能让动画空挥。 */
static void plant_spike_prepare_visual(Plant *p, const TowerDefensePlantRow *d,
                                       const PbSpike *sk, int in_box) {
    if (!plant_visual_profile(d->saveName, PLANT_VISUAL_ATTACK)) return;
    if (in_box) {
        float remaining = sk->interval - p->spike_timer;
        plant_visual_prepare(&p->visual_action, d->saveName, PLANT_VISUAL_ATTACK,
                             remaining > 0.0f ? remaining : 0.0f);
    } else {
        plant_visual_cancel_pending(&p->visual_action, d->saveName, PLANT_VISUAL_ATTACK);
    }
}

/* 踩踏结算顺序不可调换：音效 -> 重置周期 -> 框内全体逐只伤害 ->
 * 玉米地刺贴地散粒（可能消耗 RNG）。
 * 这里不是跨行 AOE，也不使用 Bullet 池，不能复用通用近战结算。 */
static void plant_spike_apply_attack(BattlePlantsContext *ctx, Plant *p,
                                     int r, int c, const PbSpike *sk, float px, float half) {
    /* 地刺攻击音逐株配置（plant_behavior.c 的 SPIKE_ATTACK_SFX）：
     * 玉米地刺（投黄油）/ 地刺花盆 / 地刺王 / Caltrop 用短促的
     * ProjectileThrow0/1，其余保持 1.48s 的 Spike 长刺音。 */
    int variants = 1;
    const char *sfx = pb_spike_attack_sfx(p->type, &variants);
    if (variants > 1) audio_sfx_play_pick(sfx, variants);
    else              audio_sfx_play(sfx);
    p->spike_timer = 0.0f;

    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &ctx->world->zombies[i];
        if (!plant_spike_zombie_in_box(z, r, px, half)) continue;
        plant_deal_damage(ctx, z, (float)sk->damage, ctx->effects->damage_zombie);
    }
    /* v114：AttackAllFlag 之后，玉米地刺还要在脚下结算 4 颗
     * Kernal / Butter 贴地散粒（15% 概率整轮都是黄油，命中挂
     * 8 秒定身）。原版这次回调两段连着做；不发射任何子弹。 */
    spike_scatter_resolve(ctx, r, c, p->type, px, half);
}

/* ---- 地刺踩踏伤害（v23）----
 *
 * 【为什么单独一段】
 *   v23 加这段时，地刺类的数据表 flags 是 MELEE_AREA|MELEE_ALL 而
 *   **没有 TD_AF_MELEE**，pb_melee() 第一行就返回 0，整株被跳过 ——
 *   地刺种下去既不扎人也不做任何事，僵尸直接走过去（当年用户报的就是
 *   这个）。所以踩踏单独成段：只打本行、只打脚下、节奏独立。
 *   v310：生成器后来给地刺补上了 TD_AF_MELEE（flags 0x2C00014），
 *   pb_melee() 开始返回 1，同一株会被这里和 plant_update_melee() 各
 *   结算一次（20 + 20 = 40 / 1.5s，正好翻倍）。现在由
 *   plant_update_melee() 里的 pb_spike() 排除保证「地刺只走这一条通道」，
 *   两处不要各自删条件。
 *
 * 【原作机制】
 *   每株地刺都挂了一个 AttackComponent，判定框是
 *   ComponentSet 里的 RectangleShape2D size=[73,33]
 *   （宽约 0.9 格、高 33 远小于格高 98，只覆盖脚下这一格）。
 *   框里有僵尸时，每到 attackInterval 就调用
 *       attackComponent.AttackAllFlag(attack, 2)
 *   —— 对框内**所有**僵尸各结算一次 20 点伤害。
 *   脚本取值：
 *     玉米地刺 PlantCorntrop  fireInterval 1.4s
 *     地刺花盆 PlantPotSpike  fireInterval 1.0s
 *     地刺王   PlantSpikeRock fireInterval 0.75s
 *   （地刺王不在可玩表里，参数一并保留，方便以后加卡）
 *
 * 【为什么不并进上面的近战分支】
 *   近战分支的 checkLine=0 表示「跨行 AOE」，而地刺必须
 *   **只打本行**、**只打脚下这一格**，语义正好相反；
 *   节奏也不同（地刺 0.75~1.5s，忧郁菇 2s + 4 连爆）。
 *   混在一起会把地刺变成「隔行扎人」的怪东西。
 *
 * 【和投手的关系】
 *   地刺西瓜投手同时是 SPIKE + 投手，它走上面的射击分支发西瓜，
 *   pb_spike() 会返回 0（数据表没有 MELEE_AREA），
 *   所以不会被误判成会扎人的地刺。 */
static void plant_update_spikes(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                const TowerDefensePlantRow *d, float dt) {
    PbSpike sk;
    if (!pb_spike(p->type, &sk)) return;

    /* 判定框按「AABB 相交」理解：原作是
     * AabbShapeUtil.Intersects(checkRect, zombie.WorldHitRect)，
     * 僵尸的碰撞箱有宽度，所以不能只判断僵尸中心点在框内。
     * 这里给框两端各放宽半个僵尸身位（约 18 世界像素），
     * 让站在格子边缘的僵尸也能被扎到。 */
    const float half = (sk.width * 0.5f + 18.0f) * WORLD_SCALE;
    const float px = plant_hit_cx(r, c, 1);
    const int in_box = plant_spike_has_target(ctx, r, px, half);

    p->spike_timer += dt;
    plant_spike_prepare_visual(p, d, &sk, in_box);
    if (!in_box) {
        /* AttackComponent 只在检测框内有目标时才回调 OnAttack：
         * 没僵尸就停在满值等着，僵尸一踏进来立刻结算，
         * 既不空放也不攒次数。 */
        p->spike_timer = sk.interval;
        return;
    }
    if (p->spike_timer >= sk.interval)
        plant_spike_apply_attack(ctx, p, r, c, &sk, px, half);
}

/* Original SquashComponent: look, leap towards the captured target, land,
 * apply the smash event, then retain the landing pose briefly. */
static int squash_animated(const char *name) {
    /* v308：PlantBungiSquash **不在**这里。它的 JumpUp/JumpDown 只是演出图，
     * 没有 SquashComponent 的追踪 / 跳砸结算；空投砸击 + 升空回场由
     * bungi_squash_update() 独立驱动，见该函数上方说明。 */
    return !strcmp(name,"PlantSquash") || !strcmp(name,"PlantIceSquash") ||
           !strcmp(name,"PlantSquashKing") || !strcmp(name,"PlantPotatoSquash") ||
           !strcmp(name,"PlantSquashCandy");
}
static int squash_begin(BattlePlantsContext *ctx,Plant *p,const PbMelee *ml,int r,int c,int air_ok) {
    int best=-1; float distance=1e30f;
    const float cx=terrain_cell_cx(r,c);
    for(int i=0;i<ZOMBIE_COUNT;++i) {
        Zombie *z=&ctx->world->zombies[i];
        if(!z->used || z->dying || z->hypno || (z->air && !air_ok) || zombie_underground_hidden(z)) continue;
        if(!melee_in_range(ctx,ml,r,c,z)) continue;
        float d=fabsf(z->x-cx); if(d<distance){distance=d;best=i;}
    }
    if(best<0) return 0;
    p->squash_phase=1; p->squash_elapsed=0.0f;
    p->squash_target=battle_zombie_handle(ctx->world->zombies,best);
    p->squash_target_x=ctx->world->zombies[best].x;
    if (!strcmp(pdef(p->type)->saveName,"PlantBungiSquash"))
        p->visual_action.kind=PLANT_VISUAL_JUMP_UP;
    else
        p->visual_action.kind=p->squash_target_x<cx ? PLANT_VISUAL_LOOK_LEFT : PLANT_VISUAL_LOOK_RIGHT;
    p->visual_action.elapsed=0.0f;
    audio_sfx_play("SquasHmm");
    return 1;
}
static void squash_update(BattlePlantsContext *ctx,Plant *p,int r,int c,float dt) {
    if(p->squash_phase==2) {
        p->squash_elapsed+=dt;
        if(p->squash_elapsed>=0.5f) plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, NULL);
        return;
    }
    p->squash_elapsed+=dt;
    float t=p->squash_elapsed;
    const char *sn=pdef(p->type)->saveName;
    int is_bungi=!strcmp(sn,"PlantBungiSquash");
    /* 持续锁定目标横向位置（原作 trackMovingTargetUntilImpact）：落地前跟随移动中的僵尸。 */
    Zombie *tg=battle_zombie_resolve(ctx->world->zombies,p->squash_target);
    if(tg && !tg->dying) p->squash_target_x=tg->x;
    /* 相位时长对齐原作 SquashComponentDefinition；各植物动画帧率不同，故按
     * 自身 JumpUp/JumpDown 的原生时长 ÷ jumpAnimeTimeScale(3) 折算墙钟相位时长，
     * 既还原原作「跳起/降落速度」，又保证每种窝瓜都播完整段动画不截断：
     *   lookCompletionDelay=0.5（看向目标），jumpTravelDuration=0.4 抬升，
     *   descentStartDelay=0.4（顶点悬停），descentDuration=0.1（降落），jumpHeight=120。 */
    const PlantActionProfile *pu=plant_visual_profile(sn,PLANT_VISUAL_JUMP_UP);
    const PlantActionProfile *pd=plant_visual_profile(sn,PLANT_VISUAL_JUMP_DOWN);
    float up_dur  = pu ? (pu->frames/pu->fps)/3.0f : 0.139f;   /* JumpUp @jumpAnimeTimeScale3 */
    float down_dur= pd ? (pd->frames/pd->fps)/3.0f : 0.074f;   /* JumpDown @jumpAnimeTimeScale3 */
    float look_end=0.5f;                  /* 看向目标 + lookCompletionDelay */
    float rise_end=look_end+up_dur;        /* 跳起（抬升） */
    float hang_end=rise_end+0.4f;          /* descentStartDelay：顶点悬停 */
    float drop_end=hang_end+down_dur;      /* 降落 */
    if(t<look_end) {
        /* LOOK：看向目标（LookLeft/Right @lookAnimeTimeScale2，之后保持末帧）。 */
        if(is_bungi) { p->visual_action.kind=PLANT_VISUAL_JUMP_UP; p->visual_action.elapsed=0.0f; }
        else {
            p->visual_action.kind=p->squash_target_x<terrain_cell_cx(r,c) ? PLANT_VISUAL_LOOK_LEFT : PLANT_VISUAL_LOOK_RIGHT;
            p->visual_action.elapsed=t*2.0f;
        }
    } else if(t<rise_end) {
        /* RISE：跳起（JumpUp @3x，up_dur 内播完到达最高点，对应 jumpTravelDuration=0.4 的抬升）。 */
        p->visual_action.kind=PLANT_VISUAL_JUMP_UP;
        p->visual_action.elapsed=(t-look_end)*3.0f;
    } else if(t<hang_end) {
        /* HANG：顶点悬停（descentStartDelay 0.4s，保持 JumpUp 末帧=最高点姿态）。 */
        p->visual_action.kind=PLANT_VISUAL_JUMP_UP;
        p->visual_action.elapsed=pu ? pu->frames/pu->fps : 15.0f/36.0f;
    } else if(t<drop_end) {
        /* DROP：降落（JumpDown @3x，down_dur 内播完，对应 descentDuration=0.1）。 */
        p->visual_action.kind=PLANT_VISUAL_JUMP_DOWN;
        p->visual_action.elapsed=(t-hang_end)*3.0f;
    } else {
        /* LANDING：落地瞬间保持 JumpDown 末帧，等待砸击结算。 */
        p->visual_action.kind=PLANT_VISUAL_JUMP_DOWN;
        p->visual_action.elapsed=pd ? pd->frames/pd->fps : 8.0f/36.0f;
    }
    if(t<drop_end) return;
    int air_ok=pb_melee_can_hit_air(p->type);
    const int king=!strcmp(pdef(p->type)->saveName,"PlantSquashKing");
    const float radius=king ? 1.45f : 0.625f;
    const float damage=king ? 5400.0f : 1800.0f;
    for(int i=0;i<ZOMBIE_COUNT;++i) {
        Zombie *z=&ctx->world->zombies[i];
        if(!z->used || z->dying || z->hypno || (z->air && !air_ok) || zombie_underground_hidden(z)) continue;
        /* King uses a wider 1.45-grid radius and 5400 damage in its
         * SquashComponent definition; ordinary and ice use 0.625 / 1800. */
        if(z->row==r && fabsf(z->x-p->squash_target_x)<=S(CELL_W*radius))
            ctx->effects->damage_zombie(z,damage);
    }
    if(pb_is_ice_squash(p->type)) {
        for(int i=0;i<ZOMBIE_COUNT;++i) {
            Zombie *z=&ctx->world->zombies[i];
            if(z->used && !z->dying && !z->hypno && !z->air) z->freeze=3.0f;
        }
        /* v209 用户：寒冰倭瓜落地后全场植物弱冷冻 5s（对僵尸的 3s 冻结不变）。 */
        plants_deep_cold(ctx, 0.0f, 0.0f, 0.0f, 5.0f);
    }
    audio_sfx_play("GargantuarThump");
    p->squash_phase=2; p->squash_elapsed=0.0f;
    p->visual_action.kind=PLANT_VISUAL_JUMP_DOWN; p->visual_action.elapsed=7.0f/36.0f;
}

/* ================= v308 蹦极窝瓜（PlantBungiSquash）=================
 * 原作 TowerDefensePlantBungiSquash.cs —— 这株**不是**窝瓜，它没有任何
 * SquashComponent 的追踪 / 跳砸结算，只是拿 JumpUp / JumpDown 两张图当演出：
 *
 *   _Ready / PreSpawn -> ApplyPreSpawnAirdrop()
 *       instance.biteHurt = 0;  z = 600;  isGround = false;
 *       sprite.SetAnimation("JumpUp");  OnLand += OnLanded
 *   OnLanded()
 *       sprite.SetAnimation("JumpDown");
 *       SummonBungi();                      <-- 落地同一帧召唤友军蹦极
 *       CreateTimer(0.5).Timeout += Destroy()
 *
 * 原作那套「落地变成一只听你话的蹦极僵尸去偷僵尸」在 v308 实现过，用户明确
 * 不要这个形态（「他会变成蹦极僵尸吗？那个动画不是吧？」），改成本株自己
 * 的空投打击：
 *   种下 -> 从 600 世界单位高处砸下来 -> 对**本格**僵尸结算 4000 伤害
 *        -> 被绳子原路拉回天上 -> 自毁
 * 僵尸侧为召唤形态加的 BUNGI_ALL_SUMMON 分支已随之整段撤除；本株不再生成
 * 任何僵尸，也不再依赖 battle_zombies 的召唤接口。
 *
 * 两段时序（常量在 battle_internal.h，视觉在 battle_render.c 的
 * plant_visual_pose() 同源消费，两处必须一致）：
 *   phase 3 = 空投下落 BUNGI_SQUASH_FALL_SEC，位置按 (1-k^2) 收敛，越落越快
 *   phase 4 = 升空回场 BUNGI_SQUASH_RISE_SEC，位置按 k^2 上抬，升满即消失
 * squash_phase 非 0 还会被 plant_blocks_bite() 认成「不可被啃 / 不可被砸」，
 * 正好对上原作的 biteHurt = 0。 */
#define BUNGI_SQUASH_DAMAGE 4000.0f
static void bungi_squash_update(BattlePlantsContext *ctx, Plant *p, int r, int c, float dt) {
    if (p->squash_phase == 0) {
        /* 落位当帧起手：从 600 世界单位高处被空投下来。 */
        p->squash_phase = 3;
        p->squash_elapsed = 0.0f;
        p->visual_action.kind = PLANT_VISUAL_JUMP_UP;
        p->visual_action.elapsed = 0.0f;
        audio_sfx_play("BungeeScream");
        return;
    }
    p->squash_elapsed += dt;
    if (p->squash_phase == 3) {
        /* JumpUp 在空投期间按墙钟播一次、播完定格末帧（原作也是
         * SetAnimation("JumpUp") 播一遍不循环）。elapsed 必须钳到整段长度，
         * 否则渲染取帧会越界。 */
        {
            const PlantActionProfile *pu =
                plant_visual_profile(pdef(p->type)->saveName, PLANT_VISUAL_JUMP_UP);
            float up_end = (pu && pu->fps > 0.0f) ? (float)pu->frames / pu->fps : 15.0f / 36.0f;
            p->visual_action.kind = PLANT_VISUAL_JUMP_UP;
            p->visual_action.elapsed =
                p->squash_elapsed < up_end ? p->squash_elapsed : up_end;
        }
        if (p->squash_elapsed < BUNGI_SQUASH_FALL_SEC) return;
        /* 落地：切 JumpDown，同一帧结算本格 4000 伤害。
         * 半径取 0.625 格，与 squash_update() 的窝瓜同口径 —— 僵尸贴格边
         * 时中心已经出格，纯 ±0.5 会漏。对空仍按 pb_melee_can_hit_air()
         * 恒 0 处理（窝瓜打不到气球，这株不单开例外）。 */
        p->squash_phase = 4;
        p->squash_elapsed = 0.0f;
        p->visual_action.kind = PLANT_VISUAL_JUMP_DOWN;
        p->visual_action.elapsed = 0.0f;
        {
            /* 与空投动画的格心一致；贴图的留白和根茎校正不属于伤害范围。 */
            const float px = terrain_cell_cx(r,c);
            const float rad = S(CELL_W * 0.625f);
            for (int i = 0; i < ZOMBIE_COUNT; ++i) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used || z->dying || z->hypno) continue;
                if (z->air || zombie_underground_hidden(z)) continue;
                if (z->row != r || fabsf(z->x - px) > rad) continue;
                plant_deal_damage(ctx, z, BUNGI_SQUASH_DAMAGE, ctx->effects->damage_zombie);
            }
        }
        audio_sfx_play("GargantuarThump");
        return;
    }
    /* phase 4：被绳子拉回天上。JumpDown 从第 0 帧播起、播完定格末帧；
     * 高度由 battle_render.c 逐帧抬起，升满即离场。 */
    {
        const PlantActionProfile *pd =
            plant_visual_profile(pdef(p->type)->saveName, PLANT_VISUAL_JUMP_DOWN);
        float hold = (pd && pd->fps > 0.0f) ? (float)pd->frames / pd->fps : 8.0f / 36.0f;
        p->visual_action.kind = PLANT_VISUAL_JUMP_DOWN;
        p->visual_action.elapsed = p->squash_elapsed < hold ? p->squash_elapsed : hold;
    }
    if (p->squash_elapsed >= BUNGI_SQUASH_RISE_SEC)
        plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, NULL);
}

/* ================= 保龄球滚动（BowlingComponent）=================
 * 原作依据：PVZ_Hybrid/pvz_src_decompiled/pvz_src/BowlingComponent.cs
 * 保龄球植物种下即向右滚（rollXVelocity 200~250 随机），撞到僵尸改 Y 方向
 * 上下弹跳（rollYVelocity 250），撞上下边界钳位反弹，撞出屏幕销毁。
 *
 * 关键机制（逐条对齐原作）：
 *   1) 滚动：X 恒正向右，速度 RollEntered 里 GD.RandRange(min,max) 取一次。
 *   2) 碰撞：AABB 重叠判定。原作用 hitLineSave 记上次命中僵尸的行，
 *      同一行内不再重复命中（非 hitLineUse 语义），所以保龄球擦着一排
 *      僵尸只会对「进入新的一行」的第一只结算，不会每只都打。
 *   3) 换向 ChangeSpeed()：命中后若在顶行(gridPos.Y==1)则 Y 向下；底行
 *      (gridPos.Y==rowCount)则 Y 向上；否则有 Y 速度就反转、没 Y 速度随机 ±。
 *      撞上下边界(RollProcessing)时 hitLineSave 重置 -1 再 ChangeSpeed。
 *   4) 命中钩子 OnBowling：标准撞击(BowlingHurt 1800) 之外，7 株差异化
 *      （辣椒爆炸/砸坑/砸击/生巨人/爆炸/模仿者），见 PB_BOWL_*。
 *   5) 金币 fallCoinUse：hitCoinRewards=[0,0,0,10,10,10,20]，第 N 次命中
 *      掉落对应价值（前 3 次不给，第 4~6 次 10，第 7 次起 20）。
 *   6) 相机震动：命中时 CameraShake。移植版无通用 shake 系统，暂以
 *      撞击音效近似（见下方注释）。
 *   7) 出屏销毁：X > groundRight + offscreenDestroyMargin(300 world) 或
 *      X < groundLeft。
 *
 * 坐标：保龄球用自由坐标（屏幕像素），不走 row/col 网格。
 * y 从 cell_bottom(row) 起（底边锚点，与渲染一致）。
 *
 * v124：宿主从 Plant 换成 BowlingBall（游离球池，见 battle_internal.h）。
 * 球不占植物槽位 —— 种下即空出格子可连点连发，僵尸也不会把球当植物啃。
 */

/* 命中金币奖励表（原作 hitCoinRewards 默认值，hitNum 从 1 起）。 */
static const int BOWLING_COIN_REWARDS[] = { 0, 0, 0, 10, 10, 10, 20 };

/* 对单个目标僵尸执行「命中钩子」。on_hit 决定差异化行为。
 * 返回 1 = 该钩子触发后球自身销毁（辣椒/弹坑/窝瓜/生巨人/爆炸都是即死）。 */
/* ---- v124 保龄球球心所在行（落格 / 边界换算用）---- */
static int bowling_ball_row(BattlePlantsContext *ctx, const BowlingBall *b) {
    int best = 0;
    float bestd = fabsf(b->y - cell_bottom(0));
    for (int r = 1; r < ctx->world->rows; ++r) {
        float d = fabsf(b->y - cell_bottom(r));
        if (d < bestd) { bestd = d; best = r; }
    }
    return best;
}

/* ---- v124 把一株植物放到格子上（球落格专用）----
 * 语义与 battle_actions.c 的 plant_place_init 一致，但那个是 static 且属于
 * 种植入口；球落格只需要「空槽位 + 常规初始化」这一小段。 */
static void bowling_plant_land(BattlePlantsContext *ctx, int type, int r, int c) {
    if (type <= 0) return;
    int slot = pb_slot_of(type);
    if (slot < 0 || slot >= TD_SLOT_COUNT) slot = TD_SLOT_GROUND;
    Plant *p = &ctx->world->plants[r][c][slot];
    if (p->used) return;
    memset(p, 0, sizeof(*p)); plant_sprite_new_instance(p);
    p->used = 1;
    p->type = type;
    p->row = r; p->col = c; p->slot = slot;
    p->hp = p->max_hp = pdef(type)->hitpoints;
    p->floating = pb_is_floating(type) || pb_is_relife(type);
    p->arm_timer = pb_mine_arm_time(type);
    p->armed = p->arm_timer <= 0.0f;
    p->explode_timer = pb_explode_fuse(type);
    p->spawn_timer = pb_is_ally_spawn(type) ? pb_ally_spawn_interval(type) : 0.0f; /* v311 */
    /* v130：球落格也是一条落位路径，白天名单内植物同样要入睡。 */
    plant_apply_day_sleep(ctx->world, p);
    /* v214：保龄球落格**不**套骄阳豌豆射手的入睡规则 —— 球赛场上没有天空
     * 阳光、也没有咖啡豆，睡了就再也醒不来，属于纯粹的卡死风险。 */
    /* v135：球落格不经过 plant_place_init。若这格原先罩着壳（宿主被吃掉了），
     * 新落下的坚果要接管那层壳，否则壳会变回纯贴图、不替新株承伤。 */
    plant_shield_bind_cell(ctx->world, r, c);
}

/* ---- v124 复活节彩蛋命中后的落格变身 ----
 * 原作 EasterEgg 命中后先停滚播 Open，播完从 WallnutBowling 卡池挑一株种回
 * 场上（Bowling → AnimeCompleted → Plant()）。移植版没有那段播放等待，直接
 * 在命中当帧把球的位置换算成格子、种下一株随机坚果。卡池复用
 * ImitaterWallnut —— 里面正是各种普通坚果，与原作「变一株坚果」语义一致。 */
static void bowling_imitate_land(BattlePlantsContext *ctx, const BowlingBall *b) {
    int r = bowling_ball_row(ctx, b);
    int c = zombie_col(b->x);
    if (c < 0) c = 0;
    if (c >= COLS) c = COLS - 1;
    int type = imitater_wallnut_pick(ctx, TD_SLOT_GROUND);
    if (!type) return;   /* 卡池空：球直接消失，不落格 */
    /* 本格 → 左右 → 上下：球可能停在两格之间，就近找一格空地。 */
    static const int dr[5] = { 0,  0,  0, -1,  1};
    static const int dc[5] = { 0, -1,  1,  0,  0};
    for (int k = 0; k < 5; ++k) {
        int rr = r + dr[k], cc = c + dc[k];
        if (rr < 0 || rr >= ctx->world->rows || cc < 0 || cc >= COLS) continue;
        if (ctx->world->plants[rr][cc][TD_SLOT_GROUND].used) continue;
        bowling_plant_land(ctx, type, rr, cc);
        return;
    }
}

/* ---- v285：保龄球撞击对护甲的衰减（原作 BowlingHurt.Run）--------------
 * 原作 PVZ_Hybrid/pvz_src_decompiled/pvz_src/
 * TowerDefenseCharacterEventBowlingHurt.cs::Run()：
 *   if (target.HasShield()) num = (name=="ZombiePaper") ? 150 : num*(2.0/9.0);
 *   else if (target.HasHelm()) num *= 2.0/9.0;
 * 标准 num=1800 → 有甲时 400。铁桶(200+1100=1300) / 橄榄球(200+1400=1600)
 * 因此要连撞 4 下才倒；护甲掉光后 HasHelm/HasShield 都为假，才恢复 1800
 * 的一击必杀。这正是原版坚果保龄球「铁桶/橄榄球撞一下不死」的由来。
 *
 * 移植版此前直接 damage_zombie(z, 1800)，PB_BOWL_HURT 的旧注释还声称
 * 「护盾/头盔 ×2/9 由 damage_zombie 处理」，但 battle_damage_normal() 里
 * 完全没有这层衰减（护甲只是 hp 池里的子计数，1800 会一次性把 1600 血
 * 全扣光）—— 这就是所有坚果保龄球关卡「撞一下秒杀铁桶/橄榄球」的根因。
 *
 * 护甲分类沿用 td_zombie_armor_is_shield()（Screendoor/Ladder/Paper = 盾），
 * 其余带甲的（Cone/Bucket/Helmet）= 头盔；armor_hp<=0 视为甲已掉光。
 * 报纸同族（ZombiePaperYeti / ZombiePaperball）按 ZombiePaper 同一口径
 * 给 150，避免 400 一下打穿 150 的报纸甲又变成秒杀。 */
static float bowling_impact_damage(Zombie *z, float damage) {
    const TowerDefenseZombieDef *d;
    if (z->armor_hp <= 0.0f) return damage;         /* 甲已碎：原作不再衰减 */
    d = zdef(z);
    if (td_zombie_armor_is_shield(d))
        return (d->name && strstr(d->name, "Paper")) ? 150.0f
                                                    : damage * (2.0f / 9.0f);
    return damage * (2.0f / 9.0f);                  /* 头盔：路障/铁桶/橄榄球 */
}

/* ---- 命中钩子（差异化）----
 * 返回 0 = 球继续滚；1 = 球自毁；2 = 停滚后落格变植物（模仿者）。 */
static int bowling_apply_hit_hook(BattlePlantsContext *ctx, const BowlingBall *b,
                                  Zombie *z, const PbBowling *cfg) {
    float damage = cfg->damage;
    switch (cfg->on_hit) {
    case PB_BOWL_HURT:
        /* 标准撞击：BowlingHurt num=1800，有护甲时按原作 ×2/9 衰减到 400。
         * 磁坚果（magnet_scale>0）在命中时叠加「已吸护甲血量 × 4.5」的伤害，
         * 见 plant_behavior.c 的 PB_BOWLING 表与 BowlingComponent.BitchUpdate。 */
        plant_deal_damage(ctx, z, bowling_impact_damage(z, damage), ctx->effects->damage_zombie);
        return 0;
    case PB_BOWL_JALA: {
        /* 辣椒坚果：CreateJalapenoFire(1800) 烧整行 + 自毁。
         * 用 PB_EXP_LINE + jalaMask(只烧当前行 offset 0 = bit PB_JALA_BIAS) 复用
         * apply_explode 的整行火烧逻辑（含地下矿工走灰烬通道）。 */
        PbExplode ex;
        ex.method = PB_EXP_LINE;
        ex.hurt = damage;
        ex.rangeX = 0.0f; ex.rangeY = 0.0f;
        ex.jalaMask = 1u << PB_JALA_BIAS;   /* 只烧自己所在那行 */
        apply_explode(ctx, &ex, z->row, zombie_grid_col(z->x), 1 /* 火能烧空中 */);
        audio_sfx_play(audio_sfx_explode_for("PlantJalaNutBowling", 1));
        return 1;
    }
    case PB_BOWL_CRATER:
        /* 弹坑坚果：CraterCreate —— 原作把被撞僵尸所在格变成一个弹坑障碍
         * （TowerDefenseCrater），僵尸本身被坑替代。移植版暂无运行时 Crater
         * 障碍系统（只有地图静态弹坑），以「致死清除」近似，占格语义待补。 */
        plant_deal_damage(ctx, z, damage * 1000.0f, ctx->effects->damage_zombie);
        return 1;
    case PB_BOWL_SQUASH:
        /* 窝瓜坚果：转 SquashComponent.Execute(character) —— 对目标砸击 1800，
         * 然后自毁（原作 Bowling()：MoveClear + SetAlive(false) +
         * _squashComponent.Execute(character)，球本身随之销毁）。
         * v278 起本分支没有球在用（巨型坚果改走 CRUSH），保留待以后需要
         * 「命中即停」的球时直接复用。 */
        plant_deal_damage(ctx, z, damage, ctx->effects->damage_zombie);
        audio_sfx_play("SquasHmm");
        return 1;
    case PB_BOWL_CRUSH:
        z->hp = -1.0f; /* Same lethal contact as a lawn mower. */
        return 0;
    case PB_BOWL_GARG:
        /* Z 坚果：命中即生成一只友方巨人（ZombieGargantuar，hypno 友军），
         * 0.5s 缩放登场，然后自毁。复用 spawn_ally_zombie 的友军生成。 */
        battle_plant_summon_ally_named(ctx->world, ctx->effects, "ZombieGargantuar", z->row, zombie_col(z->x), 0.5f);
        audio_sfx_play("GargantuarThump");   /* 巨人登场重击音 */
        return 1;
    case PB_BOWL_EXPLODE: {
        /* 爆炸坚果（Boom）：ExplodeComponent.Explode + 自毁。
         * 用范围爆炸（Range）结算一次，然后自毁。 */
        PbExplode ex;
        ex.method = PB_EXP_RANGE;
        ex.hurt = damage;
        ex.rangeX = 1.0f; ex.rangeY = 1.0f;
        ex.jalaMask = 0;
        apply_explode(ctx, &ex, z->row, zombie_grid_col(z->x), 1);
        /* v218：爆炸特效**完全复用樱桃炸弹那一发**（用户 2026-11-12 规格）。
         * 樱桃在 explosion_cloud_kind() 里是 kind 13 —— 44 团红云 +
         * 200px 的 POWIE! 拟声字，寿命 1s。这里传同一个名字取 kind，
         * 不抄数字，以后樱桃换特效编号球也跟着走。
         *
         * 锚点用球的自由坐标而不是僵尸所在格：球经常在两格之间撞上
         * 僵尸炸开，用格中心会和球差半格。y 上移 30 与格坐标版本
         * （cell_foot(r) - 30）同一口径 —— 两者都是「贴图底边」。 */
        explosion_visual_at(ctx->world, b->x, b->y - S(30.0f),
                            explosion_cloud_kind("PlantCherryBomb"));
        audio_sfx_play(audio_sfx_explode_for("PlantBowlingWallnutShooterBoom", 0));
        return 1;
    }
    case PB_BOWL_IMITATE:
        /* 复活节彩蛋：停滚 + 变随机坚果，由调用方落格并销毁球。 */
        return 2;
    default:
        plant_deal_damage(ctx, z, damage, ctx->effects->damage_zombie);
        return 0;
    }
}

/* ---- v124 保龄球推进（游离实体，不再走 Plant）----
 * 与 v122 的差异只在宿主：坐标/速度/命中计数都挂在 BowlingBall 上，
 * 销毁就是 b->used = 0，不碰 plants 槽位（格子种下那一刻就已经空出来了）。 */
static void bowling_ball_update(BattlePlantsContext *ctx, BowlingBall *b, float dt) {
    PbBowling cfg;
    if (!pb_bowling(b->type, &cfg)) { b->used = 0; return; }

    /* ---- 首次进入滚动：取横向初速（原作 RollEntered 里 RandRange(min,max)）---- */
    if (!b->started) {
        b->started = 1;
        b->vx = ctx->effects->rndf(cfg.vx_min, cfg.vx_max);
        b->vy = 0.0f;
        b->hits = 0;
        b->last_row = -1;
        /* 滚动音（原作 RollEntered 里 PlayAudio(rollAudioName="Bowling")），只播一次 */
        audio_sfx_play("Bowling");
    }

    /* ---- 推进坐标（自由坐标，屏幕像素）---- */
    float nx = b->x + b->vx * dt;
    float ny = b->y + b->vy * dt;

    /* ---- 上下边界钳位 + 反弹（原作 RollProcessing + ChangeSpeed）----
     * 原作 _topBoundary = GetMapGroundUp() + 50，_bottomBoundary =
     * GetMapGroundDown() - 20。移植版用 cell_bottom 近似：
     * 顶 = cell_bottom(0) - S(50)，底 = cell_bottom(rows-1) + S(20)。
     * 撞界时 hitLineSave 重置 -1，然后走 ChangeSpeed 的随机反转分支。 */
    float top = cell_bottom(0) - S(50.0f);
    float bottom = cell_bottom(ctx->world->rows - 1) + S(20.0f);
    if (ny < top) {
        ny = top;
        b->last_row = -1;
        if (b->vy < 0.0f) b->vy = cfg.vy;
    } else if (ny > bottom) {
        ny = bottom;
        b->last_row = -1;
        if (b->vy > 0.0f) b->vy = -cfg.vy;
    }

    /* ---- 碰撞检测：AABB 相交 ----
     * 原作 ProcessAabbHits 取「球自己的 world hit rect ∩ 僵尸 hit rect」，
     * 坚果 hitbox 接近一格（80×98 world）。僵尸半宽沿用啃食判定口径 24。
     * 一帧可以连撞多只（原作遍历角色列表逐个 HitCharacter，不提前跳出），
     * 但 ChangeSpeed 一帧只调一次 —— 否则同一帧撞三只会被翻三次向、
     * 球在原地震荡。这里用 dir_changed 保证「多只照打、只换一次向」。 */
    const float halfW = S(64.0f);
    const float halfH = S(79.0f);
    int dir_changed = 0;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->dying || z->hypno || zombie_underground_hidden(z)) continue;
        float zcy = cell_bottom(z->row);
        if (fabsf(nx - z->x) > halfW) continue;
        if (fabsf(ny - zcy) > halfH) continue;
        /* 行去重：同一行只算一次（原作 hitLineSave），撞界时已重置。 */
        if (cfg.on_hit == PB_BOWL_CRUSH) {
            if (z->air || z->hp <= 0.0f ||
                fabsf(b->y - zcy) >= S(CELL_H * 0.5f)) continue;
        } else {
            if (b->last_row == z->row) continue;
            b->last_row = z->row;
        }
        b->hits++;

        int hook = bowling_apply_hit_hook(ctx, b, z, &cfg);
        /* v278：碾压型（CRUSH）与标准撞击同属「打中就继续滚」的一类，
         * 同样计入「一颗球连杀」成就；自毁型钩子照旧不计。 */
        achievements_battle_bowling(ctx->world,b,
            (cfg.on_hit==PB_BOWL_HURT || cfg.on_hit==PB_BOWL_CRUSH)
            && (z->dying||z->hp<=0||!z->used));

        if (hook == 2) {
            /* 模仿者：停滚 + 落格变随机坚果（原作变植物时播 Plant 音），球消失。 */
            audio_sfx_play("Plant");
            bowling_imitate_land(ctx, b);
            b->used = 0;
            return;
        }
        if (hook == 1) {
            /* 命中即自毁的钩子（辣椒 / 弹坑 / 窝瓜 / 生巨人 / 爆炸）。 */
            b->used = 0;
            return;
        }

        /* ---- 金币掉落（fallCoinUse，hitCoinRewards）---- */
        int hit_idx = b->hits - 1;
        int reward = 0;
        if (hit_idx >= 0 && hit_idx < (int)(sizeof(BOWLING_COIN_REWARDS)/sizeof(BOWLING_COIN_REWARDS[0])))
            reward = BOWLING_COIN_REWARDS[hit_idx];
        else if (hit_idx >= (int)(sizeof(BOWLING_COIN_REWARDS)/sizeof(BOWLING_COIN_REWARDS[0])))
            reward = BOWLING_COIN_REWARDS[sizeof(BOWLING_COIN_REWARDS)/sizeof(BOWLING_COIN_REWARDS[0]) - 1];
        if (reward > 0)
            battle_world_spawn_coin(ctx->world, nx, ny - S(20.0f), COIN_KIND_GOLD, reward);

        /* 撞击音效（原作 impactAudioName="BowlingImpact"）。 */
        audio_sfx_play("BowlingImpact");

        /* ---- 换向 ChangeSpeed()（命中后改 Y 方向，一帧只换一次）----
         * 原作：hitLineSave==1(顶行)则向下；==rowCount(底行)则向上；
         * 否则有 Y 速度反转、无 Y 速度随机 ±。 */
        if (cfg.on_hit != PB_BOWL_CRUSH && !dir_changed) {
            if (z->row == 0) {
                b->vy = cfg.vy;                 /* 顶行 -> 向下 */
            } else if (z->row == ctx->world->rows - 1) {
                b->vy = -cfg.vy;                /* 底行 -> 向上 */
            } else if (fabsf(b->vy) > 0.01f) {
                b->vy = -b->vy;                 /* 反转 */
            } else if (ctx->effects->rnd() & 1u) {
                b->vy = cfg.vy;                 /* 随机向下 */
            } else {
                b->vy = -cfg.vy;                /* 随机向上 */
            }
            dir_changed = 1;
        }
    }

    /* ---- 落点写入自由坐标 ---- */
    b->x = nx;
    b->y = ny;

    /* ---- 滚动自转 ----
     * 原作保龄球没有独立滚动动画，BowlingComponent.RollProcessing 每物理帧做的
     * 就是 sprite.Rotate(velocity.X / selfRotationDivisor)：
     *   selfRotationDivisor 默认 1000、物理帧 60fps
     *   → 每逻辑单位位移转 0.06 弧度（等价半径 16.7 单位的纯滚动，所以不打滑）
     * 按位移累加，速度被 ChangeSpeed 改过也不会跳；符号直接跟 vx。 */
    b->spin += b->vx * 0.06f * dt;

    /* ---- 出屏销毁：X > groundRight + offscreenDestroyMargin(300 world) ----
     * 原作 ProcessRollingPhysics：X > _groundRight + 300 或 X < _groundLeft。 */
    if (b->x > GROUND_RIGHT_S + S(300.0f) || b->x < W2SX(GRID_X)) {
        b->used = 0;
        return;
    }
}

/* Near-combat eligibility: MINE and SPIKE exemptions must stay together.
 * A mine tagged as melee is only excluded without explicit grid radius. */
static int plant_melee_load_config(Plant *p, const TowerDefensePlantRow *d, PbMelee *ml) {
    /* ---- 近战 / 范围攻击（AttackComponent）----
     * 忧郁菇类（黄油忧郁菇、窝瓜忧郁菇、忧郁菇投手、章鱼忧郁菇等）
     * 不走 FireComponent（没有弹丸），而是 AttackComponent：
     *   attackType="Default"  -> 周期性对范围内僵尸造成伤害
     *   attackInterval        -> 攻击间隔
     *
     * 范围有两种，由 pb_melee 给出：
     *   1) 按格（gridCols/gridRows > 0）
     *      忧郁菇家族在 _Ready() 里调了
     *      SetCheckAreaGridRadius(Vector2I.One)，即 3x3 格。
     *      AttackComponent.cs:1102 用格数算 worldRect。
     *   2) 按像素（gridCols==0）
     *      用 .res 里的 checkShapeResources 尺寸。
     * 原作依据：AttackComponentDefinition.cs / AttackComponent.cs
     *
     * 【这是 AOE，不是单体】
     *   AttackComponent.cs:3331 拿 GetCharactersForGridWindowList()
     *   返回窗口内的**全部**僵尸，再 foreach 逐个 Hurt()。
     *   所以忧郁菇每次攻击会把 3x3 里的每只僵尸都打一遍。
     *
     * 【两类植物要排除在外】
     *   a) 土豆雷类（MINE）：靠 ExplodeComponent 触发，
     *      数据表里同时给了 meleeWidth=70，若也走这里会变成
     *      「每 1.5 秒持续掉 70 血」的怪东西。
     *   b) 跳砸型（smash，窝瓜家族）：只结算一次然后消失。
     */
    int has_melee = pb_melee(p->type, ml);
    /* v310：地刺类只走 plant_update_spikes()，这里必须整株排除。
     *
     * 数据表的地刺 flags 现在是 0x2C00014（SPIKE|MELEE_AREA|MELEE|LAND|
     * SHOOT），pb_melee() 的 `flags & TD_AF_MELEE` 条件成立 —— 于是同一个
     * 73x33 贴脚框会被两条通道各结算一次 20 点，实际 40 点 / 1.5s，正好是
     * 原作（AttackAllFlag(20) 每 1.5s 一次）的两倍。v23 写 spikes 通道时
     * 数据表还没有这个位，所以当年不存在重复。
     *
     * 判据直接用 pb_spike()：它已经把「真地刺」和三种例外分开了 ——
     *   雷果子 PlantSpikeShroom   meleeWidth 2000 → 返回 0，保留这里的前向线段；
     *   地刺王 PlantSpikeRock     带 EXPLODE 位 → 返回 0，保留这里的结算；
     *   地刺西瓜投手等投手        自身走射击，spike 返回 0 时照旧走这里。
     * 命中名单（全部 pb_spike 为真）：地刺 / 地刺花盆 / 玉米地刺 /
     * 地刺西瓜投手 / 寒冰地刺 / 僵尸地刺 / 地刺杨桃 PlantStarCaltrop。
     */
    if (has_melee) {
        PbSpike sk_chk;
        if (pb_spike(p->type, &sk_chk)) has_melee = 0;
    }
    /* 【为什么会把忧郁菇跳过】——
     * 生成器给「黄油忧郁菇 / 窝瓜忧郁菇 / 忧郁菇投手 / 章鱼忧郁菇」
     * 都打了 TD_AF_MINE（0x8000）位（它们的 .res 里带接触型爆炸预览框，
     * 被启发式判成了地雷）。旧代码只要见到 MINE 就整株跳过近战分支，
     * 结果这几株**一次攻击都不会发**，只剩纯忧郁菇能打。
     *
     * 真正的土豆雷没有「格半径」概念（只有 meleeWidth/Height 像素框），
     * 而忧郁菇家族都在覆盖表里显式给了 gridCols/gridRows（3x3）。
     * 所以判据改成「MINE 位 + 没有格半径」才算地雷。 */
    int is_mine = has_melee && ((d->flags & TD_AF_MINE) != 0) &&
                  (ml->gridCols <= 0 && ml->gridRows <= 0);
    return has_melee && !is_mine;
}

static void plant_melee_tick_splat(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                   const PbMelee *ml, int air_ok, int p_butter, float dt) {
    if (p->splat_left > 0) {
        p->splat_timer -= dt;
        if (p->splat_timer <= 0.0f) {
            if (p_butter) melee_apply_butter(ctx, ml, r, c, air_ok);
            else melee_apply(ctx, ml, r, c, air_ok);
            for (int vi = 0; vi < IMPACT_POOL_MAX; ++vi) if (!ctx->world->impacts[vi].kind) {
                ctx->world->impacts[vi] = (ImpactVisual){terrain_cell_cx(r,c), cell_shot_y(r)+S(roof_dy_col(ctx->world,c)+terrain_dy_cell(r,c)), 0.0f, 10}; break;
            }
            p->splat_left--;
            p->splat_timer = 0.2f;
        }
    }
}

static int plant_melee_prepare_visual(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                      const TowerDefensePlantRow *d, const PbMelee *ml,
                                      int splat, int air_ok, float dt) {
    p->melee_timer += dt * plant_fire_rate_mult(p);
    if (!splat && ml->fume) {
        if (melee_has_target(ctx, ml, r, c, air_ok)) {
            float remaining = ml->interval - p->melee_timer;
            plant_visual_prepare(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE,
                                 remaining > 0.0f ? remaining : 0.0f);
        } else plant_visual_cancel_pending(&p->visual_action, d->saveName, PLANT_VISUAL_FIRE);
    }
    int ready = (p->splat_left <= 0) && (p->melee_timer >= ml->interval);
    /* AttackComponent effects are emitted at the source animation event.
     * Splat mushrooms and the Gloompult use Attack; SpikeShroom uses Fire. */
    int action_kind = (splat || !strcmp(d->saveName,"PlantGloompult") ||
                       !strcmp(d->saveName,"PlantDoomTanglekelp") ||
                       !strcmp(d->saveName,"PlantTanglekelp") ||
                       !strcmp(d->saveName,"PlantIceKelp") ||
                       !strcmp(d->saveName,"PlantTanglekelpH") ||
                       !strcmp(d->saveName,"PlantPlanternTanglekelp") ||
                       !strcmp(d->saveName,"PlantKelpMine") ||
                       !strcmp(d->saveName,"PlantInsaniKelp")) ? PLANT_VISUAL_ATTACK :
                      !strcmp(d->saveName,"PlantSpikeShroom") ? PLANT_VISUAL_FIRE :
                      /* v303 全息激光坚果：原作这条株有 Shooting 剪辑
                       * （WallnutQX.res clips Shooting=[27,54]，28 帧 / 12fps），
                       * 接进通用近战动作位，命中时另点一条整行光束。 */
                      !strcmp(d->saveName,"PlantWallnutQX") ? PLANT_VISUAL_FIRE : 0;
    if (action_kind && p->splat_left<=0) {
        if (melee_has_target(ctx,ml,r,c,air_ok)) {
            float remaining=ml->interval-p->melee_timer;
            plant_visual_prepare(&p->visual_action,d->saveName,action_kind,
                                 remaining>0.0f?remaining:0.0f);
        } else plant_visual_cancel_pending(&p->visual_action,d->saveName,action_kind);
    }
    return ready;
}

static void plant_melee_resolve_ready(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                      const TowerDefensePlantRow *d, const PbMelee *ml,
                                      int splat, int air_ok, int p_butter) {
    /* 原作 AttackComponent 只在检测框里有目标时才回调 OnAttack：
     * 没有目标就不开火，计时器停在满值等着，
     * 目标一进范围立刻打出去（这样不会「空放」也不会延迟）。 */
    if (!melee_has_target(ctx, ml, r, c, air_ok)) {
        p->melee_timer = ml->interval;
    } else if (ml->smash) {
        if (squash_animated(d->saveName)) {
            (void)squash_begin(ctx,p,ml,r,c,air_ok);
            return;
        }
        /* 跳砸型（窝瓜家族）：砸中一次就消失。
         * 注：WallnutSquash 不带 PBOV_SMASH（见 plant_behavior_overrides.h），
         * 不走这条活着周期砸分支；它的砸击是死亡亡语，在 plant_destroy 触发。 */
        if (p_butter) melee_apply_butter(ctx, ml, r, c, air_ok);
        else melee_apply(ctx, ml, r, c, air_ok);
        /* 冰菇窝瓜：官方「压扁第一个接近它的僵尸，**并冻结全场**」。
         * 砸完立刻给全场僵尸挂 freeze（3 秒，与冰菇王/寒光菇同一口径），
         * 气球免疫（unUseBuffFlags 含 FROZEN），照抄那两株的过滤。
         * 注意先后：伤害先结算，冻的是**砸完之后还活着**的那些。 */
        if (pb_is_ice_squash(p->type)) {
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &ctx->world->zombies[i];
                if (!z->used || z->dying || z->hypno || z->air) continue;
                z->freeze = 3.0f;
            }
        }
        plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, NULL);
        return;
    } else if (splat) {
        /* 第 1 记当帧立即生效，其余 3 记每 0.2 秒一记 */
        p->melee_timer = 0.0f;
        p->splat_left = 4;
        p->splat_timer = 0.0f;
        /* v215：黄油忧郁菇不再在这里抽「整次攻击」的签，
         * 每只僵尸在 melee_apply_butter() 里各自判定。 */
    } else {
        p->melee_timer = 0.0f;
        /* v191：整个大喷菇家族共用这段雾气（含原先被
         * !ml->stress_cross 排除的增压大喷菇）。纯视觉扩展，
         * ml->fume 的穿盾 / forward 线段判定保持原样。
         * v195：增压大喷菇单列 —— 它是十字索敌，雾要按敌人实际
         * 所在方位各出一团（可同时 2~4 团），不再统一朝右。 */
        if (ml->stress_cross) {
            audio_sfx_play("Fume");
            int dm = stress_hit_dirs(ctx, ml, r, c, air_ok);
            /* 理论上走不到「一个方向都没有」：本分支只在索敌通过后
             * 才进。真空了就退回朝右，保证至少有一团视觉。 */
            if (!dm) dm = 1 << FUME_DIR_RIGHT;
            for (int fd = 0; fd < 4; ++fd)
                if (dm & (1 << fd))
                    fume_puff_dir(ctx, r, c, FUME_PUFF_LIFE_SEC, fd);
        } else if (ml->fume || is_fume_family_puff(d->saveName)) {
            audio_sfx_play("Fume");   /* v97 喷菇每次开喷 */
            fume_family_puff(ctx, r, c, FUME_PUFF_LIFE_SEC);
        }
        if (!strcmp(d->saveName, "PlantSpikeShroom")) {
            audio_sfx_play("Spike");
            /* Source effect: 15 frames at 12 fps, timeScale 2. */
            for (int vi=0; vi<IMPACT_POOL_MAX; ++vi) if (!ctx->world->impacts[vi].kind) {
                ctx->world->impacts[vi] = (ImpactVisual){cell_cx(c), cell_cy(r), 0.0f, 41, 0.625f, 0};
                break;
            }
        }
        /* v303 全息激光坚果：真正结算这一发的那一帧点亮整行光束
         * （原作的激光是动画里的两层 4609px 宽图层，搬不进 PSVita
         * 纹理，改由渲染层程序化画；见 battle_render.c::draw_laser_beam）。 */
        if (!strcmp(d->saveName, "PlantWallnutQX")) p->holo_beam_t = 0.32f;
        if (p_butter) melee_apply_butter(ctx, ml, r, c, air_ok);
        else if (!strcmp(d->saveName, "PlantJewelBomb")) {
            /* v304：宝石炸弹的击杀彩蛋；返回 1 = 自己已被宝藏树桩顶替，
             * 本帧不能再碰 p。 */
            if (melee_apply_jewel(ctx, ml, r, c, air_ok, p, 0)) return;
        }
        else melee_apply(ctx, ml, r, c, air_ok);
    }
}

/* Melee dispatch: eligibility -> multi-hit continuation -> animation ready
 * -> one attack resolution. Do not move the splat tick after readiness; the
 * fourth hit's timer and the next attack's eligibility share this frame. */
static void plant_update_melee(BattlePlantsContext *ctx, Plant *p, int r, int c,
                               const TowerDefensePlantRow *d, float dt) {
    PbMelee ml;
    if (!plant_melee_load_config(p, d, &ml)) return;
    int splat = pb_is_splat(p->type);   /* 忧郁菇家族：4 连爆 */
    /* 这株的范围攻击够不够得着空中单位（气球）。
     * v69b 起走 pb_melee_can_hit_air：贴地检测框一律 0
     * （忧郁菇行里的 collisionFlags=43 是「落地后什么都能砸」的
     * 掩码，不代表够得着飞行高度）。窝瓜/土豆雷同样打不到。 */
    int air_ok = pb_melee_can_hit_air(p->type);
    /* 黄油忧郁菇：每一爆都附黄油定身（GroomButter） */
    int p_butter = pb_is_butter_gloom(p->type);

    /* ---- 多段爆裂推进 ----
     * TowerDefenseProjectileEffectGroom：Timer 0.2s，
     * 每 trigger 一次就 CreateExplode 一记（Hurt 20），共 num=4 记。
     * 所以一次 OnAttack 会横跨 0.8 秒，必须在帧循环里推进，
     * 不能像旧实现那样在触发当帧只结算一次。 */
    plant_melee_tick_splat(ctx, p, r, c, &ml, air_ok, p_butter, dt);
    int ready = plant_melee_prepare_visual(ctx, p, r, c, d, &ml, splat, air_ok, dt);
    if (ready)
        plant_melee_resolve_ready(ctx, p, r, c, d, &ml, splat, air_ok, p_butter);
}

/* ---- v256 胆小（原作 ScaredComponent，只有胆小菇 / 阳光胆小菇挂这个组件）----
 *
 * 【原作状态机】（ScaredComponent.cs）
 *   scared.idle         IdleProcessing 每帧 HasScareTarget()，命中就
 *                       SendStateEvent(scaredDownStateEvent)
 *   scared.down         ScaredDownEntered：SetScared(true)
 *                         · instance.height = scaredHeight(LOW)
 *                         · CaptureAndDisableControlledComponents()
 *                           —— 把 controlledRuntimeInstanceIds 里的
 *                              character.fire（阳光胆小菇还有 character.grow_up）
 *                              整个 setAlive(false)
 *                       SetAnimation("Scared", loop=false, fade 0.2s)
 *                       动画播完（AnimeCompleted）-> scaredIdle
 *   scared.scared_idle  SetAnimation("ScaredIdle")（loop）
 *                       每帧检查，一旦 !HasScareTarget() -> scared.grow
 *   scared.grow         SetAnimation("Grow", loop=false, fade 0.2s)
 *                       播完 -> SetScared(false) + ToIdle（组件恢复 alive）
 *
 * 【判定范围】ScaredyShroomDefinition.res / ScaredySunShroomDefinition.res：
 *   scareShape = AabbShape2DResource{ Geometry = RectangleShape2D size(134,144) }
 *   没有 LocalTransform 偏移，也没有 scaleScareShapeToMapGrid（默认 false），
 *   所以是「以植株为心、134 世界单位宽、144 高的矩形」，配
 *   TryFindCharacterIntersectingRectExcludingCamp 做**连续矩形相交**，不是格窗口。
 *   134 / CELL_W(80) ≈ 1.68 格 ⇒ 水平半宽 67 世界单位 ≈ 0.84 格；
 *   144 / CELL_H(98) ≈ 1.47 格 ⇒ 上下各 72 世界单位，够不到相邻行的行心，
 *   这里按「同行」判定（原作那颗矩形也基本只覆盖本行）。
 *
 * 【移植口径】
 *   scared_state: 0 正常 / 1 胆小中（含 down 过渡与躲藏循环）/ 2 起身中
 *   - 进入：0 -> 1，起播 Scared 一次
 *   - 1 期间：角色页走 PLANT_STATE_SCAREDY_HIDE（ScaredIdle 循环），
 *     开火与成长由 plant_update_one 跳过（对应组件 alive=false）
 *   - 退出：1 -> 2 起播 Grow 一次；Grow 播完（visual_action.kind 归零）
 *     才回 0 —— 起身过程中仍不平射，与原作 SetScared(false) 发生在
 *     grow 动画之后一致
 *   - 1 期间重新被吓到不做任何事；2 期间又被吓到则立刻退回 1 重播 Scared
 *     （原作 grow 被打断也是从 Scared 重来）
 * 僵尸侧过滤沿用索敌同一套：魅惑/地下/蹦极隐藏/撑杆跳中的都不算「吓人」。 */
static int plant_is_scaredy(int type) {
    const TowerDefensePlantRow *d = pdef(type);
    if (!d || !d->saveName) return 0;
    return !strcmp(d->saveName, "PlantScaredyShroom") ||
           !strcmp(d->saveName, "PlantScaredySunShroom");
}

/* 134 世界单位宽的 scareShape 换算到屏幕坐标后的一半。 */
#define SCAREDY_HALF_W_S  S(67.0f)

static int scaredy_has_scare_target(BattlePlantsContext *ctx, int r, int c) {
    float px = plant_hit_cx(r, c, 1);
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno) continue;
        if (z->row != r) continue;
        float x0, x1, y0, y1;
        if (!zombie_ray_rect(ctx, z, &x0, &x1, &y0, &y1)) continue;
        /* 矩形相交（x 轴即可：同一行内 y 一定重叠）。 */
        if (x1 >= px - SCAREDY_HALF_W_S && x0 <= px + SCAREDY_HALF_W_S) return 1;
    }
    return 0;
}

/* The classic plant checks a circle centered at its grid origin plus 20 Y. */
static int classic_scaredy_has_target(BattlePlantsContext *ctx, int r, int c) {
    float px = terrain_cell_cx(r, c) - S(CELL_W * 0.5f);
    float py = cell_bottom(r) - S(CELL_H - 26.0f)
             + S(roof_dy_x(ctx->world, px) + terrain_dy_x(r, px));
    float radius = S(120.0f);
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        const Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->hypno || z->dying || abs(z->row - r) > 1) continue;
        float x0, x1, y0, y1;
        if (!zombie_ray_rect(ctx, z, &x0, &x1, &y0, &y1)) continue;
        float dx = fmaxf(x0 - px, fmaxf(px - x1, 0.0f));
        float dy = fmaxf(y0 - py, fmaxf(py - y1, 0.0f));
        if (dx * dx + dy * dy <= radius * radius) return 1;
    }
    return 0;
}

static void plant_update_scaredy(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                 const TowerDefensePlantRow *d, float dt) {
    if (!plant_is_scaredy(p->type)) return;
    int classic = !strcmp(d->saveName, "PlantScaredyShroom");
    if (classic && p->visual_action.kind == PLANT_VISUAL_ATTACK) return;
    int scare = classic ? classic_scaredy_has_target(ctx, r, c)
                        : scaredy_has_scare_target(ctx, r, c);

    if (p->scared_state == 0) {
        if (!scare) { p->scared_t = 0.0f; return; }
        p->scared_state = 1;
        p->scared_t = 0.0f;
        if (plant_visual_profile(d->saveName, PLANT_VISUAL_SCARED)) {
            p->visual_action.kind = PLANT_VISUAL_SCARED;
            p->visual_action.elapsed = 0.0f;
        }
        return;
    }

    p->scared_t += dt;

    if (p->scared_state == 1) {
        if (scare || (classic && p->visual_action.kind == PLANT_VISUAL_SCARED)) return;
        /* 僵尸走开：起播 Grow，进入起身阶段。 */
        p->scared_state = 2;
        p->scared_t = 0.0f;
        if (plant_visual_profile(d->saveName, PLANT_VISUAL_SCARED_RISE)) {
            p->visual_action.kind = PLANT_VISUAL_SCARED_RISE;
            p->visual_action.elapsed = 0.0f;
            return;
        }
        /* 没有起身页（资源缺失）：直接解除，别把植物卡在不动状态里。 */
        p->scared_state = 0;
        return;
    }

    /* state == 2：起身中。Grow 播完（kind 归零）才真正解除；
     * 中途又被吓到就从 Scared 重来。 */
    if (scare && !classic) {
        p->scared_state = 1;
        p->scared_t = 0.0f;
        if (plant_visual_profile(d->saveName, PLANT_VISUAL_SCARED)) {
            p->visual_action.kind = PLANT_VISUAL_SCARED;
            p->visual_action.elapsed = 0.0f;
        }
        return;
    }
    if (p->visual_action.kind == 0) {
        p->scared_state = 0;
        p->scared_t = 0.0f;
    }
}

/* ---- 成长推进（GrowUpComponent）----
 * 原作：GrowUpComponent 走完 growUpTime（8 株都是 60s）后回调 OnGrow(reach)，
 * reach == 0 表示成长完成，植物脚本在这一刻把产量/伤害/生命改成目标值；
 * 同一个 tick 里组件自己再调 ApplyGrowthScale()，用 growTweenDuration=1.0s
 * 把 transformPoint.Scale 从当前值补间到 growUpSize（1.25 / Large 1.5）。
 * v137：烘焙帧按长大后尺寸，渲染侧取值时把成长后归一化到 1.0、
 * 未成长按 1/growUpSize 缩小（见 battle_plants.h 的 battle_plant_grow_scale）。
 *
 * 这里只负责「计时 + 切 grown + 加血 + 推进补间」；产量与伤害在各自的
 * 消费点按 p->grown 取值，避免同一份逻辑写两遍。体型缩放由渲染侧用
 * plant_grow_scale() 取值，因为 Ph 是绘制期参数，不参与玩法判定。 */
static void plant_update_grow(Plant *p, float dt) {
    if (!p->grown) {
        PbGrow gw;
        if (!pb_grow(p->type, &gw)) return;
        p->grow_timer += dt;
        if (p->grow_timer < gw.grow_time) return;
        p->grown = 1;
        p->grow_anim = 0.0f;
        if (gw.hp_add > 0.0f) { p->max_hp += gw.hp_add; p->hp += gw.hp_add; }
    } else if (p->grow_anim < GROW_TWEEN_SEC) {
        /* 补间只跑 1 秒；到位后 grow_anim 停在 GROW_TWEEN_SEC，不再累加，
         * 免得游戏跑几小时后浮点精度把比例算飘。 */
        p->grow_anim += dt;
        if (p->grow_anim > GROW_TWEEN_SEC) p->grow_anim = GROW_TWEEN_SEC;
    }
}

/* ---- v246：小喷菇丛 60 秒退化成普通小喷菇 ----------------------------
 * 与上面 v92 模仿者变身同一套路：到点直接换 p->type，再把时间线清零，
 * 让它完全以新植物的身份继续跑本帧（调用点在 plant_update_one 取 d 之前，
 * 所以本帧的 d 就已经是 PlantPuffShroom，不会多打一轮三连发）。
 *
 * 计时复用 p->grow_timer：TD_PLANT_GROW[] 里没有本植物，pb_grow() 恒失败，
 * plant_update_grow() 第一句就 return，这个字段对它是完全空闲的。这样
 * **不给 Plant 结构加字段** —— battle_checkpoint.c 是按 sizeof(Game) 整块
 * 镜像存档的，加字段会改变内存布局，旧档校验通过后错位读取。
 *
 * 退化是有意「变弱」：15 阳光 / 3 连发 / 1.5 格 -> 0 阳光 / 1 发 / 3 格，
 * 血量保持当前值（300 上限不变），不返还阳光、不播死亡特效。 */
static void plant_update_puff_cluster(Plant *p, float dt) {
    static int s_cluster = -1, s_base = -1;
    if (s_cluster < 0) {
        s_cluster = pb_type_of_name(PUFF_CLUSTER_PLANT);
        s_base    = pb_type_of_name(PUFF_CLUSTER_BASE);
    }
    if (s_cluster <= 0 || s_base <= 0 || s_cluster == s_base) return;
    if (p->type != s_cluster) return;
    p->grow_timer += dt;
    if (p->grow_timer < PUFF_CLUSTER_SEC) return;
    p->type = s_base;
    p->grow_timer = 0.0f;
    /* 与模仿者变身一致：新植物从干净时间线开始 */
    p->visual_time = 0.0f;
    p->visual_action = (PlantVisualAction){0};
    p->fire_timer = 0.0f;
    p->sun_timer = 0.0f;
    p->melee_timer = 0.0f;
    p->act_timer = 0.0f;
    p->act_done = 0;
    p->burst_left = 0;
    p->burst_timer = 0.0f;
}

/* ================= v301 精灵小喷菇 / 精灵胆小菇 =================
 *
 * 维护者 2026-11-15：「把魔法植物没做的机制都接入一下。」
 *
 * 原作（resources/pvz_src/TowerDefensePlantPuffShroomElf.cs /
 *       TowerDefensePlantScaredyShroomElf.cs）：
 *   · 两株都是**临时召唤物**，LifetimeSeconds = 50.0（ImportVariantSave 的
 *     Clamp 上界也是 50，即存档恢复后仍按 50 秒封顶）；
 *   · 两株在 _Ready/_EnterTree 里都调 SuppressZombieTargeting()：
 *     targetRegistrationComponent.UnregisterTarget() 且
 *     canProjectileCheck = false —— 僵尸既不会把它当啃食/砸击目标，敌方
 *     子弹也不会命中它。这就是「精灵」能被僵尸无视着站在草地上的原因；
 *   · 精灵小喷菇：寿命到点 -> BeginFadeVanish()（die=true、播 Fade 一次）
 *     -> FinishFadeVanish()（PlayElfFade 的 Quake 碎裂特效 + Destroy）；
 *   · 精灵胆小菇：寿命到点 -> Vanish(false)（只冒一团 ImitaterCloud 烟）；
 *     被僵尸吓到、Scared 动画播完 -> Vanish(true)：从脚下
 *     `GetGroundHeight(y) + 10` 处向 36 个方向（每 10 度一发）各抛一颗
 *     PuffShroomElfPuff，speed = 200、baseDamage = 20、damageFlags = 82，
 *     抛完同样冒烟消失。
 *
 * 移植侧取舍：
 *   · 寿命/消隐/惊吓/孢子爆发全部按原作；计时用新增的 p->elf_life
 *     （懒初始化，任何生成路径都成立，不依赖种植入口）；
 *   · Fade / Scared / ScaredIdle / Grow 四条剪辑**在 pck 里是有的**
 *     （ScaredyShroomElf: Scared[31-43] / ScaredIdle[44-54] / Grow[55-64] /
 *      Sleep[65-80]；PuffShroomElf: Fade[47-61] / Sleep[30-46]）。v301 的
 *     注释把它写成了「没有」，是误判；
 *   · v314 把其中两条真正用起来：Scared（受惊演出）与 Fade（消散演出）。
 *     两条页都比 Idle 画布大，几何补偿见
 *     `native/src/animation/plant_action_geom.h`，烘焙脚本
 *     `tools/bake_elf_action_clips.py`。ScaredIdle / Grow 在这株上播不到
 *     （Scared 播完就 Vanish(true)），Sleep 全工程都还没有睡眠页，均未做；
 *   · v309 那套「拿 Fire 页顶替消散」的写法保留为**资源缺失时的退路**，
 *     正常路径不再走它；
 *   · 「不被索敌」在索敌侧实现（battle_zombies.c::zombie_find_plant_in_col
 *     跳过精灵），因此它们也不会替别的植物挡刀 —— 与原作 UnregisterTarget
 *     完全等价。 */
#define ELF_LIFE_SEC     50.0f   /* 原作 LifetimeSeconds = 50.0（两株同值） */
#define ELF_SPORE_NUM    36      /* ScaredyShroomElf.cs:179 `for (i < 36)` */
#define ELF_SPORE_SPEED  S(200.0f)  /* 同处 `Vector2.FromAngle(a) * 200f` */
#define ELF_SPORE_DMG    20.0f   /* projectileData.baseDamage = 20.0 */

/* 精灵胆小菇的「受惊」判定直接复用 scaredy_has_scare_target()：原作胆小精灵
 * 的 scareShape 与胆小菇是同一份（134x144、以植株为心、只判同行），
 * 只是精灵那边拿它当「立刻化孢子」的触发器，而不是躲藏状态机的入口。
 * v314 起改成与原作一致的节奏：先播 Scared（13 帧 @12fps = 1.083s，
 * 画面是「缩成一团趴到地上」），**播完**才把 36 发孢子全部打出并消失
 * （原作 AnimeCompleted("Scared") -> Vanish(true)）。v309 拿 Fire 页顶替
 * 的那套仍作为资源缺失时的退路保留。 */

/* 精灵胆小菇的「化孢子」：36 向均分、每发独立弹道、命中按普通弹结算。
 * 用 fire_volley_at()（任意点/任意方向），dirs 传 NULL 时它按
 * 360/count 均分 —— count=36 正好等于原作的每 10 度一发。 */
static void elf_release_spores(BattlePlantsContext *ctx, Plant *p, int r, int c) {
    const TowerDefensePlantRow *d = pdef(p->type);
    int proj = d ? d->projectile : 0;
    if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) proj = proj_by_name("PuffShroomElfPuff");
    if (proj <= 0) return;
    PbVolley v;
    memset(&v, 0, sizeof(v));
    v.proj        = proj;
    v.dmg         = ELF_SPORE_DMG;
    v.air_hit     = 0;             /* 贴地孢子，打不到气球 */
    v.speed       = ELF_SPORE_SPEED;
    v.count       = ELF_SPORE_NUM; /* dirs == NULL -> 360/36 = 每 10 度 */
    v.hit_radius  = 12.0f;
    /* v314：这个 2.0 秒不只是寿命 —— battle_render.c 用 `2.0 - b->life`
     * 反推飞行时间做出膛放大（原作 Refresh 的 0.25s 0→1），
     * 见那边的 ELF_SPORE_LIFE。改这里必须同步改那边，否则放大曲线会错。 */
    v.life        = 2.0f;
    /* 出膛点：原作 `GetGroundHeight(y) + 10`，也就是脚下略高一点，
     * 这样 36 向里朝下的那几发不会立刻钻地。 */
    fire_volley_at(ctx, terrain_cell_cx(r,c), cell_cy(r) + S(10.0f + terrain_surface_dy_cell(ctx->world,r,c)), r, &v, proj,
                   ELF_SPORE_DMG, 0, 0);
}

/* 某条动作剪辑的**视觉时长**（秒）。分母与 plant_visual_advance() 的结束
 * 判据完全一致（fps × action_scale），否则本函数算出来的长度会和引擎自己
 * 归零的时刻差一截，出现「播到一半被销毁」或「播完了还站着」。
 * 返回 0 = 该株没有这条页（资源没烘），调用方直接销毁。 */
static float elf_clip_len(int type, int kind) {
    const TowerDefensePlantRow *d = pdef(type);
    if (!d) return 0.0f;
    const PlantActionProfile *f = plant_visual_profile(d->saveName, kind);
    if (!f || f->fps <= 0.0f || f->frames <= 0) return 0.0f;
    float fps = f->fps * plant_anim_action_scale(d->saveName);
    return fps > 0.0f ? (float)f->frames / fps : 0.0f;
}

/* v309 的退路：受惊页缺失时拿 Fire 页顶替消散演出。 */
static float elf_vanish_anim_len(int type) {
    return elf_clip_len(type, PLANT_VISUAL_FIRE);
}

/* 返回 1 = 本帧已经离场（调用方必须立刻 return，p 已失效）。
 *
 * v314 起精灵系有两个「一次性演出阶段」，都用 visual_action.kind 当状态位
 * （不新增 Plant 字段：结构体一改大小，battle_checkpoint 的 game_size
 * 逐字节比对就会让所有中途存档失效）：
 *   · PLANT_VISUAL_SCARED  精灵胆小菇受惊中，播完才化孢子离场；
 *   · PLANT_VISUAL_FADE    精灵小喷菇寿命到点消散，播完才销毁。
 * 两个阶段都必须**自己推进动画**再 return 1 —— 调用点在
 * `if (plant_update_elf(...)) return;` 之后才轮到 plant_visual_advance，
 * 提前返回会让画面卡在第 0 帧（v309 踩过这个坑）。 */
static int plant_update_elf(BattlePlantsContext *ctx, Plant *p, int r, int c, float dt) {
    if (!pb_is_elf(p->type)) return 0;
    const TowerDefensePlantRow *d = pdef(p->type);
    if (!d) return 0;

    /* v309 消散阶段（退路）：elf_life < 0 表示「正在播化孢子动画」，绝对值
     * 是剩余时长。这段必须放在懒初始化之前，否则负数会被当成未初始化
     * 重置回 50。v314 起只有受惊页缺失时才会走到这里。 */
    if (p->elf_life < 0.0f) {
        p->elf_life += dt;
        plant_visual_advance(&p->visual_action, d->saveName, dt, &p->visual_time);
        if (p->elf_life < 0.0f) return 1;
        p->elf_life = 0.0f;
        plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, ctx->effects);
        return 1;
    }

    /* v314 阶段 A：精灵小喷菇正在消散（Fade）。播完就销毁。
     * 放在懒初始化之前：这一段 elf_life 是 0，若让初始化跑过会重新从
     * 50 秒起算，等于复活。 */
    if (p->visual_action.kind == PLANT_VISUAL_FADE) {
        plant_visual_advance(&p->visual_action, d->saveName, dt, &p->visual_time);
        if (p->visual_action.kind == PLANT_VISUAL_FADE) return 1;
        plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, ctx->effects);
        return 1;
    }

    /* v314 阶段 B：精灵胆小菇受惊中（Scared）。播完才把 36 发孢子打出去，
     * 然后消失 —— 与原作 AnimeCompleted("Scared") -> Vanish(true) 一致。 */
    if (p->visual_action.kind == PLANT_VISUAL_SCARED) {
        plant_visual_advance(&p->visual_action, d->saveName, dt, &p->visual_time);
        if (p->visual_action.kind == PLANT_VISUAL_SCARED) return 1;
        elf_release_spores(ctx, p, r, c);
        plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, ctx->effects);
        return 1;
    }

    /* 懒初始化：任何生成路径（种植 / 关卡预置 / 亡语生成 / 存档恢复后
     * memset）第一次走到这里都从 50 秒起算。 */
    if (p->elf_life == 0.0f) p->elf_life = ELF_LIFE_SEC;

    /* 精灵胆小菇：先看惊吓。受惊当帧起播 Scared 并**冻结**这一株剩下的所有
     * 逻辑（不开火、寿命不走、不吃状态）—— 与普通胆小菇受惊时
     * controlledRuntimeInstanceIds 把 fire 整体 setAlive(false) 同一个口径。 */
    if (pb_is_elf_scaredy(p->type) && scaredy_has_scare_target(ctx, r, c)) {
        float slen = elf_clip_len(p->type, PLANT_VISUAL_SCARED);
        if (slen > 0.0f) {
            p->visual_action.kind = PLANT_VISUAL_SCARED;
            p->visual_action.elapsed = 0.0f;
            return 1;
        }
        /* 受惊页缺失（资源没烘）：退回 v309 的「当帧化孢子 + Fire 页演出」。 */
        elf_release_spores(ctx, p, r, c);
        float vlen = elf_vanish_anim_len(p->type);
        if (vlen > 0.0f) {
            p->elf_life = -vlen;
            p->visual_action.kind = PLANT_VISUAL_FIRE;
            p->visual_action.elapsed = 0.0f;
            return 1;
        }
        plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, ctx->effects);
        return 1;
    }

    p->elf_life -= dt;
    if (p->elf_life > 0.0f) return 0;

    /* 寿命到点：小喷菇播 Fade（原作 BeginFadeVanish）再销毁；
     * 胆小精灵 Vanish(false) 不吐孢子、只冒烟，这里同样只播消散页。 */
    p->elf_life = 0.0f;
    if (elf_clip_len(p->type, PLANT_VISUAL_FADE) > 0.0f) {
        p->visual_action.kind = PLANT_VISUAL_FADE;
        p->visual_action.elapsed = 0.0f;
        return 1;
    }
    plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, ctx->effects);
    return 1;
}

/* ---- v304 全息激光坚果的躺倒自复活状态机 ----------------------------
 * 原作 TowerDefensePlantWallnutQX.cs 的 isDowned 四态，见 patch 头注释。
 * 返回 1 表示本帧处于躺倒态，调用点直接 return —— 开火 / 产阳光 / 近战
 * 全部停摆（原作 Attack() 第一句就是 if (!isDowned)）。
 *
 * DownIdle 是**循环**页，但 plant_visual_advance() 是「一次性 + 播完
 * kind 自动归零」语义，所以每个循环边界都在这里立刻重挂一次；重挂发生在
 * advance 之后（调用点在本帧 advance 之后），不会漏出一帧待机。 */
static int plant_update_holo_down(BattlePlantsContext *ctx, Plant *p,
                                  int r, int c, const TowerDefensePlantRow *d,
                                  float dt) {
    (void)ctx; (void)r; (void)c; (void)d;
    if (!p->holo_down) return 0;
    if (p->holo_down == 1) {              /* Down：投影塌缩 */
        if (p->visual_action.kind == 0) {
            p->holo_down = 2;
            p->holo_down_t = HOLO_REVIVE_SEC;
            p->visual_action.kind = PLANT_VISUAL_DOWN_IDLE;
            p->visual_action.elapsed = 0.0f;
        }
        return 1;
    }
    if (p->holo_down == 2) {              /* DownIdle：只剩底座，30 秒倒计时 */
        if (p->visual_action.kind == 0) { /* 循环边界重挂 */
            p->visual_action.kind = PLANT_VISUAL_DOWN_IDLE;
            p->visual_action.elapsed = 0.0f;
        }
        p->holo_down_t -= dt;
        if (p->holo_down_t <= 0.0f) {
            p->holo_down = 3;
            p->holo_down_t = 0.0f;
            p->visual_action.kind = PLANT_VISUAL_UP;
            p->visual_action.elapsed = 0.0f;
        }
        return 1;
    }
    /* holo_down == 3：Up 重新投影，播完满血复活并恢复开火。 */
    if (p->visual_action.kind == 0) {
        p->holo_down = 0;
        p->holo_down_t = 0.0f;
        p->hp = (float)pdef(p->type)->hitpoints;
        p->visual_time = 0.0f;
        p->holo_revive++;   /* v306：本次重新投影消耗一次复活额度 */
        return 0;
    }
    return 1;
}

static void plant_update_cannon_pending(BattlePlantsContext *ctx, Plant *p,
                                        int r, int c, const TowerDefensePlantRow *d,
                                        float dt) {
    if (!p->cannon_pending) return;
    const PlantActionProfile *profile = plant_visual_profile(d->saveName, PLANT_VISUAL_FIRE);
    float before = p->visual_action.elapsed;
    float event_t = profile ? (float)profile->event / profile->fps : 0.0f;
    plant_visual_advance(&p->visual_action, d->saveName, dt, &p->visual_time);
    if (profile && before < event_t && before + dt >= event_t) {
        int tr = p->cannon_target_row;
        float tx, ty;
        if (p->cannon_target_px) {
            /* v170：像素落点（与格子解耦），直接用发射时记下的坐标。 */
            tx = p->cannon_target_x;
            ty = p->cannon_target_y;
        } else {
            int tc = p->cannon_target_col < 0 ? 0
                   : (p->cannon_target_col >= COLS ? COLS - 1 : p->cannon_target_col);
            tx = terrain_cell_cx(tr, tc);
            ty = terrain_cell_shot_y(ctx->world, tr, tc);
        }
        int span = pb_plant_col_span(p->type);
        int fired = fire_cannon_shell(ctx, r, c, span, tx, ty, tr,
                                      p->type, pb_shot_can_hit_air(p->type));
        if (fired) {
            audio_sfx_play("CobLaunch");
            p->act_timer = 0.0f;
        }
        /* If the pool is full, leave the visual completed but retrying the
         * same target would diverge from the source's one-shot event. The
         * normal pool has ample headroom; consume the pending shot either
         * way so the cannon can reload instead of getting stuck. */
        p->cannon_pending = 0;
    }
    if (p->cannon_pending && p->visual_action.kind == 0)
        p->cannon_pending = 0;
}

/* ---- v193 三叶大嘴花（PlantChomperBlow）的「吹风」 ---------------------
 * 原作 TowerDefensePlantChomperBlow.AnimeEvent("blow")，触发点是 Swallow 剪辑
 * 第 15 帧（Swallow 发生在 Chew 30 秒结束之后，见 comp_chomper_try）：
 *     bloverComponent.ExecuteLine(base.gridPos.Y);
 *     BattleEventBus.Instance.EmitBlowLineEffectEmit(base.gridPos.Y);
 * 参数**不是**组件默认值 —— ChomperBlowBloverComponentDefinition.res 覆写了：
 *     blowTime = 1.0   blowLength = 1.0   blowAirCharacterLength = 3.0
 *     blowAirCharacterOut = true（默认值，空中单位直接吹出屏）
 * v193 误用了默认的 2.0 / 0.5 / 0.5，地面只推半格、风也吹不到气球。
 * 与三叶草（CactusBlover 等）的区别：
 *   · ExecuteLine(row) —— 只处理**本行**，不做逐行扩散；
 *   · 没有刺雨、也不会吹完自毁（plant 本身继续活着，回到 Idle）；
 *   · 地面单位后退一整格（1 秒匀速，不是瞬移），巨人 / 冰车推不动；
 *   · 空中单位（气球）直接吹出画面 —— 这是它唯一的对空手段。 */
static void chomper_blow_row(BattlePlantsContext *ctx, int row) {
    PbBlover bl;
    /* 本株不在 s_blovers 里（它不是 PBOV_BLOWER，不会走一次性吹飞分支），
     * 这里直接填 ChomperBlowBloverComponentDefinition 的三个覆写值。 */
    bl.length = 1.0f; bl.hugeLength = 0.5f; bl.airLength = 3.0f; bl.time = 1.0f;
    bl.hugeAllowed = 0; bl.airOut = 1; bl.checkLine = 1; bl.rain = 0;
    audio_sfx_play("Blover");
    for (int i = 0; i < ZOMBIE_COUNT; i++) {
        Zombie *z = &ctx->world->zombies[i];
        if (!z->used || z->row != row) continue;
        if (z->air) {
            zombie_blow_start(z);          /* 原作 Blow()：吹出画面 */
            continue;
        }
        if (td_zombie_is_crush(zdef(z)) && !bl.hugeAllowed) continue;
        float px = S(CELL_W * bl.length);
        if (bl.time > 0.05f) {
            z->push_v = px / bl.time;
            z->push_t = bl.time;
        } else {
            z->x += px;
            if (z->x > LAWN_RIGHT_S) z->x = LAWN_RIGHT_S;
        }
    }
}

/* v215：三叶大嘴花张嘴期间的「吸」。
 * 从进入 bite_pending 到 Bite 事件（BiteChain 22/12 = 1.83 秒）之间，把目标
 * 按 CHOMPER_PULL_CELLS_PER_SEC 匀速拖到嘴前；到点由下面原有的吞食分支吃掉。
 * 只搬位置、不结算伤害 —— 伤害仍是 biteAttack=-1 的「一口即吞」。
 * 空中单位同样处理：气球僵尸吃这一下就掉，与维护者「包括空中单位」一致。 */
static void chomper_pull_target(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                const TowerDefensePlantRow *d, float dt) {
    if (!p->bite_pending) return;
    if (strcmp(d->saveName, "PlantChomperBlow")) return;   /* 只有它会吸 */
    Zombie *z = battle_zombie_resolve(ctx->world->zombies, p->bite_target);
    if (!chomp_target_available(z, r) || !chomp_can_swallow(z) || chomp_target_evades(z)) return;
    /* 嘴前 = 格心前方 0.55 格（右向植物）。被吸住时不许再啃别的植物。 */
    float mouth = plant_hit_cx(r, c, 1) + S(CELL_W * CHOMPER_MOUTH_CELLS);
    float dx = mouth - z->x;
    float step = S(CELL_W * CHOMPER_PULL_CELLS_PER_SEC) * dt;
    if (step <= 0.0f) return;
    if (fabsf(dx) <= step) z->x = mouth;
    else                    z->x += (dx > 0.0f ? step : -step);
    z->eating = 0;   /* 被吸住时不能再啃别的植物 */
}

static void plant_update_bite_pending(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                      const TowerDefensePlantRow *d,
                                      float before, float dt) {
    if (!p->bite_pending) return;
    chomper_pull_target(ctx, p, r, c, d, dt);
    const PlantActionProfile *profile = plant_visual_profile(d->saveName, PLANT_VISUAL_ATTACK);
    float event_t = profile ? (float)profile->event / profile->fps : 0.0f;
    if (profile && before < event_t && before + dt >= event_t) {
        int classic = !strcmp(d->saveName, "PlantChomper");
        Zombie *z = classic ? chomp_find_target(ctx, r, plant_hit_cx(r, c, 1), d->saveName)
                            : battle_zombie_resolve(ctx->world->zombies, p->bite_target);
        if (classic && z && !chomp_can_swallow(z)) {
            plant_deal_damage(ctx, z, 40.0f, ctx->effects->damage_zombie);
            audio_sfx_play("BigChomp");
        } else if (chomp_target_available(z, r) && chomp_can_swallow(z) && !chomp_target_evades(z)) {
            z->hp = 0.0f;
            z->used = 0;      /* biteAttack=-1：到 Bite 事件才吞下 */
            audio_sfx_play("BigChomp");
            p->chew_timer = chomp_chew_sec(p->type);
            /* v193c：吹风不在这里。原作 blow 事件挂在 Swallow 第 15 帧，
             * 而 Swallow 要等咀嚼结束才播（comp_chomper_try）。 */
        }
        p->bite_pending = 0;
        p->bite_target = (ZombieHandle){0};
    }
    if (p->bite_pending && p->visual_action.kind == 0) {
        /* Target may have died during the wind-up; never leave Chomper
         * permanently locked in a bite state. */
        p->bite_pending = 0;
        p->bite_target = (ZombieHandle){0};
    }
}

/* v193c：三叶大嘴花吞咽段的吹风触发。
 * 与 bite_pending 同一套「跨帧」判法：动作时钟 before -> before+dt 跨过
 * 事件帧 event/fps 的那一帧触发一次，之后清标记（一次吞咽只吹一次）。 */
static void plant_update_blow_pending(BattlePlantsContext *ctx, Plant *p, int r,
                                      const TowerDefensePlantRow *d,
                                      float before, float dt) {
    if (!p->blow_pending) return;
    const PlantActionProfile *profile =
        plant_visual_profile(d->saveName, PLANT_VISUAL_SWALLOW);
    if (!profile || p->visual_action.kind != PLANT_VISUAL_SWALLOW) {
        /* 动作被打断（被冰冻 / 变灰 / 已切回 Idle）：标记作废，不追发。 */
        p->blow_pending = 0;
        return;
    }
    float event_t = (float)profile->event / profile->fps;
    if (before < event_t && before + dt >= event_t) {
        chomper_blow_row(ctx, r);
        p->blow_pending = 0;
    }
}

/* ================= v214 骄阳豌豆射手：吸收式唤醒 =========================
 * 维护者口径（2026-11-11）：
 *   · 刚种下就会睡觉；
 *   · **只有天上降下来的阳光**落下后 1 秒，它会立刻把那枚阳光吸收到自己身上
 *     并清醒（植物自己产出的阳光不算 —— 靠 Sun.from_sky 区分）；
 *   · 直接种在骄阳睡莲（PlantSunPad）上 —— 1 秒后自然清醒；
 *   · 认领一颗小猫向日葵（PlantCatFlower）的萤火虫 / 阳光魅惑菇
 *     （PlantHypnoShroomSun）的阳光孢子（Bullet.mote）—— v297 起它会先
 *     从花身边飞到本植物身上，1 秒后落到胸口被吸收、随即清醒；
 *   · 咖啡豆之类既有唤醒源仍走 plant_wake_one()，无延迟、立即醒。
 * 计时必须在 plant_update_one 的 asleep 早退**之前**推进，否则永远醒不来。
 * 清醒演出复用蘑菇那套 wake_t（SleepComponent.PlayWakeTween 的压扁/回弹），
 * 不需要任何新素材。 */
/* v222（维护者 2026-11-11）：「天上掉了阳光下来，他不会把阳光吸收，然后醒来。」
 * 根因是吸收半径只有 0.75 格 —— 天空阳光是**随机列**落地的，一局里落进
 * 这么窄的窗口的概率不到两成，玩家看到的就是「阳光明明掉下来了它却不动」。
 * 现在放宽到 3 格，并且在那 1 秒倒计时里把阳光**拉向植物**：
 * 远处的阳光也能看见「被吸过去」的过程，不会在别处凭空消失。 */
#define SUNPEA_SUN_REACH_CELLS 3.0f
/* v297：萤火虫 / 阳光孢子的认领半径（格）。原来 ④ 只有 1.1 格 —— mote
 * 几乎必须贴着这株植物才会触发，加上「飞到植物身上」的演出后根本看不出
 * 它从哪来。放宽到 3 格（与 ③ 天空阳光同口径），一颗从邻近格飘过来的
 * 小阳光会在 1 秒里划出一段看得见的弧线。想收窄只改这一个数。 */
/* v297：飞行途中向上拱起的高度（世界单位）。起点/终点拱高为 0，
 * 中段最高，观感是萤火虫「飘过去」而不是贴着草平移。 */
#define SUNPEA_MOTE_ARC S(18.0f)

static void sunpea_wake_tick(BattlePlantsContext *ctx, Plant *p, int r, int c, float dt) {
    Game *w = ctx->world;
    float px = plant_hit_cx(r, c, 1);
    /* 阳光落地线：battle_world_update_pickups() 里 `if (s->y < cell_cy(3))`
     * 才继续下落，所以 y 到这里就算「已落地」。 */
    float land_y = cell_cy(3);

    /* ① 已在倒计时：锁定目标还在就继续，到 0 吸收并唤醒。 */
    if (p->sunwake_t > 0.0f) {
        int alive = 1;
        if (p->sunwake_sun > 0) {
            Sun *s = &w->suns[p->sunwake_sun - 1];
            /* v222：不再用「离格心 0.75 格内」判存活 —— 这 1 秒里阳光
             * 本来就会被拖着走。只要求它还在池里、没被玩家/商店收走。 */
            if (!s->used || s->flying) alive = 0;
            else {
                /* 吸收演出：线性拉向植物的「胸口」，倒计时越短走得越急。
                 * sucked=1 让落地重力这段让位（见 battle_world_update_pickups）。 */
                s->sucked = 1;
                float k = p->sunwake_t > 0.01f ? dt / p->sunwake_t : 1.0f;
                if (k > 1.0f) k = 1.0f;
                float tx = px;
                float ty = cell_cy(r) - S(24.0f);
                s->x += (tx - s->x) * k;
                s->y += (ty - s->y) * k;
            }
        } else if (p->sunwake_mote > 0) {
            /* v297：认领之后把 mote 从「原地悬停 / 追僵尸」切成「飞向这株
             * 植物」。mote_ox/oy 是认领那一刻记下的起飞点，按倒计时绝对
             * 进度插值出一条匀速、中段微微上拱的轨迹；到 0 时正好落在
             * 胸口被吸收。玩家因此看得见完整一段「花 -> 骄阳植物」的飞行，
             * 而不是 1 秒后原地凭空消失。 */
            Bullet *m = battle_plant_mote_resolve_claim(w, p);
            if (!m) alive = 0;
            else {
                float u = 1.0f - p->sunwake_t / SUNPEA_WAKE_DELAY;
                if (u < 0.0f) u = 0.0f;
                if (u > 1.0f) u = 1.0f;
                float tx = px;
                float ty = cell_cy(r) - S(24.0f);
                m->x = m->mote_ox + (tx - m->mote_ox) * u;
                m->y = m->mote_oy + (ty - m->mote_oy) * u
                     - sinf(u * 3.14159265f) * SUNPEA_MOTE_ARC;
            }
        }
        if (!alive) {
            /* v215：解锁时把这枚天空阳光还给「自动收集」。旧行为下它被永久
             * 标成 -1，玩家不点就只能等它 12 秒后自己烂掉。 */
            if (p->sunwake_sun > 0) {
                Sun *rs = &w->suns[p->sunwake_sun - 1];
                rs->sucked = 0;
                if (rs->used && rs->from_sky &&
                    (w->shop_features & SHOP_SUN_COLLECT))
                    rs->auto_collect_timer = 0.0f;
            }
            battle_plant_mote_release_claim(w, p);
            p->sunwake_t = 0.0f;
            p->sunwake_sun = 0;
            return;
        }
        p->sunwake_t -= dt;
        if (p->sunwake_t <= 0.0f) {
            /* 吸收：阳光 / 小向日葵直接消失，不入账（是「吸进身体」不是捡起）。 */
            if (p->sunwake_sun > 0) w->suns[p->sunwake_sun - 1].used = 0;
            if (p->sunwake_mote > 0) {
                Bullet *claimed = battle_plant_mote_resolve_claim(w, p);
                if (!claimed) {
                    /* A recycled Bullet must not be consumed or moved. */
                    battle_plant_mote_release_claim(w, p);
                    p->sunwake_t = 0.0f;
                    p->sunwake_sun = 0;
                    return;
                }
                battle_plant_mote_release_claim(w, p);
                claimed->used = 0;
            }
            p->sunwake_sun = 0;
            plant_wake_one(w, p);
        }
        return;
    }

    /* ② 同格有骄阳睡莲：1 秒后自然清醒。 */
    if (cell_has_sunpad(w, r, c)) {
        p->sunwake_t = SUNPEA_WAKE_DELAY;
        return;
    }

    /* ③ 天上掉的阳光已经落地，且在 3 格内（v222 从 0.75 格放宽）。 */
    {
        int best = 0;
        float bd = 1e9f;
        for (int i = 0; i < SUN_POOL_MAX; i++) {
            Sun *s = &w->suns[i];
            if (!s->used || s->flying || !s->from_sky) continue;
            if (s->y < land_y - 1.0f) continue;      /* 还在天上飘 */
            float dx = fabsf(s->x - px);
            if (dx > S(CELL_W) * SUNPEA_SUN_REACH_CELLS) continue;
            if (dx < bd && !battle_plant_mote_sun_claimed(w, i)) { bd = dx; best = i + 1; }
        }
        if (best) {
            p->sunwake_sun = best;
            p->sunwake_t = SUNPEA_WAKE_DELAY;
            /* v215：商店「自动收集阳光」改成全局每 6 秒收一枚、且只挑已落地的
             * 阳光 —— 这枚正好落在候选池里，而这 1 秒等待期内它随时可能被拉走。
             * 所以锁定期间先取消它的资格，解锁时由上面的 !alive 分支还回去。 */
            w->suns[best - 1].auto_collect_timer = -1.0f;
            return;
        }
    }

    /* ④ 小猫向日葵的萤火虫 / 阳光魅惑菇的阳光孢子（Bullet.mote）：
     *    认领最近的一颗，让它在 1 秒里飞到自己身上，落地即吸收、清醒。
     *    v297：半径由 1.1 格放宽到 SUNPEA_MOTE_REACH_CELLS 格；已被别的
     *    骄阳植物认领的跳过，避免两株抢同一颗（否则先到的那颗会被拉走）。 */
    {
        int best = 0;
        float bd = 1e9f;
        float reach2 = S(CELL_W) * SUNPEA_MOTE_REACH_CELLS;
        reach2 *= reach2;
        for (int i = 0; i < BULLET_COUNT; i++) {
            Bullet *m = &w->bullets[i];
            if (!m->used || !m->mote) continue;
            float dx = m->x - px;
            float dy = m->y - cell_cy(r);
            float d2 = dx * dx + dy * dy;
            if (d2 > reach2) continue;
            if (battle_plant_mote_claimed(w, i)) continue;
            if (d2 < bd) { bd = d2; best = i + 1; }
        }
        if (best) battle_plant_mote_begin_wake(w, p, r, c, best - 1);
    }
}

static int plant_update_visual_gate(BattlePlantsContext *ctx, Plant *p, float dt) {
    /* 受击闪亮：和 wake_t 一样放在所有早退之前。睡着 / 冻结 / 变身中的
     * 植物照样会挨打，计时不能卡住；用真实 dt，不随状态机变速。 */
    hit_flash_tick(&p->hit_flash_t, dt);
    /* v382 禁忌咖啡豆 BuffTabooBean：35 秒倒计时，最后 5 秒闪烁（渲染层负责）。
     * 原作 BuffTabooBean.Step() 每帧无条件推进（与睡眠 / 冻结无关），
     * 所以放在所有早退之前。返回 true 时走 Exit()：
     *     character.Destroy(); character.CraterCreate(nolimit: true);
     * 即该植物自毁并在本格留一个大坑。移植版用「软弹坑」——照样画、照样
     * 180 秒寿命，但不拦种植（用户口径：坑上的植物可继续种）。 */
    if (p->taboo_t > 0.0f) {
        p->taboo_t -= dt;
        if (p->taboo_t <= 0.0f) {
            int tr = p->row, tc = p->col;
            p->taboo_t = 0.0f;
            plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, ctx->effects);
            battle_world_add_crater_soft(ctx->world, tr, tc);
            return 1;
        }
    }
    /* v303 全息激光坚果的光束时序：与受击闪亮同层推进，早于所有早退。 */
    if (p->holo_beam_t > 0.0f) {
        p->holo_beam_t -= dt;
        if (p->holo_beam_t < 0.0f) p->holo_beam_t = 0.0f;
    }
    /* v128 唤醒补间：必须在 freeze / asleep / 变身等所有早退之前推进，
     * 否则刚被咖啡豆叫醒、同时又处于冻结的植物会永远卡在压扁姿态。 */
    if (p->wake_t > 0.0f) {
        p->wake_t -= dt;
        if (p->wake_t < 0.0f) p->wake_t = 0.0f;
    }
    /* The available morph clip plays once before the copied plant becomes active. */
    if (p->imitater_target > 0) {
        float previous = p->imitater_timer;
        p->imitater_timer += dt;
        p->visual_time += dt;
        const float smoke_at = IMITATER_TRANSFORM_SEC - IMITATER_MORPH_SEC * 0.2f;
        if (previous < smoke_at && p->imitater_timer >= smoke_at) {
            for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
                if (ctx->world->impacts[i].kind) continue;
                ctx->world->impacts[i] = (ImpactVisual){
                    terrain_cell_cx(p->row, p->col),
                    cell_cy(p->row) + S(roof_dy_col(ctx->world, p->col) +
                                         terrain_dy_cell(p->row, p->col)),
                    0.0f, IMPACT_IMITATER_MORPH, 0.6f
                };
                break;
            }
        }
        if (p->imitater_timer >= IMITATER_TRANSFORM_SEC) {
            p->type = p->imitater_target;
            p->imitater_target = 0;
            p->imitater_gray = 1;
            /* 新植物从干净的时间线开始，避免继承模仿者的计时 */
            p->visual_time = 0.0f;
            p->visual_action = (PlantVisualAction){0};
            p->fire_timer = 0.0f;
            p->sun_timer = 0.0f;
            p->melee_timer = 0.0f;
            p->act_timer = 0.0f;
            p->act_done = 0;
            p->arm_timer = pb_mine_arm_time(p->type);
            p->armed = (p->arm_timer > 0.0f) ? 0 : 1;
            p->explode_timer = pb_explode_fuse(p->type);
            /* v130：模仿卡变出来的若是名单内蘑菇，白天同样得睡。
             * 变身分支在 asleep 早退之前，漏了这步就等于「模仿者 = 免睡」。 */
            plant_apply_day_sleep(ctx->world, p);
            /* v214：模仿卡变出来的骄阳豌豆射手同样落位即睡。 */
            plant_apply_sungun_sleep(ctx->world, p);
        }
        return 1;
    }
    return 0;
}

static int plant_update_lifetime_gate(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                      float dt, const TowerDefensePlantRow **out_d) {
    /* v246：小喷菇丛 60 秒退化。必须在取 d 之前 —— 换完 type 本帧就按
     * 普通小喷菇的行数据跑，不会残留一轮三连发。 */
    plant_update_puff_cluster(p, dt);
    /* v301：精灵系（小喷菇 / 胆小菇）的 50 秒寿命与「受惊化孢子」。
     * 放在取 d 之前：这一帧若已离场，下面整段都不该再跑（p 已失效）。 */
    if (plant_update_elf(ctx, p, r, c, dt)) return 1;
    const TowerDefensePlantRow *d = pdef(p->type);
    *out_d = d;
    /* v303 全息卡牌投影：种下 60 秒后自我销毁（降费随之消失，
     * battle_refresh_seed_costs 每帧重算会自动把卡价涨回去）。
     * 放在 asleep / freeze 早退之前：它不会睡，但被冻住的那几秒
     * 也不该让「存在时间」停表。 */
    if (!strcmp(d->saveName, "PlantCardless")) {
        p->holo_life += dt;
        if (p->holo_life >= CARDLESS_LIFE_SEC) {
            plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, ctx->effects);
            return 1;
        }
    }
    /* v314c 魅惑菇射手（Cupid）：本体只活 5 秒，到点立刻自我销毁。
     * 原作 TowerDefensePlantHypnoShroomShooter.cs::BatchUpdate 里
     * CharacterTimerComponent.Run("Destroy") 入场即起跑，Timeout 回调
     * 放一团 IMITATER_CLOUD 烟雾后 Destroy()（原值 15 秒，这里按维护者
     * 要求改成 5 秒）。死因用 PLANT_DIE_TIMEOUT：plant_destroy 里它不跑
     * 亡语、不压残影、不排动画，p->used 当帧归零，即「立刻消失」。
     * 复用 holo_life 计时槽，不新增 Plant 字段、不改 Game 布局/存档。
     * 与上面 Cardless 一样放在 freeze / asleep 早退之前，被冻住也不停表。 */
    if (!strcmp(d->saveName, "PlantHypnoShroomShooter")) {
        p->holo_life += dt;
        if (p->holo_life >= CUPID_LIFE_SEC) {
            plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, ctx->effects);
            return 1;
        }
    }
    /* v141 常驻判定（原作 CanSleep() 的 HasCoffee 分支，见 cell_has_coffee）：
     * 这一格里有咖啡类（阳光豆 / 咖啡伞，physique & 8）时，睡着的必须醒。
     * 落位路径已经在 battle_plants_on_placed() / plant_apply_day_sleep() 里
     * 处理过，这里再兜一层，覆盖「关卡预置 / 植物箱子开出的阳光豆 / 保龄球
     * 变出来的阳光豆」这些不经过种植入口的生成路径。睡眠植物一旦醒就不再
     * 走这段，所以每帧只多扫真正睡着的那少数几株，开销可忽略。 */
    if (p->asleep && !p->hypno_sleep && cell_has_coffee(ctx->world, p->row, p->col, p))
        plant_wake_one(ctx->world, p);
    /* 植物冻结（v65）：寒冰菇冰车僵尸计时自爆后全场冻结植物 3 秒。
     * 冻结期间完全静止（不成长/不射击/不产阳光/不攻击），只递减 freeze。 */
    /* v203：骄阳睡莲温暖本格 —— 同格有存活睡莲时免疫冻结（含睡莲自己）。
     * 必须放在冻结早退**之前**：否则睡莲被冻住后自己也走 early-return，
     * 每帧只会递减 freeze，永远等不到 comp_sunpad_update，等于自保失效。 */
    /* v340：烈焰毁灭菇的 5 秒冷冻免疫 —— 施加侧已逐入口挡过一遍，
     * 这里再兜一层：窗口内即使有别的入口（含以后新增的）写进来，
     * 也在本帧清掉，保证「免疫」不依赖调用方自觉。 */
    if (plant_cold_guard_active(p)) {
        p->freeze = 0.0f;
        p->cold_t = 0.0f;
        p->cold_weak_t = 0.0f;
    }
    if (p->freeze > 0.0f && cell_has_sunpad(ctx->world, p->row, p->col))
        p->freeze = 0.0f;
    if (p->freeze > 0.0f) { p->freeze -= dt; return 1; }
    if (p->local_frost_t >= COLD_AURA_SEC) return 1;
    /* v127 睡眠：与冻结一样完全静止，但**不能自行递减** —— 只能被咖啡豆类
     * 植物的 WakeUp 清除（见 plant_wake_one 的调用者白名单），不会自己醒、
     * 也不会被冻结/时间/变身解掉。名单见 plant_behavior.c，昼夜见 battle_map.c。 */
    /* v214：骄阳豌豆射手睡着时的吸收式唤醒（必须在 asleep 早退之前推进）。 */
    if (p->asleep && !p->hypno_sleep && plant_is_solar_sleeper(pdef(p->type)->saveName))
        sunpea_wake_tick(ctx, p, r, c, dt);
    if (p->asleep || p->hypno_sleep) return 1;

    return 0;
}

static int plant_update_action_gate(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                    const TowerDefensePlantRow *d, float dt) {
    /* v138 一次性咖啡豆 / v140 太阳神咖啡豆：按原作 Crumble 剪辑时长
     * （帧数 / 12fps / timeScale 2.0）走完崩解，然后才消失。
     * v157 顺序按**原版逆向**修正：种下 -> 停顿 1.0s（mDoSpecialCountdown
     * = 100 逻辑帧，只播 idle）-> 化灰 -> 播完 CompleteExplode() ->
     * OnExplode -> DestorySet。此前移植版照杂交版 pck 直接跳到化灰，
     * 少了这段停顿，所以「一落地就化灰、太快」。
     * 本段必须在 exploding / 各组件分支之前 —— 这两株都没有爆炸参数
     * （pb_explode = 0），不会走 plant_try_explosion。Explode() 里的唤醒 /
     * 全场产阳光由 plant_destroy() 入口的唤醒类亡语执行，落在崩解结束、
     * 豆子消失的同一帧，且早于 used 归零。 */
    float crumble = once_bean_crumble_time(p->type);
    if (crumble > 0.0f) {
        p->act_timer += dt;
        float hold = once_bean_hold_time(p->type);
        /* v157 停顿阶段：原版 mDoSpecialCountdown = 100 帧（100Hz = 1.0s），
         * 期间咖啡豆只播 anim_idle，不化灰、不唤醒。这里 return 会跳过下面
         * 的 visual_time 自增，故手动推进待机动画时钟，避免停在首帧。 */
        if (p->act_timer < hold) {
            p->visual_action.kind = PLANT_VISUAL_IDLE;
            p->visual_action.elapsed = 0.0f;
            p->visual_time += dt;
            return 1;
        }
        float ct = p->act_timer - hold;   /* 化灰阶段自己的时基，从 0 起 */
        /* v139 化灰演出（ExplodeComponent.explodeAnimeClips = "Crumble"）。
         * 帧号直接由 ct 换算，和销毁判定同一时基：不依赖下面
         * plant_visual_advance 的累加，也不受 dt 抖动 / haste 倍率影响。
         * 动作表里 fps 略高于剪辑源帧率（25 vs 24），视觉时长比崩解时间略长，
         * 所以销毁那一帧必定还停在末帧（灰烬散尽），不会先归零闪回待机。
         * 崩解期间只播演出：这一段直接返回，不产阳光、不射击、不接触引爆；
         * 植物死亡由伤害侧 plant_hurt 触发，不在这里判定，跳过是安全的。 */
        p->visual_action.kind = PLANT_VISUAL_CRUMBLE;
        p->visual_action.elapsed = ct;
        if (ct >= crumble)
            plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, ctx->effects);
        return 1;
    }

    /* v308：蹦极窝瓜走独立的「空投砸击 / 升空回场」流程，不是窝瓜的跳砸结算。 */
    if (!strcmp(d->saveName, "PlantBungiSquash")) {
        bungi_squash_update(ctx, p, r, c, dt);
        return 1;
    }
    if (p->squash_phase) { squash_update(ctx,p,r,c,dt); return 1; }

    /* The fallback fuse already represents the source animation duration.
     * When that animation exists, start it immediately rather than waiting
     * the same duration once as a fuse and then playing it a second time. */
    if (!p->exploding && p->explode_timer>0.0f &&
        p->explode_timer==pb_explode_fuse(p->type) &&
        plant_visual_profile(d->saveName,PLANT_VISUAL_EXPLODE))
        p->explode_timer=0.000001f;

    /* ---- v90 爆炸演出中：只推进 Explode 动画，播完结算 ----
     * 引信走完、进入演出后，普通攻击/产阳光/接触引爆都停掉，只播动画。
     * visual_action 由 plant_visual_advance 推进，播到 frames/fps 自动归零；
     * kind 归零即表示动画结束，此刻结算伤害并消失（与引信触发同口径）。 */
    if (p->exploding) {
        plant_visual_advance(&p->visual_action, d->saveName, dt, &p->visual_time);
        /* v215：生命重塑者的「吃掉同格植物 + 返还阳光」提前到死亡前
         * 1 秒触发（Explode 动画 49 帧 @12fps = 4.083s，即第 3.083s）。
         * 原实现挂在 explode_settle()（动画播完那一刻），太晚。 */
        if (!strcmp(d->saveName, "PlantRelife") &&
            !p->relife_recycled &&
            p->visual_action.elapsed >=
                pb_explode_fuse(p->type) - RELIFE_RECYCLE_LEAD_SEC)
            plant_relife_recycle(ctx, r, c, p);
        if (p->visual_action.kind == 0) {
            /* v215：生命重塑者只保留 Explode 动画，**不走爆炸结算**。
             * 兜底回收（plant_relife_recycle 自带幂等）后直接移除：
             * 不播爆炸音 / 爆炸云 / 3x3 1800 伤。拦截放在调度层而不是
             * explode_settle() 里，是为了不动那个函数的 clear_cell ->
             * plant_destroy 顺序（test_doom_blast_v205 有静态断言）。 */
            if (!strcmp(d->saveName, "PlantRelife")) {
                plant_relife_recycle(ctx, r, c, p);
                plant_destroy(ctx->world, p, PLANT_DIE_EXPLODE, NULL);
                return 1;
            }
            PbExplode ex;
            int air_ok = pb_can_hit_air(p->type);
            if (pb_explode(p->type, &ex))
                explode_settle(ctx, &ex, p, r, c, air_ok, d);
            else
                plant_destroy(ctx->world, p, PLANT_DIE_EXPLODE, NULL);   /* 兜底：解不出爆炸参数也照样移除，避免卡死 */
        }
        return 1;
    }

    return 0;
}

/* 激活状态的视觉/待结算动作门控：
 * 这里的时钟已通过睡眠/冻结/模仿者门控，不能和 plant_update_visual_gate
 * 合并为一个全局计时阶段。加农炮待发、全息坚果躺倒、保龄球结束演出都
 * 会独占本帧；视觉事件驱动的咬击/吹风则在推进动作后继续普通更新。
 * 返回 1 表示本帧不再运行组件、射击或近战。 */
static int plant_update_active_visual(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                      const TowerDefensePlantRow *d, float dt) {
    /* 动作期间冻结待机时钟；动作结束时保留原相位继续（v376：不再归零，
     * 否则每次攻击结束都跳回待机首帧）。豌豆向日葵 / FireSnowPea 的显式
     * 衔接帧由 plant_visual_advance 单独设置。
     * v197 我是僵尸：PuzzleShaderComponent.freezeInIzmIdle=true，IdleEntered()
     * 把 timeScale 置 0，待机动画定格成「棋盘上的棋子」。原作的能力计时靠
     * GetTimerTimeScale(advanceDuringPuzzleIdle:true) 单独补回，所以这里只冻
     * **待机**的 visual_time；攻击动作（visual_action.kind != 0）照常播放，
     * 否则连预置豌豆射手的开火动画都会卡住。 */
    if (!p->visual_action.kind && !ctx->world->izm_mode) p->visual_time += dt;
    if (p->cannon_pending) {
        plant_update_cannon_pending(ctx, p, r, c, d, dt);
        return 1;
    }
    float visual_before = p->visual_action.elapsed;
    plant_visual_advance(&p->visual_action, d->saveName,
                         dt * (p->haste > 0.0f ? 3.0f : 1.0f), &p->visual_time);
    /* v304 全息激光坚果躺倒中：本帧到此为止，不啃不射不产阳光。
     * 放在 advance 之后，才能在同一帧里接住「Down 播完」「DownIdle 满 30s」
     * 「Up 播完」三个边界，不会多闪一帧待机。 */
    if (plant_update_holo_down(ctx, p, r, c, d, dt)) return 1;
    plant_update_bite_pending(ctx, p, r, c, d, visual_before,
                              dt * (p->haste > 0.0f ? 3.0f : 1.0f));
    plant_update_blow_pending(ctx, p, r, d, visual_before,
                              dt * (p->haste > 0.0f ? 3.0f : 1.0f));
    if (p->roll_pending) {
        if (p->visual_action.kind == 0) {
            p->roll_pending = 0;
            plant_destroy(ctx->world, p, PLANT_DIE_TIMEOUT, NULL);
        }
        return 1;
    }
    return 0;
}

/* 通常玩法更新：顺序是胆小/成长 -> 增益与装填计时 -> 组件分发 ->
 * 普通射击 -> 生产 -> 爆炸 -> 地刺 -> 近战。这里不能把“所有伤害”
 * 合成统一阶段：爆炸和部分组件会提前结束本帧，地刺也必须先于近战。
 * 胆小菇只停成长/射击，不应顺手停掉生产与其余组件。 */
static void plant_update_active_gameplay(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                         const TowerDefensePlantRow *d, float dt) {
    plant_update_scaredy(ctx, p, r, c, d, dt);
    /* v256 胆小菇：胆小期间 character.fire / character.grow_up 被整体停用
     * （原作 ScaredComponent.SetScared 的 setAlive(false)），所以成长与
     * 开火都要整段跳过；scared_state 归零那一帧就恢复，不用额外冷却。 */
    if (!p->scared_state) plant_update_grow(p, dt);
    plant_update_timers(ctx, p, r, c, d, dt);
    if (plant_try_components(ctx, p, r, c, d, dt)) return;
    if (!p->scared_state) plant_update_shooting(ctx, p, r, c, d, dt);
    plant_update_sun(ctx, p, r, c, d,
                     dt * (p->root_t > 0.0f ? MAGIC_ROOT_HASTE_MULT : 1.0f)
                        * (p->taboo_t > 0.0f ? PLANT_TABOO_PRODUCE_MULT : 1.0f));
    if (plant_try_explosion(ctx, p, r, c, d, dt)) return;
    plant_update_spikes(ctx, p, r, c, d, dt);
    plant_update_melee(ctx, p, r, c, d, dt);
}

/* 激活植物的双层边界：先推进动作，再进入有序玩法执行。 */
static void plant_update_active(BattlePlantsContext *ctx, Plant *p, int r, int c,
                                const TowerDefensePlantRow *d, float dt) {
    if (plant_update_active_visual(ctx, p, r, c, d, dt)) return;
    plant_update_active_gameplay(ctx, p, r, c, d, dt);
}
/* Single-source order contract: time-critical visuals -> lifetime/sleep gates
 * -> exclusive actions -> active gameplay components. Gates return 1 only
 * when the original update would have returned, never to consume next stage. */
int battle_night_plant_is_heat_source(const Plant *p) {
    return p->used && p->type > 0 && p->type <= TD_PLANT_COUNT && p->hp > 0.0f &&
           !p->hypno_sleep && !p->asleep && p->freeze <= 0.0f &&
           battle_night_heat_plant(pdef(p->type)->saveName);
}

/* v360（2026-12-13）：热源供暖范围从十字四格扩为 3x3 九格（含四个对角与
 * 热源自身格），与 battle_night_warmth_reaches() 的僵尸保暖口径一致。 */
void battle_night_warm_cells(const Game *w, unsigned char cells[GRID_MAX_ROWS][GRID_MAX_COLS]) {
    if (w->izm_mode) return;
    for (int r = 0; r < w->rows; ++r) {
        for (int c = 0; c < w->cols; ++c) {
            for (int slot = 0; slot < TD_SLOT_COUNT; ++slot) {
                if (!battle_night_plant_is_heat_source(&w->plants[r][c][slot])) continue;
                for (int dr = -1; dr <= 1; ++dr) {
                    int rr = r + dr;
                    if (rr < 0 || rr >= w->rows) continue;
                    for (int dc = -1; dc <= 1; ++dc) {
                        int cc = c + dc;
                        if (cc < 0 || cc >= w->cols) continue;
                        cells[rr][cc] = 1;
                    }
                }
                break;
            }
        }
    }
}

void battle_plants_heat_cell(Game *w, int r, int c) {
    if (r < 0 || r >= w->rows || c < 0 || c >= w->cols) return;
    for (int slot = 0; slot < TD_SLOT_COUNT; ++slot) {
        Plant *p = &w->plants[r][c][slot];
        if (!p->used) continue;
        if (p->night_frost_t != 0.0f) {
            if (p->night_frost_t == NIGHT_FROST_FROZEN) plant_wake_one(w, p);
            p->night_frost_t = NIGHT_FROST_WARMED;
            p->night_frost_damage_t = 0.0f;
        }
        p->freeze = p->cold_t = p->cold_weak_t = p->local_frost_t = 0.0f;
        p->cold_guard_t = PLANT_COLD_GUARD_SEC;
    }
}

/* v369（2026-12-28，用户要求）：热源 3x3 火焰只是「有下雪/冰冻威胁」时的
 * 视觉提示，无雪关不该满地冒火。只关 IMPACT_WARM_TILE 这一路视觉特效，
 * 供暖逻辑（battle_night_warm_cells / warm_cells / night_frost / 僵尸保暖）
 * 完全不动。判据与 battle_render_night_snow() 同源：寒夜/雪夜关，或场上存在
 * 会挂 3x3 冰霜光环并画地面霜雪的植物（极寒冰瓜投手 / 6号路灯花 / 冰炬系）。 */
static int night_warm_visual_active(const Game *w, const TowerDefenseLevelConfig *lv) {
    if (battle_is_dave_chapter_six(lv) || battle_map_dave_highland(lv) == 3) return 1;
    if (!w) return 0;
    for (int r = 0; r < w->rows; ++r) {
        for (int c = 0; c < w->cols; ++c) {
            for (int s = 0; s < TD_SLOT_COUNT; ++s) {
                const Plant *p = &w->plants[r][c][s];
                if (p->used && p->hp > 0.0f &&
                    battle_plant_has_cold_aura(pb_save_name(p->type))) return 1;
            }
        }
    }
    return 0;
}

static void night_warm_tile_fx(Game *w, int r, int c, float dt) {
    float phase = w->t + 0.29f * r + 0.41f * c;
    if (fmodf(phase, 1.2f) >= dt) return;
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
        if (w->impacts[i].kind) continue;
        w->impacts[i] = (ImpactVisual){
            terrain_cell_cx(r,c), cell_foot(r) - S(5.0f), 0.0f, IMPACT_WARM_TILE, 0.65f};
        break;
    }
}

static void plant_update_night_frost(Game *w, Plant *p, int r, int c, float dt, int warmed) {
    if (warmed) p->freeze = 0.0f;
    if (warmed && p->night_frost_t != 0.0f) {
        if (p->night_frost_t == NIGHT_FROST_FROZEN) plant_wake_one(w, p);
        p->night_frost_t = NIGHT_FROST_WARMED;
        p->night_frost_damage_t = 0.0f;
        return;
    }
    if (p->night_frost_t == NIGHT_FROST_WARMED) p->night_frost_t = NIGHT_FROST_SEC;
    if (p->night_frost_t > 0.0f) {
        if (cell_has_coffee(w, r, c, p) || cell_has_sunpad(w, r, c)) {
            p->night_frost_t = 0.0f;
            return;
        }
        p->night_frost_t -= dt;
        if (p->night_frost_t <= 0.000001f) {
            p->night_frost_t = NIGHT_FROST_FROZEN;
            p->asleep = 1;
            const char *name = pdef(p->type)->cnName;
            if (name && strstr(name, "坚果")) p->hp *= 0.5f;
        }
        return;
    }

    if (w->izm_mode || !battle_is_dave_chapter_six(g_level) ||
        !plant_is_fire_element(pdef(p->type)->saveName)) return;
    /* Stagger the existing fire-pea impact around the plant without
     * consuming gameplay RNG or allocating a per-plant emitter. */
    float time = w->t + 0.31f * r + 0.47f * c + 0.17f * p->slot;
    float period = 3.2f;
    if (fmodf(time, period) >= dt) return;
    float side = ((int)(time / period) & 1) ? 1.0f : -1.0f;
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) {
        if (w->impacts[i].kind) continue;
        w->impacts[i] = (ImpactVisual){
            terrain_cell_cx(r,c) + side * S(22.0f), cell_foot(r) - S(22.0f),
            0.0f, 4, 0.32f};
        break;
    }
}

static void plant_update_local_frost(Game *w, Plant *p, int r, int c, float dt,
                                     int exposed, int warmed) {
    if (!exposed || warmed || plant_cold_guard_active(p)) {
        p->local_frost_t = 0.0f;
        return;
    }
    const char *name = pdef(p->type)->saveName;
    if (plant_is_fire_element(name) || plant_is_ice_element(name) ||
        pb_freeze_immune(p->type) || cell_has_coffee(w, r, c, p) ||
        cell_has_sunpad(w, r, c)) {
        p->local_frost_t = 0.0f;
        return;
    }
    p->local_frost_t = fminf(COLD_AURA_SEC, p->local_frost_t + dt);
}

static void plant_update_one(BattlePlantsContext *ctx, Plant *p, int r, int c, float dt,
                             int warmed, int exposed) {
    if (plant_is_solar_sleeper(pdef(p->type)->saveName)) {
        p->freeze = p->cold_t = p->cold_weak_t = p->local_frost_t = 0.0f;
        p->night_frost_t = p->night_frost_damage_t = 0.0f;
    } else {
        plant_update_local_frost(ctx->world, p, r, c, dt, exposed, warmed);
        plant_update_night_frost(ctx->world, p, r, c, dt, warmed || plant_cold_guard_active(p));
    }
    if (p->cold_guard_t > 0.0f) p->cold_guard_t = fmaxf(0.0f, p->cold_guard_t - dt);
    if (p->night_frost_t == NIGHT_FROST_FROZEN) {
        p->night_frost_damage_t += dt;
        float ticks = floorf(p->night_frost_damage_t);
        p->night_frost_damage_t -= ticks;
        p->hp -= ticks * 5.0f;
        if (p->hp <= 0.0f) {
            plant_destroy(ctx->world, p, PLANT_DIE_BULLET, ctx->effects);
            return;
        }
    }
    if (plant_update_visual_gate(ctx, p, dt)) return;
    const TowerDefensePlantRow *d = NULL;
    if (plant_update_lifetime_gate(ctx, p, r, c, dt, &d)) return;
    if (plant_update_action_gate(ctx, p, r, c, d, dt)) return;
    plant_update_active(ctx, p, r, c, d, dt);
}

void battle_plants_update(Game *world, float dt, const BattlePlantEffects *effects) {
    battle_highland_cold_update(world, dt, effects);
    BattlePlantsContext ctx = {world, effects};
    CatapultRows lob_rows;
    lob_rows.state = 0;
    ctx.lob_rows = &lob_rows;
    /* v208：先把「主人没了」的小阳光收掉，再开始跑植物更新 ——
     * 详见 battle_plant_mote_pool.c；被骄阳植物认领中的弹丸暂不回收。 */
    battle_plant_motes_sweep(world);
    /* v125：先消费上一帧登记的亡语接替（槽位这时已经空出来了）。 */
    battle_plant_respawn_consume(world, dt);
    /* v128：魔术咖啡豆 30s 全量存档复原计划（要 spawn_zombie，故传 effects）。 */
    magic_restore_consume(world, dt, effects);
    /* v143：胜利 / 波次判定只数「敌方」僵尸。被魅惑的僵尸（z->hypno=1）已翻到
     * 植物阵营，属友军，不计入波数；否则它们会一直顶着 zombie_alive_count，
     * 导致 battle_world_update_result 的胜利条件（wave_idx>=waveCount &&
     * zombie_alive_count==0）永远不成立、关卡无法结束。HUD 上的「僵尸 N」
     * （battle_render.c）也跟着只显示敌方数量，更直观。 */
    int alive_zombies = 0;
    for (int i = 0; i < ZOMBIE_COUNT; i++)
        if (world->zombies[i].used && !world->zombies[i].hypno) alive_zombies++;
    world->zombie_alive_count = alive_zombies;
    static int cold_source = -1;
    if (cold_source < 0) cold_source = pb_type_of_name("PlantWinterMelonX");
    unsigned char cold_cells[GRID_MAX_ROWS][GRID_MAX_COLS] = {{0}};
    battle_cold_aura_cells(world, cold_source, cold_cells);
    unsigned char warm_cells[GRID_MAX_ROWS][GRID_MAX_COLS] = {{0}};
    /* v360（2026-12-13）：去掉六章门控 —— 极寒投手的寒气光环全章节生效，
     * 火系热源的解冻保护也必须全章节生效（用户报的 bug / 技术债）。 */
    battle_night_warm_cells(world, warm_cells);
    /* v369：无下雪/冰冻威胁的关卡只保留供暖逻辑，不画 3x3 火焰特效。 */
    const int warm_fx = night_warm_visual_active(world, g_level);
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            int warmed = warm_cells[r][c];
            if (warmed && warm_fx) night_warm_tile_fx(world, r, c, dt);
            for (int slot = 0; slot < TD_SLOT_COUNT; slot++) {
                Plant *p = &world->plants[r][c][slot];
                if (!p->used) continue;
                const Plant *pot = &world->plants[r][c][TD_SLOT_POT];
                ctx.vampire_rider = slot != TD_SLOT_POT && pot->used &&
                    !strcmp(pdef(pot->type)->saveName, "PlantPotVampire") ? p : NULL;
                ctx.rider_row = r;
                ctx.rider_col = c;
                ctx.rider_slot = slot;
                plant_update_one(&ctx, p, r, c, dt, warmed,
                                  cold_cells[r][c] & COLD_AURA_FROST);
                ctx.vampire_rider = NULL;
            }
        }
    }
    /* v131：EnergyBean._Process() 每 1.0s 调一次 WakeUpCellPlants()。
     * 用全局累计时间跨整点判定，不新增状态字段；dt 恒远小于 1s，
     * 所以每秒只有一帧命中。睡着 / 冻结的植物照样能被叫醒。 */
    {
        float frac = world->t - (float)(int)world->t;
        if (world->t >= 0.0f && frac < dt) {
            for (int r = 0; r < world->rows && r < ROWS; r++)
                for (int c = 0; c < COLS; c++)
                    for (int s = 0; s < TD_SLOT_COUNT; s++) {
                        Plant *q = &world->plants[r][c][s];
                        if (!q->used) continue;
                        PbWakeRule pr;
                        if (pb_wake_rule(q->type, &pr) && pr.periodic)
                            wake_dispatch(world, r, c, q, pr.all);
                    }
        }
    }
    /* v124：游离保龄球。不占槽位、不在 plants 里，所以单独遍历一遍。
     * 放在植物之后：球在命中钩子里可能要往 plants 里落一株植物（模仿者），
     * 那一株从下一帧才开始跑自己的更新，不会和本帧的球更新互相踩。 */
    for (int i = 0; i < BOWLING_POOL_MAX; i++) {
        BowlingBall *b = &world->balls[i];
        if (b->used) bowling_ball_update(&ctx, b, dt);
    }
}

void battle_plants_explode(Game *world,const BattlePlantEffects *effects,const PbExplode *ex,int r,int c,int air_ok) {
    BattlePlantsContext ctx={world,effects};
    /* v373：亡语型全场冰冻（高冰果 DestroySet -> CreateColdEffect）。
     * 引信自爆那条路在 explode_settle() 里已单独处理 PB_EXP_COLD，
     * 这里补上亡语路径；两者都汇到 cold_effect_all + 满强度冰蓝屏闪
     * （全场冻结 3s + 20 伤害 + Frozen 音，与寒冰菇 / 寒冰炸弹同套）。 */
    if (ex->method == PB_EXP_COLD) {
        cold_effect_all(&ctx);
        cold_screen_flash(&ctx, 1.0f);
        return;
    }
    apply_explode(&ctx,ex,r,c,air_ok);
}

/* 爆炸视觉特效的独立入口（供亡语路径调用）。
 *
 * 为什么需要：explosion_visual() 是 static，此前只被 explode_settle() 调用，
 * 也就是「种下即炸 / 引信自爆」那条路。亡语爆炸（被啃死、被砸死）走的是
 * plant_destroy() -> battle_plants_explode()，那条路只结算伤害、从不生成视觉，
 * 于是火爆坚果被吃掉时「有音效、有伤害、但没有烧行火焰」——高冰果 / 雷果子 /
 * 窝瓜忧郁菇同样受影响。这里把它导出，亡语路径补上同一套特效，
 * 保证两条爆炸路径的表现一致。 */
void battle_plants_explode_visual(Game *world, const PbExplode *ex,
                                  int r, int c, const char *name) {
    explosion_visual(world, ex, r, c, name ? name : "");
}
void battle_plants_death_spawn(Game *world,const BattlePlantEffects *effects,Plant *p,int r,int c) {
    BattlePlantsContext ctx={world,effects}; plant_death_spawn(&ctx,p,r,c);
}
/* v131：销毁前的表驱动唤醒（Explode() / DestroySet() 里的 WakeUp）。
 * 放在 plant_destroy() 入口，覆盖「被打死」与「一次性自爆 / 作用期结束」
 * 两类死法，且早于同一次销毁里的 NextWave / 掉金币 / 销毁同格等结算。
 * 铲除 / 覆盖 / 回收是玩家主动移除，原作 freeInstance=false 不跑 Explode，
 * 这里一并排除。p->used 此刻仍为 1，唤醒自己无害。 */
void battle_plants_wake_on_destroy(Game *world, int type, int r, int c, int cause) {
    if (!world) return;
    if (cause == PLANT_DIE_SHOVEL || cause == PLANT_DIE_REPLACE ||
        cause == PLANT_DIE_RECYCLE) return;
    PbWakeRule pr;
    if (pb_wake_rule(type, &pr) && pr.on_death)
        wake_dispatch(world, r, c, NULL, pr.all);
}

/* v138：唤醒类亡语的提前入口（普通咖啡豆 / 促销豆 / 太阳神豆）。
 * 原作这 3 个的 WakeUp 都挂在 ExplodeComponent.OnExplode 上：自爆引信走完
 * （PLANT_DIE_EXPLODE）与作用期结束（PLANT_DIE_TIMEOUT）都会触发。移植版把
 * 它们留在 plant_death_spawn()，而那条路只覆盖「被啃 / 砸 / 碾 / 子弹」四种
 * 死法，一次性路径整批漏掉 —— 豆子自毁后同格蘑菇永远不醒。
 * plant_destroy() 在 used 归零之前调用这里，保证「先唤醒、后消失」。 */
void battle_plants_death_wake_early(Game *world, const BattlePlantEffects *fx,
                                    Plant *p, int r, int c, int cause) {
    if (!world || !p) return;
    /* 铲除 / 覆盖 / 回收是玩家主动移除，原作 freeInstance=false 不跑 Explode。 */
    if (cause == PLANT_DIE_SHOVEL || cause == PLANT_DIE_REPLACE ||
        cause == PLANT_DIE_RECYCLE) return;
    PbDeathEvent ev;
    if (!pb_death_event(p->type, &ev)) return;
    /* 这三条**不能**走 death_event_run()：那个函数开头有
     * `if (!ctx->effects) return;`，而一次性自毁 / 作用期结束这类调用点
     * 常常只传 fx = NULL（plant_update_one 的 TIMEOUT 路径），整条唤醒会被
     * 静默吞掉 —— 这正是「豆子化灰了但蘑菇没醒」的直接原因。
     * 唤醒 / 降价 / 全场产阳光都只碰 Game，不碰 effects，这里就地结算。 */
    switch (ev.kind) {
    case PB_DEATH_WAKE_CELL:
        plant_wake_cell(world, r, c, NULL);
        break;
    case PB_DEATH_GROW_CELL:
        /* v380 成长咖啡豆：走 TIMEOUT 崩解消失、fx 常为 NULL，必须就地结算。 */
        grow_cell_effect(world, r, c, p);
        break;
    case PB_DEATH_TABOO_CELL: {
        /* v382 禁忌咖啡豆：TowerDefensePlantTabooBean.Explode() 遍历同格角色，
         * 每株同阵营植物 WakeUp() + BuffAdd(BuffTabooBean)。崩解消失走
         * PLANT_DIE_TIMEOUT（不跑亡语门），必须在销毁入口就地结算。 */
        for (int s = 0; s < TD_SLOT_COUNT; s++) {
            Plant *q = &world->plants[r][c][s];
            if (!q->used || q == p) continue;
            plant_wake_one(world, q);
            if (q->taboo_t < PLANT_TABOO_SEC) q->taboo_t = PLANT_TABOO_SEC;
        }
        break;
    }
    case PB_DEATH_COST_DOWN:
        coffee_sale_effect(world, r, c, p);
        break;
    case PB_DEATH_HYPNO_CELL:
        /* v375 魅惑咖啡豆：化灰动画播完（PLANT_DIE_TIMEOUT）那一帧魅惑当前格僵尸。
         * 一次性豆子走 TIMEOUT 不跑 cause_runs_deathrattle 门，故在此兜底；
         * 只对 TIMEOUT 生效，其它死法由 death_event_run 正常结算，避免重复。
         * 逆向 TowerDefensePlantHypnoBean.cs::Explode() 由 ExplodeComponent 在
         * Crumble 播完后调用（OnExplode），与此处时机一致。 */
        if (cause == PLANT_DIE_TIMEOUT) {
            PbDeathEvent hc = ev;
            battle_plant_death_event_try(world, fx, p, r, c, &hc);
        }
        break;
    case PB_DEATH_SUN_ALL:
        /* 太阳神咖啡豆：全场 WakeUp + 每株产阳光植物立刻结一次阳光 + 卡变 GOLD。
         * 与 death_event_run() 的同名分支保持同一口径。 */
        plant_wake_all(world);
        gold_mark_all_seeds(world, p->type);
        for (int rr = 0; rr < world->rows && rr < ROWS; rr++)
            for (int cc = 0; cc < COLS; cc++)
                for (int slot = 0; slot < TD_SLOT_COUNT; slot++) {
                    Plant *q = &world->plants[rr][cc][slot];
                    if (!q->used || q->type < 1 || q->type > TD_PLANT_COUNT) continue;
                    const TowerDefensePlantRow *d = &TD_PLANTS[q->type - 1];
                    if (d->produceInterval <= 0.0f || d->sunNum <= 0) continue;
                    battle_world_spawn_sun(world, cell_cx(cc), cell_cy(rr) - 10.0f, d->sunNum);
                }
        break;
    default:
        break;
    }
    (void)fx;
}
void battle_plants_cast_haste(Game *world) {
    BattlePlantsContext ctx={world,0}; cast_haste(&ctx);
}

/* v301：魔法树根被升级植物覆盖替换时，给那株升级植物挂 ×2 攻速。
 *
 * 【原作依据】MagicRoot 的 plant config（TowerDefensePlantMagicRoot.res）里
 *
 *     coverEvents = [ local://CoverAddBuff { buffList = [MagicRootHaste.tres] } ]
 *
 * 而 TowerDefensePlant.Cover(character) 的实现是
 *
 *     character.config.coverEvents[i].Execute(pos, this)
 *
 * —— `character` 是**被覆盖掉的那一株**（旧株），`this` 是新种上来的那株。
 * 也就是说：魔法树根**被替换**的那一刻，替换它的植物吃到 MagicRootHaste。
 * MagicRootHaste 自身：timeScaleValue=2.0、time=30.0、覆盖不叠加只续时
 * （`time = max(time, currentTime + config.time)`）。
 *
 * 【移植版怎么落地】本工程没有原作的 slot 字典 + CharacterReplace，但
 * 紫卡升级植物的「底座替换」语义完全等价：s_upgrade_base[] 里
 * PlantTallnutPS（原始钢刺果）的底座就是 { PlantPrimalNut, PlantMagicRoot }
 * （对应 pck 的 plantCover = [PlantPrimalNut, PlantMagicRoot]，图鉴文案
 * 「能够承载部分升级植物的神奇树根」）。battle_actions.c 在落位后会把那只
 * 底座 plant_destroy(REPLACE) 掉，等价于原作的 Cover —— 所以增益挂在那里。
 *
 * base_type 必须由调用方在 memset 之前抓下来：同槽底座（树根与钢刺果都占
 * GROUND 槽）会被 plant_place_init 的 memset 直接顶掉，事后已经读不到了。 */
void battle_plants_apply_magic_root_haste(Game *w, Plant *up, int base_type) {
    (void)w;
    if (!up || !up->used) return;
    if (base_type <= 0 || !pb_is_magic_root(base_type)) return;
    /* 原始实现对已有 buff 是「续到 currentTime + time」，不是简单覆盖；
     * 移植版一条 root_t 就是当前剩余时间，取较大值即等价。 */
    if (up->root_t < MAGIC_ROOT_HASTE_SEC) up->root_t = MAGIC_ROOT_HASTE_SEC;
}


/* ================= v127 种植落位后的统一入口 ==============================
 * 由 battle_actions.c 在「玩家种植成功」「关卡预置落位」两处调用。
 * 放在植物系统里是为了让睡眠 / 唤醒 / 金卡 / 促销豆共用同一份动作实现，
 * 动作层不需要知道这些规则。sd 为 NULL 表示没有卡（关卡预置）。
 */
void battle_plants_on_placed(Game *w, int r, int c, int slot, const Seed *sd) {
	if (!w) return;
	/* 金卡：原作 GOLD override 的 characterOverride.spawnEvent 里有
	 * SunCreate(num=50) + WakeUp。层数 = 叠加次数，阳光按层数累计。 */
	if (sd && sd->gold > 0)
		battle_world_spawn_sun(w, cell_cx(c), cell_cy(r) - 10.0f, 50 * sd->gold);

	Plant *p = (slot >= 0 && slot < TD_SLOT_COUNT &&
	            r >= 0 && r < w->rows && c >= 0 && c < COLS)
	           ? &w->plants[r][c][slot] : NULL;
	if (!p || !p->used) return;   /* 保龄球等无实体：只结算上面的卡效果 */

	/* 白天关卡里名单内蘑菇种下即睡（SleepComponent.daySleepValue）。
	 * v130：统一走 plant_apply_day_sleep，与变身/球落格/预置同一份规则。 */
	plant_apply_day_sleep(w, p);
	/* v214：骄阳豌豆射手落位即睡（不分昼夜，IZM 除外）。 */
	plant_apply_sungun_sleep(w, p);
	/* 金卡（GOLD override 的 spawnEvent 含 WakeUp，原作依据）：
	 * 只让「这一株新落位的角色」不入睡，不是唤醒场上已有蘑菇，
	 * 因此不经过 plant_wake_one，也不起唤醒补间。顺序必须在入睡之后。
	 * 这是「唤醒者必须在白名单内」规则里唯一保留的例外。 */
	if (sd && sd->gold > 0 && !battle_plants_dark_sleep(g_level,p->type)) p->asleep = 0;

	/* v141 反向（先有睡眠植物、后落咖啡）：这一株自己带 COFFEE(8) 时唤醒同格。
	 * 原作 AddCharacter -> ScheduleSleepEnvironmentRefresh() -> 同格睡眠植物的
	 * CanSleep() 因 HasCoffee 变 false -> Idle() + SleepExited()，也就是「阳光豆
	 * 一种上去蘑菇就醒」，且不需要等任何动画播完。
	 * 咖啡豆 / 促销豆 / 月神咖啡豆 physique = 0，不走这里 —— 它们只能靠自己的
	 * Explode()，所以与上面「化灰播完才唤醒」的时序不冲突（那是另一条路）。
	 * 金卡已在上一行把新株的 asleep 清掉，这里只作用于同格的既有角色。 */
	if (p->type >= 1 && p->type <= TD_PLANT_COUNT &&
	    (TD_PLANTS[p->type - 1].physiqueTypeFlags & PB_PHYS_COFFEE))
		plant_wake_cell(w, r, c, p);

	static int t_sale = -1;
	if (t_sale < 0) t_sale = pb_type_of_name("PlantCoffeebeanSale");
	/* 普通咖啡豆 / 太阳神咖啡豆**都不在这里**唤醒。原作顺序是：种下 ->
	 * ExplodeComponent 播 Crumble 崩解（咖啡豆 1.16667s、太阳神 2.08333s，
	 * 都要再 / timeScale 2.0）-> 播完 CompleteExplode() 才触发 OnExplode ->
	 * Coffeebean.Explode() 唤醒同格 / SunGodBean.Explode() 全场唤醒并结算
	 * 阳光 -> DestorySet 消失。
	 * 也就是「自己先化灰，再唤醒下面的植物」，不是落位瞬间。
	 * 这一段由 plant_update_one 的崩解计时（once_bean_crumble_time）在到点时
	 * 调 plant_destroy(PLANT_DIE_TIMEOUT) 实现，唤醒由销毁入口的
	 * battle_plants_death_wake_early() 负责 —— 化灰播完的那一帧先唤醒、再消失。 */
	/* 促销豆 PreSpawn（cs:58）：种下瞬间就对同格其它植物降价 + 唤醒，
	 * 与死亡时的 Explode 是同一段逻辑。 */
	if (p->type == t_sale && t_sale > 0) coffee_sale_effect(w, r, c, p);
	/* v131：表内「能力触发型」唤醒者（Apple.RunApple / CoffeeBlover.Run）。
	 * 移植版没有独立能力系统，近似到落位；v127 的 3 个豆子不在表内，
	 * 不会把降价 / 阳光结算再跑一遍。 */
	PbWakeRule wr;
	if (pb_wake_rule(p->type, &wr) && wr.on_place)
		wake_dispatch(w, r, c, p, wr.all);

	/* v307：荧光魅惑菇的落地共鸣。原作 _Ready 里 CallDeferred(AnnouncePlanted)，
	 * 效果是「全场同类（含这株新的）各打一发 MagicFlashBall」。放在所有
	 * 睡眠/唤醒结算之后 —— AnnouncePlanted 里的 TryFireFlash 会被 IsSleep()
	 * 挡掉，所以白天睡着的个体本来就不该发光。 */
	if (pb_is_hypno_light(p->type))
		battle_plants_hypno_light_announce(w, r, c);

	/* v320 磁力樱桃炸弹：落位当帧把 5x5 内携带铁器的僵尸连甲吸到身边
	 * 3x3（原作「种下后立即吸引，然后释放樱桃爆炸」）。放在最末尾 ——
	 * 吸引会改僵尸的行与 x，前面那些「同格唤醒 / 共鸣」判定不该看到
	 * 被吸过来的目标。只记数量，加伤在 explode_settle() 里结算。 */
	if (battle_plant_is_magnet_bomb(p->type))
		battle_plant_magnet_bomb_pull(w, p, r, c);
}
