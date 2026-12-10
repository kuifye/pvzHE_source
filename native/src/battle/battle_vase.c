/* battle_vase.c —— 破罐者 / Vasebreaker 玩法
 *
 * v286：关卡数据来自**原版逆向**
 *   PVZ-XPLAT-main/src/Lawn/Challenge.cpp::ScaryPotterPopulate()
 *   （GAMEMODE_SCARY_POTTER_1..9，见 td_vase_levels.h），
 * 不再是杂交版 pck 的 40 关。原版规则对应关系：
 *   ScaryPotterPlacePot()        -> VaseSpawn.packet（>0 植物 / <0 僵尸）
 *   ScaryPotterChangePotType(LEAF, 2) -> VASE_SHELL_PLANT（每关 2 个）
 *   ScaryPotterOpenPot()         -> vase_break()：种子罐出可用种子包、
 *                                  僵尸罐原地 AddZombieInRow()
 *   ScaryPotterIsCompleted()     -> vase_win()：无罐且场上无敌对僵尸
 * 砸开用木槌：本移植以 VASE_HAMMER_SEC 计时代替原版 REANIM_HAMMER。
 *
 * v287：补齐第 10 关「破罐者·无尽」(case GAMEMODE_SCARY_POTTER_ENDLESS)。
 *   ScaryPotterPlacePot(SCARYPOT_SUN) -> vase_break() 掉 1~3 枚阳光币
 *   aNumExtraGargantuars              -> vase_init_level() 按 vase_stage 换罐
 *   PuzzlePhaseComplete()             -> vase_next_stage() 原地换阵继续打
 * 原版每 10 轮给一次奖励币（移植无金币/巧克力/盆栽，用 100 阳光代替）。
 *
 * 与原创的两处**有意的移植差异**：
 *  1. 罐子只挡种植，不挡僵尸行走（本移植同样只查种植侧）。
 *  2. 通关瞬间不清场，因为结算演出仍要用场上的植物当背景。
 * 注：battle_render.c 里 Vase.reveal 的透视分支是杂交版遗留的可选效果，
 *     原版 9 关没有任何发光植物，reveal 恒 0，该分支恒不触发。
 */
#include <string.h>
#include "achievements.h"

#include "battle_vase.h"
#include "battle_actions.h"     /* v166：PreSpawn 预置物件 */
#include "vase_art_catalog.h"   /* v183：罐身可见矩形 VASE_ART_W/H */
#include "battle_geometry.h"
#include "battle_world.h"
#include "audio_sfx.h"
#include "orig/td_plant.h"
#include "orig/td_zombie.h"

/* v287：无尽换阵要重新铺罐，得把开局那次的关卡数据 / 场景 RNG 留住。
 * 与 battle_izm.c 的 s_cfg / s_fx 同一套路（单局只有一个战斗世界）。 */
static const VaseLevelData *s_cfg;
static unsigned int (*s_rnd)(void);
static int s_first_clear;
#define VASE_ENDLESS_AWARD_EVERY 10   /* 原版 PuzzleIsAwardStage() 的 goal=10 */

/* ---------------------------------------------------------------- 查表 ---- */

const VaseLevelData *vase_level(const char *name) {
    if (!name) return 0;
    for (int i = 0; i < VASE_LEVEL_COUNT; ++i)
        if (!strcmp(VASE_LEVELS[i].name, name)) return &VASE_LEVELS[i];
    return 0;
}

int vase_level_index(const char *name) {
    if (!name) return -1;
    for (int i = 0; i < VASE_LEVEL_COUNT; ++i)
        if (!strcmp(VASE_LEVELS[i].name, name)) return i;
    return -1;
}

int vase_is_mode(const char *name) {
    const VaseLevelData *cfg = vase_level(name);
    return cfg && !cfg->unsupported && cfg->vase_count > 0;
}

/* 原版 9 关没有割草机（ScaryPotter 关卡不给推车），僵尸进房即失败。
 * 移植版的推车是 battle_map 按地图给的，所以要让 battle_start 按这关的数据
 * 把 mower_alive 压掉；未登记的名字一律按 true（不影响普通关）。 */
int vase_mower_use(const char *name) {
    const VaseLevelData *cfg = vase_level(name);
    return cfg ? cfg->mower_use : 1;
}

/* ------------------------------------------------------------- 洗牌 ---- */
/* 洗牌：对标原版 TodPickFromWeightedGridArray() 的随机选格。
 * 原版铺罐时逐罐随机取一个未占用格；本移植改成对「格位 / 罐壳类型 /
 * 罐内容」三个列表各洗一次（顺序不可合并），统计意义上等价：每个罐拿到
 * 一个独立格位，2 个叶明牌壳由下面的内容类型配对保证只落在植物罐上。 */
static void shuffle_ints(int *v, int n, unsigned int (*random)(void)) {
    if (!random) return;
    for (int i = n - 1; i > 0; --i) {
        int j = (int)(random() % (unsigned int)(i + 1));
        if (j < 0 || j > i) continue;
        int t = v[i];
        v[i] = v[j];
        v[j] = t;
    }
}

/* 原作 list.Remove(value) 的语义：删掉**第一个**等于 value 的元素。 */
static int list_remove_first(int *v, int *n, int value) {
    for (int i = 0; i < *n; ++i) {
        if (v[i] != value) continue;
        for (int k = i; k + 1 < *n; ++k) v[k] = v[k + 1];
        --*n;
        return 1;
    }
    return 0;
}

/* --------------------------------------------------------------- 铺罐 ---- */

static Vase *vase_alloc(Game *world) {
    for (int i = 0; i < VASE_POOL_MAX; ++i)
        if (!world->vases[i].used) return &world->vases[i];
    return 0;
}

static void vase_put(Game *world, int row, int col, int shell, int packet) {
    if (row < 0 || row >= world->rows || col < 0 || col >= COLS) return;
    if (vase_index_at(world, row, col) >= 0) return;   /* 同格不叠罐 */
    Vase *v = vase_alloc(world);
    if (!v) return;
    memset(v, 0, sizeof(*v));
    v->used = 1;
    v->row = row;
    v->col = col;
    v->shell = shell;
    v->packet = packet;
    /* 原版 ScaryPotterPlacePot() 里 mSunCount = Rand(3)+1。 */
    if (packet == VASE_PACKET_SUN)
        v->sun_count = 1 + (int)(s_rnd ? s_rnd() % 3u : 0u);
}

int battle_vase_place(Game *world, int row, int col, int shell, int packet) {
    if (!world) return 0;
    if (row < 0 || row >= world->rows || col < 0 || col >= COLS) return 0;
    if (vase_index_at(world, row, col) >= 0) return 0;
    if (!vase_alloc(world)) return 0;
    vase_put(world, row, col, shell, packet);
    return 1;
}

void vase_init_level(Game *world, const VaseLevelData *cfg,
                     unsigned int (*random)(void)) {
    if (!world || !cfg) return;
    s_cfg = cfg;
    s_rnd = random;
    world->vase_endless = cfg->endless;
    /* 注意：vase_stage 不在这里归零 —— 无尽换阵也是走这个函数重铺，
     * 归零会把轮次抹掉。进关时由 battle_start() 的 memset(&g,0,...) 复位。 */
    world->vase_count = 0;
    world->vase_level_inited = 1;

    /* 通用 PreSpawn 落位（杂交版 40 关遗留的扩展点）。
     * 原版 9 关 pre_count 全部为 0，不会进入这个循环；保留结构供以后扩展。 */
    for (int i = 0; i < cfg->pre_count; ++i) {
        const VasePreplant *pp = &cfg->pre[i];
        if (pp->plant <= 0) continue;
        battle_actions_preplant(world, (int)pp->plant,
                                (int)pp->row - 1, (int)pp->col - 1);
    }

    int n = cfg->vase_count;
    if (n <= 0) return;
    if (n > VASE_POOL_MAX) n = VASE_POOL_MAX;

    int pos[VASE_POOL_MAX], typ[VASE_POOL_MAX], cnt[VASE_POOL_MAX];
    for (int i = 0; i < n; ++i) {
        pos[i] = i;
        typ[i] = cfg->vases[i].type;
        cnt[i] = cfg->vases[i].packet;
    }

    /* v287：原版 ENDLESS 的 aNumExtraGargantuars = ClampInt(stage/10, 0, 8)，
     * 普通僵尸 8-extra / 巨人 1+extra —— 总量恒 35。数据表存的是 stage=0
     * 的基底配方，这里按当前轮次把 extra 个普通罐直接换成巨人罐，再洗牌。 */
    if (cfg->endless && world->vase_stage > 0) {
        int extra = world->vase_stage / 10;
        if (extra > VASE_ENDLESS_EXTRA_CAP) extra = VASE_ENDLESS_EXTRA_CAP;
        for (int i = 0; i < n && extra > 0; ++i)
            if (cnt[i] == VASE_ENDLESS_PACKET_NORMAL) {
                cnt[i] = VASE_ENDLESS_PACKET_GARG;
                --extra;
            }
    }

    if (!cfg->shuffle) {
        /* 原作非洗牌分支：每罐按自己的格位 / 罐壳 / 内容直接落。 */
        for (int i = 0; i < n; ++i) {
            const VaseSpawn *s = &cfg->vases[i];
            vase_put(world, (int)s->row - 1, (int)s->col - 1, (int)s->type,
                     (int)s->packet);
        }
    } else {
        shuffle_ints(pos, n, random);
        shuffle_ints(typ, n, random);
        shuffle_ints(cnt, n, random);

        int pos_n = n, typ_n = n;
        for (int ci = 0; ci < n; ++ci) {
            if (pos_n <= 0) break;
            int pi = pos[--pos_n];              /* 原作：取 list3 的最后一个 */
            const VaseSpawn *s = &cfg->vases[pi];
            int content = cnt[ci];
            /* 内容类型：植物 1 / 僵尸 2 / 阳光罐与解析失败 0。
             * v287：阳光罐是普通问号壳，不能当僵尸明牌罐去配壳
             *（原版 ScaryPotterChangePotType(LEAF) 只从 SEED 罐里挑）。 */
            int ctype = (content == VASE_PACKET_SUN) ? 0
                      : (content > 0) ? 1 : (content < 0 ? 2 : 0);
            int shell;
            if (ctype && list_remove_first(typ, &typ_n, ctype)) {
                shell = ctype;                  /* 内容类型优先 */
            } else if (list_remove_first(typ, &typ_n, VASE_SHELL_NORMAL)) {
                shell = VASE_SHELL_NORMAL;      /* 其次普通罐（不明牌） */
            } else {
                if (typ_n <= 0) break;
                shell = typ[--typ_n];           /* 兜底：拿剩下的最后一个 */
            }
            vase_put(world, (int)s->row - 1, (int)s->col - 1, shell, content);
        }
    }

    int left = 0;
    for (int i = 0; i < VASE_POOL_MAX; ++i)
        if (world->vases[i].used) ++left;
    world->vase_count = left;
}

/* ------------------------------------------------------------- 查询 ---- */

/* v196：罐子的舞台矩形 —— 渲染 / 指针命中 / 锤子锚点的**唯一**来源。
 * 公式与原作 Lawn/GridItem.cpp:305 GridItem::DrawScaryPot() 对齐：
 *     罐身左上 = 格左上 + (-5, -15)，底边落在「格顶 + 86」，
 *     单帧 80x101（vase_art_catalog.h 已按 pck 量过）。
 * 旧实现把贴图底边贴 cell_bottom()：底边随地图格高漂移（前院夜间 101 /
 * 后院 87.2 / 屋顶 82），同一个罐子在每张地图上位置都不一样。
 * 这里改成「格顶 + 固定偏移」，与墓碑 / 植物共用 W2SX / W2SY / roof_dy。
 * roof_dy 是**世界单位**，必须在 W2SY 之前加。 */
void vase_pose(const Game *world, const Vase *v, VasePose *out) {
    /* v244：叠加用户实测的整体右下偏移（见 battle_vase.h 的 VASE_ART_NUDGE_*）。
     * 放在世界单位链路上，命中 / 锤子 / 罐口落地都跟着同一条线走。 */
    float wx = GRID_X + (float)v->col * CELL_W - VASE_ART_LEFT_INSET +
               VASE_ART_NUDGE_X;
    float wy = GRID_Y + (float)v->row * CELL_H - VASE_ART_TOP_INSET +
               VASE_ART_NUDGE_Y + roof_dy_col(world, v->col);
    out->x = W2SX(wx);
    out->y = W2SY(wy);
    out->w = (float)VASE_ART_W * WORLD_SCALE;
    out->h = (float)VASE_ART_H * WORLD_SCALE;
}

int vase_index_at(const Game *world, int row, int col) {
    if (!world) return -1;
    for (int i = 0; i < VASE_POOL_MAX; ++i) {
        const Vase *v = &world->vases[i];
        if (v->used && v->row == row && v->col == col) return i;
    }
    return -1;
}

int vase_blocks_cell(const Game *world, int row, int col) {
    return vase_index_at(world, row, col) >= 0;
}

int vase_remaining(const Game *world) {
    return world ? world->vase_count : 0;
}

const Vase *vase_swinging(const Game *world) {
    if (!world) return 0;
    for (int i = 0; i < VASE_POOL_MAX; ++i) {
        const Vase *v = &world->vases[i];
        if (v->used && v->hammer_t > 0.0f) return v;
    }
    return 0;
}

/* ------------------------------------------------------------- 砸罐 ---- */

int vase_try_break(Game *world, int row, int col) {
    if (!world || world->state != ST_PLAY) return 0;
    int idx = vase_index_at(world, row, col);
    if (idx < 0) return 0;
    Vase *v = &world->vases[idx];
    /* 原作 pressed 标记：同一只罐子挥锤期间再点无效。 */
    if (v->hammer_t > 0.0f) return 0;
    v->hammer_t = 0.0001f;
    /* 起锤音效，与木槌动画同帧（原版 PlayFoley(FOLEY_SWING)）。 */
    audio_sfx_play("Swing");
    return 1;
}

/* v183 指针命中：用与 draw_vases() 完全相同的几何找罐子。
 * v196：几何收进 battle_vase.h 的 vase_pose()，渲染 / 命中 / 锤子三处共用，
 * 不会再出现「看着点到了、判定在别处」。倒序遍历与渲染的「后画盖前画」一致，
 * 命中即起锤并消费这一下。 */
int vase_hit_pixel(Game *world, float sx, float sy) {
    if (!world || world->state != ST_PLAY) return 0;
    if (world->vase_count <= 0) return 0;
    for (int i = VASE_POOL_MAX - 1; i >= 0; --i) {
        const Vase *v = &world->vases[i];
        if (!v->used) continue;
        VasePose p;
        vase_pose(world, v, &p);
        if (sx < p.x || sx > p.x + p.w || sy < p.y || sy > p.y + p.h) continue;
        return vase_try_break(world, v->row, v->col);
    }
    return 0;
}

/* 砸开：内容落地。植物 → 一张免费的临时种子卡；僵尸 → 原地生成。 */
static void vase_break(Game *world, Vase *v, const VaseEffects *fx) {
    int packet = v->packet;
    int row = v->row;
    /* v196：先取几何再清 used —— 卡片从罐口弹出、僵尸在罐底生成，
     * 位置都跟着 vase_pose() 走，换地图不会差半格。 */
    VasePose pose;
    vase_pose(world, v, &pose);
    v->used = 0;
    v->hammer_t = 0.0f;
    if (world->vase_count > 0) --world->vase_count;

    /* 破罐音效（原版 ScaryPotterOpenPot() 同步播放）。 */
    audio_sfx_play("VaseBreaking");

    /* v287：原版 SCARYPOT_SUN 开罐按 mSunCount 逐枚 COIN_SUN 落地，
     * 横向错开 15 像素。移植没有独立金币种类，用 25 阳光币等价代替。 */
    if (packet == VASE_PACKET_SUN) {
        int count = v->sun_count;
        if (count < 1) count = 1;
        if (count > 3) count = 3;
        for (int i = 0; i < count; ++i)
            battle_world_spawn_sun(world, pose.x + 15.0f * (float)i,
                                   pose.y + pose.h * 0.35f, 25);
        return;
    }

    if (packet > 0) {
        /* 植物内容：免费一次性卡。位置取罐口、略微抬高（原作卡片从
         * 罐口弹出后受重力落地，本移植的 Packet 没有重力，直接摆在罐口）。 */
        if (packet <= TD_PLANT_COUNT) {
            /* Packet 的 y 是卡片**底边**（见 draw_packets），摆到罐底往上
             * 24 世界单位处，卡片上半截正好从罐口探出来。 */
            battle_world_spawn_packet(world, packet,
                                      pose.x + pose.w * 0.5f,
                                      pose.y + pose.h - S(24.0f),
                                      15.0f);
        }
    } else if (packet < 0) {
        /* 僵尸内容：原地生成并立刻苏醒（原作 wakeUp = true）。
         * v196：x 用罐身的落地点中心（pose 中线），不再用格心 —— 罐子本身
         * 相对格子有 -5 的水平偏移，僵尸从罐子里出来时脚点要和罐口对齐。 */
        int zt = -packet - 1;
        if (zt >= 0 && zt < TD_ZOMBIE_DEF_COUNT && fx && fx->spawn_zombie)
            fx->spawn_zombie(zt, row, pose.x + pose.w * 0.5f);
    }
}

/* ------------------------------------------------------------- 每帧 ---- */
/* v286：删掉杂交版 Godot「路灯花 3x3 照明让罐子变透明」的
 * LightDetectionComponent 复刻。原版的明牌是叶罐壳
 * (GRIDITEM_STATE_SCARY_POT_LEAF)，罐身直接画叶子提示「里面是植物」，
 * 不需要光照、也不需要 reveal 淡入淡出。原版 9 关没有任何发光植物，
 * 这条路径本就恒不触发。 */

void vase_tick(Game *world, float dt, const VaseEffects *fx) {
    if (!world || dt <= 0.0f) return;
    for (int i = 0; i < VASE_POOL_MAX; ++i) {
        Vase *v = &world->vases[i];
        if (!v->used) continue;

        if (v->hammer_t <= 0.0f) continue;
        v->hammer_t += dt;
        if (v->hammer_t >= VASE_HAMMER_SEC) vase_break(world, v, fx);
    }
}

/* ------------------------------------------------------------- 胜负 ---- */

int vase_win(const Game *world) {
    if (!world) return 0;
    if (world->vase_count > 0) return 0;
    return world->zombie_alive_count == 0;
}

/* ------------------------------------------------------------- 无尽 ---- */

int vase_endless(const Game *world) {
    return world && world->vase_endless;
}

/* 原版 I,Zombie / ScaryPotter 无尽每轮都是 Board::InitLevel() 整盘重来：
 * 旧盘上的植物、僵尸、子弹、掉落物全部消失，再按新的 mSurvivalStage
 * 重新 ScaryPotterPopulate()。这里照同口径整盘重置。
 * 调用点在 battle_world.c 的结算分支：只有「罐全砸开 + 场上无僵尸」才进。 */
void vase_next_stage(Game *world) {
    if (!vase_endless(world) || !s_cfg) return;

    /* 清场。顺序与 izm_next_stage() 一致：先清实体池，再清格子。 */
    for (int i = 0; i < ZOMBIE_COUNT; ++i) world->zombies[i].used = 0;
    for (int i = 0; i < BULLET_COUNT; ++i) world->bullets[i].used = 0;
    for (int i = 0; i < SUN_POOL_MAX; ++i) world->suns[i].used = 0;
    for (int i = 0; i < PACKET_POOL_MAX; ++i) world->packets[i].used = 0;
    for (int i = 0; i < VASE_POOL_MAX; ++i) world->vases[i].used = 0;
    for (int r = 0; r < GRID_MAX_ROWS; ++r)
        for (int c = 0; c < GRID_MAX_COLS; ++c)
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl)
                world->plants[r][c][sl].used = 0;
    world->zombie_alive_count = 0;
    world->vase_count = 0;

    world->vase_stage++;
    achievements_endless_round(1,world->vase_stage);
    /* 第一轮清掉 = 这一关算「通关」（之后继续循环，与原版一样没有终局）。 */
    if (world->vase_stage == 1) s_first_clear = 1;

    /* 原版 PuzzleIsAwardStage()：破罐者无尽每 10 轮掉一枚奖励币
     * （钻石 / 钱袋 / 巧克力 / 盆栽四选一）。移植没有这些币种，
     * 用一枚 100 阳光做等价的可见反馈。 */
    if (world->vase_stage % VASE_ENDLESS_AWARD_EVERY == 0)
        battle_world_spawn_sun(world, 400.0f, 160.0f, 100);

    /* 重铺（按新 stage 换巨人罐）。vase_init_level 不会归零 vase_stage。 */
    vase_init_level(world, s_cfg, s_rnd);
}

int battle_vase_take_first_clear(void) {
    int f = s_first_clear;
    s_first_clear = 0;
    return f;
}
