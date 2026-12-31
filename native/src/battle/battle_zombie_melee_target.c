/* T29: melee target rules and T16 enemy-row candidate index.
 * Preserve: shield first, host/lilypad slots, two-grid extend owner,
 * attacker's coll mask, one-cell smash lookahead, foe pool order.
 * No per-entity allocation and no duplicate mechanical eligibility rules. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "battle_zombie_melee_target.h"
#include "battle_zombie_row_index.h"
#include "battle_zombie_melee_attack.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "plant_behavior.h"
#include "orig/td_zombie.h"

/* v90：按攻击者自己的 collisionFlags 选目标（CanCollision）。
 * 普通僵尸 coll=1，与旧的 plant_is_zombie_target 完全一致；
 * 巨人/冰车 coll=41 含 GRIDITEM(8)，因此地刺/地刺王（mask=8）
 * 会被锁定并挨砸 —— 否则巨人只会从地刺王身上走过去，永远砸不到。 */
int battle_zombie_melee_plant_target_for(const Zombie *z, int type) {
	/* v111：与 zombie_smash_damage 同一道白名单门——只有砸击特例（TD_ZBF_SMASH）
	 * 才用自己的 collisionFlags（巨人/车类 coll=41 含 GRIDITEM，能锁定地刺）；
	 * 其余一律普通碰撞位，海豚这类即使数据表 coll 写得宽也不扩大索敌。 */
	int coll = (zdef(z)->behave & TD_ZBF_SMASH) ? zdef(z)->coll : TD_ZCOLL_NORMAL;
	if (coll <= 0) coll = TD_ZCOLL_NORMAL;
	return pb_can_be_targeted(type, coll);
}

/* v136：互殴索敌范围。
 * 砸击型（巨人 / 车类）前方一整格就能挥锤，和 zombie_find_plant() 里
 * v91 补的「砸击前向索敌」保持一致；啃食型仍是贴身 S(34)。
 * 判定取**双方中较大的范围**，这样 A 能锁定 B 时 B 也必然能锁定 A。 */
static float zombie_foe_reach(const Zombie *z) {
    return (zdef(z)->behave & TD_ZBF_SMASH) ? S(CELL_W) : S(34.0f);
}

/* 同行、接触范围内最靠近的一只敌对阵营僵尸。
 * dir = -1 普通僵尸朝左找友军；+1 友军朝右找敌方僵尸。
 *
 * 旧实现 `d = (t->x - z->x) * dir; if (d < -S(8) || d > S(34)) continue`
 * 有两个洞，正好都是「砸植物时植物不动，所以从没暴露」：
 *  1) 范围写死半格不到（S(34)≈0.42 格），巨人要贴到脸上才肯锁定敌对
 *     僵尸，而它砸植物时是隔一整格就停下开砸 —— 观感就是「不会像砸
 *     植物那样砸僵尸」，甚至直接从敌对僵尸身上走过去。
 *  2) 双方相向而行时，只要有一方没进攻击分支就会继续移动；巨人 Smash
 *     clip 的事件帧在 21/33 帧（约 1.75s 前摇），目标早就走出 S(34) 的
 *     接触框，foe 一丢，zombie_walk()/hypnotized 的无目标分支立刻把
 *     attacking / atk_t / atk_started 清零 —— 前摇永远走不完，那一锤
 *     永远砸不下来。被魅惑的巨人打普通僵尸、普通巨人打被魅惑的僵尸，
 *     两个方向都卡在这里。
 * 现在前方用完整 reach、身后留半个 reach 容差（擦身而过不立刻脱锁），
 * 且 reach 按双方取最大值，判定对 A/B 完全对称：一进入范围双方就一起
 * 站定互殴，谁也不会在对方挥锤时走掉。dir 仅用于等距时优先前方目标。 */
Zombie *battle_zombie_melee_find_foe(Game *world, Zombie *z, int dir) {
    Zombie *best = NULL;
    float best_key = 1e9f;
    float own_reach = zombie_foe_reach(z);
    /* 索引仅优化候选集合；实际资格、距离、权重仍按旧顺序逐只比较。
     * 非统一战斗池/行索引不可用时，退回原来的 320 槽全扫描。 */
    for (int k = battle_zombie_row_index_first(world, z->row);
         k >= 0; k = battle_zombie_row_index_next(world, z->row, k)) {
        Zombie *t = &world->zombies[k];
        if (!t->used || t == z || t->dying || t->air) continue;
        if (!zombie_are_hostile(z, t) || t->row != z->row) continue;
        if (zombie_underground_hidden(t) || zombie_bungi_hidden(t)) continue;
        float reach = own_reach;
        float tr = zombie_foe_reach(t);
        if (tr > reach) reach = tr;
        float dx = t->x - z->x;
        float forward = dx * (float)dir;
        float limit = (forward >= 0.0f) ? reach : reach * 0.5f;
        if (fabsf(dx) > limit) continue;
        float key = fabsf(dx) - ((forward > 0.0f) ? S(1.0f) : 0.0f);
        if (key < best_key) { best_key = key; best = t; }
    }
    return best;
}

static Plant * zombie_find_plant_in_col(Game *world, Zombie *z,
                                       int col, int *out_col) {
    if (col < 0 || col >= COLS) return NULL;
    Plant *fallback = NULL;

    /* v135：保护壳优先承伤。原作 _ShieldAbsorbDamage() 把伤害交给
     * character.cell.itemShield（格上的南瓜壳实体）；这里以前一进循环就
     * return 地面槽宿主，SURROUND 壳只当「没有宿主时」的兜底 —— 注释写着
     * 「保护壳优先承伤」，代码却是反的，僵尸锁的是里面那株。绑定一旦在
     * 某条落位路径上丢了，宿主就直接掉血，即玩家看到的「里面先被啃」。
     *
     * 现在同格有活壳、且它确实罩着某株植物时先啃壳。伤害结算完全不变：
     * plant_apply_damage() 的 hurt_redirect_shell() 会把伤害转回宿主，仍由
     * 宿主的 shield/shield_hp 记账（含溢出与碎壳解绑）。即便绑定意外丢失，
     * 也是壳自己先挨啃，宿主不再抢在前面。
     *
     * v137：玩家可以直接把壳种在空地上（孤壳）。此时同格没有宿主，上面的
     * 优先分支不成立，壳落到下面的 fallback 里被正常锁定 —— 它有自己的
     * 血量，僵尸该啃它，不能变成一个打不掉的障碍。 */
    Plant *cover = &world->plants[z->row][col][TD_SLOT_SURROUND];
    if (cover->used && cover->hp > 0.0f && !cover->floating && !cover->ladder &&
        battle_zombie_melee_plant_target_for(z, cover->type)) {
        for (int k = 0; k < TD_SLOT_COUNT; k++) {
            Plant *q = &world->plants[z->row][col][k];
            if (q == cover || !q->used) continue;
            if (q->floating || k == TD_SLOT_AIR) continue;
            if (out_col) *out_col = col;
            return cover;
        }
    }

    for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
        Plant *q = &world->plants[z->row][col][sl];
        if (!q->used) continue;
        /* 漂浮植物（AIR 槽 / TD_AF_FLOAT）永远不是障碍：僵尸从它下面走过去。 */
        if (q->floating || sl == TD_SLOT_AIR) continue;
        /* v301 精灵系（精灵小喷菇 / 精灵胆小菇）：原作 _Ready 里调
         * SuppressZombieTargeting()，把这一株从目标注册表里摘掉
         * （targetRegistrationComponent.UnregisterTarget() +
         *   canProjectileCheck = false），所以僵尸既不啃也不砸它们，
         * 敌方子弹同样不打 —— 它们只是站在草地上打/炸自己的。
         * 等价实现放在索敌这一侧：见到精灵直接跳过，不占「障碍」位。 */
        if (pb_is_elf(q->type)) continue;
        /* v327（维护者 2026-11-26）：全息激光坚果躺倒期间（Down 塌缩 /
         * DownIdle 只剩底座 / Up 重新投影，三段都算）是「残骸」，僵尸和
         * 巨人都该无视它直接走过去，不吃攻击判定。
         * 原作 SetupBaseState() 会把 maskFlags 改成 8，让它不再是可啃目标；
         * 移植版没有 maskFlags 体系，等价做法是在索敌这一侧摘掉。
         * 承伤侧 battle_plant_life.c::plant_apply_damage() 的 holo_down
         * 早退是另一件事（那挡的是掉血）：只改那边就会出现用户报的
         * 「僵尸对着壳啃空气、壳一滴血不掉、看着像无敌」。
         * 放在这里能同时覆盖普通啃食和巨人/车类的砸击索敌（都走本函数）。 */
        if (q->holo_down) continue;
        /* v198 搭梯：架上梯子的植物不再是障碍，僵尸踩着梯子翻过去。 */
        if (q->ladder) continue;
        /* v90：用攻击者自己的 coll 判掩码，巨人才能锁定地刺王 */
        if (!battle_zombie_melee_plant_target_for(z, q->type)) continue;
        /* v289：上膛土豆雷 / 起跳中的倭瓜 / 引爆演出中的灰烬仍是**合法
         * 攻击目标**（原版 CanTargetPlant 不排除它们），只是承伤侧免伤。
         * v139 在这里用 IsBiteImmune() 把它们整株筛掉，巨人因此找不到
         * 上膛土豆雷、不会挥锤；删掉这道门后它会正常锁定并砸。 */
        if (sl == TD_SLOT_GROUND || sl == TD_SLOT_WATER ||
            sl == TD_SLOT_LILYPAD || sl == TD_SLOT_POT) {
            if (out_col) *out_col = col;
            return q;
        }
        if (!fallback) fallback = q;
    }
    if (fallback && out_col) *out_col = col;
    return fallback;
}

/* v210：站在「扩展格」（两格植物的右半格）时，真正要啃的是左邻那株本体。
 *
 * 右半格自 v210 起允许摆底座（花盆 / 莲叶），否则屋顶关的玉米炮没处放。
 * 但底座本身是能被啃的植物 —— 若还按「本格找植物」优先，僵尸会停下来啃盆、
 * 炮一点血不掉，与画面上「一株炮横跨两格」对不上。原作 extendGrid 覆盖格
 * 与本体格本来就是同一株植物，所以这里先查本体。 */
static Plant *zombie_find_span_body(Game *world, Zombie *z,
                                    int col, int *out_col) {
    if (col <= 0) return NULL;
    /* v384：巨型南瓜壳罩住两格宿主时，右半格同样先啃外壳（与同格的
     * 保护壳优先逻辑一致），否则僵尸会绕过罩子直接啃炮身。 */
    Plant *cover = &world->plants[z->row][col - 1][TD_SLOT_SURROUND];
    if (cover->used && cover->hp > 0.0f && !cover->floating && !cover->ladder &&
        battle_zombie_melee_plant_target_for(z, cover->type)) {
        for (int k = 0; k < TD_SLOT_COUNT; ++k) {
            Plant *h = &world->plants[z->row][col - 1][k];
            if (h == cover || !h->used) continue;
            if (h->floating || k == TD_SLOT_AIR) continue;
            if (out_col) *out_col = col - 1;
            return cover;
        }
    }
    for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
        Plant *q = &world->plants[z->row][col - 1][sl];
        if (!q->used || pb_plant_col_span(q->type) <= 1) continue;
        if (q->floating || sl == TD_SLOT_AIR) continue;
        if (!battle_zombie_melee_plant_target_for(z, q->type)) continue;
        /* v289：同上，扩展格本体也按「可攻击但免伤」处理。 */
        if (out_col) *out_col = col - 1;
        return q;
    }
    return NULL;
}

Plant *battle_zombie_melee_find_plant(Game *world, Zombie *z, int col, int *out_col) {
    Plant *target = NULL;
    if (out_col) *out_col = col;
    if (col >= 0 && col < COLS && !z->air) {
        float cx = terrain_cell_cx(z->row,col);
        int reverse = (z->zbh & TD_ZBF_DIGGER) && z->dig == 2 && z->dig_reversed;
        if (reverse ? (z->x + 24.0f > cx - 26.0f) : (z->x - 24.0f < cx + 26.0f)) {
            /* 同格可能有多个槽位的植物（漂浮/花盆/保护类）。
             * v135：有活的保护壳时先啃壳（见 zombie_find_plant_in_col），
             * 否则按原来的顺序挑地面槽（最靠前、挡路的那个）。
             * 按攻击者自己的 coll 判掩码：地刺(mask=8)/阳光豆(mask=2)等
             * 与普通僵尸 collisionFlags=1 位与为 0，僵尸直接从上面走过去。 */
            /* v210：右半格优先算本体那株两格植物（右半格可能摆着花盆）。
             * 必须先于本格扫描，否则会锁到花盆上。 */
            if (col > 0 && grid_extended_into(world, z->row, col))
                target = zombie_find_span_body(world, z, col, out_col);
            if (!target) target = zombie_find_plant_in_col(world, z, col, out_col);
            /* v79 两格植物（extendGrid）：右半格没有实体，但炮身确实横在
             * 那里。僵尸踩进右半格就该停下啃这株炮，而不是从炮身上走过去。
             * 只认「左邻格的多格植物本体」，用和本格相同的掩码过滤。 */
            if (!target && col > 0) {
                target = zombie_find_span_body(world, z, col, out_col);
            }
        }
        /* v91：砸击型僵尸（巨人 / 袋鼠 / 车类）的 AttackComponent 检测区
         * 「覆盖前方一整格」（杂交版逆向：撑杆跳 RunProcessing 用的就是同一套
         * 检测区）。原版巨人不用走到植物所在格、而是离植物还有大半格（前方一格）
         * 就能锁定并开砸；移植版只在自己当前格（贴脸 ±26）才找得到目标，所以
         * 观感上「攻击距离太近、要贴脸才砸」。这里补一格前向索敌（不要求接触），
         * 让巨人停在植物前一格、挥棒够到。方向跟随 reverse（矿工翻身后朝右索敌）。
         * 落点用目标格（主循环把 col 换成 tcol 传入 smash/hurt），避免砸空。 */
        if (!target && battle_zombie_melee_smash_damage(z) > 0.0f) {
            int ahead = reverse ? col + 1 : col - 1;
            Plant *q = zombie_find_plant_in_col(world, z, ahead, out_col);
            if (q) target = q;
        }
    }
    return target;
}


