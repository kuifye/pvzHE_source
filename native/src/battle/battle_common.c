/* 共享的索引/校验 helper 实现。详见 battle_common.h。 */
#include <math.h>         /* fabsf */
#include "battle_common.h"
#include "battle_map.h"   /* battle_map_row_count */
#include "battle_internal.h"  /* v132：g.wave_row_mask */

const TowerDefensePlantRow *pdef(int type) {
	if (type <= 0 || type > TD_PLANT_COUNT) return &TD_PLANTS[0];
	return &TD_PLANTS[type - 1];
}

const TowerDefenseZombieDef *zdef_of(int type) {
	/* 越界兜底也要落回普通僵尸，不能是 DEFS[0]——第 0 条是 ZombieAngel，
	 * 那是空中单位（会飞、600 血），兜底成它比兜底成普通僵尸更离谱。 */
	if (type < 0 || type >= TD_ZOMBIE_DEF_COUNT)
		return td_zombie_find("ZombieNormal");
	return &TD_ZOMBIE_DEFS[type];
}

const TowerDefenseZombieDef *zdef(const Zombie *z) {
	return zdef_of(z ? z->type : 0);
}

int ztype_by_name(const char *name) {
	/* v129：与 td_zombie_find 共用别名解析；查不到时落到 ZombieNormal
	 * 的索引，而不是 0（TD_ZOMBIE_DEFS[0] 是空中单位 ZombieAngel）。 */
	return (int)(td_zombie_find(name) - TD_ZOMBIE_DEFS);
}

int line_ok(const TowerDefenseLevelConfig *level, int row) {
	/* 行数由地图决定（前院 5 行 / 后院 6 行…），不再写死常量。 */
	int rc = battle_map_row_count(level);
	if (row < 0 || row >= rc) return 0;
	if (!level) return 1;
	/* v132：LineUseSet 波次事件的行开关，与关卡自带 lineMask 相与。 */
	if (g.wave_row_mask && row < 31 && !((g.wave_row_mask >> row) & 1)) return 0;
	unsigned m = level->lineMask;
	if (m == 0) return 1;
	/* 关卡 lineMask 按 5 行烘焙；6 行地图多出来的高位行默认可用，避免第 6 行被锁死。 */
	int bits = 0; unsigned mm = m; while (mm) { bits++; mm >>= 1; }
	if (rc > 5 && row >= bits) return 1;
	if (row >= 31) return 1;
	return (m >> row) & 1;
}

/* v279 的爆炸命中框实现放在 battle_zombies.c（那里已经连着 zombie_sprite.c，
 * host probe 也把两个 .c 一起编译，不必在这里多引一份精灵依赖）。 */

float sun_visual_scale(int value) {
	/* 价值越小阳光越小，负价值（少数关卡的负阳光机制）取绝对值。 */
	float s = fabsf((float)value) / (float)SUN_BASE_VALUE;
	s *= SUN_VISUAL_BOOST;   /* 全局放大 50%（见 SUN_VISUAL_BOOST 注释） */
	if (s > SUN_MAX_SCALE) s = SUN_MAX_SCALE;
	if (s <= 0.0f) s = 0.001f;   /* 绝不画成 0 像素，否则整颗阳光凭空消失 */
	return s;
}
