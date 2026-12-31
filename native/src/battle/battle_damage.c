/* Damage/death extraction. Preserves the current port's rules, including
 * approximations; baseline: db4e2259e63168192c29cfb13f22cceaf77724ef. No renderer, pools or global Game. */
#include <string.h>
#include "battle_damage.h"
#include "battle_common.h"
#include "zombie_pogo.h"   /* zombie_underground_hidden */
#include "audio_sfx.h"      /* v140 气球破裂音 BalloonPop */
#include "zombie_sprite.h"  /* v150 气球破裂演出时长 / 飞行条查表 */
#include "zombie_ash.h"     /* v199 爆炸致死的 ashScene 一次性动画查表 */
#include "orig/td_zombie.h" /* existing behavior bits */
#include "battle_hit_flash.h" /* 受击闪亮：damage_common / damage_body 统一置位 */
#include "boss_classic.h"
#include "zombie_special_interrupt.h"
/* v159：僵尸死亡动画时长 —— 取消统一的加速上限。
 * 原版 Zombie::PlayDeathAnim（PVZ-XPLAT-main/src/Lawn/Zombie.cpp:8942）从不做
 * 全局时长压缩：它按僵尸类型给各自的播放速率（Football 24 / Gargantuar·红眼 14 /
 * Snorkel 14 / Digger 18 / Yeti 14 / Boss 18 / 普通 RandRangeFloat(24,30)），
 * 还另有 anim_superlongdeath（1% 概率、137 帧 @14fps ≈ 9.8s）、anim_death2、
 * anim_waterdeath 等专属状态，一律 PLAY_ONCE_AND_HOLD 完整播完才移除尸体。
 * 本移植版此前用 ZDIE_MAX 1.6f 把超过 1.6s 的动画统一快放，
 * 于是巨人 ZombieGargantuar_Death（59 帧 @12fps ≈ 4.9s）被压成 1.6s，
 * 表现为「巨人死亡过快」——不是动画资源缺失，而是播放时长被主动压缩。
 * 现改为：默认按每条 Death 剪辑的原始时长 nat = frames/fps 完整播放；
 * 只有源码里明确带专属播放速率的类型才在下方单独分支处理。
 * 若日后要精确对齐原版各类型的专属 fps，应在这里按类型/状态加分支，
 * 不要再加一个统一的时长上限。 */

void battle_damage_land(Zombie *z, float ground_speed) {
	/* 2026-11-14：天使僵尸「永久飞行」，任何落地流程都不清 air。 */
	if (z && z->type >= 0 && z->type < TD_ZOMBIE_DEF_COUNT &&
	    TD_ZOMBIE_DEFS[z->type].name &&
	    !strcmp(TD_ZOMBIE_DEFS[z->type].name, "ZombieAngel")) {
		z->air = 1;
		return;
	}
	/* v140：气球破裂的爆响。原作 ArmorHitpointsEmpty("Balloon") 里
	 * AudioManager.AudioPlay("BalloonPop")（TowerDefenseZombieBalloon.cs:415）。
	 * 「被对空火力打爆」与「飞到行底 ArmorDelete」两条路径都汇到本函数，
	 * 放这一处即可；天使 / 小鬼云这些没有气球的空中单位不叫。
	 * 判断要在 z->air 清掉之前做。 */
	if (z->air && z->type >= 0 && z->type < TD_ZOMBIE_DEF_COUNT &&
	    strstr(TD_ZOMBIE_DEFS[z->type].name, "Balloon")) {
		audio_sfx_play("BalloonPop");
		/* v150：破裂演出。Pop 条自己把身体从飞行高度降到地面，渲染层只在
		 * 这个窗口内播它（落地后接 Walk/Eat）。没有飞行条的气球变体
		 * （BalloonBomb / Balloonpult 之类地面单位）本来就不会走到 air 分支。 */
		if (zombie_sprite_has_balloon_flight(z->type)) {
			z->balloon_pop_t = zombie_sprite_balloon_pop_sec(z->type);
			if (z->balloon_pop_t <= 0.0f)
				z->balloon_pop_t = ZOMBIE_BALLOON_POP_SEC;
		}
	}
	z->popped = 1;        /* 对气球来说 = 气球已破 */
	z->air = 0;
	z->armor_hp = 0.0f;
	z->armor = 0;
	/* 落地后按普通僵尸的步速走（气球速度 30 -> 地面 17）。
	 * 天使/小鬼云这类没有气球的空中单位走到割草机线时也走这里，
	 * 相当于「落地」，行为一致。 */
	z->speed = ground_speed;
}

/* v62：胳膊断掉判定（原作 DamagePoint "Arm"，damagePersontage 默认 0.5）。
 * 判据用**本体血**（hp - armor_hp）：打铁桶的那一段不该把胳膊打断。
 * 只触发一次（arm_off 幂等），之后绘制切到 NOARM 条。 */
static void check_arm_loss(Zombie *z, BattleDamageRules rules, const BattleDamageEffects *effects) {
	if (!z || !z->used || z->arm_off) return;
	if (rules.body_hp <= 0.0f) return;
	float body = z->hp - z->armor_hp;
	if (body > rules.body_hp * 0.5f) return;
	z->arm_off = 1;
	effects->throw_part(z, BATTLE_DAMAGE_PART_ARM);
}

/* 进入死亡态（v49）：播死亡动画，播完才从场景移除。
 * 原作僵尸血量归零后播 Death/Death1… 动画（不是立刻消失），
 * 移植版此前是 z->used=0 直接消失，这里补上死亡窗口。
 * 没有死亡动画的僵尸（无独立贴图 / 无 Death clip）用 0.25s 快速消失，
 * 不会回退去播走路动画（见 zs_pick 的 ZS_DEATH 特判）。 */
void battle_damage_start_death(Zombie *z, const BattleDamageEffects *effects);

/* v199：ash=1 表示「爆炸伤害致死」—— 走原作 DestroyComponent 的灰烬销毁：
 * 第 ① 段冻住当前帧、整只涂成纯黑剪影（destroyDelay 1 秒）；第 ② 段隐藏
 * 本体、在原地播 ashScene 一次性动画（化灰 / 只留脑袋 / 脑袋掉下来）。
 * 不抛头/胳膊、也不播 Death 条。ash=0 仍是原来的倒地死亡动画。 */
static void start_death_impl(Zombie *z, const BattleDamageEffects *effects, int ash) {
	if (!z || !z->used || z->dying) return;   /* 幂等：已死的不再重入 */
	z->dying = 1;
	/* Death is an authoritative interrupt, not merely a visual override.
	 * Cancel pending/active Fire or cast before death callbacks can spawn
	 * additional entities. A previously released Imp stays released. */
	zombie_special_abort(z);
	z->die_t = 0.0f;
	z->die_scale = 1.0f;
	if (ash) {
		z->ash_die = 1;
		z->ash_t = 0.0f;
		/* type -> 6 套灰烬动画；矿工镐掉了换 IdleNoAxe。
		 * 原作 TowerDefenseZombieDigger.ConfigureAshSprite() 按
		 * instance.ArmorHas("Pick") 选 clip，移植版用 armor_hp/armor 判定。 */
		z->ash_scene = zombie_ash_scene_for(z->type);
		z->ash_no_axe = (z->armor <= 0 || z->armor_hp <= 0.0f) ? 1 : 0;
		/* 原作 CreateCharacterAshEffect() 在 character.inWater 时直接
		 * return null —— 水里没有化灰演出，只有 ① 段的黑剪影 + 下沉。 */
		float anim = z->in_pool ? 0.0f
		           : zombie_ash_anim_sec(z->ash_scene, z->ash_no_axe);
		z->die_dur = ASH_BLACK_SEC + anim;
		z->eating = 0;
		z->attacking = 0;
		z->atk_t = 0.0f;
		z->atk_started = 0;
		z->smash_timer = 0.0f;
		/* 原作顺序：ExecuteDeathEvents() 在 isExplode -> Ash 分支**之前**，
		 * 所以被炸死的影子僵尸照样会召唤影子。 */
		if (effects && effects->on_death) effects->on_death(z);
		return;
	}
	/* v62：原作 DamagePoint "Head" 的 damagePersontage = 0.0 —— 头是在
	 * 血量归零这一刻掉的（不是半血），因此这里抛头碎片。
	 * 胳膊若还没掉（一发把满血僵尸打死），也一起抛出去，别留一具
	 * 「少了头却有两只胳膊」的尸体。 */
	const char *death_name=(z->type>=0 && z->type<TD_ZOMBIE_DEF_COUNT) ? TD_ZOMBIE_DEFS[z->type].name : "";
	int edgar_boss = !strcmp(death_name,"ZombieBossEdgarII");
	if (!edgar_boss && !z->arm_off) {
		z->arm_off = 1;
		effects->throw_part(z, BATTLE_DAMAGE_PART_ARM);
	}
	/* Vehicles play their own death clip without a detached driver head. */
	/* v382（用户）：迪斯科舞王巨人僵尸（ZombieDiscoGargantuar）死亡时整只
	 * 身体倒下，不播掉脑袋的演出 —— 既不抛头碎片，也照常播死亡剪辑。 */
	int disco_garg_headless = !strcmp(death_name, "ZombieDiscoGargantuar");
	if (!edgar_boss && !disco_garg_headless && !td_zombie_is_vehicle(zdef(z)))
		effects->throw_part(z, BATTLE_DAMAGE_PART_HEAD);

	int   fr = 0;
	float fps = 12.0f;
	if (effects->death_clip(z->type, z->zvar, &fr, &fps) && fr > 0) {
		float nat = (float)fr / (fps > 0.0f ? fps : 12.0f);
		const char *name=(z->type>=0 && z->type<TD_ZOMBIE_DEF_COUNT) ? TD_ZOMBIE_DEFS[z->type].name : "";
		/* v159 专属状态①：这几个源类在原版的落地死亡动画是按 24~30fps 播的
		 * （PlayDeathAnim 普通 RandRangeFloat(24,30)、Football 24），而本移植
		 * 把素材烘成 12fps，故按 2x 还原原速。这是**按类型的专属倍率**，
		 * 不是「动画太长就快放」的全局压缩，保留不动。 */
		if (!strcmp(name,"ZombieNormal") || !strcmp(name,"ZombieNormalCone") ||
			!strcmp(name,"ZombieNormalBucket") || !strcmp(name,"ZombieNormalScreendoor") ||
			!strcmp(name,"ZombieFootball") || !strcmp(name,"ZombiePolevaulter") ||
			/* v190：TowerDefenseZombieImpSkeleton.DieProcessing 里写死
			 * sprite.timeScale = timeScale * 2.0 —— 骷髅小鬼倒地也比别人快一倍
			 * （AttackProcessing 的啃食同样是 2.0，见 battle_render.c 的
			 * zombie_anim_time）。 */
			!strcmp(name,"ZombieImpSkeleton")) {
			z->die_scale=2.0f;
			z->die_dur=nat/2.0f;
		} else {
			/* v159 默认：按该僵尸 Death 剪辑的原始时长完整播放，不压缩。
			 * die_scale=1 时渲染层 zanim = die_t * 1，die_dur=nat 时正好在
			 * 最后一帧播完的那一刻才 used=0（PLAY_ONCE_AND_HOLD 语义）。
			 * 巨人 59 帧 @12fps ≈ 4.9s、Boss 107 帧 ≈ 8.9s 都照原始节奏放完，
			 * 不再被统一压进 1.6s。 */
			z->die_dur   = nat;
			z->die_scale = 1.0f;
		}
	} else {
		z->die_dur = 0.25f;                  /* 无死亡动画：快速消失 */
	}
	if (edgar_boss) { z->die_dur=60.0f/12.0f; z->die_scale=1.0f; }
	/* 死亡后不再啃食/攻击：清掉进食与攻击计时 */
	z->eating = 0;
	z->smash_timer = 0.0f;
	z->attacking = 0;
	z->atk_t = 0.0f;
	z->atk_started = 0;
	/* 影子僵尸亡语（图鉴「死亡时在前方召唤一个僵尸影子」）。
	 * 放在 dying 幂等门之后且位于函数末尾：本体的断肢 / 掉头 / 死亡剪辑
	 * 全部就位后才生成，新实体不会扰动本体结算。回调可往僵尸池追加实体
	 * （与 spawn_imp 同一类同步效应），但不改本体的 type / used。 */
	if (effects && effects->on_death) effects->on_death(z);
}

void battle_damage_start_death(Zombie *z, const BattleDamageEffects *effects) {
	start_death_impl(z, effects, 0);
}

/* v81：normal 与 ash 共用主体，只差「要不要拦地下矿工」这一个闸门。
 * 保留 normal 的纵深防御（索敌/子弹/近战侧各自也拦了一层），同时给灰烬
 * 留一条不吃这个闸门的专用通道，避免把「地下只能被炸/被磁力吸走」放宽成
 * 「地下什么都能打」。 */
static void damage_common(Zombie *z, float dmg, BattleDamageRules rules,
                          const BattleDamageEffects *effects, int ash, int allow_aquatic) {
	if (!z || !z->used || dmg <= 0.0f) return;
	if (z->boss_classic && !boss_classic_vulnerable(z->boss_action, z->boss_t)) return;
	if (z->boss_classic && z->shield_hp>0.0f &&
	    (z->boss_action==BOSS_CLASSIC_DAVE_DOOM_START || z->boss_action==BOSS_CLASSIC_DAVE_DOOM_IDLE)) {
		z->shield_hp-=dmg>20.0f?20.0f:dmg;
		if(z->shield_hp<=0.0f){z->shield_hp=0.0f;z->boss_action=BOSS_CLASSIC_DAVE_DOOM_CANCEL;z->boss_t=0.0f;}
		return;
	}
	/* v187：Blow() 已 HitBoxDestroy，连灰烬爆炸也不能再打到飞出去的气球。
	 * 放在 ash 分支之前 —— 灰烬放行的是地下矿工，不是被吹飞的单位。 */
	if (zombie_blown_hidden(z)) return;
	/* v68：地下的矿工不吃普通伤害（DigEntered: collisionFlags=16/maskFlags=16）。
	 * 但灰烬爆炸走 ExplodeHurt，不按碰撞掩码筛目标，能直接炸死他。 */
	/* Pure snorkels and dismounted DolphiSN share the submerged immune phase. */
	if (!allow_aquatic && zombie_aquatic_untargetable(z)) return;
	if (!ash && zombie_underground_hidden(z)) return;
	/* v75：蹦极在 Drop/Grab/Rise 三段无敌，连灰烬也不该穿透。 */
	if (zombie_bungi_hidden(z)) return;
	/* ---- v196：两只「只吃灰烬/免疫灰烬」的僵尸 -----------------------
	 * 图鉴口径：
	 *   ZombieGhost      「常态下无视任何植物，不会受到爆炸以外的伤害」
	 *                    -> 非灰烬伤害一律不吃（幽灵只有照明/灰烬能治）
	 *   ZombieShieldArmor「手持防爆门时……免疫爆炸伤害」
	 *                    -> 灰烬伤害被门吃掉（门还在时）
	 * 都放在「受击闪亮」之前：没吃到伤害就不该闪。 */
	/* 通用无敌剩余秒（目前用于胆小鬼换行后的 1 秒；天使复活无敌已按
	 * 2026-11-14 维护者要求删除），以及蜗牛壳只吃投掷伤害
	 * （「蜗牛壳只会代替本体承受投掷伤害」）。无敌在一切承伤之前；
	 * 壳只在 ash==2 的投掷通道里生效。 */
	if (z->invuln_t > 0.0f) return;
    if (z->morph_done && !strcmp(zdef(z)->name, "ZombieMagicYeti")) dmg *= 2.0f;
	/* v198：胆小鬼「每次受到伤害就换行」—— 这里只打标记，换行演出由
	 * battle.c 的伤害回调消费（本函数是纯函数，拿不到 Game）。 */
	if (!ash) {
		const char *nm = zdef(z)->name;
		if (nm && !strcmp(nm, "ZombieGhost")) return;
		if (nm && !strcmp(nm, "ZombieImpScaredy")) z->hop_t = -1.0f;  /* 见 battle.c */
	}
	if (ash) {
		const char *nm = zdef(z)->name;
		if (nm && !strcmp(nm, "ZombieShieldArmor") && z->armor_hp > 0.0f) return;
	}
	/* 受击闪亮：放在两条「无敌早退」之后，只有真吃到伤害才亮；
	 * 护甲吸收 / 溅射 / DoT 也都算受击（原版 TakeDamage 里同样置
	 * mJustGotShotCounter=25，不区分扣的是护甲还是本体）。 */
	hit_flash_trigger(&z->hit_flash_t);
	/* v196：守护术士发的护盾先于一切护甲承伤（原作 TowerDefenseCharacter
	 * 的 shieldValue，扣光才轮到 armor / hp）。灰烬伤害同口径 —— 护盾是
	 * 额外的血条，不是免伤。 */
	if (z->shield_hp > 0.0f) {
		float rest = z->shield_hp - dmg;
		if (rest <= 0.0f) {
			dmg -= z->shield_hp;
			z->shield_hp = 0.0f;
		} else {
			z->shield_hp = rest;
			dmg = 0.0f;
		}
		if (dmg <= 0.0f) return;      /* 全被护盾吃掉，不进护甲结算 */
	}
	if ((z->zbh & TD_ZBF_POGO) && z->pogo) {
        /* The pole is a magnet-removable prop, never destructible armor.
         * Keep its armor identity for magnets, damage the rider body only. */
        float body=z->hp-z->armor_hp;if(body<0)body=0;
        float hurt=dmg<body?dmg:body;z->hp-=hurt;
        if(body<=hurt)start_death_impl(z,effects,ash);
        else check_arm_loss(z,rules,effects);
        return;
    }
	if (z->armor_hp > 0.0f) {
		float rest = z->armor_hp - dmg;
		if (rest <= 0.0f) {
			z->armor_hp = 0.0f;
			z->armor = 0;                  /* 铁器被打掉，磁力不再管它 */
			/* v181：护甲碎片掉落的演出由 battle_tick 消费（这里拿不到 Game）。 */
			z->armor_drop_pending = 1;
			/* v182：梯子被打掉 -> 换到「无梯子」那套动作（zs_pick 用 zvar 当开关）。
			 * 原作 TowerDefenseZombieLadder.ArmorHitpointsEmpty("Ladder")
			 * 也是 ladderOver = true 后立刻 Walk()。 */
			if (z->type >= 0 && z->type < TD_ZOMBIE_DEF_COUNT &&
			    TD_ZOMBIE_DEFS[z->type].name &&
			    !strncmp(TD_ZOMBIE_DEFS[z->type].name, "ZombieLadder", 12)) {
			    z->zvar = 1;
			    z->ladder_used = 1;
			}
			if (z->air) battle_damage_land(z, rules.ground_speed);
			/* 跳跳僵尸：弹跳杆（Pogo 护甲）被打掉 -> 落地变普通
			 * （原作 TowerDefenseZombiePogo.ArmorHitpointsEmpty("Pogo")）。 */
			if ((z->zbh & TD_ZBF_POGO) && z->pogo) {
                zombie_pogo_drop(z,rules.ground_speed,0);
			}
			/* 读报僵尸：报纸护甲（Paper.tres）被打掉 -> 先原地喘气（Gasp），
			 * 喘完才暴走加速 ×3 —— 原作 TowerDefenseZombiePaper：
			 *   ArmorHitpointsEmpty("Paper") -> SendStateEvent("ToGasp")
			 *   -> GaspEntered: SetAnimation("Gasp", loop:false)
			 *   -> AnimeCompleted("Gasp"): timeScaleInit = 3.0; angry = true
			 * 早先是「护甲破 -> 立刻 ×3」，没有 Gasp 也没有暴走动画，
			 * 观感就是报纸一碎人突然滑走。 */
			if ((z->zbh & TD_ZBF_PAPER) && !z->paper_angry && !z->gasp_play) {
				z->gasp_play = 1;
				z->gasp_t = 0.0f;
				z->eating = 0;
				z->attacking = 0;
			}
		} else {
			z->armor_hp = rest;
		}
	}
	z->hp -= dmg;
	/* 抛小鬼（v45）：巨人（TD_ZBF_IMPTHROW）本体血量降到半血、且还没抛过、
	 * 且还没走到房子跟前（x 够远）时，抛出一只小鬼落在前方继续走。
	 * 原作 TowerDefenseZombieGargantuarBase：
	 *   DamagePointReach("ThrowImp")（ThrowImp 伤害点 damagePersontage 默认 0.5）
	 *   && x > edge.X + gridSize.X*5  -> impThrowFlag=true -> SpawnImp()（只一次）。
	 * 本体血量 = zdef(z)->hp（不含护甲，护甲在 armor_hp 里另记），
	 * 所以阈值用 rules.body_hp*0.5 而不是 max_hp*0.5（巨人护甲不算进抛小鬼阈值）。 */
	if ((z->zbh & TD_ZBF_IMPTHROW) && !z->imp_thrown && !z->throw_pending) {
		float body = z->hp - z->armor_hp;
		/* v374：被魅惑巨人（朝右走）把半血抛小鬼的边界门禁整体镜像：
		 * 普通巨人需站在「左缘 + 5 格」以右（还没走到房子）才抛；
		 * 被魅惑巨人则需站在「右缘 - 5 格」以左才抛，靠右边线就不再投掷。 */
		float throw_edge = z->hypno
			? W2SX(GRID_X + (COLS - 5.0f) * CELL_W)
			: W2SX(GRID_X + 5.0f * CELL_W);
		if (body <= rules.body_hp * 0.5f &&
		    (z->hypno ? (z->x < throw_edge) : (z->x > throw_edge))) {
			/* v225：这里**不再**直接生成小鬼。原作半血只是把
			 * impThrowFlag 置真，真正的投掷发生在 Idle/WalkProcessing
			 * 调 Fire() 播完投掷动作、到 fire 事件帧（第 25 帧）才
			 * SpawnImp()。所以伤害层只挂一个 pending，演出与生成
			 * 交给 battle_zombies.c::zombie_try_garg_throw()。
			 * 维护者 2026-11-12 报的「小鬼不会真的被投出去」就是
			 * 因为旧代码在这里立刻原地 spawn 一只。 */
			z->throw_pending = 1;
		}
	}
	if (z->hp <= 0.0f) start_death_impl(z, effects, ash);
	else check_arm_loss(z, rules, effects);
}

void battle_damage_normal(Zombie *z, float dmg, BattleDamageRules rules,
                          const BattleDamageEffects *effects) {
	damage_common(z, dmg, rules, effects, 0, 0);
}

void battle_damage_ash(Zombie *z, float dmg, BattleDamageRules rules,
                       const BattleDamageEffects *effects) {
	damage_common(z, dmg, rules, effects, 1, 0);
}

/* 雾气穿盾直伤（v32）：大喷菇 damageFlags=2 对「手持盾」僵尸的效果。
 * 池模型 hp = 本体 + 护甲（armor_hp 是护甲子计数）；
 * 穿盾 = 只扣本体那一段，护甲剩余原样保留（铁门不被雾气消耗）。
 * 死亡判据是「本体段耗尽」而不是 hp<=0——盾还挂着时 hp 仍大于 0，
 * 但本体已空就该死（原作 DealHurt 打的就是 body 血条）。 */
void battle_damage_body(Zombie *z, float dmg, BattleDamageRules rules, const BattleDamageEffects *effects) {
	if (!z || !z->used || dmg <= 0.0f) return;
	if (zombie_blown_hidden(z)) return;   /* v187：吹飞中碰撞盒已销毁 */
	if (zombie_underground_hidden(z)) return;   /* v68：同上，地下无敌 */
	if (zombie_bungi_hidden(z)) return;          /* v75：同上，空中蹦极无敌 */
	hit_flash_trigger(&z->hit_flash_t);          /* 穿盾伤害同样算受击 */
	float body = z->hp - z->armor_hp;
	if (body < 0.0f) body = 0.0f;
    if (z->morph_done && !strcmp(zdef(z)->name, "ZombieMagicYeti")) dmg *= 2.0f;
	float real = (dmg < body) ? dmg : body;
	z->hp -= real;
	if (body - real <= 0.0f) battle_damage_start_death(z, effects);
	else check_arm_loss(z, rules, effects);
}

/* v371 大海菇：穿盾本体伤害 + 允许命中水下潜水僵尸。
 * 只放宽 zombie_aquatic_submerged() 这一项；地下矿工（TD_ZBF_DIGGER）、
 * 吹飞与蹦极无敌依旧拦住，避免把「水下可打」扩大成「什么都打得着」。 */
/* v371 大海菇：普通伤害通道，仅放行水下潜水僵尸（其余免疫照旧）。 */
void battle_damage_normal_aquatic(Zombie *z, float dmg, BattleDamageRules rules,
                                  const BattleDamageEffects *effects) {
	damage_common(z, dmg, rules, effects, 0, 1);
}

void battle_damage_body_aquatic(Zombie *z, float dmg, BattleDamageRules rules,
                                const BattleDamageEffects *effects) {
	if (!z || !z->used || dmg <= 0.0f) return;
	if (zombie_blown_hidden(z)) return;
	if (zombie_underground_hidden(z) && !zombie_aquatic_submerged(z)) return;
	if (zombie_bungi_hidden(z)) return;
	hit_flash_trigger(&z->hit_flash_t);
	float body = z->hp - z->armor_hp;
	if (body < 0.0f) body = 0.0f;
    if (z->morph_done && !strcmp(zdef(z)->name, "ZombieMagicYeti")) dmg *= 2.0f;
	float real = (dmg < body) ? dmg : body;
	z->hp -= real;
	if (body - real <= 0.0f) battle_damage_start_death(z, effects);
	else check_arm_loss(z, rules, effects);
}

int battle_damage_update_death(Zombie *z, float dt,
                               void (*update_parts)(Zombie *,float)) {
    if (!z || !z->used || !z->dying) return 0;
    /* v199 灰烬死亡：ash_t 是已过去秒数。
     * ① <ASH_BLACK_SEC 冻姿势涂黑；② 由渲染层播 ashScene 帧条。
     * die_dur 已经是两段之和，到点整只移除。 */
    if (z->ash_die) {
        z->ash_t += dt;
        if (z->ash_t >= z->die_dur) z->used = 0;
        return 1;
    }
    z->die_t += dt;
    update_parts(z, dt);
    if (z->die_t >= z->die_dur) z->used = 0;
    return 1;
}

void battle_damage_projectile_hit(Bullet *b, Zombie *z, void (*damage)(Zombie*,float)) {
	if (!b || !z) return;
	/* v198 蜗牛小鬼：「蜗牛壳只会代替本体承受投掷伤害」。壳是一层只吃
	 * 投掷的独立血条（Zombie.shell_hp），投掷弹先扣壳，扣穿才打到本体。
	 * 普通平射弹 / 近战完全无视它。 */
	float dmg = b->dmg;
	if (z->shell_hp > 0.0f) {
		float rest = z->shell_hp - dmg;
		if (rest <= 0.0f) {
			dmg -= z->shell_hp;
			z->shell_hp = 0.0f;
		} else {
			z->shell_hp = rest;
			dmg = 0.0f;
		}
	}
	if (dmg > 0.0f) damage(z, dmg);
	else b->used = 0;
	if (b->frozen && !z->air) z->slow = FREEZE_SLOW_SEC;
	else if (b->frozen_weak && !z->air) {
		/* v175：弱冰冻弹（海冰菇 / 寒冰仙人掌 / 冰冻坚果 / 海洋星）。
		 * 不覆盖更强的完全冻结或普通冰减速；只在没有强冰时补一层弱冰冻。 */
		if (!ZOMBIE_HAS_STRONG_FREEZE(z) && z->weak_freeze < WEAK_FREEZE_SLOW_SEC)
			z->weak_freeze = WEAK_FREEZE_SLOW_SEC;
	}
	if (b->butter && !z->air) {
		z->butter = 1;
		if (b->snow_butter) {
			/* v375 寒冰投射手：1 秒纯定身 + 控制结束后 3 秒强减速（x0.5）。
			 * z->slow 与 butter_time 在僵尸 update 中并行递减，故设 1+3=4 秒，
			 * 定身结束后恰好还剩 3 秒；已有更强减速不覆盖。 */
			z->butter_time = 1.0f;
			if (z->slow < 4.0f) z->slow = 4.0f;
		} else {
			z->butter_time = BUTTER_STUN_SEC;
		}
	}
	b->used = 0;
}
