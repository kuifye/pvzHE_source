#include "battle_achievements.h"
#include <math.h>
#include <string.h>
#include "battle_world.h"
#include "battle_wave_spawn_rules.h"
#include "battle_map.h"      /* v129：battle_map_sun_fall */
#include "battle_geometry.h"
#include "battle_render.h"   /* v115 传送带边界 / 步长为绘制与命中共用 */
#include "rain_rules.h"
#include "shop_rules.h"
#include "orig/td_gravestone.h"   /* 占格障碍总表（16 条，脚本生成） */
#include "orig/td_grave_events.h" /* 波次墓碑生成事件（250 条，脚本生成） */
#include "orig/td_start_graves.h" /* v190：开局（EventInit/Ready/Start）符文石 / 宝箱（28 条，脚本生成） */
#include "orig/td_grave_zombie_events.h" /* v83：从墓碑冒僵尸（65 条，脚本生成） */
#include "rendering/grave_art_cells.h" /* v85：障碍图集格号（脚本生成） */
#include "coin_hud.h"            /* v118：拾取飞行终点 (554,524) 与飞行速率 */
#include "audio_sfx.h"           /* v122：掉币 CoinFall / 拾取 CoinPick·Diamond */
#include "plant_behavior.h"      /* v124：pb_is_bowling() 判定保龄球品种 */
#include "gameplay/challenge_wave.h"  /* v129：魅惑僵尸卡配置 */
#include "gameplay/lookstar_rules.h"  /* v159：观星拼图胜利判定 */
#include "battle_vase.h"              /* v165：砸罐子胜利判定 */
#include "battle_izm.h"               /* v193：我是僵尸的吃脑子判胜 / 资源耗尽判负 */
#include "orig/td_zombie.h"           /* v129：TD_ZOMBIE_DEFS / td_zombie_find */
#include "battle_common.h"            /* v198：zdef() 判车辆 / 巨型僵尸 */
#include "battle_level_override.h"  /* v212：胜利判定读波表走统一入口（轻量头，不拉 565KB 生存表） */
#include <stdlib.h>              /* v305：rand() 抽替换蘑菇 */
#include "battle_plant_life.h"   /* v305：爆发自毁走 plant_destroy 统一入口 */

/* v166 生存无尽档：胜利判定豁免。这里用前向声明而不是 include battle_wave.h ——
 * 后者会拉入 td_survival_levels.h（565KB / 60 关静态数据表），把整份表再实例化
 * 一份到本编译单元，徒增 .rodata 与 -Wunused-const-variable 警告。 */
int battle_survival_active_for(const TowerDefenseLevelConfig *lv);
int battle_survival_is_endless(void);

/* v85：原作障碍名 -> 图集格号。td_gravestone.h 的条序就是
 * tools/extract_grave_art.py 生成格 20..35 的顺序。普通石碑返回 -1，
 * 由调用方在 0..19 里挑一个原作随机外形。 */
static int grave_cell_of_name(const char *name) {
	if (!name) return -1;
	for (int i = 0; i < TD_GRAVESTONE_COUNT; i++) {
		if (strcmp(TD_GRAVESTONES[i].name, name)) continue;
		if (!strcmp(name, "GraveStoneDefault")) return -1;
		return GRAVE_ART_OTHER_BASE + i;
	}
	return -1;
}

/* One ground rake per battle. Frames 0..7 play at 20 fps after contact;
 * source applies damage on animation completion and destroys it 0.5s later. */
int battle_world_spawn_rake(Game *world,int row,int col,int sun) {
    if(!world || world->rake.active || row<0 || row>=world->rows || col<0 || col>=COLS)return 0;
    memset(&world->rake,0,sizeof(world->rake));
    world->rake.active=1;world->rake.row=row;world->rake.col=col;world->rake.sun=!!sun;
    world->rake.target=-1;return 1;
}
void battle_world_update_rake(Game *world,float dt,void (*damage)(Zombie*,float)) {
    if(!world || !world->rake.active || dt<=0 || !damage)return;
    if(world->rake.phase==0) {
        float x=cell_cx(world->rake.col);
        for(int i=0;i<ZOMBIE_COUNT;++i) {
            Zombie *z=&world->zombies[i];
            if(!z->used || z->dying || z->hypno || z->air || z->dig==1 || z->row!=world->rake.row)continue;
            /* Use swept horizontal movement so fast zombies do not skip the item. */
            if(fabsf(z->x-x)>S(30.0f)+fabsf(z->speed*dt))continue;
            world->rake.phase=1;world->rake.elapsed=0;
            world->rake.spent=1;   /* v278：踩到才算消耗，app 据此扣库存 */
            world->rake.target=i;world->rake.target_generation=z->generation;
            return;
        }
    } else if(world->rake.phase==1) {
        world->rake.elapsed+=dt;
        if(world->rake.elapsed>=0.4f) {
            int i=world->rake.target;
            if(i>=0 && i<ZOMBIE_COUNT) {
                Zombie *z=&world->zombies[i];
                if(z->used && !z->dying && z->generation==world->rake.target_generation)damage(z,10000.0f);
            }
            if(world->rake.sun)battle_world_spawn_sun(world,cell_cx(world->rake.col),cell_cy(world->rake.row),50);
            world->rake.phase=2;world->rake.elapsed=0;
        }
    } else if((world->rake.elapsed+=dt)>=0.5f)world->rake.active=0;
}

int battle_world_drops_enabled(const Game *world) {
	/* ST_LOSE 不在本批范围内（battle_tick 对 ST_LOSE 整帧 return，本来就
	 * 不会有产出）；只在胜利结算态关闸，失败态行为保持原样。 */
	return world && world->state == ST_PLAY;
}

/* v197：普通阳光与 IZM 的 BrainSun 只差一位标记，落池逻辑必须完全一致，
 * 否则「啃向日葵掉的脑子」会和普通阳光在寿命 / 自动收集 / 飞行动画上分叉。 */
static Sun *spawn_sun_kind(Game *world, float x, float y, int value,
			   int brain, int from_sky, enum SunSpecialKind special_kind, int insp) {
	/* v133：胜利后不再掉任何东西。全项目的阳光 / 钱币都从这两个函数落池，
	 * 在这里收口能一次覆盖天空阳光、向日葵、亡语、僵尸掉币、耙子等来源。 */
	if (!battle_world_drops_enabled(world)) return NULL;
	for (int i = 0; i < SUN_POOL_MAX; i++) {
		if (!world->suns[i].used) {
			Sun *s = &world->suns[i];
			s->used = 1;
			s->x = x;
			s->y = y;
			s->vy = 70.0f;
			s->life = SUN_LIFETIME_SEC;
			/* v215：这里只标记「有资格被自动收集」，真正收的时机由
			 * Game.sun_auto_cd 全局统一（v275 起每 10 秒一枚，见 update_pickups）。 */
			/* v305：灵感只能由玩家点击「发现」，不参与商店自动收集。 */
			s->auto_collect_timer = (insp || !(world->shop_features & SHOP_SUN_COLLECT))
			                      ? -1.0f : 0.0f;
			s->value = value;
			s->brain = brain;
			s->from_sky = from_sky;
			s->special_kind = special_kind;
			s->insp = insp;   /* v305：池位复用时必须显式归零/置位 */
			s->flying = 0;
			s->fly_x0 = s->fly_y0 = 0.0f;
			s->fly_t = 0.0f;
			s->sucked = 0;
			return s;
		}
	}
	return NULL;
}

void battle_world_spawn_sun(Game *world, float x, float y, int value) {
	spawn_sun_kind(world, x, y, value, 0, 0, 0, 0);
}

void battle_world_spawn_brain_sun(Game *world, float x, float y, int value) {
	spawn_sun_kind(world, x, y, value, 1, 0, 0, 0);
}

/* v214：天空阳光。只有它会被骄阳豌豆射手当成唤醒源（Sun.from_sky=1）。 */
void battle_world_spawn_sky_sun(Game *world, float x, float y, int value) {
	spawn_sun_kind(world, x, y, value, 0, 1, 0, 0);
}

/* v303：科技阳光。与普通阳光共用同一个池 / 同一条飞行与收集链路，
 * 只把 tech 位置 1 —— 飞行终点换成卡槽、到账进降价池。 */
void battle_world_spawn_tech_sun(Game *world, float x, float y, int value) {
	spawn_sun_kind(world, x, y, value, 0, 0, SUN_SPECIAL_TECH, 0);
}

void battle_world_spawn_magic_sun(Game *world, int row, int col, int value) {
    float y = cell_cy(row) + S(roof_dy_col(world, col) + terrain_dy_cell(row, col));
    if (terrain_is_highland_cell(row, col))
        y = S(DAVE_HIGHLAND_Y0 + (row + 0.5f) * DAVE_HIGHLAND_ROW_H);
    spawn_sun_kind(world, terrain_cell_cx(row, col), y, value, 0, 0, SUN_SPECIAL_MAGIC, 0);
}

/* ==================== v305 灵感菇：手动供能型节奏引擎 ====================
 * 规则（用户 2026-11-15 口径，4 处歧义已确认）：
 *  · 灵感菇卡 CD 60s，且**永不随时间递减**，只能靠「发现灵感」减。
 *  · 灵感菇每 10 秒产一枚灵感（复用产阳光链，但产物是感叹号贴图）。
 *  · 玩家点灵感 -> 飞到灵感菇卡槽 -> 所有卡各减自身 cd_max/6。
 *  · 第 6 次把灵感菇 CD 减到 0 -> 爆发：自毁 + 全场 CD 归零 +
 *    本关把灵感菇卡换成一株卡槽里没有的蘑菇（中文名含「菇」）并 -15。
 *  · 被吃 / 被铲只把灵感菇 CD 归零（可立刻再种），**不触发爆发**。
 *  · 替换只改本局 g.seeds[]，不动选卡存档，故「仅本关有效」。
 *  · 旧亡语（死亡掉 2 张随机白卡）已在 plant_behavior.c 停用。
 * 实现上复用 v303「科技阳光」那条「不进阳光栏、飞到卡槽」的链路。
 */
int battle_inspiration_lamp_type(void) {
	static int t = -1;
	if (t < 0) {
		t = 0;
		for (int k = 0; k < TD_PLANT_COUNT; k++)
			if (!strcmp(TD_PLANTS[k].saveName, "PlantLampShroom")) { t = k + 1; break; }
	}
	return t;
}

static int seed_is_lamp(const Game *w, int i) {
	int lamp = battle_inspiration_lamp_type();
	const Seed *sd = &w->seeds[i];
	return lamp > 0 && sd->plant_type == lamp &&
	       sd->zombie_type <= 0 && !sd->imitater;
}

static int insp_find_lamp_slot(const Game *w) {
	for (int i = 1; i <= w->seed_count && i < P_KIND_COUNT; i++)
		if (seed_is_lamp(w, i)) return i;
	return 0;
}

void battle_world_spawn_inspiration(Game *world, float x, float y) {
	if (!battle_world_drops_enabled(world)) return;
	if (!insp_find_lamp_slot(world)) return;   /* 卡已被换掉就不再产 */
	/* value=25 只是借用「普通阳光」的视觉尺寸 / 点击命中半径口径；
	 * 灵感分支不加阳光，见 battle_world_update_pickups()。 */
	spawn_sun_kind(world, x, y, 25, 0, 0, 0, 1);
}

void battle_inspiration_plant_gone(Game *w) {
	if (!w) return;
	for (int i = 1; i <= w->seed_count && i < P_KIND_COUNT; i++)
		if (seed_is_lamp(w, i)) w->seeds[i].cd = 0.0f;
	/* 重新种下的一株从 0 次灵感开始算，仍是完整 6 次。 */
	w->insp_count = 0;
}

/* 候选池：中文名含「菇」的全部植物，排除灵感菇自己与卡槽里已有的卡。
 * 口径按用户确认的「中文名含菇 50 株」，用 strstr 匹配 UTF-8 子串，
 * 不硬编码名单 —— 以后数据表加蘑菇会自动进池。 */
static int insp_pick_shroom(const Game *w) {
	int cand[TD_PLANT_COUNT];
	int n = 0;
	int lamp = battle_inspiration_lamp_type();
	for (int t = 1; t <= TD_PLANT_COUNT; t++) {
		const TowerDefensePlantRow *d = &TD_PLANTS[t - 1];
		if (!d->cnName || !strstr(d->cnName, "菇")) continue;
		if (t == lamp) continue;
		int dup = 0;
		for (int i = 1; i <= w->seed_count && i < P_KIND_COUNT; i++)
			if (w->seeds[i].plant_type == t && w->seeds[i].zombie_type <= 0) { dup = 1; break; }
		if (!dup) cand[n++] = t;
	}
	if (!n) return 0;
	return cand[rand() % n];
}

static void insp_burst(Game *w) {
	int slot = insp_find_lamp_slot(w);
	if (slot <= 0) return;
	int lamp = battle_inspiration_lamp_type();
	int t = insp_pick_shroom(w);

	/* ① 全场 CD 归零（本关可立刻种植，不是永久归零）。 */
	for (int i = 1; i <= w->seed_count && i < P_KIND_COUNT; i++)
		w->seeds[i].cd = 0.0f;

	/* ② 自毁：走统一销毁入口（会解绑壳、清槽位），但用 insp_bursting
	 *    挡掉「死亡归零 CD」钩子，避免它把刚清好的状态再搅一遍。 */
	w->insp_bursting = 1;
	for (int r = 0; r < GRID_MAX_ROWS; r++)
		for (int c = 0; c < GRID_MAX_COLS; c++)
			for (int sl = 0; sl < TD_SLOT_COUNT; sl++) {
				Plant *p = &w->plants[r][c][sl];
				if (p->used && p->type == lamp)
					plant_destroy(w, p, PLANT_DIE_EXPLODE, NULL);
			}
	w->insp_bursting = 0;
	/* 爆发后场上还没捡的灵感一并收掉，别再飞进来。 */
	for (int k = 0; k < SUN_POOL_MAX; k++)
		if (w->suns[k].used && w->suns[k].insp && !w->suns[k].flying)
			w->suns[k].used = 0;

	/* ③ 换卡：只改本局 seeds[]。价格写 base_cost（每帧重算 cost 的基准），
	 *    不能只改 cost —— battle.c::battle_refresh_seed_costs 会把它覆盖回去。 */
	if (t > 0) {
		Seed *sd = &w->seeds[slot];
		const TowerDefensePlantRow *d = &TD_PLANTS[t - 1];
		w->insp_swap_type = lamp;
		w->insp_swap_slot = slot;
		sd->plant_type = t;
		sd->base_cost = d->cost > INSP_CUT_SUN ? d->cost - INSP_CUT_SUN : 0;
		sd->cost = sd->base_cost;
		sd->cd_max = d->packetCooldown;
		sd->cd = 0.0f;
		sd->insp_cut = INSP_CUT_SUN;
		sd->imitater = 0; sd->once = 0; sd->gold = 0; sd->zombie_type = 0;
	}
	/* ④ 演出：金光一下 + 卡槽轻振 + 旧卡左飞出 / 新卡左飞入。 */
	w->insp_flash_t = INSP_FLASH_SEC;
	w->insp_shake_t = INSP_SHAKE_SEC;
	w->insp_swap_t  = INSP_SWAP_SEC;
	w->insp_count = 0;
	audio_sfx_play("Prize");
}

/* 一枚灵感到账：所有卡各减自身 cd_max/6；灵感菇严格按 (6-count)/6 推进，
 * 第 6 次必定归零并触发爆发，不受地图 CD 倍率影响（否则某些关永远凑不满）。 */
static void insp_collect(Game *w) {
	int slot = insp_find_lamp_slot(w);
	if (slot <= 0) return;                 /* 已爆发换卡，多余灵感白飞 */
	if (w->insp_count < INSP_MAX_COUNT) w->insp_count++;
	for (int i = 1; i <= w->seed_count && i < P_KIND_COUNT; i++) {
		Seed *sd = &w->seeds[i];
		if (sd->cd_max <= 0.0f || sd->cd <= 0.0f) continue;
		if (i == slot) {
			float target = sd->cd_max * (float)(INSP_MAX_COUNT - w->insp_count)
			             / (float)INSP_MAX_COUNT;
			if (sd->cd > target) sd->cd = target;   /* 只减不增，兼容无 CD 作弊 */
		} else {
			sd->cd -= sd->cd_max / (float)INSP_MAX_COUNT;
			if (sd->cd < 0.0f) sd->cd = 0.0f;
		}
	}
	if (w->insp_count >= INSP_MAX_COUNT && w->seeds[slot].cd <= 0.0f)
		insp_burst(w);
}

/* v122：这株植物是不是吸金磁。
 * 依据反编译 ComponentSet：Cover/GoldMagnet 与 Chapter6/MariGoldMagnet
 * 都挂了 MagnetCoinComponentDefinition（吸币），MagnetShroom 家族挂的是
 * MagnetComponent（吸护甲），两者别混。 */
int battle_world_is_coin_magnet(int type) {
	if (type <= 0 || type > TD_PLANT_COUNT) return 0;
	const char *name = TD_PLANTS[type - 1].saveName;
	return !strcmp(name, "PlantGoldMagnet") || !strcmp(name, "PlantMariGoldMagnet")
	    || !strcmp(name, "PlantGoldPea")
	    || !strcmp(name, "PlantMoneyNut");   /* v312 坚果存钱罐 */
}

/* v312：吸币冷却按株区分。原作 MagnetCoinComponent.magnetTime 是每株
 * 自己 ComponentSet.res 里的字段，不是全局常量：
 *   吸金磁 / 金盏吸金磁 / 吸金磁射手 = 默认 5 秒；
 *   坚果存钱罐 = 2.8 秒（用户 2026-11-16：「每 2.8 秒可以帮你吸一次钱」）。
 * 只有这里一处消费，别在别处再写死 5.0。 */
float battle_world_coin_magnet_interval(int type) {
	if (type <= 0 || type > TD_PLANT_COUNT) return COIN_MAGNET_TIME;
	if (!strcmp(TD_PLANTS[type - 1].saveName, "PlantMoneyNut")) return 2.8f;
	return COIN_MAGNET_TIME;
}

/* v122：僵尸死亡掉币的加权抽取（纯函数，方便回归穷举边界）。
 * 表见 battle_internal.h 的 COIN_DROP_*，来源是杂交版
 * Asset/Config/FallingObject/ZombieDeathFallingObject.tres。
 * 返回 -1 = 不掉，否则 COIN_KIND_*。roll 必须传 0..COIN_DROP_TOTAL_W-1。 */
int battle_world_coin_drop_kind(unsigned roll) {
	if (roll < COIN_DROP_EMPTY_W) return -1;
	roll -= COIN_DROP_EMPTY_W;
	if (roll < COIN_DROP_SILVER_W) return COIN_KIND_SILVER;
	roll -= COIN_DROP_SILVER_W;
	if (roll < COIN_DROP_GOLD_W) return COIN_KIND_GOLD;
	return COIN_KIND_DIAMOND;
}

/* 面值表：银/金/钻（与 COIN_VALUE_* 同源）。 */
int battle_world_coin_value(int kind) {
	if (kind == COIN_KIND_SILVER)  return COIN_VALUE_SILVER;
	if (kind == COIN_KIND_DIAMOND) return COIN_VALUE_DIAMOND;
	return COIN_VALUE_GOLD;
}

/* v124：种下一颗保龄球。
 *
 * 不写 plants 槽位，只在 balls[] 里放一颗游离实体 —— 这是「种下立刻滚走、
 * 格子立刻空出来、可以对着同一格连点连发」以及「僵尸不会把球当植物啃」
 * 两条要求的实现基础（原因见 battle_internal.h 的 BowlingBall 注释）。
 * 初速不在这里取：种植入口拿不到 effects 的 rng，交给首帧更新（started=0）。 */
int battle_world_spawn_bowling(Game *world, int type, int row, int col) {
	if (!world || type < 1 || type > TD_PLANT_COUNT) return 0;
	if (!pb_is_bowling(type)) return 0;
	if (row < 0 || row >= world->rows || col < 0 || col >= COLS) return 0;
	for (int i = 0; i < BOWLING_POOL_MAX; ++i) {
		BowlingBall *b = &world->balls[i];
		if (b->used) continue;
		memset(b, 0, sizeof(*b));
		b->used = 1;
		b->type = type;
		b->x = cell_cx(col);
		b->y = cell_bottom(row);
		b->last_row = -1;
		return 1;
	}
	return 0;   /* 池满：调用方把种植当作失败（不扣阳光、不耗卡） */
}

/* v74：金币/钻石掉落。原作 TowerDefenseCoinBase 从地下弹出、弧线落回地面，
 * 这里用「上抛初速 + 下落」近似；收集时加 value 到阳光栏。
 * v201：泛化成地面掉落物，payload 只对禅境盆栽有意义（见 battle_loot.c）。 */
void battle_world_spawn_loot(Game *world, float x, float y, int kind, int value, int payload) {
	/* v133：与 spawn_sun 同一道胜利门禁，见 battle_world_drops_enabled()。 */
	if (!battle_world_drops_enabled(world)) return;
	for (int i = 0; i < COIN_POOL_MAX; i++) {
		if (!world->coins[i].used) {
			Coin *c = &world->coins[i];
			c->used = 1;
			c->kind = kind;
			c->value = value;
			c->payload = payload;
			c->x = x;
			c->y = y;
			c->vy = -120.0f;      /* 上抛（屏幕 y 向下，负值向上） */
			c->life = SUN_LIFETIME_SEC;
			/* v122：原作 TowerDefenseCoinBase 生成时就播 fallAudio（默认
			 * "CoinFall"，:278 AudioPlay(fallAudio)）。以前掉币完全没声音。
			 * v201：巧克力 / 盆栽不是钱，别播钱币落地声，改用禅境里
			 * 拿到道具时那声 Prize（scene_zen.c 的 ZEN_TOOL_CHOCOLATE 同源）。 */
			audio_sfx_play(coin_kind_is_money(kind) ? "CoinFall" : "Prize");
			/* 商店「自动收金币」开关只影响自动拾取计时；计时到期时若场上
			 * 有吸金磁（battle_world_update_pickups 的 magnet_active），
			 * 会让路给她的 5s 吸取周期。这里无法预判后来才种下的吸金磁，
			 * 所以判断放在每帧更新里而不是生成时。 */
			c->auto_collect_timer = (world->shop_features & SHOP_COIN_COLLECT) ? 0.5f : -1.0f;
			c->flying = 0;
			c->fly_x0 = c->fly_y0 = 0.0f;
			c->fly_t = 0.0f;
			c->mag_row = c->mag_col = c->mag_slot = 0;
			return;
		}
	}
}

void battle_world_spawn_coin(Game *world, float x, float y, int kind, int value) {
	battle_world_spawn_loot(world, x, y, kind, value, 0);
}

/* v201：拾取到账的唯一出口。
 *
 * 以前两处（飞向钱袋 / 被吸金磁拉走）各写一遍 `coin_balance += value`，
 * 加新掉落物就得在两处同时补分支，漏一处就出现「点了没反应」。
 * 现在所有结算都走这里，按 kind 分派：
 *   钱      -> 记入本局金币（再由 app 结算进持久金币）
 *   巧克力  -> 记一笔待领取数，app 每帧取走写进存档
 *   禅境盆栽 -> 直接进禅境花园（zen 在启动时已初始化），园子满则折成钻石价 */
void battle_world_grant_coin(Game *world, Coin *c) {
	if (!world || !c) return;
	if (coin_kind_is_money(c->kind)) {
        achievements_battle_coin(1);
		if (c->value > 0) {
			world->coin_balance += c->value;
			world->coin_credit += c->value;
		}
		return;
	}
	if (c->kind == COIN_KIND_CHOCOLATE) {
		if (world->loot_chocolate_credit < 99) world->loot_chocolate_credit++;
		return;
	}
	if (c->kind == COIN_KIND_ZEN_PLANT) {
		/* payload 是 TD_PLANTS 的 1-based type，交给 app 换成 zen 的 0-based 下标。
		 * 队列满（极端情况）就折成钻石面值，不让这次掉落凭空消失。 */
		if (c->payload > 0 && c->payload <= TD_PLANT_COUNT &&
		    world->loot_zen_credit_count < (int)(sizeof(world->loot_zen_credit) / sizeof(world->loot_zen_credit[0]))) {
			world->loot_zen_credit[world->loot_zen_credit_count++] = c->payload;
			return;
		}
		world->coin_balance += COIN_VALUE_DIAMOND;
		world->coin_credit += COIN_VALUE_DIAMOND;
	}
}

/* v174：普通石碑的外形取哪一个（图集 0..19）。
 *
 * 原作 TowerDefenseGraveStoneDefault._Ready() 把 flashAnimeData.clips 里的
 * 20 个 Idle clip 用 "&" 拼成 idleAnimeClip；AdobeAnimateSprite.AddAnimation()
 * 对 "&" 列表做的是
 *     text = array[GD.RandRange(0, array.Length - 1)]
 * 也就是**每次生成等概率 20 选 1 = 5%**，没有任何权重表（GraveStoneDefault
 * 的 20 个 clip = 10 种碑型 × 完整/破损 两个状态，所以按"碑型"看是 10%）。
 *
 * v85 用的是「格坐标 + 池下标」的稳定散列，好处是不闪，但同一格永远同一种碑，
 * 整局分布也被格子数左右。这里改成与 battle.c rnd() 同一条 LCG（g.rng_state）
 * 真抽一个，口径与原作一致；每块碑在落座时就定死，之后不会被重抽。 */
static int grave_random_variant(Game *world) {
	world->rng_state = world->rng_state * 1103515245u + 12345u;
	return (int)(((world->rng_state >> 16) & 0x7FFF)
	             % (unsigned)GRAVE_ART_STONE_VARIANTS);
}

/* v74：墓碑。hp 归零即消失（占用格不再阻挡种植/索敌）。
 * v80：kind 参数区分外观（墓碑 / 银箱 / 金箱），占格语义完全一致。
 * v85：name 传原作障碍名，用于选 Adobe Animate 烘焙出的专属帧。 */
int battle_world_spawn_grave_kind(Game *world, int row, int col, float hp, int kind, const char *name) {
	if (!world) return 0;
	if (row < 0 || row >= ROWS || col < 0 || col >= COLS) return 0;
	if (battle_world_grave_at(world, row, col)) return 0;
	/* v184：弹坑格不长墓碑。原作 GravestoneCreateRandom 只挑「空格」，而
	 * 毁灭菇弹坑（GridItem::GRIDITEM_CRATER）在 180 秒寿命内是明确的死格，
	 * 玩家都不能种（battle_actions.c 的 battle_world_crater_at 拦截）。
	 * 此前三条生成路径（主线/小游戏 TD_GRAVE_EVENTS、挑战关
	 * challenge_grave_events、开局预置）都没查这一条，于是波次里新长的碑
	 * 会随机落在弹坑上、带着 rise 动画「从坑里钻出来」。
	 * 统一在这里兜底，任何路径都不会出现碑坑同格；开局预置时弹坑池为空，
	 * 不受影响。 */
	if (battle_world_crater_at(world, row, col)) return 0;
	for (int i = 0; i < GRAVE_POOL_MAX; i++) {
		if (!world->graves[i].used) {
			Grave *gv = &world->graves[i];
			gv->used = 1;
			gv->row = row;
			gv->col = col;
			gv->kind = kind;
			gv->hp = hp;
			/* v84：刚落座时整块埋在地下。
			 * v174：**开局前**（battle_start 的 memset 之后 g.t 仍为 0）铺的碑
			 * 直接给 rise=1 —— 原作这三关的碑挂在 EventInit/EventReady 上，
			 * 玩家进关时它们本来就已经立在场上；移植版没有 Ready 阶段，
			 * 若仍从 0 开始顶，进关第一瞬间整块碑是「埋着」的（只剩土垄），
			 * 正是之前反馈的「墓碑不明原因透明」。波次里新长的碑照旧 0→1。 */
			gv->rise = (world->t <= 0.0f) ? 1.0f : 0.0f;
			/* v85：按原作障碍名取专属帧；普通石碑在 20 种外形里随机挑一个。
			 * v174：散列改真随机（5% × 20），见 grave_random_variant()。 */
			int cell = grave_cell_of_name(name);
			if (cell < 0) cell = grave_random_variant(world);
			gv->variant = cell;
			return 1;
		}
	}
	return 0;
}

int battle_world_spawn_duck_tube(Game *world,int row,float x){
    if(!world||row<0||row>=world->rows)return 0;
    int col=terrain_point_grid_col(row,x);if(col<0||col>=COLS)return 0;
    for(int i=0;i<GRAVE_POOL_MAX;i++)if(!world->graves[i].used){
        Grave *p=&world->graves[i];memset(p,0,sizeof(*p));
        p->used=1;p->row=row;p->col=col;p->kind=GRAVE_KIND_DUCK_TUBE;
        p->hp=500.0f;p->rise=1.0f;p->anchor_x=x;return 1;
    }
    return 0;
}

int battle_world_spawn_grave(Game *world, int row, int col, float hp) {
	return battle_world_spawn_grave_kind(world, row, col, hp, TD_GRAVE_LOOK_STONE, NULL);
}

/* v129：挑战关 PreSpawn 里 6 类主线没有的占格实体。
 * 弹坑是「永久不可种」的地面坑，用不可摧毁的高血量近似；泳圈/护盾道具
 * 复用符文/宝箱外观，重点是把格子占住（原作 blocksPlanting）。 */
static const TDGravestoneInfo CH_BLOCKER_ALIASES[] = {
	{ "CraterDayGround",     99999.0f, TD_GRAVE_LOOK_STONE },
	{ "CraterG",             99999.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetQX",    900.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetSun",   900.0f, TD_GRAVE_LOOK_STONE },
	{ "Duckytube",             300.0f, TD_GRAVE_LOOK_RUNE },
	{ "ItemSheild",            600.0f, TD_GRAVE_LOOK_CHEST_COIN },
	/* v133：Asset/Anime/Character/GraveStone/ 下另外 4 类占格障碍。
	 * hp 原值：CloneTank 5000 / FloorQX 3000 / TargetCoin 900 /
	 * MushroomMinis 1（blocksPlanting=true）。前两个用在第 9 章主线。 */
	{ "CloneTank",             5000.0f, TD_GRAVE_LOOK_STONE },
	{ "FloorQX",               3000.0f, TD_GRAVE_LOOK_STONE },
	{ "GraveStoneTargetCoin",   900.0f, TD_GRAVE_LOOK_CHEST_COIN },
	{ "MushroomMinis",           1.0f, TD_GRAVE_LOOK_STONE },
};

int battle_world_grave_info(const char *name, float *hp, int *look) {
	if (!name) return 0;
	for (int i = 0; i < TD_GRAVESTONE_COUNT; i++) {
		if (strcmp(TD_GRAVESTONES[i].name, name)) continue;
		if (hp) *hp = TD_GRAVESTONES[i].hp;
		if (look) *look = TD_GRAVESTONES[i].look;
		return 1;
	}
	for (int i = 0; i < (int)(sizeof(CH_BLOCKER_ALIASES)/sizeof(CH_BLOCKER_ALIASES[0])); i++) {
		if (strcmp(CH_BLOCKER_ALIASES[i].name, name)) continue;
		if (hp) *hp = CH_BLOCKER_ALIASES[i].hp;
		if (look) *look = CH_BLOCKER_ALIASES[i].look;
		return 1;
	}
	return 0;
}

/* 波次墓碑生成事件。
 *
 * 原作 WaveManager 每一波可以挂 Event[]，其中 GravestoneCreateRandom 的语义是：
 * 在 (x0,y0)-(x1,y1) 这个 1-based 闭区间矩形里随机挑 num 个**空格**
 * （没有植物、没有障碍），每个格子从候选名里随机挑一个生成占格障碍。
 *
 * 夜晚关就靠这个把符文石和宝箱长到右侧几列。不实现它，那些格子就是空的、
 * 能种植物 —— 与实机表现不符。 */
void battle_world_apply_grave_events(Game *world, const TowerDefenseLevelConfig *level,
                                     int wave_idx, unsigned int (*random)(void)) {
	if (!world || !level || !level->name || !random) return;
	for (int i = 0; i < TD_GRAVE_EVENT_COUNT; i++) {
		const TDGraveEvent *ev = &TD_GRAVE_EVENTS[i];
		if (strcmp(ev->level, level->name)) continue;
		if ((int)ev->wave != wave_idx) continue;
		if (ev->name_count == 0 || ev->num == 0) continue;

		int wcols = (int)ev->x1 - (int)ev->x0 + 1;
		int wrows = (int)ev->y1 - (int)ev->y0 + 1;
		if (wcols <= 0 || wrows <= 0) continue;

		int want = (int)ev->num;
		if (want > GRAVE_POOL_MAX) want = GRAVE_POOL_MAX;
		int placed = 0, tries = 0;
		while (placed < want && tries < 256) {
			tries++;
			int col = (int)ev->x0 - 1 + (int)(random() % (unsigned)wcols);
			int row = (int)ev->y0 - 1 + (int)(random() % (unsigned)wrows);
			if (row < 0 || row >= ROWS || col < 0 || col >= COLS) continue;
			if (battle_world_grave_at(world, row, col)) continue;
			/* v184：弹坑不算空格，换一格重挑。spawn_grave_kind() 里还有同一条
			 * 统一拦截，这里提前 continue 只是为了不白耗一次 tries，让 ev->num
			 * 个碑尽量都长得出来。 */
			if (battle_world_crater_at(world, row, col)) continue;
			/* 有植物的格子不能再长障碍（原作只挑空格） */
			int occupied = 0;
			for (int k = 0; k < TD_SLOT_COUNT; k++)
				if (world->plants[row][col][k].used) { occupied = 1; break; }
			if (occupied) continue;

			const char *nm = ev->names[random() % (unsigned)ev->name_count];
			float hp = 0.0f;
			int look = TD_GRAVE_LOOK_STONE;
			if (!battle_world_grave_info(nm, &hp, &look)) continue;
			if (battle_world_spawn_grave_kind(world, row, col, hp, look, nm)) placed++;
		}
	}
}

/* ---- v190：开局就立在场上的符文石 / 宝箱 --------------------------------
 *
 * 原作 GravestoneCreateRandom 有两个时机：WaveManager.Wave[].Event[] 是
 * 「某一波才长出来」（上面 apply_grave_events 管），而 Event.EventInit /
 * EventReady / EventStart 是**进关时一次性铺好**的，玩家一进场它们就立
 * 在场上。td_grave_events.h 的生成器只扫 Wave[]，锤僵尸 3 关又由
 * td_hammer_levels.h 单独补过，第七章宝藏岛这 28 条一直没人接。
 *
 * 结果就是第七章右侧第 5~9 列开局全空：背景上看着是符文石地形，实际
 * 既没有占格障碍也没有地形限制，普通植物随便种。这不是「过程里长出来」
 * 的墓碑，也不是弹坑，补的正是这批开局固定障碍。
 *
 * 与波次事件共用同一套落位规则：矩形里随机挑空格、避开已有障碍 / 弹坑 /
 * 已有植物，名字从候选里随机挑。同一关多条事件依次执行，spawn_grave_kind
 * 自带同格判重所以不会叠在一起。battle_start 时 world->t == 0，
 * spawn_grave_kind 会直接给 rise=1.0f（v174）——开局碑不该从地里顶出来。 */
void battle_world_apply_start_graves(Game *world, const TowerDefenseLevelConfig *level,
                                     unsigned int (*random)(void)) {
	if (!world || !level || !level->name || !random) return;
	for (int i = 0; i < TD_START_GRAVE_COUNT; i++) {
		const TDStartGrave *sg = &TD_START_GRAVES[i];
		if (strcmp(sg->level, level->name)) continue;
		if (sg->name_count == 0 || sg->num == 0) continue;
		if (sg->name_count > TD_START_GRAVE_MAX_NAMES) continue;

		int wcols = (int)sg->x1 - (int)sg->x0 + 1;
		int wrows = (int)sg->y1 - (int)sg->y0 + 1;
		if (wcols <= 0 || wrows <= 0) continue;

		int want = (int)sg->num;
		if (want > GRAVE_POOL_MAX) want = GRAVE_POOL_MAX;
		int placed = 0, tries = 0;
		while (placed < want && tries < 256) {
			tries++;
			int col = (int)sg->x0 - 1 + (int)(random() % (unsigned)wcols);
			int row = (int)sg->y0 - 1 + (int)(random() % (unsigned)wrows);
			if (row < 0 || row >= ROWS || col < 0 || col >= COLS) continue;
			if (battle_world_grave_at(world, row, col)) continue;
			if (battle_world_crater_at(world, row, col)) continue;
			/* 原作只挑空格：预置植物（花盆 / 莲叶 / 金箱）所在的格不铺。 */
			int occupied = 0;
			for (int k = 0; k < TD_SLOT_COUNT; k++)
				if (world->plants[row][col][k].used) { occupied = 1; break; }
			if (occupied) continue;

			const char *nm = sg->names[random() % (unsigned)sg->name_count];
			float hp = 0.0f;
			int look = TD_GRAVE_LOOK_STONE;
			if (!nm || !battle_world_grave_info(nm, &hp, &look)) continue;
			if (battle_world_spawn_grave_kind(world, row, col, hp, look, nm)) placed++;
		}
	}
}

/* v83：GravestoneSpawnZombie。
 *
 * 原作 TombStone.create_new_zombie() 从墓碑里冒一只僵尸出来（还有
 * zombie_up_from_tombstone 的升起动画）。数据里只给了 ZombieNames[] 和
 * ZombieNum，没给墓碑坐标 —— 所以是从**场上当前已有的墓碑**里随机挑，
 * 这也解释了为什么 Event[] 里它总排在 GravestoneCreateRandom 之后。
 *
 * 每座墓碑最多冒一只，不重复挑同一座。 */
int battle_world_grave_spawn_plan(const Game *world, const TowerDefenseLevelConfig *level,
                                  int wave_idx, int difficulty, unsigned int (*random)(void),
                                  BattleGraveSpawn *out, int max) {
	if (!world || !level || !level->name || !random || !out || max <= 0) return 0;
	int n = 0;
	for (int i = 0; i < TD_GRAVE_ZOMBIE_EVENT_COUNT; i++) {
		const TDGraveZombieEvent *ev = &TD_GRAVE_ZOMBIE_EVENTS[i];
		if (strcmp(ev->level, level->name)) continue;
		if ((int)ev->wave != wave_idx) continue;
		if (ev->name_count == 0 || ev->num == 0) continue;

		int rows[GRAVE_POOL_MAX], cols[GRAVE_POOL_MAX], cnt = 0;
		for (int g = 0; g < GRAVE_POOL_MAX; g++) {
			const Grave *gv = &world->graves[g];
			if (!gv->used || gv->kind==GRAVE_KIND_DUCK_TUBE) continue;
			rows[cnt] = gv->row; cols[cnt] = gv->col; cnt++;
		}
		if (cnt == 0) continue;

		int want = (int)ev->num;
		if (!strcmp(level->name, "Level2_7")) want = (want * 3 + 2) / 4;
        else if (!strcmp(level->name, "Level2_13")) want = (want * 2 + 1) / 3;
        want = battle_wave_scaled_count(want, battle_wave_count_scale(level, difficulty));
		if (want > cnt) want = cnt;
		if (want > max - n) want = max - n;
		int picked[GRAVE_POOL_MAX] = { 0 };
		int made = 0, tries = 0;
		while (made < want && tries < 256) {
			tries++;
			int k = (int)(random() % (unsigned)cnt);
			if (picked[k]) continue;
			picked[k] = 1;
			out[n].row = rows[k];
			out[n].col = cols[k];
			out[n].zombie = ev->names[random() % ev->name_count];
			n++; made++;
		}
	}
	return n;
}

/* v84：墓碑「从地里钻出来」的推进。参考工程 tombstone.gd 是 0.5s 等待 +
 * 0.5s tween，这里合成 0.6s 匀速升起（PSV 30/60fps 下都够看清）。
 * 只影响外观：占格、种植阻挡、被啃掉判定从 used=1 起就生效，与原作一致。 */
void battle_world_tick_graves(Game *world, float dt) {
	if (!world || dt <= 0.0f) return;
	for (int i = 0; i < GRAVE_POOL_MAX; i++) {
		Grave *gv = &world->graves[i];
		if (!gv->used || gv->rise >= 1.0f) continue;
		gv->rise += dt / 0.6f;
		if (gv->rise > 1.0f) gv->rise = 1.0f;
	}
}

/* v163：毁灭菇弹坑池 -------------------------------------------------
 * 原版 Board::AddACrater() 每次爆炸都新建 GridItem；移植用定长池，同格再炸
 * 只把 age 清零（等价于那一格重新留 180 秒，不会把坑越叠越深）。
 * v382：soft=1 生成「软坑」（禁忌咖啡豆 buff 到期留下的坑）—— 照常画、
 * 照样 180 秒寿命，但 no_block=1，不拦种植（battle_world_crater_at 跳过）。 */
static int add_crater_impl(Game *world, int row, int col, int soft) {
	if (!world || row < 0 || row >= MAX_ROWS || col < 0 || col >= COLS) return 0;
	Crater *oldest = NULL;
	for (int i = 0; i < CRATER_POOL_MAX; i++) {
		Crater *cr = &world->craters[i];
		if (cr->used && cr->row == row && cr->col == col) {
			cr->age = 0.0f;
			/* 同格重炸：硬坑（毁灭菇）一旦落下就拦种；软坑叠在硬坑上不解除拦截。 */
			if (!soft) cr->no_block = 0;
			return 0;
		}
		if (!cr->used) {
			*cr = (Crater){1, row, col, 0.0f, soft ? 1 : 0};
			return 1;
		}
		if (!oldest || cr->age > oldest->age) oldest = cr;
	}
	/* 池满：覆盖剩余寿命最短的那个，保证新炸出来的坑一定看得见。 */
	if (oldest) *oldest = (Crater){1, row, col, 0.0f, soft ? 1 : 0};
	return 1;
}
int battle_world_add_crater(Game *world, int row, int col) {
	return add_crater_impl(world, row, col, 0);
}
int battle_world_add_crater_soft(Game *world, int row, int col) {
	return add_crater_impl(world, row, col, 1);
}

void battle_world_tick_craters(Game *world, float dt) {
	if (!world || dt <= 0.0f) return;
	for (int i = 0; i < CRATER_POOL_MAX; i++) {
		Crater *cr = &world->craters[i];
		if (!cr->used) continue;
		cr->age += dt;
		if (cr->age >= CRATER_LIFE_SEC) cr->used = 0;
	}
}

/* ---- v197：冰道（原作 TowerDefenseIceCap）--------------------------------
 * 一条冰面 = 一行里 [front, 草坪右缘] 这一段。冰车每帧把 front 往左推，
 * 并存一份 90 秒倒计时；车走了以后倒计时继续走，到点整行冰消失。
 *
 * 原作的两个细节照抄：
 *   · length 只会变长（`Mathf.Max(num, mapSize.X - pos.X)`）—— 车往回退、被
 *     黄油停住、被冻住都不会让冰缩回去；
 *   · 每写一次 length 就把 clearTimer 重置回 clearTime —— 所以只要车还在开，
 *     冰就不会消失，车一停 90 秒后整条一起没。
 */
void battle_world_ice_extend(Game *world, int row, float front_x) {
	if (!world || row < 0 || row >= GRID_MAX_ROWS) return;
	if (!(front_x == front_x)) return;              /* NaN 防御 */
	IceTrail *it = &world->ice[row];
	if (!it->active || front_x < it->front) it->front = front_x;
	it->active = 1;
	it->timer = ICE_TRAIL_LIFE_SEC;
}

void battle_world_ice_tick(Game *world, float dt) {
	if (!world || dt <= 0.0f) return;
	for (int r = 0; r < GRID_MAX_ROWS; r++) {
		IceTrail *it = &world->ice[r];
		if (!it->active) continue;
		it->timer -= dt;
		if (it->timer <= 0.0f) {
			it->active = 0;
			it->timer = 0.0f;
			it->front = 0.0f;
		}
	}
}

int battle_world_ice_row(const Game *world, int row) {
	if (!world || row < 0 || row >= GRID_MAX_ROWS) return 0;
	return world->ice[row].active;
}

float battle_world_ice_front(const Game *world, int row) {
	if (!battle_world_ice_row(world, row)) return (float)INFINITY;
	return world->ice[row].front;
}

int battle_world_ice_at(const Game *world, int row, int col) {
	if (!battle_world_ice_row(world, row)) return 0;
	if (col < 0 || col >= COLS) return 0;
	/* 原作：GetMapGridPos(iceCapSprite).X <= gridPos.X 就算被盖住 ——
	 * 也就是「冰面前缘落在这格的右半边或更左」时，这一格（及它右边所有格）
	 * 都在冰上。换算成世界坐标就是 col 的右边界 >= front。 */
	float cell_right = GRID_X + (float)(col + 1) * CELL_W;
	return world->ice[row].front <= cell_right ? 1 : 0;
}

void battle_world_clear_ice_row(Game *world, int row) {
	if (!world || row < 0 || row >= GRID_MAX_ROWS) return;
	world->ice[row].active = 0;
	world->ice[row].front = 0.0f;
	world->ice[row].timer = 0.0f;
}

/* ---- v198：地刺西瓜投掷物残留物池 ----------------------------------------
 * 与毁灭菇弹坑同一套定长池，但坐标是**落点自由 x**（不吸附格心），
 * 且不进 plants[][]，所以不占格、不被僵尸索敌、不挡种植。
 * 同格多个残留只结算一次伤害：用 world->sr_cell_cd[row][col] 做节流，
 * 命中一次后 SR_HIT_INTERVAL_SEC 内该格任何残留都不再造成伤害。
 */
int battle_world_add_spikerind(Game *world, float x, int row, int col, int full) {
	if (!world || row < 0 || row >= GRID_MAX_ROWS ||
	    col < 0 || col >= GRID_MAX_COLS) return 0;
	SpikeRind *oldest = NULL;
	for (int i = 0; i < SR_POOL_MAX; i++) {
		SpikeRind *sr = &world->spikerinds[i];
		if (!sr->used) {
			sr->used = 1; sr->full = !!full; sr->x = x;
			sr->row = row; sr->col = col; sr->age = 0.0f;
			return 1;
		}
		if (!oldest || sr->age > oldest->age) oldest = sr;
	}
	/* 池满：顶掉活最久（最接近消失）的那个，保证新落点一定看得见。 */
	if (oldest) {
		oldest->used = 1; oldest->full = !!full; oldest->x = x;
		oldest->row = row; oldest->col = col; oldest->age = 0.0f;
	}
	return 1;
}

/* v198：僵尸是不是「正在移动」。静止的（啃食 / 砸击 / 黄油定身 / 冰冻 /
 * 弹射 / 击退 / 吹飞 / 死亡 / 地下 / 空中）一律不吃残留物伤害。
 * zombie_walk() 每帧会把 eating/attacking 清零，所以这两个标志为 1
 * 就说明本帧根本没走路。 */
static int spikerind_zombie_walking(const Zombie *z) {
	if (!z->used || z->dying || z->hypno || z->blowing || z->air) return 0;
	if (z->eating || z->attacking || z->dancer_hold) return 0;
	if (z->freeze > 0.0f || z->butter || z->butter_time > 0.0f) return 0;
	if (z->launch_t > 0.0f || z->push_t > 0.0f) return 0;
	if (z->dig == 1) return 0;
	return 1;
}

static int spikerind_overlap(const SpikeRind *sr, const Zombie *z, float dt) {
	return z->row == sr->row &&
	       fabsf(z->x - sr->x) <= S(SR_HIT_RANGE_W) + fabsf(z->speed * dt);
}

void battle_world_spikerind_smash(Game *world, float x, int row) {
	if (!world) return;
	float reach = S(CELL_W * 0.75f);
	for (int i = 0; i < SR_POOL_MAX; i++) {
		SpikeRind *sr = &world->spikerinds[i];
		if (!sr->used || !sr->full || sr->row != row) continue;
		if (fabsf(sr->x - x) > reach) continue;
		sr->full = 0;       /* 砸碎成破损瓜皮 */
		sr->age = 0.0f;     /* 破损状态重新计 8 秒 */
	}
}

void battle_world_spikerind_explode(Game *world, float bx, float by,
                                    float rx, float ry) {
	if (!world) return;
	for (int i = 0; i < SR_POOL_MAX; i++) {
		SpikeRind *sr = &world->spikerinds[i];
		if (!sr->used) continue;
		if (fabsf(sr->x - bx) > rx) continue;
		if (fabsf(cell_cy(sr->row) - by) > ry) continue;
		sr->used = 0;
	}
}

void battle_world_update_spikerinds(Game *world, float dt,
                                    void (*damage)(Zombie*,float)) {
	if (!world || dt <= 0.0f) return;
	/* 1) 寿命 + 同格伤害节流 */
	for (int i = 0; i < SR_POOL_MAX; i++) {
		SpikeRind *sr = &world->spikerinds[i];
		if (!sr->used) continue;
		sr->age += dt;
		float life = sr->full ? SR_FULL_LIFE_SEC : SR_BROKEN_LIFE_SEC;
		if (sr->age >= life) sr->used = 0;
	}
	for (int r = 0; r < GRID_MAX_ROWS; r++)
		for (int c = 0; c < GRID_MAX_COLS; c++)
			if (world->sr_cell_cd[r][c] > 0.0f) {
				world->sr_cell_cd[r][c] -= dt;
				if (world->sr_cell_cd[r][c] < 0.0f) world->sr_cell_cd[r][c] = 0.0f;
			}
	if (!damage) return;

	unsigned char vehicle_once[ZOMBIE_COUNT];
	unsigned char zombie_once[ZOMBIE_COUNT];
	memset(vehicle_once, 0, sizeof(vehicle_once));
	memset(zombie_once, 0, sizeof(zombie_once));

	/* 2) 车辆：一次性伤害，结算完残留物立刻消失。
	 *    破损 -> 500；完整 -> 直接扎爆（等同地刺同归于尽）。 */
	for (int i = 0; i < SR_POOL_MAX; i++) {
		SpikeRind *sr = &world->spikerinds[i];
		if (!sr->used) continue;
		for (int k = 0; k < ZOMBIE_COUNT; k++) {
			Zombie *z = &world->zombies[k];
			if (vehicle_once[k] || !z->used || z->dying || z->hypno || z->blowing) continue;
			if (!td_zombie_is_vehicle(zdef(z))) continue;
			if (!spikerind_overlap(sr, z, dt)) continue;
			damage(z, sr->full ? SR_VEHICLE_KILL : SR_VEHICLE_DMG);
			vehicle_once[k] = 1;
			sr->used = 0;
			break;
		}
	}

	/* 3) 巨型僵尸砸击把完整残留打碎成破损残留。zombie_smash_resolve()
	 *    也会直接调 battle_world_spikerind_smash()，这里兜住动画事件帧
	 *    驱动的砸击（z->attacking 那一帧）。车类不在这里打碎。 */
	for (int i = 0; i < SR_POOL_MAX; i++) {
		SpikeRind *sr = &world->spikerinds[i];
		if (!sr->used || !sr->full) continue;
		for (int k = 0; k < ZOMBIE_COUNT; k++) {
			Zombie *z = &world->zombies[k];
			if (!z->used || z->dying || z->hypno || !z->attacking) continue;
			const TowerDefenseZombieDef *zd = zdef(z);
			if (zd->physique < TD_ZP_HUGE || td_zombie_is_vehicle(zd)) continue;
			if (!spikerind_overlap(sr, z, dt)) continue;
			sr->full = 0;
			sr->age = 0.0f;
			break;
		}
	}

	/* 4) 破损残留扎「正在移动」的普通僵尸：普通地刺一半伤害。
	 *    同格多个残留用 sr_cell_cd 归并，绝不叠加；同一只僵尸本帧
	 *    最多吃一次（zombie_once），完整残留完全不进这一段。 */
	for (int i = 0; i < SR_POOL_MAX; i++) {
		SpikeRind *sr = &world->spikerinds[i];
		if (!sr->used || sr->full) continue;
		if (sr->row < 0 || sr->row >= GRID_MAX_ROWS ||
		    sr->col < 0 || sr->col >= GRID_MAX_COLS) continue;
		if (world->sr_cell_cd[sr->row][sr->col] > 0.0f) continue;
		int hit = 0;
		for (int k = 0; k < ZOMBIE_COUNT; k++) {
			Zombie *z = &world->zombies[k];
			if (zombie_once[k] || !spikerind_zombie_walking(z)) continue;
			if (td_zombie_is_vehicle(zdef(z))) continue;
			if (!spikerind_overlap(sr, z, dt)) continue;
			damage(z, SR_HALF_SPIKE_DMG);
			zombie_once[k] = 1;
			hit = 1;
		}
		if (hit) world->sr_cell_cd[sr->row][sr->col] = SR_HIT_INTERVAL_SEC;
	}
}

int battle_world_clear_grave(Game *world, int row, int col) {
	for (int i = 0; i < GRAVE_POOL_MAX; i++) {
		Grave *gv = &world->graves[i];
		if (gv->used && gv->row == row && gv->col == col) {
			gv->used = 0;
			return 1;
		}
	}
	return 0;
}

/* v341：宝箱判定 + 扣血（见 battle_world.h 的说明）。
 * 宝箱是 GRAVE 池里 kind == CHEST_COIN / CHEST_GOLD 的那两个，
 * hp 来自 orig/td_gravestone.h（3000 / 6000）。 */
static int grave_is_chest(const Grave *gv) {
	return gv->used && (gv->kind == TD_GRAVE_LOOK_CHEST_COIN ||
	                    gv->kind == TD_GRAVE_LOOK_CHEST_GOLD);
}

int battle_world_chest_ahead(const Grave *graves, int row, float from_x) {
	if (!graves) return 0;
	for (int i = 0; i < GRAVE_POOL_MAX; i++) {
		const Grave *gv = &graves[i];
		if (!grave_is_chest(gv) || gv->row != row || gv->hp <= 0.0f) continue;
		if (cell_cx(gv->col) > from_x) return 1;
	}
	return 0;
}

int battle_world_chest_damage(Grave *graves, int row, int col, float dmg) {
	if (!graves || dmg <= 0.0f) return 0;
	for (int i = 0; i < GRAVE_POOL_MAX; i++) {
		Grave *gv = &graves[i];
		if (!grave_is_chest(gv) || gv->row != row || gv->col != col) continue;
		if (gv->hp <= 0.0f) continue;
		gv->hp -= dmg;
		if (gv->hp <= 0.0f) gv->used = 0;   /* 开箱：那格随之可以种 */
		return 1;
	}
	return 0;
}

int battle_world_grave_at(const Game *world, int row, int col) {
	for (int i = 0; i < GRAVE_POOL_MAX; i++) {
		const Grave *gv = &world->graves[i];
		if (gv->used && gv->row == row && gv->col == col) return 1;
	}
	return 0;
}

/* ---- v164：弹坑占位查询（原版 Board.cpp:415 GetCraterAt）----------------
 * CanPlantAt():2907 在墓碑判定之后、地形 / 水面 / 漂浮判定之前调
 * GetCraterAt()，命中即返回 PLANTING_NOT_ON_CRATER —— 所有玩家主动种植
 * 一律拒绝，连水生、荷叶和漂浮类也不行（那些分支排在更后面）。
 * 这里只答复「这格有没有还没淡完的坑」，拦截动作在 battle_actions_plant()。
 * 关卡预置 / 亡语接替 / 模仿者变身走 AddPlant，原版同样不查这一条。 */
int battle_world_crater_at(const Game *world, int row, int col) {
	if (!world || row < 0 || row >= MAX_ROWS || col < 0 || col >= COLS) return 0;
	for (int i = 0; i < CRATER_POOL_MAX; i++) {
		const Crater *cr = &world->craters[i];
		if (cr->used && cr->row == row && cr->col == col &&
		    !cr->no_block && cr->age < CRATER_LIFE_SEC) return 1;
	}
	return 0;
}

/* v190：僵尸亡语坑洞占格查询。
 *
 * 原作 TowerDefenseCellInstance 的种植检查：
 *     if (slot[type] is TowerDefenseCrater && !cfg.plantGridType.Contains(AIR)
 *                                       && !cfg.plantGridType.Contains(CRATER))
 *         return false;
 * 也就是坑洞占着 CRATER 槽，除「空中 / 允许种在坑里」的植物外都种不上。
 * 移植版没有 plantGridType 的 CRATER 分支，统一按「禁止种植」处理
 * （与毁灭菇弹坑的 battle_world_crater_at 同口径）—— 现有植物里没有
 * 允许种在坑上的，这个近似等价。 */
int battle_world_zcrater_at(const Game *world, int row, int col) {
	if (!world || row < 0 || row >= MAX_ROWS || col < 0 || col >= COLS) return 0;
	for (int i = 0; i < ZCR_POOL_MAX; i++) {
		const ZombieCrater *zc = &world->zcraters[i];
		if (zc->used && zc->row == row && zc->col == col &&
		    zc->age < ZCR_LIFE_SEC) return 1;
	}
	return 0;
}

/* v129：卡名 -> 编码。>0 是植物 type；<0 是魅惑僵尸卡，值为 -(ztype+1)。
 * 传送带 / 种子雨的卡池里混有 Zombie* 卡，不能再用「查不到植物就丢弃」。 */
static int packet_code_of_name(const char *name) {
    if (!name || !*name) return 0;
    for (int t = 0; t < TD_PLANT_COUNT; t++)
        if (!strcmp(TD_PLANTS[t].saveName, name)) return t + 1;
    const ChallengeZombieCard *zc = challenge_zombie_card(name);
    if (zc) return -(int)(td_zombie_find(zc->zombie) - TD_ZOMBIE_DEFS) - 1;
    return 0;
}

int battle_world_spawn_packet(Game *world, int plant_code, float x, float y, float lifetime) {
    int plant_type = plant_code, zt = 0;
    if (plant_code < 0) { zt = -plant_code; plant_type = 1; }
    if (!world || plant_type < 1 || plant_type > TD_PLANT_COUNT || lifetime <= 0.0f) return 0;
    for (int i = 0; i < PACKET_POOL_MAX; ++i) {
        Packet *pk = &world->packets[i];
        if (pk->used) continue;
        memset(pk, 0, sizeof(*pk));
        pk->used = 1; pk->plant_type = plant_type; pk->zombie_type = zt;
        pk->x = x; pk->y = y; pk->life = lifetime;
        return 1;
    }
    return 0;
}

/* Original rain feature: one attempt per interval, weighted by the number of
 * living same-name characters (falling/picked cards do not count). */
void battle_world_update_rain(Game *world, const TowerDefenseLevelConfig *level, float dt,
                              unsigned int (*random_uint)(void), float (*random_float)(float,float)) {
    if(!world || !level || !random_uint || !random_float || dt<=0) return;
    const RainLevelConfig *cfg=rain_level_config(level->name);
    if(!rain_level_supported(cfg)) return;
    float interval=cfg->interval>0.05f?cfg->interval:0.05f;
    world->packet_rain_timer+=dt;
    if(world->packet_rain_timer<interval) return;
    world->packet_rain_timer=fmodf(world->packet_rain_timer,interval);
    int counts[RAIN_MAX_PACKETS]={0}, types[RAIN_MAX_PACKETS]={0};
    for(int i=0;i<cfg->count;++i) types[i]=packet_code_of_name(cfg->packets[i].name);
    for(int row=0;row<world->rows && row<MAX_ROWS;++row)
        for(int col=0;col<COLS;++col)
            for(int slot=0;slot<TD_SLOT_COUNT;++slot) {
                const Plant *plant=&world->plants[row][col][slot];
                if(!plant->used) continue;
                for(int i=0;i<cfg->count;++i) if(plant->type==types[i]) ++counts[i];
            }
    int chosen=rain_select_packet(cfg->packets,counts,cfg->count,random_uint());
    if(chosen<0) return;
    int slot=-1;
    for(int i=0;i<PACKET_POOL_MAX;++i)if(!world->packets[i].used){slot=i;break;}
    if(slot<0)return;
    float left=W2SX(GRID_X), right=W2SX(GRID_X+(float)COLS*CELL_W);
    float top=GRID_Y+200.0f, bottom=(float)world->rows*CELL_H;
    if(bottom<top) bottom=top;
    float x=random_float(left,right), target=W2SY(random_float(top,bottom));
    if(!battle_world_spawn_packet(world,types[chosen],x,W2SY(GRID_Y-100.0f),cfg->lifetime>0.1f?cfg->lifetime:0.1f))return;
    world->packets[slot].fall_target_y=target;
    world->packets[slot].fall_speed=S(25.0f);
}

/* Conveyor uses the same one-use seed placement path as temporary cards.
 * No source pool entries are dropped: unsupported levels remain disabled. */

/* ---- 排山倒海（MiniGames_Level11_1..4）专属传送带规则 ----
 * 1) 卡槽（带子）里「可种植的植物」与「底座（花盆/荧光花盆/睡莲）」始终保持
 *    ≈2:1 比例：底座缺（含 0）先补底座，植物不足补植物（paishan_forced_name）。
 *    这样稳态出卡序列就是 POT,(PLANT,PLANT) 循环 = 2:1，一次性植物永远有底座可种。
 * 比例只统计「带子上的卡」(seed slots)，不统计已种到场上 / 预置的底座，
 * 否则 40 个预置花盆会把 pots 计数撑爆、带子再也不出花盆（正是原吐槽的成因）。 */

/* 统计「带子上」每种卡当前数量，写入 counts[0..pool_count)。 */
static void paishan_build_counts(const Game *world, int *counts) {
    for(int i=0;i<world->conveyor.pool_count;++i) {
        const char *name=world->conveyor.pool[i].name;
        int c=0;
        for(int j=1;j<=world->seed_count;++j)
            if(world->seeds[j].plant_type>0 && world->seeds[j].plant_type<=TD_PLANT_COUNT &&
               !strcmp(TD_PLANTS[world->seeds[j].plant_type-1].saveName,name))++c;
        counts[i]=c;
    }
}

/* 依据带子当前 counts 决定下一张该出「底座」还是「植物」，在对应类别的 pool
 * 子集里加权抽取；该类别暂时抽不出（全被压制）返回 NULL。 */
static const char *paishan_forced_name(const Game *world, const int *counts, unsigned rv) {
    int pots=0, plants=0;
    for(int i=0;i<world->conveyor.pool_count;++i) {
        if(conveyor_is_pot_name(world->conveyor.pool[i].name)) pots+=counts[i];
        else plants+=counts[i];
    }
    /* 目标 植物:底座 ≈ 2:1；底座缺（含 0）或植物已 ≥2 倍底座 -> 补底座，否则补植物。 */
    const char *cat = (pots==0 || plants >= 2*pots) ? "pot" : "plant";
    RainPacketConfig filt[CONVEYOR_MAX_POOL];
    int fcounts[CONVEYOR_MAX_POOL], fcount=0;
    for(int i=0;i<world->conveyor.pool_count;++i) {
        int is_pot=conveyor_is_pot_name(world->conveyor.pool[i].name);
        if((!strcmp(cat,"pot"))==is_pot) {
            filt[fcount]=world->conveyor.pool[i];
            fcounts[fcount]=counts[i];
            ++fcount;
        }
    }
    if(fcount==0)return 0;
    int idx=rain_select_packet(filt,fcounts,fcount,rv);
    return idx>=0 ? filt[idx].name : 0;
}

/* 传送带送出一张一次性卡（与下方常规路径内联逻辑一致）。 */
static void battle_world_conveyor_spawn_seed(Game *world, const char *name) {
    int code=packet_code_of_name(name);
    if(code==0)return;
    Seed *seed=&world->seeds[++world->seed_count];
    memset(seed,0,sizeof(*seed));seed->once=1;
    if(code>0) {
        seed->plant_type=code;
        /* Sun 传送带的卡仍为一次性卡，但原作要求支付该植物阳光。 */
        if(!strcmp(world->conveyor.config->type,"Sun"))
            seed->cost=seed->base_cost=TD_PLANTS[code-1].cost;
    } else {
        /* v129：传送带送出的魅惑僵尸卡，plant_type 只作占位。 */
        int zt=-code-1;
        seed->plant_type=1;
        seed->zombie_type=-code;
        float hp=(zt>=0 && zt<TD_ZOMBIE_DEF_COUNT)?TD_ZOMBIE_DEFS[zt].hp:200.0f;
        int c=(int)(50.0f+hp/20.0f); if(c>300)c=300;
        float cd=5.0f+hp/200.0f; if(cd>30.0f)cd=30.0f;
        seed->cd_max=cd;
        if(!strcmp(world->conveyor.config->type,"Sun"))seed->cost=seed->base_cost=c;
    }
    seed->belt_x=conveyor_belt_spawn_x();
}

/* v249（用户 2026-11-13）：传送带「紫卡出场门禁」。
 *
 * 忧郁菇投手 PlantGloompult 是紫卡（升级植物），必须站在合格底座上才种得
 * 下去（底座表见 gameplay/plant_behavior.c::s_upgrade_base[]）。用户对第二章
 * 最后一关 Level2_15 的口径是：传送带随机出普通大喷菇，而「忧郁菇投手在
 * 上面出的前提是，你有没种下的大喷菇」—— 带子上没有可用底座时就不再发
 * 投手，否则玩家只能看着它卡在带子上。
 *
 * 「没种下」直接看 seeds[]：落位后 plant_consume_card 会把这张卡从 seeds[]
 * 里搬走并 seed_count--，所以 seeds[1..seed_count] 天然就是「还没种下去」的
 * 卡。已种到场上的不参与判定，与用户口径一致。
 *
 * 条件不满足时不改 pool 本体：临时剔掉 Gloompult 后按剩余权重重抽一张
 * （下一拍它仍可能因为带子上有底座而被正常发出）。重抽不到就这一拍不发卡。 */
static int conveyor_belt_has_unplanted(const Game *world, const char *name) {
    for (int j = 1; j <= world->seed_count; ++j) {
        int t = world->seeds[j].plant_type;
        if (t <= 0 || t > TD_PLANT_COUNT) continue;
        if (!strcmp(TD_PLANTS[t - 1].saveName, name)) return 1;
    }
    return 0;
}

static const char *conveyor_gate_gloompult(Game *world, const char *name,
                                           const int *counts,
                                           unsigned int (*random_uint)(void)) {
    if (!name || strcmp(name, "PlantGloompult")) return name;
    /* 只对 Level2_15 生效：其它传送带关的卡池是杂交版原设计，不动。 */
    if (!g_level || !g_level->name || strcmp(g_level->name, "Level2_15")) return name;
    if (conveyor_belt_has_unplanted(world, "PlantFumeShroom")) return name;
    RainPacketConfig filt[CONVEYOR_MAX_POOL];
    int fcounts[CONVEYOR_MAX_POOL], fcount = 0;
    for (int i = 0; i < world->conveyor.pool_count && i < CONVEYOR_MAX_POOL; ++i) {
        if (!strcmp(world->conveyor.pool[i].name, "PlantGloompult")) continue;
        filt[fcount] = world->conveyor.pool[i];
        fcounts[fcount] = counts ? counts[i] : 0;
        ++fcount;
    }
    if (fcount <= 0) return 0;
    int idx = rain_select_packet(filt, fcounts, fcount, random_uint());
    return idx >= 0 ? filt[idx].name : 0;
}

/* v371（用户口径）：7-10（Level5_10）地刺花盆的出现权重 = 带子上「还没被
 * 种下」的卡数，火爆樱桃炸弹（PlantCherryBomb）与樱桃辣椒
 * （PlantJalaCherryBomb）除外。seeds[1..seed_count] 天然就是还没落位的卡
 * （plant_consume_card 落位后搬走并 seed_count--），与用户口径一致。
 * 只重抽当次结果，不动 pool 本体；并把地刺花盆的 min/max 倍率清零，让有效
 * 权重严格等于未种下卡数。 */
static const char *conveyor_gate_potspike(Game *world, const char *name,
                                          const int *counts,
                                          unsigned int (*random_uint)(void)) {
    if (!name || strcmp(name, "PlantPotSpike")) return name;
    if (!g_level || !g_level->name || strcmp(g_level->name, "Level5_10")) return name;
    int unplanted = 0;
    for (int j = 1; j <= world->seed_count; ++j) {
        int t = world->seeds[j].plant_type;
        if (t <= 0 || t > TD_PLANT_COUNT) continue;
        const char *sn = TD_PLANTS[t - 1].saveName;
        if (!strcmp(sn, "PlantJalaCherryBomb") || !strcmp(sn, "PlantCherryBomb")) continue;
        ++unplanted;
    }
    RainPacketConfig filt[CONVEYOR_MAX_POOL];
    int fcounts[CONVEYOR_MAX_POOL], fcount = 0;
    for (int i = 0; i < world->conveyor.pool_count && i < CONVEYOR_MAX_POOL; ++i) {
        filt[fcount] = world->conveyor.pool[i];
        fcounts[fcount] = counts ? counts[i] : 0;
        if (!strcmp(filt[fcount].name, "PlantPotSpike")) {
            filt[fcount].weight = unplanted;
            filt[fcount].min_count = -1;
            filt[fcount].min_multiplier = 0;
            filt[fcount].max_count = -1;
            filt[fcount].max_multiplier = 0;
        }
        ++fcount;
    }
    if (fcount <= 0) return 0;
    int idx = rain_select_packet(filt, fcounts, fcount, random_uint());
    return idx >= 0 ? filt[idx].name : 0;
}

/* ---- v381（用户口径）：7-30（Level6_15，FrontlawnNightThreePart 三段式地图：
 * 左 3 列瓦片（要花盆）/ 中 3 列水面（要莲叶）/ 右 3 列草地）--------------
 * 1) 传送带多给一张火焰南瓜壳（PlantPumpkinFire）：带子上 + 场上已种下的
 *    火焰南瓜壳总数 < 场上极寒冰瓜投手（PlantWinterMelonX）数量时补发一张，
 *    按「总数跟场上极寒投手数量保持一致」收敛。南瓜壳不在本关卡池里，
 *    只能由本门禁补发。
 * 2) 从第 5 波起（world->wave_idx 是已发波数，第 5 波进行中 == 5）：
 *    带子上的花盆数尽量 = 空余瓦片格数（瓦片层且整格无植物），
 *    带子上的莲叶数尽量 = 空余水面格数（水面层且整格无植物）。
 *    缺额先补（缺得多的一类优先），达标后从随机池里临时剔除多出来的
 *    花盆/莲叶，避免越屯越多。骄阳睡莲已从本关卡池移除，见
 *    td_conveyor_config.h 的 CONVEYOR_PACKETS_14。
 * 只影响 Level6_15 这一关；池子本体与节奏参数不动。 */
static int conveyor_l615_cell_empty(const Game *world, int row, int col) {
    for (int slot = 0; slot < TD_SLOT_COUNT; ++slot)
        if (world->plants[row][col][slot].used) return 0;
    return 1;
}

static const char *conveyor_l615_pick_slot(Game *world, const int *counts, int want_slot,
                                           unsigned int (*random_uint)(void)) {
    RainPacketConfig filt[CONVEYOR_MAX_POOL];
    int fcounts[CONVEYOR_MAX_POOL], n = 0;
    for (int i = 0; i < world->conveyor.pool_count && i < CONVEYOR_MAX_POOL; ++i) {
        int code = packet_code_of_name(world->conveyor.pool[i].name);
        if (code <= 0 || pb_slot_of(code) != want_slot) continue;
        filt[n] = world->conveyor.pool[i];
        fcounts[n] = counts ? counts[i] : 0;
        ++n;
    }
    if (n <= 0) return 0;
    int idx = rain_select_packet(filt, fcounts, n, random_uint());
    return idx >= 0 ? filt[idx].name : 0;
}

static const char *conveyor_gate_level6_15(Game *world, const char *name,
                                           const int *counts,
                                           unsigned int (*random_uint)(void)) {
    if (!g_level || !g_level->name || strcmp(g_level->name, "Level6_15")) return name;
    if (!world || world->rows <= 0) return name;
    int belt_pk = 0, belt_pot = 0, belt_lily = 0, field_pk = 0, field_ice = 0;
    for (int j = 1; j <= world->seed_count; ++j) {
        int t = world->seeds[j].plant_type;
        if (t <= 0 || t > TD_PLANT_COUNT) continue;
        const char *sn = TD_PLANTS[t - 1].saveName;
        if (!strcmp(sn, "PlantPumpkinFire")) ++belt_pk;
        else if (pb_slot_of(t) == TD_SLOT_POT) ++belt_pot;
        else if (pb_slot_of(t) == TD_SLOT_LILYPAD) ++belt_lily;
    }
    for (int r = 0; r < world->rows && r < MAX_ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            for (int s = 0; s < TD_SLOT_COUNT; ++s) {
                const Plant *p = &world->plants[r][c][s];
                if (!p->used || p->type <= 0 || p->type > TD_PLANT_COUNT) continue;
                const char *sn = TD_PLANTS[p->type - 1].saveName;
                if (!strcmp(sn, "PlantPumpkinFire")) ++field_pk;
                else if (!strcmp(sn, "PlantWinterMelonX")) ++field_ice;
            }
    /* 1) 火焰南瓜壳：带子 + 场上总数追场上极寒冰瓜投手数量。 */
    if (belt_pk + field_pk < field_ice) return "PlantPumpkinFire";
    /* 2) 第 5 波起才做花盆/莲叶配平。 */
    if (world->wave_idx < 5) return name;
    int tgt_pot = 0, tgt_lily = 0;
    for (int r = 0; r < world->rows && r < MAX_ROWS; ++r)
        for (int c = 0; c < COLS; ++c) {
            unsigned layers = (unsigned)battle_map_cell_layers(g_level, r, c);
            if (layers & MAP_LAYER_BRICK) {
                if (conveyor_l615_cell_empty(world, r, c)) ++tgt_pot;
            } else if (layers & MAP_LAYER_WATER) {
                if (conveyor_l615_cell_empty(world, r, c)) ++tgt_lily;
            }
        }
    int d_pot = tgt_pot - belt_pot, d_lily = tgt_lily - belt_lily;
    if (d_pot > 0 || d_lily > 0) {
        int first = (d_pot >= d_lily) ? TD_SLOT_POT : TD_SLOT_LILYPAD;
        const char *pick = conveyor_l615_pick_slot(world, counts, first, random_uint);
        if (!pick)
            pick = conveyor_l615_pick_slot(world, counts,
                     first == TD_SLOT_POT ? TD_SLOT_LILYPAD : TD_SLOT_POT, random_uint);
        if (pick) return pick;
    } else {
        /* 达标后不多给：抽到已经囤满的花盆/莲叶时，从去掉它们后的池里重抽。 */
        int code = packet_code_of_name(name);
        int slot = code > 0 ? pb_slot_of(code) : -1;
        if ((slot == TD_SLOT_POT && belt_pot >= tgt_pot) ||
            (slot == TD_SLOT_LILYPAD && belt_lily >= tgt_lily)) {
            RainPacketConfig filt[CONVEYOR_MAX_POOL];
            int fcounts[CONVEYOR_MAX_POOL], n = 0;
            for (int i = 0; i < world->conveyor.pool_count && i < CONVEYOR_MAX_POOL; ++i) {
                int ci = packet_code_of_name(world->conveyor.pool[i].name);
                int si = ci > 0 ? pb_slot_of(ci) : -1;
                if (si == TD_SLOT_POT && belt_pot >= tgt_pot) continue;
                if (si == TD_SLOT_LILYPAD && belt_lily >= tgt_lily) continue;
                filt[n] = world->conveyor.pool[i];
                fcounts[n] = counts ? counts[i] : 0;
                ++n;
            }
            if (n > 0) {
                int idx = rain_select_packet(filt, fcounts, n, random_uint());
                if (idx >= 0) name = filt[idx].name;
            }
        }
    }
    return name;
}

/* ---- v386（用户 2026-12-31）：宝藏岛 8-5（Level7_5）墓碑吞噬者出卡门禁 ----
 * 「让这个卡的数量和场上墓碑数相等（如果场上已经没有墓碑了，那就不会再出
 * 这个卡）。」生成表 CONVEYOR_PACKETS_18 里的 PlantGravebusterG（宝藏吞噬
 * 者，cost 88）是固定权重项，不管场上还有没有宝箱/符石都会随机送，带子上
 * 很容易囤一堆没处种的吞噬者。现在：抽到它时，先数场上活墓碑
 * （world->graves[].used）和带子上还没种下去的 GravebusterG，后者 >= 前者
 * 就把它临时剔出权重池重抽；场上没墓碑就永远不出。第 20 波的墓碑事件
 * （td_grave_events.h：RuneStones / RuneStonesLow / ChestCoin）补碑后，
 * 门禁按当帧墓碑数自动再放行。池子本体与节奏参数不动。
 * v396（用户 2026-12-31）：亡灵村 8-12（顺序表第 8 章第 12 关 = Level8_5，
 * UndeadVillageLawn，CONVEYOR_PACKETS_22 卡名是 PlantGravebuster，不带 G）
 * 传送带同样适用——墓碑吞噬者的数量只和场上墓碑相关，场上没有墓碑就不刷。
 * 卡名按前缀同时覆盖 PlantGravebuster / PlantGravebusterG 两个变体。 */
static int is_gravebuster_name(const char *name) {
    return name && !strncmp(name, "PlantGravebuster", 16);
}
static const char *conveyor_gate_gravebuster(Game *world, const char *name,
                                             const int *counts,
                                             unsigned int (*random_uint)(void)) {
    if (!is_gravebuster_name(name)) return name;
    if (!g_level || !g_level->name) return name;
    /* v396：8-5（宝藏岛 Level7_5）与 8-12（亡灵村 Level8_5）两关的传送带都走墓碑门禁。 */
    if (strcmp(g_level->name, "Level7_5") && strcmp(g_level->name, "Level8_5"))
        return name;
    if (!world) return name;
    int graves = 0;
    for (int i = 0; i < GRAVE_POOL_MAX; ++i)
        if (world->graves[i].used) ++graves;
    int belt = 0;
    for (int j = 1; j <= world->seed_count; ++j) {
        int t = world->seeds[j].plant_type;
        if (t <= 0 || t > TD_PLANT_COUNT) continue;
        if (is_gravebuster_name(TD_PLANTS[t - 1].saveName)) ++belt;
    }
    if (belt < graves) return name;
    RainPacketConfig filt[CONVEYOR_MAX_POOL];
    int fcounts[CONVEYOR_MAX_POOL], fcount = 0;
    for (int i = 0; i < world->conveyor.pool_count && i < CONVEYOR_MAX_POOL; ++i) {
        if (is_gravebuster_name(world->conveyor.pool[i].name)) continue;
        filt[fcount] = world->conveyor.pool[i];
        fcounts[fcount] = counts ? counts[i] : 0;
        ++fcount;
    }
    if (fcount <= 0) return 0;
    int idx = rain_select_packet(filt, fcounts, fcount, random_uint());
    return idx >= 0 ? filt[idx].name : 0;
}

void battle_world_update_conveyor(Game *world, float dt, unsigned int (*random_uint)(void)) {
    if(!world || !random_uint || !world->conveyor_active || !world->conveyor.config || dt<=0)return;
    /* v115：整条带子钉在 x=406 右侧（铲子 293..396 不再被压）。
     * v2026-11-09：卡改为紧挨排布（步进=卡宽44+1px间隙），从左沿 406 起排，
     * 10 张全落在底图 [399,875] 内；详见 battle_render.h 的 conveyor_belt_target。 */
    int belt_max = world->conveyor.config->max_count;
    for(int i=1;i<=world->seed_count;++i) {
        float target=conveyor_belt_target(i,belt_max);
        /* A checkpoint may retain the old off-belt spawn coordinate. */
        if(world->seeds[i].belt_x>conveyor_belt_spawn_x())
            world->seeds[i].belt_x=conveyor_belt_spawn_x();
        if(world->seeds[i].belt_x>target) {
            world->seeds[i].belt_x-=S(50.0f)*dt;
            if(world->seeds[i].belt_x<target)world->seeds[i].belt_x=target;
        }
    }
    int counts[CONVEYOR_MAX_POOL]={0};
    int is_paishan = level_is_paishan_daohai(g_level);
    double interval=conveyor_pending_interval(&world->conveyor,world->seed_count);
    int due=world->seed_count<belt_max && world->conveyor.timer+dt>=interval;
    if(due) {
        for(int i=0;i<world->conveyor.pool_count;++i) {
            const char *name=world->conveyor.pool[i].name;
            for(int row=0;row<world->rows && row<MAX_ROWS;++row)
                for(int col=0;col<COLS;++col)
                    for(int slot=0;slot<TD_SLOT_COUNT;++slot) {
                        const Plant *p=&world->plants[row][col][slot];
                        if(p->used && p->type>0 && p->type<=TD_PLANT_COUNT && !strcmp(TD_PLANTS[p->type-1].saveName,name))++counts[i];
                    }
            for(int j=1;j<=world->seed_count;++j)
                if(world->seeds[j].plant_type>0 && world->seeds[j].plant_type<=TD_PLANT_COUNT &&
                   !strcmp(TD_PLANTS[world->seeds[j].plant_type-1].saveName,name))++counts[i];
        }
    }
    const char *name=conveyor_advance(&world->conveyor,dt,world->seed_count,counts,
                                      due ? random_uint() : 0);
    if(!name)return;
    /* 排山倒海：用 2:1 比例校正本次出卡（counts 已建好，且只统计带子） */
    if(is_paishan) {
        paishan_build_counts(world, counts);
        const char *forced=paishan_forced_name(world,counts,random_uint());
        if(forced) name=forced;
    }
    /* v249：忧郁菇投手出场门禁（见 conveyor_gate_gloompult）。 */
    name=conveyor_gate_gloompult(world,name,counts,random_uint);
    /* v371：7-10 地刺花盆动态权重（见 conveyor_gate_potspike）。 */
    name=conveyor_gate_potspike(world,name,counts,random_uint);
    if(!name)return;
    /* v381：7-30 火焰南瓜壳 / 花盆 / 莲叶配平（见 conveyor_gate_level6_15）。 */
    name=conveyor_gate_level6_15(world,name,counts,random_uint);
    if(!name)return;
    /* v386：宝藏岛 8-5 墓碑吞噬者出卡门禁；v396 扩展到亡灵村 8-12。 */
    name=conveyor_gate_gravebuster(world,name,counts,random_uint);
    if(!name)return;
    battle_world_conveyor_spawn_seed(world,name);
}

void battle_world_update_sky(Game *world, const TowerDefenseLevelConfig *level, float dt, float *sky_timer, float (*random_float)(float,float)) {
	/* v133：胜利结算期间连计时器都不推进，避免 sky_timer 攒过一整个周期后
	 * 在下一关/重开时立刻吐出一颗阳光。battle_tick 里也已限定 was_playing。 */
	if (!battle_world_drops_enabled(world)) return;
	/* --- 天空阳光 --- */
	/* v129：VampireMapVampire.tres 的 useSunFall=false，吸血鬼关不掉天空阳光。 */
	if (level->sunManager.open && battle_map_sun_fall(level)) {
		(*sky_timer) += dt;
		if ((*sky_timer) > level->sunManager.spawnInterval) {
			(*sky_timer) = 0;
			/* MovingMethod == "Land"：从天而降，落到草坪上。
			 * 天空阳光面值封顶 SKY_SUN_VALUE(25)（项目要求 2026-11-07）：
			 * 杂交版多数关 spawnNum=50，还原成原版 PvZ 的 25，与向日葵同值、
			 * 同视觉大小；配 25/15 的关不受影响。改在此消费点而非关卡数据表，
			 * 因为 td_levels_data.h 由 gen_levels.py 自动生成（勿手改）。 */
			int sky_sun = (int)level->sunManager.spawnNum;
			if (sky_sun > SKY_SUN_VALUE) sky_sun = SKY_SUN_VALUE;
			battle_world_spawn_sky_sun(world, random_float(W2SX(GRID_X) + 20.0f, LAWN_RIGHT_S - 40.0f), -30.0f,
					sky_sun);
		}
	}

}

void battle_world_update_cooldowns(Game *world, float dt) {
	/* --- 冷却 ---
	 * v305：全项目唯一的时间递减点。灵感菇是唯一一张「CD 不靠时间走」的卡，
	 * 只能由 insp_collect() 按发现灵感的次数减；这里必须跳过它。 */
	for (int i = 1; i < P_KIND_COUNT; i++) {
		if (seed_is_lamp(world, i)) continue;
		if (world->seeds[i].cd > 0) world->seeds[i].cd -= dt;
	}

}

void battle_world_update_mowers(Game *world, float dt) {
	/* --- 割草机 --- */
	for (int r = 0; r < ROWS; r++) {
		if (!world->mower_running[r]) continue;
		world->mower_x[r] += 520.0f * dt;
        if(world->mower_type[r]==MOWER_LAND && world->mower_x[r]>=LAWN_LEFT_S){
            int c=terrain_point_grid_col(r,world->mower_x[r]);
            if(c>=0&&c<COLS&&battle_map_cell_is_water(g_level,r,c)){
                for(int i=0;i<IMPACT_POOL_MAX;i++)if(!world->impacts[i].kind){
                    world->impacts[i]=(ImpactVisual){world->mower_x[r],cell_foot(r),0.0f,IMPACT_SPLASH,WATER_SPLASH_SEC};break;}
                audio_sfx_play("ZombieEnteringWater");
                world->mower_running[r]=world->mower_alive[r]=0;continue;
            }
        }
		for (int i = 0; i < ZOMBIE_COUNT; i++) {
			Zombie *z = &world->zombies[i];
			if (!z->used || z->air) continue;    /* 割草机贴着地面扫 */
			if (z->row == r && fabsf(z->x - world->mower_x[r]) < 46.0f) z->hp = -1;
		}
		/* v122：原作 TowerDefenseMower.cs:236 到 config.edge.Z（地图/画面
		 * 右缘 1100）才 Destroy。旧实现在 LAWN_RIGHT_S + 20（前院 ≈933）
		 * 就把推车抹掉，屏幕右缘是 960 —— 车还有大半截在画面里。
		 * 与友军僵尸共用 battle_offscreen_right_limit()，完全出屏才收。 */
		if (world->mower_x[r] > battle_offscreen_right_limit()) {
			world->mower_running[r] = 0;
			world->mower_alive[r] = 0;
			world->mower_x[r] = W2SX(MOWER_WORLD_X);
		}
	}

}

/* Keep the update order unchanged: timers, suns, card pickups, coin magnets,
 * then coins. In particular, magnets must claim coins before auto collection. */
static void pickup_timers_tick(Game *world, float dt) {
	/* v305：爆发三段演出的计时，逻辑层递减、渲染层只读。 */
	if (world->insp_flash_t > 0.0f) {
		world->insp_flash_t -= dt;
		if (world->insp_flash_t < 0.0f) world->insp_flash_t = 0.0f;
	}
	if (world->insp_shake_t > 0.0f) {
		world->insp_shake_t -= dt;
		if (world->insp_shake_t < 0.0f) world->insp_shake_t = 0.0f;
	}
	if (world->insp_swap_t > 0.0f) {
		world->insp_swap_t -= dt;
		if (world->insp_swap_t < 0.0f) world->insp_swap_t = 0.0f;
	}
	/* v215：商店「自动收集阳光」的全局冷却，整场共用一份。 */
	if (world->sun_auto_cd > 0.0f) {
		world->sun_auto_cd -= dt;
		if (world->sun_auto_cd < 0.0f) world->sun_auto_cd = 0.0f;
	}
}

static void magic_sun_purify(Game *world, const Sun *sun) {
    int row, col;
    if (!grid_cell_at_screen(world, (int)sun->fly_x0, (int)sun->fly_y0, &row, &col)) return;
    for (int r = row - 1; r <= row + 1; ++r) {
        if (r < 0 || r >= world->rows) continue;
        for (int c = col - 1; c <= col + 1; ++c) {
            if (c < 0 || c >= world->cols) continue;
            int ladder = 0;
            for (int slot = 0; slot < TD_SLOT_COUNT; ++slot) {
                const Plant *p = &world->plants[r][c][slot];
                if (p->used && p->hp > 0.0f && p->ladder) ladder = 1;
            }
            for (int slot = 0; slot < TD_SLOT_COUNT; ++slot) {
                Plant *p = &world->plants[r][c][slot];
                if (!p->used || p->hp <= 0.0f) continue;
                if (!(ladder || p->freeze > 0.0f || p->cold_t > 0.0f || p->cold_weak_t > 0.0f ||
                      p->attack_slow_t > 0.0f || p->asleep || p->hypno_sleep ||
                      p->night_frost_t > 0.0f || p->night_frost_t == NIGHT_FROST_FROZEN ||
                      p->local_frost_t > 0.0f)) continue;
                p->ladder = 0;
                p->freeze = p->cold_t = p->cold_weak_t = p->attack_slow_t = 0.0f;
                p->night_frost_t = p->night_frost_damage_t = p->local_frost_t = 0.0f;
                if (p->asleep || p->hypno_sleep) p->wake_t = 0.75f;
                p->asleep = p->hypno_sleep = 0;
                p->hp = fminf(p->max_hp, p->hp + 0.1f * p->max_hp);
                battle_world_spawn_sun(world, terrain_cell_cx(r, c), cell_cy(r) - S(10.0f), 25);
            }
        }
    }
}

static void pickup_suns_tick(Game *world, float dt, int freeze_life) {
	/* --- 阳光 --- */
	for (int i = 0; i < SUN_POOL_MAX; i++) {
		Sun *s = &world->suns[i];
		if (!s->used) continue;
		if (s->flying) {
			if (s->special_kind == SUN_SPECIAL_MAGIC && s->fly_t == 0.0f && dt > 0.0f && world->state == ST_PLAY)
				magic_sun_purify(world, s);
			/* v114 拾取飞行动画：从拾取点飞向阳光卡槽图标中心，到达即入账消失。
			 * 用 ease-out 让接近目标时减速，视觉上「吸进卡槽」。 */
			s->fly_t += dt * 4.0f;   /* 约 0.25 秒飞完，够快又看得清 */
			if (s->fly_t >= 1.0f) s->fly_t = 1.0f;
			float t = s->fly_t;
			float ease = 1.0f - (1.0f - t) * (1.0f - t);
			/* v303：科技阳光飞向卡槽第一张卡，普通阳光飞向阳光栏图标。
			 * v305：灵感飞到**灵感菇自己那张卡槽**的中心（不是阳光槽）。 */
			float tx, ty;
			if (s->insp) {
				int slot = insp_find_lamp_slot(world);
				if (slot <= 0) slot = 1;
				tx = battle_card_x(world, slot) + battle_card_width(world) * 0.5f;
				ty = battle_card_y(world, slot) + battle_card_height(world) * 0.5f;
			} else {
				tx = s->special_kind == SUN_SPECIAL_TECH ? TECH_SUN_BAR_X : sun_icon_cx(world->conveyor_active);
				ty = s->special_kind == SUN_SPECIAL_TECH ? TECH_SUN_BAR_Y : SUN_BAR_ICON_CY;
			}
			s->x = s->fly_x0 + (tx - s->fly_x0) * ease;
			s->y = s->fly_y0 + (ty - s->fly_y0) * ease;
			if (t >= 1.0f) {
				/* v305：灵感不加阳光 —— 到账就是「发现一次灵感」。
				 * v303：科技阳光不进阳光栏，而是加进卡槽降价池。 */
				if (s->insp) insp_collect(world);
				else if (s->special_kind == SUN_SPECIAL_TECH) world->tech_discount += s->value;
				else world->sun += s->value;
				s->used = 0;
				s->flying = 0;
			}
			continue;
		}
		if (s->special_kind != SUN_SPECIAL_MAGIC && s->y < cell_cy(3) && !s->sucked) s->y += s->vy * dt;
		if (!freeze_life) {
			s->life -= dt;
			if (s->life <= 0) {
                if (s->special_kind == SUN_SPECIAL_MAGIC && (world->shop_features & SHOP_SUN_COLLECT)) {
                    s->flying = 1;
                    s->fly_t = 0.0f;
                    s->fly_x0 = s->x;
                    s->fly_y0 = s->y;
                } else s->used = 0;
            }
		}
	}

	/* --- v215 商店「自动收集阳光」：整场共用节奏，一次只拉一枚（v275 起 10 秒）---
	 * 旧行为是每枚阳光在生成 0.5s 后各自飞走（全图秒收）。现在由
	 * Game.sun_auto_cd 收口；只挑**已经落地**的那枚，不从半空抢走 ——
	 * 骄阳豌豆射手要求阳光落地满 1 秒才吸收（battle_plants.c::
	 * sunpea_wake_tick），从空中抢会直接毁掉那条唤醒路径。
	 * 挑「剩余寿命最短」的一枚，避免快过期的排在队尾白烂掉。 */
	if ((world->shop_features & SHOP_SUN_COLLECT) && world->sun_auto_cd <= 0.0f) {
		Sun *best = NULL;
		for (int i = 0; i < SUN_POOL_MAX; i++) {
			Sun *s = &world->suns[i];
			if (!s->used || s->flying || s->insp || s->special_kind == SUN_SPECIAL_MAGIC) continue;  /* v305：灵感只认手动点击 */
			if (s->auto_collect_timer < 0.0f) continue;  /* 商店未买 / 被骄阳射手锁定 */
			if (s->y < cell_cy(3)) continue;             /* 只收已落地的 */
			if (!best || s->life < best->life) best = s;
		}
		if (best) {
			/* 与手动拾取同视觉：也是飞向卡槽再入账。 */
			best->flying = 1;
			best->fly_t = 0.0f;
			best->fly_x0 = best->x;
			best->fly_y0 = best->y;
			world->sun_auto_cd = SUN_AUTO_SEC;
		}
	}

}

static void pickup_packets_tick(Game *world, float dt) {
	/* --- v38 免费种子卡拾取物（aliveTime=15s）--- */
	for (int i = 0; i < PACKET_POOL_MAX; i++) {
		Packet *pk = &world->packets[i];
		if (!pk->used) continue;
        if(pk->fall_speed>0.0f && pk->y<pk->fall_target_y) {
            pk->y+=pk->fall_speed*dt;
            if(pk->y>=pk->fall_target_y){pk->y=pk->fall_target_y;pk->fall_speed=0.0f;}
        }
        /* 原作计时继续；到期时仅保留当前选中的卡，取消选择后移除。 */
		pk->life -= dt;
		if (pk->life <= 0 && world->selected_packet != i+1) pk->used = 0;
	}

}

static int pickup_magnets_tick(Game *world, float dt) {
	/* --- v122 吸金磁（原作 MagnetCoinComponent）---
	 * MagnetCoinComponent.cs:41-57 的默认值：magnetTime=5s（两次吸取的冷却）、
	 * magnetNum=-1（一次不限数量）、pullSpeed=5（每帧 Position.Lerp(目标, 5*dt)）、
	 * collectDistance=10（进这个距离就算到手）。:246-268 CanCoinDraw 要求
	 * timer>=magnetTime 且场上存在可吸的币；:270-300 CoinDraw 把币从 Coin 组里
	 * 摘出来放进 coinList，之后每个物理帧往 posMarker 插值拉。
	 * 移植版把「被拉」记成 Coin.flying=3，目标格记在 mag_* 上。
	 *
	 * 哪些植物有 MagnetCoinComponent：反编译里 Cover/GoldMagnet（吸金磁）和
	 * Chapter6/MariGoldMagnet（金盏吸金磁）两株的 ComponentSet 都引用了
	 * MagnetCoinComponentDefinition，所以两株都会吸。
	 *
	 * magnet_active 同时决定「自动收金币」要不要让路：吸金磁在场时币归她
	 * （等 5s 周期或手动点），否则买了商店自动收的玩家会看到币在 0.5s 就被
	 * 收走，吸金磁几乎吸不到任何东西。 */
	int magnet_active = 0;
	for (int r = 0; r < world->rows && r < MAX_ROWS; ++r)
		for (int col = 0; col < COLS; ++col)
			for (int sl = 0; sl < TD_SLOT_COUNT; ++sl) {
				Plant *p = &world->plants[r][col][sl];
				if (!p->used || !battle_world_is_coin_magnet(p->type)) continue;
				magnet_active = 1;
				/* v312：冷却按株取（坚果存钱罐 2.8 秒，其余 5 秒）。 */
				float mag_iv = battle_world_coin_magnet_interval(p->type);
				if (p->coin_magnet_timer < mag_iv) {
					p->coin_magnet_timer += dt;
					if (p->coin_magnet_timer > mag_iv)
						p->coin_magnet_timer = mag_iv;
				}
				if (p->coin_magnet_timer < mag_iv) continue;
				int captured = 0;
				for (int i = 0; i < COIN_POOL_MAX; i++) {
					Coin *c = &world->coins[i];
					if (!c->used || c->flying) continue;
					/* v201：吸金磁只吸钱。巧克力 / 禅境盆栽不是硬币，
					 * 原作 MagnetCoinComponent 的 CanCoinDraw 也只认
					 * Coin 组里的节点，不能把这些道具拉过来「吃掉」。 */
					if (!coin_kind_is_money(c->kind)) continue;
					c->flying = 3;
					c->mag_row = r; c->mag_col = col; c->mag_slot = sl;
					captured++;
				}
				if (captured) {
					p->coin_magnet_timer = 0.0f;   /* :293 timer = 0f */
					/* v312 坚果存钱罐：每吸到一枚币回 1% 上限血
					 * （用户 2026-11-16：「每吸一次钱可以恢复 1% 血量」）。
					 * 吸不到币的那一轮不进这里，所以干等不回血。 */
					if (!strcmp(TD_PLANTS[p->type - 1].saveName, "PlantMoneyNut")) {
						p->hp += p->max_hp * 0.01f * (float)captured;
						if (p->hp > p->max_hp) p->hp = p->max_hp;
					}
				}
			}

	return magnet_active;
}

static void pickup_coins_tick(Game *world, float dt, int freeze_life, int magnet_active) {
	/* --- v74 / v118-v119 金币/钻石：点击后飞向钱袋，到达才入账 ---
	 * 时长与缓动来自杂交版反编译 TowerDefenseCoinBase.Collection()：
	 *   :504 TweenMethod(0→1, 1.0) → 飞行 1 秒；
	 *   :493/494 EASE_OUT(1) + TRANS_CUBIC(7) → ease = 1-(1-t)^3；
	 *   :569 飞行结束才 HandleCollectedValue / AddCoin；
	 *   :575 之后 modulate:a→0 淡出 0.25 秒再 Destroy（这里用 flying=2）。
	 * 飞行期间绝不写账——钱袋此刻显示的是「已有的钱」。 */
	for (int i = 0; i < COIN_POOL_MAX; i++) {
		Coin *c = &world->coins[i];
		if (!c->used) continue;
		if (c->flying == 2) {
			/* 已到账，只剩金币本体在钱袋里淡出（原作的 fade tween）。 */
			c->fly_t += dt / COIN_HUD_FADE_SEC;
			if (c->fly_t >= 1.0f) { c->used = 0; c->flying = 0; }
			continue;
		}
		if (c->flying == 3) {
			/* v122：被吸金磁拉着飞向那株植物（不是钱袋）。原作用
			 *   GlobalPosition = GlobalPosition.Lerp(posMarker, pullSpeed*dt)
			 * 每帧插值（指数逼近），进 collectDistance(10) 就播 pickAudio
			 * 并入账。这里保留同一套节奏，到达后转 flying=2 原地淡出 0.25s。 */
			Plant *mp = &world->plants[c->mag_row][c->mag_col][c->mag_slot];
			if (!mp->used || !battle_world_is_coin_magnet(mp->type)) {
				/* 吸金磁没了：放回场上继续待拾取，币不会凭空消失。 */
				c->flying = 0;
				continue;
			}
			/* 目标 = 植物格中心、格底上方 34 世界单位（约胸口高度）。
			 * grid_plant_cx 第二参是 **span（占地格数）**不是槽位，吸金磁单格传 1。 */
			float tx = grid_plant_cx(c->mag_col, 1);
			float ty = cell_bottom(c->mag_row) - S(34.0f);
			float k = COIN_MAGNET_PULL_SPEED * dt;
			if (k > 1.0f) k = 1.0f;
			c->x += (tx - c->x) * k;
			c->y += (ty - c->y) * k;
			float dx = tx - c->x, dy = ty - c->y;
			if (dx * dx + dy * dy <= COIN_MAGNET_COLLECT_DIST * COIN_MAGNET_COLLECT_DIST) {
				/* v201：统一入账（钱 / 巧克力 / 禅境盆栽三套规则都在这里分派） */
				battle_world_grant_coin(world, c);
				/* 原作 MagnetCoinComponent.cs:249-252 先播 pickAudio 再
				 * OnCoinGet -> CoinGet -> Collection()（Collection 自己还会
				 * 再播一次，这里只播一次避免叠音）。钻石有独立音效。 */
				audio_sfx_play(coin_pick_audio(c->kind));   /* v201：非币类播 Prize */
				c->flying = 2;
				c->fly_t = 0.0f;
			}
			continue;
		}
		if (c->flying == 1) {
			c->fly_t += dt / COIN_HUD_FLY_SEC;
			if (c->fly_t >= 1.0f) c->fly_t = 1.0f;
			float t = c->fly_t;
			float u = 1.0f - t;
			float ease = 1.0f - u * u * u;   /* cubic ease-out，对齐 Godot Tween */
			c->x = c->fly_x0 + (COIN_HUD_TARGET_X - c->fly_x0) * ease;
			c->y = c->fly_y0 + (COIN_HUD_TARGET_Y - c->fly_y0) * ease;
			/* v125：入账与「钱飞进钱袋」同帧（见 coin_hud.h 的 ARRIVE_R）。 */
			float adx = COIN_HUD_TARGET_X - c->x;
			float ady = COIN_HUD_TARGET_Y - c->y;
			if (t >= 1.0f ||
			    adx * adx + ady * ady <= COIN_HUD_ARRIVE_R * COIN_HUD_ARRIVE_R) {
				c->x = COIN_HUD_TARGET_X;
				c->y = COIN_HUD_TARGET_Y;
				/* v201：统一入账（钱 / 巧克力 / 禅境盆栽三套规则都在这里分派） */
				battle_world_grant_coin(world, c);
				c->flying = 2;      /* 停在 (554,524) 淡出，不再入账 */
				c->fly_t = 0.0f;
			}
			continue;
		}
		if(world->state == ST_PLAY &&
		   c->auto_collect_timer>=0.0f && !magnet_active
		   && (c->auto_collect_timer-=dt)<=0.0f) {
			/* 商店「自动收集金币」也走同一段飞行，不再凭空入账。
			 * v122：场上有吸金磁时让路给她的 5s 吸取（见上方 magnet_active）。 */
			c->flying = 1;
			c->fly_t = 0.0f;
			c->fly_x0 = c->x;
			c->fly_y0 = c->y;
			continue;
		}
		c->vy += 400.0f * dt;          /* 重力（屏幕 px/s²） */
		c->y += c->vy * dt;
		/* 落到本格草坪面上（近似固定高度，比阳光落点低一格） */
		float floor_y = cell_cy(3) + 20.0f;
		if (c->y >= floor_y) { c->y = floor_y; c->vy = 0.0f; }
		if (!freeze_life) {
			c->life -= dt;
			if (c->life <= 0) {
                if(coin_kind_is_money(c->kind))achievements_battle_coin(0);
                c->used = 0;
            }
		}
	}
}

void battle_world_update_pickups(Game *world, float dt) {
    if (world && world->state == ST_LOSE) {
        pickup_suns_tick(world, dt, 1);
        pickup_coins_tick(world, dt, 1, 0);
        return;
    }
	/* v133：胜利到点下奖励之间可能隔很久，已有掉落物不能自己过期消失 ——
	 * 它们要留到玩家点奖励的那一帧被统一收走。飞行 / 商店自动收集 /
	 * 吸金磁仍照常推进，只冻结「存活寿命」这一项。 */
	int freeze_life = world && world->state == ST_WIN;
	pickup_timers_tick(world, dt);
	pickup_suns_tick(world, dt, freeze_life);
	pickup_packets_tick(world, dt);
	int magnet_active = world->state == ST_PLAY && pickup_magnets_tick(world, dt);
	pickup_coins_tick(world, dt, freeze_life, magnet_active);

}

/* 结算只启动阳光回收。钱币与礼物留给前屏；此前已开始的收集不撤销。 */
void battle_world_collect_end_pickups(Game *world) {
	if (!world) return;
	int any_sun = 0;
	for (int i = 0; i < SUN_POOL_MAX; i++) {
		Sun *s = &world->suns[i];
		if (!s->used || s->flying) continue;
		/* v305：灵感不是阳光，胜利结算时直接收掉，别让它飞进卡槽触发爆发。 */
		if (s->insp) { s->used = 0; continue; }
		s->flying = 1;
		s->fly_t = 0.0f;
		s->fly_x0 = s->x;
		s->fly_y0 = s->y;
		any_sun = 1;
	}
	if (any_sun) audio_sfx_play_pick("Sun", 4);
}

void battle_world_update_result(Game *world, const TowerDefenseLevelConfig *level) {
	/* v165 砸罐子 / 破罐者：胜利条件是「罐子全砸开 + 僵尸全清掉」。
	 * 原作 TowerDefenseBattleProcessVase.CheckFinal() 先查
	 * characterRegistry.GetVaseCount() 与 "Vase" 组节点数为 0，再确认植物
	 * 阵营里没有可算作目标的僵尸，才 TryFinish()。这些关 waveCount = 0，
	 * 若走下面的默认判定会开局即通关，所以必须先返回。 */
	if (vase_is_mode(level->name)) {
		if (vase_win(world)) {
			/* v287：破罐者·无尽清完一轮只是过了一波，不能判胜 ——
			 * 照原版 ScaryPotter ENDLESS 原地换一盘新的继续打。 */
			if (vase_endless(world)) vase_next_stage(world);
			else world->state = ST_WIN;
		}
		return;
	}
	/* v193 我是僵尸：原作 CheckFinal() 吃光每行脑子即胜；CheckFail() 买不起
	 * 任何一张卡 + 场上僵尸全灭即负。waveCount=0，必须整段让出默认判定，
	 * 否则开局第一帧就会按「终波 + 清场」判通关。 */
	if (izm_is_mode(level->name)) {
		if (izm_win(world)) {
			/* v274：无尽关吃光一轮只是「过了一波」，不能判胜 ——
			 * 照原版 I,Zombie Endless 原地换一盘新的继续打。 */
			if (izm_endless(world)) izm_next_stage(world);
			else world->state = ST_WIN;
		} else if (izm_check_fail(world)) {
			world->state = ST_LOSE;
			world->end_timer = 0.0f;
		}
		return;
	}
	/* v159：观星 / 看星星 —— 胜利条件换成「把星星拼成 checkList 的图案」。
	 * 原作 FreshGround() 要所有 check 满足才 TryFinish()，波次打完并不算赢；
	 * OnWaveReachFinal() 还会把波次回卷（见 battle_wave.c）。所以观星关必须
	 * 把默认的「终波 + 清场」判定整个让出去，否则玩家什么都不种，也会在
	 * 最后一波清场时自动通关。 */
	const LookStarLevel *ls = lookstar_level(level->name);
	if (ls) {
		if (lookstar_complete(world, ls)) world->state = ST_WIN;
		return;
	}
	/* v166 生存无尽档：原作没有胜利结算，末波清空后由 battle_wave.c 回卷循环
	 * （g_surv_loop++ / wave_idx 归 0 / 难度递增）。这里必须显式放行：只要
	 * 「末波清空」与「回卷」之间有一帧 wave_idx 仍 >= waveCount，下面默认判定
	 * 就会把无尽档当普通关判通关、直接结束。非无尽档不受影响，照常判胜。 */
	if (battle_survival_active_for(level) && battle_survival_is_endless()) return;
	/* --- 胜利 --- */
	if (world->wave_idx >= level_wave_manager(level)->waveCount && world->zombie_alive_count == 0) world->state = ST_WIN;
}

