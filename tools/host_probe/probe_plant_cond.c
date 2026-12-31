/* 宿主探针：种植落点判定自检（不需要 PSV）。
 *
 * 编译（在仓库根目录）：
 *   mkdir -p /tmp/hostinc && printf '#ifndef VITA2D_H\n#define VITA2D_H\ntypedef struct vita2d_texture vita2d_texture;\n#endif\n' > /tmp/hostinc/vita2d.h
 *   gcc -O0 -ffunction-sections -Wl,--gc-sections -o /tmp/probe_cond \
 *       tools/host_probe/probe_plant_cond.c native/src/gameplay/plant_behavior.c \
 *       native/src/battle/battle_map.c \
 *       -I native/src -I native/src/orig -I native/src/battle \
 *       -I native/src/gameplay -I native/src/rendering -I native/src/animation -I /tmp/hostinc
 *
 * 作用：v79 把「能不能种在这格」的规则全部收进 pb_can_place()，本探针就是它的
 * 规格书——每条断言都对应原作一个可观察行为，锁住三处实机问题：
 *   bug 1  水面「莲叶 + 陆生植物」之后还能再塞一个香蒲（两者本该同占主位）
 *   bug 2  水面上的水生植物套不上南瓜壳（壳不看地形，只看有没有宿主）
 *   v83    墓碑格一刀切拒绝种植，导致清墓碑家族永远种不上去、障碍永久占格
 */
#include <stdio.h>
#include <string.h>

#include "plant_behavior.h"
#include "battle_map.h"
#include "orig/td_preplant.h"

#define OCC(s) (1u << (s))
#define L_GRASS (MAP_LAYER_GROUND | MAP_LAYER_AIR)
#define L_WATER (MAP_LAYER_WATER | MAP_LAYER_AIR)
#define L_ROOF  (MAP_LAYER_BRICK | MAP_LAYER_AIR)

static const char *slot_name(int slot) {
	switch (slot) {
	case TD_SLOT_GROUND:   return "GROUND";
	case TD_SLOT_AIR:      return "AIR";
	case TD_SLOT_POT:      return "POT";
	case TD_SLOT_LILYPAD:  return "LILYPAD";
	case TD_SLOT_WATER:    return "WATER";
	case TD_SLOT_SURROUND: return "SURROUND";
	default:               return "?";
	}
}

static int bad;

/* 一条断言：给定格子状态，type 应/不应能种。blocked = 该格有占格障碍。 */
static void check_ex(const char *plant, unsigned cond, unsigned layers,
                     unsigned occ, int blocked, int want, const char *why) {
	int t = pb_type_of_name(plant);
	if (t <= 0) { printf("  %-22s 找不到类型 (%s)\n", plant, why); bad++; return; }
	PBCellState st = { cond, layers, occ, blocked };
	int got = pb_can_place(t, &st);
	printf("  %-24s cond=0x%02x occ=0x%02x blk=%d -> %s  (%s)\n",
	       plant, cond, occ, blocked, got == want ? "OK" : "FAIL", why);
	if (got != want) bad++;
}

static void check(const char *plant, unsigned cond, unsigned layers,
                  unsigned occ, int want, const char *why) {
	check_ex(plant, cond, layers, occ, 0, want, why);
}

int main(void) {
	const char *plants[] = {
		"PlantPeaShooterSingle", "PlantHamburger", "PlantGatlingCat",
		"PlantPot", "PlantLilyPad", "PlantPumpkinFire",
		"PlantIceSeaShroom", "PlantCoffeeleaf", "PlantGravebusterG",
	};

	printf("=== 植物条件 / 槽位 ===\n");
	for (unsigned i = 0; i < sizeof(plants) / sizeof(plants[0]); i++) {
		int t = pb_type_of_name(plants[i]);
		if (t <= 0) { printf("  %-22s 找不到类型\n", plants[i]); bad++; continue; }
		unsigned cond = pb_plant_condition(t);
		printf("  %-22s type=%-3d slot=%-8s cond=%2u (0x%02x)%s%s\n",
		       plants[i], t, slot_name(pb_slot_of(t)), cond, cond,
		       pb_is_floating(t) ? "  漂浮:只看空中层" : "",
		       pb_is_gravebuster(t) ? "  清墓碑家族" : "");
	}

	printf("\n=== 地形 / 底座 / 保护壳 ===\n");
	check("PlantPeaShooterSingle", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS, 0, 1, "草地空 -> 可种");
	check("PlantPeaShooterSingle", MAP_COND_NONE | MAP_COND_WATER, L_WATER, 0, 0, "水面空 -> 不能直接种");
	check("PlantLilyPad", MAP_COND_NONE | MAP_COND_WATER, L_WATER, 0, 1, "莲叶可下水");
	check("PlantLilyPad", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS, 0, 0, "莲叶不能上陆");
	check("PlantPeaShooterSingle", MAP_COND_NONE | MAP_COND_LILYPAD, L_WATER,
	      OCC(TD_SLOT_LILYPAD), 1, "水面垫莲叶后可种陆生植物");
	check("PlantPeaShooterSingle", MAP_COND_NONE | MAP_COND_ROOF, L_ROOF, 0, 0, "屋顶瓦片不能直接种");
	check("PlantPot", MAP_COND_NONE | MAP_COND_ROOF, L_ROOF, 0, 1, "屋顶瓦片可放花盆");
	check("PlantPot", MAP_COND_NONE | MAP_COND_WATER, L_WATER, 0, 0, "花盆不能放水面");
	check("PlantPeaShooterSingle", MAP_COND_POT, L_ROOF, OCC(TD_SLOT_POT), 1, "花盆里可种陆生植物");

	printf("\n=== 同槽互斥 ===\n");
	check("PlantPeaShooterSingle", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS,
	      OCC(TD_SLOT_GROUND), 0, "草地已有植物 -> 不能再种主位植物");
	check("PlantPot", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS,
	      OCC(TD_SLOT_GROUND), 0, "已有植物 -> 不能再塞花盆");
	check("PlantPumpkinFire", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS,
	      OCC(TD_SLOT_GROUND) | OCC(TD_SLOT_SURROUND), 0, "已有南瓜壳 -> 不能再套一层");

	printf("\n=== 保护壳（南瓜系列）宿主 ===\n");
	check("PlantPumpkinFire", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS, 0, 0, "空草地不能放壳（无宿主）");
	check("PlantPumpkinFire", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS,
	      OCC(TD_SLOT_GROUND), 1, "草地上有植物 -> 可套壳");
	check("PlantPumpkinFire", MAP_COND_NONE | MAP_COND_ROOF, L_ROOF,
	      OCC(TD_SLOT_POT) | OCC(TD_SLOT_GROUND), 1, "屋顶花盆里的植物可套壳");

	printf("\n=== bug 1：水面「莲叶 + 陆生植物」后不能再种水生植物 ===\n");
	check("PlantHamburger", MAP_COND_NONE | MAP_COND_LILYPAD, L_WATER,
	      OCC(TD_SLOT_LILYPAD), 1, "汉堡射手能种在莲叶上");
	check("PlantGatlingCat", MAP_COND_NONE | MAP_COND_LILYPAD, L_WATER,
	      OCC(TD_SLOT_LILYPAD) | OCC(TD_SLOT_GROUND), 0, "主位已被汉堡射手占 -> 香蒲必须被拒");
	check("PlantGatlingCat", MAP_COND_NONE | MAP_COND_LILYPAD, L_WATER,
	      OCC(TD_SLOT_LILYPAD), 1, "只有莲叶（主位空）-> 香蒲可种");
	check("PlantGatlingCat", MAP_COND_NONE | MAP_COND_WATER, L_WATER, 0, 1, "香蒲可直接长在水里");

	printf("\n=== bug 2：水面上的水生植物可以直接套南瓜壳 ===\n");
	check("PlantGatlingCat", MAP_COND_NONE | MAP_COND_WATER, L_WATER, 0, 1, "水里先种香蒲");
	check("PlantPumpkinFire", MAP_COND_NONE | MAP_COND_WATER, L_WATER,
	      OCC(TD_SLOT_GROUND), 1, "香蒲身上可直接套壳（不需要莲叶）");
	check("PlantLilyPad", MAP_COND_NONE | MAP_COND_WATER, L_WATER,
	      OCC(TD_SLOT_GROUND), 0, "水生植物已占主位 -> 底下不能再垫莲叶");

	printf("\n=== v83：占格障碍（墓碑 / 符文石 / 宝箱）===\n");
	check_ex("PlantPeaShooterSingle", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS, 0, 1, 0,
	         "墓碑格 -> 普通植物必须被拒");
	check_ex("PlantGravebusterG", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS, 0, 1, 1,
	         "墓碑格 -> 清墓碑家族可种上去啃掉它");
	check_ex("PlantGravebusterG", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS,
	         OCC(TD_SLOT_GROUND), 1, 0,
	         "墓碑格主位已有植物 -> 同槽互斥仍然生效");
	check_ex("PlantPumpkinFire", MAP_COND_NONE | MAP_COND_GRASS, L_GRASS,
	         OCC(TD_SLOT_GROUND), 1, 0,
	         "墓碑格上不能套壳（障碍优先，壳不是清墓碑家族）");

	printf("\n=== 预置植物表 ===\n");
	int unknown = 0, pot = 0, other = 0, lv = 0;
	const char *last = NULL;
	for (int i = 0; i < TD_PREPLANT_COUNT; i++) {
		if (!last || strcmp(last, TD_PREPLANTS[i].level)) { last = TD_PREPLANTS[i].level; lv++; }
		if (!strcmp(TD_PREPLANTS[i].plant, "PlantPot")) pot++;
		else other++;
		if (pb_type_of_name(TD_PREPLANTS[i].plant) <= 0) {
			unknown++;
			/* v80：这些名字不在 TD_PLANTS 里。宝箱会落成占格障碍（挡种植），
			 * 僵王是纯角色不落位；两者都不走种植路径，所以本探针不验。 */
			if (unknown <= 6) printf("  非植物条目（不参与种植）: %s %s\n",
			                         TD_PREPLANTS[i].level, TD_PREPLANTS[i].plant);
		}
	}
	printf("  条目 %d，覆盖 %d 关，花盆 %d，其他 %d，非植物 %d\n",
	       TD_PREPLANT_COUNT, lv, pot, other, unknown);

	printf("\n结果：%s（%d 处断言失败）\n", bad ? "FAIL" : "PASS", bad);
	return bad ? 1 : 0;
}
