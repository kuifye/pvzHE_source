/*
 * orig/td_zombie.h —— 僵尸类型表（v29 全量补齐）
 *
 * 【本文件由 gen_zombie_defs.py 生成，不要手改】
 *
 * ⚠️ 例外：最后一列 behave（TD_ZBF_* 行为标签）是**手工标注层**，不是从 .res
 *    抽出来的字段（原作 .res 里没有这一列）。生成脚本 gen_zombie_defs.py 已
 *    不在当前源码树，标注解读方在 native/src/battle/battle_zombies.c。
 *    新增/修正专属行为时，改这里的 behave 值 + battle_zombies.c 的分派即可，
 *    不要去别处另建一张影子表（历史教训：植物尺寸曾经两份手工表互相覆盖）。
 *
 * 数据来源：杂交版 0.30 解包资源，全部是 .res 里的真实字段：
 *   Asset/Anime/Character/Zombie/<章节>/<种类>/Config/TowerDefenseZombie*.res
 *       hitpoints / attack / collisionFlags / maskFlags / physique
 *   Registry/Armor/Config 下的 *.res
 *       damagePoint 就是护甲血量（Cone 未写 -> TowerDefenseArmorTypeData 默认 370）
 *
 * 覆盖范围（v29）：**配置全集 ∪ 全关卡引用全集**，共 198 种。
 * v56：再补 1 条手工条目 ZombieFlagCone（关卡引用但配置里是 Packet 而非
 *      ZombieConfig），合计 199 种，见该条目上方注释。
 * 前者 = 服务器上 dump 到的全部 190 个僵尸配置（不管有没有关卡用到），
 * 后者 = td_levels_data.h 里 170 关引用到的名字（含非 Frontlawn* 章节）。
 * 因此「关卡里刷出一个表里没有的名字 -> 退化成普通僵尸」这件事不会再发生；
 * 真退化了说明是名字拼错，td_zombie_find 会回落到 ZombieNormal。
 *
 * 统计：空中单位 10 种 / 有护甲 41 种 / 碾压型(physique>=HUGE) 48 种。
 *
 * 字段说明：
 *   name    关卡 spawn 配置里的字符串（调试界面按这个名字显示）
 *   hp      本体血量（不含护甲）
 *   armor   护甲血量（路障 370 / 铁桶 1100 / 铁门 1100 / 橄榄球盔 1400 /
 *           气球 40 / 彩色气球 240 …）；伤害先扣护甲，扣光才扣本体
 *   attack  啃食 dps（TowerDefenseZombieConfig.attack）
 *   speed   移动速度（世界单位/秒）
 *   coll / mask  collisionFlags / maskFlags
 *           1=GROUND 2=OFF_GROUND(空中) 4=DYING 8=GRIDITEM 16=UNDER_GROUND 32=UNDER_WATER
 *   phys    ZOMBIE_PHYSIQUE：0 none / 1 small / 2 normal / 4 huge / 5 vehicle / 6 boss
 *   metal   1 = 身上的铁器可被磁力吸走
 *   smash   砸击伤害（TowerDefenseZombieConfig.smashAttack）；0 = 无砸击，走啃食
 *   behave  专属行为标签（TD_ZBF_* 位图）：撑杆跳/跳跳/矿工 等
 */
#ifndef TD_ZOMBIE_H
#define TD_ZOMBIE_H

#include <string.h>

/* CHARACTER_COLLISION_FLAGS */
#define TD_ZCOLL_GROUND      1
#define TD_ZCOLL_OFFGROUND  2
#define TD_ZCOLL_DYING       4
#define TD_ZCOLL_GRIDITEM    8
#define TD_ZCOLL_UNDERGROUND 16
#define TD_ZCOLL_UNDERWATER  32

/* ZOMBIE_PHYSIQUE */
#define TD_ZP_NONE     0
#define TD_ZP_SMALL    1
#define TD_ZP_NORMAL   2
#define TD_ZP_HUGE     4
#define TD_ZP_VEHICLE  5
#define TD_ZP_BOSS     6

/* 专属行为标签（ZOMBIE_BEHAVIOR，v43）
 * 这些僵尸有独立场景脚本（TowerDefenseZombieXxx.cs）与状态机：
 *   POLE   = 撑杆跳：碰到植物撑杆越过，高个植物撞墙停下（Polevaulter/Polestriker）
 *   POGO   = 跳跳：弹跳过植物，Pogo 护甲被打掉/遇高个植物落地变普通（Pogo*）
 *   DIGGER = 矿工：钻地到后排出土，地下只啃地下目标（普通体型 Digger）
 *   PAPER  = 读报：报纸护甲打掉后狂暴加速×3（Paper*，非巨人）
 *   IMPTHROW = 抛小鬼：巨人半血抛小鬼一次（带 ThrowImp 伤害点的巨人）
 *   DANCER = 舞王：走满圈数→指人→召唤伴舞→一起跳舞（Disco/Jackson/PogoJackson）
 */
#define TD_ZBF_POLE    1
#define TD_ZBF_POGO    2
#define TD_ZBF_DIGGER  4
#define TD_ZBF_PAPER   8
#define TD_ZBF_IMPTHROW 16
#define TD_ZBF_DANCER  32
/* v63 自爆：死亡/计时瞬间对自身周围矩形范围造成伤害（伤害植物）。
 *   Robot 0.25x0.25@500（死亡自爆 + 修复同类）/ Jackbox 1.5x1.5@1800（计时自爆）
 *   数值与触发方式见 battle_zombies.c 的 ZOMBIE_SELFDESTRUCT_TABLE。 */
#define TD_ZBF_SELFDESTRUCT 64
#define TD_ZBF_MINE 256       /* v64 土豆雷矿工：出土上膛后接触植物自爆 */
#define TD_ZBF_COLDFIELD 128 /* v65 寒冰菇冰车：计时到点对全场植物冻结(3s)+20伤 */
#define TD_ZBF_GENE 512      /* v65 基因炸弹：计时到点对 3x3 敌方基因突变(僵尸->普通) */
/* v75 蹦极（Bungi 一家：ZombieBungi / ZombieBungiBin / ZombieBungiSP）
 * 原作 TowerDefenseZombieBungi.cs 的状态机：
 *   Spawn  base.z = 600（屏外高空）、isGround=false，随机挑一株 canBeCollection
 *          的植物把自己定位到那格头顶；没有合法目标就 Destroy()。
 *   Drop   准星从 -585 落下 + BungeeScream，本体 1.0s 从 z=600 降到地面。
 *   Idle   落地后 waitGrab 计时 3.0s（IdleProcessing），清掉除 Hypnoses 的 buff。
 *   Grab   AnimeEvent("grab") 把植物 die=true / Destroy(freeInstance:false) /
 *          Reparent 到 spriteGroup（挂到绳上），然后 ToRise。
 *   Rise   1.5s（canBlock=false 时 0.75s）升回 z=600 后 Destroy()。
 * 可攻击性由 ApplyTargetability(landed) 控制：**只有落地 Idle 那 3 秒**是
 * invincible=false / maskFlags=1，Drop、Grab、Rise 全程无敌且 hitbox 被抑制。
 * 注意别用 z->air 表达这件事：air 是「气球这类需要防空植物」的语义，
 * 会把蹦极错误地接进三叶草吹飞 / 气球图标等完全不同的通道。 */
#define TD_ZBF_BUNGEE 1024
/* v152 催眠蹦极（ZombieHypnotist）：骨架和动作与蹦极完全相同（Drop/Grab/
 * Hold/Raise 一套），差别只在抓取结算——抓到的这一格植物**永久沉睡**
 * （不管是不是蘑菇，咖啡豆也唤不醒），停 10 秒后才真正偷走。
 * 所以它是 BUNGEE | HYPNO，走同一条 bungi 状态机，只在结算处分叉。 */
#define TD_ZBF_HYPNO 4096
/* v111 砸击特例（手工白名单）：能砸击的僵尸在这逐条点亮，**不是**按体型推出来的规则。
 * 原作里「砸击」不是一种统一实现：巨人（Gargantuar 系）是攻击前摇动画 + 事件帧砸下；
 * 冰车/投石车类（vehicle）是直接碾过去（周期轮询，无前摇）；两者都播压扁演出，
 * 但攻击判定完全不同。数据表里海豚系/Axe/Gardener/Witch 的 smashAttack 字段虽然
 * 也 >0，原作却从不走砸击分支——字段存在≠行为存在。所以砸击资格只能逐条手工标注，
 * 判定见 battle_zombies.c 的 zombie_smash_damage()。当前白名单 = 巨人系 + 车类。 */
#define TD_ZBF_SMASH 2048
/* v119：白名单位**必须逐条写进下面 TD_ZOMBIE_DEFS 的 behave 列**。
 * v111 只定义了这个位、却只给 ZombieZamboniIceShroom 一条标了 2048，
 * 其余 35 条（全部巨人系 + 车类/袋鼠/骷髅巨人）全是 0 —— 巨人
 * zombie_smash_damage() 恒返回 0，退回啃食 dps、不播 Smash clip，
 * 被魅惑的友军巨人打敌对僵尸时也「不砸地」（用户 2026-11-07 反馈）。
 * 现在由 tools/gen_smash_whitelist.py 生成/校验：
 *   砸击资格 <=> physique >= 4 且 smashAttack >= 1000（命中 36 条）；
 *   smashAttack 100~300 的 11 条（海豚系/Axe/Gardener/Witch/
 *   MagicYeti/SeaDemon/Siren）保持清零，原作不走砸击分支。
 * 改数据表后请跑 `python tools/gen_smash_whitelist.py --check`。 */

typedef struct {
	const char *name;   /* 关卡 spawn 配置里的字符串 */
	float hp;           /* 本体血量 */
	float armor;        /* 护甲/气球血量，0 = 无护甲 */
	float attack;       /* 啃食 dps */
	float speed;        /* 移动速度（世界单位/秒） */
	int   coll;         /* collisionFlags */
	int   mask;         /* maskFlags */
	int   physique;     /* ZOMBIE_PHYSIQUE */
	int   metal;        /* 1 = 身上铁器可被磁力吸走 */
	float smash;        /* 砸击伤害，0 = 无砸击走啃食 */
	int   behave;       /* 专属行为标签（TD_ZBF_*） */
} TowerDefenseZombieDef;

static const TowerDefenseZombieDef TD_ZOMBIE_DEFS[] = {
	/* name                        hp     armor   dps    spd    coll mask phys metal smash   bhv */
	{ "ZombieAircraft",                200.0f,    0.0f, 100.0f,  30.0f,   2,  2, 0, 0,    0.0f,   0 },
	{ "ZombieAlien",                   600.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	/* v319（用户 2026-11-17）：「天使僵尸（就是那个永久飞行的僵尸）的血量
	 * 削弱一半」。本体 600 -> 300（护甲本来就是 0）。这是**实际战斗数值**；
	 * 图鉴里那行 800 是原作口径（同表其它僵尸也普遍是移植表 ×1.35 左右），
	 * 本次同步改成 400 以保持同样的换算关系。 */
	{ "ZombieAngel",                   300.0f,    0.0f, 100.0f,  30.0f,   2,  2, 0, 0,    0.0f,   0 },
	{ "ZombieAxe",                    2000.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,  150.0f,   0 },
	{ "ZombieBackup",                  200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieBackupGargantuar",       3000.0f,    0.0f, 600.0f,  12.0f,   9,  9, 4, 0, 1800.0f,   2048 },
	{ "ZombieBackuppaper",             200.0f,    0.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieBalloon",                 200.0f,   40.0f, 100.0f,  30.0f,   2,  2, 1, 0,    0.0f,   0 },
	{ "ZombieBalloonBomb",              40.0f,   40.0f, 100.0f,  20.0f,  59,  2, 1, 0,    0.0f,    0 },
	{ "ZombieBalloonBucket",           200.0f, 1140.0f, 100.0f,  30.0f,   2,  2, 1, 1,    0.0f,   0 },
	{ "ZombieBalloonColour",           200.0f,  240.0f, 100.0f,  30.0f,   2,  2, 1, 0,    0.0f,   0 },
	{ "ZombieBalloonCone",             200.0f,  410.0f, 100.0f,  30.0f,   2,  2, 1, 0,    0.0f,   0 },
	{ "ZombieBalloonJackson",          200.0f,   40.0f, 100.0f,  30.0f,   2,  2, 1, 0,    0.0f,   0 },
	{ "ZombieBalloonpult",            1350.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieBed",                    1400.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieBobsledMember",           200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieBobsledMemberRedHelmet",  200.0f, 1400.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieBobsledTeam",             200.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0,    0.0f,   0 },
	{ "ZombieBoss",                   40000.0f,    0.0f, 100.0f,  12.0f,   9,  9, 6, 0,    0.0f,   0 },
	{ "ZombieBossDave",               320000.0f,    0.0f, 100.0f,  12.0f,   9,  9, 6, 0,    0.0f,   0 },
	{ "ZombieBossEdgarII",            500000.0f,    0.0f, 100.0f,  12.0f,   9,  9, 6, 0,    0.0f,   0 },
	{ "ZombieBungi",                   450.0f,    0.0f, 100.0f,  17.0f,  11, 11, 0, 0,    0.0f,  TD_ZBF_BUNGEE },
	{ "ZombieBungiBin",                450.0f,    0.0f, 100.0f,  17.0f,  11, 11, 0, 0,    0.0f,  TD_ZBF_BUNGEE },
	{ "ZombieBungiSP",                1400.0f,    0.0f, 100.0f,  17.0f,  11, 11, 0, 0,    0.0f,  TD_ZBF_BUNGEE },
	{ "ZombieCaptain",                 800.0f,    0.0f, 300.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieCat",                     367.0f,    0.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieCatWinterMelonCat",       733.0f,    0.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieCatapow",                 680.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieCatapult",                680.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieChess",                   333.0f,  500.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieChessHypnoShroomGhost",   667.0f,  500.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieCrew",                    333.0f,    0.0f, 300.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieDancer",                  200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieDancerFire",              333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieDiamond",                 200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieDigger",                  100.0f,  100.0f, 100.0f,  17.0f,  17, 25, 0, 0,    0.0f,   4 },
	{ "ZombieDiggerGatlingPea",        100.0f,  100.0f, 100.0f,  17.0f,  17, 25, 0, 0,    0.0f,   4 },
	{ "ZombieDiggerPotatoMine",        100.0f,  100.0f, 100.0f,  17.0f,  17, 25, 0, 0,    0.0f, 260 },
	{ "ZombieDisco",                   333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,  32 },
	{ "ZombieDiscoFire",               933.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,  32 },
	{ "ZombieDiscoGargantuar",        6000.0f,    0.0f, 600.0f,  12.0f,   9,  9, 4, 0, 1800.0f,  2080 },
	/* v164：读报迪斯科（ZombieDiscopaper）的报纸护甲，全系统一 150。
	 * 同族 ZombiePaper / PaperYeti / Paperball / GargantuarPaper 都是
	 * armor=150 + behave=TD_ZBF_PAPER(8)，图鉴「血量 150 + 500」里的
	 * 150 也是护甲（500 是图鉴的本体口径，与 .res 的 333 本就不一致，
	 * 不是护甲、更不该拿来当报纸耐久）。本行原提取结果漏标成 0/0，
	 * 导致护甲破 -> Gasp -> 暴走 -> 召唤 4 只愤怒舞者整条链路不触发；
	 * v163 曾在 battle_zombies.c 运行时硬编码 500 补触发源，已撤回。
	 * 这里补齐 150/8 后，护甲值只有数据表这一份，勿再另建影子数值。 */
	{ "ZombieDiscopaper",              333.0f,  150.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   8 },
	{ "ZombieDivineMage",              930.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieDolphiSN",                367.0f,    0.0f, 100.0f,  17.0f,  33, 41, 0, 0,  150.0f,   0 },
	{ "ZombieDolphinDC",               367.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,  150.0f,   0 },
	{ "ZombieDolphinMJ",               740.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,  150.0f,   0 },
	{ "ZombieDolphinrider",            367.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,  150.0f,   0 },
	{ "ZombieDolphinriderGatlingPea",  367.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,  150.0f,   0 },
	{ "ZombieDuck",                    200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieDuckRider",               800.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieEvoker",                 1930.0f,    0.0f, 100.0f,  12.0f,   1,  9, 4, 0,    0.0f,   0 },
	{ "ZombieFarmer",                  333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieFatGold",                 800.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieFlag",                    200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	/* v56 手工补：关卡表（td_levels_data.h，29 处）会刷 "ZombieFlagCone"，
	 * 但 pck 里它**不是** TowerDefenseZombieConfig，而是一条
	 * TowerDefensePacketConfig：
	 *   Asset/.../Chapter1/Normal/Packet/Flag/ZombieFlagCone.res
	 *     characterConfig = TowerDefenseZombieFlag.tres   <- 本体就是旗子僵尸
	 *     packetAnimeClip = Idle1&Idle2
	 *     initArmor       = ['Cone']                       <- 出生自带路障
	 * 也就是说它是「旗子僵尸 + 预装路障」，不是独立僵尸类型。
	 * 所以这里按 ZombieNormalCone 的同一套写法补一条：本体 200 血、
	 * 护甲 = Cone 370、速度 17，外观复用 ZombieFlag 的精灵条 +
	 * 运行时叠加 __armor_cone 装饰层（见 td_packet.h.json 的 armor 配方）。 */
	{ "ZombieFlagCone",                200.0f,  370.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieFootball",                200.0f, 1400.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieFootballBlack",           200.0f, 1400.0f, 200.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieFootballBlackFumeShroom",  200.0f, 1400.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieFootballBlackGloomShroom",  200.0f, 1400.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieFootballFumeShroom",      200.0f, 1400.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieFootballGargantuar",     3000.0f, 1400.0f, 100.0f,  12.0f,  41,  9, 4, 1, 1800.0f,  2064 },
	{ "ZombieFootballGargantuarBlack", 6000.0f, 1400.0f, 100.0f,  12.0f,  41,  9, 4, 1, 1800.0f,   2048 },
	{ "ZombieFootballGargantuarBlackWhiteEyes", 3000.0f, 1400.0f, 100.0f,  12.0f,  41,  9, 4, 1, 1800.0f,   2048 },
	{ "ZombieFootballGloomShroom",     200.0f, 1400.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieFootballImp",             200.0f, 1400.0f, 200.0f,  20.0f,   1,  9, 1, 1,    0.0f,   0 },
	{ "ZombieFootballImpBlack",        200.0f, 1400.0f, 200.0f,  20.0f,   1,  9, 1, 1,    0.0f,   0 },
	{ "ZombieFootballImpBlackWhiteEyes",  200.0f, 1400.0f, 200.0f,  20.0f,   1,  9, 1, 1,    0.0f,   0 },
	{ "ZombieGardener",                333.0f,    0.0f, 100.0f,  17.0f,   9,  9, 0, 0,  150.0f,   0 },
	{ "ZombieGargantuar",             3000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,  2064 },
	{ "ZombieGargantuarArmed",        3000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,   2048 },
	{ "ZombieGargantuarDiamond",      3000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,  2064 },
	{ "ZombieGargantuarDigger",       2900.0f,  100.0f, 600.0f,  12.0f,   9,  9, 4, 0, 1800.0f,  2064 },
	{ "ZombieGargantuarGD",           5000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,   2048 },
	{ "ZombieGargantuarGloompult",    3000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,   2048 },
	{ "ZombieGargantuarPaper",        3000.0f,  150.0f, 600.0f,  12.0f,  41,  9, 4, 0, 1800.0f,   2048 },
	{ "ZombieGargantuarPresentBox",   3000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,   2048 },
	{ "ZombieGargantuarRedEyes",      6000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,   2048 },
	{ "ZombieGargantuarRedEyesArmed", 6000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,   2048 },
	{ "ZombieGargantuarWallnutZ",     4000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,   2048 },
	{ "ZombieGargantuarZamboni",      3000.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieGargantuarZamboniRedEyes", 6000.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieGhost",                   333.0f,    0.0f, 100.0f,  17.0f,   0,  9, 0, 0,    0.0f,   0 },
	{ "ZombieGuardMage",              1930.0f,    0.0f, 100.0f,  12.0f,   1,  9, 4, 0,    0.0f,   0 },
	{ "ZombieHypno",                   200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieHypnotist",              1000.0f,    0.0f, 100.0f,  17.0f,  11,  0, 0, 0,    0.0f,   TD_ZBF_BUNGEE | TD_ZBF_HYPNO },
	{ "ZombieImp",                     200.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpCloud",               1250.0f,    0.0f, 150.0f,  30.0f,   2,  2, 1, 0,    0.0f,   0 },
	{ "ZombieImpDiamond",              200.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpDigger",               100.0f,  100.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpDiggerSpike",          333.0f,    0.0f, 100.0f,  20.0f,  17, 25, 1, 0,    0.0f,   0 },
	{ "ZombieImpHypnoShroom",          200.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpPeashooterSingle",     200.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpPeashooterZ",          333.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpPresentBox",           200.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpPuffShroom",           200.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpScaredy",              430.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpSeaShroom",            200.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpSkeleton",             333.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpSnail",                200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieImpSunShroom",            200.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImpSunpult",              200.0f,    0.0f, 100.0f,  20.0f,   1,  9, 1, 0,    0.0f,   0 },
	{ "ZombieImppult",                 680.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	/* v126：基因小丑与玩偶匣同源，原作 TowerDefenseZombieJackGene.CreateEffect()
	 * 同样是 1.5x1.5 格爆炸 + JACKBOX_EXPLOSION 粒子 + ExplodeCherrybomb，
	 * 只是 eventList 里额外挂了基因突变。之前只标 512(GENE)，到点时走了
	 * zombie_try_gene 的 Destroy() 直接消失，爆炸整段丢失。
	 * 576 = TD_ZBF_GENE(512) | TD_ZBF_SELFDESTRUCT(64)。 */
	{ "ZombieJackGene",               1130.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f, 576 },
	{ "ZombieJackbox",                 333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   64 },
	{ "ZombieJackson",                 333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,  32 },
	{ "ZombieJacksonX",                833.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,  32 },
	{ "ZombieKangaroo",               2200.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1500.0f,   2048 },
	{ "ZombieLadder",                  333.0f,  500.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieLadderFB",                333.0f,  500.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieLadderFumeShroom",        333.0f,  500.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieLadderGloomShroom",       333.0f,  500.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieLadderPult",              960.0f,  500.0f, 100.0f,  13.0f,  41,  9, 5, 1, 1500.0f,   2048 },
	{ "ZombieMagicSoul",               200.0f,    0.0f, 200.0f,  17.0f,   0,  0, 0, 0,    0.0f,   0 },
	{ "ZombieMagicYeti",              1930.0f,    0.0f, 100.0f,  12.0f,   1,  9, 4, 0,  100.0f,   0 },
	{ "ZombieMagnetic",                200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieMagnetron",              2400.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieMerchant",                650.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNano",                    200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNecromancer",            3000.0f,    0.0f, 100.0f,  12.0f,   1,  9, 4, 0,    0.0f,   0 },
	{ "ZombieNecromancerB",           3000.0f,    0.0f, 100.0f,  12.0f,   1,  9, 4, 0,    0.0f,   0 },
	{ "ZombieNecromancerG",           3000.0f,    0.0f, 100.0f,  12.0f,   1,  9, 4, 0,    0.0f,   0 },
	{ "ZombieNormal",                  200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalBucket",            200.0f, 1100.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieNormalCabbagepult",       200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalChomper",           333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalCobCannon",         930.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalCone",              200.0f,  370.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalCornpult",          200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalDoomShroom",        333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalFireTallnut",      3300.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalFirenut",          1300.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalGatlingPea",        200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalIceTallnut",       3500.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalIcenut",           1300.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalJalapeno",          333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalJalatorch",         333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalLmitater",          333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalMelonpult",         200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalPeaShooter",        200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalPeaShooterSingle",  200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalPresentBox",        200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalScreendoor",        200.0f, 1100.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieNormalSnowPea",           200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalSquash",            200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalStarfruit",         200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalSunflower",         200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalTallnut",          2400.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalThreePeater",       200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalWallnut",          1300.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalWallnutABC",       3700.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalWildPea",           333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieNormalWinterMelon",       200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombiePaper",                   200.0f,  150.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   8 },
	{ "ZombiePaperYeti",               730.0f,  150.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   8 },
	{ "ZombiePaperball",               200.0f,  150.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   8 },
	{ "ZombiePogo",                    333.0f,  200.0f, 100.0f,  30.0f,   1,  9, 0, 0,    0.0f,   2 },
	{ "ZombiePogoDancer",              200.0f,  200.0f, 100.0f,  30.0f,   1,  9, 0, 0,    0.0f,   2 },
	{ "ZombiePogoJackson",             333.0f,  200.0f, 100.0f,  30.0f,   1,  9, 0, 0,    0.0f,  34 },
	{ "ZombiePogoball",                600.0f,  200.0f, 100.0f,  17.0f,   9,  9, 0, 0,    0.0f,   2 },
	{ "ZombiePolestriker",             333.0f,    0.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   1 },
	{ "ZombiePolevaulter",             333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   1 },
	{ "ZombiePolevaulterHelmet",       333.0f, 1400.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   1 },
	{ "ZombiePortal",                  430.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombiePot",                     200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieQX",                      830.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieRaker",                   530.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   TD_ZBF_POLE },
	{ "ZombieRakerWallnut",           1630.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   TD_ZBF_POLE },
	{ "ZombieRobot",                   333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   64 },
	{ "ZombieSeaDemon",               4000.0f,    0.0f, 300.0f,  12.0f,   1,  9, 4, 0,  150.0f,   0 },
	{ "ZombieShadow",                  333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieShadowBlack",             200.0f,    0.0f, 100.0f,  17.0f,   0,  9, 0, 0,    0.0f,   0 },
	{ "ZombieShadowBucket",            333.0f, 1100.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieShadowCone",              333.0f,  370.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieShark",                  1400.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieShieldArmor",             200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieSiren",                  4000.0f,    0.0f, 200.0f,  12.0f,   1,  9, 4, 0,  275.0f,   0 },
	{ "ZombieSkeleton",                333.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieSkeletuar",              3000.0f,    0.0f, 100.0f,  12.0f,  41,  9, 4, 0, 1800.0f,  2064 },
	{ "ZombieSleepMage",               930.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	/* v317：小摔哥僵尸（床车 ZombieBed 的亡语召唤体，见 battle.c 的
	 * ZombieBed 分支）本体血 200 -> 400。
	 * 原先和普通僵尸（200）完全一样，可它是 1400 血的床车被拆掉后放出来的，
	 * 落地太脆；调到普通僵尸与路障僵尸（本体 200 + 路障 370 = 570）之间的中段。
	 * 注意：这里改的是**整只种类**，不是只改召唤出来的那一只 —— 关卡里第一章
	 * 起就有直接刷 ZombieSleeper 的波次（td_levels_data.h 的 L1_3_W5 起），一并变硬。
	 * 啃食 attack 保持 200（逆向原值，配 TowerDefenseZombieSleeper.cs 里
	 * AttackProcessing 的 4 倍速动画，本来就比普通僵尸啃得快），本次不动。 */
	{ "ZombieSleeper",                 400.0f,    0.0f, 200.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieSnailShell",              200.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieSnorkle",                 200.0f,    0.0f, 100.0f,  17.0f,  33,  9, 0, 0,    0.0f,   0 },
	{ "ZombieSnorkleDoomTanglekelp",   200.0f,    0.0f, 100.0f,  17.0f,  33,  9, 0, 0,    0.0f,   0 },
	{ "ZombieSnorkleTanglekelp",       200.0f,    0.0f, 100.0f,  17.0f,  33,  9, 0, 0,    0.0f,   0 },
	{ "ZombieSoccer",                 1050.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieSwanRider",              1800.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieTarget",                  367.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieTimeMage",                930.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieUfo",                    4000.0f,    0.0f, 100.0f,  30.0f,   2,  2, 5, 0, 1500.0f,   2048 },
	{ "ZombieVampire",                 800.0f,    0.0f, 100.0f,  17.0f,   1,  9, 0, 0,    0.0f,   0 },
	{ "ZombieWitch",                  1430.0f,    0.0f, 300.0f,  30.0f,   2,  2, 1, 0,  300.0f,   0 },
	{ "ZombieWorker",                  330.0f,  100.0f, 200.0f,  17.0f,  17, 25, 0, 0,    0.0f,   0 },
	{ "ZombieYetiBobsledTeam",        1800.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieYetiDigger",              630.0f,  100.0f, 100.0f,  17.0f,  17, 25, 0, 0,    0.0f,   4 },
	{ "ZombieYetiFootball",            730.0f, 1400.0f, 100.0f,  17.0f,   1,  9, 0, 1,    0.0f,   0 },
	{ "ZombieZamboni",                1080.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieZamboniGatlingPea",      1080.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
	{ "ZombieZamboniIceShroom",       1080.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f, 2176 },
	{ "ZombieZambonipult",            1080.0f,    0.0f, 100.0f,  13.0f,  41,  9, 5, 0, 1500.0f,   2048 },
};
#define TD_ZOMBIE_DEF_COUNT ((int)(sizeof(TD_ZOMBIE_DEFS)/sizeof(TD_ZOMBIE_DEFS[0])))

#include "td_zombie_alias.h"   /* v129：挑战关护甲/皮肤变体 -> 本体 */

/* 名字 -> 定义（先精确匹配，再查变体别名，最后回落 ZombieNormal）。
 * 关卡里的名字是精确的，不做 strstr 模糊匹配——
 * 否则 ZombieBalloonCone 会被 "Cone" 抢先命中变成路障僵尸。 */
static const TowerDefenseZombieDef *td_zombie_find(const char *name) {
	if (name && *name) {
		for (int i = 0; i < TD_ZOMBIE_DEF_COUNT; i++)
			if (strcmp(TD_ZOMBIE_DEFS[i].name, name) == 0) return &TD_ZOMBIE_DEFS[i];
		/* v129：ZombieGargantuarBucket / ZombieJacksonBlackHelmet 这类
		 * 挑战关临时变体，剥掉装饰层后按本体查，不再一律退化成普通僵尸。 */
		const char *alias = td_zombie_alias(name);
		if (alias)
			for (int i = 0; i < TD_ZOMBIE_DEF_COUNT; i++)
				if (strcmp(TD_ZOMBIE_DEFS[i].name, alias) == 0) return &TD_ZOMBIE_DEFS[i];
	}
	for (int i = 0; i < TD_ZOMBIE_DEF_COUNT; i++)
		if (strcmp(TD_ZOMBIE_DEFS[i].name, "ZombieNormal") == 0) return &TD_ZOMBIE_DEFS[i];
	return &TD_ZOMBIE_DEFS[0];
}

/* 空中单位：collisionFlags 只有 OFF_GROUND（气球/天使/小鬼云/飞行器）
 * 依据 TowerDefenseZombieBalloon.cs FlyProcessing —— 飞行状态 collisionFlags=2，
 * 弹丸的 collisionFlags 只有含 OFF_GROUND 位才会命中它；
 * ArmorHitpointsEmpty("Balloon") 之后 collisionFlags=1、maskFlags=9，变回地面单位。 */
static int td_zombie_is_air(const TowerDefenseZombieDef *d) {
	return d && (d->coll & TD_ZCOLL_OFFGROUND) && !(d->coll & TD_ZCOLL_GROUND);
}

/* 碾压型（巨人 / 车类）：撞上地刺时地刺必毁，车类同归于尽 */
static int td_zombie_is_crush(const TowerDefenseZombieDef *d) {
	return d && d->physique >= TD_ZP_HUGE;
}
static int td_zombie_is_vehicle(const TowerDefenseZombieDef *d) {
	return d && d->physique == TD_ZP_VEHICLE;
}

/* 手持盾（铁门 Screendoor / 梯子 Ladder / 报纸 Paper）：
 * 大喷菇雾气（damageFlags=2）能绕过这种护盾直伤本体；
 * 头戴盔（路障 Cone / 铁桶 Bucket / 橄榄球盔 Helmet）则走常规先扣护甲。 */
static int td_zombie_armor_is_shield(const TowerDefenseZombieDef *d) {
	return d && (strstr(d->name, "Screendoor") || strstr(d->name, "Ladder")
		|| strstr(d->name, "Paper"));
}

#endif
