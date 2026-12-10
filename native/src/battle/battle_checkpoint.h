/* battle_checkpoint.h —— v194 生存模式断点续玩（战斗世界快照）
 *
 * 背景：progress.dat 只存解锁进度 / 金币 / 卡组 / 通关记录，整个战斗世界
 * `Game g` 是纯内存，battle_start() 里 memset 一次就全丢。玩家打一半按
 * START 退出，下次进来只能从头开始。本模块把「阵形 + 波次」落盘：
 *
 *   自动存档点：每一波的僵尸被清空、且场上无敌时写一次（上一波打完的
 *                阵形 + 阳光 + 割草机 + 墓碑 + 卡片冷却 + RNG）。
 *   轮次存档点：一轮攻势清空、app 切回选卡界面时写一次。
 *   退出快照  ：玩家主动退出时再写一次「精确状态」（即便正打半波，
 *                场上的僵尸 / 子弹 / 计时也一并留下）。
 *   异常兜底  ：直接断电/强关写不到退出快照时，回退到最近一个清场存档点。
 *
 * 失败 / 通关会清档，避免用存档无限重试同一波。
 *
 * 实现选择 —— 全量 Game 结构体做「分块稀疏」二进制快照，而不是逐字段
 * 列举：Game 里 plants/zombies/bullets/... 全是定长值数组、没有裸指针
 * （已逐个结构核对），memcpy 往返是安全的；以后给 Plant / Zombie 加字段
 * 也会自动进档，不会漏。文件里带 sizeof(Game) 与校验和，布局一变旧档
 * 直接判失效、绝不按错位字段还原。稀疏分块是因为 plants[15][27][6]
 * 绝大多数是空槽，全零 4KB 块跳过不写，实际档通常只有几十 KB。
 *
 * 本头刻意保持轻量：不 include battle_wave.h（后者会拉进 565KB 的
 * td_survival_levels.h 静态表，在每个包含它的编译单元里重复实例化）。
 * 波次模块的运行时状态用一个 POD 结构在这里定义，实现放在 battle_wave.c。
 */
#ifndef BATTLE_CHECKPOINT_H
#define BATTLE_CHECKPOINT_H

#include <stdint.h>

/* 生存波次调度阶段。实现方（battle_wave.c）与快照方共用，勿各自硬编码。 */
enum {
	SURV_ST_FIRST = 0,      /* 前半场 / 首轮 10 波 */
	SURV_ST_AWAIT_PICK,     /* 一轮清空，暂停出怪，等玩家在选卡界面确认 */
	SURV_ST_SECOND          /* 后半场 / 下一轮 */
};

/* battle_wave.c 里不随 Game 落盘的模块级静态量。恢复时必须重建，
 * 否则 waveManager 的波表指针、无尽轮次、等卡暂停全会对不上。 */
typedef struct {
	int   stage;
	int   loop;
	int   first;
	int   round_end;
	int   resume_pending;
	int   first_clear;
	float gate_until;
} BattleSurvivalState;
void battle_survival_state_get(BattleSurvivalState *s);
void battle_survival_state_set(const BattleSurvivalState *s);

/* 给模式页「发现上次进度」面板用的摘要信息。 */
typedef struct {
	int wave_idx;    /* 已发出的波数（1-based 语义：第 N 波打完 / 正打第 N+1 波） */
	int wave_total;  /* 本轮波表长度 */
	int loop;        /* 无尽轮次，0 = 首轮 */
	int mid_wave;    /* 1 = 主动退出时的精确快照（半波状态也保留） */
	int at_pick;     /* 1 = 存档时正停在「回选卡」界面 */
	int sun;         /* 存档时的阳光 */
} BattleCheckpointInfo;

/* 查询 level_index 这关有没有可用存档；out 可为 NULL。 */
int  battle_checkpoint_query(int level_index, BattleCheckpointInfo *out);
/* 写档。mid_wave=1 表示主动退出的精确快照，0 表示自动存档点。 */
int  battle_checkpoint_save(int mid_wave);
/* 把存档覆盖回 Game 世界（含卡组、卡片 CD、波次模块状态）。
 * 调用前必须先 battle_survival_begin(该关) + battle_start(该关)，
 * 好让地图几何 / 渲染基础 / 关卡指针先就位。 */
int  battle_checkpoint_load(int level_index);
/* 删除存档（失败 / 通关 / 玩家选「重新开始」），包括恢复副本。
 * 返回 1 表示所有文件已删除或不存在，0 表示至少一个删除失败。
 * 现有调用方暂未处理失败；发布前需接上结算/退出 UI 的失败门控。 */
int  battle_checkpoint_clear(void);
/* 开新局：登记当前生存关下标并复位自动存档点去重状态。 */
void battle_checkpoint_begin(int level_index);
/* 战斗每帧调用：仅在「本波清空且尚未为该波写过档」时落盘。 */
void battle_checkpoint_tick(void);
/* 恢复后告诉 tick「这一波的档已经在」，避免恢复当帧重复写一次。 */
void battle_checkpoint_mark_saved(void);
/* 存档里的卡组编码（PICK_* 值），供 app.picked 回填选卡界面。 */
const int *battle_checkpoint_seeds(int *count);
/* 当前登记的生存关下标（<0 = 未启用）；重开时用它复位存档点状态。 */
int  battle_checkpoint_index(void);

#endif
