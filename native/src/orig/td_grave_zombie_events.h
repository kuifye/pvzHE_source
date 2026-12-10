/* td_grave_zombie_events.h —— 波次「从墓碑冒僵尸」事件
 * （原作 Wave.Event[] 的 GravestoneSpawnZombie）
 *
 * 由 tools/gen_grave_tables.py 从 pck 生成，**不要手改**。
 *
 * 语义：第 wave 波开始时，在该行**已有的墓碑/宝箱**里随机挑 num 座，
 * 每座冒出一只僵尸（原作 TombStone.create_new_zombie ->
 * zombie_up_from_tombstone，僵尸从墓碑里升起来，不是从右边走进来）。
 * 名字从 names 里随机挑。
 *
 * 原作 Event[] 里这个事件总排在 GravestoneCreateRandom 之后，
 * 所以运行时必须先建墓碑、再冒僵尸。
 */
#ifndef TD_GRAVE_ZOMBIE_EVENTS_H
#define TD_GRAVE_ZOMBIE_EVENTS_H

typedef struct {
	const char *level;        /* 关卡名 */
	unsigned char wave;       /* 0-based 波次下标 */
	unsigned char num;        /* 要冒出的僵尸数 */
	unsigned char name_count; /* names 有效个数（1..6） */
	const char *names[6];     /* 僵尸候选名 */
} TDGraveZombieEvent;

/* 按 (level, wave) 升序，运行时可提前 break。 */
static const TDGraveZombieEvent TD_GRAVE_ZOMBIE_EVENTS[] = {
	{ "Level1_10", 19, 4, 4, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombiePolevaulter", 0, 0 } },
	{ "Level2_1", 9, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", 0, 0, 0 } },
	{ "Level2_11", 9, 4, 2, { "ZombieNormal", "ZombieNormalSnowPea", 0, 0, 0, 0 } },
	{ "Level2_11", 19, 10, 3, { "ZombieNormal", "ZombieNormalSnowPea", "ZombieNormalCone", 0, 0, 0 } },
	{ "Level2_12", 9, 4, 2, { "ZombieNormal", "ZombieNormalSnowPea", 0, 0, 0, 0 } },
	{ "Level2_12", 19, 10, 3, { "ZombieNormal", "ZombieNormalSnowPea", "ZombieNormalCone", 0, 0, 0 } },
	{ "Level2_13", 9, 4, 2, { "ZombieNormal", "ZombiePaper", 0, 0, 0, 0 } },
	{ "Level2_13", 19, 10, 3, { "ZombieNormal", "ZombiePaper", "ZombiePolevaulter", 0, 0, 0 } },
	{ "Level2_13", 29, 10, 2, { "ZombieNormal", "ZombiePaper", 0, 0, 0, 0 } },
	{ "Level2_14", 9, 4, 1, { "ZombieNormal", 0, 0, 0, 0, 0 } },
	{ "Level2_14", 19, 10, 2, { "ZombieNormal", "ZombieNormalCone", 0, 0, 0, 0 } },
	{ "Level2_14", 29, 10, 2, { "ZombieNormal", "ZombieNormalCone", 0, 0, 0, 0 } },
	{ "Level2_14", 39, 10, 2, { "ZombieNormal", "ZombieNormalCone", 0, 0, 0, 0 } },
	{ "Level2_15", 9, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_15", 19, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_15", 29, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_2", 9, 4, 3, { "ZombieNormal", "ZombiePaper", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_2", 19, 4, 3, { "ZombieNormal", "ZombiePaper", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_3", 9, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieShadow", 0, 0, 0 } },
	{ "Level2_3", 19, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieShadow", 0, 0, 0 } },
	{ "Level2_4", 9, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_4", 19, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_5", 0, 6, 2, { "ZombieNormal", "ZombieNormalCone", 0, 0, 0, 0 } },
	{ "Level2_5", 1, 6, 2, { "ZombieNormal", "ZombieNormalCone", 0, 0, 0, 0 } },
	{ "Level2_5", 2, 8, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_5", 3, 8, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_5", 4, 10, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_5", 5, 15, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_5", 6, 15, 4, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", 0, 0 } },
	{ "Level2_5", 7, 15, 4, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", 0, 0 } },
	{ "Level2_5", 8, 15, 4, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", 0, 0 } },
	{ "Level2_5", 9, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 10, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 11, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 12, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 13, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 14, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 15, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 16, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 17, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 18, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_5", 19, 20, 5, { "ZombieNormal", "ZombieNormalCone", "ZombieFootball", "ZombieNormalBucket", "ZombieShadow", 0 } },
	{ "Level2_6", 9, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", 0, 0, 0 } },
	{ "Level2_6", 19, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", 0, 0, 0 } },
	{ "Level2_7", 9, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", 0, 0, 0 } },
	{ "Level2_7", 19, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", 0, 0, 0 } },
	{ "Level2_8", 9, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_8", 19, 4, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_9", 9, 4, 3, { "ZombieNormal", "ZombiePaper", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level2_9", 19, 4, 3, { "ZombieNormal", "ZombiePaper", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level8_1", 6, 6, 4, { "ZombieNormal", "ZombieNormalBucket", "ZombieShadow", "ZombiePaper", 0, 0 } },
	{ "Level8_1", 13, 6, 4, { "ZombieNormal", "ZombieNormalBucket", "ZombieShadow", "ZombiePaper", 0, 0 } },
	{ "Level8_11", 6, 4, 3, { "ZombieSkeleton", "ZombieNormalTallnut", "ZombieImpPeashooterZ", 0, 0, 0 } },
	{ "Level8_11", 13, 3, 3, { "ZombieSkeleton", "ZombieNormalTallnut", "ZombieImpPeashooterZ", 0, 0, 0 } },
	{ "Level8_15", 6, 3, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level8_15", 13, 3, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level8_15", 20, 5, 3, { "ZombieNormal", "ZombieNormalCone", "ZombieNormalBucket", 0, 0, 0 } },
	{ "Level8_2", 4, 4, 3, { "ZombieSkeleton", "ZombieNormalScreendoor", "ZombiePolevaulter", 0, 0, 0 } },
	{ "Level8_2", 9, 4, 3, { "ZombieSkeleton", "ZombieNormalScreendoor", "ZombiePolevaulter", 0, 0, 0 } },
	{ "Level8_2", 14, 4, 3, { "ZombieSkeleton", "ZombieNormalScreendoor", "ZombiePolevaulter", 0, 0, 0 } },
	{ "Level8_4", 13, 4, 2, { "ZombieNormal", "ZombieNormalCone", 0, 0, 0, 0 } },
	{ "Level8_4", 20, 4, 2, { "ZombieNormal", "ZombieNormalCone", 0, 0, 0, 0 } },
	{ "Level8_5", 6, 3, 2, { "ZombieNormal", "ZombieNormalCone", 0, 0, 0, 0 } },
	{ "Level8_5", 13, 4, 4, { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", "ZombiePolevaulter", 0, 0 } },
	{ "Level8_5", 20, 6, 4, { "ZombieNormal", "ZombieNormalCone", "ZombiePaper", "ZombiePolevaulter", 0, 0 } },
};
#define TD_GRAVE_ZOMBIE_EVENT_COUNT ((int)(sizeof(TD_GRAVE_ZOMBIE_EVENTS)/sizeof(TD_GRAVE_ZOMBIE_EVENTS[0])))

#endif
