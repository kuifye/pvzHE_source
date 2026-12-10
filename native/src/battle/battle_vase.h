/* battle_vase.h —— v165「砸罐子 / 破罐者」玩法
 *
 * 逆向依据
 *   Prefab/TowerDefense/GameMode/…/TowerDefenseBattleProcessVase.cs
 *     GameInit()   —— 按 VaseManager.Vase[] 铺罐；Shuffle=true 时把
 *                     「格位 / 罐壳类型 / 罐内容」三个列表各自独立洗牌，
 *                     再按内容类型挑罐壳（内容类型优先，其次 Normal）。
 *     CheckFinal() —— 罐子数量为 0 且场上无可算作目标的僵尸才通关。
 *     Finish()     —— 通关时把植物阵营的角色清掉（本移植只在 ST_WIN 后
 *                     照常保留，与普通关一致，见文档「已知差异」）。
 *     GameFail()   —— 僵尸进房即失败，走通用 GameFail，无特殊逻辑。
 *   Asset/Anime/Character/Vase/…/TowerDefenseVase.cs
 *     HandleVasePressed()    —— 点罐播 "Swing"，锤子 SetAnimation("OpenPot")
 *     HammerAnimeCompleted() —— OpenPot 播完 → Destroy()（内容在
 *                               VaseContentComponent 里落地）
 *   Asset/Anime/Character/Vase/…/VaseContentComponent.cs
 *     CreatePacketContent()     —— 植物内容：生成一张「只能用一次」的
 *                                  TowerDefenseInGamePacketShow（免费、不显示费用）
 *     CreateCharacterContentAsync() —— 僵尸内容：原地 Plant(z) 并 wakeUp
 *
 * 数据表：orig/td_vase_levels.h（tools/gen_vase_levels.py 从 pck 生成）
 * 美术：`vase_art_catalog.h`（tools/bake_vase_art.py 从 pck 图集烘焙）
 */
#ifndef BATTLE_VASE_H
#define BATTLE_VASE_H
#include "battle_internal.h"
#include "orig/td_level.h"
#include "orig/td_vase_levels.h"

/* 原作 OpenPot 36 帧 @60fps ≈ 0.6s（Hammer.res frameRate=60）。
 * v270：用户要求「砸开更快、动画也快 50%」——时长 0.60 → 0.40s，
 * 同时把取帧帧率（vase_art_catalog.h 的 VASE_HAMMER_FPS）60 → 90，
 * 36 帧 / 90fps = 0.4s 正好整段播完，不会出现只播前 2/3 就砸开的半截动作。 */
#define VASE_HAMMER_SEC 0.40f

/* ---------------- v196 罐子的舞台几何（渲染 / 命中 / 锤子单一来源）----------------
 *
 * 原作 Lawn/GridItem.cpp:300 GridItem::DrawScaryPot()
 *     aXPos = mBoard->GridToPixelX(gridX, gridY) - 5      // 格**左上角** x，再 -5
 *     aYPos = mBoard->GridToPixelY(gridX, gridY) - 15     // 格**左上角** y，再 -15
 *     IMAGE_SCARY_POT 单帧 80x101（catalog 已按 pck 量过）
 *     TodDrawImageCelCenterScaledF(IMAGE_PLANTSHADOW2,
 *                                  aXPos - 5, aYPos + 72, 0, 1.3, 1.3)
 *   → 罐身左上 = 格左上 + (-5, -15)，底边落在「格顶 + 86」，
 *     影子是一圈 1.3 倍的椭圆，中心压在罐底上方约 14 世界单位处。
 *
 * 旧实现把**贴图底边**贴到 cell_bottom()：
 *   前院夜间格高 101 → 罐子被拉满整格、顶部顶进上一行 6+ 像素；
 *   后院格高 87.2   → 罐子被抬到格子底沿之上 14 像素（悬空）；
 *   屋顶格高 82     → 罐底沉到格子下沿以外。
 * 也就是「同一个罐子在每张地图上位置都不一样」（前院夜间 / 后院 / 屋顶各偏
 * 十几像素，方向还不一致）。改成原版「格顶 + 固定偏移」后，任何地图、任何
 * 格高都落在同一位置，并且和植物 / 墓碑共用同一套 W2SX / W2SY / roof_dy 换算。
 *
 * 注意 roof_dy 是**世界单位**，必须在 W2SY 之前加（与墓碑一致），
 * 不能像旧代码那样加在已经换算成屏幕像素的 cell_bottom() 上。 */
#define VASE_ART_LEFT_INSET   5.0f    /* 世界单位 */
#define VASE_ART_TOP_INSET   15.0f    /* 世界单位 */

/* v244：整批罐子右下移（用户实测：所有破罐者小游戏里罐子都偏左上）。
 * 口径是**屏幕像素**（36, 45），所以这里除回 WORLD_SCALE 折成世界单位，
 * 过 W2SX / W2SY 之后落回屏幕正好 36 / 45 像素。
 * 加在世界单位链路上 → 罐身 / 锤子 / 指针命中 / 罐口落地位置
 * （破罐掉出的卡与僵尸）全部同步偏移，不会出现「看着偏了、判定在原处」。
 * v257：VASE_BODY_EXTRA_X 让罐身再右移 6 屏幕像素，仍走同一条链路。 */
#define VASE_BODY_EXTRA_X     6.0f    /* v257：罐身再右移 6 屏幕像素 */
#define VASE_ART_NUDGE_X    ((36.0f + VASE_BODY_EXTRA_X) / WORLD_SCALE)
#define VASE_ART_NUDGE_Y    (45.0f / WORLD_SCALE)   /* 下移 45 屏幕像素 */
/* v257：影子独立位移，相对 v256 的位置左上移 (38,47) 屏幕像素。
 * 影子中心取 vase_pose()，里面已经含 VASE_BODY_EXTRA_X，
 * draw_vase_shadows() 会先扣掉它，影子才不会被罐身带着跑。
 * v270：影子再右移 7 屏幕像素（-38 → -31）。只动这里 —— 罐身走的是
 * VASE_ART_NUDGE_X 那条链路，所以罐体、命中框、锤子像素一格都不动。 */
#define VASE_SHADOW_NUDGE_X  (-31.0f)
#define VASE_SHADOW_NUDGE_Y  (-47.0f)
/* 影子：原版 IMAGE_PLANTSHADOW2 @1.3；本工程复用 S_CHAR_SHADOW 椭圆，
 * 用植物那条影子基线（battle_shadow.h 的 CHAR_SHADOW_PLANT_DY）再抬到罐底。 */
#define VASE_SHADOW_SCALE     1.30f
#define VASE_SHADOW_LIFT_W    2.0f    /* 罐底再往上抬多少世界单位 */

typedef struct {
	float x, y;      /* 罐身左上角（屏幕坐标） */
	float w, h;      /* 缩放后的罐身尺寸（屏幕像素） */
} VasePose;

/* 该罐子的屏幕矩形。渲染、指针命中、锤子锚点全部调这一个函数，
 * 三处坐标不可能再漂移。
 * 实现放在 battle_vase.c：罐身画布尺寸来自 vase_art_catalog.h，
 * 那个头里有一张 static 表，不能拖进每个 TU（会重复实例化）。 */
void vase_pose(const Game *world, const Vase *v, VasePose *out);

/* 砸开时往场上丢东西用的回调。移植版的僵尸生成是 battle.c 里的 static
 * spawn_zombie()，所以从调用方传进来，模块本身不依赖波次结构。 */
typedef struct {
	int (*spawn_zombie)(int type, int row, float x);
} VaseEffects;

/* 关卡名 -> 关卡数据（VASE_LEVELS 里按 name 精确匹配）。查不到返回 0。 */
const VaseLevelData *vase_level(const char *name);
/* 关卡名 -> 下标（找不到 -1），供 app 侧映射 tab 索引。 */
int vase_level_index(const char *name);
/* 这个关卡名是不是砸罐子关（FinishMethod=VASE 且数据存在）。 */
int vase_is_mode(const char *name);
/* 本关有没有小推车（原作 40 关 MowerUse 全为 false → 恒返回 0）。
 * battle_map 的推车来自地图配置，得按关卡数据压掉。 */
int vase_mower_use(const char *name);

/* 开局铺罐。random 用场景 RNG（battle.c 的 rnd）。 */
void vase_init_level(Game *world, const VaseLevelData *cfg,
                     unsigned int (*random)(void));
/* 该格有没有未砸开的罐子（挡种植用）。 */
int vase_blocks_cell(const Game *world, int row, int col);
/* 该格罐子的下标，没有返回 -1。 */
int vase_index_at(const Game *world, int row, int col);
/* v198：在指定格放一个罐子（罐子僵尸的亡语用）。
 * shell 取 VASE_SHELL_*，packet 编码同 Vase.packet（>0 植物 / <0 僵尸 / 0 空）。
 * 同格已有罐子 / 池满 / 越界都静默失败，返回 1 表示真的放上了。 */
int battle_vase_place(Game *world, int row, int col, int shell, int packet);
/* 点罐子起锤：返回 1 = 这一下被罐子消费（正在挥锤时再点无效）。 */
int vase_try_break(Game *world, int row, int col);
/* 指针命中：按罐身可见矩形找罐子并起锤，返回 1 = 被罐子消费。
 * draw_vases() 把罐身底边贴 cell_bottom(row)，罐顶会略微伸进上一行；
 * 只按 grid_cell_at_screen() 的格子查会点空，指针路径改走这个。 */
int vase_hit_pixel(Game *world, float sx, float sy);
/* 每帧推锤子动画，播完砸开并落地内容。 */
void vase_tick(Game *world, float dt, const VaseEffects *fx);
/* 场上还剩几个没砸开的罐子。 */
int vase_remaining(const Game *world);
/* 通关判定：罐子全砸开 且 场上没有活着的僵尸。 */
int vase_win(const Game *world);

/* ---- v287 原版「破罐者·无尽」(GAMEMODE_SCARY_POTTER_ENDLESS) ----
 * 清完一轮不判胜，原地换一阵继续打（对标原版 PuzzlePhaseComplete() ->
 * Board::FadeOutLevel() -> InitLevel() 重新 ScaryPotterPopulate()）。
 * vase_stage 每轮 +1；stage>=80 时 8 个普通僵尸罐全变成巨人罐。
 * 第一轮清掉只记一次通关徽章，之后没有终局。 */
int  vase_endless(const Game *world);
void vase_next_stage(Game *world);
int  battle_vase_take_first_clear(void);
/* 正在挥锤的罐子（渲染锤子动画用），没有返回 0。 */
const Vase *vase_swinging(const Game *world);

#endif /* BATTLE_VASE_H */
