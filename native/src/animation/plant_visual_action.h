#ifndef PLANT_VISUAL_ACTION_H
#define PLANT_VISUAL_ACTION_H
/* Visual timing only. Gameplay remains responsible for creating effects. */
enum { PLANT_VISUAL_IDLE = 0, PLANT_VISUAL_FIRE = 1, PLANT_VISUAL_ATTACK = 2,
       PLANT_VISUAL_EXPLODE = 3, PLANT_VISUAL_LOOK_LEFT = 4,
       PLANT_VISUAL_LOOK_RIGHT = 5, PLANT_VISUAL_JUMP_UP = 6,
       PLANT_VISUAL_JUMP_DOWN = 7,
       /* v139 咖啡豆化灰：原作 ExplodeComponent.explodeAnimeClips = "Crumble"。
        * 单列一个 kind，不复用 EXPLODE —— 咖啡豆的 ExplodeComponent 是
        * explodeUse=false 的纯演出（无伤害），混进 EXPLODE 会被爆炸结算语义误读。
        * 贴图 pages 由 tools/bake_coffeebean_crumble.py 从 pck 烘出。 */
       PLANT_VISUAL_CRUMBLE = 8,
       /* v158 仙人掌「长高版开火」：原作 FireComponentExtendCactus 在
        * ToUp 状态把 fireAnimeClips 换成 UpFire（全息仙人掌是 ShootingHigh）。
        * 与 FIRE 同属开火动画，但贴图是伸长后的仙人掌，必须单列一个 kind，
        * 否则 plant_visual_profile() 按线性扫描只会取到第一条 Fire.png，
        * 已烘焙的 UpFire.png 永远不会被用到。 */
       PLANT_VISUAL_FIRE_UP = 9,
       /* v193c 三叶大嘴花「吞咽」：原作 chomper.swallow 状态播 Swallow[28]，
        * 第 15 帧挂 AnimeEvent("blow") —— 吹风就落在这一帧。它发生在咀嚼
        * （Chew，30 秒）结束之后，是独立于 ATTACK 的第二段动作，
        * 所以单列一个 kind，不复用 ATTACK。 */
       PLANT_VISUAL_SWALLOW = 10,
       /* v256 胆小菇（ScaredComponent）：
        *   SCARED      = scared.down 进状态时播 Scared[13]，loop=false，
        *                 播完由玩法切到「躲藏」状态页（PLANT_STATE_SCAREDY_HIDE）
        *   SCARED_RISE = scared.grow 离状态时播 Grow[10]，loop=false，
        *                 播完才算解除胆小、恢复开火
        * 两者都是一次性动作、都在同一个 sprite 上，拿 kind 区分而不是复用
        * ATTACK —— 否则躲藏瞬间会被植物行里的攻击动画抢走贴图。 */
       PLANT_VISUAL_SCARED = 11,
       PLANT_VISUAL_SCARED_RISE = 12,
       /* v304 全息激光坚果（WallnutQX）的躺倒自复活三段：
        *   DOWN      原作 clips "Down"，27 帧 loop=false，播完进 DownIdle
        *   DOWN_IDLE 原作 clips "DownIdle"，27 帧**循环** —— 投影已经塌缩，
        *             屏幕上只剩底座。plant_visual_advance() 播到末帧会自动
        *             把 kind 归零，所以循环边界由 battle_plants.c 的
        *             plant_update_holo_down() 每圈重挂一次，不新增状态页。
        *   UP        原作 clips "Up"，27 帧 loop=false，播完满血复活。
        * 三条页与 Idle 同画布（128x115，官方 142x128），切换时不会缩放跳变。 */
       PLANT_VISUAL_DOWN = 13,
       PLANT_VISUAL_DOWN_IDLE = 14,
       PLANT_VISUAL_UP = 15,
       /* v305 保护伞挡下东西时的 Block 抖动：原作 BlockComponent.OnBlock
        * -> SetAnimation("Block", loop=false, 0.1)，播完 AnimeCompleted 复位。
        * 七株伞（咖啡伞 / 坚果保护伞 / 杨桃保护伞 / 伞叶 / 叶子高坚果 /
        * 火炬保护伞 / 海叶伞）在 pck 里都有这条剪辑，13 帧 @12fps。
        * 贴图由 tools/bake_plant_umbrella_block.py 烘出，与 Idle 同画布。
        * 没有玩法事件（event=0）：挡与不挡在 battle 侧就已经结算完了，
         * 这一条纯粹是「伞被砸了一下」的画面反馈。 */
       PLANT_VISUAL_BLOCK = 16,
       /* v314 精灵小喷菇的「消散」（原作 BeginFadeVanish -> Fade 剪辑一次）。
        * 不复用 FIRE：这株的 FIRE 是**真实的射击页**（Shooting[17-29]，
        * 7.5s 一次的孢子），拿它当消散演出会和真正的开火抢贴图。
        * 页是 48x51（Idle 44x39），几何补偿见 plant_action_geom.h。 */
       PLANT_VISUAL_FADE = 17 };
typedef struct { int kind; float elapsed; } PlantVisualAction;
typedef struct { const char *name, *path; int kind, frames, event; float fps; } PlantActionProfile;
const PlantActionProfile *plant_visual_profile(const char *name, int kind);
/* 原作动画组件倍率（纯表现层，默认 1.0）。只影响画面帧号与动作视觉时长；
 * 表内 fps / frames / event 与玩法事件时刻 event/fps 都不参与倍率换算。 */
float plant_anim_idle_scale(const char *name);
float plant_anim_action_scale(const char *name);
/* idle_time：动作播完把它归零，让待机从循环边界重新起播，
 * 避免切回待机时落在随机相位上。传 NULL 表示不管理。 */
void plant_visual_advance(PlantVisualAction *state, const char *name, float dt, float *idle_time);
void plant_visual_prepare(PlantVisualAction *state, const char *name, int kind, float remaining);
void plant_visual_cancel_pending(PlantVisualAction *state, const char *name, int kind);
#endif
