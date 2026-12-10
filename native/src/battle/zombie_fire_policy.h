/* zombie_fire_policy.h —— 植物僵尸（Zombie* + 植物头）远程开火参数表 v85
 *
 * 【为什么需要这张表】
 * 杂交版里「植物僵尸」不是只会啃食的换皮普通僵尸：每个类都在 _Ready() 里取
 *     fireComponent = componentManager.GetRuntime<FireComponent>("character.fire")
 * 然后写 fireInterval / fireNum / fireCheckList[0].projectile.projectileName。
 * 也就是说它们**边走边朝己方植物射击**，原作 BulletField.camp = zombie。
 * 移植版此前只有 BULLET_CAMP_ZOMBIE 常量、ZombiePea 弹种图元和
 * S_SPLAT_ZOMBIEPEA 命中贴图，却没有任何发射源，也没有僵尸弹打植物的链路，
 * 于是豌豆僵尸变成了纯近战（用户 2026-11-05 反馈）。
 *
 * 【数据来源，逐项核对过】
 *  1) PVZ_Hybrid/pvz_src_decompiled/pvz_src/TowerDefenseZombie*.cs
 *     - public double fireInterval / int fireNum / string projectileName
 *       （Imp 系列是私有属性 _fireInterval / _fireNum / _projectileName）
 *     - TowerDefenseZombieNormalThreePeater._Ready():
 *           fireComponent.BindCheckRayToGridRow(1, 1);
 *           fireComponent.BindCheckRayToGridRow(2, -1);
 *       => 本行 + 上/下各一行，三路齐射（row_spread=1）。
 *  2) work/pck_extract/Asset/Config/Projectile/ 下各弹种的 .tres：baseDamage
 *       ZombiePea=40 / Cabbage=40 / Melon=80 / WinterMelon=80；
 *       Pea / SnowPea / Star / Kernal / Puff 未写 -> 基类默认 20
 *       （见 orig/td_plant.h 头部注释：baseDamage=20）。
 *  3) work/pck_extract/.godot/exported/... 下各 FireComponentDefinition.res
 *       带 fireProjectileList / fireCheckList 的炮口配置；
 *       GatlingPea 系（普通/矿工/海豚/冰车）按原作「机枪射手」四连发实现。
 *       C# 的 fireNum=1 是**单个 fireCheck 项**的发数，不是整轮发数。
 *
 * 【弹种映射的两个例外】
 *  - Cornpult 的 projectileName="Corn"，但 TD_PROJECTILES 里没有
 *    "Corn" 这一项，原作 registry 把玉米粒登记为 "Kernal"，这里写
 *    "Kernal"。注意它与 "Cabbage" 是两个弹种、两张贴图（v115 之前
 *    Kernal 误指向 Cabbage 的 401,18,30,27，玉米射手射的是绿卷心菜；
 *    现已改成从 ProjectileKernal.png 烘焙出的 341,277,21,22）。
 *  - ImpPeashooterZ 用专属 "ZombiePea"（40 伤 + S_SPLAT_ZOMBIEPEA），
 *    其它豌豆僵尸射的是普通 "Pea"（20 伤）——这是 C# 里的明确区别，
 *    不是笔误，别统一成同一种弹。
 *
 * 【本表刻意不覆盖的远程僵尸】
 *  - ZombieAxe("Axe") / ZombieFatGold("CoinSilver")：TD_PROJECTILES 无图元；
 *  - ZombieCat / ZombieCatWinterMelonCat("Spike")：追踪弹，另一套索敌；
 *  - ZombieImpSunpult("Sunshroom")：产阳光效果，不是伤害弹；
 *  - ZombieGargantuarGloompult("Gloom")：落点 AOE，不是直线弹；
 *  - Balloonpult / Catapult / Imppult / LadderPult / Zambonipult / Catapow：
 *    投掷的是小鬼/载体，属于生成类而非弹丸类。
 *  这些留待后续按各自机制单独接，避免用直线弹硬套造成错误观感。
 *
 * 【字段】
 *  zombie      td_zombie.h 的 TD_ZOMBIE_DEFS[].name（精确匹配）
 *  projectile  TD_PROJECTILES[].name（proj_atlas.png 上的图元）
 *  interval    fireInterval，秒（一轮齐射的周期）
 *  burst       一轮里的连发数（每发间隔 ZOMBIE_FIRE_BURST_GAP）
 *  row_spread  1 = 三线（本行 + 上/下各一行）
 *  damage      baseDamage，直接扣植物 hp
 *  speed       世界单位/秒，运行时乘 S()；投手是水平分速度
 *  lob         1 = 抛物线（投手类），落地结算
 *  aoe         落地时对邻行/邻列的额外溅射格半径（0 = 单体）
 *  frozen      1 = 寒冰弹（命中特效走蓝色 splat）
 *  fume        1 = 喷射型攻击（v125）：不生成弹丸，沿本行向前
 *              ZOMBIE_FUME_CELLS 格内的**所有**植物同时受 damage 一次，
 *              视觉是连续喷雾。对齐 TowerDefenseZombie*FumeShroom.cs：
 *                _attackComponent2.SetCheckAreaSegmentLengthX(0, gridX*4.5)
 *                CreateFumeProjectile(): Puff, fireMethodFlags=69,
 *                penetrateNum=-1（无限穿透）, fireLength=4, speed=-600
 *              也就是说「一次攻击 = 一发穿透 4.5 格的雾」，不是直线单体弹。
 */
#ifndef ZOMBIE_FIRE_POLICY_H
#define ZOMBIE_FIRE_POLICY_H

#include <string.h>

/* 一轮内两发之间的间隔（秒）。原作由 fireNumAtOnce + 动画事件帧决定，
 * 这里统一取 0.14s，肉眼是明显连发而不是同时叠在一处。 */
#define ZOMBIE_FIRE_BURST_GAP 0.14f

/* 喷射射程（格）。原作 SetCheckAreaSegmentLengthX(0, gridSize.X * 4.5)
 * —— 从嘴部起算的前方 4.5 格，命中这条线段上的全部敌对植物。 */
#define ZOMBIE_FUME_CELLS 4.5f

typedef struct {
    const char *zombie;
    const char *projectile;
    float interval;
    int   burst;
    int   row_spread;
    float damage;
    float speed;
    int   lob;
    int   aoe;
    int   frozen;
    int   fume;
    int   gloom;
    /* ---- v196：投掷车载具（投石车 / 冰车投石 / 小鬼投石 / 气球车）----
     * ammo   0 = 无限；>0 = 只投这么多轮，投完就停火改回「纯碾压车辆」
     *        （原作 Catapult/Imppult/Balloonpult 都是「打光弹药后前进碾压」）。
     * spawn  非空 = 这一轮不是发弹丸，而是原地生成一只该名字的僵尸
     *        （Imppult 扔小鬼、Balloonpult 放气球炸弹）。此时 projectile 忽略。 */
    int   ammo;
    const char *spawn;
} ZombieFireDef;

static const ZombieFireDef ZOMBIE_FIRE_DEFS[] = {
    /* ---- 豌豆系（Chapter1/Normal）---- */
    { "ZombieNormalPeaShooter",       "Pea",         1.5f, 2, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieNormalPeaShooterSingle", "Pea",         1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieNormalSnowPea",          "SnowPea",     1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 1, 0, 0 },
    { "ZombieNormalGatlingPea",       "Pea",         1.5f, 4, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieNormalThreePeater",      "Pea",         1.5f, 1, 1, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieNormalWildPea",          "Pea",         2.0f, 2, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieNormalStarfruit",        "Star",        1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    /* ---- 冰坚果系（SnowPea，C# fireNum 分别 2 / 1）---- */
    { "ZombieNormalIcenut",           "SnowPea",     1.5f, 2, 0, 20.0f, 300.0f, 0, 0, 1, 0, 0 },
    { "ZombieNormalIceTallnut",       "SnowPea",     1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 1, 0, 0 },
    /* ---- 投手系（lob，间隔 3.0）---- */
    { "ZombieNormalCabbagepult",      "Cabbage",     3.0f, 1, 0, 40.0f, 190.0f, 1, 0, 0, 0, 0 },
    { "ZombieNormalCornpult",         "Kernal",      3.0f, 1, 0, 20.0f, 190.0f, 1, 0, 0, 0, 0 },
    { "ZombieNormalMelonpult",        "Melon",       3.0f, 1, 0, 80.0f, 190.0f, 1, 1, 0, 0, 0 },
    { "ZombieNormalWinterMelon",      "WinterMelon", 3.0f, 1, 0, 80.0f, 190.0f, 1, 1, 1, 0, 0 },
    /* ---- 其它载体的加特林豌豆 ---- */
    { "ZombieDiggerGatlingPea",       "Pea",         1.5f, 4, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieDolphinriderGatlingPea", "Pea",         1.5f, 4, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieZamboniGatlingPea",      "Pea",         1.5f, 4, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    /* ---- 小鬼植物头 ---- */
    { "ZombieImpPeashooterSingle",    "Pea",         1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieImpPeashooterZ",         "ZombiePea",   1.5f, 1, 0, 40.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieImpPuffShroom",          "Puff",        1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    { "ZombieImpSeaShroom",           "Puff",        1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    /* ---- 喷射系（v125，fume=1）----
     * TowerDefenseZombieFootballFumeShroom / FootballBlackFumeShroom /
     * LadderFumeShroom 三者 _Ready() 都是：
     *   _attackComponent2.attackInterval = fireInterval(1.5)
     *   SetCheckAreaSegmentLengthX(0, gridSize.X * 4.5)
     *   OnAttack -> FumeShroomAttack(): _fireParticles.Restart(); "Fume" 音效;
     *              CreateFumeProjectile()（Puff / 穿透 -1 / 4 格长）
     * 所以它不是单体直线弹，而是「一次喷穿前方 4.5 格」。
     * damage 取 Puff 的 baseDamage 默认 20，与植物侧大喷菇同值。 */
    { "ZombieFootballFumeShroom",      "Puff", 1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 1, 0 },
    { "ZombieFootballBlackFumeShroom", "Puff", 1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 1, 0 },
    { "ZombieLadderFumeShroom",        "Puff", 1.5f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 1, 0 },
    /* ---- 忧郁系（v125，gloom=1）----
     * TowerDefenseZombieFootballGloomShroom / FootballBlackGloomShroom /
     * LadderGloomShroom：_attackComponent2.SetCheckAreaGridRadius(Vector2I.One)
     *   —— 半径 1 格 = 以自身格为中心的 3x3，范围内**全部**敌对植物一起结算；
     *      _fireInterval = 2.0（白天 _attackComponent2.timeScale *= 0.5 +
     *      walkSpeedScale *= 0.5，即白天 4 秒一次、走得也慢一半）。
     * 因为不是朝前的线段攻击，gloom=1 的条目在 battle_zombies.c 里走
     * zombie_gloom_attack()，不查「本行前方有没有目标」。
     * 无需投射物：原作是 Instantiate 一个 ProjectileEffectGroom 就地爆发，
     * 所以 projectile 字段只是占位（填 Puff 表示紫色雾）。 */
    { "ZombieFootballGloomShroom",      "Puff", 2.0f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 0, 1 },
    { "ZombieFootballBlackGloomShroom", "Puff", 2.0f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 0, 1 },
    { "ZombieLadderGloomShroom",        "Puff", 2.0f, 1, 0, 20.0f, 300.0f, 0, 0, 0, 0, 1 },
    /* ---- 玉米加农炮（v125）----
     * TowerDefenseZombieNormalCobCannon._Ready(): cannonComponent.restTime = 15.0
     * 装填 15 秒抛一发玉米炮弹，弹体与植物侧同源（CabbageCob，落地 3x3 爆炸，
     * 1800 伤害，还能打空中）。原作这条是「走到半场就隔三差五扔一颗核弹」，
     * 不补的话它只是一只血厚的普通僵尸。 */
    { "ZombieNormalCobCannon",        "CabbageCob", 15.0f, 1, 0, 1800.0f, 190.0f, 1, 1, 0, 0, 0 },
    /* ---- 猫尾草僵尸（v125）----
     * TowerDefenseZombieCatWinterMelonCat: _fireInterval=1.5 / _fireNum=2 /
     *   _projectileName="Spike"（猫尾草的尖刺弹）
     * 是标准 FireComponent 僵尸，朝左射尖刺，两发连射。damage 用 Spike
     * 的默认值 20（与植物侧猫尾草尖刺同源）。 */
    { "ZombieCatWinterMelonCat",       "Spike",      1.5f, 2, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    /* ---- v196：猫战士（普通版）----
     * TowerDefenseZombieCat：与冰瓜猫同一套 FireComponent
     * （_fireInterval=1.5 / _fireNum=2 / _projectileName="Spike"），
     * 差别只在弹体是普通尖刺。此前后者接了、前者漏了，场上表现是
     * 「一只顶着猫头却只会走过去啃的僵尸」。 */
    { "ZombieCat",                     "Spike",      1.5f, 2, 0, 20.0f, 300.0f, 0, 0, 0, 0, 0 },
    /* ---- v196：投石车 / 冰车投石 / 小鬼投石 / 气球车 ------------------
     * 四个类都是「出场后定期往本行投东西，投完/打光后向前移动碾压」：
     *   ZombieCatapult      投石车篮球，最多 20 枚（图鉴「最多投掷20枚」）
     *   ZombieCatapow       篮球连投车，一次随机 4 个目标各一枚，最多 20 次
     *   ZombieZambonipult   冰炸弹，落点 3x3 100 伤 + 3 秒冻结 + 15 秒减速
     *   ZombieImppult       投小鬼，最多 4 只
     *   ZombieBalloonpult   放飞气球炸弹，最多 10 个
     * Cabbage / WinterMelon 仅作弹道与命中索引；实际贴图使用原作
     * ProjectileBasketball / ProjectileIceBall，伤害在出手事件帧生成。
     * 投完后 fire_ammo 归零，zombie_try_fire() 直接返回，车辆照旧碾压。 */
    { "ZombieCatapult",               "Cabbage",     3.0f, 1, 0, 75.0f, 190.0f, 1, 0, 0, 0, 0, 20, NULL },
    { "ZombieCatapow",                "Cabbage",     3.0f, 4, 0, 75.0f, 190.0f, 1, 0, 0, 0, 0, 20, NULL },
    { "ZombieZambonipult",            "WinterMelon", 5.0f, 1, 0, 100.0f, 190.0f, 1, 1, 1, 0, 0, 3, NULL },
    { "ZombieImppult",                "",            3.0f, 1, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0, 4, "ZombieImp" },
    { "ZombieBalloonpult",            "",            3.0f, 1, 0, 0.0f, 0.0f, 0, 0, 0, 0, 0, 10, "ZombieBalloonBomb" },
};
#define ZOMBIE_FIRE_COUNT ((int)(sizeof(ZOMBIE_FIRE_DEFS)/sizeof(ZOMBIE_FIRE_DEFS[0])))

/* 精确匹配；返回数组下标，未登记返回 -1。spawn 时查一次存进 Zombie.fire_id
 * （1-based），逐帧不再做字符串比较。 */
static inline int zombie_fire_index(const char *name) {
    if (!name) return -1;
    for (int i = 0; i < ZOMBIE_FIRE_COUNT; ++i)
        if (strcmp(ZOMBIE_FIRE_DEFS[i].zombie, name) == 0) return i;
    return -1;
}

static inline const ZombieFireDef *zombie_fire_of(int fire_id) {
    if (fire_id <= 0 || fire_id > ZOMBIE_FIRE_COUNT) return NULL;
    return &ZOMBIE_FIRE_DEFS[fire_id - 1];
}

#endif /* ZOMBIE_FIRE_POLICY_H */
