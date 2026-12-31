#ifndef BATTLE_PLANT_LIFE_H
#define BATTLE_PLANT_LIFE_H
/* battle_plant_life.h —— 植物「离场」的唯一入口。
 *
 * 为什么要有这个模块：
 *   植物离开草坪的路径原本散在 4 个文件、十几个点上（被啃死、被砸扁、
 *   被敌方子弹打死、自己炸完、作用期结束、玩家铲除、被新卡覆盖、被回收），
 *   每处都自己写一遍 p->used = 0，顺手的人再抄一段亡语/生成钩子。结果：
 *     · 有的路径跑亡语爆炸、有的不跑（碾压地刺曾经直接 hp=0 / used=0）；
 *     · 铲掉南瓜壳要人工回查宿主，漏一条就是「壳没了还替植物挨打」；
 *     · 新增一种死法就得全仓库 grep `used = 0` 再补一遍副作用。
 *
 *   现在所有销毁都走 plant_destroy(w, p, cause, fx)：护盾解绑、亡语爆炸、
 *   死亡生成、啃食音、槽位释放全收在一个函数里。调用方只回答一个问题——
 *   「这次是哪种死法」。
 *
 * 别和 plant_place_init()（battle_actions.c）搞混：
 *   那个管「新植物落位时把槽位彻底清零」，本模块管「旧植物怎么离场」。
 *   一进一出，槽位复用时状态不会串。
 */

#include "battle_plants.h"   /* BattlePlantEffects / battle_plants_explode ... */

/* 植物死法。语义对齐原作 DestroyComponent.DestroyAsync(freeInstance, ...)：
 *   freeInstance = true  -> 跑 ExecuteDeathEvents() + ApplyDestroySet()
 *   freeInstance = false -> 只摘除，不跑任何死亡事件
 * 铲除 / 换卡覆盖 / 变形 / 回收落在 false 一侧；被打死才走 true ——
 * 这正是「铲掉樱桃炸弹不该当场炸一片」的依据。
 *
 * 每个值后面标的 [跑] / [不跑] 就是 cause_runs_deathrattle() 的答案。
 * 加新死法时照着标一个，读者不用翻 .c 就知道它会不会触发亡语。
 *
 * 两个特例：
 *   · SMASH 会**顺带摘掉同格的护盾壳** —— 砸击按格结算，壳又是一锤必杀的
 *     独立实体（td_plant_smash_hurt("PlantPumpkin") = -1），壳挡不住砸击，
 *     所以「壳与被保护植物一齐被砸扁」。其余死法只解绑关联，壳该碎该留由
 *     伤害结算方决定（啃食把壳啃光时宿主还该活着）。
 *   · 只有 EATEN 播 "Gulp"；砸击的闷响由僵尸侧播，避免叠两层。 */
typedef enum {
    PLANT_DIE_EATEN = 0,  /* 被啃死（普通僵尸的咀嚼 dps 归零）    [跑] */
    PLANT_DIE_SMASH,      /* 被砸扁（巨人、袋鼠、车类；带压扁残影）[跑] */
    PLANT_DIE_CRUSH,      /* 被碾压（冰车/推车/踩踏）            [跑] */
    PLANT_DIE_BULLET,     /* 被敌方子弹或特效打死                [跑] */
    PLANT_DIE_EXPLODE,    /* 自己炸完/引信走完（灰烬植物）        [不跑] */
    PLANT_DIE_TIMEOUT,    /* 作用期结束（雪花寒冰菇、一次性植物）  [不跑] */
    PLANT_DIE_SHOVEL,     /* 玩家用铲子挖掉                      [不跑] */
    PLANT_DIE_REPLACE,    /* 被新卡覆盖 / 变形 / 被壳连带摘除      [不跑] */
    PLANT_DIE_RECYCLE     /* 被回收进手牌（模仿者、Relife 一类）   [不跑] */
} PlantDeathCause;

/* 伤害种类。决定护盾怎么参与、以及致死时映射成哪种死法。 */
typedef enum {
    PLANT_HURT_BITE = 0,  /* 僵尸啃食（按格累计 dps） */
    PLANT_HURT_SMASH,     /* 砸击（巨人/袋鼠/车类；**穿透护盾**） */
    PLANT_HURT_CRUSH,     /* 碾压（冰车/推车） */
    PLANT_HURT_BULLET,    /* 敌方子弹或特效 */
    PLANT_HURT_SCORCH,    /* 脚下火焰直接烧灼本体 */
    PLANT_HURT_WEATHER    /* 天气持续伤害 */
} PlantHurtKind;

/* 对一株植物结算一次伤害，返回实际打到**本体**的伤害（被护盾吃掉的不计）。
 * 这是「伤害进植物」的唯一入口 —— 啃食、砸击、碾压、敌方子弹都走这里，
 * 不要在各处自己写 p->hp -= x。
 *
 * 内部负责：
 *   · 壳实体（SURROUND 槽）重定向到同格宿主 —— 壳不是独立伤害目标；
 *   · 护盾归属：SMASH 穿透（壳与宿主一齐被砸扁），其余先吃护盾、溢出打本体；
 *   · 受伤即触发的被动（魔法石坚果 CastHaste）；
 *   · 本体血量归零 -> plant_destroy()，cause 由 kind 映射。
 * fx 同 plant_destroy：跑亡语的死法要传，传 NULL 会静默跳过。 */
/* Resolve shield aliases without applying damage; snapshot before an AoE. */
Plant *plant_damage_target(Game *w, Plant *p);
/* Snapshot unique damage owners before any cell damage mutates shield links.
 * out must have TD_SLOT_COUNT entries; independent plants remain distinct. */
int plant_damage_targets_cell(Game *w, int row, int col, Plant **out);
float plant_apply_damage(Game *w, Plant *p, float dmg, PlantHurtKind kind,
                         const BattlePlantEffects *fx);

/* 销毁一株植物。
 *
 * 分工：**cause 决定跑不跑亡语，fx 只决定有没有能力跑**。所以不跑亡语的
 * 死法传 NULL（本来就不该调），跑亡语的死法请把 effects 传进来 —— 传 NULL
 * 会静默跳过亡语，属于调用方的 bug，不要在注释里给它找理由。
 *
 * 保证的副作用顺序（对齐 DestroyComponent.DestroyAsync）：
 *   1. 亡语爆炸（ExplodeComponent.OnOwnerBeforeDestroy）
 *   2. 死亡生成（DestroySet：备用物资掉卡 / 僵尸坚果出巨人）
 *   3. 啃食音（只有 EATEN 播 "Gulp"；砸击的闷响由僵尸侧播，不重复）
 *   4. 解绑护盾关联（宿主 <-> SURROUND 槽的壳）
 *   5. used = 0 */
void plant_destroy(Game *w, Plant *p, PlantDeathCause cause,
                   const BattlePlantEffects *fx);

/* v377：能承受梯子的植物判据 —— 高株 / 南瓜壳 / 带护盾 / 坚果类。
 * 搭梯端与铲除后的复核共用这一条，避免两处条件漂移。 */
int plant_accepts_ladder(const Plant *p);
/* v377：植物离场后复核本格梯子。整格已没有任何可搭梯的植物时，
 * 把剩余植物身上的 ladder 标记清掉（梯子随支撑植物消失）。 */
void plant_ladder_revalidate(Game *w, int row, int col);

/* 建立「壳保护宿主」的关系：把 shell_type 记到宿主身上。
 * hp <= 0 表示按壳自身的生命值取满血（种植时用；接管一个已经挨过打的壳
 * 时要传它当前的血量）。三个入口共用：种壳、先种植物后罩壳、关卡预置。 */
void plant_shield_attach(Game *w, Plant *host, int shell_type, float hp);

/* 护盾联动：把宿主血量镜像回壳实体。壳碎（血量归零或实体已不在）时
 * 转调 plant_shield_unbind() 把宿主上的悬空引用一起清掉，绝不留
 * 「壳没了还替植物挨打」的状态。只处理数值同步，不改伤害归属。 */
void plant_shield_sync(Game *w, Plant *host, int shield_type);

/* 只解绑护盾关联，不销毁植物。两个方向都处理：
 *   · p 是宿主 -> 把挂在它身上的壳一起摘掉（壳是附属物，不跑亡语）
 *   · p 是壳   -> 清掉宿主上的 shield / shield_hp
 * 种植新壳、铲壳、宿主被替换时都必须先过这一道，否则血量会重新分裂成两份。 */
void plant_shield_unbind(Game *w, Plant *p);

/* v135：按格子重算一次「壳 <-> 宿主」绑定，任何植物落位路径在实体写完后
 * 调一次即可。宿主由 pb_shield_host_slot() 按 GROUND/WATER/LILYPAD/POT
 * 优先级挑，不再写死 GROUND；已挨过打的壳保留残血，不白送满血修复。
 * 收口前玩家种植、plant_place_init 各抄了一遍 attach，且前者只认 GROUND，
 * 莲叶/花盆/水生植物当宿主时绑定直接丢掉 —— 罩了壳也不承伤。 */
void plant_shield_bind_cell(Game *w, int r, int c);

#endif
