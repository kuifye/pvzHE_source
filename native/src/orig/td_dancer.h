/*
 * orig/td_dancer.h —— 舞王召唤伴舞（Dancer / Backup）配置表（v50）
 *
 * 【本文件由 gen_dancer_defs.py 生成，不要手改】
 *
 * 原作机制（TowerDefenseZombieDisco / DancingComponent / TowerDefenseZombieBackup）：
 *   舞王本体走满 walkTime 个「走路动画循环」后进入「指人」(Point) 状态，
 *   在 PointUp 动画的 spawn 帧事件处，把伴舞一次性召唤到身边的 4 个槽位：
 *       槽 0 = 上一行同 x      槽 1 = 下一行同 x
 *       槽 2 = 同行 x-1.25 格   槽 3 = 同行 x+1.25 格
 *   伴舞从地里 Rise 1.5 秒冒出来（riseEase=EASE_OUT、riseTransition=TRANS_BACK，
 *   所以出土时会有一次小过冲）；槽位占满后本体与伴舞一起跳 ArmRise。
 *
 * 时序数据全部来自服务器 dump（见 tools/dump_dancer_table.py），
 * 其中 walk_sec / dance_sec / point_sec / spawn_sec 已经把动画 timeScale 算进去。
 */
#ifndef TD_DANCER_H
#define TD_DANCER_H

typedef struct {
	const char *owner;      /* 舞王本体类型名 */
	const char *backup;     /* 召唤出的伴舞类型名（原作 dancerPacketName） */
	int   walk_cycles;      /* 原作 walkTime：走满几个走路循环后召唤 */
	int   dance_cycles;     /* 原作 danceTime：跳满几个舞蹈循环后结束 */
	float walk_sec;         /* 走满 walk_cycles 个循环的秒数 */
	float dance_sec;        /* 跳满 dance_cycles 个循环的秒数 */
	float point_sec;        /* 「指人」阶段总时长（秒） */
	float point_up_sec;     /* PointUp 动画本身的时长（秒） */
	float spawn_sec;        /* 「指人」阶段内触发 spawn 的时刻（秒） */
} TowerDefenseDancerDef;

static const TowerDefenseDancerDef TD_DANCER_DEFS[] = {
	{ "ZombieDisco", "ZombieBackup", 4, 2, 3.5000f, 1.8333f, 1.6111f, 0.6111f, 0.4444f },
	{ "ZombieDiscoFire", "ZombieDancerFire", 4, 2, 7.0000f, 3.6667f, 2.2222f, 1.2222f, 0.8889f },
	{ "ZombieDiscoGargantuar", "ZombieBackupGargantuar", 2, 3, 3.5000f, 3.6667f, 1.5556f, 1.0556f, 0.3333f },
	{ "ZombieJackson", "ZombieDancer", 2, 3, 3.5000f, 2.7500f, 1.5833f, 0.8333f, 0.6667f },
	{ "ZombieJacksonX", "ZombieDancer", 2, 3, 3.5000f, 2.7500f, 1.5833f, 0.8333f, 0.6667f },
	{ "ZombiePogoJackson", "ZombiePogoDancer", 2, 3, 3.5000f, 2.7500f, 1.5833f, 0.8333f, 0.6667f },
};

#define TD_DANCER_COUNT 6

#endif
