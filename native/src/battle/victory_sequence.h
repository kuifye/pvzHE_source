#ifndef VICTORY_SEQUENCE_H
#define VICTORY_SEQUENCE_H
#define VICTORY_MOWER_DELAY 2.0f
#define VICTORY_INTERVAL 0.4f
#define VICTORY_FLIGHT 0.8f
#define VICTORY_FADE_AT 4.0f
#define VICTORY_DURATION 6.0f
#define VICTORY_MOWER_VALUE 10
#define VICTORY_BAG_VALUE 50
#define VICTORY_REWARD_W 90.0f
#define VICTORY_REWARD_H 120.0f
#define VICTORY_EXTRA_MAX 3
typedef struct { unsigned available,launched,credited; int kind,collected,bag_credited;
                  float collect_time,spawn_x,spawn_y; char plant[64];
                  /* v286：本关还发了别的卡时，掉落的那张背后要露出几张卡边，
                   * 让玩家一眼看出「这一关给了好几张」。只存要额外画出来的
                   * 那几张（最多 VICTORY_EXTRA_MAX，不含 plant 本体）。 */
                  char extra[VICTORY_EXTRA_MAX][64]; int extra_count; } VictorySequence;
/* v201：@PAPERn 纸条奖励走同一条掉落物动画，只把场上那张卡换成
 * ZombieNoteSmall —— 不改闪烁 / 箭头 / 位移 / 缩放 / 白屏任何时序。 */
enum { VICTORY_CARD=1, VICTORY_BAG=2, VICTORY_DIAMOND=3, VICTORY_NOTE=4, VICTORY_CARKEY=5, VICTORY_SILVER_SUNFLOWER=6 };
void victory_start(VictorySequence *v,unsigned mower_mask,int rows,const char *reward_plant,float x,float y);
/* v286：本关除主卡外还发了哪些植物（按奖励顺序）。只在 kind==VICTORY_CARD
 * 时生效；重复项 / 与主卡相同的跳过，最多留 VICTORY_EXTRA_MAX 张。 */
void victory_set_extra(VictorySequence *v,const char *const *plants,int count);

/* v227：点击钱袋时从袋口喷出的金币。
 * 逆向依据（杂交版 TowerDefenseAwardPurse.cs::CreateCoin）：钱袋按 num 分档
 * 一枚枚生成 COIN_GOLD/SILVER/DIAMOND，每枚
 *   FallingObjectItemCreate(COIN_GOLD, purseGlobalPos - (0,40), 120.0,
 *                           Vector2(RandRange(-100,100), -400f), 980.0)
 * 即「钱袋上方 40px 起抛、水平随机 ±100、竖直 -400、重力 980」，每 0.1 秒
 * 一枚，1.0 秒后 moveComponent.MoveClear()（停止抛物），1.5 秒后 Collection()
 * （飞向钱袋入账，也就是移植里 Coin.flying=1 那 1 秒 cubic ease-out）。
 * 原作**没有**「散开多少度」这个参数 —— ±100 对 -400 只有约 ±14°，远小于
 * 用户要的 130°。故这里按用户口径显式给出扇形总角，其余时序沿用原作。 */
#define VICTORY_BAG_COIN_COUNT  5      /* 钱袋固定喷 5 枚（原版 250 = 5×50） */
#define VICTORY_BAG_SPREAD_DEG  130.0f /* 扇形总角，以「正上方」为中轴 */
#define VICTORY_BAG_COIN_R      96.0f  /* 散开半径（屏幕像素） */
#define VICTORY_BAG_COIN_RISE   36.0f  /* 起点在钱袋中心上方多少（原作 40） */
#define VICTORY_BAG_SPREAD_T    0.45f  /* 散开用时 */
#define VICTORY_BAG_HOLD_T      0.30f  /* 散开后停顿：扇形要停够 0.3s 才看得清 */
#define VICTORY_BAG_RETURN_T    1.00f  /* 飞回钱袋，与 Coin.flying 同值同曲线 */

/* v228：钱袋的 50 元改成「5 枚金币全部飞回袋口」才入账。
 * 原作是点击后 1.5 秒 Collection() 才 AddCoin（见上），移植里扇形总长
 * VICTORY_BAG_TOTAL_T = 0.45+0.30+1.00 = 1.75s，金币恰在这一刻从屏幕上
 * 消失，入账就卡同一帧 —— HUD 的钱数在币进袋的瞬间才跳，点击那一刻只是
 * 启动动画（victory_collect 返回值恒 0）。1.75s 远早于 VICTORY_DURATION
 * = 6s 的收尾，不会漏结算。
 * 注：这个时间点只是「扇形的实际总时长」，不是对原作 1.5s 的改写 ——
 * 原作的 1.5s 里包含 0.45 的散开 + 停顿，剩下的回飞本来就是 1 秒。 */
#define VICTORY_BAG_TOTAL_T (VICTORY_BAG_SPREAD_T+VICTORY_BAG_HOLD_T+VICTORY_BAG_RETURN_T)

/* 第 i 枚金币此刻的屏幕坐标。返回 0 = 这一帧不该画（未拾取 / 已飞完）。
 * 位置完全由 time-collect_time 解析算出，不占 Game 字段、不进存档。
 * end_x/end_y 是回飞终点：v234 起传屏幕下方的钱袋 UI（COIN_HUD_TARGET_X/Y
 * = 554,524），与普通拾取同一个落点，不再飞回钱袋本体。
 * radius 是散开半径：调用方按可用屏幕空间收一下（钱袋出现在最后一只僵尸
 * 倒下的位置 x 80..880 / y 90..450，贴边时 96px 的扇形会飞出屏幕 ——
 * 贴着上边界时中间那枚能飞到 y=-42），这里只负责按它算位置。 */
int victory_bag_coin(const VictorySequence *v,float time,int i,
                     float end_x,float end_y,float radius,float *x,float *y);
int victory_collect(VictorySequence *v,float time);
/* v228：钱袋入账。返回 0 = 还没到（或已入过 / 不是钱袋）。
 * 条件：kind==VICTORY_BAG && 已点击 && time-collect_time >= VICTORY_BAG_TOTAL_T。
 * 内部置一次性标记，同一局只返回一次 VICTORY_BAG_VALUE。 */
int victory_bag_credit(VictorySequence *v,float time);
int victory_update(VictorySequence *v,float time,int rows,unsigned *newly_launched);
float victory_launch_time(const VictorySequence *v,int row,int rows);
#endif
