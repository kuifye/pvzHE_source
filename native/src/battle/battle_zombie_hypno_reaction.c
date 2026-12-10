/* T37: extracted hypnotizing bite reactions from battle_zombies.c.
 * Deliberately keep original order: stop bite -> flip faction -> enchant ->
 * optional Garg replacement or one-shot plant destroy. Any type-rebind
 * policy changes must be reviewed separately from this code movement. */
#include <string.h>
#include "battle_zombie_hypno_reaction.h"
#include "battle_common.h"
#include "battle_geometry.h"
#include "battle_plant_life.h"
#include "battle_plants.h"
#include "plant_behavior.h"

/* ---- 啃食后反应：魅惑菇系 / 红眼菇（v157）------------------------------
 * 调用点必须晚于 plant_apply_damage()，即「先咬一口，再播放被魅惑效果」。
 * v145 的睡眠惰性只作用于本函数；大蒜支在上一函数独立判断，拆分之后
 * 睡眠门不会再连带吞掉同格大蒜花盆的驱赶。
 */
int battle_zombie_hypno_reaction_apply(const BattleZombieHypnoReactionContext *ctx, Zombie *z,
                                     Plant *target) {
    Game *w = ctx->world;
    /* ---- v145 睡眠 = 惰性：睡着的蘑菇被啃时不产生任何反制 ----------
     * 原作把这条规则同时写在通用能力入口和各株的 AttackDeal 里：
     *   TowerDefenseCharacter.cs:2745 CanRunAbility()  -> ... && !instance.sleep
     *   TowerDefensePlantHypnoShroom.cs:37        if (instance.sleep || over) return;
     *   TowerDefensePlantHypnoShroomIce.cs:81     同上
     *   TowerDefensePlantHypnoShroomSun.cs:37     同上
     *   TowerDefensePlantHypnoShroomLight.cs:321  if (!instance.sleep && !_eaten && ...)
     *   TowerDefensePlantGargantuarShroom.cs:50    if (instance.sleep || over || ...) return;
     *   TowerDefensePlantHypnoPatch.cs:153         ... || instance.sleep || type != "Eat"
     *   TowerDefensePlantHypnoPot.cs:115 / HypnoBean.cs:73 同类判断
     * 也就是说：睡着的魅惑菇照样掉血、照样能被吃掉，但**不魅惑**。
     * 移植版此前只有植物更新侧那道 `if (p->asleep) return;`，僵尸侧
     * 这条「被啃反应」是另一条调用链，绕过了它 —— 用户报的
     * 「不被唤醒的诱惑菇也能产生魅惑效果」就是这里漏的。
     * 判定方式：**只挡“这株自己的”反制**，不用函数级早退。
     * 因为同格可能存在别的实体 —— 最典型的是大蒜花盆（另一种植物、不睡），
     * 睡着的蘑菇种在蒜盆上被啃时，蒜盆照样要驱赶僵尸。早退会把这条吞掉。 */
    /* ---- 被啃时反制（魅惑大蒜 / 红眼菇）----
     * HypnoGarlic.cs:35 AttackDeal("Eat")
     *   instance.invincibleHurt = true（啃不掉血）
     *   character.Garlic(); character.Hypnoses();
     *   -> 僵尸被魅惑成友军（掉头向右打僵尸），大蒜留着继续魅惑下一只。
     *
     * GargantuarShroom.cs:32 AttackDeal("Eat")
     *   -> 把啃食者 Destroy()，原地生成 ZombieGargantuarRedEyes
     *      并 Hypnoses()，同时自身 Destroy()。
     *   -> 吃红眼菇的僵尸会被替换成「己方红眼巨人」。 */
    if (!target->asleep && pb_is_hypno(target->type) &&
        !zombie_buff_immune(z, TD_BUF_HYPNOSES)) {
        z->eating = 0;
        z->attacking = 0;
        z->atk_t = 0.0f;
        int was_hypno = z->hypno;
        zombie_hypnotize(z);
        /* v146：冰炬 / 阳光魅惑菇的附魔。原作写在 Hypnoses() 的 buff 参数里，
         * 这里按“是哪一株咬的我”落位；其它魅惑植物（含红眼菇、魅惑大蒜）
         * 只翻阵营、不挂附魔。 */
        {
            const char *pn = pdef(target->type)->saveName;
            if (!strcmp(pn, "PlantHypnoShroomSun")) {
                z->hypno_buff |= HYPNO_BUFF_SUN;
                z->hypno_sun_t = 5.0f;   /* 首颗 5 秒后（与组件首产同口径） */
            } else if (!strcmp(pn, "PlantHypnoShroomIce")) {
                z->hypno_buff |= HYPNO_BUFF_ICE_DEATH;
            } else if (!strcmp(pn, "PlantHypnoShroomLight")) {
                /* v307：原作 AttackDeal("Eat") 里
                 *   character.Hypnoses();
                 *   character.BuffAdd(new TowerDefenseCharacterBuffRadiance());
                 *   Destroy();
                 * Radiance 的 permanent=true，随被魅惑者一直留着；这里只留
                 * 「死亡闪光」这一条会影响玩法的语义（3x3 眩晕 5 秒）。 */
                z->hypno_buff |= HYPNO_BUFF_LIGHT_FLASH;
            } else if (!strcmp(pn, "PlantHypnoGarlic") && !was_hypno) {
                /* v196：魅惑 HYPNO_GARLIC_SEC 秒（维护者 2026-11-10 把 v171 的
                 * 0.8 秒提到 5 秒），到期自动翻回敌方。 */
                z->hypno_t = HYPNO_GARLIC_SEC;
            } else if (!strcmp(pn, "PlantHypnoPatch") && !was_hypno) {
                /* v222 魅惑菇丛：只有「刚被翻阵营」这一只才记一笔
                 * （原作 AttackDeal 里 `instance.hypnoses != character.instance.hypnoses`
                 * 才 eatTime++）。本体不销毁、继续吃下几只，靠
                 * comp_hypnopatch_try() 推进 30 秒召唤与吃满 3 只自毁，
                 * 所以它绝不进 pb_hypno_oneshot()。
                 * 顺序必须在 zombie_hypnotize() 之后取值 —— 但 z->type /
                 * z->max_hp 不受翻阵营影响。原作比较的是
                 * GetTotalHitPoint()（本体 + 护甲），移植版只有 z->armor_hp
                 * 这个**剩余**护甲值，拿它比「谁更厚」会偏向已经被打残的，
                 * 所以这里按**本体满血** z->max_hp 排序：口径更稳定，
                 * 且铁桶/铁门这类护甲型本体血量本来就不低。 */
                battle_plants_hypnopatch_capture(w, target, z->type, z->max_hp);
            }
        }
        if (pb_is_garg_spawn(target->type)) {
            /* 换成"己方红眼巨人"：v110 改用 ZombieGargantuarRedEyes
             * （6000 HP，td_zombie.h:203）。此前写成 ZombieGargantuar
             * 只有 3000 HP，外观也不是红眼版。 */
            z->type = ztype_by_name("ZombieGargantuarRedEyes");
            const TowerDefenseZombieDef *gd = zdef(z);
            ctx->reset_hp_for_level(z, gd);
            z->speed = S(gd->speed);
            z->armor = gd->metal;
            /* v157：换类型必须连缓存的行为位一起换。z->zbh 是 spawn 时从
             * 旧僵尸 zdef 拷来的，留着会让这只新红眼巨人继承矿工/撑杆/
             * 玩偶匣等旧标志，被 zombie_try_* 提前接管整帧而走不到砸击。
             * 本文件里基因炸弹换类型一直同步 zbh，红眼菇这条漏了。
             * 注意阵营：hypno=1 是 PLANT 方，要打的 hypno=0 是 ZOMBIE 方，
             * 属异阵营互殴（不是友军互相打），索敌走 zombie_are_hostile()。 */
            z->zbh = gd->behave;
            /* v111：被替换成巨人，属于「覆盖式离场」，不跑亡语。 */
            plant_destroy(w, target, PLANT_DIE_REPLACE, NULL);   /* 红眼菇自身消失 */
        } else if (pb_hypno_oneshot(target->type)) {
            /* 魅惑菇 / 冰炬魅惑菇 / 阳光魅惑菇 / 光魅惑菇（v100）：
             * 原作 AttackDeal("Eat") 里 Hypnoses() 之后立刻 Destroy()，
             * 一株只能换一只僵尸。以前这里什么都不做，植物留在场上，
             * 同一株就能无限魅惑 —— 用户 2026-11-06 报的「魅惑菇不消失」。
             * 收尾与「被啃死」同一口径：Gulp 音 + 清格子。
             * 这几株都没有亡语/DestroySet 钩子（pb_death_explode /
             * battle_plants_death_spawn 对它们恒空），但 Gulp 音与护盾解绑
             * 仍要由统一入口负责，所以不写成 used=0。 */
            plant_destroy(w, target, PLANT_DIE_EATEN, ctx->effects->plants);
        }
        return 1;
    }

    return 0;
}

