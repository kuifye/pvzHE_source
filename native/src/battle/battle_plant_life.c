#include "plant_sprite.h"
/* battle_plant_life.c —— 植物销毁的唯一入口。
 *
 * 所有细节（为什么集中、顺序怎么排）见头文件注释。这里只强调一件事：
 * 新增一种死法时，只加一个 PlantDeathCause 并在调用点传对，不要在别的
 * 文件里再写 p->used = 0 —— 那会重新长出一条不跑亡语的旁路。
 */

#include "battle_plant_life.h"
#include <math.h>              /* v317：伪装樱桃分段爆炸用 ceilf */
#include "battle_plant_mote_pool.h"
#include "battle_plant_magnet.h"
#include "battle_render.h"     /* v313：砸扁残影抓「这一刻的那一帧」 */
#include "plant_behavior.h"
#include "audio_sfx.h"
#include "battle_hit_flash.h"  /* 受击闪亮：plant_apply_damage 统一置位 */
#include "battle_world.h"     /* v305：battle_inspiration_plant_gone */
#include "battle_common.h"    /* v319：冻结免疫位统一判定 */
#include "battle_geometry.h"  /* v319：伪装向日葵按格中心喷阳光（cell_cx/cell_cy） */

/* ---- v134 按槽位地址反推本体格位 ------------------------------------
 * Plant.row/col 在旧落位路径里没被初始化（memset 后恒 0）；渲染与大部分
 * 玩法按 plants[r][c][slot] 下标走，所以一直没暴露，唯独销毁路径直接读
 * p->row（亡语定位、砸扁残影、护盾解绑），结果所有遗言都落在 (0,0)。
 * 这里以数组位置为权威来源，并把字段自愈写回，兼容快照恢复 / 后续新增
 * 的落位路径；p 不在数组内时才退回字段原值。 */
static void plant_cell_locate(Game *w, Plant *p, int *row, int *col) {
    for (int r = 0; r < MAX_ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            for (int s = 0; s < TD_SLOT_COUNT; ++s)
                if (p == &w->plants[r][c][s]) {
                    *row = r; *col = c;
                    p->row = r; p->col = c;
                    return;
                }
    *row = p->row;
    *col = p->col;
}

/* ---- 死法 -> 是否跑遗言 ----------------------------------------------
 * 原作 DestroyComponent.DestroyAsync(bool freeInstance, ...)：
 *     if (freeInstance && !character.suppressDeathrattles)
 *         ExecuteDeathEvents(character);
 * 铲除 / 覆盖 / 回收走的是 freeInstance = false，所以不跑。
 * 被打死（啃、砸、碾、子弹）才是 true。 */
static int cause_runs_deathrattle(PlantDeathCause cause) {
    switch (cause) {
    case PLANT_DIE_EATEN:
    case PLANT_DIE_SMASH:
    case PLANT_DIE_CRUSH:
    case PLANT_DIE_BULLET:
        return 1;
    default:
        return 0;
    }
}

/* 护盾是「宿主身上的一个状态」，SURROUND 槽的壳实体只负责表现与占格。
 * 所以两边必须同时摘：宿主没了壳要跟着没，壳没了宿主的字段要跟着清。
 * 这里直接清字段，不递归调用 plant_destroy —— 壳是附属物，没有自己的
 * 亡语，递归只会把调用栈绕成环。 */
void plant_shield_unbind(Game *w, Plant *p) {
    if (!w || !p || !p->used) return;
    if (p->row < 0 || p->row >= w->rows) return;
    if (p->col < 0 || p->col >= COLS) return;

    /* 方向一：p 是宿主 —— 把挂在它身上的壳一起摘掉。 */
    if (p->shield != 0) {
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            Plant *cover = &w->plants[p->row][p->col][sl];
            if (cover == p || !cover->used) continue;
            if (cover->type != p->shield) continue;
            cover->hp = 0.0f;
            cover->used = 0;
        }
        p->shield = 0;
        p->shield_hp = 0;
    }

    /* 方向二：p 是壳 —— 清掉宿主的关联，否则壳已经不在场上还替植物挨打。 */
    if (p->slot == TD_SLOT_SURROUND) {
        for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
            Plant *host = &w->plants[p->row][p->col][sl];
            if (host == p || !host->used) continue;
            if (host->shield != p->type) continue;
            host->shield = 0;
            host->shield_hp = 0;
        }
    }
}

void plant_shield_attach(Game *w, Plant *host, int shell_type, float hp) {
    if (!w || !host || !host->used || shell_type <= 0) return;
    if (hp <= 0) hp = pdef(shell_type)->hitpoints;
    host->shield = shell_type;
    host->shield_hp = hp;
    /* 壳实体若已经在场上，血量立刻对齐。这里不走 plant_shield_sync：
     * 那个函数在「找不到壳实体」时会当成壳已碎去解绑，而本函数经常在
     * 壳还没落位（先种植物、后罩壳）时被调用。 */
    if (host->row >= 0 && host->row < w->rows &&
        host->col >= 0 && host->col < COLS) {
        Plant *cover = &w->plants[host->row][host->col][TD_SLOT_SURROUND];
        if (cover->used && cover->type == shell_type) cover->hp = (float)hp;
    }
}

/* 宿主血量 -> 壳实体。壳被打空就解绑（plant_shield_unbind 会把宿主上的
 * shield / shield_hp 清成 0 并把壳实体撤下），这样「壳碎」只有一条路径，
 * 不会出现宿主还记着一个已消失的壳。 */
void plant_shield_sync(Game *w, Plant *host, int shield_type) {
    if (!w || !host || !shield_type) return;
    if (host->row < 0 || host->row >= w->rows) return;
    if (host->col < 0 || host->col >= COLS) return;
    Plant *cover = &w->plants[host->row][host->col][TD_SLOT_SURROUND];
    if (!cover->used || cover->type != shield_type || host->shield_hp <= 0) {
        plant_shield_unbind(w, host);
        return;
    }
    cover->hp = (float)host->shield_hp;
}

/* v135：按格子重建壳与宿主的绑定。
 *
 * 为什么要有这一层：以前「种壳」和「先种植物后罩壳」两条路径各写了一遍
 * attach，玩家种植那条还写死 &plants[r][c][TD_SLOT_GROUND]。而原作允许把
 * 南瓜壳套在水生植物 / 莲叶 / 花盆上（pb_can_place 用 pb_shield_host_slot
 * 认可这四类宿主），此时 GROUND 槽是空的，base->used == 0，绑定整个丢掉：
 * 壳只是个贴图，僵尸照啃里面的植物 —— 就是玩家反馈的「护盾不保护」。
 * 另外 plant_place_init 只有「壳 -> 宿主」单向，先有壳再落宿主时不接管。
 * 现在所有落位路径收口到这里，两个方向一起解决。 */
void plant_shield_bind_cell(Game *w, int r, int c) {
    if (!w || r < 0 || r >= w->rows || c < 0 || c >= COLS) return;
    Plant *cover = &w->plants[r][c][TD_SLOT_SURROUND];
    if (!cover->used || cover->type <= 0) return;

    unsigned occ = 0;
    for (int k = 0; k < TD_SLOT_COUNT; k++)
        if (k != TD_SLOT_SURROUND && w->plants[r][c][k].used)
            occ |= 1u << k;
    int hs = pb_shield_host_slot(occ);
    /* v137：空地上直接种下的孤壳是**合法**的独立植物（玩家主动种），
     * 不产生 shield 绑定，按裸植物承伤 / 被啃。以后同格补种宿主时，
     * 所有落位路径都会再调本函数，那时 hs >= 0 会自动把它接管成护盾。
     * 关卡预置 / 亡语接替 / 魔术豆复原经 battle_actions_preplant() 挡住，
     * 不会走到这里。 */
    if (hs < 0) return;      /* 孤壳不绑定，按裸植物算 */
    Plant *host = &w->plants[r][c][hs];

    /* 换宿主时不要沿用旧宿主的血量：按壳实体当前 hp 重新挂。
     * 同一对关系且壳还活着时走 sync，保留已挨过的伤害，不白送满血。 */
    if (host->shield == cover->type && host->shield_hp > 0) {
        plant_shield_sync(w, host, cover->type);
        return;
    }
    plant_shield_attach(w, host, cover->type, cover->hp);
}

/* 砸扁记账：把一株「被砸扁」的植物记进 Game 的暂存表，等砸击结算的
 * 调用方统一推成 SquashVisual。满了就丢，绝不让这张表溢出。
 *
 * v313：这里同时抓「这一刻正在播的那一帧」（battle_render.c::battle_squash_capture）。
 * 必须在这里抓而不是等 flush：flush 在砸击结算末尾，那时 p->used 已经是 0，
 * 槽位里的视觉时钟 / 状态 / 脚底锚点全没了。抓的是参数不是贴图，所以
 * 之后不用关心分页 PNG 是否解码完成。 */
static void smash_husk_record(Game *w, const Plant *p) {
    if (w->smash_husk_n >= SMASH_HUSK_MAX) return;
    SmashHusk *hk = &w->smash_husks[w->smash_husk_n++];
    hk->type = p->type;
    hk->row  = p->row;
    hk->col  = p->col;
    battle_squash_capture(w, p, &hk->snap);
}

/* 伤害种类 -> 死法。只有 SMASH 会额外穿透护盾，映射表在这里一眼看全。 */
static PlantDeathCause cause_of_hurt(PlantHurtKind kind) {
    switch (kind) {
    case PLANT_HURT_SMASH:  return PLANT_DIE_SMASH;
    case PLANT_HURT_CRUSH:  return PLANT_DIE_CRUSH;
    case PLANT_HURT_SCORCH:
    case PLANT_HURT_BULLET: return PLANT_DIE_BULLET;
    default:                return PLANT_DIE_EATEN;
    }
}

/* ---- v317 伪装樱桃炸弹（PlantDisguiserCherry）---------------------------
 * 原作 TowerDefensePlantDisguiserCherry.cs 的两个入口：
 *   _Ready      hpNextInterval = hitpoints / 6; hpNext = hitpoints - interval
 *   BatchUpdate while (hitpoints <= hpNext) { hpNext -= interval; Explode(); }
 *   DestroySet  非铲除时 while (hpNext >= 0) { hpNext -= interval; Explode(); }
 * 即「血分 6 段，每跌破一个 1/6 在本格炸一次；死亡那一击把剩余的段一次爆完」。
 *
 * 移植不去存 hpNext：直接用「受击前后各自落在第几段」推导本次该炸几次。
 *   · 不用给 Plant 加字段（不动结构布局 / 存档）；
 *   · 回血、快照恢复都不会留下脏阈值；
 *   · 一口咬穿 6 段（巨人一锤）会连炸 6 次，与原作 while 循环同口径。
 * 死亡时 hp 归零那一击自然算出「剩余全部段」，所以不必单独写 DestroySet。
 *
 * 数值：原作 ExplodeComponent 那份 .res 没被 pck 扫出来（伪装系 4 株的
 * ComponentSet 都不带 ExplodeDefinition），这里按「纸板被啃一口就反击」
 * 的定位取单格 600 —— 6 段合计 3600 损伤潜力，但只能打本格，炸死啃它的
 * 僵尸之后就不再掉血，所以实际通常只炸 1~2 下。 */
#define DISG_CHERRY_SEGMENTS 6
#define DISG_CHERRY_RANGE    0.5f     /* explode_grid_hit 按 (int) 截断 -> 单格 */
#define DISG_CHERRY_HURT     600.0f

/* ---- v319 伪装的向日葵（PlantDisguiserSunFlower）-----------------------
 * 原作没有被动产阳光（数据表 produceInterval=0 是对的），它走的是
 * ProduceComponent 的「受伤触发」：每累计失去 37 点血产 25 阳光。
 * 杂交版 wiki 与客户端说明同一口径：300 血 → 8 次 → 合计 200 阳光。
 * pck 里 TowerDefensePlantDisguiserSunFlower.scn 的 ComponentSet 只有
 * 一个 ProduceComponent（sunNum=25 / produceType=Sun），没有独立计时器，
 * 所以不必给 Plant 加字段 —— 与伪装樱桃一样按血量推导跨段数。 */
#define DISG_SUNFLOWER_STEP_HP  37.0f
#define DISG_SUNFLOWER_SUN      25

static void disg_cherry_burst(Game *w, const BattlePlantEffects *fx,
                              int row, int col, int count) {
    if (count <= 0) return;
    PbExplode ex;
    memset(&ex, 0, sizeof ex);
    ex.method = PB_EXP_RANGE;
    ex.rangeX = DISG_CHERRY_RANGE;
    ex.rangeY = DISG_CHERRY_RANGE;
    ex.hurt   = DISG_CHERRY_HURT;
    for (int i = 0; i < count; ++i) {
        /* 原作 DestroySet 每次 Explode 前 AudioPlay("ExplodeCherrybomb")。 */
        audio_sfx_play("ExplodeCherrybomb");
        /* 本株没有自己的爆炸素材；原作给的也是 CHERRY_BOMB_EXPLOSION 场景，
         * 所以借用樱桃炸弹的爆炸云（按名字查 explosion_cloud_kind）。 */
        battle_plants_explode_visual(w, &ex, row, col, "PlantCherryBomb");
        battle_plants_explode(w, fx, &ex, row, col, 0);
    }
}

/* 壳实体（SURROUND 槽）：同格有宿主认领它时不是独立伤害目标，伤害转给
 * 宿主，由宿主的护盾逻辑吃掉。找不到宿主 = v137 起玩家可以直接种在空地上
 * 的孤壳，它是有血量的合法植物，按普通植物结算（自己挨啃、自己掉血）。
 * 以后同格来了宿主，plant_shield_bind_cell() 会把它接管成护盾。 */
Plant *plant_damage_target(Game *w, Plant *p) {
    if (!w || !p || !p->used) return NULL;
    if (p->slot != TD_SLOT_SURROUND) return p;
    if (p->row < 0 || p->row >= w->rows) return p;
    if (p->col < 0 || p->col >= COLS) return p;
    for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
        Plant *host = &w->plants[p->row][p->col][sl];
        if (host->used && host != p && host->shield == p->type) return host;
    }
    return p;
}

int plant_damage_targets_cell(Game *w, int row, int col, Plant **out) {
    if (!w || !out || row < 0 || row >= w->rows || col < 0 || col >= COLS) return 0;
    int count=0;
    for (int sl=0;sl<TD_SLOT_COUNT;sl++) {
        Plant *p=plant_damage_target(w,&w->plants[row][col][sl]);
        if (!p) continue;
        int i;for(i=0;i<count;i++)if(out[i]==p)break;
        if(i==count)out[count++]=p;
    }
    return count;
}

float plant_apply_damage(Game *w, Plant *p, float dmg, PlantHurtKind kind,
                         const BattlePlantEffects *fx) {
    if (!w || !p || !p->used || dmg <= 0.0f) return 0.0f;
    /* v378：生命重塑者不会死、不会被僵尸吃 / 砸 / 碾 / 子弹打掉。 */
    if (pb_is_relife(p->type)) return 0.0f;
    p = plant_damage_target(w, p);
    if ((kind == PLANT_HURT_BITE || kind == PLANT_HURT_SMASH || kind == PLANT_HURT_CRUSH) &&
        battle_plant_is_magnet_mine(p->type)) {
        int row, col;
        plant_cell_locate(w, p, &row, &col);
        if (battle_plants_magnet_mine_explode(w, fx, p, row, col)) return 0.0f;
    }
    /* ---- v289：原版「可攻击但无敌」的灰烬 / 上膛土豆雷 / 起跳倭瓜 ----
     * 依据 PVZ-XPLAT Zombie.cpp:7046 Eat()：StartEating() 之后对这些植物
     * 直接 return，一血不掉；Plant.cpp:2346 Squish() 也是就地 DoSpecial()
     * 引爆而非压扁。移植版 v139 把这件事错做成「索敌时就整株排除」，于是
     * 巨人根本不把上膛土豆雷当目标、冰车又把它碾掉吞了接触引爆。
     * 现在索敌侧（battle_zombies.c::zombie_find_plant_in_col / span_body）
     * 不再过滤它们，改在这里统一免伤：啃食 / 砸击 / 敌方子弹都进不来，
     * 它们能正常走完引爆演出或接触引爆，绝不会在引爆过程被吃掉。
     *
     * 口径必须与 battle_zombies.c::plant_bite_immune() 逐条对齐 ——
     * **asleep 门只挡「灰烬 / 倭瓜」那一支**，不是四支一起挡：
     *   · 上膛土豆雷（armed）          —— PotatoComponent.ProtectsFromBites，
     *     原版 Eat() 的 `if (POTATOMINE && mState != NOTREADY) return;`
     *     没有 !mIsAsleep 门，移植侧 plant_blocks_bite 也排在 asleep 之前；
     *   · 整个 squash 序列              —— SquashComponent.running，同上；
     *   · exploding / 引信计时中的灰烬   —— ExplodeComponent.explode.explode，
     *     原版 Eat() 这一支是 `{ if (!mIsAsleep) return; }`，睡着的灰烬照常
     *     掉血、被啃死也不炸（见 v279 考证）。
     * 砸击命中上膛土豆雷的强制引爆由 zombie_smash_resolve() 负责，这里只管
     * 「打不死」，两边职责不重叠；碾压那条不经过本函数，另在
     * zombie_update_crush() 用同一判据跳过销毁。 */
    if ((pb_is_potato_mine(p->type) && p->armed) || p->squash_phase)
        return 0.0f;
    if (!p->asleep && (p->exploding || p->explode_timer > 0.0f))
        return 0.0f;
    /* v208 海草系拖拽期间本体无敌。
     * 原作 TanglekelpComponent.DragAsync() 进拖拽那一刻就
     *   owner.instance.invincible = true;（TanglekelpComponent.cs:385）
     * 0.5 秒的拖拽演出不许被别处的牙打断 —— 否则围着几只僵尸时，海草
     * 半途被啃死、被抓住的那只又原地站起来，观感就是「拖了一半放手」。
     * 只在 kelp_t > 0（正在拖）期间免伤；没抓到时照常被啃。 */
    if (p->kelp_t > 0.0f) {
        const char *kn = pdef(p->type)->saveName;
        if (kn && (!strcmp(kn, "PlantTanglekelp") || !strcmp(kn, "PlantTanglekelpH")))
            return 0.0f;
    }
    /* ---- v302 原始钢刺果：biteHurt / explosionHurt 一路的单次封顶 ------
     * pck 给它配的 5 个伤害上限全是 1000。砸击 / 碾压那两路已经由
     * pb_smash_hurt() / pb_spike_hurt() 在僵尸侧按「每次」结算（一锤可能
     * 有多段 hits，不能在这里再钳一次）；这里补啃食与敌方子弹/爆炸，
     * 让 8000 血真的要挨够次数，不会被一发高伤弹直接打穿。
     * 名单与数值口径见 plant_behavior.c::pb_impact_hurt_cap()。 */
    if (kind != PLANT_HURT_SMASH && kind != PLANT_HURT_CRUSH) {
        float cap = pb_impact_hurt_cap(p->type);
        if (cap > 0.0f && dmg > cap) dmg = cap;
    }

    /* 受击闪亮：所有分支（护盾吸收 / 砸击秒杀 / 本体扣血）都算挨打，
     * 对应原版 Plant.cpp:885 mEatenFlashCountdown 与杂交版
     * HurtComponent.ApplyFeedback()。放在重定向之后，亮的是真正承伤那株。 */
    /* v304 全息激光坚果躺倒期间完全承不到伤（原作 SetupBaseState() 把
     * maskFlags 改成 8、physiqueTypeFlags |= 0x10，正是为了让它当「残骸」。
     * 放在受击闪亮之前：投影已经塌缩了，再闪一下反而穿帮。 */
    if (p->holo_down) return 0.0f;
    hit_flash_trigger(&p->hit_flash_t);

    if (kind == PLANT_HURT_BITE && pb_is_guard_nut(p->type)) {
        if (p->guard_lethal_cd > 0.0f && p->guard_lethal_cd <= GUARD_NUT_BLOCK_SEC)
            return 0.0f;
        if (p->guard_hp >= 1.0f && p->guard_hp <= GUARD_NUT_MAX_LAYERS) {
            p->guard_hp -= 1.0f;
            p->guard_lethal_cd = GUARD_NUT_BLOCK_SEC;
            audio_sfx_play("ShieldHit");
            return 0.0f;
        }
    }

    if (p->shield && kind != PLANT_HURT_SCORCH) {
        /* 砸击穿透护盾：壳（南瓜头一类）在原作里是「一锤必杀」的独立实体
         * （pb_smash_hurt("PlantPumpkin") = -1），砸击又按格结算 —— 壳挡不住
         * 砸击。整格交出去：宿主连同壳一起被砸扁，玩家要重新种 + 重新套壳。 */
        if (kind == PLANT_HURT_SMASH) {
            plant_destroy(w, p, PLANT_DIE_SMASH, fx);
            return dmg;
        }
        /* 其余伤害走原作 _ShieldAbsorbDamage：护盾吃掉能吃的部分，
         * 剩余溢出打本体（不是整体丢弃）。 */
        if (p->shield_hp > 0) {
            int cover_type = p->shield;
            float overflow = dmg - (float)p->shield_hp;
            if (overflow >= 0.0f) {
                /* Unbind while the original shell type is still available. */
                plant_shield_unbind(w, p);
                if (overflow == 0.0f) return 0.0f;
                dmg = overflow;
            } else {
                p->shield_hp -= dmg;
                plant_shield_sync(w, p, cover_type);   /* 壳被打空会被一起解绑 */
                return 0.0f;
            }
        } else {
            /* 残壳：关系还挂着但血量已经空了（比如关卡数据、存档恢复
             * 留下的），先摘干净再按裸植物结算，别让它继续挡刀。 */
            plant_shield_unbind(w, p);
        }
    }

    float hp_before = p->hp;
    p->hp -= dmg;
    /* v317 伪装樱桃炸弹：跌破一个 1/6 就在本格炸一次，死亡那一击把剩余段
     * 一次爆完（见上面 disg_cherry_burst 的说明）。
     *
     * 「已跌破几段」用 ceil(hp/seg) 反推，不能用 int(hp/seg)：
     * 300 掉到 270 时 270/50 截断成 5、300/50 是 6，会误判成跨了一段；
     * ceil 把 250~300 这一段整段算作「没跌破」，才与原作
     * `while (hitpoints <= hpNext)` 的阈值语义一致。 */
    {
        const char *disg = pb_save_name(p->type);
        if (disg && !strcmp(disg, "PlantDisguiserCherry") && p->max_hp > 0.0f) {
            float seg = p->max_hp / (float)DISG_CHERRY_SEGMENTS;
            if (seg > 0.0f) {
                float hp_now = p->hp > 0.0f ? p->hp : 0.0f;
                int gone_before = DISG_CHERRY_SEGMENTS - (int)ceilf(hp_before / seg);
                int gone_after  = DISG_CHERRY_SEGMENTS - (int)ceilf(hp_now / seg);
                int bursts = gone_after - gone_before;
                if (bursts > 0) {
                    int row = 0, col = 0;
                    plant_cell_locate(w, p, &row, &col);
                    disg_cherry_burst(w, fx, row, col, bursts);
                }
            }
        }
    }
    /* v319 伪装的向日葵：每累计失去 DISG_SUNFLOWER_STEP_HP 点血产 25 阳光。
     * 这里必须用**整数截断**（不是伪装樱桃那个 ceil）：语义是「每满 37 点
     * 掉一次」，300→263 时 (300-263)/37 = 1 次，300→264 时 = 0 次。
     * 一次啃穿多段（巨人一锤）会一次掉多颗，与原作按段结算一致。 */
    {
        const char *dsf = pb_save_name(p->type);
        if (dsf && !strcmp(dsf, "PlantDisguiserSunFlower") && p->max_hp > 0.0f) {
            float hp_now = p->hp > 0.0f ? p->hp : 0.0f;
            int lost_before = (int)((p->max_hp - hp_before) / DISG_SUNFLOWER_STEP_HP);
            int lost_after  = (int)((p->max_hp - hp_now) / DISG_SUNFLOWER_STEP_HP);
            int drops = lost_after - lost_before;
            if (drops > 0) {
                int row = 0, col = 0;
                plant_cell_locate(w, p, &row, &col);
                for (int i = 0; i < drops; ++i)
                    battle_world_spawn_sun(w, cell_cx(col), cell_cy(row) - 10.0f,
                                           DISG_SUNFLOWER_SUN);
            }
        }
    }
    /* 魔法石坚果：**掉到伤害点的那一刻** CastHaste（原作在 DamagePoint
     * 变化时调用，不是「每挨一下都放」）。
     * 原作 TowerDefensePlantMagicStoneNut.cs:56 DamagePointReach()：
     *   if (!(damagePointName == "Damage0") && hp > 0 && !die) CastHaste();
     * 伤害点是 0.666 / 0.333 两级（与本题受伤页同一组阈值，见
     * plant_damage_catalog.h），所以一株坚果一生最多放两次，加上亡语
     * （DestroySet -> CastHaste）共三次。
     * v301 之前这里写的是「只要挨打就放」，被僵尸持续啃时等于全场植物
     * 永久 ×3 攻速 —— 与「每次破损时释放短暂强化」的图鉴描述明显不符。 */
    if (pb_is_haste(p->type) && !p->asleep && p->max_hp > 0.0f) {
        float r0 = hp_before / p->max_hp;
        float r1 = (p->hp > 0.0f ? p->hp : 0.0f) / p->max_hp;
        if ((r0 > 0.6667f && r1 <= 0.6667f) ||
            (r0 > 0.3333f && r1 <= 0.3333f))
            battle_plants_cast_haste(w);
    }
    if (p->hp > 0.0f) return dmg;
    /* v304 全息激光坚果：原作 Destroy() 被重写 —— 血量归零**不销毁**，
     * 而是走 SetupBaseState()：hp 回满 + SendStateEvent("ToDown")，
     * 之后 30 秒 DownIdle 再重新投影（见 battle_plants.c::plant_update_holo_down）。
     * 砸击 / 碾压 / 子弹三条路都汇聚到本函数，所以只在这里拦一次就够。 */
    {
        const char *dn = pdef(p->type)->saveName;
        /* v306：复活次数用尽就正常死亡，不再拦截。 */
        if (dn && !strcmp(dn, "PlantWallnutQX") && p->holo_down == 0 &&
            p->holo_revive < HOLO_REVIVE_MAX) {
            p->hp = (float)pdef(p->type)->hitpoints;
            p->holo_down = 1;
            p->holo_down_t = 0.0f;
            p->visual_action.kind = PLANT_VISUAL_DOWN;
            p->visual_action.elapsed = 0.0f;
            p->visual_time = 0.0f;
            return dmg;
        }
    }
    plant_destroy(w, p, cause_of_hurt(kind), fx);
    return dmg;
}

int plant_accepts_ladder(const Plant *p) {
    if (!p || !p->used || p->type < 1 || p->type > TD_PLANT_COUNT) return 0;
    const char *nm = pdef(p->type)->saveName;
    return pb_plant_height(p->type) >= 3 || p->slot == TD_SLOT_SURROUND ||
           p->shield || (nm && (strstr(nm, "nut") || strstr(nm, "Nut")));
}

void plant_ladder_revalidate(Game *w, int row, int col) {
    if (!w || row < 0 || row >= w->rows || col < 0 || col >= COLS) return;
    int supported = 0, has_ladder = 0;
    for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
        Plant *p = &w->plants[row][col][sl];
        if (!p->used) continue;
        if (p->ladder) has_ladder = 1;
        if (plant_accepts_ladder(p)) supported = 1;
    }
    if (!has_ladder || supported) return;
    for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
        Plant *p = &w->plants[row][col][sl];
        if (p->used) p->ladder = 0;
    }
}

void plant_destroy(Game *w, Plant *p, PlantDeathCause cause,
                   const BattlePlantEffects *fx) {
    plant_sprite_forget_instance(p);
    if (!w || !p || !p->used) return;

    /* 位置与类型在摘除前取好：遗言效果都要按本体格定位，等 used 归零后
     * 再读就成了空槽。 */
    int type = p->type;
    /* v378：僵尸侧死法一律不生效；玩家铲除、自身爆炸动画结束等仍正常移除。 */
    if (pb_is_relife(type) &&
        (cause == PLANT_DIE_EATEN || cause == PLANT_DIE_SMASH ||
         cause == PLANT_DIE_CRUSH || cause == PLANT_DIE_BULLET)) return;
    /* v134：遗言一律按槽位在 plants[][] 里的真实位置结算，不再信任
     * p->row/col。火爆坚果的整行火、砸扁残影、同格壳解绑都走这一处。 */
    int row, col;
    plant_cell_locate(w, p, &row, &col);

    /* v305 灵感菇：死了 / 被铲了，灵感菇卡槽 CD 立刻归零，可以再种一株。
     * 只归零，**不触发爆发** —— 爆发只发生在第 6 次灵感把 CD 减到 0 的
     * 那条路径（battle_world.c::insp_collect）。爆发自毁时用 insp_bursting
     * 跳过这里，避免和「全场刷新 + 换卡」打架。铲除 / 替换 / 超时等死法
     * 不跑亡语，但这条钩子不看死因，都会生效。 */
    if (!w->insp_bursting && type == battle_inspiration_lamp_type())
        battle_inspiration_plant_gone(w);

    /* v131：表内 13 个唤醒者在 Explode()/DestroySet() 里的 WakeUp。
     * 挂这里而不是 battle_plants_death_spawn()：一次性豆子走
     * PLANT_DIE_EXPLODE / TIMEOUT，那两条 dead cause 不跑亡语，会整批漏掉。
     * 必须在 p->used 归零之前，且早于下面所有亡语结算。 */
    battle_plants_wake_on_destroy(w, type, row, col, cause);
    /* v138：唤醒类亡语（咖啡豆类）与上一条同层，仍在 used 归零之前。
     * 一次性豆子走 PLANT_DIE_EXPLODE / TIMEOUT，下面 cause_runs_deathrattle()
     * 对这两种死法返回 0，不在这里兜就永远不触发。 */
    battle_plants_death_wake_early(w, fx, p, row, col, cause);

    /* v301：魔法石坚果的 DestroySet() 也会放一次 CastHaste
     * （TowerDefensePlantMagicStoneNut.cs:84 DestroySet -> CastHaste），
     * 所以「最后一滴血被打掉」和「被铲走」都会给全场魔法植物上 buff ——
     * 原作 DestroySet 不看死因，这里保持同一口径。 */
    if (pb_is_haste(type) && !p->asleep) battle_plants_cast_haste(w);

    /* v145：睡着的植物不跑亡语（爆炸 / 死亡生成）。
     * 原作 ExplodeComponent.ShouldExplodeOnOwnerDeath() 的进入条件里明确要求
     *   ... && !parent.instance.sleep && !parent.isShovel && !parent.suppressDeathrattles ...
     * 即「睡着 = 还没上膛」，被啃死 / 砸死都只是消失，不会当场炸一片。
     * 这条门只挡亡语；上面 battle_plants_wake_on_destroy() 与
     * battle_plants_death_wake_early() 是唤醒**别的**植物，必须照跑。
     * ⚠️ 别顺手把「火爆坚果整行火」这类改成睡也炸：它不是蘑菇、永远不睡，
     *    这道门对它没有影响；真正的判定依据仍是 p->asleep。 */
    if (fx && cause_runs_deathrattle(cause) && !p->asleep) {
        /* 亡语爆炸（原作 ExplodeComponent.OnOwnerBeforeDestroy）：
         * 高冰果 / 雷果子这类「EXPLODE 但非 ONESHOT」的植物，被啃死或砸死
         * 时在生命归零处引爆，而不是种下即炸。 */
        PbExplode dx;
        if (pb_death_explode(type, &dx)) {
            const char *dn = pb_save_name(type);
            /* v373：PB_EXP_COLD（高冰果）走 CreateColdEffect，音效由
             * cold_effect_all 内的 Frozen 提供，不播爆炸音、不画爆炸云。 */
            if (dx.method != PB_EXP_COLD) {
                audio_sfx_play(audio_sfx_explode_for(dn, pb_explode_is_fire(dx.method)));
                /* 视觉特效必须和 explode_settle 那条路一致：火爆坚果烧行火焰、
                 * 雷果子的爆炸云都在这里生成。漏掉这行就是「有声无画」。 */
                battle_plants_explode_visual(w, &dx, row, col, dn);
            }
            battle_plants_explode(w, fx, &dx, row, col, pb_can_hit_air(type));
        }
        /* 死亡生成（原作 DestroySet 一族）：
         * 备用物资掉免费种子卡 / 僵尸坚果出友方巨人。 */
        battle_plants_death_spawn(w, fx, p, row, col);
    }

    /* v319（2026-12-12，用户要求）：冰冻坚果（PlantIcenut）亡语 ——
     * 死亡时冻结全场僵尸。图鉴原文是「被啃碎后冻结附近的僵尸」，
     * 本次按用户口径改成全场，文案同步改在 td_award_descriptions.h /
     * td_plant_intros.h。时长 3 秒与冰菇窝瓜 / 冰菇王 / 寒光菇同档；
     * 不带 cold_effect_all 的那 20 点 EventHurt（用户只要求冻结）。
     * 免疫走统一表：死灵法师 / 骷髅 / 机器人 / 气球飞行态不冻。 */
    if (cause_runs_deathrattle(cause) &&
        !strcmp(pb_save_name(type), "PlantIcenut")) {
        audio_sfx_play("Frozen");
        for (int i = 0; i < ZOMBIE_COUNT; ++i) {
            Zombie *z = &w->zombies[i];
            if (!z->used || z->dying || z->hypno || z->air) continue;
            if (zombie_buff_immune(z, TD_BUF_FROZEN)) continue;
            z->freeze = 3.0f;
        }
    }

    /* WallnutSquash 亡语砸击：活着当坚果被啃，被啃死/砸死时跳砸一次
     *（ToSquash deathrattle，见 TowerDefensePlantWallnutSquash.cs）。
     * 保留 p->used，砸完靠 roll_pending 让 Roll 动画播完，再由
     * battle_plants_update 的 roll 消费点移除本体。fx 为空则跳过（无结算上下文）。 */
    if (cause_runs_deathrattle(cause) &&
        !strcmp(pb_save_name(type), "PlantWallnutSquash") && fx) {
        battle_plants_wallnutsquash_death_smash(w, fx, p, row, col);
        return;
    }

    /* 啃食音：原作 AttackComponent.plantDefeatAudio 默认 "Gulp"。
     * 砸击型在僵尸侧已播巨人的闷响（GargantuarThump），这里不能再叠一层。 */
    if (cause == PLANT_DIE_EATEN) audio_sfx_play("Gulp");

    /* 砸击的压扁残影：宿主和罩着它的壳各留一张饼。
     * 记账要赶在 plant_shield_unbind 之前 —— 那把壳摘掉之后就找不到了。 */
    if (cause == PLANT_DIE_SMASH) {
        smash_husk_record(w, p);
        if (p->shield && p->row >= 0 && p->row < w->rows &&
            p->col >= 0 && p->col < COLS) {
            /* 这里只读地再扫一遍槽位。给 plant_shield_unbind 加一个「顺便
             * 记账」的参数会让那个函数同时管两件事，不值得。 */
            for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
                Plant *cover = &w->plants[p->row][p->col][sl];
                if (cover != p && cover->used && cover->type == p->shield)
                    smash_husk_record(w, cover);
            }
        }
    }

    /* 壳随宿主走：SMASH 下这是「一齐被砸扁」的实现点，其余死法只是
     * 防止宿主换人后还留着旧壳。 */
    plant_shield_unbind(w, p);

    /* Release the claimant while it still has a valid Plant life and address. */
    battle_plant_mote_release_claim(w, p);
    p->exploding = 0;   /* 自爆演出中途被拆掉时别把 exploding 留在槽位里 */
    p->used = 0;
    /* v377：铲掉/失去支撑植物后，本格若已不满足搭梯条件，梯子随之消失。 */
    plant_ladder_revalidate(w, row, col);
}
