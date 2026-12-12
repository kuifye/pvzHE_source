#ifndef BATTLE_COMMON_H
#define BATTLE_COMMON_H
#include "battle_internal.h"   /* ROWS, Zombie, Game */
#include "orig/td_zombie.h"     /* TD_ZOMBIE_DEFS, TD_ZOMBIE_DEF_COUNT, td_zombie_find */
#include "orig/td_level.h"      /* TowerDefenseLevelConfig */
#include <string.h>             /* strcmp */

/* ---- v88：阵营与「被魅惑」表现常量 --------------------------------------
 * 杂交版 TowerDefenseCharacterBuffHypnoses.cs:117
 *   CHARM_COLOR = new Color(0.83f, 0.34f, 0.81f, 1f)   (紫红)
 *   :185 FrameMeshColorMultiplier => CHARM_COLOR        (整帧乘色)
 * :226-241 Enter() 把 character.camp 由 ZOMBIE 翻成 PLANT，因此
 * 「敌对」判据就是 camp 不同（:4776 CanTarget -> CheckDifferentCamp）。
 * :3845 AttackComponent.FillOpposingZombiesOnCell 也按 camp != parent.camp
 * 把敌对阵营僵尸纳入砸击目标。移植版没有显式 camp，用 z->hypno 兼任。 */
/* T31: Existing Zombie.hypno_buff is a persistent per-entity effect
 * bitset, not just a hypnotize-only flag. Reserve bit 3 for Witch's single
 * speed multiplier. Keeping the latch here preserves existing save layouts
 * and survives save/load; the other three hypno effect bits are unaffected.
 * No shared ability_done/morph_done flags are stolen from other abilities. */
#define ZOMBIE_EFFECT_WITCH_SPEED (1 << 3)
#define CHARM_COLOR_R 0.83f
#define CHARM_COLOR_G 0.34f
#define CHARM_COLOR_B 0.81f

/* 成长补间时长（秒）。原作 GrowUpComponentDefinition.growTweenDuration=1.0：
 *   _growTween.TweenProperty(transformPoint, "scale", Vector2.One*growUpSize,
 *                            growTweenDuration)
 * 即成长触发后用 1 秒把体型从当前值缓动到目标值。Godot 默认 Tween 是
 * 线性过渡（TRANS_LINEAR / EASE_IN_OUT），移植版按线性处理。 */
#define GROW_TWEEN_SEC 1.0f
#define SQUASH_LIFE_SEC 0.9f

static inline int zombie_is_ally(const Zombie *z) { return z && z->hypno; }
/* v154：原作 TowerDefenseCharacterBuffHypnoses.Enter():218-220 —— 翻阵营前
 * `DeleteBuff("Butter") / ("Dizziness") / ("Frozen")`，所以刚被魅惑的友军
 * 不会还挂着敌方上的冰冻/黄油定身。移植版没有 Dizziness；IceSpeedDown
 * （z->slow）原作没删，保留。所有把僵尸翻到植物方的入口统一走这里。 */
static inline void zombie_hypnotize(Zombie *z) {
    if (!z) return;
    z->hypno = 1;
    z->freeze = 0.0f;
    z->weak_freeze = 0.0f;   /* v175：翻阵营清掉弱冰冻（与普通冰同理） */
    z->butter = 0;
    z->butter_time = 0.0f;
}
/* 两只僵尸是否敌对（一方被魅惑、另一方没有）。 */
static inline int zombie_are_hostile(const Zombie *a, const Zombie *b) {
    return a && b && (!!a->hypno != !!b->hypno);
}

/* ---- v279：爆炸命中框用的「僵尸实际占用的格列区间」 ---------------------
 * 载具（physique==VEHICLE：冰车 / 雪橇车巨人 / 雪人雪橇 / 床车…）的锚点在
 * 车厢中下部，车头整段探在前面，用锚点格判爆炸会「车头压进去了却炸不到」。
 * 这三个 helper 定义在 battle_zombie_vehicle.c，爆炸取目标的所有路径共用：
 *   battle_zombie_body_cols()    -> 占用的 [c0,c1]（按身体范围，含普通僵尸）
 *   battle_zombie_spans_col()    -> 是否覆盖某一列（整列 / Cross / 斜线 / 接触引爆）
 *   battle_zombie_in_grid_window() -> 是否与「格中心 + 行列半径」爆炸窗口相交
 * 只给爆炸 / 灰烬用；子弹碰撞、索敌、啃食仍按锚点算（原作口径）。 */
void battle_zombie_body_cols(const Zombie *z, int *out_c0, int *out_c1);
/* v359：同一身体框的连续格列版 [lo,hi]，供亚格容差的接触引爆使用。 */
void battle_zombie_body_col_span(const Zombie *z, float *out_lo, float *out_hi);
int  battle_zombie_spans_col(const Zombie *z, int col);
int  battle_zombie_in_grid_window(int r0, int c0, int range_rows,
                                  int range_cols, const Zombie *z);

/* 共享的索引/校验 helper。
 * 重构前这些函数被 battle.c / battle_actions.c / battle_input.c / battle_plants.c /
 * battle_render.c / battle_wave.c / battle_zombies.c 各自复刻一份（pdef 6 份、
 * zdef 4 份、ztype_by_name 3 份、line_ok 5 份且 4 种签名），现收敛到此。
 * 改一处即可全局生效。 */

/* 植物行定义查询：type 越界兜底到 TD_PLANTS[0]。 */
const TowerDefensePlantRow *pdef(int type);

/* 僵尸定义查询：type 越界兜底到 ZombieNormal（不能是 DEFS[0]=ZombieAngel，那是空中单位）。 */
const TowerDefenseZombieDef *zdef_of(int type);
const TowerDefenseZombieDef *zdef(const Zombie *z);

/* 按名字查僵尸类型 id：找不到返回 0（= ZombieNormal）。 */
int ztype_by_name(const char *name);

/* ---- v190：buff 免疫位 ---------------------------------------------------
 * 杂交版每个僵尸配置带 unUseBuffFlags（CHARACTER_BUFF_FLAGS 位掩码），
 * 死灵法师三兄弟 / 骷髅 / 骷髅小鬼 / 唤魔使 / 海妖 / 塞壬 / 魔魂 /
 * 墓碑骷髅 都是 -1 = **免疫所有控制和负面效果**；机械僵尸 / 全息投影是
 * -4097（除 EMP 外全免）；气球系 6（免冻结+黄油）……
 * 数据表由 tools/gen_zombie_buff_immune.py 从 pck 生成，见
 * orig/td_zombie_buff_immune.h。判定统一走这里，别在各处自己写名字比较。 */
#include "orig/td_zombie_buff_immune.h"
static inline int zombie_buff_immune(const Zombie *z, int bit) {
    if(z && (z->zbh&TD_ZBF_POGO) && !z->pogo)return 0;
	return z ? td_zombie_immune(zdef(z)->name, bit) : 0;
}

/* 车道是否可用（level->lineMask 的 row 位）。
 * 统一了此前 battle.c 的 (int row)【依赖全局 g_level】、battle_actions.c 的
 * (BattleActions*,row)、battle_zombies.c 的 (BattleZombiesContext*,row)
 * 以及 battle_render.c / battle_wave.c 的 (TowerDefenseLevelConfig*,row) 四种签名。 */
int line_ok(const TowerDefenseLevelConfig *level, int row);

/* 矿工是否「在地下」，即对植物完全不可见：
 *   dig==1      = 整段潜行（从出生到挖到目标格），
 *   dig==2 且 dig_t<0.75 = 刚钻出地面的 Drill 动画，
 * 两者攻击都打不到（原作这一步 collisionFlags 里没有 GROUND 位）。
 * 磁力吸铁镐**不**走这条路：MagnetComponent 自己在 battle_plants.c 里
 * 单独允许「地下矿工的唯一交互」，别在这里放开。
 *
 * 写成 static inline 是为了让 host probe（tools/host_probe）能脱离 vita2d
 * 单独编译验证这条规则。 */
/* v187：三叶草 Blow() 吹出屏的飞行窗口 ----------------------------------
 * 原作 TowerDefenseZombieBalloon.StartLogicalBlowTween():
 *   targetPosition = pos + Vector2(gridSize.Y * gridNum.Y * 2f, 0f)
 *   TweenMethod(..., 1.0) + TweenCallback(CompleteLogicalBlowTween -> Destroy)
 * 所以整段飞行恰好 1 秒、方向 +X（远离房子），到点才销毁。 */
#define ZOMBIE_BLOW_SEC 1.0f

/* v320：天使僵尸被三叶草吹退的滑行窗口 ----------------------------------
 * 之前是当帧直接写 x（4 格纯闪现），看不到后退过程。现在按这段时间做
 * 位置插值：起点/落点记在 Zombie.angel_slide_x0/x1，推进放在
 * zombie_update_one() 开头 —— 啃食与各专属分支都会提前 return，
 * 走不到末尾的 zombie_update_push()，不能复用 push_t。
 * 不进入 blowing 状态：那会走 HitBoxDestroy 出屏通道，对空火力就打不到了。 */
#define ANGEL_BLOW_SEC 0.6f

/* v188：Blow() 的唯一启动入口，两个触发端共用（实现在 battle_zombies.c）：
 *   · 无刺雨的三叶草：BloverComponent.Execute() 起风瞬间全场吹
 *   · 仙人三叶草：等第一根 Spike 命中该飞行单位，才由那根刺带着飞走
 * 返回 1 = 本次确实启动了 tween（调用方据此把刺绑到气球上）。 */
int zombie_blow_start(Zombie *z);

/* 飞行中的实体：碰撞盒已销毁，既不能被打也不会打人（灰烬 / 子弹另有闸门）。 */
static inline int zombie_blown_hidden(const Zombie *z) {
	return z && z->used && z->blowing;
}

static inline int zombie_is_snorkel(const Zombie *z){
 return z && z->type>=0 && z->type<TD_ZOMBIE_DEF_COUNT && !strncmp(TD_ZOMBIE_DEFS[z->type].name,"ZombieSnorkle",13);
}
static inline int zombie_snorkel_submerged(const Zombie *z){
 return z && z->used && !z->dying && zombie_is_snorkel(z) && z->in_pool && !z->eating && !z->attacking && z->dolphin_eat_t<=0.0f;
}
static inline int zombie_is_dolphi_sn(const Zombie *z) {
    /* The snorkel/dolphin hybrid is NOT named ZombieSnorkle*. */
    return z && z->type >= 0 && z->type < TD_ZOMBIE_DEF_COUNT &&
           strcmp(TD_ZOMBIE_DEFS[z->type].name, "ZombieDolphiSN") == 0;
}
static inline int zombie_dolphisn_submerged(const Zombie *z) {
    /* While mounted the rider remains above water; once the mount is
     * abandoned, its SwimWalk is submerged until UpToEat begins.
     * A positively timed UpToEat marks an exposed rising zombie because
     * aquatic_dolphisn_up_to_eat sets eating=1 before the first frame. */
    /* Hot per-projectile target gate: reject 99% of entities by cheap
     * state bits BEFORE resolving the one special type by string. */
    return z && z->used && !z->dying && z->in_pool &&
           !z->dolphin && z->dolphin_jt <= 0.0f &&
           !z->eating && !z->attacking && zombie_is_dolphi_sn(z);
}
static inline int zombie_shark_submerged(const Zombie *z) {
    /* TowerDefenseZombieShark uses UNDER_WATER while swimming and exposes
     * itself for the complete 15-second chew interval (maskFlags 9). */
    return z && z->used && !z->dying && z->in_pool && z->ability_t <= 0.0f &&
        !z->eating && !z->attacking && z->type >= 0 && z->type < TD_ZOMBIE_DEF_COUNT &&
        !strcmp(TD_ZOMBIE_DEFS[z->type].name,"ZombieShark");
}
static inline int zombie_aquatic_submerged(const Zombie *z) {
    return zombie_snorkel_submerged(z) || zombie_dolphisn_submerged(z) || zombie_shark_submerged(z);
}
static inline int zombie_dolphin_vault_hidden(const Zombie *z) {
    /* DolphinJump clears its collision/mask flags: no hitboxes while the
     * rider vaults, even though the visible body is above the pool. */
    return z && z->used && !z->dying && z->in_pool &&
           z->dolphin && z->dolphin_jt > 0.0f;
}
static inline int zombie_aquatic_untargetable(const Zombie *z) {
    return zombie_aquatic_submerged(z) || zombie_dolphin_vault_hidden(z);
}
static inline int zombie_underground_hidden(const Zombie *z) {
	if (!z || !z->used) return 0;
	/* v187：吹飞态等价于 HitBoxDestroy。借用本函数让所有既有索敌 /
	 * 伤害 / 近战入口自动生效，不必逐个文件补判定。 */
	if (z->blowing || zombie_aquatic_untargetable(z)) return 1;
	if (!(z->zbh & TD_ZBF_DIGGER)) return 0;
	/* 0.75s 之后是 Land/Dizzy，人已经在地面上了，正常可打。 */
	return z->dig == 1 || (z->dig == 2 && z->dig_t < 0.75f);
}

/* 蹦极是否处于「不可索敌 / 不可伤害」阶段（v75）。
 * 原作 ApplyTargetability(landed) 只在 Drop 落地后的 Idle 等待段关掉
 * invincible、把 maskFlags 置 1；DropEntered / GrabEntered / RiseEntered
 * 都重新调 ApplyDroppingTargetability() —— hitbox 被抑制、invincible=true、
 * maskFlags=0。所以玩家只有一个约 3 秒的窗口能打掉它救下植物。
 *
 * 与矿工的区别：矿工是「地下不存在」，蹦极是「在天上但无敌」。
 * 这里刻意**不**复用 z->air：air 会把蹦极接进三叶草吹飞、气球图标、
 * 防空弹道等完全不同的通道，而原作蹦极根本不是 OFF_GROUND 单位
 * （它的 collisionFlags 是 11 = GROUND|OFF_GROUND|GRIDITEM 的组合）。
 * 与 underground_hidden 一样，索敌侧、子弹侧、伤害入口都要各挡一层。 */
static inline int zombie_bungi_hidden(const Zombie *z) {
	if (!z || !z->used) return 0;
	/* v337：蹦极空投的 payload 落地前同样「在空中」—— 不可被索敌、不可
	 * 被伤害，与蹦极 Drop/Grab/Rise 三段同一口径（它们也都返回 1）。
	 * 收在这一处，植物索敌/弹道/近战/穿盾伤害等 13 个调用点自动一致。 */
	if (z->airdrop) return 1;
	if (!(z->zbh & TD_ZBF_BUNGEE)) return 0;
	return z->bungi_state != 1;   /* 仅落地 Wait 段可被攻击 */
}

/* 阳光外观缩放倍率：|value| / SUN_BASE_VALUE，按 SUN_MAX_SCALE 封顶。
 * 原作 TowerDefenseSunBase.InitCore()：
 *     float num = Mathf.Abs((float)_sunNum / 25f); if (num > 2f) num = 2f;
 * 渲染（battle_render.c 画多大）与点击命中（battle_actions.c 判多大范围）
 * 必须共用这一个函数，否则会出现「看得见点不到」/「点空地也能收」。 */
float sun_visual_scale(int value);

/* 全息卡牌投影的全局卡费修正（v76）。写成 static inline 与上面几个
 * 判定同理由：host probe 要能脱离 vita2d 单独验证数值。
 *
 * 原作 Diamond / Cardless / Scene 下 .scn 内嵌的
 * TowerDefensePacketChangeCost：method="Decrease"，
 * amontDictionary 按 PACKET_TYPE 给的减额是
 *   WHITE/GOLD/COLOUR/STAR/ORIGINAL/ZOMBIE/COVER/GRAY = 25
 *   DIAMOND = 0
 * 多株投影由 CardBehaviorDispatcher.ApplyCost 依次叠加；最后
 * ApplyCost 对 baseCost>=0 且 Cost<0 的情形收口为 0（不会倒贴阳光）。 */
static inline int card_cost_after_discount(int base_cost, int cardless_count, int is_diamond) {
	if (base_cost <= 0) return 0;             /* 传送带免费卡 */
	if (cardless_count < 0) cardless_count = 0;
	int cut = is_diamond ? 0 : 25 * cardless_count;
	int cost = base_cost - cut;
	return cost > 0 ? cost : 0;
}

/* ---- v79 失败演出 / v124 音效与帧率对齐：「僵尸吃掉了你的脑子！」 ----
 * 依据（杂交版反编译 + pck 资源直读，v124 补齐）：
 *  1) TowerDefenseZombieWon.cs::LevelFail()
 *       AudioStopAll() -> AudioPlay("ZombieWon", MUSIC)
 *       ColorRect modulate:a 在 1.0s 内渐入到 0.5
 *       await CreateTimer(2.0) -> AudioPlay("CrazyDaveScream", MUSIC) + ShakeSprite()
 *       ShakeSprite(): 5 次 x 0.05s，Position=(540,300)+RandRange(-10,10)
 *       AnimeCompleted("Idle") -> 隐藏精灵 + DialogCreate("BattleFail")「游戏结束」
 *  2) Asset/Anime/ZombieWon/ZombiesWon.tscn: timeScale = 0.25，
 *     imageAtlasSize = (564,468)；其 .res 直读（tools/godot_res4）：
 *       frameRate = 120.0，clips["Idle"] = [0,115]（116 帧），
 *       sliceTransforms 首帧 sx = 0.016815，线性放大到第 55 帧 sx = 1.0 后保持。
 *     => 实际播放帧率 = 120 * 0.25 = 30fps；
 *        放大段 55/30 = 1.8333s，整段 116/30 = 3.8667s 才 AnimeCompleted。
 *     v79 用的是原版 PvZ1 reanim（25 帧 @12fps、前 12 帧放大）的近似值
 *     （1.0s / 3.2s），v124 改为按杂交版自己的动画资源对齐。
 *  3) 音频注册表 Asset/Config/Audio/AudioResource.json：
 *       ZombieWon -> uid://bwuxsppxk1aqa = Asset/Audio/BGM/ZombieWon.ogg
 *       CrazyDaveScream -> uid://xa331u64glfe = AudioStreamRandomizer，
 *         streams = CrazyDaveScream1.ogg / CrazyDaveScream2.ogg（两个 ~1.45s 短音）。
 *     三份 PCM 已由 tools/gen_sfx_pcm.py 常驻，播放接线在 battle.c。
 *  4) 原版 PVZ CutScene.cpp LostTime*：6000 显示 REANIM_ZOMBIES_WON、
 *    7000~8000 抖动、11000 弹 GameOverDialog；贴图同为 564x468。
 *    移植版沿用杂交版口径（更短），不照搬原版 11s 过场。
 * 视觉（渐暗/放大/抖动/对话框）与音频共用 Game.end_timer 这一条时间轴。 */
#define LOSE_FADE_SEC       1.0f    /* 黑幕 0 → 0.5 alpha（1.0s Tween） */
#define LOSE_FADE_ALPHA     0.5f
#define LOSE_WON_FPS        30.0f   /* .res frameRate 120 × tscn timeScale 0.25 */
#define LOSE_ZOOM_FRAME     55      /* sliceTransforms 放大到 sx=1.0 的帧号 */
#define LOSE_CLIP_FRAMES    116     /* clips["Idle"] = [0,115] */
#define LOSE_ZOOM_SEC       1.833333f  /* 55 / 30 */
#define LOSE_ZOOM_MIN       0.016815f  /* sliceTransforms[0] 的首帧 sx */
#define LOSE_SCREAM_AT      2.0f    /* 杂交版 await 2.0s：惨叫 + 抖动 */
#define LOSE_SHAKE_STEP     0.05f
#define LOSE_SHAKE_COUNT    5
#define LOSE_SHAKE_PX       10.0f
#define LOSE_PRESENT_SEC    3.866667f  /* 116 / 30，失败演出结束后允许重开 */
#define LOSE_WON_W          564.0f  /* ZombiesWon.tscn imageAtlasSize */
#define LOSE_WON_H          468.0f

#endif
