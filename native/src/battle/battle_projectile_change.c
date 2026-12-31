/* 弹丸转换（点火）机制 —— 原作 ChangeProjectileComponent 的移植。
 * 设计与逆向依据见 battle_projectile_change.h 顶部注释。 */
#include <math.h>
#include <string.h>

#include "battle_projectile_change.h"
#include "battle_geometry.h"
#include "plant_behavior.h"
#include "orig/td_plant.h"
#include "audio_sfx.h"

/* 触发框（世界单位 = 原作像素）。
 * 原作 checkShape 的 RectangleShape2D size = (100, 98)：宽 100 比一格（80）
 * 左右各多 10 像素，正好在弹丸「进格 / 出格」时吃到；高 98 就是一整行。
 * 直线弹竖向用「同一行」判定（屋顶斜坡/浮空植物不会漏触发）；
 * 任意角弹竖向用实际 y 判定，因为它会真的飞到别的行。 */
#define PC_BOX_HALF_W 50.0f
#define PC_BOX_HALF_H 49.0f

/* 同组再触发冷却（帧）。原作 exclusionPhysicsFrames 的移植等价物。
 * 40 帧 ≈ 0.67s @60fps：普通豌豆 200 世界单位/秒，0.67s 能飞 134 世界
 * 单位，超过 100 宽的触发框，保证 SnowPea->Pea 不会在框内被二次点着。 */
#define PC_COOLDOWN_FRAMES 40

enum { PC_GROUP_FIRE = 0, PC_GROUP_ICEFIRE = 1 };
_Static_assert(BULLET_PC_GROUP_COUNT == 2, "PC group count must match Bullet.pc_cd");

/* ---- 映射表 -------------------------------------------------------------- */

typedef struct {
    const char *src;   /* 源弹种名（TD_PROJECTILES[].name）*/
    const char *dst;   /* 目标弹种名 */
} PcRule;

typedef struct {
    const char  *plant;    /* 植物 saveName（TD_PLANTS[].saveName）*/
    const char  *group;    /* 原作 ProjectileChange 顶层配置名，仅用于审计 */
    int          group_id; /* 冷却分组（同组不重复转换）*/
    const PcRule *rules;
    int          count;
    float        offset_x; /* 原作 LocalTransform 的 x 偏移（世界单位）*/
} PcPlant;

/* 组 Fire —— Asset/Config/ProjectileChange/Single/Fire/
 * 原作共 8 条，这里只接端口有图元的 2 条；其余（Pow / Cyber / PeaArmor /
 * PeaBomb / SnowPeaArmor / ZombiePea）的目标弹种在本工程 TD_PROJECTILES
 * 里没有独立图元，硬接会让弹丸变成隐形或绿豌豆，故显式跳过。
 * 反查命令（pck 解包根目录）：
 *   ls .godot/exported/gameplay/Asset/Config/ProjectileChange/Single/Fire/ */
static const PcRule PC_RULES_FIRE[] = {
    /* v159：原作有两种火豌豆，不能都落到女王的 FirePea 上。
     *   FirePea  (idx 38) = 向日葵女王发射的追踪火豌豆（金色葵花籽）；
     *   FirePeaS (idx 14) = 普通豌豆经火焰点燃后的火豌豆（橙红核心，
     *              FirePeaS.tres 挂 BuffBurn / BuffRedHeat / 同格溅射）。
     * 移植端把点燃产物改到 FirePeaS，女王继续用 FirePea，弹种、动画、
     * 命中附带效果全部拆开。原作 PeaToFirePea.tres 的 config 层仍叫
     * FirePea，但移植端数值口径（40 伤害 + 燃烧）来自 FirePeaS.tres，
     * 见 battle_burn.h 头部注释。 */
    { "Pea",     "FirePeaS" },
    /* SnowPeaToPea.tres : SnowPeaDefault -> Pea/PeaDefault.tres
     * 寒冰豌豆的冰被火烤化，退回普通豌豆 —— 与原版火焰树桩一致。
     * 注意这条让映射表**有环**（SnowPea->Pea->FirePeaS），必须靠 pc_cd
     * 分组冷却挡住同组二次点燃，否则玩家永远只看到火豌豆。 */
    { "SnowPea", "Pea"     },
};

/* v334：僵尸专用点火规则。僵尸火炬树桩 PlantTorchwoodZ 的 ComponentSet
 * 在原作里挂的也是 Fire 组，但移植端 Fire 组只有 Pea/SnowPea 两条，僵尸弹
 * ZombiePea 当初显式跳过（原因见上）。这里单列一组规则，仍用 PC_GROUP_FIRE
 * 的 group_id=0 —— 只换规则表，不动 Bullet::pc_cd 数组长度
 * （BULLET_PC_GROUP_COUNT=2），存档布局零变化。目标 WhiteFirePea（idx 32）
 * 是原作 FireZombiePea 在移植端借用的白火豌豆图元，名字含 FirePea，
 * splat / 燃烧链路自动按火焰弹处理。 */
static const PcRule PC_RULES_ZOMBIE_FIRE[] = {
    /* ZombiePeaToFireZombiePea.tres */ { "ZombiePea", "WhiteFirePea" },
};

/* 组 IceFire —— Asset/Config/ProjectileChange/Single/IceFire/
 * 杂交版特有：冰焰类植物（冰炬高坚果 / 冰焰南瓜壳）把任何豌豆变成
 * 「冰焰豌豆」= 40 伤害 + 冰冻减速（IceFirePea.tres 的 hitCharacterEvent
 * 挂的是 TowerDefenseCharacterBuffIceSpeedDown）。 */
static const PcRule PC_RULES_ICEFIRE[] = {
    /* PeaToIceFirePea.tres     */ { "Pea",      "IceFirePea" },
    /* SnowPeaToIceFirePea.tres */ { "SnowPea",  "IceFirePea" },
    /* FirePeaToIceFirePea.tres */ { "FirePea",  "IceFirePea" },
    /* v159：两种火豌豆图元已拆开，但同属火系（原作 MegaFire 组里也把
     * FirePeaS 单独列了一条），冰焰转换一并当作火系源。 */
                                  { "FirePeaS",  "IceFirePea" },
};

/* 植物表。offset_x 来自各自 Definitions/ 下的 .res 的 LocalTransform。 */
static const PcPlant PC_PLANTS[] = {
    { "PlantFirenut",        "Fire",    PC_GROUP_FIRE,    PC_RULES_FIRE,    2,  3.0f },
    { "PlantPumpkinFire",    "Fire",    PC_GROUP_FIRE,    PC_RULES_FIRE,    2,  0.0f },
    /* v90 原作火炬树桩：ChangeProjectileSingleConfig 的 Fire 组，
     * Pea->FirePeaS（20->40）与 SnowPea->Pea（冰被烤化）两条规则与火焰坚果同款。
     * TowerDefensePlantTorchwood.cs 本身只有夜间 _light 表现，转换能力全在
     * ComponentSet 里，所以 .res 抓不到、meta flags=0 —— 必须在这里登记。
     * offset_x 取格子中心（0.0f，与单格 PlantPumpkinFire 一致）：本工程
     * 资源里未复核到原作 Torchwood Definition 的 LocalTransform 偏移，
     * 若日后解出再按 .res 覆盖。 */
    { "PlantTorchwood",      "Fire",    PC_GROUP_FIRE,    PC_RULES_FIRE,    2,  0.0f },
    /* v334：僵尸火炬树桩 —— 图鉴「能点燃僵尸豌豆」。单独一套规则，只把
     * ZombiePea 变 WhiteFirePea（火焰僵尸豌豆），不影响它自己的 Pea/SnowPea。 */
    { "PlantTorchwoodZ",     "Fire",    PC_GROUP_FIRE,    PC_RULES_ZOMBIE_FIRE, 1, 0.0f },
    /* v371：女王向日葵像火焰坚果一样点燃穿过它的豌豆（Pea->FirePeaS、
     * SnowPea->Pea）。它自身发射的 FirePea 不在规则源里，不会被二次转换。 */
    { "PlantQueenSunFlower", "Fire",    PC_GROUP_FIRE,    PC_RULES_FIRE,    2,  0.0f },
    /* v329（用户 2026-11-26）：骄阳睡莲 PlantSunPad 不再点燃豌豆 —— 本行从
     * 点火植物表移除，pc_plant_of() 查不到它，穿过的豌豆原样保留（不再变
     * FirePeaS、不再挂燃烧）。注意只删这一行：火焰坚果 / 南瓜火 / 火炬树桩
     * 三条 Fire 规则照旧，IceFire 组也不动。莲叶自身的站立火焰仍会灼伤
     * 上方植物与附近僵尸（battle_plant_auras.c::battle_plant_aura_sunpad），
     * 那不是「燃烧豌豆」，用户未要求取消，保持原样。 */
    { "PlantSnowwood",       "IceFire", PC_GROUP_ICEFIRE, PC_RULES_ICEFIRE, 4,  3.0f },
    { "PlantFireTallnut",    "IceFire", PC_GROUP_ICEFIRE, PC_RULES_ICEFIRE, 4,  3.0f },
    { "PlantPumpkinFireIce", "IceFire", PC_GROUP_ICEFIRE, PC_RULES_ICEFIRE, 4, -0.5f },
};
#define PC_PLANT_COUNT ((int)(sizeof(PC_PLANTS) / sizeof(PC_PLANTS[0])))

/* 目标弹种的数值。伤害取原作 projectile config 的 baseDamage；
 * frozen / fire 是移植端的等价标记（battle_damage.c 读 frozen 挂减速）。 */
typedef struct {
    const char *name;
    float       base_dmg;
    int         frozen;
    int         fire;
} PcTarget;

static const PcTarget PC_TARGETS[] = {
    { "Pea",        20.0f, 0, 0 },  /* PeaDefault.tres  */
    { "FirePeaS",   40.0f, 0, 1 },  /* FirePeaS.tres：v159 点燃产物 */
    { "FirePea",    40.0f, 0, 1 },  /* FirePea.tres：女王弹（冰焰串联兜底） */
    /* v334：点燃僵尸豌豆的产物（原作 FireZombiePea.tres，baseDamage 40 +
     * BuffBurn）。移植端借 WhiteFirePea 弹种/图元，数值按火豌豆口径。 */
    { "WhiteFirePea", 40.0f, 0, 1 },
    /* v303：冰焰豌豆回到**强减速**（frozen=1）。v208 曾整颗弹改挂弱冰冻，
     * 现按维护者 2026-11-15 新规格：主目标强减速，弱减速只给 0.5 格溅射
     * 目标，见 battle.c::icefire_pea_after_hit()。fire=0 是刻意的 ——
     * Bullet.fire 会在 bullet_hit 里调 battle_zombies_fire_thaw()，冰弹
     * 不该把僵尸原有的冰封/减速烤化。 */
    { "IceFirePea", 40.0f, 1, 0 },  /* IceFirePea.tres（v303 强减速） */
};
#define PC_TARGET_COUNT ((int)(sizeof(PC_TARGETS) / sizeof(PC_TARGETS[0])))

/* ---- 查表小工具 ---------------------------------------------------------- */

static int pc_ptype_of(const char *name) {
    if (!name) return 0;
    for (int i = 1; i < TD_PROJECTILE_COUNT; ++i)
        if (!strcmp(TD_PROJECTILES[i].name, name)) return i;
    return 0;
}

static const PcTarget *pc_target_of(const char *name) {
    for (int i = 0; i < PC_TARGET_COUNT; ++i)
        if (!strcmp(PC_TARGETS[i].name, name)) return &PC_TARGETS[i];
    return NULL;
}

/* 植物类型 -> 点火植物条目（按 saveName 匹配，不依赖任何枚举顺序）*/
static const PcPlant *pc_plant_of(int plant_type) {
    /* 只记静态规则编号，绝不缓存单株状态；0 未查，-1 非点火植物。 */
    static signed char rules[TD_PLANT_COUNT + 1];
    _Static_assert(PC_PLANT_COUNT <= 127, "ignition rule index must fit");
    if (plant_type <= 0 || plant_type > TD_PLANT_COUNT) return NULL;
    int rule = rules[plant_type];
    if (rule) return rule > 0 ? &PC_PLANTS[rule - 1] : NULL;
    const TowerDefensePlantRow *d = pb_row_of(plant_type);
    if (!d || !d->saveName) return NULL;
    for (int i = 0; i < PC_PLANT_COUNT; ++i) {
        if (strcmp(PC_PLANTS[i].plant, d->saveName)) continue;
        rules[plant_type] = (signed char)(i + 1);
        return &PC_PLANTS[i];
    }
    rules[plant_type] = -1;
    return NULL;
}

/* 在指定植物的规则里查源弹种 -> 目标弹种下标；无匹配或目标缺失返回 0。
 * 目标等于源时也返回 0：一是防止映射表写反后掩盖配置错误，二是保证
 * 「已点燃」的弹丸不会被反复重设伤害。
 *
 * 这张表同时充当「哪些弹丸会被点燃」的唯一白名单：原作的
 * ChangeProjectileSingleConfig 是按 projectileName 匹配的，不是按弹道
 * 标志匹配的。所以这里**不**排除 lob / track / pierce / angle / aoe ——
 * 只要弹种是豌豆（Pea / SnowPea / FirePea / FirePeaS），不管它是平射、
 * 扇形、36 向全圆还是抛射，穿过火焰南瓜头都该被点燃；而玉米炮弹
 * (CabbageCob)、刺雨 (Spike)、流星 (Star) 等根本不在表里，自然不受影响。 */
static int pc_lookup(const PcPlant *pp, int src_ptype) {
    if (!pp || src_ptype <= 0 || src_ptype >= TD_PROJECTILE_COUNT) return 0;
    const char *src = TD_PROJECTILES[src_ptype].name;
    for (int i = 0; i < pp->count; ++i) {
        if (strcmp(pp->rules[i].src, src)) continue;
        int dst = pc_ptype_of(pp->rules[i].dst);
        return dst == src_ptype ? 0 : dst;
    }
    return 0;
}

/* ---- 对外接口 ------------------------------------------------------------ */

int battle_projectile_change_ptype(int plant_type, int src_ptype) {
    return pc_lookup(pc_plant_of(plant_type), src_ptype);
}

int battle_projectile_change_is_fire(int ptype) {
    if (ptype <= 0 || ptype >= TD_PROJECTILE_COUNT) return 0;
    return strstr(TD_PROJECTILES[ptype].name, "FirePea") != NULL;
}

/* 就地替换弹丸：换图元（ptype）、换伤害、换命中附带效果。
 * 速度 / 弹道 / 射程 / 出膛点全部沿用原来那颗弹丸 —— 原作也只换
 * projectileData，不重新发射，所以任意角弹被点燃后方向完全不变。 */
static void pc_apply(Bullet *b, int dst_ptype) {
    const PcTarget *t = pc_target_of(TD_PROJECTILES[dst_ptype].name);
    b->ptype = dst_ptype;
    if (!t) return;               /* 没登记数值就只换图元 */
    b->dmg = t->base_dmg;
    b->frozen = t->frozen;
    b->fire = t->fire;
    /* v303（维护者 2026-11-15）：冰焰豌豆回到强减速，v208 的「整颗弹
     * 改弱冰冻」已撤销。这里只清掉可能残留的 frozen_weak，避免
     * SnowPea->IceFirePea 这类串联把两段冰一起带上。 */
    if (!strcmp(TD_PROJECTILES[dst_ptype].name, "IceFirePea"))
        b->frozen_weak = 0;
}

void battle_projectile_change_update(Game *g) {
    BattleProjectileSlots active;
    battle_projectile_change_collect(g, &active);
}

void battle_projectile_change_collect(Game *g, BattleProjectileSlots *active) {
    active->count = 0;
    if (!g) return;

    /* v96：原作 ChangeProjectileComponent.PlayChangeAudioOncePerFrame() ——
     * changeAudio 一帧只响一次，不是每颗被点燃的豌豆各响一次。
     * 32 个点火配置的 changeAudio 全是 "FireHit"，所以这里写死常量。 */
    int change_audio_played = 0;

    /* 冷却先递减（每帧一次）。转换发生在下面，本帧新置的冷却不会被立刻扣掉。 */
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &g->bullets[i];
        if (!b->used) continue;
        active->slot[active->count++] = (uint16_t)i;
        for (int k = 0; k < BULLET_PC_GROUP_COUNT; ++k)
            if (b->pc_cd[k] > 0) b->pc_cd[k]--;
    }
    if (!active->count) return;

    const int cols = COLS;
    for (int r = 0; r < g->rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            /* 一格里任意槽位挂着点火植物都生效（火焰南瓜壳是 SURROUND 槽的
             * 壳，罩着别的植物时同理）。同格若同时有 Fire 与 IceFire 两组，
             * 两组各自处理一次，形成原作那样的「火系弹 -> IceFirePea」串联。 */
            for (int s = 0; s < TD_SLOT_COUNT; ++s) {
                const Plant *p = &g->plants[r][c][s];
                if (!p->used) continue;
                const PcPlant *pp = pc_plant_of(p->type);
                if (!pp) continue;
                const float shot_y = terrain_cell_shot_y(g,r,c);
                /* 原作 GetMapCellPlantPos(): x = gridBeginPos.X + col*gridSize.X
                 * + gridSize.X/2，即格子中心；触发框以它为原点再叠加 LocalTransform。
                 * 两格植物用统一 helper 取中心（当前点火植物都是单格，保持兼容）。 */
                const float plant_cx = terrain_plant_cx(r,c,pb_plant_col_span(p->type))
                                       + S(pp->offset_x);

                for (int i = 0; i < active->count; ++i) {
                    Bullet *b = &g->bullets[active->slot[i]];
                    /* 只点燃植物阵营的弹；僵尸吐的豌豆不该被己方火炬强化。
                     * v334 例外：僵尸火炬树桩 PlantTorchwoodZ 的规则表只认
                     * ZombiePea，且它点的就是僵尸阵营弹（图鉴「能点燃僵尸豌豆」），
                     * 所以这条规则表放行 BULLET_CAMP_ZOMBIE —— 其他点火植物
                     * （火焰坚果/南瓜火/火炬树桩/冰焰系）仍只点植物阵营弹。 */
                    if (b->camp != BULLET_CAMP_PLANT &&
                        !(pp->rules == PC_RULES_ZOMBIE_FIRE &&
                          b->camp == BULLET_CAMP_ZOMBIE)) continue;
                    /* 同组已转换过：挡住 SnowPea->Pea->FirePeaS 这类二次点燃。 */
                    if (b->pc_cd[pp->group_id] > 0) continue;
                    if (fabsf(b->x - plant_cx) > S(PC_BOX_HALF_W)) continue;
                    if (b->angle) {
                        /* 任意角弹会跨行，按**实际 y** 落在哪一行就由哪一行点燃；
                         * 之前用 b->row（发射行）判定，斜着飞过来的豌豆一颗都点不着。 */
                        if (fabsf(b->y - shot_y) > S(PC_BOX_HALF_H)) continue;
                    } else if (b->row != r) {
                        continue;
                    }

                    int dst = pc_lookup(pp, b->ptype);
                    if (!dst) continue;
                    pc_apply(b, dst);
                    /* v283（维护者 2026-11-14）：「把火炬坚果的灼伤伤害去掉」。
                     * 只标记点火源是火炬坚果的这一发 —— 直伤 40 与 1.25 格
                     * 10 点溅射不变，仅 battle.c::fire_pea_after_hit() 不再给它
                     * 挂持续烧灼。火炬树桩/火焰南瓜壳点出来的火豌豆照旧烧。 */
                    b->no_burn = pp->plant && !strcmp(pp->plant, "PlantFirenut");
                    b->pc_cd[pp->group_id] = PC_COOLDOWN_FRAMES;
                    if (!change_audio_played) {
                        audio_sfx_play("FireHit");
                        change_audio_played = 1;
                    }
                }
            }
        }
    }
}
