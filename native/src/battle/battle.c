#include "plant_sprite.h"
#include "sprite_draw_stats.h"
#include "asset_path.h"
#include "texture_retire.h"
/* Battle scene: initialization, effect adapters and ordered system dispatch.
 * Historical reverse-engineering notes: docs/battle-refactor-source-notes.md. */
#include <stdio.h>
#include <string.h>

#include "battle_internal.h"
#include "battle_umbrella.h"
#include "audio_sfx.h"
#include "audio/audio.h"
#include "battle_geometry.h"
#include "battle_rebound.h"
#include "battle_projectile_wall.h"
#include "plant_behavior.h"  /* v74 弹反判定 pb_is_rebounder */
#include "battle_projectiles.h"
#include "battle_projectile_scope.h"
#include "battle_projectile_policy.h"
#include "boss_projectile_policy.h"
#include "battle_projectile_change.h"   /* 火焰类植物点燃弹丸 */
#include "battle_entities.h"
#include "battle_gloom.h"
#include <math.h>
#include <stdlib.h>
#include "battle_damage.h"
#include "battle_burn.h"     /* v94 火豌豆：燃烧 DoT + 红热 */
#include "battle_frost.h"    /* v303 冰焰豌豆：冻伤 10dps x 4s */
#include "battle.h"
#include "battle_achievements.h"
#include "battle_plant_lantern.h"
#include "almanac_progress.h"
#include "app.h"     /* PICK_TYPE / PICK_IS_IMITATER：picked[] 里的模仿卡编码 */
#include "battle_render.h"
#include "battle_map.h"      /* 地图行为模块（battle_map_supported 现由其实现） */
#include "battle_wave.h"
#include "battle_zombie_bungee.h"   /* v337：空投载体的下落常量 */
#include "gameplay/wave_events.h"   /* v132：8 类波次事件 */
#include "battle_world.h"
#include "battle_slot.h"
#include "battle_fog.h"     /* v204 战场迷雾：每帧浓度/位移推进 + 路灯花/火炬树桩清雾 */
#include "battle_loot.h"     /* v201：掉落表 -> 场上实体（僵尸死亡 / 墓碑吞噬） */
#include "battle_richwood.h" /* v310 宝藏树桩：收纳直射弹 / 宝箱弹命中爆弹 */
#include "rain_rules.h"
#include "conveyor_rules.h"
#include "battle_plants.h"
#include "battle_plant_life.h"
#include "battle_zombies.h"
#include "battle_zombie_fire.h"
#include "battle_input.h"
#include "input.h"
#include "ui.h"
#include "png_sprite_cache.h"
#include "rendering/pvz_nav_button.h"
#include "debug_cheat.h"
#include "zombie_sprite.h"
#include "battle_common.h"
#include "battle_night_rules.h"
#include "zombie_pogo.h"
#include "battle_actions.h"  /* 开局预置植物 PreSpawn */
#include "battle_tutorial.h"  /* v224：1-5 戴夫铲子教程 */
#include "battle_vase.h"     /* v165 砸罐子：开局铺罐 / 每帧推锤子 */
#include "battle_hammer.h"   /* v167 锤僵尸：锤子跟随指针 / 每帧结算命中 */
#include "battle_izm.h"      /* v193 我是僵尸：脑子 / 预设僵尸卡 / 吃脑子判胜 */
#include "battle_lose_audio.h"  /* v124 失败演出音效时间轴 */
_Static_assert(BATTLE_DAMAGE_PART_HEAD == ZS_PART_HEAD &&
               BATTLE_DAMAGE_PART_ARM == ZS_PART_ARM, "damage part IDs must match visual adapter");
#include "orig/td_zombie.h"

Game g = { .rng_state = 0x12345678u, .plant_rng_state = 0x2545F491u };

/* 几何参数：运行时按地图设定（见 battle_start 中 battle_map_* 查询）。
 * 默认值为前院，供 early 访问与 memset 之前的安全回退。 */
float CELL_W = 80.0f, CELL_H = 98.0f, GRID_Y = 75.0f, GRID_X = 260.0f, CAM_X = 90.6f, MOWER_WORLD_X = 230.0f;
/* V173：仅供爆炸震屏在渲染期临时改写的竖向镜头偏移，平时恒 0。 */
float CAM_Y = 0.0f;

const TowerDefenseLevelConfig *g_level = NULL;

/* v161：COLS 宏展开到这里。战斗开局后直接用 g.cols；开局前（选卡预览、
 * early 访问）g.cols 还是 0，就按当前关卡的 .tres gridNum 查表，
 * 再没有关卡时回退普通地图的 9 列。 */
int battle_grid_cols(void) {
    if (g.cols > 0) return g.cols;
    if (g_level) return battle_map_col_count(g_level);
    return DEFAULT_COLS;
}

static int s_hp_mult = 1;
static int s_pause_open, s_pause_focus;
static float s_pause_age;
/* v274：暂停选项单由竖排改成 2x2 网格。原四按钮在 (400,300+i*44)：
 *   「选择关卡 / 重新开始」各向左 96、向下 77 -> (304,377) (304,421)
 *   「主菜单 / 返回」各向右 99、向上 11   -> (499,377) (499,421)
 * 索引按列优先：0/1 是左列上下，2/3 是右列上下。
 * 绘制和触摸命中必须共用这两张表，别各写一套坐标。 */
#define PAUSE_BTN_W 160.0f
#define PAUSE_BTN_H 38.0f
static const float s_pause_btn_x[4]={304.0f,304.0f,499.0f,499.0f};
static const float s_pause_btn_y[4]={377.0f,421.0f,377.0f,421.0f};
/* 读报僵尸动画：原 (409,130)，向左 13、向下 39。 */
#define PAUSE_PAPER_X 396.0f
#define PAUSE_PAPER_Y 169.0f
static const char *const s_pause_labels[] = {"选择关卡","重新开始","主菜单","返回"};

void battle_render_nav_button(float x, float y, float w, float h, const char *label, int focused) {
    pvz_nav_button(x, y, w, h, label, focused);
}

static vita2d_texture *s_pause_panel;

void battle_pause_menu_release_art(void) {
    texture_retire_owned(&s_pause_panel);
}

void battle_pause_menu_draw(int focus, float age, const char *const labels[4]) {
    if (!s_pause_panel) s_pause_panel = asset_load_png("app0:assets/game/effects/pause/pause_panel.png");
    vita2d_texture *panel = s_pause_panel;
    vita2d_draw_rectangle(0,0,960,544,RGBA8(0,0,0,150));
    if(panel)vita2d_draw_texture_scale(panel,260,22,440.0f/vita2d_texture_get_width(panel),490.0f/vita2d_texture_get_height(panel));
    int frame=(int)(age*12.0f)%25,local=0,count=0;
    png_sprite_cache_begin_draw();
    vita2d_texture *paper=png_sprite_page("effects/pause/paper_idle.png",25,frame,&local,&count);
    if(paper && count>0)vita2d_draw_texture_part_scale(paper,PAUSE_PAPER_X,PAUSE_PAPER_Y,local*158.0f,0,158,166,.9f,.9f);
    png_sprite_cache_end_draw();
    for (int i = 0; i < 4; ++i)
        if (labels[i]) battle_render_nav_button(s_pause_btn_x[i], s_pause_btn_y[i],
                                      PAUSE_BTN_W, PAUSE_BTN_H, labels[i], focus == i);
}

int battle_pause_menu_choice(int *focus, const char *const labels[4]) {
    if ((input_repeat(SCE_CTRL_UP) || input_repeat(SCE_CTRL_DOWN)) && labels[*focus ^ 1])
        *focus ^= 1;
    if ((input_repeat(SCE_CTRL_LEFT) || input_repeat(SCE_CTRL_RIGHT)) && labels[*focus ^ 2])
        *focus ^= 2;
    if (inp.tap) {
        for (int i = 0; i < 4; ++i)
            if (labels[i] && ui_hit_rect(inp.tap_x, inp.tap_y, s_pause_btn_x[i], s_pause_btn_y[i],
                                        PAUSE_BTN_W, PAUSE_BTN_H)) return i;
    }
    return (inp.pressed & SCE_CTRL_CROSS) ? *focus : -1;
}

static int s_seeds[MAX_SEED_CARDS];
static int s_seed_n;

/* ---- v96 入场呻吟 --------------------------------------------------------
 * 原作 TowerDefenseZombie.Update 里每 30 物理帧判一次：
 *     if (!inGround && val.X < groundRight + 150) {
 *         inGround = true;
 *         if (inGame) PlayGroanDelayed(++_groanPlaybackGeneration);
 *     }
 * PlayGroanDelayed 等 GD.RandRange(0.5, 3.0) 秒后 AudioPlay(groan)，
 * 且只在「这一代仍然有效、还活着、没在死」时播。
 * 所以：**每只僵尸一生只叫一次，在刚踏进草坪后 0.5~3 秒**，不是循环环境音。
 *
 * groan 是每个僵尸自己的配置字段，但逆向包的 .res 没有导出它，
 * 只好全类型共用 AudioResource 里唯一的那组 ZombieMordenGroans0..5。
 *
 * s_groan_t[i] 语义：0 = 还没武装（在屏幕外），>0 = 计时中，<0 = 已经叫过。
 * 用独立数组而不是 Zombie 字段：这个状态只服务于音频，不进战斗规则。 */
static float s_groan_t[ZOMBIE_COUNT];
static uint64_t s_groan_generation[ZOMBIE_COUNT];
/* v156b：池容量不足导致的丢怪必须可观测，不能悄悄 return -1。
 * 所有出怪路径（波次 / plant_effects / 挑战关友军 / 魔术复原）
 * 都经过本文件的 spawn_zombie()，所以在这里计数即可全覆盖，
 * 不必改动并发最热的 battle_zombies.c。 */
static unsigned s_spawn_drops;
unsigned battle_spawn_drops(void) { return s_spawn_drops; }
/* v275：草耙对齐「第一只僵尸」的一次性 latch。
 * 开局放置时只能按波表猜行；所有出怪路径都收敛到 spawn_zombie()，
 * 第一只地面僵尸真正落位时在这里把草耙校准到它的行与必经列。
 * 每局由 battle_start() 复位，不进存档（断点续玩不会重放草耙）。 */
static int s_rake_align_pending;
/* v157：battle_plants_update() 每帧已经在算 g.zombie_alive_count，
 * 这里只做只读转发，不新增任何每帧开销。 */
int battle_alive_zombies(void) { return g.zombie_alive_count; }
#define GROAN_ENTRY_SX (W2SX(GRID_X + (float)COLS * CELL_W) + 150.0f)

static int ztype_from_name(const char *name) {
	return (int)(td_zombie_find(name) - TD_ZOMBIE_DEFS);
}

static unsigned int rnd(void) {
	g.rng_state = g.rng_state * 1103515245u + 12345u;
	return (g.rng_state >> 16) & 0x7FFF;
}
static float rndf(float a, float b) { return a + (b - a) * (float)(rnd() % 1000) / 1000.0f; }

static int spawn_zombie(int type, int row, float x);  
static int spawn_zombie_ex(int type, int row, float x, int hypno);  /* v158：抛小鬼继承母体阵营 */

static void zombie_throw_part(Zombie *z,int which) { battle_zombies_throw_part(z,which); }

static int damage_death_clip(int type, int variant, int *frames, float *fps) {
    if (zombie_sprite_native_death_anim(type, variant, frames, fps)) return 1;
    return zombie_sprite_anim(type, ZS_DEATH, variant, frames, fps);
}
static void damage_spawn_imp(int row, float x, int hypno) {
    /* v158：小鬼阵营继承巨人母体。spawn_zombie_ex 生成后按 hypno
     * 走 zombie_hypnotize()，与挑战关空投友军是同一条翻阵营入口。 */
    spawn_zombie_ex(ztype_by_name("ZombieImp"), row, x, hypno);
}
/* 影子僵尸亡语：本体倒下时，在前方一格召唤一只「僵尸影子」。
 * 依据：native/src/orig/td_almanac_zombies.h「死亡时在前方召唤一个僵尸影子」、
 * work/zombie_raw.json handbook「僵尸影子：血量270，速度快，无视控制与植物」。
 * 影子自身（ZombieShadowBlack*）必须排除，否则死一只生一只、无限再生。
 * 阵营继承母体，与巨人抛小鬼（damage_spawn_imp）同一口径。 */
static void zombie_on_death(Zombie *z) {
	const char *nm = zdef(z)->name;
	/* v198：全息投影不继承原僵尸的亡语（图鉴第③条）。 */
	if (z->holo) return;
	/* 天使僵尸：可在原地复活一次；2026-11-14 维护者要求删掉复活后的
	 * 8 秒无敌，复活出来就是正常可击杀状态。
	 * ability_done 是新个体上的「已经复活过」位，复活出来的天使不会再复活。 */
	if (!strcmp(nm, "ZombieAngel") && !z->ability_done) {
        /* 2 = one rebirth pending, consumed only after the corpse clip ends. */
        z->ability_done=2;
        return;
    }
	/* v198：罐子僵尸「在当前位置生成一只问号罐子」。
	 * shell=0（问号）内容给一株原版植物（豌豆射手），与图鉴「仅会开出原版内容」
	 * 同一个语义；同格已有罐子时静默失败。 */
	if (!strcmp(nm, "ZombiePot")) {
		int col = zombie_grid_col(z->x);
		if (col < 0) col = 0;
		if (col >= COLS) col = COLS - 1;
		int t = -1;
		for (int k = 1; k <= TD_PLANT_COUNT; ++k)
			if (!strcmp(pdef(k)->saveName, "PlantPeashooter")) { t = k; break; }
		if (t > 0) battle_vase_place(&g, z->row, col, 0, t);
		return;
	}
	/* v198：唤魔使「消灭自己召唤的所有魔魂」。 */
	if (!strcmp(nm, "ZombieEvoker")) {
		for (int i = 0; i < ZOMBIE_COUNT; ++i) {
			Zombie *m = &g.zombies[i];
			if (!m->used || m == z) continue;
			if (strcmp(zdef(m)->name, "ZombieMagicSoul") != 0) continue;
			m->used = 0;
		}
		return;
	}

	/* ---- v195：床车亡语 —— 死掉时放出一只梦游僵尸（小摔哥） ----
	 * 原作 TowerDefenseZombieBed.cs:69 DieEntered -> DestroySet() ->
	 * SpawnDeathReplacement()：
	 *     pos = GetLogicalGlobalPosition() + new Vector2(45, 0)
	 *     packetConfig = GetPacketConfig("ZombieSleeper")   // 小摔哥僵尸
	 *     sleeper.instance.hitpointScale = 床车的 hitpointScale   // 关卡缩放继承
	 *     if (instance.hypnoses) sleeper.Hypnoses()               // 被魅惑则同阵营
	 *     rotation 90° -> 0° 补间 0.2s，0.1s 后 Walk()
	 * 也就是「床板被拆了，睡在上面的小摔哥被摔醒，爬起来继续走」。
	 * 图鉴同款说法：「亡语：床车被破坏时，会使床上的小摔哥僵尸醒来」。
	 *
	 * 移植版此前没有任何僵尸侧死亡生成（只有巨人的抛小鬼与影子僵尸），
	 * 所以床车死了就真的没了。这里按原作补上，位置取 +45 世界单位（朝右，
	 * 也就是车尾那一侧）。
	 * 差异：本工程没有「整只精灵旋转」的通道，90°->0 的起身补间省掉，
	 * 生成即行走；关卡缩放（小僵尸大麻烦）由 spawn 统一处理，不用额外继承。 */
	if (!strcmp(nm, "ZombieBed")) {
		int t = ztype_by_name("ZombieSleeper");
		if (t >= 0) spawn_zombie_ex(t, z->row, z->x + S(45.0f), z->hypno);
		return;
	}

	/* ---- v196：海盗船长的亡语 —— 最近的船员升格成新船长 ------------
	 * 原作 TowerDefenseZombieCaptain.SpawnDeathReplacement()：
	 *   取场景里所有 ZombieCrew，按最近距离挑一只，把它换成船长
	 *   （继承血量比例 / 坐标 / 阵营），船长链条因此可以一直续下去。
	 * 移植版没有「同一实体换类型」的通用入口，这里改成「在原地生成一只
	 * 新船长 + 那只船员退场」，观感等价（原作也是先销毁船员再换上船长）。 */
	if (!strcmp(nm, "ZombieCaptain")) {
		int best = -1;
		float best_d = 0.0f;
		for (int i = 0; i < ZOMBIE_COUNT; ++i) {
			Zombie *c = &g.zombies[i];
			if (!c->used || c == z || c->dying) continue;
			if (strcmp(zdef(c)->name, "ZombieCrew") != 0) continue;
			if (c->hypno != z->hypno) continue;
			float d = fabsf(c->x - z->x) + (float)abs(c->row - z->row) * 1000.0f;
			if (best < 0 || d < best_d) { best = i; best_d = d; }
		}
		if (best >= 0) {
			Zombie *c = &g.zombies[best];
			int t = ztype_by_name("ZombieCaptain");
			if (t >= 0) {
				float cx = c->x;
				int crow = c->row;
				c->used = 0;                 /* 船员退场 */
				spawn_zombie_ex(t, crow, cx, z->hypno);
			}
		}
		return;
	}

	/* ---- v196：时间术士的亡语 —— 首次死亡时整行回溯 ---------------
	 * 原作 TowerDefenseZombieTimeMage：首次死亡时在本行最右侧生成一只全新
	 * 的时间术士（新个体不再带这条亡语，所以不会无限循环）。
	 * ability_done 就是那个「新个体不再触发」的开关，这里用 generation
	 * 无法传给新实体，改在新实体生成后立刻把 ability_done 置 1。 */
	if (!strcmp(nm, "ZombieTimeMage") && !z->ability_done) {
		int t = ztype_by_name("ZombieTimeMage");
		if (t >= 0) {
			float rx = LAWN_RIGHT_S + S(CELL_W * 0.5f);
			int slot = spawn_zombie_ex(t, z->row, rx, z->hypno);
			if (slot >= 0 && slot < ZOMBIE_COUNT)
				g.zombies[slot].ability_done = 1;
			audio_sfx_play("Portal");
		}
		return;
	}

	/* ---- v196：外星飞船坠毁 —— 放出全部乘员 ------------------------
	 * 原作 TowerDefenseZombieUfo：「坠毁时如还有乘员，则原地全部放出」。
	 * 移植版按 3 名小鬼实现（配置里没有乘客计数，取图鉴的常见编排）。 */
	if (!strcmp(nm, "ZombieUfo")) {
		int t = ztype_by_name("ZombieImp");
		if (t >= 0) {
			for (int i = 0; i < 3; ++i)
				spawn_zombie_ex(t, z->row, z->x + S(20.0f) * (float)(i - 1), z->hypno);
			audio_sfx_play("ExplodeCherrybomb");
		}
		return;
	}

	/* ---- v197：雪橇小队散架 —— 放出 4 名队员 ----------------------
	 * 原作 TowerDefenseZombieBobsledVehicleBase.BeginBreak() ->
	 * FinishBreak() -> TeamComponent.ReleaseAll()：车毁（挨够血、压到地刺爆胎、
	 * 或者跑到冰道尽头）时把车上的乘员都放下来继续走。
	 * 图鉴：「搭载 4 名雪橇僵尸队员，散架后释放乘员继续前进」。
	 * 落点沿车身横铺，避免四个叠在同一像素上互相挡住。 */
	if (!strcmp(nm, "ZombieBobsledTeam")) {
		int t = ztype_by_name("ZombieBobsledMember");
		if (t >= 0) {
			for (int i = 0; i < 4; ++i)
				spawn_zombie_ex(t, z->row,
				                z->x + S(18.0f) * (float)(i - 1), z->hypno);
			audio_sfx_play("VaseBreaking");
		}
		return;
	}

	/* ---- v197：雪人雪橇亡语 —— 1 个橄榄雪人 + 3 个橄榄雪橇队员 ------
	 * 图鉴：「亡语：原地放下 1 个橄榄雪人僵尸 + 3 个橄榄雪橇僵尸队员」。 */
	if (!strcmp(nm, "ZombieYetiBobsledTeam")) {
		int y = ztype_by_name("ZombieYetiFootball");
		int m = ztype_by_name("ZombieBobsledMemberRedHelmet");
		if (y >= 0) spawn_zombie_ex(y, z->row, z->x, z->hypno);
		if (m >= 0) {
			for (int i = 0; i < 3; ++i)
				spawn_zombie_ex(m, z->row,
				                z->x + S(22.0f) * (float)(i - 1), z->hypno);
		}
		audio_sfx_play("VaseBreaking");
		return;
	}

	/* ---- v323：白天鹅亡语 —— 骑乘的僵尸脱离天鹅，变成普通僵尸继续走 ----
	 * 图鉴：「亡语：骑乘和被承载的僵尸脱离天鹅继续前行」。原作里天鹅是二类
	 * 护甲，被打掉后本体落地接着走；移植版没有「脱壳换体型」的通用通道，
	 * 按用户口径直接在本体位置生成一只普通僵尸，阵营继承母体
	 * （与床车 / 雪橇队亡语同一口径）。 */
	if (!strcmp(nm, "ZombieSwanRider")) {
		int t = ztype_by_name("ZombieNormal");
		if (t >= 0) spawn_zombie_ex(t, z->row, z->x, z->hypno);
		return;
	}

	if (strncmp(nm, "ZombieShadow", 12) ||
	    !strncmp(nm, "ZombieShadowBlack", 17)) return;
	int t = ztype_by_name("ZombieShadowBlack");
	if (t < 0) return;
	spawn_zombie_ex(t, z->row, z->x - S(CELL_W), z->hypno);
}

static const BattleDamageEffects damage_effects = {
    zombie_throw_part, damage_death_clip, damage_spawn_imp, zombie_on_death
};
static float normal_ground_speed(void) {
    
    static const TowerDefenseZombieDef *normal;
    if (!normal) normal = td_zombie_find("ZombieNormal");
    return S(normal->speed);
}
static BattleDamageRules damage_rules(const Zombie *z) {
    /* v166：小僵尸大麻烦本体血 /4，断胳膊与巨人抛小鬼的「半血阈值」
     * 必须拿缩放后的满血算。否则 body = 0.25*hp 一出生就低于
     * 0.5*hp 阈值：挨一下就掉胳膊、巨人刚出场就满足抛小鬼条件。 */
    float body_hp = zdef(z)->hp;
    if (level_is_little_zombie(g_level)) body_hp *= LITTLE_ZOMBIE_HP_SCALE;
    return (BattleDamageRules){body_hp, normal_ground_speed()};
}
static void zombie_land(Zombie *z) {
    battle_damage_land(z, normal_ground_speed());
}
/* v122：僵尸死亡概率掉落（原作 ZombieDeathComponent.cs:448
 * TryPickZombieDeathFallingObject -> FallingObjectConfig.Pick 加权抽取）。
 *
 * v201：权重不再写死在这个函数里，改由 gameplay/loot_table.c 的
 * LOOT_TABLE_ZOMBIE_DEATH 描述（空/银/金/钻 + 巧克力 + 禅境盆栽）。
 * 本函数只负责"在尸体位置掷一次"。要调概率请改那张表，别在这里加 if。
 *
 * 掉落的落点：z->x 是屏幕坐标（draw_zombie_body 直接拿来当 cx），
 * 脚点高度取本行格底往上一点，东西从尸体身上弹出来。
 * 被魅惑的友军（hypno）算植物方，不掉东西。 */
static void zombie_drop_loot(const Zombie *z) {
    if (z->hypno) return;
    /* v300：财主僵尸原来每 3 秒抛一枚货币（无限刷钱），现在改成死亡必掉
     * 一枚：银 70% / 金 29.5% / 钻 0.5%，走它自己的表。
     * 其余僵尸仍然走通用的死亡掉落表。 */
    const char *zn = zdef(z)->name;
    const LootTable *table = (zn && !strcmp(zn, "ZombieFatGold"))
                             ? &LOOT_TABLE_FAT_GOLD_DEATH
                             : &LOOT_TABLE_ZOMBIE_DEATH;
    battle_loot_drop(&g, table, z->x, cell_bottom(z->row) - S(20.0f), rnd());
}

/* ---- v198：全息投影僵尸（ZombieQX）------------------------------------
 * 图鉴：「3×3 范围内有同阵营非 BOSS 僵尸倒下时，原地生成一个该僵尸的满血
 * 全息投影，然后自身消失；生成的投影不具备原僵尸的亡语」。
 * 挂在每只僵尸真正进入死亡态的那一刻（不是亡语里，因为亡语只对部分类型跑）。 */
static void zombie_qx_try_project(Zombie *dead) {
    if (!dead || dead->used == 0) return;
    if (dead->holo) return;                       /* 投影死亡不再连锁 */
    const char *dn = zdef(dead)->name;
    if (!dn || strstr(dn, "ZombieBoss")) return;
    int dr = zombie_grid_col(dead->x);
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *q = &g.zombies[i];
        if (!q->used || q->dying) continue;
        if (strcmp(zdef(q)->name, "ZombieQX") != 0) continue;
        if (q->hypno != dead->hypno) continue;
        if (abs(q->row - dead->row) > 1) continue;
        if (abs(zombie_grid_col(q->x) - dr) > 1) continue;
        int t = dead->type;
        int slot = spawn_zombie(t, dead->row, dead->x);
        if (slot < 0 || slot >= ZOMBIE_COUNT) return;
        Zombie *h = &g.zombies[slot];
        h->hp = h->max_hp = zdef(h)->hp;          /* 满血投影 */
        h->holo = 1;
        if (dead->hypno) zombie_hypnotize(h);
        q->used = 0;                              /* 投影仪自身消失 */
        audio_sfx_play("Portal");
        return;
    }
}

static void zombie_start_death(Zombie *z) {
    /* v97：巨人用专属死亡音。原作 TowerDefenseZombieGargantuarBase.cs:479
     * AudioPlay("GargantuarDeath")；其它僵尸仍是断肢声。 */
    if (strstr(zdef(z)->name, "Gargantuar")) audio_sfx_play("GargantuarDeath");
    else audio_sfx_play("LimbsPop");
    zombie_qx_try_project(z);            /* v198：全息投影仪先复制，再走死亡流程 */
    zombie_drop_loot(z);                 /* v201：死亡瞬间掷一次掉落表 */
    battle_damage_start_death(z, &damage_effects);
}
static void damage_zombie(Zombie *z, float damage) {
    /* v96：报纸护甲破 -> 嘶啦一声。原作 TowerDefenseZombiePaper 在
     * ArmorHitpointsEmpty("Paper") 的分支里 AudioPlay("NewspaperRip")。
     * 判定用 gasp_play 的 0->1 跳变，battle_damage.c 本身不碰音频。 */
    int gasp_was = z->gasp_play;
    battle_damage_normal(z, damage, damage_rules(z), &damage_effects);
    if (!gasp_was && z->gasp_play) audio_sfx_play("NewspaperRip");
}
static void damage_zombie_body(Zombie *z, float damage) {
    int gasp_was = z->gasp_play;
    battle_damage_body(z, damage, damage_rules(z), &damage_effects);
    if (!gasp_was && z->gasp_play) audio_sfx_play("NewspaperRip");
}
/* v371 大海菇：同上，但走允许水下潜水僵尸的本体伤害通道。 */
static void damage_zombie_body_aquatic(Zombie *z, float damage) {
    int gasp_was = z->gasp_play;
    battle_damage_body_aquatic(z, damage, damage_rules(z), &damage_effects);
    if (!gasp_was && z->gasp_play) audio_sfx_play("NewspaperRip");
}
/* v371 大海菇：普通伤害通道，允许命中水下潜水僵尸。 */
static void damage_zombie_aquatic(Zombie *z, float damage) {
    int gasp_was = z->gasp_play;
    battle_damage_normal_aquatic(z, damage, damage_rules(z), &damage_effects);
    if (!gasp_was && z->gasp_play) audio_sfx_play("NewspaperRip");
}
/* v199：灰烬伤害回调。原作 TowerDefenseCharacterInstance 在爆炸伤害致死时
 * 置 isExplode=true 并创建 ashScene 一次性动画，所以 ExplodeComponent 的全部
 * 伤害（不止地下矿工）、加农炮弹落点 AOE 都走这里；hp>0 时不会进死亡态。 */
static void damage_zombie_ash(Zombie *z, float damage) {
    battle_damage_ash(z, damage, damage_rules(z), &damage_effects);
}

/* ---- v167 锤僵尸：把本文件的伤害通道借给 battle_hammer.c ----
 * 原作 TowerDefenseHammerMode.Attack() 用的是
 *   num = Math.Min(400, armorList[0].hitPoints)
 *   if (!(Hurt(num) > 0.0) && !(hitpoints <= hitpointsNearDeath)) return;
 * 也就是「这一锤有没有穿透到本体」决定要不要 Destroy。
 * v277：battle_damage_normal 仍返回 void，但本体血在这条路径上是确定的
 * （hp - armor_hp），所以直接比较伤害前后的本体血量，得到与原作
 * Hurt(num) > 0 完全同义的返回值。
 * 旧实现用「护甲是否被这一锤打光」反推，路障（甲 370、锤 370）刚好打光
 * 就被判成穿透，于是路障 / 铁桶全都一锤秒 —— 用户报的「打什么都秒杀」。
 * 濒死补刀阈值也一并从 z->max_hp（本体+护甲）改成本体满血
 * rules.body_hp，否则铁桶 1300*0.25=325 恒高于本体 200，永远算濒死。 */
static int hammer_hurt(Zombie *z, float dmg) {
    if (!z || !z->used || z->dying) return 0;
    BattleDamageRules rules = damage_rules(z);
    float body_before = z->hp - z->armor_hp;
    if (body_before < 0.0f) body_before = 0.0f;
    int gasp_was = z->gasp_play;
    battle_damage_normal(z, dmg, rules, &damage_effects);
    /* 报纸僵尸破甲那一声，和 damage_zombie 同口径。 */
    if (!gasp_was && z->gasp_play) audio_sfx_play("NewspaperRip");
    if (z->dying) return 1;        /* 本体打空，伤害层已经起死亡态 */
    float body_after = z->hp - z->armor_hp;
    if (body_after < 0.0f) body_after = 0.0f;
    if (body_after < body_before) return 1;   /* 真吃到本体血 = Hurt(num) > 0 */
    if (body_after <= rules.body_hp * HAMMER_NEAR_DEATH) return 1;  /* 濒死补刀 */
    return 0;                      /* 这一锤全被甲吃掉，僵尸还站着 */
}
/* 原作 Destroy()：立即消灭。移植版改走统一死亡演出（断肢 / 死亡音 / 掉币）。 */
static void hammer_kill(Zombie *z) {
    if (!z || !z->used || z->dying) return;
    zombie_start_death(z);
}
static const HammerEffects hammer_effects = {
    spawn_zombie, hammer_hurt, hammer_kill, rnd
};

static void projectile_impact(const Bullet *b) {
    if (b->ptype <= 0 || b->ptype >= TD_PROJECTILE_COUNT) return;

    /* ---- v215 川菜投手：10% 的落点火焰（只烧落点那一格）------------
     * 特效复用火爆辣椒的 Fire.tscn（ImpactVisual kind=14，57 帧 @60fps），
     * 只是这里只铺一团在落点格，不像辣椒那样整行铺开。
     * 500 伤一次性结算给落点格内所有僵尸，普通弹伤照旧另算。
     * v279（维护者 2026-11-14）：「如果这下爆死僵尸，僵尸会像被炸死一样
     * 化成灰」。原来这里走 damage_zombie()（普通伤害通道），致死只会播
     * 倒地。改成 damage_zombie_ash() —— 与樱桃/辣椒/毁灭菇同一条灰烬通道
     * （battle_damage_ash -> start_death(ash)），被这一下打死的僵尸会化灰；
     * 没死的照常掉血，不影响其它逻辑。 */
    if (b->jala_fire && b->camp == BULLET_CAMP_PLANT) {
        /* v316：火焰伤害由弹丸自带（辣椒小喷菇 50 / 其余走川菜投手的 500）。
         * jala_fire_dmg 为 0 是绝大多数弹丸 memset 后的状态，按旧口径兜底。 */
        float fire_dmg = b->jala_fire_dmg > 0.0f ? b->jala_fire_dmg : JALAPULT_FIRE_DMG;
        int fr = b->lob ? b->target_row : b->row;
        int fc = terrain_point_grid_col(fr,b->x);
        if (fr >= 0 && fr < ROWS && fc >= 0 && fc < COLS) {
            for (int k = 0; k < ZOMBIE_COUNT; ++k) {
                Zombie *z = &g.zombies[k];
                if (!z->used || z->hypno || z->dying) continue;
                if (z->row != fr || terrain_point_grid_col(fr,z->x-24.0f) != fc) continue;
                if (zombie_underground_hidden(z)) continue;
                battle_zombies_fire_thaw(z);
                damage_zombie_ash(z, fire_dmg);
            }
            if (battle_is_dave_chapter_six(g_level)) battle_plants_heat_cell(&g, fr, fc);
            for (int i = 0; i < IMPACT_POOL_MAX; ++i) if (!g.impacts[i].kind) {
                /* v218：火焰铺在**弹丸真实落点**的横坐标上，不再钉在落点格心。
                 * 格心与僵尸最多差半格 —— 僵尸站在格边时火苗离它老远，却仍在
                 * 格内被烧（用户 2026-11-11 反馈）。b->x 就是玩家看到炮弹砸下
                 * 去的那一点：投手弹在 update_lob() 里已经按 v165 的插值修正把
                 * x 回退到「精确穿越 target_y」的位置，直线弹则是命中点本身。
                 * 伤害判定仍按落点格（grid_col_of_x），只是画面跟着落点走。 */
                g.impacts[i] = (ImpactVisual){b->x,
                    (b->lob ? b->target_y : b->y) + S(30.0f),
                    0.0f, 14, 57.0f / 60.0f, b->dir};
                break;
            }
            audio_sfx_play("ExplodeJalapeno");
        }
    }
    /* ---- v215 玉米卷迫击炮：落点当前格全体 + 每只独立黄油 ----------
     * 伤害与黄油都在这里一次性结算；battle_projectiles.c 见到
     * land_cell_all 会跳过通用单体命中，避免同一只被打两次。 */
    if (b->land_cell_all && b->camp == BULLET_CAMP_PLANT) {
        int fr = b->lob ? b->target_row : b->row;
        int fc = terrain_point_grid_col(fr,b->x);
        if (fr >= 0 && fr < ROWS && fc >= 0 && fc < COLS) {
            for (int k = 0; k < ZOMBIE_COUNT; ++k) {
                Zombie *z = &g.zombies[k];
                if (!z->used || z->hypno || z->dying) continue;
                if (z->row != fr || terrain_point_grid_col(fr,z->x-24.0f) != fc) continue;
                if (zombie_underground_hidden(z)) continue;
                damage_zombie(z, b->dmg);
                if (!z->air && rndf(0.0f, 1.0f) < CABBAGE_COB_BUTTER_CHANCE) {
                    z->butter = 1;
                    z->butter_time = CABBAGE_COB_BUTTER_SEC;
                } else if (!z->air && z->butter_time < CABBAGE_COB_STUN_SEC) {
                    /* v372：普通炮弹（没中黄油）落点格走黄油通道纯定身 0.3 秒。
                     * butter 定身只停走/啃/动画，不挂冰减速（z->freeze 解冻
                     * 会补 15 秒 slow，故走黄油）；取 max 语义不覆盖更长的
                     * 黄油定身，也不额外消耗 rndf，黄油 10% 随机流不变。 */
                    z->butter = 1;
                    z->butter_time = CABBAGE_COB_STUN_SEC;
                }
            }
        }
    }
    const char *name = TD_PROJECTILES[b->ptype].name;

    /* v198：地刺西瓜落点残留物。只在植物弹的落点（lob 落地 / 直线命中）
     * 抽签一次；僵尸吐的同名弹由 camp 挡掉。完整 5% / 破损 20% 互斥，
     * 其余 75% 什么都不留。水面、越界落点一律不生成。 */
    if (b->camp == BULLET_CAMP_PLANT && !strcmp(name, "SpikeMelon")) {
        float roll = rndf(0.0f, 1.0f);
        int full = roll < SR_FULL_CHANCE ? 1
                 : roll < SR_FULL_CHANCE + SR_BROKEN_CHANCE ? 0 : -1;
        if (full >= 0) {
            int sr_row = b->lob ? b->target_row : b->row;
            int sr_col = terrain_point_grid_col(sr_row,b->x);
            if (sr_row >= 0 && sr_row < ROWS && sr_col >= 0 && sr_col < COLS &&
                (!g_level || !battle_map_cell_is_water(g_level, sr_row, sr_col)))
                battle_world_add_spikerind(&g, b->x, sr_row, sr_col, full);
        }
    }
    /* v179：毁灭菇炮的落点演出由 cannon_land 的 PB_LAND_CRATER 分支负责
     * （kind 20 蘑菇云 + 弹坑），这里只补音效，不要再生成一个 impact。
     * 原版 TowerDefenseProjectileEffectDoomCobCannonExplode 播的也是 DoomShroom。 */
    if (!strcmp(name, "DoomCobCannonCob")) { audio_sfx_play("DoomShroom"); return; }
    int kind = /* v179：手动炮落点爆炸。原作每种炮弹都有独立粒子场景：
                *   CobCannonCob         -> CobCannonExplosion（爆米花 + BlastMark）
                *   IceCobCannonCob      -> IceCobCannonExplosion（冰爆米花 + BlastMark）
                *   PumpkinCannonCob     -> PumpkinCannonExplosion（南瓜碎 + 南瓜酱 + 唏噗!!）
                *   PotatoCobCannonCob   -> MineExplosion（土块 + 土豆泥 + 唏噗!!）
                *   GarCobCannonCob      -> splatScene = CherryBombExplosion
                * 旧实现里这四个名字既不含 Melon 也不含 Pea，全被判成 kind 0，
                * 落地只响一声 ProjectileHit，画面完全空白。 */
               !strcmp(name, "CobCannonCob")        ? IMPACT_EXPLODE_COB :
               !strcmp(name, "IceCobCannonCob")     ? IMPACT_EXPLODE_ICE_COB :
               !strcmp(name, "PumpkinCannonCob")    ? IMPACT_EXPLODE_PUMPKIN_COB :
               !strcmp(name, "PotatoCobCannonCob")  ? IMPACT_EXPLODE_MINE :
               !strcmp(name, "GarCobCannonCob")     ? 13 :
               /* v163 豌豆大炮的炮弹：原作 splatScene 是 PeaBombExplosion，
                * 和豌豆炸弹（PlantCherryPea）同一套爆炸云 + 白色冲击图。 */
               !strcmp(name, "PeaCobCannonCob") ? 17 :
               strstr(name, "WinterMelon") ? 2 :
               strstr(name, "GoldMelon") ? 3 :
               strstr(name, "Melon") ? 1 :
               /* v95：冰焰豌豆的 .tres 只有 IceSpeedDown（没有 BuffBurn），
                * 名字里却含 "FirePea"，按老顺序会被判成火焰（kind 4）。
                * 必须放在 FirePea 之前，命中特效才跟它的冰减速一致。 */
               strstr(name, "IceFirePea") ? 6 :
               (b->fire || strstr(name, "FirePea")) ? 4 :
               strstr(name, "ZombiePea") ? 9 : strstr(name, "SnowStar") ? 8 :
               strstr(name, "Star") ? 7 : strstr(name, "SnowPea") ? 6 :
               strstr(name, "Pea") ? 5 : 0;
    if (!kind) { audio_sfx_play("ProjectileHit"); return; }
    /* 豌豆炮弹的 splatAudio 在 .tres 里写的是 ExplodeCherrybomb
     * （Registry/Projectile/Config/CannonCob/PeaCobCannonCob.tres）。
     * v179 补齐手动炮音效：三种炮的 .tscn/_Ready 里各自 AudioPlay：
     *   CobCannon / IceCobCannon   -> "DoomShroom"
     *   PumpkinCannon / PotatoCob  -> "MineExplosion" */
    if (kind == 17) audio_sfx_play("ExplodeCherrybomb");
    else if (kind == IMPACT_EXPLODE_COB || kind == IMPACT_EXPLODE_ICE_COB)
        audio_sfx_play("DoomShroom");
    else if (kind == IMPACT_EXPLODE_PUMPKIN_COB || kind == IMPACT_EXPLODE_MINE)
        audio_sfx_play("MineExplosion");
    /* v92：火豌豆命中火焰是原作的 FireSplats（Fire.tres "Done"，46 帧 / 60fps
     * ≈ 0.767 秒），比默认 0.45 秒长，必须单独给 life，否则播到一半就被回收。
     * v95：冰豌豆命中是两层 GPUParticles2D（lifetime = 0.3，见 battle_ice.h），
     * 比默认 0.45 短，同样要显式给 life。 */
    /* v103：西瓜 / 冰瓜 / 黄金西瓜的碎裂粒子活 0.3 秒（原作 tres 的 lifetime），
     * 比默认 0.45 短；不显式给 life 会让碎块在应消失之后还飘 0.15 秒。 */
    float life = (kind == 4) ? (46.0f / 60.0f)
               : (kind == 6) ? ICE_SPLAT_SEC
               : (kind >= 1 && kind <= 3) ? MELON_SPLAT_SEC
               /* v179 落点爆炸：碎片 0.45s + 拟声字 0.75s + 淡出 */
               : (kind >= IMPACT_EXPLODE_COB && kind <= IMPACT_EXPLODE_CHERRY_MINE)
                   ? IMPACT_EXPLODE_LIFE_SEC
               /* 爆炸云按 1 秒归一化（battle_render.c 的 kind 13/17/18 分支） */
               : (kind == 17) ? 1.0f : 0.0f;
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) if (!g.impacts[i].kind) {
        g.impacts[i] = (ImpactVisual){b->x, b->lob ? b->target_y : b->y, 0.0f, kind, life};
        break;
    }
}

/* v163 豌豆大炮：落点 3x3 的 1800 结算完后再喷一轮豌豆炸弹。
 * 原作 TowerDefenseProjectileEffectPeaCobCannonExplode._Ready 里
 * CreateExplode 之后紧跟 AttackCreateAsync()（继承 PeaCobCannon 的父类
 * TowerDefenseProjectileEffectCherryPea），实现在 battle_plants.c，
 * 与豌豆炸弹共用同一个并列弹幕发射器。 */
static void projectile_pea_bomb(const Bullet *b) {
    battle_plants_pea_bomb(&g, b->x, b->target_y, b->target_row);
}

static void gloom_damage(Zombie *z, float amount) {
    if (td_zombie_armor_is_shield(zdef(z))) damage_zombie_body(z, amount);
    else damage_zombie(z, amount);
}
static void gloom_spawn(const Bullet *b, Zombie *target) {
    battle_gloom_spawn(&g, b, target);
}

/* ---- 两种火豌豆：各自的命中附加效果（v171 按维护者口径重排）----
 *
 * FirePeaS（普通豌豆被点燃后的火豌豆）：
 *   直击 40；红热闪红 0.3 秒；
 *   灼烧：v242 起走离散跳伤，20 点 × 2 跳 = 40，每 1 秒跳一次；
 *     v366（用户 2026-12-12）「烧灼伤害增加两跳」—— 跳数 2 -> 4，
 *     即 20 点 × 4 跳 = 80、持续 4 秒（挂身火焰每跳补一团，同步变四团）。
 *     v194 曾经把这段持续伤害整段关掉，v235 恢复；别按旧值 40dps 改。
 *   对命中点 1.25 格内的其它僵尸造成 10 点二次伤害，并挂红热（不挂燃烧：
 *     原作的 BuffBurn 在 hitTargetEventList，只作用于直击目标）。
 *
 * FirePea（向日葵女王专属追踪弹，v216 用户平衡性调整后）：
 *   直击 15；命中挂燃烧 3 秒合计 30（10dps）、红热闪红 0.3 秒；
 *   同格其它僵尸吃 30% 直伤并挂红热（随直击伤害联动）。
 *
 * 坚果头（v194 的豁免已在 v366 撤销）：用户 2026-12-12「坚果僵尸改回吃
 * 火焰豌豆伤害」—— 名字带 "Wallnut" 的僵尸现在和普通僵尸完全一样：吃 40
 * 直伤、吃灼烧跳伤、也会被 1.25 格溅射波及。zombie_is_wallnut_head() 只剩
 * powshroom_after_hit()（火爆菇）在用，别再往火豌豆链路里加回来。
 *
 * 两者共同规则：如果直击目标还是「有护甲的梯子僵尸 / 铁门僵尸」，
 * 梯子或铁门会把烧灼与溅射一起吸收 —— 只结算直击弹伤，不挂燃烧、
 * 不挂红热、不产生二次伤害。溅射目标自身若也带着完整梯子/铁门，
 * 同样吸收这次溅射。
 *
 * 冰焰豌豆 IceFirePea 名字里也含 "FirePea"，但只有 IceSpeedDown，
 * 所以这里按**整名**比较，别用 strstr。 */
#define FIRE_PEA_SPLASH_SCALE 0.3f
#define FIREPEA_BURN_DPS      10.0f   /* v216 平衡性调整：30->10，3 秒合计 30 */
/* v242：火炬版火豌豆 FirePeaS 灼烧改为**离散跳伤**，每 1 秒跳一次（与挂身火焰
 * 周期对齐）；v366（用户 2026-12-12）跳数 2 -> 4（「烧 n 下改成烧 n+2 下」），
 * 单跳仍是 20 —— 合计 40 -> 80、持续 4 秒。女王弹 FirePea 不受影响。 */
#define FIREPEAS_BURN_TICK_DMG  20.0f
#define FIREPEAS_BURN_TICKS      4
#define FIREPEAS_BURN_TICK_INT   1.0f
#define FIREPEAS_SPLASH_DMG   10.0f   /* v194：30 -> 10（1.25 格二次伤害） */
#define FIREPEA_SPLASH_RADIUS 1.25f   /* 格 */
/* 坚果头僵尸：所有名字带 Wallnut 的（ZombieNormalWallnut / WallnutABC /
 * RakerWallnut / GargantuarWallnutZ ...）。
 * v366（用户 2026-12-12）「坚果僵尸改回吃火焰豌豆伤害」之后，火豌豆那条
 * 链路（直击折半 / 燃烧 / 红热 / 溅射）全部不再看这个判定；现在只有
 * powshroom_after_hit()（火爆菇）的附加效果还在用它。 */
static int zombie_is_wallnut_head(const Zombie *z) {
    if (!z || !z->used) return 0;
    const TowerDefenseZombieDef *d = zdef(z);
    return d && d->name && strstr(d->name, "Wallnut") != NULL;
}

static int projectile_is_fire_pea(const Bullet *b) {
    if (!b || b->ptype <= 0 || b->ptype >= TD_PROJECTILE_COUNT) return 0;
    const char *n = TD_PROJECTILES[b->ptype].name;
    return !strcmp(n, "FirePeaS") || !strcmp(n, "FirePea");
}

/* 完整的梯子/铁门会把火豌豆的附加效果吃掉（原作护甲吸收）。
 * 只看这两种护甲，铁桶/路障不在此列。 */
static int zombie_absorbs_pea_fire(const Zombie *z) {
    if (!z || !z->used || !z->armor || z->armor_hp <= 0.0f) return 0;
    const TowerDefenseZombieDef *d = zdef(z);
    if (!d || !d->name) return 0;
    return strstr(d->name, "Ladder") != NULL ||
           strstr(d->name, "Screendoor") != NULL;
}

static void fire_pea_after_hit(const Bullet *b, Zombie *hit) {
    if (!b || !hit) return;
    const char *name = TD_PROJECTILES[b->ptype].name;
    int queen = !strcmp(name, "FirePea");

    /* 直击目标还有完整梯子/铁门：烧灼 + 溅射整体被吸收。 */
    if (zombie_absorbs_pea_fire(hit)) return;

    /* v200：烧到本体就解冻；护甲全吸收的那次上面已经 return，不算烧到。 */
    battle_zombies_fire_thaw(hit);

    /* v194 曾把点燃火豌豆的持续烧灼整段关掉（只做直伤 + 溅射）；
     * v235（维护者 2026-11-12）恢复烧灼，初版「10 点 × 两次」= 20 连续；
     * v242：火炬版 FirePeaS 改为离散跳伤 2 次 × 20 = 40（每 1 秒一次）；
     * v366（用户 2026-12-12）：跳数 +2 -> 4 次 × 20 = 80（4 秒）。
     * 女王弹 FirePea 仍走连续 10dps × 3s = 30（见 FIREPEA_BURN_DPS）。
     * v283（维护者 2026-11-14）：「把火炬坚果的灼伤伤害去掉」——
     * 火炬坚果（PlantFirenut）点出来的火豌豆带 Bullet.no_burn，只保留
     * 40 直伤 + 1.25 格 10 点溅射，不挂持续烧灼；火炬树桩等其它火源照旧。
     * 烧红（red heat）只是表现层，仍然保留。 */
    if (!b->no_burn) {
        if (queen)
            /* v382（用户）：女王火豌豆改为叠层 —— 每次命中 +1 层（10dps/层，线性相加）。 */
            zombie_apply_burn_stack(hit, FIREPEA_BURN_DPS, BURN_TIME_SEC);
        else
            zombie_apply_burn_ticks(hit, FIREPEAS_BURN_TICK_DMG, FIREPEAS_BURN_TICKS, FIREPEAS_BURN_TICK_INT);
    }
    zombie_apply_red_heat(hit, RED_HEAT_ORIG_SEC);

    int hit_col = zombie_col(hit->x);
    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        Zombie *z = &g.zombies[k];
        if (z == hit || !z->used) continue;

        if (queen) {
            /* 女王 FirePea：同格（同一列 + 同一行）30% 直伤。 */
            if (z->row != hit->row || zombie_col(z->x) != hit_col) continue;
        } else {
            /* FirePeaS：命中点 1.25 格半径内的其它僵尸吃 10 点二次伤害
             * （v194 从 30 降到 10）。用格坐标算欧氏距离，允许斜向相邻格，
             * 但不会铺到两格外。 */
            float dx = (z->x - hit->x) / S(CELL_W);
            float dy = (float)(z->row - hit->row);
            if (dx * dx + dy * dy > FIREPEA_SPLASH_RADIUS * FIREPEA_SPLASH_RADIUS)
                continue;
        }

        /* 与直击同一套过滤：地下矿工、蹦极无敌、空中单位、友军都不吃溅射。 */
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        /* 溅射目标自身带完整梯子/铁门：这次溅射被吸收。 */
        if (zombie_absorbs_pea_fire(z)) continue;

        /* v200：火豌豆的二次溅射同样是火焰命中，一并解冻。 */
        battle_zombies_fire_thaw(z);
        damage_zombie(z, queen ? b->dmg * FIRE_PEA_SPLASH_SCALE
                               : FIREPEAS_SPLASH_DMG);
        /* v382（用户「向日葵女王的范围 AOE 灼烧可以叠加」）：同格溅射目标也吃一层
         * 灼烧，与直击同口径叠层（10dps × 层数）。火炬坚果的 no_burn 弹不挂。 */
        if (queen && !b->no_burn)
            zombie_apply_burn_stack(z, FIREPEA_BURN_DPS, BURN_TIME_SEC);
        zombie_apply_red_heat(z, RED_HEAT_ORIG_SEC);
    }
}

/* ---- v303 冰焰豌豆（IceFirePea）的命中附加效果 ------------------------
 * 维护者 2026-11-15 规格：
 *   「把冰炬树桩 / 冰焰南瓜壳 / 冰炬高坚果改成，把飞行过的豌豆变成
 *     冰焰豌豆。冰焰豌豆让僵尸陷入强减速，并造成 40 点伤害，并造成
 *     每秒 10 点冻伤，持续 4 秒。溅射周围 0.5 格，都上冻伤和弱减速
 *     （注意，主目标是强减速，其他是弱减速）。」
 *
 * 分工：
 *   直伤 40        -> PC_TARGETS（battle_projectile_change.c）
 *   主目标强减速    -> Bullet.frozen（battle_damage_projectile_hit）
 *   主目标冻伤      -> 本函数，10dps x 4 秒
 *   0.5 格溅射      -> 本函数：**只挂冻伤 + 弱减速，不结算直伤**
 *                     （规格里只写了「都上冻伤和弱减速」）
 *
 * 名字含 "FirePea"，所以 projectile_is_fire_pea() 用整名比较把它排除，
 * 火豌豆那套烧灼 / 红热 / 1.25 格溅射与它无关。 */
#define ICEFIRE_SPLASH_RADIUS 0.5f   /* 格 */

static int projectile_is_icefire_pea(const Bullet *b) {
    if (!b || b->ptype <= 0 || b->ptype >= TD_PROJECTILE_COUNT) return 0;
    return !strcmp(TD_PROJECTILES[b->ptype].name, "IceFirePea");
}

static void icefire_pea_after_hit(const Bullet *b, Zombie *hit) {
    if (!b || !hit) return;

    /* 主目标：冻伤（强减速已由 Bullet.frozen 在命中时挂上）。 */
    zombie_apply_frost(hit);

    /* 0.5 格溅射：用格坐标算欧氏距离，与火豌豆同一种算法，半径从
     * 1.25 格收到 0.5 格 —— 相邻行 dy=1 已超出半径，实际吃到的是同一
     * 行里紧贴命中点半格内的其它僵尸。 */
    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        Zombie *z = &g.zombies[k];
        if (z == hit || !z->used) continue;
        float dx = (z->x - hit->x) / S(CELL_W);
        float dy = (float)(z->row - hit->row);
        if (dx * dx + dy * dy > ICEFIRE_SPLASH_RADIUS * ICEFIRE_SPLASH_RADIUS)
            continue;
        /* 与直击同一套过滤：地下矿工、蹦极无敌、空中、友军都不吃溅射。 */
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        zombie_apply_frost(z);
        /* 弱减速：不覆盖更强的完全冻结 / 普通冰减速。 */
        if (!z->air && !ZOMBIE_HAS_STRONG_FREEZE(z) &&
            z->weak_freeze < WEAK_FREEZE_SLOW_SEC)
            z->weak_freeze = WEAK_FREEZE_SLOW_SEC;
    }
}

/* ---- v111 直线西瓜/冰瓜的落点 AOE 溅射 ------------------------------
 * 原作 Melon / WinterMelon 的 .tres 都写了 useRange=true + rangeSize=(0.5,1)：
 * 分量截断后 = 命中格同列 + 上下各 1 行，共 3 格。抛射弹（lob）的这份
 * 溅射早已在 battle_projectiles.c 的 update_lob 里实现（splash.dmg*=0.25），
 * 但**直线**发射西瓜的植物（冰瓜大喷菇 WinterMelonShroom 等）走
 * update_straight，命中只有单体，漏掉了这层 AOE。
 * 这里补上：直线 melon 弹命中后，同列上下 ±1 行的其它僵尸吃 25% 溅射。 */
#define MELON_SPLASH_SCALE 0.25f

static int projectile_is_melon(const Bullet *b) {
    if (!b || b->ptype <= 0 || b->ptype >= TD_PROJECTILE_COUNT) return 0;
    const char *n = TD_PROJECTILES[b->ptype].name;
    /* 所有西瓜类投掷物（Melon / WinterMelon / WinterMelonX / GoldMelon /
     * SpikeMelon）的 .tres 都写 useRange=true，命中都有同列 ±1 行的 AOE
     * 溅射。用子串匹配覆盖整族，别只精确比 "Melon"。 */
    return strstr(n, "Melon") != NULL;
}

static void melon_after_hit(const Bullet *b, Zombie *hit) {
    if (!hit) return;
    int col = zombie_col(hit->x);
    int row = hit->row;
    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        Zombie *z = &g.zombies[k];
        if (z == hit || !z->used) continue;
        if (z->row < row - 1 || z->row > row + 1) continue;
        if (zombie_col(z->x) != col) continue;
        /* 与直击同一套过滤：地下矿工、蹦极无敌、空中单位、友军都不吃溅射。 */
        if (!battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) continue;
        damage_zombie(z, b->dmg * MELON_SPLASH_SCALE);
    }
}

/* ---- v296 辣椒大炮菇的 3x3 火焰命中（维护者 2026-11-15）----------------
 * 规格原文：「辣椒大炮菇……子弹接触僵尸时，会造成一个 3*3 的溅射，并用上
 * 一个火焰烧灼的特效。10% 概率对 3*3 格造成 100 点伤害，如果被这个伤害炸死，
 * 会触发那个化成灰的特效（相当于被灰烬烧死）」。
 *
 *   直击目标   通用弹伤（projectileDamage=20）照旧，另挂灼烧 + 红热；
 *   3x3 其余   吃 50% 弹伤（POWSHROOM_SPLASH_SCALE），同样挂灼烧 + 红热；
 *   10% 一发   这一发的 3x3 全体（含直击目标）再结算 100 点 —— 走
 *              damage_zombie_ash() 的灰烬通道，等价于「被灰烬烧死」：
 *              被这一下打死的化成灰，没死的照常掉血。
 *
 * 过滤口径与火豌豆溅射一致：友军（hypno）/ 地下矿工 / 坚果头不吃附加效果；
 * 直击目标带完整梯子或铁门时整段附加效果被盾吃掉（只结算弹伤）。
 * 3x3 按**格**取（行 ±1、列 ±1），与川菜投手落点火焰、玉米卷落点同口径。
 * 每发弹只抽一次 10%（bullet_hit 对同一发只调一次，穿透弹也不重复抽）。 */
#define POWSHROOM_SPLASH_SCALE 0.5f
#define POWSHROOM_BURN_DPS     10.0f   /* 与火豌豆同口径：10dps × 3s */
#define POWSHROOM_BLAST_CHANCE 0.10f
#define POWSHROOM_BLAST_DMG    100.0f
#define POWSHROOM_BOX_CELLS    1       /* 3x3 = 中心格 ±1 */

static void powshroom_after_hit(const Bullet *b, Zombie *hit) {
    if (!b || !hit) return;
    int row = hit->row;
    int col = zombie_grid_col(hit->x);

    /* 直击目标：有手持盾 / 坚果头就整段附加效果跳过（与 fire_pea_after_hit
     * 同一口径，盾只吃弹伤）。 */
    int hit_blocked = zombie_absorbs_pea_fire(hit) || zombie_is_wallnut_head(hit);
    if (!hit_blocked && !hit->dying) {
        zombie_apply_burn_vals(hit, POWSHROOM_BURN_DPS, BURN_TIME_SEC);
        zombie_apply_red_heat(hit, RED_HEAT_ORIG_SEC);
    }

    /* 10%：每发只掷一次。抽中则该 3x3 全体（含直击目标）走灰烬通道。 */
    int blast = (rndf(0.0f, 1.0f) < POWSHROOM_BLAST_CHANCE);

    for (int k = 0; k < ZOMBIE_COUNT; ++k) {
        Zombie *z = &g.zombies[k];
        if (!z->used || z->dying || z->hypno) continue;
        if (abs(z->row - row) > POWSHROOM_BOX_CELLS) continue;
        if (abs(zombie_grid_col(z->x) - col) > POWSHROOM_BOX_CELLS) continue;
        if (zombie_underground_hidden(z)) continue;

        if (z != hit && hit_blocked == 0) {
            if (!zombie_absorbs_pea_fire(z) && !zombie_is_wallnut_head(z)) {
                /* 与直击同一套过滤（友军 / 空中 / 蹦极无敌都不吃溅射）。 */
                if (battle_projectile_target_allowed(z, b, BATTLE_TARGET_ACQUIRE)) {
                    damage_zombie(z, b->dmg * POWSHROOM_SPLASH_SCALE);
                    zombie_apply_burn_vals(z, POWSHROOM_BURN_DPS, BURN_TIME_SEC);
                    zombie_apply_red_heat(z, RED_HEAT_ORIG_SEC);
                }
            }
        }
        if (!blast) continue;
        /* 爆炸不吃「坚果头免疫火焰」也不吃手持盾 —— 灰烬是另一条通道
         * （damage_zombie_ash 内部按 ExplodeHurt 口径处理护甲）。 */
        battle_zombies_fire_thaw(z);
        damage_zombie_ash(z, POWSHROOM_BLAST_DMG);
    }

    if (!blast) return;
    if (battle_is_dave_chapter_six(g_level)) {
        for (int r = row - POWSHROOM_BOX_CELLS; r <= row + POWSHROOM_BOX_CELLS; ++r)
            for (int c = col - POWSHROOM_BOX_CELLS; c <= col + POWSHROOM_BOX_CELLS; ++c)
                battle_plants_heat_cell(&g, r, c);
    }
    for (int i = 0; i < IMPACT_POOL_MAX; ++i) if (!g.impacts[i].kind) {
        /* 复用火爆辣椒那团 57 帧火焰（kind 14），铺在弹丸真实落点。 */
        g.impacts[i] = (ImpactVisual){b->x, b->y + S(30.0f),
                                      0.0f, 14, 57.0f / 60.0f, b->dir};
        break;
    }
    audio_sfx_play("ExplodeJalapeno");
}

/* v196：磁力玉米投手的「剥甲」。返回 1 = 真的扯掉了一层护甲（此时这一发
 * 只打 20 点本体，由 bullet_hit 改伤害）；0 = 目标身上本来就没铁器，按普通
 * 60 点砸击处理。
 * 与磁力菇（battle_plants.c::plant_magnet_ability）同一口径：
 *   护甲血量是叠进 max_hp 里的那一段（battle_zombies.c: hp = d->hp + d->armor），
 *   所以扯掉护甲时必须把这段从 hp / max_hp 里一起扣掉，否则本体白赚一层血。
 * 演出沿用 v181 的护甲精灵：先在当前位置生成一个飞向磁铁的护甲，再清零
 * armor —— 清零后原图层自然不再绘制，看到的就是「护甲被磁铁扯下来」。
 * 没有独立护甲图层的（橄榄球盔之类烘在 body 里）由 spawn 返回 0，静默跳过。 */
static int magnet_cornpult_strip_armor(Bullet *b, Zombie *z) {
    if (!z || !z->armor) return 0;
    float left = z->armor_hp;
    if (left > 0.0f) {
        z->hp -= left;
        z->max_hp -= left;
        if (z->max_hp < 1.0f) z->max_hp = 1.0f;
        if (z->hp > z->max_hp) z->hp = z->max_hp;
        if (z->hp < 0.0f) z->hp = 0.0f;
    }
    /* mode 0 = 飞向磁力源；磁铁此刻就在命中点，护甲朝它飞过去。 */
    battle_world_spawn_armor_fly(&g, z, -1, 0, b->x, b->y);
    z->armor_hp = 0.0f;
    z->armor = 0;
    /* 梯子被吸走要切到「无梯子」动作，与磁力菇一致。 */
    if (z->type >= 0 && z->type < TD_ZOMBIE_DEF_COUNT &&
        TD_ZOMBIE_DEFS[z->type].name &&
        !strncmp(TD_ZOMBIE_DEFS[z->type].name, "ZombieLadder", 12))
        z->zvar = 1;
    audio_sfx_play("Magnet");
    return 1;
}

/* v208 骄阳火球数值（维护者 2026-11-10 口径）：
 *   无盾 40 点 + 20dps 烧灼 3 秒；被梯子/铁门（手持盾）挡住只 20 点。
 * 40 也比表里的 projectileDamage 高，所以命中时直接覆盖 b->dmg。 */
#define SUNFIRE_DMG_CLEAN    40.0f
#define SUNFIRE_DMG_BLOCKED  20.0f
#define SUNFIRE_BURN_DPS     20.0f
/* v285 骄阳仙人掌的骄阳尖刺（维护者 2026-11-14 口径）：
 *   直伤 40（取自 td_plant.h 的 projectileDamage，这里不覆盖），
 *   被命中的单位挂 5 秒灼烧；一发穿透 4 个单位，每个被穿到的
 *   单位各自结算一次 —— 见 Bullet.sunspike。
 * v321（用户 2026-11-17）：「灼烧 10 -> 5，5dps × 5 秒，不能叠加」。
 *   不叠层是免费的：zombie_apply_burn_vals 走 Refresh 语义，burn_t 与
 *   burn_dps 都取 max，同一只被多根刺穿到也只有一份（不会变 10dps）。
 *   别为了「保证不叠加」去改那个函数 —— 它是火豌豆 / 大喷菇共用的。 */
#define SUNCACTUS_BURN_DPS    5.0f
#define SUNCACTUS_BURN_SEC    5.0f
/* v321：骄阳尖刺对气球僵尸的伤害倍率。判据与 v318 双发仙人掌 +5 那条
 * 同口径（仍在空中 + 名字 ZombieBalloon*），差别只在这是乘法。 */
#define SUNCACTUS_AIR_MULT 3.0f
/* v318（用户 2026-11-17）：「双发仙人掌每发子弹对气球伤害提高 5 点」。
 * 表里 projectileDamage 是 10（v223 减半后的值），对气球按 15 结算。
 * 只加在「目标还挂着气球」的那一下，见 bullet_hit 的 balloon_bonus 分支。 */
#define RECACTUS_BALLOON_BONUS 5.0f
/* 火球落点清雾的「一次推进量」：battle_fog_clear_box 内部 step = 600 * dt，
 * 逐格浓度满值 255，故 0.5 秒等效量可一次清空 3x3，随后由回填速率合上。 */
#define SUNFIRE_FOG_STEP      0.5f

/* ---- v330 / v331c 魔法弹共用的「20% 变形成普通僵尸」 ------------------
 * 魔法猫尾草的 SpikeMagic 与魔法豌豆射手的 MagicPea 共用这一份抽签：
 *   · 概率 MZTP_MORPH_CHANCE = 0.20，每发独立抽一次；
 *   · 免疫名单由 battle_zombie_magic_morph_immune() 统一判（僵王 / 女巫 /
 *     天使 / 吸血鬼 / 幽灵 / 各法师与骨系等），与索敌 tier 2 同源；
 *   · 血量按命中前 hp/max_hp 等比缩到新种最大血，不回满，保底 1 点；
 *   · 云雾复用模仿者变身的 IMPACT_IMITATER_MORPH，零新增结构体字段。
 * v331c 抽取目的：魔法豌豆射手（弹种 MagicPea，下标 19）此前只打普通
 * 豌豆伤害，没有任何魔法机制；现在它与猫尾草共用同一个变形入口，
 * 以后调概率 / 免疫名单只改这一处，两边不会漂移。
 * 淡紫传送（v318，MZTP_CHANCE）不在这里，仍只给 SpikeMagic —— 那是
 * 猫尾草专属演出，魔法豌豆的绿豌豆不该染紫。 */
static void battle_magic_bullet_try_morph(Game *g, Zombie *z, int wizard) {
    if (!z || !z->used || z->dying || z->hypno) return;
    if (!wizard && rndf(0.0f, 1.0f) >= MZTP_MORPH_CHANCE) return;
    if (battle_zombie_magic_morph_immune(z)) {
        if (!wizard && !strcmp(zdef(z)->name, "ZombieMagicYeti")) damage_zombie(z, 800.0f);
        return;
    }
    float frac = z->max_hp > 0.0f ? z->hp / z->max_hp : 1.0f;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    if (!battle_zombie_transform_type(g, z, wizard ? "ZombieImp" : "ZombieNormal")) return;
    z->hp = z->max_hp * frac;
    /* 只剩一丝血时也保留 1 点，别让变身本身变成击杀 */
    if (z->hp < 1.0f && frac > 0.0f) z->hp = 1.0f;
    for (int i = 0; i < IMPACT_POOL_MAX; ++i)
        if (!g->impacts[i].kind) {
            g->impacts[i] = (ImpactVisual){z->x, cell_shot_y(z->row), 0.0f,
                IMPACT_IMITATER_MORPH, MZTP_MORPH_LIFE};
            break;
        }
}

/* ---- v341 海盗三线 / 杨桃三线的命中分裂 ------------------------------
 * 原作两株都在弹丸的 hitTargetEventList 里挂 CreateProjectile：
 *   BigStar  5 条（speed 500，dir 330/270/180/90/30）
 *   CaskPea  4 条（dir 0/90/180/270，速度取默认 300）
 * 这里按同一组方向在命中点生成子弹，走 angle=1 的任意角弹道 ——
 * 正上 / 正下 / 正后那几颗必须是 2D 方向，直线弹的 dir(±1) 表达不了。
 * 弹种必须换成「小一号」的那颗（PeaBomb / Star），否则会递归分裂。 */
static int battle_proj_by_name(const char *name) {
    if (!name) return 0;
    for (int i = 1; i < TD_PROJECTILE_COUNT; i++)
        if (TD_PROJECTILES[i].name && !strcmp(TD_PROJECTILES[i].name, name)) return i;
    return 0;
}

static void battle_spawn_split_bullet(int row, float x, float y, int proj,
                                      float dmg, float speed, float dx, float dy) {
    if (proj <= 0 || proj >= TD_PROJECTILE_COUNT) return;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.001f) return;
    /* v343：起点沿各自方向外移出碰撞圆。原来直接落在命中点，而
     * update_angle 的判定圆（hit_radius + S(28)）本来就罩住那里，
     * 于是 4/5 颗分裂弹第一帧就会回打同一只：
     *   CaskPea 50 + 4x25 = 150、BigStar 30 + 5x12 = 90。
     * 原作语义是「向四周飞出去」，外移后只有同一行前后真有别的
     * 僵尸时才会命中（垂直那几颗在移植里本来就没有同行目标可打）。 */
    y += S(terrain_surface_dy_x(&g,row,x));
    const float fly_z = projectile_launch_z(row, y);
    {
        float ux = dx / len, uy = dy / len;
        x += ux * S(SPLIT_SPAWN_OFFSET);
        y += uy * S(SPLIT_SPAWN_OFFSET);
    }
    for (int i = 0; i < BULLET_COUNT; i++) {
        Bullet *nb = &g.bullets[i];
        if (nb->used) continue;
        memset(nb, 0, sizeof(*nb));
        nb->used = 1;
        nb->row = row;
        nb->ptype = proj;
        nb->dmg = dmg;
        nb->camp = BULLET_CAMP_PLANT;   /* 显式写，别依赖 memset 的 0 */
        nb->dir = (dx >= 0.0f) ? 1 : -1;
        nb->angle = 1;
        nb->x = x;
        nb->y = y;
        nb->fly_z = fly_z;
        nb->vx = dx / len * speed;
        nb->vy = dy / len * speed;
        /* v343：与常规弹一致（其它 call site 都是 S(28)），原来写死
         * 20 让分裂弹的判定圆反而比普通豌豆小一圈。 */
        nb->hit_radius = S(28.0f);
        nb->life = 3.0f;
        nb->lifetime_limited = 1;
        return;
    }
}

/* v371 狂热星：20 点烧灼 + 2 格内 5 点 AOE。 */
#define FEVER_STAR_BURN_DMG  20.0f
#define FEVER_STAR_AOE_DMG    5.0f
#define FEVER_STAR_AOE_CELLS  2.0f

static void bullet_hit(Bullet *b, Zombie *z) {
    /* T15：传送门吸收必须先于所有命中回调/附加效果。以前晚到在前置
     * 解冻/磁力剥甲/传送和点火/音效之后，虽然直伤 return，状态已改变。
     * 弹道层共用本判据，禁止再结算范围溅射或穿透。 */
    if (battle_projectile_absorbed_by_portal(z, b)) {
        b->used = 0;
        audio_sfx_play("Portal");
        return;
    }
    /* v310 宝藏树桩的宝箱弹：HitBack(0.15 格 / 0.1s) +
     * ExplodeProjectileFromMetaData（把 6 枚被吞下的子弹放出来继续飞）。
     * v313 起分两批各 3 发（第二批 0.2 秒后由 battle_richwood_update 放出）。
     * 只挂在命中回调，飞出屏 / 落地销毁不会走这里 —— 与原作的
     * hitTargetEventList 语义一致。 */
    battle_richwood_on_hit(&g, b, z);
    if (b->chest_bullet) return; /* Capacity hold: no impact, damage or slot reuse yet. */
    /* v200：带火焰标记的弹（火炬树桩 / 火焰南瓜头点燃的豌豆）命中即解冻。
     * FirePea / FirePeaS 还会在下面 fire_pea_after_hit() 里再清一次，幂等。 */
    if (b->fire || (z->night_frozen && (projectile_is_fire_pea(b) || b->sunfire || b->pow_blast)))
        battle_zombies_fire_thaw(z);
    /* ---- v221 传送猫尾草：命中时 10% 把僵尸「送回」1.5 格 ----------------
     * 用户 2026-11-11 规格：「10 几率把僵尸渐隐，向后传送一点五格再出现」。
     * tp_zap 由 fire_bullet_proj() 按发射者 PlantCatTailTP 置位，且**不随
     * 传送演出结束清掉**（演出在命中前就跑完了），所以这里一定还能读到。
     * 每发弹只抽一次：抽不中也把它清掉，免得穿透弹重复抽。 */
    if (b->tp_zap) {
        b->tp_zap = 0;
        if (rndf(0.0f, 1.0f) < ZTP_CHANCE) battle_zombie_tp_begin(z);
    }
    /* v196：磁力玉米投手抽中 20% 的那一发，命中先扯护甲；真的扯掉了就只
     * 打 20 点本体（维护者定的「剥甲 20% -> 20 伤」，不是 60）。
     * 必须排在下面的 battle_damage_projectile_hit 之前 —— 否则伤害会被
     * 还没扯掉的护甲吃掉一截。 */
    if (b->mag_strip) {
        b->mag_strip = 0;
        if (magnet_cornpult_strip_armor(b, z)) b->dmg = MAG_DMG_STRIP;
    }
    /* v198：地刺西瓜本体对车辆 50 点（普通目标仍按表里的 40 点）。 */
    if (b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
        !strcmp(TD_PROJECTILES[b->ptype].name, "SpikeMelon") &&
        td_zombie_is_vehicle(zdef(z))) b->dmg = 50.0f;
    /* ---- v312 吸金磁射手（PlantGoldPea）：按「有没有防具」分档 ------
     * 用户口径：1.4 秒攻击一下，有防具的目标 100 点、普通僵尸 50 点。
     * 判据用 armor_hp>0（路障 / 铁桶 / 铁门 / 橄榄球盔 / 报纸 都在这一
     * 层），护甲被打光的同一只僵尸立刻回落到 50 档 —— 也顺带避开
     * z->armor 那个「能被磁力吸走的铁器」语义（它不含报纸等非金属）。 */
    if (b->camp == BULLET_CAMP_PLANT &&
        b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
        !strcmp(TD_PROJECTILES[b->ptype].name, "GoldPea"))
        b->dmg = (z->armor_hp > 0.0f) ? 100.0f : 50.0f;
    if (!b->lob) projectile_impact(b);
    /* v96：命中音走弹丸专属 splatAudio（原作 BulletField.PlaySplatData）。
     * 只有 13 个弹种在 .tres 里写了这个字段（西瓜 MelonImpact、火焰系 Ignite、
     * 玉米炮/阳光 ExplodeCherrybomb…），其余保持 SplatNormal0..2 随机 ——
     * 一刀切成单音会让"打中"这件事听起来比原版更假。 */
    {
        const char *splat = (b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT)
                          ? audio_sfx_splat_for(TD_PROJECTILES[b->ptype].name) : NULL;
        if (splat) audio_sfx_play(splat);
        else audio_sfx_play_pick("SplatNormal", 3);
    }
    /* ---- v208：阳光南瓜掌「破坏气球伤害翻倍」 ------------------------
     * 维护者 2026-11-10：「阳光南瓜掌改成 4 秒打一下（而不是两下），不过
     * 破坏气球时伤害翻倍（更容易破坏气球）」。
     * fireNum 已改成 1（见 td_plant.h），这里只补「对空中单位双倍」。
     * 判空用 td_zombie_is_air（coll 只有 OFF_GROUND 的那批：气球 / 天使 /
     * 小鬼云 / 飞行器），和弹丸 collisionFlags 的空中判定同一套口径。 */
    if (b->air_double && td_zombie_is_air(zdef(z))) b->dmg *= 2.0f;
    /* ---- v318：双发仙人掌对气球 +5 --------------------------------------
     * 「每发子弹对气球伤害提高 5 点」。判据 = 名字是 ZombieBalloon* 且仍在空中
     * （还挂着气球）：气球被打爆落地后就是普通僵尸，该恢复正常伤害；
     * ZombieBalloonpult 是地面车、名字同样以 ZombieBalloon 开头，靠 td_zombie_is_air
     * 这一半挡掉，与 air_double 那条完全同口径。
     * 放在 battle_damage_projectile_hit 之前（本段下面几行才真正扣血），
     * 与 air_double 的乘法可叠加。 */
    if (b->balloon_bonus && td_zombie_is_air(zdef(z)) &&
        !strncmp(zdef(z)->name, "ZombieBalloon", 13))
        b->dmg += RECACTUS_BALLOON_BONUS;
    /* ---- v208：骄阳火球 --------------------------------------------------
     * 维护者 2026-11-10：「骄阳火球在没有被梯子、铁门抵挡时，造成 40 点伤害，
     * 并持续烧灼 20 伤害。否则只造成 20 点伤害」+「火球能短暂照亮一段区域」。
     *   有手持盾（铁门/梯子/报纸，且盾还在）-> 只 20 点，不点燃；
     *   无盾                                 -> 40 点 + 20dps 烧灼 3 秒
     *                                          + 落点 3x3 雾被吹开一下。
     * sunfire 是 fire_bullet_proj() 按发射者 saveName 打的标记，只骄阳
     * 豌豆射手的弹会带，所以不会波及别的弹种。 */
    if (b->sunfire) {
        const TowerDefenseZombieDef *zd = zdef(z);
        int shielded = td_zombie_armor_is_shield(zd) && z->armor && z->armor_hp > 0.0f;
        if (shielded) {
            b->dmg = SUNFIRE_DMG_BLOCKED;
        } else {
            b->dmg = SUNFIRE_DMG_CLEAN;
            zombie_apply_burn_vals(z, SUNFIRE_BURN_DPS, BURN_TIME_SEC);
            int fc = zombie_col(b->x);
            if (fc >= 0 && fc < COLS && b->row >= 0 && b->row < ROWS) {
                /* 一次清满一格 0..255 需要 255/600 ≈ 0.43 秒，这里给 0.5
                 * 保证 3x3 当场全亮；之后按 FOG_FADE_IN_PER_SEC 回填，
                 * 大约 0.85 秒重新合上 —— 即「短暂照亮一段区域」。 */
                battle_fog_clear_box(&g, fc, b->row, 1, SUNFIRE_FOG_STEP);
            }
        }
    }
    /* ---- v285：骄阳尖刺的灼烧 ------------------------------------------
     * 40 点直伤已经在表里（SUNFIRE 那套按盾分档的口径只属于骄阳火球），
     * 这里只补「被命中的单位烧 5 秒、每秒 5 点」（v321 由 10 降到 5，
     * 合计 25）。穿透的每一只都会各自走一遍 bullet_hit，所以被穿到的单位
     * 全都会带火；但 zombie_apply_burn_vals 是 Refresh 语义（burn_t 与
     * burn_dps 都取 max），同一只被多根刺穿到只会刷新时长、不会叠成 10dps。
     * 位置刻意放在「传送门吞弹」之后：被门吞掉的这一发连伤害都不结算，
     * 更不该留下 5 秒火焰。 */
    if (b->sunspike) zombie_apply_burn_vals(z, SUNCACTUS_BURN_DPS, SUNCACTUS_BURN_SEC);
    int fire_pea = projectile_is_fire_pea(b);
    int icefire = projectile_is_icefire_pea(b);   /* v303 */
    int melon = projectile_is_melon(b);
    /* Restore the base damage after each hit so successive pierced targets
     * get their own multiplier based on whether they are currently airborne. */
    {
        const float sunspike_dmg = b->dmg;
        int sunspike_scaled = 0;
        float air_bonus_dmg = 0.0f;
        int air_bonus_applied = 0;
        if (b->air_bonus > 0.0f && td_zombie_is_air(zdef(z))) {
            air_bonus_dmg = b->dmg;
            b->dmg += b->air_bonus;
            air_bonus_applied = 1;
        }
        if (b->sunspike && z->air) {
            b->dmg = sunspike_dmg * SUNCACTUS_AIR_MULT;
            sunspike_scaled = 1;
        }
        /* 注意：这一步内部会清 b->used，但仍要读 b->dmg / b->ptype，
         * 所以火豌豆的后续处理放在它之后、且只用只读字段。 */
        float before = z->hp + z->shield_hp;
        battle_damage_projectile_hit(b,z,damage_zombie);
        if (!b->mote && b->mote_owner_identity &&
            b->mote_row >= 0 && b->mote_row < g.rows &&
            b->mote_col >= 0 && b->mote_col < COLS &&
            b->mote_owner_slot >= 0 && b->mote_owner_slot < TD_SLOT_COUNT) {
            Plant *cells = g.plants[b->mote_row][b->mote_col];
            Plant *owner = &cells[b->mote_owner_slot];
            const Plant *pot = &cells[TD_SLOT_POT];
            float loss = before - fmaxf(z->hp, 0.0f) - z->shield_hp;
            if (loss > 0.0f && owner->used && owner->mote_identity == b->mote_owner_identity &&
                pot->used && !strcmp(pdef(pot->type)->saveName, "PlantPotVampire"))
                owner->hp = fminf(owner->max_hp, owner->hp + VAMPIRE_POT_HEAL_RATIO * loss);
        }
        if (sunspike_scaled) b->dmg = sunspike_dmg;
        if (air_bonus_applied) b->dmg = air_bonus_dmg;
    }
    /* ---- v310/v386 极寒冰瓜投手：单次抽签分档冻结 ----
     * 主目标与溅射目标都走本函数（update_lob 复制弹体后调 effects->hit），
     * 所以一处判定就覆盖两路，不必在弹道层另起一套。强减速不在这里：
     * 弹体的 frozen 标记由 pj_frozen() 认 "WinterMelon" 前缀置 1，上面
     * battle_damage_projectile_hit 已经给每只目标挂了 z->slow。
     *
     * v386：50% 概率冻结 1 秒、15% 概率冻结 3 秒，一次抽签互斥分档。
     * 放在扣血之后：这一发已经打死的僵尸不再冻结 —— 否则 freeze 分支会
     * 抢在死亡动画之前 return，把尸体的演出按住。也不缩短更长的冻结。 */
    if (b->camp == BULLET_CAMP_PLANT &&
        b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
        !strcmp(TD_PROJECTILES[b->ptype].name, "WinterMelonX") &&
        !z->air && !z->dying && z->hp > 0.0f) {
        float r = rndf(0.0f, 1.0f);
        float fsec = 0.0f;
        if (r < WMX_FREEZE_LONG_CHANCE) fsec = WMX_FREEZE_LONG_SEC;
        else if (r < WMX_FREEZE_LONG_CHANCE + WMX_FREEZE_CHANCE) fsec = WMX_FREEZE_SEC;
        if (fsec > 0.0f && z->freeze < fsec) z->freeze = fsec;
    }
    /* ---- v311 大蒜三线射手：两侧驱赶 + 前方中毒 --------------------
     * 原作 TowerDefensePlantThreePeaterGFireComponentDefinition.res 的三条
     * 发射头是 offsetLine = -1 / 0 / +1：上下两行走加权树
     * Garlic 0.7 / GarlicP 0.3，中行（正前方）恒定 GarlicP。
     * 图鉴「驱赶两侧的僵尸，并使前方的僵尸中毒」正好对这两半：
     * 按**实际弹种**判即可，不必再传「打的是哪一路」。
     * 注意 b->ptype 是 pb_shot_mix() 换过之后的真实弹种（见
     * battle_plants.c::fire_bullet_proj 开头的 b->ptype = proj）。 */
    if (b->camp == BULLET_CAMP_PLANT &&
        b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
        z->used && !z->dying) {
        const char *pj = TD_PROJECTILES[b->ptype].name;
        if (!strcmp(pj, "GarlicP")) {
            /* v342 图鉴：「毒蒜子弹会为单格范围内所有僵尸附加 3 秒中毒
             * （不会换行）」。原来只给直击的那一只挂 —— 同一格里叠着
             * 好几只时，只有最前面那只中毒。这里按**命中格**铺开，
             * 与 PeaBomb 溅射同一口径（格窗口半径 0 = 命中格本身）。
             * 毒按「取较长一份」刷新，与燃烧一致，不叠加；
             * 免疫位 TD_BUF_POISONING 的目标不吃（与 zombie_transform
             * 里清 poison_t 的判据一致）。 */
            int pcol = zombie_grid_col(z->x);
            for (int k = 0; k < ZOMBIE_COUNT; ++k) {
                Zombie *o = &g.zombies[k];
                if (!o->used || o->dying || o->hypno) continue;
                if (o->row != z->row || zombie_grid_col(o->x) != pcol) continue;
                if (zombie_buff_immune(o, TD_BUF_POISONING)) continue;
                if (o->poison_t < GARLIC_POISON_SEC)
                    o->poison_t = GARLIC_POISON_SEC;
            }
        } else if (!strcmp(pj, "Garlic")) {
            battle_zombies_garlic_repel_one(z);
        }
    }
    /* ---- v341 海盗三线射手：两种豌豆爆弹的命中结算 --------------------
     * 数据（Asset/Config/Projectile/Pea/PeaBombDefault.tres 与 Cask/）：
     *   PeaBomb baseDamage 40 / hitChestsScale 3.0 / useRange(.5,.25)
     *   CaskPea baseDamage 80 / useRange(.5,.25) / hitPesontage 0.5 /
     *     hitTargetEventList = HitBack(0.125 格 / 0.1s)
     *                        + 4 x CreateProjectile(dir 0/90/180/270)
     * 图鉴：「常态豌豆爆弹 40 伤 + 25% 溅射，对宝箱 3 倍；30% 概率豌豆桶，
     * 80 直击 + 50% 溅射 + 微小击退（大型僵尸减半），并向四周分裂出
     * 豌豆爆弹」。直伤沿用 v314 平衡值 25 / 50，倍率照抄原作。
     * 溅射范围 = 命中格本身（rangeSize 换算成半径是 0,0），同格的其它
     * 僵尸吃 scale 倍；主目标已经在上面吃过全额。
     * 宝箱不在这里：宝箱是占格障碍（Grave）不是僵尸，打箱走
     * battle_projectiles.c 的直线弹撞箱分支。 */
    if (b->camp == BULLET_CAMP_PLANT && !b->lob && z->used &&
        b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT) {
        const char *pj = TD_PROJECTILES[b->ptype].name;
        int is_cask = !strcmp(pj, "CaskPea");
        if (is_cask || !strcmp(pj, "PeaBomb")) {
            float scale = is_cask ? PIRATE_CASK_SPLASH_SCALE
                                  : PIRATE_PEA_SPLASH_SCALE;
            int hcol = zombie_grid_col(z->x);
            for (int k = 0; k < ZOMBIE_COUNT; ++k) {
                Zombie *o = &g.zombies[k];
                if (o == z || !o->used || o->dying || o->hypno) continue;
                if (o->row != z->row || zombie_grid_col(o->x) != hcol) continue;
                damage_zombie(o, b->dmg * scale);
            }
            if (is_cask) {
                /* 微小击退 0.125 格；大型僵尸（巨人 / 车类）减半。 */
                if (!z->dying) {
                    float push = S(PIRATE_CASK_KNOCKBACK_CELLS * CELL_W);
                    if (td_zombie_is_crush(zdef(z))) push *= 0.5f;
                    z->x += push;
                    if (z->x > LAWN_RIGHT_S) z->x = LAWN_RIGHT_S;
                }
                /* 向四周分裂出豌豆爆弹（原作 4 条 CreateProjectile）。
                 * 弹种是 PeaBomb 本身，但 PeaBomb 不再分裂，不会递归。 */
                int split = battle_proj_by_name("PeaBomb");
                if (split > 0) {
                    static const float sdir[4][2] = {
                        { 1.0f, 0.0f }, { 0.0f, 1.0f },
                        { -1.0f, 0.0f }, { 0.0f, -1.0f }
                    };
                    for (int k = 0; k < PIRATE_CASK_SPLIT_PEAS; ++k)
                        battle_spawn_split_bullet(z->row, z->x,
                                                  cell_shot_y(z->row),
                                                  split, PIRATE_PEA_DMG,
                                                  PIRATE_CASK_SPLIT_SPEED,
                                                  sdir[k][0], sdir[k][1]);
                }
            }
        }
    }
    /* ---- v341 杨桃三线射手：命中分裂 5 颗小星星 -----------------------
     * 图鉴：「发射的子弹命中目标后可以分裂成 5 颗伤害为 20 的小星星，沿
     * 杨桃弹道发射」。原作 BigStarDefault.tres 的 hitTargetEventList 正是
     * 5 条 CreateProjectile（speed 500，dir 330/270/180/90/30）—— 与
     * Plant.cpp:911 StarFruitFire() 的五方向同源（Godot 角度 y 向下，
     * 330 度 = 右上 30 度）。弹种取表里已有的 Star（小星图元）：不能再用
     * BigStar，否则会自己分裂自己。 */
    if (b->camp == BULLET_CAMP_PLANT && !b->lob && z->used &&
        b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
        !strcmp(TD_PROJECTILES[b->ptype].name, "BigStar")) {
        int shard = battle_proj_by_name("Star");
        if (shard > 0) {
            static const float sdir[5][2] = {
                {  0.866025f, -0.5f },   /* 330 度 右上 */
                {  0.0f,      -1.0f },   /* 270 度 正上 */
                { -1.0f,       0.0f },   /* 180 度 正左 */
                {  0.0f,       1.0f },   /*  90 度 正下 */
                {  0.866025f,  0.5f },   /*  30 度 右下 */
            };
            for (int k = 0; k < STARPEATER_SHARD_COUNT; ++k)
                battle_spawn_split_bullet(z->row, z->x, cell_shot_y(z->row),
                                          shard, STARPEATER_SHARD_DMG,
                                          STARPEATER_SHARD_SPEED,
                                          sdir[k][0], sdir[k][1]);
        }
    }
    /* ---- v313 魅惑菇射手：Cupid 命中即魅惑，且这一发继续穿透 ----------
     * 原作 Fire_Resource_c9ace: projectileName=Cupid / baseDamage 0 /
     * damageFlags 2 / penetrateNum 10000 —— 直伤为 0，靠命中事件把僵尸
     * 变成友军。dmg==0 时 battle_damage_projectile_hit 已经把 b->used
     * 清零（"0 伤 = 这一发没了"），这里补回来继续飞；同帧重复命中由
     * update_straight 的 pierce_left/hitmask 分支拦住（见
     * fire_bullet_proj 里给发射者打的 pierce_left=10000）。 */
    if (b->camp == BULLET_CAMP_PLANT &&
        b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
        !strcmp(TD_PROJECTILES[b->ptype].name, "Cupid") &&
        z->used && !z->dying && !z->hypno) {
        /* T13：Cupid 也遵循 BuffHypnoses 的免疫位。免疫目标不翻阵营，
         * 但本弹的穿透/0 伤恢复逻辑不变，不能误吞后续命中。 */
        if (!zombie_buff_immune(z, TD_BUF_HYPNOSES)) {
            zombie_hypnotize(z);
            /* v314：Cupid 魅惑限时 3 秒；已是友军者不刷新计时。 */
            z->hypno_t = HYPNO_CUPID_SEC;
        }
        b->used = 1;
    }
    /* v314（维护者 2026-11-15）：财神金盏花的金币弹命中**不再**掉落可拾取货币，
     * 「命中掉一枚、点一下就能收」这套拾取功能整个关掉。金币弹本身
     * （环形 8 发 / 三档面值伤害）不变；只是命中不再产出货币实体。
     * 原 v313 分支是「原作 hitTargetEventList(collect=true)」的对应实现，
     * 代码仍在 git 历史里（验证 PVZ_ONLY 回溯）。 */
    /* ---- v371 狂热星（FeverStar）：命中加 20 点烧灼 + 2 格内 5 点 AOE ---- */
    if (b->camp == BULLET_CAMP_PLANT && !b->lob && z->used &&
        b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT &&
        !strcmp(TD_PROJECTILES[b->ptype].name, "FeverStar")) {
        /* 20 点烧灼伤害 = 20 dps × 1 秒，走现成燃烧 DoT 通道（含挂身火焰）。 */
        zombie_apply_burn_vals(z, FEVER_STAR_BURN_DMG, 1.0f);
        zombie_apply_red_heat(z, RED_HEAT_ORIG_SEC);
        for (int k = 0; k < ZOMBIE_COUNT; ++k) {
            Zombie *o = &g.zombies[k];
            if (o == z || !o->used || o->dying || o->hypno) continue;
            float dx = (o->x - z->x) / S(CELL_W);
            float dy = (float)(o->row - z->row);
            if (dx * dx + dy * dy > FEVER_STAR_AOE_CELLS * FEVER_STAR_AOE_CELLS) continue;
            if (!battle_projectile_target_allowed(o, b, BATTLE_TARGET_ACQUIRE)) continue;
            damage_zombie(o, FEVER_STAR_AOE_DMG);
        }
    }
    if (fire_pea) fire_pea_after_hit(b, z);
    /* v303：冰焰豌豆的冻伤 + 0.5 格溅射。b 已被上面清 used，这里只读
     * ptype / x / row 这些不会被清掉的字段。 */
    if (icefire) icefire_pea_after_hit(b, z);
    /* 直线西瓜的 AOE 溅射：抛射弹（lob）的溅射已在 update_lob 里做，
     * 这里只补直线弹，避免双重溅射。 */
    if (melon && !b->lob) melon_after_hit(b, z);
    /* v296：辣椒大炮菇的炮弹 —— 3x3 火焰溅射 + 烧灼，10% 再炸 100 点（灰烬）。 */
    if (b->pow_blast) powshroom_after_hit(b, z);
    /* ---- v301 / v307：第 10 章魔法系的特殊弹 ---------------------------
     * 都按**弹种名**判，不加 Bullet 字段（Game 布局不动，存档不受影响）。
     *
     * ① MagicCellImpact 系 —— 原作这三枚弹的 hitTargetEventList 挂的是
     *    同一个事件类 TowerDefenseCharacterEventMagicCellImpact.Run：
     *      · MagicShock      MagicCellImpact{ blowBack = 0.1 }（魔法睡莲）
     *      · MagicBubbleShot MagicCellImpact{}（魔法海蘑菇的普通泡泡）
     *      · MagicBubbleSeal MagicCellImpact{ seal = true }（封印泡泡）
     *    语义：先取「命中点所在网格」的所有敌对僵尸（target 本身已经在上面
     *    的同格命中里吃过一次，所以循环里要跳过它），逐个 ProjectileHurt；
     *    然后 blowBack > 0 时对**同格所有**僵尸（含 target）EventHitBack；
     *    最后 seal 且非 BOSS 时给 target 挂 BuffMagicAnchor —— 那是
     *    time=3.0 的 Step 里 `character.timeScale *= 0.0`，即原地定住 3 秒，
     *    移植版落到 Zombie.seal_t（与冰封共用「站住不动」的语义）。
     *
     * ② MagicFlashBall（荧光魅惑菇的共鸣闪光）：baseDamage 0，
     *    rangeType Bomb / useRange / rangeSize(1.5,1.5) —— 命中点 3x3 格内
     *    所有敌方僵尸 AddBuff(Dizziness{time=5.0})，纯控制零伤害。
     *    移植版落到 Zombie.dizziness_t（会整帧冻结动作）。
     *
     * ③ PumpkinWizard（巫师南瓜的变形魔法）：弹伤 0，命中即把目标换成
     *    ZombieImp（PumpkinWizard.tres 的 hitTargetEventList
     *    = CharacterEventTransform{transformName=ZombieImp}）。 */
    if (b->camp == BULLET_CAMP_PLANT && b->ptype > 0 &&
        b->ptype < TD_PROJECTILE_COUNT) {
        const char *mn = TD_PROJECTILES[b->ptype].name;
        int cell_impact = !b->lob &&
            (!strcmp(mn, "MagicShock") ||
             !strcmp(mn, "MagicBubbleShot") ||
             !strcmp(mn, "MagicBubbleSeal"));
        if (cell_impact) {
            int fc = zombie_grid_col(z->x);
            int blow = !strcmp(mn, "MagicShock");
            for (int k = 0; k < ZOMBIE_COUNT; ++k) {
                Zombie *o = &g.zombies[k];
                if (!o->used || o->hypno || o->dying) continue;
                if (o->row != z->row || zombie_grid_col(o->x) != fc) continue;
                if (o != z) damage_zombie(o, b->dmg);
                /* 0.1 格的后退：原作是 1 秒的 HitBack 补间，这里按位移量
                 * 直接推 0.1 格。EventHitBack 对**同格所有**目标都执行，
                 * 包括刚被命中的这一个，所以不跳过 o == z。 */
                if (blow && o->used && !o->dying) {
                    o->x += S(0.1f * CELL_W);
                    if (o->x > LAWN_RIGHT_S) o->x = LAWN_RIGHT_S;
                }
            }
            if (!strcmp(mn, "MagicBubbleSeal") &&
                z->used && !z->dying && !z->hypno &&
                zdef(z)->physique != TD_ZP_BOSS) {
                /* BuffMagicAnchor.Step 每帧 timeScale *= 0.0，3 秒后自行结束；
                 * 再次命中取 max，不叠加。 */
                z->seal_t = 3.0f;
            }
        } else if (!b->lob && !strcmp(mn, "MagicFlashBall")) {
            int fc = zombie_grid_col(z->x);
            int zr = z->row;
            for (int k = 0; k < ZOMBIE_COUNT; ++k) {
                Zombie *o = &g.zombies[k];
                if (!o->used || o->hypno || o->dying) continue;
                if (abs(o->row - zr) > 1) continue;
                if (abs(zombie_grid_col(o->x) - fc) > 1) continue;
                if (zombie_buff_immune(o, TD_BUF_DIZZINESS)) continue;
                if (o->dizziness_t < 5.0f) o->dizziness_t = 5.0f;
            }
        } else if (!strcmp(mn, "PumpkinWizard")) {
            battle_magic_bullet_try_morph(&g, z, 1);
        } else if (!b->lob && !strcmp(mn, "SpikeMagic")) {
            /* v318 魔法猫尾草：30% 把命中的僵尸染淡紫、渐隐、送回 1 格
             * （v331 从 3 格改小；最远到草坪右缘）、紫色褪去渐现。按
             * **弹种名**判，不加 Bullet 字段；这一发仍然命中即销毁
             * （不设 pierce_left）。每发只抽一次；不借用 Bullet::tp_zap
             * （那是传送猫尾草 10% 的专属通道，两边互不干扰）。僵尸被打死
             * 的当帧 z->dying 已置位，begin() 内部还会再挡一次。 */
            if (z->used && !z->dying && !z->hypno) {
                if (rndf(0.0f, 1.0f) < MZTP_CHANCE)
                    battle_zombie_magic_tp_begin(z);
            }
            /* v330 / v331c：与上面的传送是两次独立抽签，同一发两样都中
             * 也可以。变形本体抽到共用函数里，魔法豌豆射手也调它。 */
            battle_magic_bullet_try_morph(&g, z, 0);
        } else if (!b->lob && !strcmp(mn, "MagicPea")) {
            /* v331c 魔法豌豆射手（PlantPeaShooterMagic）：弹种 MagicPea
             * 此前只有绿豌豆的普通伤害，没有任何魔法效果。现在共用
             * v330 的 20% 变普通僵尸（含免疫名单 / 比例血量 / 云雾）。
             * **不接** v318 淡紫传送 —— 那是猫尾草专属演出。 */
            battle_magic_bullet_try_morph(&g, z, 0);
        }
    }
}

/* v74 弹反扫描：直线弹飞进带弹反植物的格 -> 掉头反向。
 * 原作 BlockComponent.CanReboundProjectile：只反弹**非追踪非抛射**的直线弹，
 * 且 parent.camp == bullet.camp（同阵营）。移植版植物弹 camp=PLANT，
 * 保护伞也是植物（同阵营），命中即 dir 取反。
 * 独立于纯弹道模块跑，因为它要读 plants 数组（弹道模块刻意不依赖 Game）。 */
static void battle_rebound_scan(void) {
    /* 弹道回调可能已爆出新子弹、复用了旧槽；必须扫更新后的弹池。
     * 本次扫描只改弹，不改草坪，故每格的保护伞状态最多查一次。 */
    _Static_assert(GRID_MAX_COLS <= 32, "rebound cell mask width");
    uint32_t checked[GRID_MAX_ROWS] = {0}, reflects[GRID_MAX_ROWS] = {0};
    const int grid_cols = COLS;
    const int cols = grid_cols < GRID_MAX_COLS ? grid_cols : GRID_MAX_COLS;
    const int rows = ROWS < GRID_MAX_ROWS ? ROWS : GRID_MAX_ROWS;
    for (int i = 0; i < BULLET_COUNT; i++) {
        Bullet *b = &g.bullets[i];
        /* 原作 BlockComponent 只反弹同阵营弹：保护伞是植物，故只管植物弹；
         * v85 僵尸吐的豌豆不该被己方保护伞打回去。 */
        if (!b->used || b->camp != BULLET_CAMP_PLANT ||
            b->lob || b->track || b->angle || b->pierce) continue;
        /* v208：小阳光萤火虫不参与弹反（它不是会被保护伞打回去的豌豆）。 */
        if (b->mote) continue;
        if (b->rebound_cd > 0) { b->rebound_cd--; continue; }
        int col = zombie_col(b->x);
        if (col < 0 || col >= cols || b->row < 0 || b->row >= rows) continue;
        /* 弹丸中心须在本格范围内（不越过格边界误弹邻格） */
        float cx = cell_cx(col);
        if (fabsf(b->x - cx) > S(CELL_W) * 0.5f) continue;
        uint32_t bit = UINT32_C(1) << col;
        if (!(checked[b->row] & bit)) {
            checked[b->row] |= bit;
            if (battle_rebound_cell(&g, b->row, col)) reflects[b->row] |= bit;
        }
        if (reflects[b->row] & bit) {
            b->dir = -b->dir;
            b->rebound_cd = 8;
        }
    }
}


void battle_set_coin_balance(int64_t coins) { g.coin_balance=coins>=0?coins:0; }
void battle_set_shop_features(uint32_t features) { g.shop_features=features; }
int battle_current_sun(void) { return (int)g.sun; }
/* v278：从第一个出怪的波里预读「第一只陆路僵尸」的行。
 * 与 v275 的差别：水路行直接跳过（草耙不摆水里）；一行都没读到就返回 -1，
 * 交给 spawn_zombie() 的运行时 latch 兜底。
 * 只认显式 line（1-based）；line<=0 是发波时随机行，预读不了。 */
static int rake_first_land_row(const TowerDefenseLevelConfig *lv) {
    if(!lv)return -1;
    const TowerDefenseLevelWaveManagerConfig *wm=level_wave_manager(lv);
    if(!wm || !wm->wave)return -1;
    for(int w=0;w<wm->waveCount;++w) {
        const TowerDefenseLevelWaveConfig *wave=&wm->wave[w];
        if(!wave->spawn || wave->spawnCount<=0)continue;
        for(int s=0;s<wave->spawnCount;++s) {
            int line=wave->spawn[s].line;
            if(line<=0)continue;
            int row=line-1;
            if(row<0 || !line_ok(lv,row))continue;
            if(battle_map_row_is_water(lv,row))continue;
            return row;
        }
        return -1;   /* 只看第一个出怪的波，它没写死陆路行就交给运行时 */
    }
    return -1;
}
/* v278：整关的出生行是不是「全水路」。
 * 只要有一条 spawn 没写死行（随机行可能落到陆路）或写了陆路行，就返回 1。
 * 全部写死在水路行 -> 0：草耙不出现，也不消耗库存。 */
static int rake_has_land_spawn(const TowerDefenseLevelConfig *lv) {
    const TowerDefenseLevelWaveManagerConfig *wm=level_wave_manager(lv);
    if(!lv || !wm || !wm->wave)return 1;   /* 读不到波表：不判全水路 */
    int saw=0;
    for(int w=0;w<wm->waveCount;++w) {
        const TowerDefenseLevelWaveConfig *wave=&wm->wave[w];
        if(!wave->spawn || wave->spawnCount<=0)continue;
        for(int s=0;s<wave->spawnCount;++s) {
            saw=1;
            int line=wave->spawn[s].line;
            if(line<=0)return 1;           /* 随机行可能落到陆路 */
            int row=line-1;
            if(row<0 || !line_ok(lv,row))continue;
            if(!battle_map_row_is_water(lv,row))return 1;
        }
    }
    /* 一条 spawn 都没有（砸罐子 / 锤僵尸全是墓碑出怪）-> 不判全水路，
     * 照常摆，靠 spawn_zombie 的 latch 对齐第一只地面僵尸。 */
    return saw ? 0 : 1;
}
int battle_place_rake(int sun) {
    if(!g_level)return 0;
    int lanes[MAX_ROWS],count=0;
    for(int row=0;row<g.rows && row<MAX_ROWS;++row) {
        if(!line_ok(g_level,row))continue;
        int water=0;
        for(int col=0;col<COLS;++col)if(battle_map_cell_is_water(g_level,row,col)){water=1;break;}
        if(!water)lanes[count++]=row;
    }
    /* v278：没有任何陆路行（整张图都是水）-> 不出现，调用方不收库存。 */
    if(count<=0)return 0;
    /* v278：出生点全在水路 -> 摆上去也没人踩，干脆不出现也不消耗。 */
    if(!rake_has_land_spawn(g_level))return 0;
    /* 优先落在第一只陆路僵尸的显式行；波表没写死行时先随机挑一条陆路行，
     * 等第一只陆路僵尸真正生成时由 spawn_zombie() 再校准一次（覆盖事件 /
     * 罐子 / 墓碑等路径，以及第一只走水路的关卡）。 */
    int row = lanes[rnd()%count];
    int predicted = rake_first_land_row(g_level);
    if(predicted>=0 && predicted<g.rows)row=predicted;
    if(row<0 || row>=g.rows)return 0;
    if(!battle_world_spawn_rake(&g,row,4,sun))return 0;
    s_rake_align_pending=1;
    return 1;
}
int64_t battle_take_coin_credit(void) { int64_t value=g.coin_credit;g.coin_credit=0;return value; }
/* v278：草耙是不是真的被僵尸踩掉了。取走即清零 —— 一局最多返回一次 1，
 * app 拿到才扣库存。摆放本身不算消耗（买了没用就退出再进，耙子还在）。 */
int battle_take_rake_credit(void) {
    if (!g.rake.spent) return 0;
    g.rake.spent = 0;
    return 1;
}
/* v201：本局捡到的巧克力，取走即清零。与 coin_credit 同款分工：
 * 战斗层只记数，落盘与 UI 由 app 负责（battle 不直接改 app 存档字段）。 */
int battle_take_chocolate_credit(void) {
    int v = g.loot_chocolate_credit;
    g.loot_chocolate_credit = 0;
    return v;
}
/* v201：取走一个待入池的禅境盆栽品种（1-based type），返回 0 表示没有。
 * app 循环调用直到 0，再交给 zen_place() —— 这样战斗层不知道 zen 的存在。 */
int battle_take_zen_pot_credit(void) {
    if (g.loot_zen_credit_count <= 0) return 0;
    int seed = g.loot_zen_credit[0];
    for (int i = 1; i < g.loot_zen_credit_count; ++i)
        g.loot_zen_credit[i - 1] = g.loot_zen_credit[i];
    g.loot_zen_credit[--g.loot_zen_credit_count] = 0;
    return seed;
}
/* v202：礼盒掉落的总闸门，由 app 每帧同步（禅境激活 + 温室有空盆）。
 * 战斗层只把它记在 world 上，不反过来依赖 zen / app。 */
void battle_set_zen_loot_enabled(int on) { g.zen_loot_enabled = on ? 1 : 0; }
/* v118：有钱币正在飞向钱袋但尚未到账。app 用它决定「点击瞬间就亮钱袋」。
 * v119：flying==2 是「已入账、只剩淡出」的币，不能再算成待收入，
 * 否则淡出的 0.25s 会一直刷新钱袋计时。 */
int battle_coin_flying(void) {
    for(int i=0;i<COIN_POOL_MAX;i++) if(g.coins[i].used && g.coins[i].flying==1) return 1;
    /* v234：胜利钱袋喷出的 5 枚金币是纯演出、不占 Coin 池，但它们在飞向
     * 屏幕下方的钱袋 UI 那 1.75 秒里，那个 UI 必须亮着 —— 否则币会「飞进
     * 空屏幕」。这里把这段也算成"金币在飞"，app 就会照常驱动钱袋显示。 */
    if(g.state==ST_WIN && g.victory.kind==VICTORY_BAG &&
       g.victory.collected && !g.victory.bag_credited) return 1;
    return 0;
}
/* v125：拾取事件计数（单调递增）。app.c 比较前后两帧，取「本帧点了钱」脉冲。 */
int battle_coin_pick_events(void) { return g.coin_pick_events; }

/* ---- v76 全息卡牌投影：全局卡费修正 -------------------------------
 * 原作 TowerDefensePlantCardless._Ready() 把自己那份
 * TowerDefensePacketChangeCost 注册进 TowerDefenseManager 的全局列表，
 * CardBehaviorDispatcher.ApplyCost() 对每张卡依次跑一遍所有注册项，
 * 最后 `baseCost >= 0 && Cost < 0 -> 0` 收口。那份配置的实际数值
 * （从 pck 内 Diamond / Cardless / Scene 下 .scn 的 internal resource 解出）是：
 *
 *   method           = "Decrease"
 *   amontDictionary  = { 0:25, 1:25, 2:0, 3:25, 4:25,
 *                        5:25, 6:25, 7:25, 8:25 }
 *
 * key 是 TowerDefenseEnum.PACKET_TYPE：0 WHITE / 1 GOLD / 2 DIAMOND /
 * 3 COLOUR / 4 STAR / 5 ORIGINAL / 6 ZOMBIE / 7 COVER / 8 GRAY。
 * 也就是「除钻石卡外，每株投影让每种卡便宜 25 阳光，多株叠加」。
 * 投影自己就是钻石卡，所以它不给自己打折。
 *
 * 移植版把结果落在 Seed.cost 上：卡面数字（battle_render.c）、
 * 可否负担、种植扣费（battle_actions.c）全都只读这个字段，
 * 所以每帧重算一次即可让整条链同步，种下/铲掉/被吃都自动生效。
 * 必须用 Seed.base_cost 当基准：传送带免费卡的 base_cost=0，
 * 而且降费后 cost 可能已经是 0，直接拿 cost 减会越减越错、
 * 铲掉投影后也涨不回来。 */
typedef struct { const char *bank, *category, *name; } PacketCategoryEntry;
#include "orig/td_packet_categories.h"

/* Packet categories are immutable. Never cache the resulting cost: merchants,
 * projectors, the conveyor and the technology pool can change mid-step. */
static unsigned char seed_diamond[TD_PLANT_COUNT + 1];
static int seed_categories_ready;
static void seed_index_categories(void) {
    if (seed_categories_ready) return;
    for (unsigned i = 0; i < sizeof(PACKET_CATEGORY_ENTRIES)/sizeof(PACKET_CATEGORY_ENTRIES[0]); ++i) {
        const PacketCategoryEntry *e = &PACKET_CATEGORY_ENTRIES[i];
        if (strcmp(e->bank, "GeneralPlant") || strcmp(e->category, "Diamond")) continue;
        for (int type = 1; type <= TD_PLANT_COUNT; ++type)
            if (!strcmp(e->name, pdef(type)->saveName)) seed_diamond[type] = 1;
    }
    seed_categories_ready = 1;
}
static int seed_is_diamond(int plant_type) {
    if (plant_type < 1 || plant_type > TD_PLANT_COUNT) return 0;
    if (!seed_categories_ready) seed_index_categories(); /* restored games too */
    return seed_diamond[plant_type];
}

/* ---- v198：市场僵尸「在场时使所有白卡价格增加 25，所有金/彩/星/紫卡
 * 价格增加 50，可叠加」。
 * 白卡 = 非金卡且非钻石卡（金/彩/星/紫在本移植里都带 gold 标记或钻石分类）。 */
static int battle_field_merchant_count(void) {
    int n = 0;
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        const Zombie *z = &g.zombies[i];
        if (!z->used || z->dying || z->hypno) continue;
        if (!strcmp(zdef(z)->name, "ZombieMerchant")) ++n;
    }
    return n;
}

/* v303：场上活着的全息卡牌投影数（每株给所有卡 -25）。
 * 抽成独立函数，因为「种卡时结算科技阳光降价池」也要按同一口径
 * 算出「投影降完之后这张卡还剩多少」才能扣池。 */
static int battle_cardless_count(void) {
    int n = 0;
    for (int r = 0; r < g.rows && r < MAX_ROWS; r++)
        for (int c = 0; c < COLS; c++)
            for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
                const Plant *p = &g.plants[r][c][sl];
                if (p->used && p->type >= 1 && p->type <= TD_PLANT_COUNT &&
                    !strcmp(pdef(p->type)->saveName, "PlantCardless")) n++;
            }
    return n;
}

static void battle_refresh_seed_costs(void) {
    int n = battle_cardless_count();
    int merchants = battle_field_merchant_count();
    for (int i = 1; i <= g.seed_count && i < (int)(sizeof(g.seeds)/sizeof(g.seeds[0])); i++) {
        Seed *sd = &g.seeds[i];
        /* v129：Heaven 的 PacketRule_gold.ignoreDynamicCostGrowth=true ——
         * 金卡不参与任何动态费用修正（本移植里即备用物资的折扣）。 */
        sd->cost = battle_map_ignores_cost_growth(g_level, sd->gold > 0)
            ? sd->base_cost
            : card_cost_after_discount(sd->base_cost, n,
                                       seed_is_diamond(sd->plant_type));
        /* v198 市场僵尸：白卡 +25 / 高级卡 +50，每只叠一层。 */
        if (merchants > 0) {
            int high = (sd->gold > 0) || seed_is_diamond(sd->plant_type);
            sd->cost += merchants * (high ? 50 : 25);
        }
        /* v303：科技阳光降价池。与全息卡牌投影线性叠加，下限 0。
         * 池只在这里「显示」，真正的消耗在 battle_tech_discount_spend()
         * —— 也就是卡真的种下去的那一刻。 */
        if (sd->cost > 0 && g.tech_discount > 0) {
            int cut = sd->cost - g.tech_discount;
            sd->cost = cut > 0 ? cut : 0;
        }
    }
}

/* v303：种下一张卡时结算科技阳光降价池。
 * 用户口径：25 的卡用掉 25 点科技阳光，池里剩 50 的话下一张仍然 -50。
 * 所以消耗量 = 「投影降完之后这张卡还剩多少」，即
 *     consumed = min(pool, max(0, base_cost - 投影降费))
 * 而不是这张卡的实际扣费（可能是 0）。投影降费按 battle_cardless_count()
 * 现算，与 battle_refresh_seed_costs() 的显示口径完全同源。 */
void battle_tech_discount_spend(const Seed *sd) {
    if (!sd || g.tech_discount <= 0) return;
    int after = card_cost_after_discount(sd->base_cost, battle_cardless_count(),
                                         seed_is_diamond(sd->plant_type));
    if (after <= 0) return;
    g.tech_discount -= after;
    if (g.tech_discount < 0) g.tech_discount = 0;
}

/* Replace the initial packet selection without resetting the prepared map. */
/* v129：种下一只友军僵尸（原作 Hypnoses 卡）。落点按格子中心换算成 world x，
 * hypno=1 让它加入植物阵营、向右清场（见 v87）。 */
static int spawn_ally_zombie(Game *w, int ztype, int row, int col) {
	if (!w || ztype < 0 || ztype >= TD_ZOMBIE_DEF_COUNT) return 0;
	float x = W2SX(GRID_X + ((float)col + 0.5f) * CELL_W);
	int slot = spawn_zombie(ztype, row, x);   /* v129：统一走角色规则钩子 */
	if (slot < 0 || slot >= ZOMBIE_COUNT) return 0;
	zombie_hypnotize(&w->zombies[slot]);
	s_groan_t[slot] = 0.0f;
	return 1;
}

/* v193 我是僵尸：同样走僵尸卡放置链路，但生成的是**普通僵尸**（向左吃
 * 关卡预置植物阵），不是 v129 翻阵营的友军单位。IZM 关里
 * battle_actions_spawn_ally 会被换挂到这个函数。 */
static int spawn_izm_zombie(Game *w, int ztype, int row, int col) {
	if (!w || ztype < 0 || ztype >= TD_ZOMBIE_DEF_COUNT) return 0;
	if (!izm_can_place(w, row, col)) return 0;
	float x = W2SX(GRID_X + ((float)col + 0.5f) * CELL_W);
	return spawn_zombie(ztype, row, x) >= 0;
}

/* v165：把开局卡组清空。砸罐子关（Vase_Level*）的 PacketBank.Value 为空，
 * 一张初始卡都不能有 —— 卡片全部来自砸开的植物罐。 */
void battle_clear_seeds(void) {
	memset(g.seeds, 0, sizeof(g.seeds));
	memset(s_seeds, 0, sizeof(s_seeds));
	g.seed_count = 0;
	g.selected = 0;
	g.card_focus = 0;
	s_seed_n = 0;
}

/* v194：断点续玩用的只读卡组编码。s_seeds[] 保存的是 PICK_* 原始值
 * （含模仿者 / 僵尸卡高位标记），Game 里的 g.seeds[] 已经是展开后的
 * Seed 结构、还原不回这个编码，所以存档必须单独取这一份。 */
const int *battle_seed_cards(int *count) {
	if (count) *count = s_seed_n;
	return s_seeds;
}

void battle_set_seeds(const int *seeds, int seed_count) {
	/* v193：IZM 关把僵尸卡生成换成「不翻阵营」的版本。这里按 g_level 判定
	 * 而不是 g.izm_mode —— battle_start 里本函数排在 izm_init_level 之前，
	 * 那时 izm_mode 还没置位。app.c 的 SCENE_BATTLE 若再次调用也仍然正确。 */
	battle_actions_spawn_ally =
		izm_is_mode(g_level ? g_level->name : NULL) ? spawn_izm_zombie
		                                           : spawn_ally_zombie;
    memset(g.seeds, 0, sizeof(g.seeds));
    g.seed_count = 0;
    g.selected = 0;
	s_seed_n = 0;
	if (seeds && seed_count > 0) {
		for (int i = 0; i < seed_count && s_seed_n < MAX_SEED_CARDS; i++) {
			int raw = seeds[i];
			int t = PICK_TYPE(raw);
			/* v236：没从戴夫商店买下模仿者，任何来源的模仿卡都不进战场卡组。
			 * 选卡界面已拦住主动选择，这里额外挡住卡组存档 / 断点续玩的旧卡。 */
			if (PICK_IS_IMITATER(raw) && !app_imitater_owned()) continue;
			if (PICK_IS_ZOMBIE(raw)) {
				if (t < 0 || t >= TD_ZOMBIE_DEF_COUNT) continue;
			} else if (t < 1 || t > TD_PLANT_COUNT) continue;
			s_seeds[s_seed_n++] = raw;   /* 保留模仿/僵尸标记，下面生成卡时再用 */
		}
	} else if (!g.conveyor_active && !rain_level_supported(rain_level_config(g_level ? g_level->name : NULL))) {
		for (int t = 1; t <= TD_PLANT_COUNT && s_seed_n < MAX_SEED_CARDS; t++)
			s_seeds[s_seed_n++] = t;
	}
	for (int i = 0; i < s_seed_n; i++) {
		int raw = s_seeds[i];
		int t = PICK_TYPE(raw);
		if (PICK_IS_ZOMBIE(raw)) {
			/* 费用/CD 与 tools/gen_challenge_level.py 的 card_tuning() 同口径：
			 * pck 没导出僵尸卡的 sunCost，按本体 hp 分档近似。 */
			Seed *sd = &g.seeds[i + 1];
			sd->plant_type = 1;              /* 占位：只用于卡框/槽位 */
			sd->zombie_type = t + 1;         /* 0 = 普通植物卡 */
			float hp = zdef_of(t)->hp;
			int cost = (int)(50.0f + hp / 20.0f);
			if (cost < 50) cost = 50;
			if (cost > 300) cost = 300;
			float cd = 5.0f + hp / 200.0f;
			if (cd < 5.0f) cd = 5.0f;
			if (cd > 30.0f) cd = 30.0f;
			sd->cost = sd->base_cost = cost;
			sd->cd_max = cd;
			sd->cd = 0.0f;
			continue;
		}
		g.seeds[i + 1].plant_type = t;
		/* v92 模仿卡：卡面/费用/CD 一律按被模仿的目标算，
		 * 让这张卡和本体各自独立冷却、独立花费。 */
		g.seeds[i + 1].imitater = PICK_IS_IMITATER(raw) ? 1 : 0;
		/* base_cost 是重算基准；battle_refresh_seed_costs() 每帧写 cost */
		g.seeds[i + 1].cost = g.seeds[i + 1].base_cost = pdef(t)->cost;
		g.seeds[i + 1].cd_max = pdef(t)->packetCooldown;
		/* 备用物资原始 startingCooldown=30，其他植物沿用现有规则。 */
		g.seeds[i + 1].cd = !strcmp(pdef(t)->saveName, "PlantBYWZ") ? 30.0f : 0.0f;
	}
	g.seed_count = s_seed_n;
}

/* 开局：清零世界、按关卡初值初始化阳光，并把种子卡（seeds）或默认全植物装入卡槽。
 * lv 为空直接返回（无关卡不可开始）。seed_count 超过卡槽容量 8 的部分被截断。 */
void battle_start(const TowerDefenseLevelConfig *lv, const int *seeds, int seed_count) {
    seed_index_categories();
    battle_lantern_reset_hits();
    plant_sprite_reset_instances();
    zombie_sprite_reset_history();
    battle_render_reset_history();
    memset(s_groan_t,0,sizeof(s_groan_t));memset(s_groan_generation,0,sizeof(s_groan_generation));
    achievements_battle_begin();
    s_pause_open=0;s_pause_focus=3;s_pause_age=0;
	/* v91：把「真正发射一发加农炮弹」的实现挂给动作层。放在最前面，
	 * 保证即使本次因无关卡提前返回，钩子也不会停在未注册状态。 */
	battle_actions_cannon_fire = battle_plants_cannon_fire;
	battle_actions_cannon_fire_px = battle_plants_cannon_fire_px;
	if (lv) g_level = lv;
	/* v166 生存模式：进生存关时复位多段式状态；普通关清掉残留的生存指针。 */
	if (battle_survival_active_for(g_level)) battle_survival_on_start();
	else battle_survival_reset();
	if (!g_level) return;
	/* Preserve the previous sequence across ordinary restarts, as before. */
	uint32_t rng_state = g.rng_state;
	unsigned plant_rng_state = g.plant_rng_state;
	/* v125：拾取计数跨局保持单调，否则 memset 归零会被 app 当成一次脉冲。 */
	int coin_pick_events = g.coin_pick_events;
	memset(&g, 0, sizeof(g));
	if (!strcmp(g_level->name, "MiniGames_Level3_1")) g.slot_mode = 1;
	else if (!strcmp(g_level->name, "MiniGames_Level3_2")) g.slot_mode = 2;
	wave_events_reset();   /* v132：清掉上一局的地图覆盖/传送门 latch */
	g.rng_state = rng_state;
	g.plant_rng_state = plant_rng_state;
	g.coin_pick_events = coin_pick_events;
	/* v275：每局复位草耙对齐 latch，别把上一局的待对齐状态带进新关。 */
	s_rake_align_pending = 0;
	/* v127 昼夜判定：原作 SleepComponentDefinition.daySleepValue。
	 * level->map 是数据表的原始值（td_levels_data.h 里 Map=FrontlawnNight /
	 * BackyardNight / Frontlawn / Roof ...），含 "Night" 的地图蘑菇不睡。
	 * 想完全关掉「白天蘑菇睡眠」，把这一行改成 g.is_day = 0 即可。 */
	/* v129：昼夜改由 battle_map 统一查表。Vampire 的 isNight=true 但地图名不含
	 * Night，靠 MapDef 补上；Heaven 的 preventsSleep=true 等价于不睡。
	 * 其余主线地图仍按原名里的 Night，既有行为不变。本标志唯一消费者
	 * 是 battle_plants.c 的「种下即睡」判定。 */
	g.is_day = (battle_map_is_night(g_level) || battle_map_prevents_sleep(g_level)) ? 0 : 1;
	g.map_lifesteal = battle_map_attack_dps_lifesteal(g_level);

	/* 按地图设定本关几何：行数 / 每格尺寸 / 起点。草地格式随关卡变化
	 * （前院 5 行 / 后院 6 行…），由 battle_map 模块统一提供，渲染/玩法只查表，不各自硬编码。
	 * 必须放在 memset 之后——否则 g.rows 会被清零。 */
	{
		g.rows        = battle_map_row_count(g_level);
		g.cols        = battle_map_col_count(g_level);  /* v161：按 .tres gridNum.x */
		CELL_W        = battle_map_cell_w(g_level);
		CELL_H        = battle_map_cell_h(g_level);
		GRID_Y        = battle_map_grid_y(g_level);
		GRID_X        = battle_map_grid_x(g_level);   /* 须早于下面两个依赖 GRID_X 的计算 */
		MOWER_WORLD_X = GRID_X - CELL_W * 0.5f + 10.0f;
		/* 起始机位贴到背景贴图左缘（bg_dx），吃满左侧余量。
		 * 旧公式把网格中心摆屏幕中央，背景图比网格靠左（前院 grid_x=248、
		 * bg_dx=0），左边会剩约 85.9 world ≈ 77.9 屏幕像素的贴图未显示，
		 * 战斗一开场镜头不是最左。贴左缘后前院正好左移这段距离。
		 * 选卡预览镜头是 scene_pick.c 里独立的 camera 变量，与此无关。
		 *
		 * ⚠ 宽背景贴图必须夹住镜头左界：宝藏岛 4 张 bg_treasure_*.png 宽 1600px
		 *   （bg_dx=-205），无脑贴左缘会让 CAM_X=-205，W2SX(wx)=(wx+205)*
		 *   WORLD_SCALE 把整张草坪右推约 186 屏幕像素 —— 网格右缘 990 world
		 *   变成 1083px > 960 屏宽，最右两列完全出框、点不到（观星 3/4 实测）。
		 *   夹到「草坪右缘 + 60 world 余量仍在屏内」：
		 *     view_w = SCREEN_W / WORLD_SCALE
		 *     CAM_X >= GRID_X + COLS*CELL_W + 60 - view_w
		 *   再封顶到 0：27 列 SuperBig 的 grid_right 远超一屏，不封顶会把镜头
		 *   推到 world 1100、左半场整体甩出屏。普通前院/屋顶/后院/Big 的
		 *   bg_dx=0 都落在允许区间内，行为不变。
		 */
		CAM_X         = battle_map_bg_offset_x(g_level);
		{
			float view_w = (float)SCREEN_W / WORLD_SCALE;
			float grid_right = GRID_X + (float)COLS * CELL_W;
			float cam_fit = grid_right + 60.0f - view_w;
			if (cam_fit > 0.0f) cam_fit = 0.0f;
			if (CAM_X < cam_fit) CAM_X = cam_fit;
		}
	}
	/* v204：迷雾状态（有无雾 / 首雾列 / 逐格形状种子）。必须放在上面的地图几何之后
	 * —— battle_fog_reset 的 max_offset 要用 CELL_W，而 CELL_W 是上面才按地图写好的。 */
	battle_fog_reset(&g, g_level);
	g.is_roof = battle_map_is_roof(g_level);
	/* v361（2026-12-14）：高度系统互斥护栏。屋顶(is_roof)与高台(map 前缀
	 * DaveHighland)不得同时成立，否则 terrain_surface_dy_* 只取屋顶分支、
	 * 挡弹却两套都跑。启动期检查一次即可，不进逐帧热路径。release 构建
	 * 不依赖 assert，故用 stderr 输出，保证测试/实机都能暴露。 */
	if (terrain_surface_system_conflict(&g))
		fprintf(stderr, "[v361] FATAL: roof and DaveHighland both active on this map!\n");
	/* 屋顶斜坡：逐列地面高度偏移（仅屋顶非零）。渲染/种植/弹道都读这张表。 */
	for (int c = 0; c < COLS; c++) g.roof_dy[c] = battle_map_ground_dy_col(g_level, c);
	g.sun = g_level->sunManager.begin;
	/* v386（用户）：宝藏岛 8-5（Level7_5，Sun 型传送带）开局多给 900 阳光
	 * （表值 500 -> 实际 1400）。Sun 传送带的卡要花阳光扣费，原数据起步太紧。 */
	if (g_level && g_level->name && !strcmp(g_level->name, "Level7_5"))
		g.sun += 900.0f;
	g.state = ST_PLAY;
	g.wave_idx = 0;          
	g.wave_timer = 0;        

	g.selected = 0;
	g.cursor_row = 2;
	g.cursor_col = 0;
	g.seed_count = 0;
    const ConveyorLevelConfig *conveyor_cfg=conveyor_level_config(g_level->name);
    if(conveyor_level_supported(conveyor_cfg))
        g.conveyor_active=conveyor_state_init(&g.conveyor,conveyor_cfg);
    battle_set_seeds(seeds, seed_count);
    /* 开局预置植物（原作 PreSpawn）：屋顶关 3 列花盆、裸地关花盆/向日葵、
     * 泳池关预置莲叶。必须在玩家操作之前，否则屋顶瓦片格一开始无法种植。
     * v362（用户 2026-12-03）：1-5 的三株豌豆向日葵是戴夫铲子教程的教具，
     * 只在教程真会播时落位 —— 判定条件与 battle_tutorial_begin() 的短路完全
     * 一致：「该关未通关」且「已持铲子」。重打已通关的 1-5 时教程不播，那三株
     * 也就不再白送。其它关卡的预置（屋顶花盆 / 泳池莲叶 / 霜冻开场毁灭菇）照旧。 */
    g.shovel_owned = app_shovel_unlocked();   /* v226：铲子 1-4 通关才有 */
    {
        int preplant_ok = 1;
        if (g_level->name && !strcmp(g_level->name, "Level1_5"))
            preplant_ok = !app_level_completed(g_level->name) && g.shovel_owned;
        if (preplant_ok)
            battle_actions_apply_preplants(&g, g_level->name);
    }
    if (battle_is_dave_frost_intro(g_level->name)) {
        snprintf(g.wave_tip,sizeof(g.wave_tip),"%s","夜深了！ 天气陷入严寒。");
        g.wave_tip_t = 4.0f;
    } else if (battle_night_fog_intro(g_level) == 2) {
        snprintf(g.wave_tip,sizeof(g.wave_tip),"%s","天越来越黑了。 坚持到天明。");
        g.wave_tip_t = 4.0f;
    }
	/* v224：第一章 1-5 的戴夫铲子教程（原作 CutScene 2403~2406 -> 拿起铲子 ->
	 * 把预置的那几株挖光 -> 2410 收尾）。必须排在预置之后：教程要数的就是
	 * 刚落位的三株 PlantSunflowerPea（td_preplant.h 的 Level1_5）。
	 * 该关已通关就不再播 —— 原作靠关卡进度，不另存标记。
	 * v362：g.shovel_owned 已提到预置之前赋值（1-5 预置判定要用），此处不再重复。 */
	battle_tutorial_begin(g_level->name, app_level_completed(g_level->name),
	                      g.shovel_owned);
	/* v190：开局就立着的符文石 / 宝箱（原作 EventInit / EventReady /
	 * EventStart 的 GravestoneCreateRandom）。必须排在预置之后：预置金箱
	 * 已占的格不能再铺障碍；spawn_grave_kind 自带同格判重。第七章宝藏岛
	 * 16 关此前这批障碍整批缺失，右侧第 5~9 列全是空地、能种植物。 */
	battle_world_apply_start_graves(&g, g_level, rnd);

	/* 破罐者：开局铺罐，对标原版 Challenge::ScaryPotterPopulate()。
	 * 原版每个罐用 TodPickFromWeightedGridArray 在排除列之外随机选格，
	 * 再从 SCARYPOT_SEED 罐里随机挑 2 个改成叶明牌罐；本移植用
	 * shuffle=1 对「格位 / 壳 / 内容」三列表独立洗牌，语义等价。
	 * 原版 9 关没有 PreSpawn，这里仍保留通用落位顺序。 */
	if (vase_is_mode(g_level->name)) {
		const VaseLevelData *vcfg = vase_level(g_level->name);
		if (vcfg) vase_init_level(&g, vcfg, rnd);
	}

	/* v277：屋顶清洁车是商店道具（RoofCleaner，300 金币，买一次永久）。原作
	 * 「没买就没有」——屋顶关僵尸走到最左即吃脑子；买了才每行给一辆兜底推车。 */
	int roof_cleaner_owned = app_shop_orig_owned_key("RoofCleaner") > 0;
    int pool_cleaner_owned = app_shop_orig_owned_key("PoolCleaner") > 0;
	for (int r = 0; r < ROWS; r++) {
		int mt = battle_map_mower_type(g_level, r);
		if (mt == MOWER_ROOF && !roof_cleaner_owned) mt = MOWER_NONE;
        if (mt == MOWER_POOL && !pool_cleaner_owned) mt = MOWER_LAND;
		g.mower_type[r] = mt;
		g.mower_alive[r] = (mt != MOWER_NONE && line_ok(g_level, r)) ? 1 : 0;
		g.mower_x[r] = W2SX(MOWER_WORLD_X);
	}
	/* v165 砸罐子：原作 40 关 MowerUse 全为 false（僵尸进房即失败、没有兜底
	 * 推车）。推车本来是 battle_map 按地图给的，这里按关卡数据压掉。 */
	if (vase_is_mode(g_level->name) && !vase_mower_use(g_level->name))
		for (int r = 0; r < ROWS; ++r) g.mower_alive[r] = 0;

	/* v167 锤僵尸：原作 EventInit 里有 SetGameMode=Hammer
	 * （MiniGames_Level14_1 的 json 可直接看到；L14_2/3 的 EventInit 为空，
	 * 靠 MODE_GROUPS_TAB0 第 11 组归属，所以统一按关卡名判定）。
	 * 锤子初始位置给场地中央，PSV 一进关就能看见它在哪、跟着手指走。 */
	g.hammer_mode = hammer_is_mode(g_level->name);
	if (g.hammer_mode) {
		hammer_aim(&g, 480.0f, 300.0f);
		/* 开局铺碑：这三关 Wave.Spawn 全空，僵尸只从墓碑里冒出来，
		 * 没有碑就没有出怪点。数据见 orig/td_hammer_levels.h。 */
		hammer_prepare(&g, g_level->name, rnd);
	}

	/* v193 我是僵尸：铺预置植物阵、装预设僵尸卡槽、按行放脑子、把初始
	 * 脑子写进 sun。必须排在 battle_set_seeds / apply_preplants 之后 ——
	 * 卡槽是本模式自己给的，不能被玩家的选卡结果覆盖。 */
	if (izm_is_mode(g_level->name)) {
		static const IzmEffects izm_effects = { battle_actions_preplant };
		izm_init_level(&g, g_level->name, &izm_effects);
	}
}

static int spawn_zombie_mode(int type, int row, float x, int frozen_arrival) {
    /* v279：水陆适配放在**唯一收口**这一层。波次、事件、墓碑、罐子、亡语、
     * 空投所有路径最后都会走这里，所以只要在这里改一次行号，
     * 「潜水/海豚/泳圈出现在草地」「冰车开进水池」就同时修掉了。
     * 判定与名单见 battle_zombies.c::battle_zombies_fit_row()。 */
    row = battle_zombies_fit_row(g_level, g.rows, zdef_of(type)->name, row);
    int slot = frozen_arrival ? battle_zombies_spawn_frozen(&g, rndf, type, row, x)
                              : battle_zombies_spawn(&g, rndf, type, row, x);
    /* v156b：返回 -1 = 池满（或 lifetime 初始化失败），两者都是
     * 这一波怪没进战场。以前完全静默，320 池够不够无法验证。 */
    if (slot < 0) ++s_spawn_drops;
    /* 槽位会被复用：新僵尸继承旧槽的 -1 就永远不叫了，必须重置。 */
    if (slot >= 0 && slot < ZOMBIE_COUNT) {
        s_groan_t[slot] = 0.0f;
        /* v275：草耙必然落在「第一只僵尸出现的必经之路」。
         * 这里是所有出怪路径的唯一收口（波次 / 事件 / 罐子 / 墓碑 /
         * 亡语 / 空投都走 spawn_zombie），第一只地面僵尸落地时把草耙
         * 校准到它那一行，并把列挪到它左侧，保证向左走必然踩到。
         * 只做一次；phase!=0（已触发）就不动。空中单位按既有判定
         * （battle_world_update_rake 跳过 z->air）不吃草耙，跳过等下一只。 */
        if(!frozen_arrival && s_rake_align_pending && g.rake.active && g.rake.phase==0) {
            const Zombie *rz=&g.zombies[slot];
            /* v278：水路僵尸不校准（草耙只摆陆路行），latch 保留等下一只
             * 陆路僵尸；一只陆路的都没有就一直等，草耙没被踩 -> 不消耗。 */
            if(!rz->air && !battle_map_row_is_water(g_level, rz->row)) {
                int row=rz->row;
                if(row>=0 && row<g.rows) {
                    int col=4;   /* 原版固定列：右缘外进场的僵尸必经 */
                    int sc=zombie_grid_col(rz->x);
                    if(sc>=0 && sc<=col)col=sc>0?sc-1:0;
                    if(col<0 || col>=COLS)col=4;
                    g.rake.row=row;
                    g.rake.col=col;
                }
                s_rake_align_pending=0;
            }
        }
        /* v129：特殊地图角色规则（Rules/*.tres）在生成时按名字落地。
         * battle_zombies_spawn 只有两处调用，都在本文件且都经过这里；
         * 槽位复用也必须重算，否则新怪继承上一只的倍率。 */
        Zombie *z = &g.zombies[slot];
        const char *nm = zdef_of(type)->name;
        z->time_scale   = battle_map_character_time_scale(g_level, nm);
        z->visual_scale = battle_map_character_visual_scale(g_level, nm);
        /* T22: spawn -> prepare -> draw happens in this order on Vita.
         * Queue the first body clip now; never decode on this callback. */
        zombie_sprite_prefetch_spawn(z->type, z->in_pool, z->dolphin, z->zvar);
        float hps = battle_map_character_hp_scale(g_level, nm);
        if (level_is_little_zombie(g_level)) {
            /* v166 原版 Zombie.cpp:807-811：小僵尸本体 /4、头盔 /4、
             * 盾 /4、气球 /4。工程池模型 hp = 本体 + 护甲，整体乘
             * LITTLE_ZOMBIE_HP_SCALE(0.25) 即可同时覆盖两条血条；
             * armor_hp 也要跟着缩，否则铁桶小僵尸会顶着满值护甲。 */
            z->hp      *= hps;
            z->max_hp  *= hps;
            z->armor_hp *= hps;
        } else if (hps != 1.0f) {
            /* Vampire 的 hitpointScale 只作用于本体血条，护甲是独立的
             * Armor 血条，保持 v129 既有口径不变。 */
            float extra = zdef_of(type)->hp * (hps - 1.0f);
            z->hp += extra;
            z->max_hp += extra;
        }
    }
    return slot;
}

static int spawn_zombie(int type, int row, float x) {
    return spawn_zombie_mode(type, row, x, 0);
}

static int spawn_zombie_frozen(int type, int row, float x) {
    return spawn_zombie_mode(type, row, x, 1);
}

/* v129：挑战关的空投友军（原作 BungiSpawnZombie.Value.hypnoses=true）。
 * hypno 兼阵营标记，见 v87：友军向右走、帮玩家清敌方僵尸。 */
static int spawn_zombie_ex(int type,int row,float x,int hypno) {
    int slot = spawn_zombie(type,row,x);
    if (slot >= 0 && slot < ZOMBIE_COUNT && hypno) zombie_hypnotize(&g.zombies[slot]);
    return slot;
}

/* v337：蹦极空投（原作 TowerDefenseZombieBungiSpawn）。
 * 载体是一只普通蹦极 —— 直接复用它的 Drop/Rise 两段动画，不新增任何
 * 素材；payload 才是真正参战的僵尸，两者用同一组下落常量、同一帧起步。
 * 载体故意绕过 spawn_zombie_mode：它不该改写草耙校准、地图角色倍率
 * 这类「第一只僵尸」一次性规则，也不该被当成真实威胁。 */
static int spawn_bungi_airdrop(int payload_type, int row, int col, int hypno) {
    if (row < 0 || row >= g.rows || col < 0 || col >= COLS) return -1;
    float x = cell_cx(col);
    /* 先放 payload：走唯一收口，水陆适配 / 关卡角色规则都按普通僵尸来。 */
    int slot = spawn_zombie_ex(payload_type, row, x, hypno);
    if (slot < 0 || slot >= ZOMBIE_COUNT) return -1;
    Zombie *p = &g.zombies[slot];
    p->airdrop = 1;
    p->drop_t = 0.0f;
    p->drop_z = BUNGI_TOP_Z - battle_bungi_carry_end_z(payload_type);
    if (p->drop_z < 0.0f) p->drop_z = 0.0f;
    p->x = x;
    p->eating = 0;
    p->attacking = 0;
    row = p->row;   /* fit_row 可能把水路专属僵尸挪到别的行 */
    int bungi_type = ztype_by_name("ZombieBungi");
    if (bungi_type < 0) return slot;   /* 没有载体就只剩「从天而降」，不致命 */
    int carrier = battle_zombies_spawn(&g, rndf, bungi_type, row, x);
    if (carrier >= 0 && carrier < ZOMBIE_COUNT) {
        Zombie *c = &g.zombies[carrier];
        c->bungi_carry = 1;
        c->bungi_payload_type = payload_type;
        c->bungi_row = row;
        c->bungi_col = col;
        c->row = row;
        c->x = x;
        c->bungi_z = BUNGI_TOP_Z;
        c->bungi_state = 0;
        c->bungi_t = 0.0f;
        c->anim = 0.0f;
    }
    return slot;
}

static const BattlePlantEffects plant_effects = {
    rnd, rndf, damage_zombie, damage_zombie_body, spawn_zombie, damage_zombie_ash,
    damage_zombie_body_aquatic, damage_zombie_aquatic
};

/* ---- v164 手动炮的落点附加效果 ----------------------------------------
 *
 * 原作的 7 个 <X>CobCannonExplode 场景脚本在 CreateExplode 之后各做各的事，
 * 逐条依据见 gameplay/plant_behavior.c 的 s_cannon_specs[]。落点行列由
 * 炮弹的 target_row + 物理 x 反推，跨行瞄准也能正确归格。
 */
static int zombie_type_of_name(const char *name) {
    const TowerDefenseZombieDef *d = td_zombie_find(name);
    if (!d) return 0;
    for (int i = 0; i < TD_ZOMBIE_DEF_COUNT; i++)
        if (zdef_of(i) == d) return i;
    return 0;
}

/* 落点窗口里是否还有敌方僵尸。原作 Potato/Pumpkin 炮用它区分
 * 「target 有效 -> 爆炸」和「target 无效 -> 改种植物」两条分支
 * （TowerDefenseProjectileEffectPotatoCobCannonExplode.cs:_Ready 的
 *  GodotObject.IsInstanceValid(target)）。 */
static int cannon_land_hit_any(int row, int aoe, float x) {
    int col = terrain_point_grid_col(row,x);   /* 炮弹本体坐标，不能带僵尸的 -24 锚点补偿 */
    for (int k = 0; k < ZOMBIE_COUNT; k++) {
        const Zombie *z = &g.zombies[k];
        if (!z->used || z->hypno || z->dying) continue;
        if (abs(z->row - row) > aoe) continue;
        /* v279：载具按包围盒的格列区间判（车头压进落点窗口即算命中）。 */
        if (!battle_zombie_in_grid_window(row, col, aoe, aoe, z)) continue;
        return 1;
    }
    return 0;
}

static void projectile_cannon_land(const Bullet *b) {
    if (!b) return;
    int row = b->target_row;
    int col = terrain_point_grid_col(row,b->x);

    if (b->cannon_land == PB_LAND_FREEZE_ALL) {
        /* IceCobCannonExplode：CreateExplode(1.5,1.5) 之后
         * TowerDefenseCharacter.CreateColdEffect(camp, gridPos)
         * —— 全场 Frozen 3s + Hurt 20，不是给单只挂减速。 */
        battle_plants_cold_all(&g, &plant_effects);
        return;
    }
    if (b->cannon_land == PB_LAND_CRATER) {
        /* DoomCobCannonExplosion：复用毁灭菇本体自爆的「蘑菇云 + 轰隆!」核爆
         * 演出（同一套 ImpactVisual kind=20 表现），落点弹坑由 explosion_visual
         * 对 kind>=20 统一补上（180 秒）。
         * 旧实现只播音效 + 留弹坑，缺了爆炸演出 —— 炮弹落地看不到蘑菇云和
         * 「轰隆!」字，表现不正确。现在和毁灭菇植物自爆完全一致。 */
        audio_sfx_play("ExplodeDoomShroom");
        PbExplode dummy = {0};   /* method=0 → 非火焰，explosion_visual 只画蘑菇云 */
        battle_plants_explode_visual(&g, &dummy, row, col, "PlantDoomShroom");
        return;
    }
    if (b->cannon_land == PB_LAND_SUN50) {
        /* PotatoCobCannonExplode：打到东西 -> SunCreate(50)；
         * 没打到东西 -> 落点能种就种 PlantSunMine，种不下才掉阳光。 */
        if (!cannon_land_hit_any(row, b->aoe, b->x)) {
            int sun_mine = pb_type_of_name("PlantSunMine");
            if (sun_mine && battle_actions_plant_forced(&g, sun_mine, row, col))
                return;
        }
        battle_world_spawn_sun(&g, b->x, b->target_y - S(24.0f), 50);
        return;
    }
    if (b->cannon_land == PB_LAND_PUMPKIN) {
        /* PumpkinCannonExplode：没打到东西就在落点补一个南瓜壳。 */
        if (!cannon_land_hit_any(row, b->aoe, b->x)) {
            int pumpkin = pb_type_of_name("PlantPumpkin");
            if (pumpkin) battle_actions_plant_forced(&g, pumpkin, row, col);
        }
        return;
    }
    if (b->cannon_land == PB_LAND_HYPNO_ZOMBIE) {
        /* GarCobCannonExplode：原作落点种一个 VaseZombie（花瓶僵尸），罐内
         * 按 60/20/13/5/2 的权重抽一只巨人并 overrideHypnoses=true。
         *
         * 移植取舍（用户 2026-12-04 定案）：「落地生成罐子、砸开再出内容」
         * 那套不做，落点直接生成一只**被魅惑的橄榄球僵尸**（ZombieFootball，
         * 200 血 + 1400 橄榄头盔、移速快）—— 等价于开罐后的最终结果。
         * 落点的 3000 伤害仍由 PbCannonSpec.dmg 的 Bomb(1.5,1.5) 结算，
         * 与本分支无关，这里只负责「出人」。 */
        int t = zombie_type_of_name("ZombieFootball");
        if (t) spawn_zombie_ex(t, row, b->x, 1);
    }
}

/* ---- 僵尸阵营弹：对植物的独立弹道与结算（v85）------------------------
 * 为什么单独一条通道：battle_projectiles.c 是「植物弹 -> zombies[]」的纯弹道
 * 模块，世界视图里没有 plants[]；把友军弹塞进去会按植物弹的索敌规则去打僵尸
 * （甚至打到发射者自己）。这里只处理 camp=BULLET_CAMP_ZOMBIE 的弹，命中后
 * 复用啃食致死的同一套钩子（护盾 / 亡语爆炸 / 死亡生成），表现与近战一致。
 *
 * 已知边界：寒冰弹的 BuffIceSpeedDown 是「减速」，而移植版 Plant 只有
 * freeze（冰车那种完全停摆）语义，这里不混用 —— 寒冰弹目前只走蓝色 splat
 * 命中特效 + 正常伤害，不额外冻结植物。
 * ------------------------------------------------------------------- */
/* 僵尸直线弹的「够得着」判据（v144，见用户 2026-11-08 反馈）。
 *
 * 原作 TowerDefenseProjectile.CanHitCharacter()：
 *   if (checkHeight && projectileHeight > tdChar.instance.height) return false;
 * 而 projectileHeight = fireCharacter.ProjectileLaunchBand
 *                  = min(2, (int)fireCharacter.instance.height)。
 * FireComponentDefinition.checkHeight 默认 true，普通射手（僵尸豌豆射手等）
 * 的发射高度带 = NORMAL(2)。于是 NORMAL 高度的豌豆会从 LOW(1)/GROUND(0)
 * 的矮植物头顶飞过 —— 花盆 / 小喷菇 / 地刺 / 睡莲 / 土豆雷 这类都打不到。
 *
 * 南瓜壳是例外：壳本身是 NORMAL/TALL，比豌豆高，宿主挂壳时仍会被命中
 * （护盾血量记在宿主上，见 zombie_hurt_plant，所以返回宿主即可）。
 * 注意这条只管**直线弹**；抛射弹走落点格窗口结算，不做高度过滤。 */
#define ZOMBIE_BULLET_HEIGHT_BAND PB_BULLET_BAND_NORMAL  /* = NORMAL(2) */

static int zombie_bullet_reaches_plant(const Plant *p) {
    if (p->shield && p->shield_hp > 0) return 1;   /* 壳够高，能挡下豌豆 */
    return pb_plant_height(p->type) >= ZOMBIE_BULLET_HEIGHT_BAND;
}

/* height_filter=0 时不做高度过滤（抛射弹落点 / AoE 用）。 */
static Plant *zombie_bullet_plant_in_cell(Game *w, int row, int col,
                                          int height_filter) {
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS) return NULL;
    /* 同格护盾（南瓜壳）的血量记在被保护的地面植物上，见 zombie_hurt_plant，
     * 所以优先取地面槽就自然走「先扣护盾」的分支。 */
    Plant *ground = &w->plants[row][col][TD_SLOT_GROUND];
    /* v301：精灵系（精灵小喷菇 / 精灵胆小菇）在敌人侧不可命中 —— 原作
     * SuppressZombieTargeting() 同时把 targetRegistrationComponent 的
     * canProjectileCheck 置 false，敌方子弹与弹片都不该打到它们。 */
    if (ground->used && !ground->floating && !pb_is_elf(ground->type) &&
        (!height_filter || zombie_bullet_reaches_plant(ground))) return ground;
    for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
        if (sl == TD_SLOT_GROUND || sl == TD_SLOT_AIR) continue;
        Plant *q = &w->plants[row][col][sl];
        if (q->used && !q->floating && !pb_is_elf(q->type) &&
            (!height_filter || zombie_bullet_reaches_plant(q))) return q;
    }
    return NULL;
}

static void zombie_bullet_hurt_plant(Game *w, Plant *p, float dmg) {
    /* 护盾归属、受伤被动、亡语、销毁全在 plant_apply_damage() 里，这里只
     * 声明「这是敌方子弹打植物」。
     * v112 修掉旧实现的语义偏差：以前子弹打到护盾就整击吞掉、不溢出，
     * 壳被打碎的那一发本体会白赚一次免伤；原作 _ShieldAbsorbDamage 是把
     * 剩余伤害继续传给本体的。 */
    plant_apply_damage(w, p, dmg, PLANT_HURT_BULLET, &plant_effects);
}

static void battle_zombie_bullets_update(Game *w, float dt) {
    BattleProjectileWorld pw = battle_projectile_world(w->bullets, w->zombies);
    battle_umbrella_reflect_tick(w, dt);
    for (int i = 0; i < BULLET_COUNT; ++i) {
        Bullet *b = &w->bullets[i];
        if (!b->used || b->camp != BULLET_CAMP_ZOMBIE) continue;

        if (b->boss_dave_missile) {
            b->boss_missile_t+=dt;
            b->x+=b->vx*dt;b->y+=b->vy*dt;b->vy+=b->boss_missile_gravity*dt;
            if(b->boss_missile_t>=1.2f){
                /* Missile targets are projected cell centres, not zombie feet. */
                int row=b->target_row,col=terrain_point_grid_col(row,b->target_x);
                Plant *umb=battle_umbrella_cover(w,row,col);
                int blocked=umb!=NULL;
                if(blocked)battle_umbrella_block_anim(umb);
                if(!blocked){
                    for(int r=row-1;r<=row+1;++r)for(int c=col-1;c<=col+1;++c){
                        if(r<0 || r>=ROWS || c<0 || c>=COLS)continue;
                        Plant *hits[TD_SLOT_COUNT];int count=plant_damage_targets_cell(w,r,c,hits);
                        for(int sl=0;sl<count;++sl){Plant *p=hits[sl];
                            if(p->used)plant_apply_damage(w,p,b->dmg,PLANT_HURT_BULLET,&plant_effects);}
                    }
                    audio_sfx_play("ExplodeCherrybomb");
                }
                b->used=0;
            }
            continue;
        }

        if (b->boss_edgar_fireball || b->boss_classic_ball) {
            /* Both sweep crossed cells. Classic rolls crush the cell;
             * Edgar II's shot keeps its separate 2000-HP blocking rule. */
            float old_x=b->x;
            if (b->boss_classic_ball) {
                float roll_before = fmaxf(0.0f, b->boss_classic_ball_t - BOSS_BALL_FORM_SEC);
                b->boss_classic_ball_t += dt;
                float roll_after = b->boss_classic_ball_t - BOSS_BALL_FORM_SEC;
                if (roll_after <= 0.0f) continue;
                b->x -= b->speed * (roll_after - roll_before);
                /* The rolling ball follows the ground; Edgar's flying shot does not. */
                b->y = terrain_shot_y_x(w, b->row, b->x);
                b->visual_rotation += boss_ball_roll_angle(old_x, b->x, b->hit_radius);
            } else {
                b->x -= b->speed * dt;
            }
            if (b->row>=0 && b->row<ROWS) {
                for (int col=COLS-1;col>=0;--col) {
                    uint32_t bit=1u<<(unsigned)col;
                    if (b->boss_fireball_hit_cells & bit) continue;
                    float x=terrain_cell_cx(b->row,col), reach=b->hit_radius+S(18.0f);
                    if (!boss_fireball_crosses(old_x,b->x,x,reach)) continue;
                    if (b->boss_classic_ball) {
                        b->boss_fireball_hit_cells |= bit;
                        Plant *hits[TD_SLOT_COUNT];
                        int count = plant_damage_targets_cell(w, b->row, col, hits);
                        for (int sl = 0; sl < count; ++sl) {
                            Plant *p = hits[sl];
                            /* Original drive-over leaves ground spikes standing. */
                            if (p->used && !pb_is_spike(p->type))
                                plant_destroy(w, p, PLANT_DIE_SMASH, &plant_effects);
                        }
                        if (!b->used) break;
                        continue;
                    }
                    Plant *p=zombie_bullet_plant_in_cell(w,b->row,col,0);
                    if (!p) continue;
                    b->boss_fireball_hit_cells|=bit;
                    int blocks=boss_fireball_blocks(p->hp,(float)p->shield_hp);
                    projectile_impact(b);
                    zombie_bullet_hurt_plant(w,p,b->dmg);
                    if (blocks) { b->used=0; break; }
                }
            }
            if (b->used && battle_projectile_outside_bounds(b,&pw.bounds)) b->used=0;
            continue;
        }

        /* v86：这条通道独立于 battle_projectiles_update，多路扩散要在这里推进。 */
        float old_x = b->x, old_y = b->y;
        battle_projectile_advance_spread(b, dt);

        /* 自转表现沿用植物弹口径：投手弹翻滚 5 rad/s、星类本体自转 2 rad/s。 */
        float spin = 0.0f;
        if (b->ptype > 0 && b->ptype < TD_PROJECTILE_COUNT) {
            const char *nm = TD_PROJECTILES[b->ptype].name;
            if (b->lob && (strstr(nm, "Melon") || !strcmp(nm, "Cabbage") ||
                           !strcmp(nm, "Kernal") || !strcmp(nm, "PumpkinKernal") ||
                           !strcmp(nm, "FriedKernel") || !strcmp(nm, "Popcorn") ||
                           !strcmp(nm, "Jala") || !strcmp(nm, "Magnet")))
                spin = 5.0f;
            else if (strstr(nm, "Star")) spin = 2.0f;
        }
        b->visual_rotation += dt * spin * (b->dir < 0 ? -1.0f : 1.0f);

        if(b->vehicle_projectile==4){
            const BattleZombieFireContext fire={.world=w,.plant_target=plant_is_zombie_target};
            float tx,ty;
            Plant *target=battle_zombie_cat_plant_target(&fire,b->x,b->y,NULL,&tx,&ty);
            if(!target){b->used=0;continue;}
            float dx=tx-b->x,dy=ty-b->y,dist=sqrtf(dx*dx+dy*dy),step=b->speed*dt;
            b->visual_rotation=atan2f(dy,dx);
            b->vx=cosf(b->visual_rotation)*b->speed;b->vy=sinf(b->visual_rotation)*b->speed;
            if(dist<=step+b->hit_radius){zombie_bullet_hurt_plant(w,target,b->dmg);b->used=0;}
            else {b->x+=b->vx*dt;b->y+=b->vy*dt;}
            continue;
        }
        int basketball_waited = b->vehicle_projectile == 1 && b->life > 0.0f;
        int landing = basketball_waited;
        if (!basketball_waited && b->lob) {
            b->vy += S(PROJECTILE_GRAVITY) * dt;
            b->x  += b->vx * dt;
            b->y  += b->vy * dt;
            landing = (b->vy > 0.0f && b->y >= b->target_y);
            /* A lob may leave the top of the screen and return. */
            if (!landing && (b->x<pw.bounds.left || b->x>pw.bounds.right)) {
                b->used = 0;
                continue;
            }
        } else if (!basketball_waited) {
            b->x += b->speed * (float)b->dir * dt;
            if (battle_projectile_ground_hit(w, b, old_x, old_y)) continue;
            if (battle_projectile_outside_bounds(b, &pw.bounds)) {
                b->used = 0;
                continue;
            }
        }

        /* Lobbed shots cannot hit the target cell while still in the air. */
        if(b->lob && !landing)continue;
        int row = b->lob ? b->target_row : b->row;
        if (!b->lob && b->spread) {
            /* v86：扩散途中按弹丸当前高度选最近的植物格行（原版按坐标
             * 判定，不认逻辑行）；扩散结束后回到 b->row。 */
            float best = 1e9f;
            for (int rr = 0; rr < ROWS; ++rr) {
                float dy = fabsf(terrain_shot_y_x(w,rr,b->x) - b->y);
                if (dy < best) { best = dy; row = rr; }
            }
        }
        int col = b->lob ? terrain_point_grid_col(row,b->target_x) : terrain_zombie_col(row,b->x);
        if (col < 0 || col >= COLS) {
            if (landing) b->used = 0;   /* 落地弹没收尾目标，直接消失 */
            continue;
        }
        float reach = b->hit_radius + S(18.0f);
        if (!landing && fabsf(b->x - terrain_cell_cx(row,col)) > reach) continue;
        /* 抛射弹按落点格结算，不做高度过滤；直线弹（豌豆等）按 NORMAL
         * 发射高度带过滤，矮植物打不到，弹丸继续往左飞。 */
        Plant *p = zombie_bullet_plant_in_cell(w, row, col, !b->lob);
        if (!landing && !p) continue;   /* 直线弹没碰到植物就继续往左飞 */

        if (b->lob && (b->vehicle_projectile != 1 || p)) {
            Plant *umb=battle_umbrella_cover(w,row,col);
            if (umb) {
                if (b->vehicle_projectile == 1) {
                    if (umb->umbrella_reflect_t >= 0.0f) {
                        if (umb->umbrella_reflect_t == 0.0f) {
                            umb->umbrella_reflect_t = 0.05f;
                            battle_umbrella_block_anim(umb);
                        }
                        b->y = b->target_y;
                        b->life = 1.0f; /* Recheck the target and umbrella next tick. */
                        continue;
                    }
                } else {
                    battle_umbrella_block_anim(umb);
                }
                b->used = 0;
                audio_sfx_play("ProjectileHit");
                continue;
            }
        }
        projectile_impact(b);
        if(b->vehicle_projectile==3){
            /* Ice bomb hits the whole landing area, even if its locked target died. */
            for(int r=row-1;r<=row+1;r++)for(int c=col-1;c<=col+1;c++){
                if(r<0 || r>=ROWS || c<0 || c>=COLS)continue;
                for(int sl=0;sl<TD_SLOT_COUNT;sl++){Plant *q=&w->plants[r][c][sl];
                    if(!q->used || q->floating || sl==TD_SLOT_AIR)continue;
                    zombie_bullet_hurt_plant(w,q,b->dmg);
                    if(q->used && !plant_cold_guard_active(q)){if(q->freeze<3.0f)q->freeze=3.0f;if(q->attack_slow_t<15.0f)q->attack_slow_t=15.0f;}
                }
            }
        }else if (p) {
            zombie_bullet_hurt_plant(w, p, b->dmg);
            if (b->aoe > 0) {
                /* Melon / WinterMelon 落点 25% 格窗溅射，与植物侧同口径。 */
                for (int dr = -1; dr <= 1; ++dr)
                    for (int dc = -1; dc <= 1; ++dc) {
                        if (!dr && !dc) continue;
                        Plant *q = zombie_bullet_plant_in_cell(w, row + dr, col + dc, 0);
                        if (q && q != p)
                            zombie_bullet_hurt_plant(w, q, b->dmg * 0.25f);
                    }
            }
        }
        b->used = 0;
    }
}

/* v96：入场呻吟。见文件上方的状态说明。
 * 放在僵尸更新之前跑：本帧刚 spawn 的僵尸 x 还在屏幕外，天然不会立刻叫。 */
static void zombie_groan_update(float dt) {
    for (int i = 0; i < ZOMBIE_COUNT; ++i) {
        Zombie *z = &g.zombies[i];
        if (!z->used) { s_groan_t[i] = 0.0f;s_groan_generation[i]=0; continue; }
        if(s_groan_generation[i]!=z->generation){s_groan_generation[i]=z->generation;s_groan_t[i]=0.0f;}
        if (s_groan_t[i] < 0.0f) continue;          /* 这一生已经叫过 */
        if (s_groan_t[i] == 0.0f) {
            if (W2SX(z->x) < GROAN_ENTRY_SX) s_groan_t[i] = rndf(0.5f, 3.0f);
            continue;
        }
        s_groan_t[i] -= dt;
        if (s_groan_t[i] <= 0.0f) {
            s_groan_t[i] = -1.0f;
            audio_sfx_play_pick("ZombieMordenGroans", 6);
        }
    }
}

static void battle_tick(float dt) {
	/* Victory keeps the lawn alive: plants, projectiles, pickups and mower
	 * animations continue after the last zombie dies.  Only wave/zombie
	 * simulation is stopped once ST_WIN is entered. */
	if (g.state != ST_PLAY && g.state != ST_WIN) return;
	int was_playing = g.state == ST_PLAY;
	if (was_playing && g.slot_mode) {
		if (g.slot_message_timer > 0) g.slot_message_timer -= dt;
		if (g.slot_spinning && (g.slot_timer -= dt) <= 0) {
			int item, count = slot_match(g.slot_reel, &item);
			g.slot_spinning = 0; g.slot_message = count ? count : -1;
			g.slot_message_timer = 1.6f;
			int drops = count;
			if (count && item == 4) drops = count == 3 ? 20 : 4;
			if (count == 3 && item == 5) drops = 5;
			float spacing = drops > 5 ? 12.0f : 46.0f;
			for (int i = 0; i < drops; ++i) {
				float x = 480.0f + (i - (drops - 1) * 0.5f) * spacing;
				if (item < 4) {
					const char *name = SLOT_PLANTS[g.slot_mode - 1][item];
					for (int j = 0; j < TD_PLANT_COUNT; ++j)
						if (!strcmp(TD_PLANTS[j].saveName, name)) {
							battle_world_spawn_packet(&g, j + 1, x, 200.0f, 18.0f); break;
						}
				} else if (item == 4) battle_world_spawn_sun(&g, x, 200.0f, 25);
				else battle_world_spawn_coin(&g, x, 200.0f, COIN_KIND_DIAMOND, COIN_VALUE_DIAMOND);
			}
		}
	}
	g.t += dt;
    if (was_playing) battle_world_update_conveyor(&g,dt,rnd);

	/* v133：胜利后不再刷新天空阳光。battle_world_update_sky 里还有同一道
	 * 门禁兜底；这里连 sky_timer 一起停，避免结算期间把周期攒过去。 */
	if (was_playing) battle_world_update_sky(&g, g_level, dt, &g.sky_timer, rndf);

	battle_world_update_cooldowns(&g, dt);
	/* v76：传送带可能刚追加/改过卡片，卡费修正在它之后重算 */
	battle_refresh_seed_costs();

    /* v181：护甲精灵（磁力吸附 / 打爆掉落）推进 */
    battle_world_update_armor_fly(&g, dt);
    static const BattleWaveEffects wave_effects = {rnd, ztype_from_name, spawn_zombie, spawn_zombie_ex, spawn_zombie_frozen, spawn_bungi_airdrop};
    if (was_playing) battle_wave_update(&g, g_level, dt, &wave_effects);
    /* 3-10 最后一波发出时天亮；昼夜图使用同一套地图几何。 */
    if (was_playing && g_level && g_level->name && !strcmp(g_level->name,"Dave3_10") &&
        !g.is_day && level_wave_manager(g_level) &&
        g.wave_idx >= level_wave_manager(g_level)->waveCount) {
        battle_map_set_runtime_map("DaveHighlandDay");
        g.is_day = 1;
    }
    /* v84/v160：墓碑「从地里钻出来」的动画推进（rise 0→1 / 0.6s）。
     * 放在波次更新之后：同帧新长出来的墓碑当帧就开始升起。
     * 此前 battle_world_tick_graves() 只有定义、没有调用点，rise 恒为 0，
     * grave_art_draw 永远走 rise<1 分支，石碑只露一垄土、本体看不见。 */
    battle_world_tick_graves(&g, dt);
    /* v165 砸罐子：锤子挥完就把罐子砸开、内容落地。
     * 排在植物更新之前，砸出来的僵尸/卡片当帧就能被后续系统看到。 */
    if (was_playing && g.vase_count > 0) {
        static const VaseEffects vase_effects = { spawn_zombie };
        vase_tick(&g, dt, &vase_effects);
    }
    /* v167 锤僵尸：推进挥锤进度，到动画中段结算一次命中。
     * 放在僵尸更新之前，被打死的当帧就让后面所有系统看到 used/dying 变化。 */
    if (was_playing && g.hammer_mode) hammer_tick(&g, dt, &hammer_effects);
    /* v193 我是僵尸：统计本帧被吃掉的植物并入账脑子、递减判负宽限。
     * 放在植物更新之前，与 vase_tick / hammer_tick 同一批次。 */
    if (was_playing && g.izm_mode) izm_tick(&g, dt);
    /* v132：符文风暴/提示/传送门/三人组的持续结算，放在植物更新之前。 */
    if (was_playing) wave_events_tick(&g, g_level, dt, &wave_effects, &plant_effects);

    battle_richwood_retry(&g, dt);
    unsigned long long plants_profile=sprite_profile_begin(SDS_PHASE_UPDATE_PLANTS);
	battle_plants_update(&g, dt, &plant_effects);
    sprite_profile_end(SDS_PHASE_UPDATE_PLANTS,plants_profile);
	/* v204：迷雾推进放在植物之后 —— 原版 Board::UpdateGame 也是先
	 * UpdateGameObjects（植物动作）再 UpdateFog，这样「这一帧刚种下的
	 * 路灯花」当帧就开始清雾，玩家看不到延迟一帧的空洞。 */
	battle_fog_update(&g, dt);

	zombie_groan_update(dt);

    static const BattleZombieEffects zombie_effects = {&plant_effects, zombie_start_death, zombie_land};
    unsigned long long zombies_profile=sprite_profile_begin(SDS_PHASE_UPDATE_ZOMBIES);
    int zombies_stop=was_playing && battle_zombies_update(&g, g_level, dt, &zombie_effects);
    sprite_profile_end(SDS_PHASE_UPDATE_ZOMBIES,zombies_profile);
    if(zombies_stop)return;
    /* v85：植物僵尸刚吐出的弹同帧就飞一帧，与植物侧「先开火、后弹道」一致。
     * 排在 battle_projectiles_update 之前；后者会跳过 camp=ZOMBIE 的弹。 */
    battle_zombie_bullets_update(&g, dt);
	battle_world_update_rake(&g,dt,damage_zombie);

	battle_world_update_mowers(&g, dt);

    for (int i = 0; i < IMPACT_POOL_MAX; ++i) if (g.impacts[i].kind) {
        g.impacts[i].age += dt;
        /* life > 0 = 自定义时长（大喷菇喷射等持续特效）；
         * 0 = 沿用全局 IMPACT_LIFETIME_SEC，与渲染侧的归一化口径一致。 */
        float life = g.impacts[i].life > 0.0f ? g.impacts[i].life : IMPACT_LIFETIME_SEC;
        if (g.impacts[i].age >= life) g.impacts[i].kind = 0;
    }
    battle_world_tick_craters(&g, dt);  /* v163：弹坑 180 秒淡化消失 */
    battle_world_ice_tick(&g, dt);      /* v197：冰道 90 秒后整行消失 */
    battle_world_update_spikerinds(&g, dt, damage_zombie); /* v198：落点残留物 */
    /* v191：寒冰菇类植物的全屏冰蓝闪烁计时（渲染层只读，逻辑层无副作用）。 */
    if (g.cold_flash_t > 0.0f) {
        g.cold_flash_t -= dt;
        if (g.cold_flash_t < 0.0f) g.cold_flash_t = 0.0f;
    }
    /* v209：「深寒!!」屏幕拟声字计时（渲染层只读，逻辑层无副作用）。 */
    if (g.deep_cold_txt_t > 0.0f) {
        g.deep_cold_txt_t -= dt;
        if (g.deep_cold_txt_t < 0.0f) g.deep_cold_txt_t = 0.0f;
    }
    /* v88：巨人砸扁残影（原版 Plant::Squish 的 mDisappearCountdown）。
     * h 同时是池位占用标记，到点清零即可，battle_start 的 memset 已初始化。 */
    for (int i = 0; i < SQUASH_POOL_MAX; ++i) if (g.squashes[i].h > 0.0f) {
        g.squashes[i].age += dt;
        if (g.squashes[i].age >= SQUASH_LIFE_SEC) g.squashes[i].h = 0.0f;
    }
    battle_gloom_update(&g, dt, gloom_damage);
	/* 点火：火焰南瓜壳 / 火炬坚果 / 冰炬高坚果 / 冰焰南瓜壳 会把落在自己格子里
	 * 的直线弹替换成火豌豆 / 冰焰豌豆。必须排在「植物开火」之后，否则同帧新
	 * 生成的那一发会先以普通豌豆飞一帧；也必须排在「弹丸更新」之前，这样玩家
	 * 看到的是"从嘴里出来就是火豌豆"。 */
    BattleProjectileSlots active_shots;
    battle_projectile_change_collect(&g, &active_shots);
	/* v310 宝藏树桩：排在点火之后 —— 先让火炬把豌豆变成火豌豆，树桩收下的
	 * 才是玩家看到的那一发（fire/frozen 等标记随快照一起存进宝箱弹）。
	 * 也必须排在弹丸更新之前，这样「吞下 / 满 6 发换弹」都发生在同一帧。 */
    battle_richwood_update(&g, dt, &active_shots);
    static const BattleProjectileEffects projectile_effects = {
        bullet_hit, damage_zombie, damage_zombie_body, projectile_impact, gloom_spawn,
        damage_zombie_ash, projectile_pea_bomb, projectile_cannon_land,
        plain_pea_impact, plain_pea_single_hit
    };
    BattleProjectileWorld projectile_world = battle_projectile_world(g.bullets, g.zombies);
    projectile_world.zombie_sequence = &g.zombie_sequence;
    projectile_world.graves=g.graves;
    projectile_world.map = &g;
    unsigned long long projectiles_profile=sprite_profile_begin(SDS_PHASE_UPDATE_PROJECTILES);
    battle_projectiles_update(projectile_world, dt, &projectile_effects);
    sprite_profile_end(SDS_PHASE_UPDATE_PROJECTILES,projectiles_profile);
    battle_rebound_scan();
    battle_gloom_update(&g, 0.0f, gloom_damage);

    battle_world_update_rain(&g, g_level, dt, rnd, rndf);
	battle_world_update_pickups(&g, dt);

    if (was_playing) battle_world_update_result(&g, g_level);
    if(was_playing)achievements_battle_tick(&g,g_level);
    if (was_playing && g.state == ST_WIN) {
        unsigned mask=0;
        for(int r=0;r<g.rows && r<MAX_ROWS;r++)if(g.mower_alive[r]&&!g.mower_running[r])mask|=1u<<r;
        float x=g.last_zombie_x,y=g.last_zombie_y;
        if(x<80 || x>880)x=600;
        if(y<90 || y>450)y=280;
        if (g.slot_mode) battle_world_spawn_sun(&g, x, y - 36.0f, 3000);
        /* v226："@" 开头的是道具奖励（1-4 铲子 / 1-14 便条），只有奖励页会画；
         * 战斗内结算画不出卡面，按「没有植物奖励」处理，落回钱袋精灵。
         * v201 例外：@PAPERn 是杂交版实验记录纸条，场上必须掉那张
         * ZombieNoteSmall（VICTORY_NOTE），并完全复用通关奖励掉落物的
         * 闪烁 / 箭头 / 点击后位移放大 / 白屏动画，不能再落回钱袋。 */
        const char *win_reward=app_level_reward_plant(g_level->name);
        if(win_reward && win_reward[0]=='@' && strncmp(win_reward,"@PAPER",6) && strcmp(win_reward,"@CARKEY") && strcmp(win_reward,"@SILVER_SUNFLOWER"))win_reward=NULL;
        victory_start(&g.victory,mask,g.rows,win_reward,x,y);
        /* v391：白屏排查打点 —— ST_WIN 进入时刻（奖励种类 / 关卡名）。 */
        { extern void pvz_log_flow(const char *fmt,...);
          pvz_log_flow("st_win level=%s reward=%s kind=%d",g_level->name,
                       win_reward?win_reward:"(none)",g.victory.kind); }
        /* v286：这一关发了好几张卡时，掉落的那张背后要露出其余的卡边。 */
        {
            const char *rw[APP_MAX_AWARD_PLANTS];
            int rwn=app_level_reward_plants(g_level->name,rw,APP_MAX_AWARD_PLANTS);
            if(rwn>1)victory_set_extra(&g.victory,rw,rwn);
        }
        g.end_timer=0.0f;
        /* 阳光沿用收尾逻辑，散落的钱币和道具保留供前屏点取。 */
        battle_world_collect_end_pickups(&g);
    }
}

void battle_draw_entry(float camera_offset, int preview_zombies, float preview_time) {
    if (g_level) battle_render_entry(&g, g_level, camera_offset, preview_zombies, preview_time);
}

/* 每帧绘制：把当前世界交给渲染层。 */
#include "scene.h"
void battle_draw(void) {
	battle_render_draw(&g, g_level);
    if(g.state==ST_PLAY && !s_pause_open) lawn_menu_button_draw(g.conveyor_active);
    if(s_pause_open)battle_pause_menu_draw(s_pause_focus,s_pause_age,s_pause_labels);
}

/* v124：杂交版 TowerDefenseZombieWon.LevelFail() 的音频时间轴。
 *   t=0   AudioStopAll() + AudioPlay("ZombieWon", MUSIC)
 *   t=2.0 AudioPlay("CrazyDaveScream", MUSIC) + ShakeSprite()
 * 视觉演出（黑幕渐暗 / 脑子图放大 / 抖动 / 「游戏结束」）在 battle_render.c
 * 里走同一条 Game.end_timer 与同一组 LOSE_* 常量，两边不会各跑一条时间线。
 * AudioResource.json 里 CrazyDaveScream 是 AudioStreamRandomizer，实际播
 * CrazyDaveScream1 / 2 两个短音之一 —— 用 play_names 轮播，不污染全局 RNG。 */
static void battle_lose_audio_tick(void) {
	static const char *const screams[] = {
		LOSE_AUDIO_SFX_SCREAM1, LOSE_AUDIO_SFX_SCREAM2
	};
	int ev = battle_lose_audio_event(&g.lose_audio, g.state == ST_LOSE,
	                                 g.end_timer, LOSE_SCREAM_AT);
	if (ev == LOSE_AUDIO_EV_START || ev == LOSE_AUDIO_EV_START_SCREAM) {
		/* AudioStopAll()：清掉所有在响的音效与排队命令，BGM 立即硬切，
		 * 让 ZombieWon 独占音轨（audio_bgm_stop() 的 360ms 淡出会糊住音头）。 */
		audio_sfx_stop_all();
		audio_bgm_stop_now();
		audio_sfx_play(LOSE_AUDIO_SFX_WON);
	}
	if (ev == LOSE_AUDIO_EV_SCREAM || ev == LOSE_AUDIO_EV_START_SCREAM)
		audio_sfx_play_names(screams, 2);
}

/* 每帧推进：先采样输入（可能触发重开/暂停），再在 BATTLE_INPUT_TICK 时跑一整帧
 * 战斗模拟 battle_tick。返回 BATTLE_RUNNING / 胜负态给上层场景机。 */
int battle_update(float dt) {
    int pause_tap = !s_pause_open && inp.tap &&
        lawn_menu_button_hit(inp.tap_x, inp.tap_y, g.conveyor_active);
    if (g.state == ST_PLAY && ((inp.pressed & SCE_CTRL_START) || pause_tap)) {
        s_pause_open=!s_pause_open;s_pause_focus=3;s_pause_age=0;
        audio_sfx_play("ButtonPress");return BATTLE_RUNNING;
    }
    if(s_pause_open) {
        s_pause_age+=dt;
        int chosen=battle_pause_menu_choice(&s_pause_focus,s_pause_labels);
        if(chosen>=0) {
            audio_sfx_play_carry("ButtonPress");
            if(chosen==0){s_pause_open=0;return BATTLE_SELECT_LEVEL;}
            if(chosen==2){s_pause_open=0;return BATTLE_MAIN_MENU;}
            if(chosen==1) {
                /* v274：「重新开始」不再就地重置战斗，而是回到选卡界面。
                 * app_goto(SCENE_PICK) 内部会 battle_start() + pick_enter()
                 * 清掉已选卡，玩家可重新选（按 X 能一键复选上次卡组）。 */
                s_pause_open=0;
                return BATTLE_PICK_CARDS;
            }
            s_pause_open=0;
        }
        return BATTLE_RUNNING;
    }
    static const BattleInputButtons buttons={
        SCE_CTRL_START,SCE_CTRL_SQUARE,SCE_CTRL_UP,SCE_CTRL_DOWN,
        SCE_CTRL_LEFT,SCE_CTRL_RIGHT,SCE_CTRL_LTRIGGER,SCE_CTRL_RTRIGGER,
        SCE_CTRL_CROSS,SCE_CTRL_CIRCLE
    };
    static const BattleInputServices services={&buttons,input_repeat,
        {cheat_sun_free,cheat_no_cd,cheat_hp_multiplier}};
    BattleInputFrame frame={
        .pressed=inp.pressed,
        .collect_sun=g.state==ST_PLAY &&
            (inp.shake || inp.rear_tap || (inp.pressed & SCE_CTRL_TRIANGLE)),
        .held=inp.held,
        .tap=inp.tap,.tap_x=inp.tap_x,.tap_y=inp.tap_y,
        .holding=inp.touch_down,.hold_x=inp.touch_x,.hold_y=inp.touch_y,
        .released=inp.tap_released,.rel_x=inp.rel_x,.rel_y=inp.rel_y,
        .pointer_x=inp.pointer_x,.pointer_y=inp.pointer_y,
        .pointer_valid=inp.pointer_valid
    };
    if (g.state == ST_PLAY && g.slot_mode &&
        ((frame.tap && frame.tap_x >= SLOT_X && frame.tap_x < SLOT_X + SLOT_W &&
          frame.tap_y >= SLOT_Y && frame.tap_y < SLOT_Y + SLOT_H))) {
        if (frame.tap && frame.tap_x >= SLOT_X && frame.tap_x < SLOT_X + SLOT_W &&
            frame.tap_y >= SLOT_Y && frame.tap_y < SLOT_Y + SLOT_H) frame.tap = 0;
        if (!g.slot_spinning && g.sun >= SLOT_COST) {
            g.sun -= SLOT_COST;
            int pea_count = 0;
            for (int r = 0; r < ROWS; ++r)
                for (int c = 0; c < COLS; ++c)
                    for (int k = 0; k < TD_SLOT_COUNT; ++k) {
                        const Plant *plant = &g.plants[r][c][k];
                        if (plant->used && !strcmp(pdef(plant->type)->saveName, "PlantPeaShooterSingle"))
                            ++pea_count;
                    }
            g.slot_reel[0] = slot_choose(rnd(), pea_count, -1, -1);
            g.slot_reel[1] = slot_choose(rnd(), pea_count, -1, -1);
            g.slot_reel[2] = slot_choose(rnd(), pea_count, g.slot_reel[0], g.slot_reel[1]);
            g.slot_spinning = 1; g.slot_timer = SLOT_DURATION;
            g.slot_message = 0; g.slot_message_timer = 0;
            audio_sfx_play("SlotMachine");
        } else if (!g.slot_spinning) {
            g.slot_message = -2; g.slot_message_timer = 1.0f;
            audio_sfx_play("ShovelDeny");
        }
    }
    if (g.state==ST_WIN) {
        unsigned launched=0;
        int credit=victory_update(&g.victory,g.end_timer+dt,g.rows,&launched);
        /* v228：钱袋那 50 元等 5 枚金币全部飞回袋口才入账（victory_collect
         * 点击时不再当场加），钱袋 HUD 的数字因此和「币进袋」同一帧跳变。
         * 1.75s 就入账，离 VICTORY_DURATION=6s 的收尾还远，不会漏。 */
        credit+=victory_bag_credit(&g.victory,g.end_timer+dt);
        for(int r=0;r<g.rows && r<MAX_ROWS;r++)if(launched&(1u<<r)){g.mower_alive[r]=0;audio_sfx_play("CoinPick");}
        if(credit>0){g.coin_balance+=credit;g.coin_credit+=credit;}
    }
    int was_defeated=g.state==ST_LOSE;
    int was_collected=g.state==ST_WIN && g.victory.collected;
    if(g.state==ST_PLAY)battle_tutorial_advance_clock(dt);
    int result=battle_input_update(&g,g_level,dt,&frame,&s_hp_mult,&services);
    /* v224：教程完成判定（挖光 / 被僵尸啃光都算）。只读 plants[]，不改玩法。 */
    battle_tutorial_tick(&g);
    if(g.state==ST_WIN && !was_collected && g.victory.collected) audio_bgm_play("Win",0);
    if (result==BATTLE_INPUT_RESTART) {
        int64_t coins=g.coin_balance, credit=g.coin_credit;
        uint32_t features=g.shop_features;
        battle_start(g_level,s_seeds,s_seed_n);
        g.coin_balance=coins;g.coin_credit=credit;
        g.shop_features=features;
        if (was_defeated) audio_bgm_play(audio_bgm_track_for_level(g_level->bgm), 1);
        return BATTLE_RESTARTED;
    }
    if (result==BATTLE_INPUT_TICK && !battle_tutorial_blocks_world()) {
        battle_tick(dt);
    } else if (g.state == ST_WIN) {
        /* battle_input_update handles the reward click while ST_WIN is active and
         * returns BATTLE_RUNNING.  Keep advancing the lawn for that same frame so
         * plant idle/attack animations and existing entities do not freeze. */
        battle_tick(dt);
    }
    /* v124：必须在 battle_tick 之后 —— ST_LOSE 是僵尸进房子时由战斗模拟设置的，
     * 本帧就要把 AudioStopAll + ZombieWon 发出去，否则会漏掉演出的第一帧。
     * 重开分支已在上面 return，不会让上一局的失败音跟着新一局响。 */
    battle_lose_audio_tick();
    if (g.state == ST_LOSE) {
        if (!was_defeated) battle_world_collect_end_pickups(&g);
        battle_world_update_pickups(&g, dt);
    }
    if (result==BATTLE_INPUT_TICK) return BATTLE_RUNNING;
    return result;
}

