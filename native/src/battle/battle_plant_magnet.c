/* MagnetComponent 与磁力土豆雷：由 battle_plants.c 按原阶段调用。
 * 这里只读/修改显式 Game* 的实体池；不自行推进其他植物组件。
 * 土豆雷只在实际引爆时调用吸引逻辑。 */
#include "battle_plant_magnet.h"
#include "battle_zombie_row_index.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_entities.h"
#include "battle_world.h"
#include "audio_sfx.h"
#include "plant_behavior.h"
#include "plant_visual_action.h"
#include "zombie_pogo.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

int battle_plant_is_magnet_mine(int type) {
    const char *name = pdef(type)->saveName;
    return name && !strcmp(name, "PlantMagnetMine");
}

/* v385：磁力土豆雷的可吸引目标 —— 原作 MagnetComponent 只吸「带金属护甲」的
 * 单位（TryGetFirstMetalArmor -> IsMetallic）。移植版沿用 v197 落地的等价口径：
 * 还有护甲的僵尸（铁桶/铁门/梯子/头盔等）、载具、正在钻地的矿工（背镐）、
 * 撑杆跳状态的撑杆僵尸。触发扫描与吸引共用本函数，避免两处口径漂移。 */
int battle_plant_magnet_mine_eligible(const Zombie *z) {
    if (!z) return 0;
    return z->armor || td_zombie_is_vehicle(zdef(z)) ||
        ((z->zbh & TD_ZBF_DIGGER) && z->dig == 1) ||
        ((z->zbh & TD_ZBF_POGO) && z->pogo);
}

/* 吸引范围：行差 ≤2、横向距本格中心 ≤2 格 —— 与
 * MagnetComponent.checkRange=(2.5,2.5) 的整数格差（±2）对齐。 */
int battle_plant_magnet_mine_in_range(const Zombie *z, int r, int c) {
    if (!z) return 0;
    if (abs(z->row - r) > 2) return 0;
    const float center = terrain_cell_cx(r, c);
    return fabsf(z->x - 24.0f - center) <= S(2.0f * CELL_W);
}

/* A centered four-cell-wide rectangle, measured from the actual terrain centers. */
void battle_plant_magnet_mine_collect(Game *world, int r, int c) {
    const float center = terrain_cell_cx(r, c);
    int pulled = 0;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &world->zombies[i];
        if (!z->used || z->hypno || z->dying || z->air || zombie_blown_hidden(z))
            continue;
        if (!battle_plant_magnet_mine_eligible(z)) continue;
        if (!battle_plant_magnet_mine_in_range(z, r, c)) continue;

        battle_zombie_row_index_moved(z->row, r);
        z->row = r;
        z->x = center + 24.0f;
        z->eating = 0;
        if ((z->zbh & TD_ZBF_DIGGER) && z->dig == 1) {
            z->dig = 2;
            z->dig_t = 3.75f;
            z->dig_reversed = 0;
            z->anim = 0.0f;
        }
        pulled = 1;
    }
    if (pulled) audio_sfx_play("Magnet");
}

/* ---- v320 磁力樱桃炸弹（PlantMagnetBomb）-------------------------------
 * 原作口径（pvzhe.wiki / pvz-hybrid 一致）：
 *   一次性灰烬植物，200 阳光 / CD 50s / 300 血；
 *   种下后**立即**把 5x5 范围内所有「携带铁器」的僵尸连甲吸到自身附近
 *   3x3，然后释放樱桃爆炸 —— 初始 1800 伤，每吸到一只 +100，无上限。
 *
 * pck 依据（0.30.0.Csharp）：
 *   Scene/TowerDefensePlantMagnetBombComponentSet.res 只有两个组件：
 *     Components[0] = MagnetComponent  -> MagnetBombDefinition.res
 *                     checkShape = RectangleShape2D(400x490) ≈ 5x5 格
 *     Components[1] = ExplodeComponent -> TowerDefensePlantMagnetBombExplodeDefinition.res
 *                     ExplodePreviewRectangle = 240x294 ≈ 3x3 格
 *                     explodeEffect = CherryBombExplosion.tscn
 *   数据表 flags = 0x0010000 只有 ONESHOT、没有 EXPLODE，所以旧引擎
 *   pb_explode() 恒返回 0 -> 种下去是纯摆件。爆炸参数由
 *   plant_behavior_overrides.h 补，加伤由 explode_settle() 读 magnet_pull_n。
 *
 * 本函数只做「吸引」这一半，在落位当帧调用一次（battle_plants_on_placed）。
 * 被拉过来的僵尸会在引信（1.167s）里啃这株 300 血的樱桃 —— 与原作一致，
 * 不额外定身。 */
#define MAGNET_BOMB_PULL_ROW   2      /* 5x5 吸引圈 = 本行 ±2 */
#define MAGNET_BOMB_PULL_COL   2      /* 本列 ±2（按格差，不是像素） */
#define MAGNET_BOMB_PULL_STACK 18.0f  /* 多只被吸来时横向错开的间距 */

int battle_plant_is_magnet_bomb(int type) {
    const char *name = pdef(type)->saveName;
    return name && !strcmp(name, "PlantMagnetBomb");
}

void battle_plant_magnet_bomb_pull(Game *world, Plant *p, int r, int c) {
    if (!world || !p || !p->used) return;
    const float cx = cell_cx(c);
    int pulled = 0;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &world->zombies[i];
        /* 只吸「携带铁器」的：z->armor 就是 MagnetComponent 认的那个标记。
         * 空中（气球）、已魅惑、正在消失、被吹飞的都不在索敌范围内。 */
        if (!z->used || z->hypno || z->dying || z->air || zombie_blown_hidden(z))
            continue;
        if (!z->armor) continue;
        if (abs(z->row - r) > MAGNET_BOMB_PULL_ROW) continue;
        if (abs(zombie_col(z->x) - c) > MAGNET_BOMB_PULL_COL) continue;

        /* 扯甲口径与 battle_plant_magnet_update 完全一致：护甲血从两条血里
         * 一起扣掉（护甲算在总血量内），再生成护甲飞向本格中心的演出。 */
        float left = z->armor_hp;
        if (left > 0.0f) {
            z->hp -= left;
            z->max_hp -= left;
            if (z->max_hp < 1.0f) z->max_hp = 1.0f;
            if (z->hp > z->max_hp) z->hp = z->max_hp;
        }
        battle_world_spawn_armor_fly(world, z, -1, 0, cx, cell_foot(r) - S(36.0f));
        z->armor_hp = 0.0f;
        z->armor = 0;
        /* 梯子僵尸被吸走梯子后切到「无梯子」动作（同磁力菇那条）。 */
        if (z->type >= 0 && z->type < TD_ZOMBIE_DEF_COUNT &&
            TD_ZOMBIE_DEFS[z->type].name &&
            !strncmp(TD_ZOMBIE_DEFS[z->type].name, "ZombieLadder", 12)) {
            z->zvar = 1;
            z->ladder_used = 1;
        }

        /* 拉到身边 3x3：行收进 [r-1, r+1]，x 收到本格中心（多只左右错开，
         * 否则完全重叠看不出吸了几只）。x 的 +24 与磁力土豆雷同一口径。 */
        int nr = z->row;
        if (nr < r - 1) nr = r - 1;
        if (nr > r + 1) nr = r + 1;
        if (nr != z->row) {
            battle_zombie_row_index_moved(z->row, nr);
            z->row = nr;
        }
        z->x = cx + 24.0f + (float)((pulled % 3) - 1) * MAGNET_BOMB_PULL_STACK;
        z->eating = 0;
        ++pulled;
    }
    p->magnet_pull_n = pulled;
    if (pulled > 0) audio_sfx_play("Magnet");
}

/* v175：寒冰磁力菇特型 ③ 用 —— (r,c) 附近（±2 格，与磁力吸铁范围一致）
 * 是否有「能造成弱冰冻」的植物（海冰菇/寒冰三叶草/海洋星/寒冰仙人掌/
 * 冰冻坚果/寒冰磁力菇自身/6号路灯花）。 */
static int magnet_nearby_weak_plant(Game *w, int r, int c) {
    if (!w) return 0;
    for (int rr = 0; rr < ROWS; rr++)
        for (int cc = 0; cc < COLS; cc++) {
            if (abs(rr - r) > 2 || abs(cc - c) > 2) continue;
            for (int s = 0; s < TD_SLOT_COUNT; s++) {
                Plant *q = &w->plants[rr][cc][s];
                if (!q->used) continue;
                if (pb_causes_weak_freeze(q->type)) return 1;
            }
        }
    return 0;
}

/* ---- 组件：E. 磁力 MagnetComponent：扯掉护甲 ----
 * 阶段 2-a 从 battle_tick 原样搬出（逻辑未改），供调度器按序调用。 */
void battle_plant_magnet_update(Game *world, Plant *p, int r, int c, const TowerDefensePlantRow *d, float dt) {

    if (battle_plant_is_magnet_mine(p->type)) return;
/* ---- E. 磁力（MagnetComponent）----
 * 原作 MagnetComponent.cs:22  checkRange = (2.5, 2.5) 格
 *   把僵尸身上的 Armor 扯下来（breakDownTime=15s 后铁器消失）。
 * 本引擎用「armor 标记 + 护甲血」表示：
 *   铁桶/铁门/梯子/头盔僵尸，被吸走 -> armor=0、护甲血清零、
 *   血量回落到本体（同时把这段护甲对应的最大血量也扣掉）。
 * 注意这是**附加能力**：磁力坚果 / 寒冰磁力菇 仍然保留自己的护盾/近战行为，
 * 所以这里不加 continue。
 * v197：磁力土豆雷已从这条分支移出（上面特判成「吸整只僵尸引爆」），
 * 这里只剩真正「扯护甲」的那些磁力植物。 */
if (pb_is_magnet(p->type)) {
    /* v175：寒冰磁力菇特型 ① —— 全场冰冻（寒冰菇等）触发时磁力充能立刻就绪。
     * 用 freeze_event_seq 序号去重：每次新的强冰冻只让充能就绪一次。 */
    if (d->saveName && !strcmp(d->saveName, "PlantMagnetShroomIce") &&
        world->freeze_event_seq != p->freeze_claimed_seq) {
        p->magnet_hold = 0.0f;
        p->freeze_claimed_seq = world->freeze_event_seq;
    }
    /* v175：寒冰磁力菇特型 ③ —— 附近（±2 格）有能造成弱冰冻的植物时，
     * 磁力充能（冷却）恢复速度上升 1/3（按 4/3 倍速递减）。 */
    float recover_mult = 1.0f;
    if (d->saveName && !strcmp(d->saveName, "PlantMagnetShroomIce") &&
        magnet_nearby_weak_plant(world, r, c))
        recover_mult = 4.0f / 3.0f;
    /* v171：吸到一件铁器后先「挂」15 秒（原作 breakDownTime=15，
     * 期间 breakDownArmor 非空，CanArmorDrawImmediate 恒 false）。
     * 旧实现每 1.5 秒无条件再吸一次，等于把冷却和持械时间都省掉了。 */
    if (p->magnet_hold > 0.0f) {
        p->magnet_hold -= dt * recover_mult;
        if (p->magnet_hold <= 0.0f) {
            p->magnet_hold = 0.0f;
            audio_sfx_play("Magnet");   /* 铁器碎裂、恢复索敌 */
        }
    } else {
    p->magnet_timer += dt;
    if (p->magnet_timer >= 0.35f) {
        p->magnet_timer = 0;
        /* v386：寒冰磁力菇一次可同时吸走最多 3 个敌人的磁力装备；
         * 其余磁力植物保持 1 个。按距离由近到远挑选，已选中的不重复。 */
        const int max_pick = (d->saveName && !strcmp(d->saveName, "PlantMagnetShroomIce")) ? 3 : 1;
        Zombie *picks[3];
        int npick = 0;
        float px = cell_cx(c);
        for (int pick = 0; pick < max_pick; pick++) {
            Zombie *best = NULL;
            float bd = 1e9f;
            for (int i = 0; i < ZOMBIE_COUNT; i++) {
                Zombie *z = &world->zombies[i];
                int underground_pick = (z->zbh & TD_ZBF_DIGGER) && z->dig == 1;
                if (!z->used || z->hypno || zombie_blown_hidden(z) ||
                    (!z->armor && !underground_pick && !((z->zbh&TD_ZBF_POGO) && z->pogo))) continue;
                int dup = 0;
                for (int j = 0; j < npick; j++) if (picks[j] == z) { dup = 1; break; }
                if (dup) continue;
                /* v171：原作 MagnetComponent.checkRange=(2.5,2.5) 格，
                 * 按整数格差比较就是 |Δcol|<=2、|Δrow|<=2。旧实现写成 1，
                 * 磁力坚果只能吸紧贴自己一格的铁器，场上几乎看不出效果。 */
                if (abs(zombie_col(z->x) - c) > 2) continue;
                if (abs(z->row - r) > 2) continue;
                float dd = fabsf(z->x - px);
                if (dd < bd) { bd = dd; best = z; }
            }
            if (!best) break;
            picks[npick++] = best;
        }
        if (npick > 0) {
            if (!p->visual_action.kind) {
                const PlantActionProfile *mag_profile =
                    plant_visual_profile(pdef(p->type)->saveName, PLANT_VISUAL_ATTACK);
                if (mag_profile) {
                    p->visual_action.kind = PLANT_VISUAL_ATTACK;
                    p->visual_action.elapsed = 0.0f;
                }
            }
            for (int pi = 0; pi < npick; ++pi) {
            Zombie *best = picks[pi];
            if ((best->zbh & TD_ZBF_DIGGER) && best->dig == 1) {
                /* v81 / 原作 TowerDefenseZombieDigger.cs:
                 *   ArmorHitpointsEmpty("Pick") -> digOver=true; ToDrill
                 *   —— 磁力吸镐只让矿工「提前出土并播 Drill/Land/Dizzy 眩晕」，
                 *   这里**没有** Scale.X = -Scale.X 的翻转。
                 *   翻转只发生在 DigProcessing 挖到 GetMapGroundLeft()+30 时
                 *   （见 battle_zombies.c::zombie_try_digger 的 dig_reversed）。
                 *   所以磁力出土的矿工眩晕结束后继续往家（左）走、不反走；
                 *   只有挖到最左端自然出土的才掉头往僵尸出生方向（右）啃回来。 */
                best->dig = 2;
                best->dig_t = 0.0f;
                best->dig_reversed = 0;
                best->anim = 0.0f;
                audio_sfx_play("Magnet");   /* v97 MagnetComponent.drawAudioName */
                best->armor = 0;
                continue;   /* v386：其它被选中的目标继续结算（镐子同样挂 15 秒） */
            }
            /* 把还没被打掉的护甲血从两条血里一起扣掉 */
            float left = best->armor_hp;
            if (left > 0.0f) {
                best->hp -= left;
                best->max_hp -= left;
                if (best->max_hp < 1.0f) best->max_hp = 1.0f;
                if (best->hp > best->max_hp) best->hp = best->max_hp;
            }
            /* v181：磁力吸附演出。
             * 护甲是独立图层（__armor_<kind>.png），所以这里**不抠图**：
             * 先在僵尸原位生成一个护甲精灵，再清零 armor —— 清零后原图层
             * 自然不再绘制，玩家看到的就是「护甲从僵尸身上飞向磁力菇」。
             * v193b：目标点再往下 20px —— 用户要的是「套在身上」，不是
             * 「扣在菌盖上」；36 那条是菌盖顶，减到 16 才落在蘑菇身上。
             * v193e：横向再右移 50px。实战里护甲停在磁力植物**左边约 50px**
             * （cell_cx 是格子中心，苗子本体画得偏右，而且护甲条按 bbox
             * 中心对齐），用户要求按右移 50 校正；不改吸附点的话每件护甲
             * 都会叠在磁力菇的左半边上。
             * 没有独立图层的僵尸（如橄榄球盔烘在 body 里）返回 0，静默跳过。 */
            battle_world_spawn_armor_fly(world, best, -1, 0,
                                         cell_cx(c) + 50.0f,
                                         cell_foot(r) - S(36.0f) + 20.0f);
            if((best->zbh & TD_ZBF_POGO) && best->pogo) {
                const TowerDefenseZombieDef *normal=td_zombie_find("ZombieNormal");
                /* The common magnet path already removed the armor HP above. */
                zombie_pogo_drop(best,normal?S(normal->speed):S(17.0f),0);
            }
            best->armor_hp = 0.0f;
            audio_sfx_play("Magnet");   /* v97 MagnetComponent.drawAudioName */
            best->armor = 0;
            /* v318（用户 2026-11-17）：「寒冰磁力菇还会在使用磁力后，让被吸走
             * 护甲的单位原地冻结 4 秒」。只认寒冰磁力菇一株；冻不住的目标
             * （带 FROZEN 免疫位，如法师 / 机器人）与已经冻得更久的都不动。
             * 冻结用 z->freeze（硬控：不走不啃），解冻后照旧接 iceSpeedDown。 */
            if (d->saveName && !strcmp(d->saveName, "PlantMagnetShroomIce") &&
                !zombie_buff_immune(best, TD_BUF_FROZEN) &&
                best->freeze < MAGNET_ICE_FREEZE_SEC)
                best->freeze = MAGNET_ICE_FREEZE_SEC;
            /* v349（用户 2026-11-26）整合图鉴 ①「吸取铁器时，对目标为中心 3x3 范围全部僵尸施加 15 秒减速」。
             * 原作是 DrawTarget 里的 CreateExplode(pos, (1.5,1.5), drawEvent)，即一格邻域；
             * 这里按目标所在格 ±1 行 / ±1 列取，跳过己方（魅惑）、空中
             * （不吃冰减速，与冰弹命中同一条门）与已消失的残影。
             * 只抬到 15 秒，不覆盖更长的减速。 */
            if (d->saveName && !strcmp(d->saveName, "PlantMagnetShroomIce")) {
                int tc = zombie_col(best->x);
                int tr = best->row;
                for (int i = 0; i < ZOMBIE_COUNT; i++) {
                    Zombie *zz = &world->zombies[i];
                    if (!zz->used || zz->hypno || zz->dying) continue;
                    if (zombie_blown_hidden(zz)) continue;
                    if (zz->air) continue;
                    if (abs(zz->row - tr) > 1) continue;
                    if (abs(zombie_col(zz->x) - tc) > 1) continue;
                    if (zz->slow < MAGNET_ICE_SLOW_SEC)
                        zz->slow = MAGNET_ICE_SLOW_SEC;
                }
            }
            /* v182：磁力把梯子吸走后同样切到「无梯子」动作。 */
            if (best->type >= 0 && best->type < TD_ZOMBIE_DEF_COUNT &&
                TD_ZOMBIE_DEFS[best->type].name &&
                !strncmp(TD_ZOMBIE_DEFS[best->type].name, "ZombieLadder", 12)) {
                best->zvar = 1;
                best->ladder_used = 1;
            }
            }
            p->magnet_hold = MAGNET_ARMOR_HOLD_SEC;   /* 原作 breakDownTime=15s，期间不再索敌 */
        }
    }
    }
}
}

