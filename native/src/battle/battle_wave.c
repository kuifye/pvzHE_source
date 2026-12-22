#include "battle_night_rules.h"
#include "battle_fog.h"
#include "battle_wave_spawn_rules.h"
#include <string.h>

#include "battle_wave.h"
#include "audio_sfx.h"
#include "audio_settings.h"
#include "battle_geometry.h"
#include "battle_roof_swap.h"  /* v343：屋顶关冰车 -> 篮球车 */
#include "battle_common.h"
#include "battle_world.h"   /* v81：波次墓碑生成事件 */
#include "gameplay/challenge_wave.h"  /* v129：挑战关动态池 / 事件出怪 */
#include "gameplay/challenge_balance.h" /* v245：挑战关出怪减半 / 压波 / 卡池补底座 */
#include "gameplay/wave_events.h"       /* v132：8 类波次事件 */
#include "orig/td_portal_levels.h"
#include "gameplay/lookstar_rules.h"
#include "battle_hammer.h"  /* v167：锤僵尸关的僵尸改从墓碑冒出 */
#include "battle_checkpoint.h"  /* v194：SURV_ST_* 与波次状态快照接口 */

/* All ordinary/dynamic/grave callbacks for one wave share this stack gate.
 * BattleWaveEffects are explicitly synchronous; no pointer escapes the block. */
typedef struct {
    const BattleWaveEffects *base;
    WaveSpawnPolicy policy;
    int night_wave;
} WaveSpawnGate;
static WaveSpawnGate *g_wave_spawn_gate;
static int wave_delays_witch(int type, int night_wave) {
    const TowerDefenseZombieDef *d = zdef_of(type);
    return battle_night_early_witch(d->name, d->behave & TD_ZBF_BUNGEE, night_wave);
}
static int wave_spawn_filtered(int type,int row,float x){
 WaveSpawnGate *g=g_wave_spawn_gate;
 if(!g || !wave_spawn_policy_allow(&g->policy,type,0) ||
    (g->night_wave && wave_delays_witch(type, g->night_wave))) return -1;
 return g->base->spawn_zombie(type,row,x);
}
static void wave_chapter_six_escort(Game *world, const TowerDefenseLevelConfig *level,
        const BattleWaveEffects *effects, uint64_t wave_start) {
    if (!battle_night_has_disco_escort(level->name, world->wave_idx + 1)) return;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        const Zombie *z = &world->zombies[i];
        if (!z->used || z->dying || z->hypno || z->night_frozen_arrival || z->generation <= wave_start ||
            battle_night_zombie_immune(zdef(z)->name, td_zombie_is_vehicle(zdef(z)))) continue;
        int type = effects->type_from_name("ZombieDiscoFire");
        effects->spawn_zombie(type,z->row,z->x + S(30.0f));
        return;
    }
}

static int wave_spawn_filtered_ex(int type,int row,float x,int hypno){
 WaveSpawnGate *g=g_wave_spawn_gate;
 if(!g || !wave_spawn_policy_allow(&g->policy,type,hypno) ||
    (!hypno && g->night_wave && wave_delays_witch(type, g->night_wave))) return -1;
 return g->base->spawn_zombie_ex?g->base->spawn_zombie_ex(type,row,x,hypno):g->base->spawn_zombie(type,row,x);
}

/* ==================== v166 生存模式（数据驱动重建）====================
 * v189 按原版生存改循环：一轮攻势清场后 **回到选卡界面**（Choose Your
 * Seeds），玩家重新选卡、场上植物/阳光/割草机/墓碑原样保留，确认后才继续
 * 下一轮。原版普通生存每 1 旗、困难与无尽每 2 旗结束一轮；这里按重建表的
 * 10 波 = 一轮映射：
 *   前半场(first 10) -> 回选卡 -> 后半场(second 10) -> [非无尽] 判胜
 *                                                  -> [无尽] 回选卡 -> 循环 second(+0.15 难度)
 * 本模块只负责「暂停出怪 + 发脉冲 + 回卷波表」，场景切换由 app.c 做：
 * battle_survival_round_end() 读出脉冲后 app 切 SCENE_PICK，玩家确认后
 * battle_survival_resume() 解除暂停。绝不在这层重置 Game 世界。 */
/* v194：SURV_ST_* 枚举移到 battle_checkpoint.h —— 断点续玩要把 stage
 * 写进存档，快照模块不能 include 本文件对应的 battle_wave.h（会拉进
 * 565KB 生存关静态表），所以三个常量由那个轻量头统一提供。 */
#define SURV_NEXT_ROUND_PREP_SEC 10.0f  /* 确认选卡后新一轮的准备时间 */
#define SURV_LOOP_SPAWN_CAP   1152   /* 一轮循环最多拷贝的 spawn 配置数（second 段 10 波，单波 <=36） */

static const SurvivalLevel *g_surv = NULL;
static TowerDefenseLevelConfig g_surv_cfg;            /* 可变副本：waveManager 指向 g_surv_wave */
static int    g_surv_first;                           /* 前半场波数 */
static int    g_surv_stage;
static int    g_surv_loop;                            /* 无尽循环轮次（0 = 首轮） */
static int    g_surv_round_end;                       /* 一轮清空 -> app 回选卡（读一次即清） */
static int    g_surv_resume_pending;                  /* 玩家确认选卡 -> 下一帧重置波次节奏 */
static float  g_surv_gate_until;                      /* 新一轮首波最早发出的 world->t */
static int    g_surv_first_clear;                     /* 无尽档首轮 20 波清空后置 1，app 读后清 */
static TowerDefenseLevelWaveConfig  g_surv_wave[64];
static TowerDefenseLevelSpawnConfig g_surv_loop_spawn[SURV_LOOP_SPAWN_CAP];

/* ==================== v212：Level1_5 出怪对齐原版 1-5 ====================
 * 数据源：`pvz原版、杂交版github代码参考/reverse_engineering/另一个杂交版本
 * 逆向参考/pvz引擎源码_原版反编译`（原版 PvZ1 引擎反编译，下称"原版"）。
 *
 * 原版 1-5 的波次不是手工表，而是算法生成（Lawn/Board.cpp:760-900）：
 *   mNumWaves   = gZombieWaves[4]        = 8      (Challenge.cpp:39)
 *   ZombiePoints = aWave / 3 + 1                  (首次冒险模式)
 *   旗帜波       = aWave % GetNumWavesPerFlag() == n-1
 *                  GetNumWavesPerFlag() 在「首次冒险 且 波数<10」时返回 mNumWaves
 *                  → 8 波只有**最后一波**是大波
 *   旗帜波额外   = min(points,8) 只普通 + 1 只旗帜，点数 ×2.5
 *   僵尸价值     = 普通 1 / 路障 2 / 旗帜 1
 *   可用种类     = gZombieAllowedLevels 第 5 关（idx 4）
 *                  → 只有 NORMAL / FLAG / TRAFFIC_CONE
 *                    （撑杆、铁桶、铁门在第 5 关都是 0 = 未解锁）
 *
 * 逐波点数 → 本表：
 *   W1 1点 → 普通×1        W5 2点 → 路障×1
 *   W2 1点 → 普通×1        W6 2点 → 普通×2
 *   W3 1点 → 普通×1        W7 3点 → 普通×1 + 路障×1
 *   W4 2点 → 普通×2        W8 7点 → 普通×4 + 路障×1 + 旗帜×1（大波）
 * 合计 16 只（19 点），其中旗帜 1 只。
 *
 * 对比改造前：14 波、约 172 只，且带撑杆/铁桶/铁门 —— 波次量约为原版 10 倍，
 * 种类也远超第 5 关应有的解锁进度。这就是"1-5 打起来不像第 5 关"的根因。
 *
 * ⚠ td_levels_data.h 是 tools/gen_levels.py 从 pck 生成的（头注释写明勿手改），
 *   直接改会被下次重新生成覆盖，所以用运行期覆盖表 + 函数短路，
 *   与 v211 的 conveyor_level_config() 同一手法。想回退删掉
 *   level_wave_manager() 里那一行分支即可。 */
/* v362（用户 2026-12-03）：1-5 出怪量整体翻倍，并把路障系里约 1/3 换成铁桶。
 *   · 普通 116 -> 232，路障系 34 -> 68（其中 23 只改成 ZombieNormalBucket），
 *     战斗单位合计 150 -> 300，正好一倍；末波手工 Flag 按「一个大波一只」收敛为 1 只
 *     （旗子不算战斗单位，也不参与「路障换铁桶」）。
 *   · 铁桶按「每波路障数的 1/3 四舍五入」分配：4->1、8->3、12->4，
 *     合计 23/68 = 33.8%，落在三分之一。
 *   · ZombieNormalBucket 是 ZombieNormal 的别名 + "bucket" 护甲层
 *     （td_packet.h:157），原表 L1_5_W4~W12 本来就在用，渲染链完整。
 *   · 波数、旗帜间隔（13 = 只有末波大波）、血量阈值全部保持 v212 口径不变。 */
static const TowerDefenseLevelSpawnConfig g_l15_w1[] = { { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig g_l15_w2[] = { { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig g_l15_w3[] = { { "ZombieNormal", -1, 4 } };
static const TowerDefenseLevelSpawnConfig g_l15_w4[] = { { "ZombieNormal", -1, 12 } };
static const TowerDefenseLevelSpawnConfig g_l15_w5[] = { { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig g_l15_w6[] = { { "ZombieNormal", -1, 12 } };
static const TowerDefenseLevelSpawnConfig g_l15_w7[] = { { "ZombieNormal", -1, 8 }, { "ZombieNormalCone", -1, 3 }, { "ZombieNormalBucket", -1, 1 } };
static const TowerDefenseLevelSpawnConfig g_l15_w8[] = { { "ZombieNormal", -1, 24 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig g_l15_w9[] = { { "ZombieNormal", -1, 28 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig g_l15_w10[] = { { "ZombieNormal", -1, 32 }, { "ZombieNormalCone", -1, 5 }, { "ZombieNormalBucket", -1, 3 } };
static const TowerDefenseLevelSpawnConfig g_l15_w11[] = { { "ZombieNormal", -1, 32 }, { "ZombieNormalCone", -1, 8 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig g_l15_w12[] = { { "ZombieNormal", -1, 36 }, { "ZombieNormalCone", -1, 8 }, { "ZombieNormalBucket", -1, 4 } };
static const TowerDefenseLevelSpawnConfig g_l15_w13[] = { { "ZombieNormal", -1, 36 }, { "ZombieNormalCone", -1, 8 }, { "ZombieNormalBucket", -1, 4 }, { "ZombieFlag", -1, 1 } };
static const TowerDefenseLevelWaveConfig g_l15_waves[] = {
    { g_l15_w1, sizeof(g_l15_w1)/sizeof(g_l15_w1[0]), 0 },
    { g_l15_w2, sizeof(g_l15_w2)/sizeof(g_l15_w2[0]), 0 },
    { g_l15_w3, sizeof(g_l15_w3)/sizeof(g_l15_w3[0]), 0 },
    { g_l15_w4, sizeof(g_l15_w4)/sizeof(g_l15_w4[0]), 0 },
    { g_l15_w5, sizeof(g_l15_w5)/sizeof(g_l15_w5[0]), 0 },
    { g_l15_w6, sizeof(g_l15_w6)/sizeof(g_l15_w6[0]), 0 },
    { g_l15_w7, sizeof(g_l15_w7)/sizeof(g_l15_w7[0]), 0 },
    { g_l15_w8, sizeof(g_l15_w8)/sizeof(g_l15_w8[0]), 0 },
    { g_l15_w9, sizeof(g_l15_w9)/sizeof(g_l15_w9[0]), 0 },
    { g_l15_w10, sizeof(g_l15_w10)/sizeof(g_l15_w10[0]), 0 },
    { g_l15_w11, sizeof(g_l15_w11)/sizeof(g_l15_w11[0]), 0 },
    { g_l15_w12, sizeof(g_l15_w12)/sizeof(g_l15_w12[0]), 0 },
    { g_l15_w13, sizeof(g_l15_w13)/sizeof(g_l15_w13[0]), 0 },
};
/* One flag wave at the end of the 13-wave tutorial. */
static const TowerDefenseLevelWaveManagerConfig g_l15_wm = {
    "ZombieFlagCone", 13.0f, 0.2500f, 0.3000f, 6.0f, 10.0f, 20.0f,
    g_l15_waves, sizeof(g_l15_waves)/sizeof(g_l15_waves[0])
};

/* ==================== v227：第一章 4 个长关压缩（方案 A）====================
 * 维护者 2026-11-12 拍板：「第一章哪些关卡有 15 波以上的，压一下」→ 方案 A：
 * 压到 14~15 波、删「纯重复波」，不合并波、不砍关卡数。
 *
 * ⚠ 之前对话里说的「4 个 20/21 波长关」是记错了：td_levels_data.h 里第一章
 *   最长就是 Level1_15 的 18 波，其余长关 L1_8 / L1_12 / L1_14 都是 15 波
 *   （20 / 21 波是第 3 章以后的常见波数）。这里按实际数据落地：
 *      Level1_8   —— v233 已摘出本表（见下），改回「直接手改源表 15 -> 9」
 *      Level1_12  15 -> 14   删 W10（9 只，整关唯一在中段回落的近重复弱波；
 *                            W12 与它只差 1 只彩球气球）
 *      Level1_14  15 -> 14   删 W12（W11/W12/W13 三波都是 12 只，彼此只差 2 只）
 *      Level1_15  18 -> 15   删 W2（与 W1 完全相同）、W11（与 W8 完全相同，
 *                            只是 spawn 顺序不同）、W12（与 W9 近重复）
 *   L1_10 只有 14 波且是传送带关，v227 当时不动；**v234 起另立一条
 *   「线性压缩」覆盖**（14 -> 10），见下方 v234 段，不走本表的索引裁剪。
 *
 * ⚠ v233：**Level1_8 已从本表摘出**。维护者要求把 1-8 直接砍到 9 波并逐波重排
 *   出怪（W3 普通 -2、每波路障 -1、第 9 波前多彩气球 ≤1 且终波 2 个），
 *   这是「按波改数值」而不是「删重复波」，运行期索引裁剪表达不了，所以
 *   改成直接手改 td_levels_data.h（源表 15 -> 9，总表 waveCount=9）。
 *   本表若继续留着 L1_8，keep 索引会越过只有 9 项的新波表 —— 必须一起摘掉。
 *   （v227「原表勿手改」的约束只对 L1_12/14/15 仍然有效。）
 *
 * ⚠ 数据表不动：td_levels_data.h 头注释写明「自动生成，勿手改」，且
 *   tools/gen_levels.py 已停用（现有数据包含手工调整，禁止覆盖）。沿用 v212
 *   L1_5 的运行期覆盖手法 —— 这里只保留「原波表索引」，spawn 数组仍指向
 *   原表，零拷贝；其余字段（旗子 / 血量阈值 / 出怪列）从原表整体照抄。
 *
 * ⚠ flagWaveInterval 是「每几波一个大波」（本文件 :429 / :565 与
 *   wave_next_interval()），删波后要重新对一遍，四关一律**照抄原值**：
 *      L1_8/12/14 原值 7，新波数 14 正好整除 —— 第 7 波大波、第 14 波
 *        既是旗帜波又是终波，与 v212 L1_5（8 波 / 8 波一旗，末波即大波）
 *        同一个口径；`hold_final` 优先出 FINAL 字幕。
 *      L1_15 原值 10，原表 18 波时第 10 波大波、末波 18 靠 `hold_final`
 *        单独出终波字幕（本来就不整除）。压到 15 波后第 10 波仍是旗帜波、
 *        末波 15 仍是纯终波，节奏完全不变。**别为了「整除」把它改成 5**：
 *        那会凭空多插两面旗（第 5 / 15 波），波数少了却变难变长。
 *
 * ⚠ 凡是读波数 / 遍历波表的地方都必须走 level_wave_manager()（见
 *   battle_level_override.h 的警告）：battle_wave.c / battle_world.c 判胜 /
 *   battle_render.c HUD / battle_entry_preview.c 入场预览 /
 *   battle_checkpoint.c 存档波数，v212 已全部接上，本轮没有新增漏点。
 *   旧存档按新波数恢复，若存档 wave_idx 已超过新波数会直接判胜 —— 第一章
 *   中途升级的存档重打该关即可，不额外加兼容分支。
 */
typedef struct {
    const char *name;
    const unsigned char *keep;   /* 原波表的 0-based 索引，按时间顺序 */
    int count;
    int flag_step;
} Ch1WaveTrim;

/* 每项 = 原波号 - 1；删掉的波在上面逐条点名。 */
static const unsigned char g_ch1_keep_1_12[] = {
     0, 1, 2, 3, 4, 5, 6, 7, 8,                    /* W1..W9  */
    10, 11, 12, 13, 14                               /* W11..W15 */
};
static const unsigned char g_ch1_keep_1_14[] = {
     0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,              /* W1..W11 */
    12, 13, 14                                        /* W13..W15 */
};
static const unsigned char g_ch1_keep_1_15[] = {
     0,                                                /* W1      */
     2, 3, 4, 5, 6, 7, 8, 9,                         /* W3..W10 */
    12, 13, 14, 15, 16, 17                            /* W13..W18 */
};

static const Ch1WaveTrim g_ch1_trims[] = {
    { "Level1_12", g_ch1_keep_1_12, 14, 7 },
    { "Level1_14", g_ch1_keep_1_14, 14, 7 },
    { "Level1_15", g_ch1_keep_1_15, 15, 10 },
};

/* 覆盖结果缓冲。每次调用按当前 lv 重填（幂等），不缓存 —— 一局只有一个
 * 关卡，但生存模式会复用 g_surv_cfg 的地址并改写 waveManager，缓存会串味。 */
static TowerDefenseLevelWaveConfig g_ch1_trim_wave[20];
static TowerDefenseLevelWaveManagerConfig g_ch1_trim_wm;

static const Ch1WaveTrim *ch1_wave_trim(const char *name) {
    if (!name) return NULL;
    for (unsigned i = 0; i < sizeof(g_ch1_trims) / sizeof(g_ch1_trims[0]); ++i)
        if (!strcmp(name, g_ch1_trims[i].name)) return &g_ch1_trims[i];
    return NULL;
}

/* ==================== v234：Level1_10 传送带关线性压缩 14 -> 10 ====================
 * 维护者 2026-11-12：「1-10传送带线性压缩成10波」。
 *
 * 「线性」= 把 14 个波次看作等距时间轴上的 14 个采样点，**等距重采样**
 * 成 10 个点，而不是 v227 那样挑重复波删、也不是把相邻波合并成一波：
 *     keep[i] = round( i * (N-1) / (M-1) )   N=14, M=10
 *            = [0,1,3,4,6,7,9,10,12,13]      (0-based)
 * 即 1-based 保留 W1 W2 W4 W5 W7 W8 W10 W11 W13 W14，每三波删一波
 * （W3 / W6 / W9 / W12）。首波与终波都保留，强度曲线仍是原来那条
 * 近似线性递增的曲线；合并相邻波会把它变成阶梯（末两波会叠成 49 只），
 * 与「线性压缩」不符，故不采用。
 *
 * 旗子节奏同样线性缩放：原 14 波 / flagWaveInterval=10 -> 只有第 10 波
 * 一面旗；10 波按 10*10/14 = 7.14 -> 7，第 7 波一面旗，且 keep[6]=9
 * 正好是原第 10 波的内容，旗帜波的相对位置（70% vs 71%）与内容都对得上。
 * ⚠ 照抄 10 会让末波同时是旗帜波与终波（终波字幕吞掉大波号角）；
 * ⚠ 改成 5 会凭空插出第 5 / 第 10 两面旗（v227 已有过这个教训）。
 *
 * ⚠ 数据表不动：td_levels_data.h 头注释写着「自动生成，勿手改」。v233 起
 *   个别关卡获准直接手改源表，但本关仍走运行期覆盖（沿用 v212 / v227 的
 *   手法，spawn 数组仍指向原表、零拷贝），免得与关卡数值调整互相覆盖。
 * ⚠ 传送带出卡是按秒计时（conveyor_spawn_interval），与波数无关；
 *   Level1_10 的 conveyor event_count=0，压波不会漏发大波追加卡。
 * ⚠ 事件表里 Level1_10 的墓碑 / 冒僵尸波号是 17/18/19（0-based），
 *   原表 14 波时就已越界、从未触发，压到 10 波后同样不触发，无需映射。
 * ⚠ 生存模式关卡名不含 Level1_10（td_survival_levels.h），不会误命中。
 *
 * 回退：删掉 level_wave_manager() 里 Level1_10 那一段分支即可。
 */
#define L1_10_SRC_WAVES 14
#define L1_10_DST_WAVES 10
#define L1_10_FLAG_STEP 7   /* round(10 * 10 / 14) */

static TowerDefenseLevelWaveConfig g_l1_10_wave[L1_10_DST_WAVES];
static TowerDefenseLevelWaveManagerConfig g_l1_10_wm;

/* 通用「线性重采样」：src 的 n_src 波等距压成 n_dst 波。任何前置条件
 * 不满足都返回 NULL，由调用方整关回落原表，绝不发表错位波。 */
static const TowerDefenseLevelWaveManagerConfig *
wave_linear_resample(const TowerDefenseLevelWaveManagerConfig *src,
                     int n_src, int n_dst, int flag_step,
                     TowerDefenseLevelWaveConfig *buf, int buf_cap,
                     TowerDefenseLevelWaveManagerConfig *wm_buf) {
    if (!src || !src->wave || !buf || !wm_buf) return NULL;
    if (n_src <= n_dst || n_dst < 2 || n_dst > buf_cap) return NULL;
    /* 原表被后续关卡调整改短 / 生成器重跑时，宁可回落也不要发错位波。 */
    if (src->waveCount != n_src || flag_step <= 0) return NULL;
    for (int i = 0; i < n_dst; ++i) {
        /* 整数版 round(i*(n_src-1)/(n_dst-1))，与 Python 侧自检同一公式。 */
        int idx = (i * (n_src - 1) + (n_dst - 1) / 2) / (n_dst - 1);
        if (idx < 0 || idx >= n_src) return NULL;
        buf[i] = src->wave[idx];
    }
    *wm_buf = *src;
    wm_buf->wave = buf;
    wm_buf->waveCount = n_dst;
    wm_buf->flagWaveInterval = (float)flag_step;
    return wm_buf;
}

/* ==================== v245：挑战关整体平衡（出怪减半 + 波数压缩）============
 * 用户 2026-11-12：「把所有挑战关卡的出怪量都减半，波次压缩 1/4」。
 *
 * 只覆盖 CHALLENGE_LEVELS（名字前缀 Challenge_Level）。主线 / 小游戏 /
 * 生存 / 砸罐子一律不碰，chb_src_wave() 在非挑战关是恒等映射。
 *
 * 波表变换放在 level_wave_manager() 里，因为出怪 / 判胜 / HUD / 存档 /
 * 入场预览五处读波数都统一走这个入口（v212 起的纪律）。
 * spawn 数组必须**深拷贝**：num 是 const 数据，减半只能在副本上改；
 * 生成表里「1413 个内容相同的只读数组」的去重关系在运行期副本上自然
 * 消失，语义不变。缓冲按实测上限定长（147 关 / 最大 60 波 / 单波最多
 * 23 条 spawn），任一前置条件不满足整关回落原表，绝不发错位波。
 *
 * ⚠ 压波后按 (level->name, wave_idx) 索引的事件表会错位：
 *   wave_events_fire / challenge_grave_events / challenge_wave_plan /
 *   battle_world_apply_grave_events / battle_world_grave_spawn_plan
 * 全部改用 battle_wave_source_index(world->wave_idx) 查**原表波号**。被删掉的原波
 * 其事件不再触发（那波内容本来也没了），保留波的事件仍在对得上内容的
 * 那一波触发。传送带 AddPacket 仍按新波号 + 缩放后的大波节奏走，不映射。
 *
 * 回退：删掉 level_wave_manager() 里 v245 那一段，以及发波段的 ev_wave
 * 替换与两处 chb_halve 即可，生成表不受影响。
 */
#define CHB_MAX_WAVES 64
#define CHB_MAX_SPAWN 32
static TowerDefenseLevelSpawnConfig g_chb_spawn[CHB_MAX_WAVES][CHB_MAX_SPAWN];
static TowerDefenseLevelWaveConfig  g_chb_wave[CHB_MAX_WAVES];
static TowerDefenseLevelWaveManagerConfig g_chb_wm;
static int         g_chb_keep[CHB_MAX_WAVES];
static const char *g_chb_level_name;
static int         g_chb_active, g_chb_n_dst;

static const TowerDefenseLevelWaveManagerConfig *chb_build(const TowerDefenseLevelConfig *lv) {
    const TowerDefenseLevelWaveManagerConfig *src = &lv->waveManager;
    int n = src->waveCount;
    /* 同一关每帧都会查 wm，命中缓存直接复用，不重建。 */
    if (g_chb_active && g_chb_level_name && lv->name &&
        !strcmp(g_chb_level_name, lv->name)) return &g_chb_wm;
    g_chb_level_name = lv->name;
    g_chb_active = 0;
    if (n < 2 || n > CHB_MAX_WAVES || !src->wave) return NULL;
    int m = chb_dst_waves(n);
    if (m > n) return NULL;
    for (int i = 0; i < m; ++i) {
        int idx = chb_src_wave_of(i, n, m);
        if (idx < 0 || idx >= n) return NULL;
        const TowerDefenseLevelWaveConfig *w = &src->wave[idx];
        int sc = w->spawnCount;
        if (sc < 0 || sc > CHB_MAX_SPAWN) return NULL;
        g_chb_keep[i] = idx;
        g_chb_wave[i] = *w;                    /* dynamicPlantfood 指针照抄 */
        g_chb_wave[i].spawn = g_chb_spawn[i];
        g_chb_wave[i].spawnCount = sc;
        for (int k = 0; k < sc; ++k) {
            g_chb_spawn[i][k] = w->spawn[k];
            g_chb_spawn[i][k].num = chb_halve(w->spawn[k].num);  /* 出怪量减半 */
            /* v317：鬼影魅惑菇挑战 1-6 在减半基础上再薄 1/3。 */
            g_chb_spawn[i][k].num = chb_d12_thin(lv->name, g_chb_spawn[i][k].num);
            /* v319：整体再降 1/4；Diamond7_2 另再减半。 */
            g_chb_spawn[i][k].num = chb_extra_thin(lv->name, g_chb_spawn[i][k].num);
        }
    }
    g_chb_wm = *src;
    g_chb_wm.wave = g_chb_wave;
    g_chb_wm.waveCount = m;
    /* 大波节奏线性缩放：照抄原 interval 会让压波后的末段等不到旗帜波。 */
    int step = (int)(src->flagWaveInterval * (float)m / (float)n + 0.5f);
    if (step < 1) step = 1;
    g_chb_wm.flagWaveInterval = (float)step;
    g_chb_n_dst = m;
    g_chb_active = 1;
    return &g_chb_wm;
}

/* 压缩后波号 -> 原表波号；未启用映射时恒等（主线零回归）。 */
int battle_wave_source_index(int idx) {
    if (g_chb_active && idx >= 0 && idx < g_chb_n_dst) return g_chb_keep[idx];
    return idx;
}

/* ==================== v298：戴夫后院（第三章）蹦极 -> 多彩气球 ============
 * 用户 2026-11-15：「戴夫后院有两个版本，白天和夜晚。都一样把蹦极改成
 * 多彩气球」。第三章 Dave3_01..05 走 DaveHighlandDay（白天），
 * Dave3_06..10 走 DaveHighlandNight（夜晚）；两者在
 * app.c::order_prepare() 里复用内容库 Level5_1..10 的波表，那 10 张表
 * 合计 46 处 ZombieBungi。
 *
 * 为什么不直接改数据、也不只改出怪点：
 *   - td_levels_data.h 的 L5_*_W 数组是共享内容库，主线第五章与 Dave6_*
 *     仍在引用，全局替换会波及其它章节（生成器已停用，也别重跑）。
 *   - 波表被出怪 / 入场预览 / 草耙预读 / boss 判定 / HUD 波数 / 判胜 /
 *     存档同时读取；项目自 v212 起统一收敛到 level_wave_manager()
 *     （见 battle_level_override.h 的警告），在这里覆盖才零漏点。
 *
 * 做法：按关卡名做运行期深拷贝，波结构与 line/num 一字不动，只把
 * spawn 里名字为 ZombieBungi 的指针换成 ZombieBalloonColour；
 * 波数 / 旗帜节奏 / dynamicPlantfood 全部照抄。
 * ZombieBalloonpult（气球投手）不是蹦极，名字带 Balloon 但不替换。
 * 缓冲按实测上限定长（Level5_1..10 最多 21 波、单波最多 9 条 spawn），
 * 任一前置条件不满足整关回落原表，绝不发错位波。
 *
 * 回退：删掉 level_wave_manager() 末尾的 d3_build() 分支即可。
 */
#define D3_MAX_WAVES 24
#define D3_MAX_SPAWN 12
static TowerDefenseLevelWaveConfig  g_d3_wave[D3_MAX_WAVES];
static TowerDefenseLevelSpawnConfig g_d3_spawn[D3_MAX_WAVES][D3_MAX_SPAWN];
static TowerDefenseLevelWaveManagerConfig g_d3_wm;
static const char *g_d3_level_name;
static int g_d3_active;

/* 只认第三章的 Dave3_01..10 —— 正好覆盖白天 1..5 / 夜晚 6..10 两版。
 * 不按 map 判定，免得将来别处复用这两张地图时被意外带上。 */
static int d3_is_highland(const TowerDefenseLevelConfig *lv) {
    const char *s = (lv && lv->name) ? lv->name : "";
    if (strncmp(s, "Dave3_", 6)) return 0;
    if (s[6] < '0' || s[6] > '9' || s[7] < '0' || s[7] > '9' || s[8]) return 0;
    int n = (s[6] - '0') * 10 + (s[7] - '0');
    return n >= 1 && n <= 10;
}

/* v299：第三章戴夫后院的出怪名单改写（在 v298 运行期深拷贝之上）。
 *   ZombieBungi      -> ZombieBalloonColour   （v298：蹦极改多彩气球）
 *   ZombieHypnotist  -> 整条剔除              （用户 2026-11-15：去掉催眠蹦极）
 *   其它 Gargantuar  -> ZombieGargantuar      （只出普通巨人，降低难度）
 * 剔除必须真的从 spawn 数组里拿掉，不能只把 num 设 0：入场预览的
 * add_preview_type() 按条目加权、不看 num，留着条目预览里还是会显示。 */
static int d3_skip_zombie(const char *nm) {
    return nm && !strcmp(nm, "ZombieHypnotist");
}

static const char *d3_map_zombie(const char *nm) {
    if (!nm) return nm;
    if (!strcmp(nm, "ZombieBungi")) return "ZombieBalloonColour";
    if (strstr(nm, "Gargantuar") && strcmp(nm, "ZombieGargantuar"))
        return "ZombieGargantuar";
    return nm;
}

/* v319（用户 2026-11-17）：「第三章最后一关，也就是 3-10，出怪量减少三分之一」。
 *
 * 3-10 = Dave3_10。第三章在 app.c::order_prepare() 里是 Dave3_01..10 这十张卡
 * （order_prepare 把 Dave3_10 映射到内容库 Level5_10 的波表，并改写 name），
 * 所以判定只能认**运行期关卡名 Dave3_10**：Level5_10 自己还是第七章的一张卡，
 * 按表名判会连它一起削。
 *
 * 只缩每条 spawn 的 num（每波每种僵尸的只数）：波数 / 旗帜节奏 / 大波追加 /
 * dynamicPlantfood / 僵尸种类全部照抄。缩 num 只让单波更薄，不会让某种僵尸
 * 消失，也不影响入场预览的种类清单（预览按条目加权、不看 num）。
 * 取值 floor(num * 2/3)，num<=1 原样，算完为 0 时兜到 1 —— 与 chb_halve()
 * 「取整后至少 1 只」同一口径。
 */
static int d3_cut_third(int num) {
    if (num <= 1) return num;
    int v = num * 2 / 3;
    return v < 1 ? 1 : v;
}

static const TowerDefenseLevelWaveManagerConfig *d3_build(const TowerDefenseLevelConfig *lv) {
    const TowerDefenseLevelWaveManagerConfig *src = &lv->waveManager;
    /* 同一关每帧都会查 wm，命中缓存直接复用，不重建（同 v245 chb_build）。 */
    if (g_d3_active && g_d3_level_name && lv->name &&
        !strcmp(g_d3_level_name, lv->name)) return &g_d3_wm;
    g_d3_level_name = lv->name;
    /* v319：只有 3-10 缩出怪量，其余 Dave3_* 照旧（见上方 d3_cut_third 注释）。 */
    const int is_310 = lv->name && !strcmp(lv->name, "Dave3_10");
    g_d3_active = 0;
    int n = src->waveCount;
    if (n < 1 || n > D3_MAX_WAVES || !src->wave) return NULL;
    for (int i = 0; i < n; ++i) {
        const TowerDefenseLevelWaveConfig *w = &src->wave[i];
        int sc = w->spawnCount;
        if (sc < 0 || sc > D3_MAX_SPAWN) return NULL;
        if (!w->spawn && sc > 0) return NULL;
        g_d3_wave[i] = *w;
        g_d3_wave[i].spawn = g_d3_spawn[i];
        int out = 0;
        for (int k = 0; k < sc; ++k) {
            const char *nm = w->spawn[k].zombie;
            if (d3_skip_zombie(nm)) continue;
            g_d3_spawn[i][out] = w->spawn[k];
            g_d3_spawn[i][out].zombie = d3_map_zombie(nm);
            if (is_310) g_d3_spawn[i][out].num = d3_cut_third(g_d3_spawn[i][out].num);
            ++out;
        }
        g_d3_wave[i].spawnCount = out;
    }
    g_d3_wm = *src;
    g_d3_wm.wave = g_d3_wave;
    g_d3_active = 1;
    return &g_d3_wm;
}

static TowerDefenseLevelWaveConfig s_dave6_10_waves[25];
static TowerDefenseLevelWaveManagerConfig s_dave6_10_manager;

/* Materialize chapter six additions in the same table the scheduler and
 * entry preview read. The source waves are immutable for the selected level. */
#define DAVE6_MAX_WAVES 64
#define DAVE6_MAX_SPAWN_GROUPS 34
static const TowerDefenseLevelWaveManagerConfig *wave_with_frozen_arrivals(
        const TowerDefenseLevelConfig *level, const TowerDefenseLevelWaveManagerConfig *src) {
    if (!battle_night_has_frozen_arrivals(level) || !src->wave ||
        src->waveCount <= 0 || src->waveCount > DAVE6_MAX_WAVES) return src;

    static const TowerDefenseLevelConfig *cached_level;
    static const TowerDefenseLevelWaveConfig *cached_source;
    static TowerDefenseLevelWaveManagerConfig manager;
    static TowerDefenseLevelWaveConfig waves[DAVE6_MAX_WAVES];
    static TowerDefenseLevelSpawnConfig groups[DAVE6_MAX_WAVES][DAVE6_MAX_SPAWN_GROUPS];
    static const TowerDefenseLevelSpawnConfig arrivals[] = {
        { "ZombieNormal", WAVE_SPAWN_LINE_FROZEN, 8 },
        { "ZombieImp", WAVE_SPAWN_LINE_FROZEN, 4 }
    };
    const int extra = sizeof(arrivals) / sizeof(arrivals[0]);
    if (cached_level == level && cached_source == src->wave &&
        manager.waveCount == src->waveCount) return &manager;
    for (int i = 0; i < src->waveCount; ++i) {
        const TowerDefenseLevelWaveConfig *wave = &src->wave[i];
        if (wave->spawnCount < 0 || wave->spawnCount > DAVE6_MAX_SPAWN_GROUPS - extra)
            return src;
    }
    for (int i = 0; i < src->waveCount; ++i) {
        const TowerDefenseLevelWaveConfig *wave = &src->wave[i];
        memcpy(groups[i], arrivals, sizeof(arrivals));
        groups[i][0].num += battle_night_wave_growth(arrivals[0].num, i + 1, src->waveCount);
        if (wave->spawnCount)
            memcpy(groups[i] + extra, wave->spawn, wave->spawnCount * sizeof(*wave->spawn));
        waves[i] = *wave;
        waves[i].spawn = groups[i];
        waves[i].spawnCount += extra;
    }
    manager = *src;
    manager.wave = waves;
    cached_level = level;
    cached_source = src->wave;
    return &manager;
}

/* Opening preparation waves have no spawn groups. Thin the first two
 * populated waves in the effective table so the preview uses the same counts. */
static const TowerDefenseLevelWaveManagerConfig *paishan_opening_waves(
        const TowerDefenseLevelWaveManagerConfig *src) {
    static TowerDefenseLevelWaveManagerConfig manager;
    static TowerDefenseLevelWaveConfig waves[32];
    static TowerDefenseLevelSpawnConfig groups[2][16];
    if (!src->wave || src->waveCount <= 0 || src->waveCount > 32) return src;
    memcpy(waves, src->wave, src->waveCount * sizeof(*waves));
    int opening = 0;
    for (int i = 0; i < src->waveCount && opening < 2; ++i) {
        TowerDefenseLevelWaveConfig *wave = &waves[i];
        if (wave->spawnCount <= 0) continue;
        if (wave->spawnCount > 16) return src;
        int total = 0;
        for (int k = 0; k < wave->spawnCount; ++k) {
            groups[opening][k] = wave->spawn[k];
            int before = (total + 2) / 3;
            total += wave->spawn[k].num;
            groups[opening][k].num = (total + 2) / 3 - before;
        }
        wave->spawn = groups[opening++];
    }
    manager = *src;
    manager.wave = waves;
    return &manager;
}

/* ==================== 2026-12-12：第一章出怪量分档加强 ====================
 * 维护者：「第一章出怪量总体从第五波开始增加三分之一，第七波开始增加二分之一」。
 * 波号按玩家看到的**有效波表**（压缩/裁剪之后）1-based 计：
 *   W1..W4 原样；W5..W6 x4/3；W7 起 x3/2。
 * 放在 level_wave_manager() 的四个出口之后统一套，L1_5 / L1_10 / 长关裁剪
 * 三条既有覆盖分支全部吃到，且不改生成表 td_levels_data.h。
 * 按整波总量取整（最大余数法分配到各组），每波至少多 1 只；摇旗不缩放。
 * 摇旗条目（名字含 Flag）一律不缩放 —— 一个大波仍只出一只旗子。
 */
#define CH1_BOOST_MAX_WAVES 24
#define CH1_BOOST_MAX_SPAWN 12
static TowerDefenseLevelWaveConfig g_ch1_boost_wave[CH1_BOOST_MAX_WAVES];
static TowerDefenseLevelSpawnConfig g_ch1_boost_spawn[CH1_BOOST_MAX_WAVES][CH1_BOOST_MAX_SPAWN];
static TowerDefenseLevelWaveManagerConfig g_ch1_boost_wm;
static const TowerDefenseLevelConfig *g_ch1_boost_level;
static const TowerDefenseLevelWaveManagerConfig *g_ch1_boost_src;

static int ch1_level_no(const char *name) {
    if (!name || strncmp(name, "Level1_", 7)) return 0;   /* 不会误吃 Level10_* */
    const char *p = name + 7;
    if (!*p) return 0;
    int v = 0;
    while (*p >= '0' && *p <= '9') { v = v * 10 + (*p++ - '0'); }
    if (*p) return 0;
    return (v >= 1 && v <= 15) ? v : 0;
}

/* 按整波缩放，不逐组 round：逐组 round 会把 1 只的组直接变 2 只，前期
 * 小怪组多时实际涨幅远超 1/2。先算每组精确目标（摇旗组固定 1 倍），
 * 整波四舍五入，再用最大余数法把增量分给小数部分最大的组。 */
static void ch1_boost_group(TowerDefenseLevelSpawnConfig *spawn, int count, int wave_no) {
    float mul = (wave_no >= 7) ? 1.5f : (wave_no >= 5 ? 4.0f / 3.0f : 1.0f);
    if (mul <= 1.0f) return;
    float exact[CH1_BOOST_MAX_SPAWN];
    int out[CH1_BOOST_MAX_SPAWN];
    float total_exact = 0.0f;
    int total = 0, orig = 0, scalable = 0;
    for (int k = 0; k < count; ++k) {
        int n = spawn[k].num;
        if (n <= 0) { exact[k] = 0.0f; out[k] = n; continue; }
        const char *z = spawn[k].zombie;
        float f = (z && strstr(z, "Flag")) ? 1.0f : mul;
        exact[k] = (float)n * f;
        out[k] = (int)exact[k];
        total_exact += exact[k];
        total += out[k];
        orig += n;
        if (f > 1.0f) scalable += n;
    }
    if (scalable <= 0) return;
    int target = (int)(total_exact + 0.5f);
    if (target <= orig) target = orig + 1;     /* 非空波至少多 1 只 */
    for (int need = target - total; need > 0; --need) {
        int best = -1;
        float best_left = -1.0f;
        for (int k = 0; k < count; ++k) {
            if (out[k] <= 0) continue;
            float left = exact[k] - (float)out[k];
            if (left > best_left) { best_left = left; best = k; }
        }
        if (best < 0) break;
        out[best]++;
    }
    for (int k = 0; k < count; ++k) spawn[k].num = out[k];
}

static const TowerDefenseLevelWaveManagerConfig *ch1_spawn_boost(
        const TowerDefenseLevelConfig *lv,
        const TowerDefenseLevelWaveManagerConfig *src) {
    if (!lv || !ch1_level_no(lv->name)) return src;
    if (!src || !src->wave || src->waveCount <= 0 ||
        src->waveCount > CH1_BOOST_MAX_WAVES) return src;
    if (g_ch1_boost_level == lv && g_ch1_boost_src == src &&
        g_ch1_boost_wm.waveCount == src->waveCount) return &g_ch1_boost_wm;
    for (int i = 0; i < src->waveCount; ++i) {
        const TowerDefenseLevelWaveConfig *w = &src->wave[i];
        if (w->spawnCount < 0 || w->spawnCount > CH1_BOOST_MAX_SPAWN) return src;
        if (w->spawnCount > 0 && !w->spawn) return src;
    }
    for (int i = 0; i < src->waveCount; ++i) {
        const TowerDefenseLevelWaveConfig *w = &src->wave[i];
        g_ch1_boost_wave[i] = *w;
        if (w->spawnCount <= 0) continue;
        g_ch1_boost_wave[i].spawn = g_ch1_boost_spawn[i];
        for (int k = 0; k < w->spawnCount; ++k)
            g_ch1_boost_spawn[i][k] = w->spawn[k];
        ch1_boost_group(g_ch1_boost_spawn[i], w->spawnCount, i + 1);
    }
    g_ch1_boost_wm = *src;
    g_ch1_boost_wm.wave = g_ch1_boost_wave;
    g_ch1_boost_level = lv;
    g_ch1_boost_src = src;
    return &g_ch1_boost_wm;
}

static const TowerDefenseLevelWaveManagerConfig *level_wave_manager_base(const TowerDefenseLevelConfig *lv) {
    if (!lv) return NULL;
    if (level_is_paishan_daohai(lv)) {
        g_chb_active = 0;
        return paishan_opening_waves(&lv->waveManager);
    }
    int fog_intro=battle_night_fog_intro(lv);
    if(fog_intro){
        static TowerDefenseLevelWaveConfig waves[5][14];
        static TowerDefenseLevelWaveManagerConfig managers[5];
        const int target[]={10,12,14,14,14};
        int i=fog_intro-1;
        const TowerDefenseLevelWaveManagerConfig *wm=wave_linear_resample(&lv->waveManager,
            lv->waveManager.waveCount,target[i],5,waves[i],14,&managers[i]);
        g_chb_active=0;
        return wave_with_frozen_arrivals(lv, wm ? wm : &lv->waveManager);
    }
    if (lv->name && !strcmp(lv->name, "Dave6_10") && lv->waveManager.wave && lv->waveManager.waveCount > 0) {
        g_chb_active = 0;
        int n = lv->waveManager.waveCount;
        for (int i = 0; i < 25; ++i) s_dave6_10_waves[i] = lv->waveManager.wave[(i * (n - 1) + 12) / 24];
        s_dave6_10_manager = lv->waveManager;
        s_dave6_10_manager.wave = s_dave6_10_waves;
        s_dave6_10_manager.waveCount = 25;
        s_dave6_10_manager.flagWaveInterval = 5.0f;
        return wave_with_frozen_arrivals(lv, &s_dave6_10_manager);
    }
    /* v245：挑战关先走整体平衡；非挑战关清掉映射状态，免得上一关的挑战
     * 缓存把主线波号带偏。构建失败一律回落原表，且不做波号映射。 */
    if (chb_is_challenge(lv->name)) {
        const TowerDefenseLevelWaveManagerConfig *wm = chb_build(lv);
        if (wm) return wm;
        g_chb_active = 0;
    } else {
        g_chb_active = 0;
    }
    if (lv->name && !strcmp(lv->name, "Level1_5")) {
        /* v212 原表指针 return &g_l15_wm;，出怪加成在返回前统一套上。 */
        return ch1_spawn_boost(lv, &g_l15_wm);
    }
    /* v234：Level1_10 线性压缩 14 -> 10。失败则继续往下走，最终回落原表。 */
    if (lv->name && !strcmp(lv->name, "Level1_10")) {
        const TowerDefenseLevelWaveManagerConfig *wm = wave_linear_resample(
            &lv->waveManager, L1_10_SRC_WAVES, L1_10_DST_WAVES, L1_10_FLAG_STEP,
            g_l1_10_wave, L1_10_DST_WAVES, &g_l1_10_wm);
        if (wm) return ch1_spawn_boost(lv, wm);
    }
    const Ch1WaveTrim *t = ch1_wave_trim(lv->name);
    if (t) {
        const TowerDefenseLevelWaveManagerConfig *src = &lv->waveManager;
        int n = 0;
        for (int i = 0; i < t->count &&
                        n < (int)(sizeof(g_ch1_trim_wave) / sizeof(g_ch1_trim_wave[0])); ++i) {
            int idx = t->keep[i];
            if (idx >= 0 && idx < src->waveCount)
                g_ch1_trim_wave[n++] = src->wave[idx];
        }
        /* 索引表越界 / 原表被后续改短时宁可整关回落原表，也不要发错位波。 */
        if (n == t->count) {
            g_ch1_trim_wm = *src;
            g_ch1_trim_wm.wave = g_ch1_trim_wave;
            g_ch1_trim_wm.waveCount = n;
            g_ch1_trim_wm.flagWaveInterval = (float)t->flag_step;
            return ch1_spawn_boost(lv, &g_ch1_trim_wm);
        }
    }
    /* v298：戴夫后院白天/夜晚两版的蹦极全部换成多彩气球。
     * 放在最后：Dave3_* 不命中上面任何既有覆盖分支（雾夜引导只认
     * Dave6_21..25，另有 Dave6_10 / 挑战关 / Level1_5 / Level1_10 /
     * 第一章长关裁剪），且挑战关波号映射状态已在上一段清掉。 */
    if (d3_is_highland(lv)) {
        const TowerDefenseLevelWaveManagerConfig *wm = d3_build(lv);
        if (wm) return wm;
    }
    const TowerDefenseLevelWaveManagerConfig *base =
        wave_with_frozen_arrivals(lv, &lv->waveManager);
    /* 回落语义仍是 return &lv->waveManager;，仅第一章在返回前加怪。 */
    return ch1_spawn_boost(lv, base);
}


const TowerDefenseLevelWaveManagerConfig *level_wave_manager(const TowerDefenseLevelConfig *lv) {
    return roof_icecar_swap(lv, level_wave_manager_base(lv));
}

/* 把第 loop 轮的全部波次铺进 g_surv_wave，并改写 g_surv_cfg.waveManager。
 * loop==0：first(10) + second(10) 直接指向原表（零拷贝）。
 * loop>0 ：只循环 second(10)，且每个 spawn 的 num 乘以 (1+0.15*loop)（取整，至少 +1），
 *          需要把 spawn 配置拷进 g_surv_loop_spawn 可变缓冲。 */
static void surv_build(int loop) {
	int wi = 0, sp = 0;
	const TowerDefenseLevelWaveConfig *second = g_surv->second;
	int sc = g_surv->secondCount;
	float mult = 1.0f + 0.15f * (float)loop;
	if (loop == 0) {
		const TowerDefenseLevelWaveConfig *first = g_surv->cfg->waveManager.wave;
		for (int i = 0; i < g_surv_first && wi < 64; i++) g_surv_wave[wi++] = first[i];
		for (int i = 0; i < sc && wi < 64; i++) g_surv_wave[wi++] = second[i];
	} else {
		for (int i = 0; i < sc && wi < 64; i++) {
			const TowerDefenseLevelSpawnConfig *src = second[i].spawn;
			int nc = second[i].spawnCount;
			if (sp + nc > SURV_LOOP_SPAWN_CAP) nc = SURV_LOOP_SPAWN_CAP - sp;
			for (int k = 0; k < nc; k++) {
				TowerDefenseLevelSpawnConfig s = src[k];
				int n = (int)((float)s.num * mult + 0.5f);
				if (n < s.num + 1) n = s.num + 1;
				s.num = n;
				g_surv_loop_spawn[sp++] = s;
			}
			g_surv_wave[wi].spawn = &g_surv_loop_spawn[sp - nc];
			g_surv_wave[wi].spawnCount = nc;
			g_surv_wave[wi].dynamicPlantfood = 0;
			wi++;
		}
	}
	g_surv_cfg.waveManager.wave = g_surv_wave;
	g_surv_cfg.waveManager.waveCount = wi;
}

void battle_survival_begin(const SurvivalLevel *sl) {
	g_surv = sl;
	battle_survival_on_start();
}

void battle_survival_on_start(void) {
	if (!g_surv) return;
	g_surv_first = g_surv->cfg->waveManager.waveCount;
	g_surv_stage = SURV_ST_FIRST;
	g_surv_loop = 0;
	g_surv_round_end = 0;
	g_surv_resume_pending = 0;
	g_surv_gate_until = 0.0f;
	g_surv_first_clear = 0;
	g_surv_cfg = *g_surv->cfg;     /* 拷贝 name/map/sun/waveManager 标志；wave 指针随后被 surv_build 覆盖 */
	surv_build(0);
}

void battle_survival_reset(void) {
	g_surv = NULL;
	g_surv_stage = SURV_ST_FIRST;
	g_surv_loop = 0;
	g_surv_round_end = 0;
	g_surv_resume_pending = 0;
	g_surv_gate_until = 0.0f;
	g_surv_first_clear = 0;
}

TowerDefenseLevelConfig *battle_survival_level(void) { return &g_surv_cfg; }

int battle_survival_active_for(const TowerDefenseLevelConfig *lv) {
	return (g_surv != NULL && lv == &g_surv_cfg) ? 1 : 0;
}

int battle_survival_first_clear(void) {
	int f = g_surv_first_clear; g_surv_first_clear = 0; return f;
}

int battle_survival_is_endless(void) {
	return (g_surv != NULL && g_surv->endless) ? 1 : 0;
}

/* ---- v194 断点续玩：模块级波次状态快照 -------------------------------
 * 这些静态量不在 Game 里，光恢复 Game 会留下「波表还指向首轮、无尽轮次
 * 归零、等卡暂停丢失」的错位状态。set() 必须重跑 surv_build(loop) 把
 * g_surv_wave[] / g_surv_loop_spawn[] 与 waveManager 指针一起重建。 */
void battle_survival_state_get(BattleSurvivalState *s) {
	if (!s) return;
	s->stage          = g_surv_stage;
	s->loop           = g_surv_loop;
	s->first          = g_surv_first;
	s->round_end      = g_surv_round_end;
	s->resume_pending = g_surv_resume_pending;
	s->first_clear    = g_surv_first_clear;
	s->gate_until     = g_surv_gate_until;
}

void battle_survival_state_set(const BattleSurvivalState *s) {
	if (!s || !g_surv) return;
	g_surv_first = s->first > 0 ? s->first : g_surv->cfg->waveManager.waveCount;
	surv_build(s->loop);
	g_surv_loop           = s->loop;
	g_surv_stage          = s->stage;
	g_surv_round_end      = s->round_end;
	g_surv_resume_pending = s->resume_pending;
	g_surv_first_clear    = s->first_clear;
	g_surv_gate_until     = s->gate_until;
}

/* 一轮攻势清场：app 每帧轮询，命中后切回选卡界面。读一次即清，避免
 * 同一帧被结算/波次两处重复消费。 */
int battle_survival_round_end(void) {
	int f = g_surv_round_end;
	g_surv_round_end = 0;
	return f;
}

/* 玩家在选卡界面确认后调用：解除等卡暂停，下一帧由 battle_wave_update
 * 复位波次节奏并开门发波。这里不碰 Game 世界（阵形由 app 保留）。 */
void battle_survival_resume(void) {
	if (!g_surv || g_surv_stage != SURV_ST_AWAIT_PICK) return;
	g_surv_stage = SURV_ST_SECOND;
	g_surv_resume_pending = 1;
}

/* ---- 波间节奏常量：原版 XPLAT Lawn/Board.cpp + GameConstants.h ----
 * 原版逻辑帧 100 fps，这里的常量一律已换算成秒。
 *   :6391  if (mZombieCountDown > 200 && elapsed > 400 && canSkipWave)
 *           mZombieCountDown = 200;
 *   :6423  mZombieHealthToNextWave = RandRangeFloat(0.5f,0.65f) * waveStart
 *   :6437  mZombieCountDown = ZOMBIE_COUNTDOWN(2500) + Rand(600)
 * 移植版取随机区间下界 0.5 固定，避免为波次节奏额外消耗 effects->random()
 * 而改变后续出怪行 / 事件落点的 RNG 序列（本工程原有差分验收要求）。 */
#define WAVE_SKIP_AFTER_SEC     4.0f  /* 原版 400 帧：发波后至少 4s 才允许提前 */
#define WAVE_SKIP_TO_SEC        2.0f  /* 原版 200 帧：提前时把剩余压到 2s */
#define WAVE_SKIP_HP_FRAC       0.50f /* 原版 0.5~0.65，取下界 */
#define WAVE_CLEAR_GRACE_SEC    2.0f  /* 清场后至少再等 2s 才发下一波 */
#define WAVE_FORCE_AFTER_SEC   30.0f  /* 倒计时归零后仍无法清场的硬上限 */

/* 杂交版 WaveFeature.NextWaveAsync():608-621 的常规间隔。
 * 首波后 x2、第二波后 x1.5、旗帜波 +5s；不要再用 flagWaveInterval 当秒数。 */
static float wave_next_interval(const TowerDefenseLevelWaveManagerConfig *wm,
                                int waves_spawned) {
	float interval = (wm->spawnColEnd > 0.0f) ? wm->spawnColEnd : 20.0f;
	if (waves_spawned == 1) interval *= 2.0f;
	else if (waves_spawned == 2) interval *= 1.5f;
	int flag_step = (int)wm->flagWaveInterval;
	if (flag_step > 0 && waves_spawned > 0 && waves_spawned % flag_step == 0)
		interval += 5.0f;
	return interval;
}

/* 本波起始总血量：只统计敌方（魅惑僵尸是友军，见 v143），
 * 分母固定不随死亡缩减 —— 旧实现用「当前存活者的 max_hp 之和」做分母，
 * 导致打死几只后 hp_frac 反而回到 1.0、残血时又瞬间跌破阈值。 */
static int wave_counts_enemy(const Zombie *z, int chapter_six) {
    /* Arrival groups belong to the weather set from spawn, so walking
     * in cannot inflate the starting HP or delay a cleared wave. */
    return z->used && !z->hypno &&
           !(chapter_six && (z->night_frozen || z->night_frozen_arrival));
}

static float wave_total_hp(const Game *world, int chapter_six) {
	float total = 0.0f;
	for (int i = 0; i < ZOMBIE_COUNT; i++) {
		const Zombie *z = &world->zombies[i];
		if (!wave_counts_enemy(z, chapter_six)) continue;
		total += z->max_hp;
		if (z->armor_hp > 0.0f) total += z->armor_hp;   /* 护甲也是本波血量 */
	}
	return total;
}

/* v167 锤僵尸：从场上**已有**的墓碑里随机挑一座（返回 1 并写出行列）。
 *
 * 原作 TowerDefenseBattleFeatureWave 把 Wave.Event[] 的 GravestoneSpawnZombie
 * 交给墓碑自己处理（TombStone.create_new_zombie -> zombie_up_from_tombstone），
 * 语义是「在已有碑里随机挑 ZombieNum 座，每座冒一只」。同一座碑可以被反复
 * 使用 —— 锤僵尸关整局就那几块地，僵尸一遍遍从里面爬出来。
 *
 * 移植版小游戏 58 关的动态出怪表（MINIGAME_DYNAMIC）只保留了「数量与池」，
 * 落点列一律是 0（右缘入场）。锤僵尸必须改成「碑里冒出」，否则「打地鼠」
 * 的手感就没了 —— 玩家面前那几块碑才是出怪点。 */
static int grave_pick_any(const Game *world, int *row, int *col,
                          unsigned int (*random)(void)) {
	int n = 0, br = -1, bc = -1;
	for (int i = 0; i < GRAVE_POOL_MAX; ++i) {
		const Grave *gv = &world->graves[i];
		if (!gv->used) continue;
		++n;
		/* 蓄水池抽样：不需要先数一遍，也不依赖 random 的实现质量。 */
		if (!random || (random() % (unsigned)n) == 0u) {
			br = gv->row;
			bc = gv->col;
		}
	}
	if (n <= 0 || br < 0 || bc < 0) return 0;
	if (row) *row = br;
	if (col) *col = bc;
	return 1;
}

/* Only skip preparation waves with no work. Static groups are only one
 * spawn source: dynamic groups and events use pre-compression wave IDs. */
static int wave_has_opening_work(const TowerDefenseLevelConfig *level,
                                 const TowerDefenseLevelWaveManagerConfig *wm, int idx) {
    if (battle_wave_is_huge(wm,idx)) return 1;
    const char *name = level->name;
    if (!name) return 0;
    int wave = battle_wave_source_index(idx);
    if (challenge_wave_has_spawns(name,wave)) return 1;
    const TDGraveEvent *grave;
    if (challenge_grave_events(name,wave,&grave,1)) return 1;
    for (int i=0; i<TD_GRAVE_EVENT_COUNT; ++i)
        if (TD_GRAVE_EVENTS[i].wave==wave && !strcmp(name,TD_GRAVE_EVENTS[i].level)) return 1;
    for (int i=0; i<WAVE_EVENT_COUNT; ++i)
        if (WAVE_EVENTS[i].wave==wave && !strcmp(name,WAVE_EVENTS[i].level)) return 1;
    for (int i=0; i<TD_PORTAL_SPAWN_COUNT; ++i)
        if (TD_PORTAL_SPAWNS[i].wave==wave && !strcmp(name,TD_PORTAL_SPAWNS[i].level)) return 1;
    for (int i=0; i<TD_PORTAL_CHANGE_COUNT; ++i)
        if (TD_PORTAL_CHANGES[i].wave==wave && !strcmp(name,TD_PORTAL_CHANGES[i].level)) return 1;
    return 0;
}

void battle_wave_update(Game *world, const TowerDefenseLevelConfig *level,
                        float dt, const BattleWaveEffects *effects) {
		/* v97 大波号角：原作先播 WaveHuge，等 4 秒再播 WaveHugeBegin
		 * （TowerDefenseBattleFeatureWave.cs:581/595）。用函数静态量跨帧携带，
		 * 第一波还没发（wave_idx==0 且计时刚起步）时复位，不往 Game 里加字段。 */
		static float huge_delay = 0.0f;
		int surv = battle_survival_active_for(level);
		if (world->wave_idx == 0 && world->wave_timer < dt * 2.0f) huge_delay = 0.0f;
		if (huge_delay > 0.0f) {
			huge_delay -= dt;
			if (huge_delay <= 0.0f) audio_sfx_play("WaveHugeBegin");
		}
		/* 大波横幅倒计时（battle_render.c 绘制，置位见下方 huge_wave 分支）。 */
		if (world->wave_banner_t > 0.0f) world->wave_banner_t -= dt;
		/* v196：字幕提前量。字幕亮着时按下不表，出怪继续等。 */
		if (world->wave_spawn_hold > 0.0f) {
			world->wave_spawn_hold -= dt;
			if (world->wave_spawn_hold < 0.0f) world->wave_spawn_hold = 0.0f;
		}

	/* --- 波次 --- */
	/* 本波剩余血量比例：分母是发波时记下的「本波起始总血量」（原版
	 * mZombieHealthWaveStart / 杂交版 currentHpPointTotal），不是当前场上
	 * 存活者的 max_hp 之和 —— 旧口径下打死几只后分母同步缩小，hp_frac
	 * 反而回到 1.0，剩下几只一被打残又瞬间跌破阈值，于是波次连着出。
	 * v143：被魅惑的僵尸是友军，分子分母与清场计数都不计。 */
	float hp_alive = 0.0f;
	int enemy_alive = 0;
	const int chapter_six = battle_is_dave_chapter_six(level);
	for (int i = 0; i < ZOMBIE_COUNT; i++) {
		const Zombie *z = &world->zombies[i];
		if (!wave_counts_enemy(z, chapter_six)) continue;
		enemy_alive++;
		hp_alive += (z->hp > 0.0f ? z->hp : 0.0f);
		if (z->armor_hp > 0.0f) hp_alive += z->armor_hp;
	}
	float hp_frac = (world->wave_hp_start > 0.0f)
	    ? (hp_alive / world->wave_hp_start) : 0.0f;

	/* ---- v189 生存模式：一轮攻势结束 -> 回选卡 -> 保留阵形继续 ---- */
	if (surv) {
		/* 玩家在选卡界面按确认后的第一帧：复位波次节奏，给新一轮 10s
		 * 准备时间。half -> second 段靠 wave_countdown + 清场宽限开门，
		 * 无尽档回卷后 wave_idx=0，靠 g_surv_gate_until 顶住首波。 */
		if (g_surv_resume_pending) {
			g_surv_resume_pending = 0;
			g_surv_gate_until = world->t + SURV_NEXT_ROUND_PREP_SEC;
			world->wave_countdown = SURV_NEXT_ROUND_PREP_SEC;
			world->wave_timer = 0.0f;
			world->wave_clear_t = 0.0f;
			world->wave_hp_start = 0.0f;
			world->wave_force = 0;
			world->wave_banner = 0;
			world->wave_banner_t = 0.0f;
			world->wave_tip[0] = '\0';
			world->wave_tip_t = 0.0f;
		}
		if (g_surv_stage == SURV_ST_AWAIT_PICK) {
			/* 等 app 切回选卡界面：期间压住一切出怪与波次计时。
			 * 战斗世界保持在内存里不动，回场后植物/阳光/割草机照旧。 */
			world->wave_banner = 0;
			strncpy(world->wave_tip, "本轮攻势结束：重新选卡", sizeof(world->wave_tip) - 1);
			world->wave_tip[sizeof(world->wave_tip) - 1] = '\0';
			world->wave_tip_t = 0.25f;
			return;
		} else if (g_surv_stage == SURV_ST_FIRST &&
		           world->wave_idx == g_surv_first) {
			/* 前半场最后一波已发完且清场：发脉冲让 app 回选卡。
			 * wave_idx 仍是 10（< waveCount 20），默认判胜不会误触发。 */
			if (enemy_alive == 0) {
				g_surv_stage = SURV_ST_AWAIT_PICK;
				g_surv_round_end = 1;
			}
			return;
		}
	}

	world->wave_timer += dt;
	world->wave_countdown -= dt;
	/* 清场宽限计时：还有敌方僵尸就归零，全灭后才开始累计。
	 * 与 battle_plants.c 的 zombie_alive_count 同口径，保证「波次推进」
	 * 与「清场胜利」不会互相打架。 */
	if (enemy_alive > 0) world->wave_clear_t = 0.0f;
	else world->wave_clear_t += dt;
	const TowerDefenseLevelWaveManagerConfig *wm = level_wave_manager(level);
	/* 跳过开头空波（排山倒海 MiniGames_Level11_1..5「不出怪」的根因）。
	 * 这不是生成器丢数据：pck 原始 json 里这 5 关 WaveManager.Wave 前 6 波
	 * 的 Spawn/Event 本来就是空数组，属于原作的开场准备波。原作里空波没有
	 * 僵尸、血量比例立刻满足 minNextWaveHealthPercentage，会被连续快速推进；
	 * 移植版每波一律要等 flagWaveInterval(7s)，6 个空波 = 42 秒静默，再加
	 * 首波 10s 准备，约 52 秒看不到第一只僵尸，表现就是「这关没出怪」。
	 * 这里把 wave_idx 直接落到第一个非空波，等效于原作的快速推进。
	 * ⚠ 整关全空的关卡（L048-L050 这类无僵尸关）first==waveCount，
	 *   first<waveCount 不成立、不跳 —— 否则 wave_idx 拉到末尾会开局即结算。
	 * ⚠ 只以 wave_idx==0 作「开局」判据（发过首波后恒 >0），不要再叠加
	 *   t<2 之类的时间窗：慢帧 / 暂停 / 入场动画都可能让首帧错过它，
	 *   一错过就退回 52 秒静默，正是这个症状时好时坏的原因。
	 */
	if (world->wave_idx == 0) {
		int first = 0;
		while (first < wm->waveCount && wm->wave[first].spawnCount == 0) first++;
		/* All-static-empty maps already start at wave zero. Leave them alone. */
		if (first < wm->waveCount) {
			for (int i=0; i<first; ++i) {
				if (wave_has_opening_work(level,wm,i)) { first=i; break; }
			}
		}
		if (first > 0 && first < wm->waveCount) {
			world->wave_idx = first;
			world->wave_timer = 0.0f;
			/* 跳空波后 wave_idx 已非 0，会走「非首波」分支。给它补一段
			 * 首波准备倒计时，否则 countdown 还是 memset 的 0，清场宽限
			 * 一到(2s) 就把第一只僵尸放出来，比原来的 7s 更快。 */
			/* 排山倒海 1-5：开局整体再延后 15 秒（10→25），给足铺花盆+植物时间。
			 * 其它关卡仍用原 10 秒准备，不受此改影响。 */
			world->wave_countdown = level_is_paishan_daohai(level) ? 25.0f : 10.0f;
			world->wave_clear_t = 0.0f;
			/* 首波被跳掉了，但传送带的首波派发要在 wave_idx==0 时做，
			 * 这里补一次，否则这关开局没有初始手牌。 */
			if (world->conveyor_active) conveyor_add_wave(&world->conveyor, 0);
		}
	}
	if (world->wave_idx < wm->waveCount) {
		int do_spawn = 0;
		if (world->wave_idx == 0) {
			/* 首波准备：对应杂交版 PhysicsProcess:499 的
			 * 「场上无僵尸 && timer > spawnColStart」提前发波路径
			 * （spawnColStart 默认/多数关卡 = 10）。开局节奏保持不变。
			 * 排山倒海 1-5 已删空波、原波7变新波1，首波铺垫单独拉到 35s。
			 * v189：生存续战时整局 world->t 早已 >10，沿用原判据会让确认
			 * 选卡那一帧立刻冲出一波僵尸，改用「确认时刻 + 10s」的绝对门槛。 */
			float gate = (surv && g_surv_gate_until > 0.0f)
			    ? g_surv_gate_until : (level_is_paishan_daohai(level) ? 35.0f : 10.0f);
			do_spawn = world->wave_force || (world->t >= gate);
		} else {
			/* 原版 Board.cpp:6382-6394：本波血量掉到阈值或已清空，
			 * 且发波后至少过了 400 帧(4s)，把剩余倒计时压到 200 帧(2s)。
			 * 旗帜波不提前（原版 canSkipWave 要 !isNextWaveFlag），
			 * 号角 / 横幅仍由下方 huge_wave 分支照常播放。 */
			int skip_ready = (enemy_alive == 0) || (hp_frac <= WAVE_SKIP_HP_FRAC);
			if (skip_ready && world->wave_timer >= WAVE_SKIP_AFTER_SEC &&
			    world->wave_countdown > WAVE_SKIP_TO_SEC &&
			    (enemy_alive == 0 || !battle_wave_is_huge(wm,world->wave_idx)))
				world->wave_countdown = WAVE_SKIP_TO_SEC;
			/* 双门限：常规倒计时到点 **且** 清场后过了宽限。
			 * 即使前一波瞬间清空，也要 4s 保护 + 2s 压缩 = 约 6s
			 * 才出下一波，不再是打完无缝接续。 */
			int timer_ok = (world->wave_countdown <= 0.0f);
			int clear_ok = (world->wave_clear_t >= WAVE_CLEAR_GRACE_SEC);
			/* v127 旗帜阳光豆 NextWave()：原作 NextWaveAsync 只在开头挡
			 * waveFinal，不检查血量 / 间隔，所以强推绕过全部门限。
			 * 外层 wave_idx < waveCount 已挡终波。 */
			do_spawn = world->wave_force || (timer_ok && clear_ok);
			/* v143 硬上限：残留敌方血量一直压不下去（卡住的僵尸 / 极肉
			 * 僵尸）时不能让关卡永远卡住。倒计时归零后再等 30s 无条件
			 * 发波；含最后一波 —— 旧实现用 (wave_idx+1>=waveCount) 排除
			 * 强推，命中的其实是「最后一波尚未生成」，会让终波永不出场。
			 * 「终波已生成必须清场」由 battle_world.c 判定，不在这里拦。 */
			if (world->wave_countdown <= -WAVE_FORCE_AFTER_SEC)
				do_spawn = 1;
		}
		if (do_spawn) {
			/* v196：大波 / 终波字幕必须**先于出怪**出现。
			 *
			 * 维护者 2026-11-10 报：「一大波僵尸来袭，那个字幕出现的时间不对，
			 * 字幕出现时僵尸已经从右边出来了。实际上应该在波次开始时就出现
			 * （此时僵尸还没出现）」。旧实现把横幅置位写在出怪循环**之后**、
			 * 而且是同一帧：僵尸已经站在右缘外一列，字幕才开始滑入。
			 *
			 * 现在改成两步：先在真正 spawn 之前把横幅点亮、把出怪压后
			 * WAVE_BANNER_LEAD_SEC；计时归零后才走下面的原出怪流程。横幅
			 * 与出怪和进度条共用显式旗手 / 周期旗判定，末波仍优先播末波字幕，
			 * 所以不会出现「先亮了字幕这波其实不大」的错位。
			 * 旗帜阳光豆（wave_force）强推时不等字幕，保持原「立刻发波」语义。 */
			int hold_huge = battle_wave_is_huge(wm, world->wave_idx);
			int hold_final = (world->wave_idx + 1 >= wm->waveCount);
			if ((hold_huge || hold_final) && !world->wave_force &&
			    world->wave_banner_t <= 0.0f) {
				world->wave_banner = hold_final ? WAVE_BANNER_FINAL : WAVE_BANNER_HUGE;
				world->wave_banner_t = WAVE_BANNER_SEC;
				world->wave_spawn_hold = WAVE_BANNER_LEAD_SEC;
				/* 号角与字幕同帧起播（原作 WaveHuge），4 秒后的
				 * WaveHugeBegin 仍由上面的 huge_delay 负责。 */
				audio_sfx_play(hold_huge ? "WaveHuge" : "WaveFinal");
				huge_delay = WAVE_BANNER_SEC;
			}
			if (world->wave_force) world->wave_spawn_hold = 0.0f;
			else if (world->wave_spawn_hold > 0.0f) do_spawn = 0;
		}
		if (do_spawn) {
			/* v245：挑战关压波后，事件 / 动态池 / 墓碑表都按**原表波号**
			 * 索引，统一映射到 ev_wave，避免「第 20 波事件跑到第 15 波」。
			 * 非挑战关是恒等映射（主线零回归）。传送带 AddPacket 仍按
			 * 新波号 + 缩放后的大波节奏走，不映射。 */
            uint64_t wave_start = world->zombie_sequence;
            int difficulty = audio_settings_difficulty();
            BattleWaveCountScale wave_scale = battle_wave_count_scale(level, difficulty);
            int dynamic_base_count = 0;
            int wave_base_count = 0;
            WaveSpawnGate gate={0};gate.base=effects;
            gate.policy = battle_wave_spawn_policy(level, effects->type_from_name);
            gate.night_wave = battle_is_dave_chapter_six(level) ? world->wave_idx + 1 : 0;
            BattleWaveEffects filtered=*effects;
            filtered.spawn_zombie=wave_spawn_filtered;filtered.spawn_zombie_ex=wave_spawn_filtered_ex;
            g_wave_spawn_gate=&gate;effects=&filtered;
			int ev_wave = battle_wave_source_index(world->wave_idx);
			/* 原作首次发波先派发大波 0；每逢旗帜波再派发其编号。
			 * 传送带的 AddPacket 在事件发生时加入权重池，而非开局加入。 */
			if(world->conveyor_active) {
				int interval=(int)wm->flagWaveInterval;
				if(world->wave_idx==0)conveyor_add_wave(&world->conveyor,0);
				if(interval>0 && (world->wave_idx+1)%interval==0)
					conveyor_add_wave(&world->conveyor,(world->wave_idx+1)/interval);
			}
			const TowerDefenseLevelWaveConfig *w = &wm->wave[world->wave_idx];
			/* v132：先跑事件（换地图/行开关），再按新状态展开出怪。
			 * v245：挑战关用原表波号查事件，压波后内容才对得上。 */
			wave_events_fire(world, level, ev_wave, effects);
			/* v129：GravestoneCreateRandom —— 在事件矩形里随机空格长墓碑/符文/宝箱。
			 * 主线用 TD_GRAVE_EVENTS，挑战关这张表独立，互不干扰。
			 * v167：整块从出怪之后**上移**到出怪之前 —— 原作 Wave.Event[] 里
			 * GravestoneSpawnZombie 总排在 GravestoneCreateRandom 之后
			 * （orig/td_grave_zombie_events.h 头注释），锤僵尸关的僵尸得从
			 * 这一帧刚长出来的碑里冒；排在后面会让首波无碑可用。 */
			const TDGraveEvent *grave_ev[8];
			int ngrave = challenge_grave_events(level->name, ev_wave, grave_ev, 8);
			for (int gi = 0; gi < ngrave; gi++) {
				const TDGraveEvent *ev = grave_ev[gi];
				if (!ev->name_count || ev->x1 < ev->x0 || ev->y1 < ev->y0) continue;
				for (int k = 0; k < ev->num; k++) {
					int col = ev->x0 - 1 + (int)(effects->random() % (unsigned)(ev->x1 - ev->x0 + 1));
					int row = ev->y0 - 1 + (int)(effects->random() % (unsigned)(ev->y1 - ev->y0 + 1));
					if (col < 0 || col >= COLS || row < 0 || row >= world->rows) continue;
					const char *nm = ev->names[effects->random() % ev->name_count];
					float hp; int look;
					if (nm && battle_world_grave_info(nm, &hp, &look))
						battle_world_spawn_grave_kind(world, row, col, hp, look, nm);
				}
			}
			/* v129：挑战关的动态僵尸池 / Event 出怪（点数预算、空投落点、友军）。
			 * 主线关卡没有 CHALLENGE_DYNAMIC 记录，plan 返回 0，行为不变。 */
			int hammer = hammer_is_mode(level->name);
			ChallengeWaveSpawn extra[64];
			int nextra = challenge_wave_plan(level->name, ev_wave,
			                                 extra, 64, effects->random);
			/* v245：动态池 / Event 出怪（点数预算、空投落点）同样减半。
			 * 波表 spawn.num 已在 chb_build() 里减半，这里是第二条出怪路径。 */
			if (chb_is_challenge(level->name)) nextra = chb_halve(nextra);
			/* v317：鬼影魅惑菇挑战 1-6 的动态池同样再薄 1/3。 */
			nextra = chb_d12_thin(level->name, nextra);
			/* v319：动态池 / Event 出怪同样走新档。 */
			nextra = chb_extra_thin(level->name, nextra);
			for (int ei = 0; ei < nextra; ei++) {
                int t = effects->type_from_name(extra[ei].zombie);
                int copies = 1;
                if (!extra[ei].hypno && t >= 0 && t < TD_ZOMBIE_DEF_COUNT &&
                    TD_ZOMBIE_DEFS[t].physique != TD_ZP_BOSS)
                    copies = battle_wave_scaled_group(&dynamic_base_count, 1, wave_scale);
                for (int copy = 0; copy < copies; ++copy) {
					int row;
					/* v337：蹦极空投（原作 BungiSpawnZombie）—— 不走下面的右缘
					 * 入场、也不是墓碑冒怪，而是从天上落到事件 SpawnPos 抽到的
					 * 格子里（line/col 在 plan 里已存成 1-based）。 */
					if (extra[ei].mode == 2) {
						if (effects->spawn_bungi_airdrop &&
	                        (extra[ei].hypno || !gate.night_wave || !wave_delays_witch(t, gate.night_wave)))
	                        effects->spawn_bungi_airdrop(t, extra[ei].line - 1,
							                             extra[ei].col - 1, extra[ei].hypno);
						continue;
					}
					if (extra[ei].line > 0 && extra[ei].line <= ROWS &&
					    line_ok(level, extra[ei].line - 1)) {
						row = extra[ei].line - 1;
					} else {
						int tries = 0;
						do { row = (int)(effects->random() % ROWS); }
						while (!line_ok(level, row) && ++tries < 32);
					}
					/* v167 锤僵尸：这批在原作是 GravestoneSpawnZombie —— 僵尸从
					 * **已有墓碑**里钻出来，不是从右缘走进来。行也跟着碑走，所以
					 * 覆盖上面随机出来的 row。场上没碑（第一波之前）才退回右缘。 */
					if (hammer) {
						int gr = -1, gc = -1;
						if (grave_pick_any(world, &gr, &gc, effects->random)) {
							float gx = W2SX(GRID_X + (float)gc * CELL_W + CELL_W * 0.5f);
							int slot = effects->spawn_zombie(t, gr, gx);
							/* 复用 v161 那套「从地里钻出」的演出：rise_t>0 期间
							 * 不移动 / 不啃食，draw_zombie_rise() 把它从地面线
							 * 下面顶上来并贴破土尘土帧。这也正好对上原作
							 * Attack() 的 `isRise -> continue` —— 还没冒完打不到。 */
							if (slot >= 0 && slot < ZOMBIE_COUNT)
								world->zombies[slot].rise_t = TD_DANCER_RISE_SEC;
							continue;
						}
					}
					float sx = extra[ei].col > 0
					    ? W2SX(GRID_X + (float)(extra[ei].col - 1) * CELL_W) : 0.0f;
					if (!sx) sx = GROUND_RIGHT_S;   /* v160：spawnColStart 是波次时间门槛(秒)，不是列坐标；事件出怪未指定列时统一右缘外一列进场 */
					if (effects->spawn_zombie_ex)
						effects->spawn_zombie_ex(t, row, sx, extra[ei].hypno);
					else
						effects->spawn_zombie(t, row, sx);
                }
			}
			/* v180 大波判定：原作看**波次序号取模**，不是看波里有没有 Flag 僵尸 ——
			 *   TowerDefenseBattleFeatureWave.cs:584
			 *   `if ((currentWave + 1) % config.flagWaveInterval == 0) { WaveHuge; TipsPlay(HUGEWAVE, 4.0); }`
			 * 旧实现扫 spawn 表找 "Flag"，但全工程 150+ 关的波表里一条 Flag 僵尸都没有
			 * （旗子由 waveManager.flagZombie 字段在旗帜波单独注入，见 :1087），
			 * 于是 huge_wave 恒为 0 —— 号角 + 横幅在**任何关卡都没触发过**。
			 * 保留下面的 "Flag" 扫描只作兜底（万一以后有波表直接写旗子僵尸）。 */
			int huge_wave = battle_wave_is_huge(wm, world->wave_idx);
			/* v160：原作出怪固定在画面右缘外（TowerDefensePacketConfig.cs:1570
			 * globalPosition = edge.Z + 40 + offsetX），与关卡数据无关。
			 * 移植版沿用历史观感 GROUND_RIGHT_S（草坪右缘外一列 ≈ 878.9px，
			 * 也正是原先 spawnColStart=10 的那 155 个关卡的坐标）。
			 * wm->beginCol/spawnColStart/spawnColEnd 在原作全是 timer 比较用的
			 * 秒数（TowerDefenseBattleFeatureWave.cs:499/507/544/608），
			 * **绝不能当列用**：1-10 的 6 秒会让整波僵尸从草坪正中央
			 * 588.8px 冒出来（用户反馈的「一些僵尸在中央刷新」根因）。 */
			float base_x = GROUND_RIGHT_S;
            int cones = 0;
			/* v362（用户 2026-12-03）：一个大波只出一只摇旗僵尸。
			 * 三道保险：① 同一波里出过一只 Flag 后，后续 Flag 条目整条跳过
			 * （1-5 末波原来手工写了 2 只）；② Flag 条目强制 count=1，不走
			 * battle_wave_scaled_group —— 18/12 难度档会把 1 只 round 成 2 只；
			 * ③ Flag 走 gate.base 直通，不吃戴夫 6 章的隔一减半 / 女巫延迟，
			 * 否则旗帜波有一半概率压根没有旗子。
			 * 波表完全没写 Flag 的关，仍由下面 huge_wave 段的注入补那唯一一只。 */
			int flag_done = 0;
			for (int si = 0; si < w->spawnCount; si++) {
				const TowerDefenseLevelSpawnConfig *sp = &w->spawn[si];
				int is_flag = battle_wave_flag_name(sp->zombie);
				if (is_flag) {
					if (flag_done) continue;   /* 本波摇旗已经出过一只 */
				}
				int t = effects->type_from_name(sp->zombie);
                int frozen = sp->line == WAVE_SPAWN_LINE_FROZEN;
                int (*spawn)(int, int, float) = frozen ? effects->spawn_zombie_frozen
                                                       : effects->spawn_zombie;
                if (!spawn) continue;
                /* v362：摇旗直通，绕过 wave_spawn_filtered。 */
                if (is_flag && gate.base && gate.base->spawn_zombie)
                    spawn = gate.base->spawn_zombie;
                float entry_x = frozen ? fmaxf(base_x, SCREEN_W + S(38.0f)) : base_x;
                int count = sp->num;
                if (is_flag) {
                    count = 1;   /* v362：摇旗是唯一性的，不参与数量缩放 */
                } else if (count > 0 && t >= 0 && t < TD_ZOMBIE_DEF_COUNT &&
                    TD_ZOMBIE_DEFS[t].physique != TD_ZP_BOSS)
                    count = battle_wave_scaled_group(&wave_base_count, count, wave_scale);
				for (int k = 0; k < count; k++) {
					int row;
					if (sp->line > 0 && sp->line <= ROWS && line_ok(level, sp->line - 1)) {
						row = sp->line - 1;   /* 原作 line 是 1-based */
					} else {
						int tries = 0;
						do { row = (int)(effects->random() % ROWS); } while (!line_ok(level, row) && ++tries < 32);
					}
                    float x = entry_x + (float)(k % 10) * 30.0f;
                    int slot = spawn(t, row, x);
                    if (is_flag && slot >= 0) flag_done = 1;
                    /* Expand the accepted wave entry after the chapter's count
                     * reduction and type replacement; the duplicate is the same type. */
                    if (gate.night_wave && !frozen && slot >= 0 && slot < ZOMBIE_COUNT) {
                        const Zombie *z = &world->zombies[slot];
                        const char *name = zdef(z)->name;
                        int bonus = battle_night_wave_copies(name) - 1;
                        if (!strcmp(name, "ZombieNormalCone")) {
                            int before = battle_night_wave_growth(cones++, gate.night_wave, wm->waveCount);
                            bonus = battle_night_wave_growth(cones, gate.night_wave, wm->waveCount) - before;
                        }
                        if (bonus) gate.base->spawn_zombie(z->type, row, x + S(16.0f));
                    }
				}
			}
			/* v196：字幕 / 号角已经在上面的「提前量」里播过了，这里不再重播，
			 * 否则会在僵尸已经出场时把横幅动画从头重启一遍（正是用户报的
			 * 「字幕出现时僵尸已经出来了」）。banner_already 为真说明这一波
			 * 的提示音与贴图都已点亮，只补普通波次的 WaveBegin。 */
			/* v361 旗帜波摇旗僵尸：原作 TowerDefenseBattleFeatureWave 的旗帜波
			 * 由 waveManager.flagZombie 字段单独注入一只摇旗僵尸，旧移植
			 * 只把该字段读进来当配置、从未真正生成过 —— 所以「一大波僵尸」里
			 * 一直没有举旗的那只。这里在 huge_wave 定稿（含波表 Flag 兜底扫描）
			 * 之后补上，保证每关每个旗帜波都有且只有一只。
			 * 波表里本来就写了 Flag 僵尸的手工关（如 Level1_5）不重复加。
			 * 走 gate.base 直通，不吃戴夫 6 章 / 挑战关的出怪减半。 */
			if (huge_wave) {
				int flag_listed = 0;
				for (int si = 0; si < w->spawnCount; si++)
					if (w->spawn[si].zombie && strstr(w->spawn[si].zombie, "Flag")) {
						flag_listed = 1;
						break;
					}
				/* 用户口径 2026-12-03：所有旗帜波统一用普通摇旗僵尸，
				 * 不跟随关卡数据里的 ZombieFlagCone（那 29 关原设定是摇旗路障）。 */
				int flag_type = effects->type_from_name("ZombieFlag");
				if (!flag_listed && flag_type >= 0 && flag_type < TD_ZOMBIE_DEF_COUNT &&
				    gate.base && gate.base->spawn_zombie) {
					int flag_row, tries = 0;
					do { flag_row = (int)(effects->random() % ROWS); }
					while (!line_ok(level, flag_row) && ++tries < 32);
					gate.base->spawn_zombie(flag_type, flag_row, base_x);
				}
			}
			int banner_already = (world->wave_banner_t > 0.0f);
			if (!banner_already) audio_sfx_play(huge_wave ? "WaveHuge" : "WaveBegin");
			/* v180：旗帜波横幅。battle_render.c 用原作 BattleWord 贴图播
			 * 「一大群僵尸即将来袭！」滑入/脉动/淡出动画（旧实现只有一行
			 * 脉动红字，且因上面的判定 bug 从未出现过）。 */
			if (huge_wave && !banner_already) {
				huge_delay = WAVE_BANNER_SEC;
				world->wave_banner = WAVE_BANNER_HUGE;
				world->wave_banner_t = WAVE_BANNER_SEC;
			}
			/* v97 终波：原作 currentWave + 1 >= config.wave.Count 记 waveFinal
			 * （TowerDefenseBattleFeatureWave.cs:575），EmitFinal 时播 WaveFinal（:625）。
			 * v180：同处弹「最后一波攻势」横幅（原作 TipsPlay(FINALWAVE)），
			 * 与旗帜波重合时终波优先。 */
			if (world->wave_idx + 1 >= wm->waveCount && !banner_already) {
				audio_sfx_play("WaveFinal");
				world->wave_banner = WAVE_BANNER_FINAL;
				world->wave_banner_t = WAVE_BANNER_SEC;
			}
			/* v160：恢复主线 Wave.Event[] 的两条墓碑事件（历史提交 9ce8631
			 * 接过，后续重构丢失）。顺序必须是「先长碑、再冒僵尸」——
			 * 原作 Event[] 里 GravestoneSpawnZombie 总排在
			 * GravestoneCreateRandom 之后。
			 * 挑战关/小游戏那两张表由上面的 challenge_grave_events() 独立
			 * 处理：三张表关卡名互斥（Level* / Challenge_Level* /
			 * MiniGames_Level*），且 spawn_grave_kind 自带同格判重。 */
			battle_world_apply_grave_events(world, level, ev_wave,
			                                effects->random);
			{
				BattleGraveSpawn plan[GRAVE_POOL_MAX];
				int n = battle_world_grave_spawn_plan(world, level,
				                                     ev_wave, difficulty,
				                                     effects->random,
				                                     plan, GRAVE_POOL_MAX);
				/* v245：墓碑里冒出来的僵尸（GravestoneSpawnZombie）是第三条
				 * 出怪路径，同样减半。长墓碑的 ev->num 是「障碍个数」，
				 * 不是出怪量，故不动。 */
				if (chb_is_challenge(level->name)) n = chb_halve(n);
				/* v317：鬼影魅惑菇挑战 1-6 的墓碑出怪同样再薄 1/3。 */
				n = chb_d12_thin(level->name, n);
				/* v319：墓碑出怪同样走新档。 */
				n = chb_extra_thin(level->name, n);
			for (int k = 0; k < n; k++) {
				int t = effects->type_from_name(plan[k].zombie);
				/* 僵尸从墓碑所在格的中心冒出来，不是从右边走进来。 */
				float x = W2SX(GRID_X + (float)plan[k].col * CELL_W
				               + CELL_W * 0.5f);
				int slot = effects->spawn_zombie(t, plan[k].row, x);
				/* v161：复用 v86 舞王伴舞那套「从地里钻出」演出，近似原作
				 * zombie_up_from_tombstone（td_grave_zombie_events.h 注释）。
				 * rise_t>0 时 zombie_try_rising() 让僵尸原地不动、不啃食、
				 * 不射击；draw_zombie_rise() 把精灵沉到地面线以下按 1.5s
				 * tween 顶上来，并在破土口贴 rise_dirt.png 的原作尘土帧。
				 * 出土结束后 rise_t 归零，才照常向左走。 */
				if (slot >= 0 && slot < ZOMBIE_COUNT)
					world->zombies[slot].rise_t = TD_DANCER_RISE_SEC;
			}
			}
            effects=gate.base;g_wave_spawn_gate=NULL;
            wave_chapter_six_escort(world, level, effects, wave_start);
            int giants = battle_night_wave_giants(level, world->wave_idx + 1, wm->waveCount,
                                                  (int)wm->flagWaveInterval);
            if (giants) {
                int lanes[GRID_MAX_ROWS], count = 0;
                for (int row = 0; row < world->rows; ++row)
                    if (line_ok(level, row)) lanes[count++] = row;
                if (count) {
                    int start = (int)(effects->random() % (unsigned)count);
                    int type = effects->type_from_name("ZombieGargantuar");
                    for (int i = 0; i < giants; ++i)
                        effects->spawn_zombie(type, lanes[(start + i) % count], base_x + S(32.0f * i));
                }
            }
			if (world->wave_idx == 0) g_surv_gate_until = 0.0f;  /* v189 续战首波已发 */
			world->wave_idx++;
            if (battle_is_dave_frost_intro(level->name) && ++world->night_fog_wave_count > 3 &&
                battle_fog_retreat(world)) {
                snprintf(world->wave_tip,sizeof(world->wave_tip),"%s","浓雾正在散去！");
                world->wave_tip_t = 3.0f;
            } else if (battle_night_fog_dissolve(level) && ++world->night_fog_wave_count >= 2 &&
                       battle_fog_retreat_step(world, 3, world->cols)) {
                /* v317（2026-12-12，用户要求）：6-12（Dave6_11）进关有 6 列雾，
                 * 从**第 2 波**起每波右移 3 列，两波撤完：
                 *   W2 -> fog_left 3→6（剩 3 列），W3 -> 6→9（全散，之后不再触发）。
                 * 提示复用 wave_tip（与「必须先种下对应的底座植物」同一套半透明黑条）。
                 * 6-13 / 6-14 在 battle_night_fog_columns() 里直接返回 0，一进关就没雾。 */
                snprintf(world->wave_tip,sizeof(world->wave_tip),"%s","浓雾正在散去！");
                world->wave_tip_t = 3.0f;
            }
			world->wave_timer = 0;
			world->wave_force = 0;   /* v127 一次性强推，发完就清 */
			/* 此刻 spawn_zombie 回调已同步建好本波全部僵尸：立刻取一次场上
			 * 敌方总血量作为血量门槛的固定分母（原版 :6409
			 * mZombieHealthWaveStart = TotalZombiesHealthInWave(currentWave-1)）。
			 * 上一波若有残留也会计入，属保守近似，不影响清场宽限。 */
			world->wave_hp_start = wave_total_hp(world, chapter_six);
			/* 常规倒计时 = 杂交版 spawnColEnd(20s)，首两波 x2/x1.5、
			 * 旗帜波 +5s；不再把 flagWaveInterval（波数）当秒数。 */
			world->wave_countdown = wave_next_interval(wm, world->wave_idx);
			world->wave_clear_t = 0.0f;
		}
	}

	/* ---- v189 生存无尽档：清空后回卷 second 段（每轮 +0.15 难度），
	 * 但不直接开打 —— 发脉冲让 app 回选卡界面，确认后才是下一轮。 ---- */
	if (surv && g_surv->endless && world->wave_idx >= wm->waveCount) {
		if (enemy_alive == 0 && world->wave_timer > 0.0f) {
			g_surv_loop++;
			surv_build(g_surv_loop);
			world->wave_idx = 0;
			world->wave_timer = 0.0f;
			world->wave_countdown = 10.0f;
			world->wave_clear_t = 0.0f;
			world->wave_hp_start = 0.0f;
			world->wave_force = 0;
			world->wave_banner = 0; world->wave_banner_t = 0.0f;
			g_surv_stage = SURV_ST_AWAIT_PICK;
			g_surv_round_end = 1;
			if (g_surv_loop == 1) g_surv_first_clear = 1;  /* 首轮 20 波清空记一次通关 */
		} else {
			world->wave_clear_t = 0.0f;
		}
	}

	/* v159：观星 / 看星星 的终波回卷。
	 * 原作 TowerDefenseBattleFeatureWave.cs:622 在 currentWave == wave.Count
	 * 时先问 LookStar.OnWaveReachFinal()：图案没拼完就返回 true、把 currentWave
	 * 回卷到最后一组旗帜波并复位 waveFinal / spawnOver，于是「打完波次」不结算，
	 * 僵尸继续来，直到玩家把图案种完才 TryFinish()。
	 * 移植版 battle_world_update_result() 对观星关已经不看波次，这里只要把
	 * wave_idx 拉回去，外层 `wave_idx < waveCount` 就会继续发波。 */
	const LookStarLevel *ls = lookstar_level(level->name);
	if (ls && world->wave_idx >= wm->waveCount && !lookstar_complete(world, ls)) {
		world->wave_idx = lookstar_wave_loop(wm->waveCount, wm->flagWaveInterval);
		world->wave_timer = 0.0f;
		/* 回卷等于重新起一波，倒计时 / 清场宽限一并复位，
		 * 否则旧的负 countdown 会让观星关连续暴兵。 */
		world->wave_countdown = wave_next_interval(wm, (int)world->wave_idx);
		world->wave_clear_t = 0.0f;
	}

}
