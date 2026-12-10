/* coin_art.h —— v121 掉落钱币的原版贴图绘制 / v133 补上原作动画
 *
 * 素材：原版 PvZ1 reanim 分件，权威源在 assets-src/coin_parts/（入库），
 * 由 native/CMakeLists.txt 逐条 FILE 打进 app0:assets/game/coin_parts/。
 * 杂交版 pck 的 Asset/Anime/Effect/Coin/{Gold,Silver,Diamond}/*.tscn 的
 * MediaReplace 点名引用的就是这几张同名 PNG，也就是说杂交版掉币直接沿用
 * 原版 PvZ1 素材，这里没有重画任何东西。
 *
 * v133 动画（数值全部来自 pck 的 .godot/exported/adobe_animate/.../Coin/*.res）：
 *   金币 CoinGold.res   Idle=[0,40]   41 帧，三层 x 缩放 = 硬币绕竖轴翻转
 *   银币 CoinSilver.res Idle=[0,40]   41 帧，同款翻转（曲线更对称）
 *   钻石 Diamond.res    Idle=[0,102] 103 帧，shine1..5 多层叠加交叉淡化
 *   三者 frameRate=60 / frameScale=2 → 按 30fps 播放（frameScale 理解为
 *   每个动画帧持续的 60Hz tick 数；这是移植侧的推断，原作未明写 fps）。
 *
 * 分层顺序按 .tscn 的 AnimeClips 层名 black / face / glow：
 *   金币 = CoinGlow + coin_black_gold + coin_gold_dollar
 *   银币 = CoinGlow + coin_black      + coin_silver_dollar
 *   钻石 = Diamond  + shine1..shine5（按帧表 alpha）
 *
 * v228：补上原作的两层细节 —— CoinGlow 按 1.181 倍画、不再打 55% 折扣
 * （辉光要能看出币外一圈淡黄柔光）；翻转过中线那几帧不再"凭空消失"，
 * 改成整枚币只画一条 4px 宽的竖直断面（coin_gold2 / coin_silver2）。
 * 暗面（coin_black_gold / coin_black）是硬币侧转时露出的厚度，所以
 *   1) 高度撑到和该币的币面一样高（素材只有 40px，金币面是 45px）；
 *   2) 只画靠近观察者那一侧：前半圈（f0..f20）画中心以右，过中线之后
 *      画中心以左。两边都画等于把整枚币涂暗，看着像被压扁而不是转过去。
 *
 * 相位不再用 Coin.life（那是递减的存活倒计时，飞行分支不推进，会让
 * 点击后飞向钱袋的那 1 秒冻结、落地后还倒着放）。改由主循环每帧调
 * coin_art_advance(dt) 推进一个全局单调时钟，飞行途中也照常转/闪。
 *
 * v234：钻石补常亮底辉光（2.3 倍 + 呼吸），并把 CoinGlow 单独开放成
 *   coin_art_glow()，给巧克力 / 禅境礼盒这两类非货币掉落物共用。
 *   CoinGlow 单层 alpha 上限只有 125，故 coin_art_glow 内部叠两层，
 *   否则叠在亮绿草坪上根本看不出来（详见 .c 里的注释）。
 */
#ifndef COIN_ART_H
#define COIN_ART_H

#define COIN_ART_GOLD       0
#define COIN_ART_SILVER     1
#define COIN_ART_DIAMOND    2

#define COIN_ART_ANIM_FPS          30.0f
#define COIN_ART_COIN_FRAMES       41
#define COIN_ART_DIAMOND_FRAMES   103
#define COIN_ART_SHINE_FRAMES       5

/* v228：辉光与厚度的两个观感参数，都在这里调。
 *
 * COIN_ART_GLOW_SCALE —— 原作 .tscn 里 Glow 节点 scale=(1.181,1.181)，
 *   80x80 的 CoinGlow.png 实际占 94.5px，比 45px 的币面大一圈。v133 按
 *   1.0 画（和币面一样大），辉光被压在币底下，外面几乎看不到。
 *   v235 按维护者口径再放大到 1.28（约 102px），并叠一层内圈，见下面
 *   COIN_ART_GLOW_INNER_*。
 * COIN_ART_SPIN_SX —— 币面横向缩放低于它的帧，辉光 / 暗面 / 币面三层全不画，
 *   整枚币只剩一条竖直断面。断面宽度恒为素材原宽 4px * scale（不跟币面
 *   一起压扁），高度取该币币面贴图的高度 * scale —— 素材 coin_gold2 只有
 *   41px、比 45px 的金币面矮一截，按原高画会在币上下各留一条缝，看着像
 *   "币下面叠了块小黄片"，所以纵向按币面撑满。
 *   face 表过中线是 f18=0.117 / f19=0.062 / f20=0.007 / f21=0.057 /
 *   f22=0.106；取 0.18 另外括住 f17=0.173 / f23=0.156，共 7 帧
 *   （30fps 下约 0.23 秒）只看得见那条边。
 *   （暗面 f20 还有 0.226*45≈10px，留着会像"币还没完全侧过去"，所以一起不画。）
 */
#define COIN_ART_GLOW_SCALE   1.28f
#define COIN_ART_SPIN_SX      0.18f

/* v235：金币/银币的辉光再补一层内圈。
 * 用户口径「金币的辉光再稍微明显一点点」：只放大外圈会让光晕边缘更散、
 * 中心仍是空的，叠一层 0.82 倍直径、45% alpha 的内圈，币周围才有"贴着
 * 币面的一圈亮边 + 外面一层柔光"的层次。两枚币共用同一份参数。 */
#define COIN_ART_GLOW_INNER_SCALE  0.82f
#define COIN_ART_GLOW_INNER_ALPHA  0.50f

/* v235：所有掉落物辉光的轻微闪烁。
 * 两个不通约频率（1.6Hz / 4.3Hz）叠加，避免出现肉眼能数出来的正弦周期；
 * 幅度只有 15%（乘子 0.85~1.00），是"这件东西还在发光"的呼吸感，
 * 而不是接触不良式的闪断。钻石自己的 COIN_ART_DIAMOND_PULSE 仍然独立
 * 叠加在上面（呼吸 + 微闪，幅度叠加后依旧不会闪瞎）。 */
#define COIN_ART_GLOW_FLICKER_AMP  0.15f

/* v234：钻石的底辉光。
 * 钻石原本只有 shine1..5 那几层闪光，没有常亮的柔光 —— 和币摆在一起
 * 显得"干"。这里复用同一张 CoinGlow.png，按 COIN_ART_DIAMOND_GLOW 倍
 * 于钻石贴图宽绘制（比币的 1.181 大得多），再叠一个慢速呼吸脉动
 * COIN_ART_DIAMOND_PULSE，让它在场上比金币更醒目。 */
#define COIN_ART_DIAMOND_GLOW   2.30f
#define COIN_ART_DIAMOND_PULSE  0.22f

/* 三类基础贴图是否都加载成功（供诊断 / 回归用）。 */
int coin_art_ready(void);

/* 每帧由 app_update() 推进一次；返回可直接传给 coin_art_draw 的动画秒数。 */
void coin_art_advance(float dt);
float coin_art_time(void);

/* 返回 1 = 已用真贴图绘制，调用方不再画几何占位；0 = 缺贴图，应回退。
 * cx/cy 是屏幕坐标的钱币中心；scale 传 WORLD_SCALE；
 * alpha 0..1 统一控制整枚币的淡出；phase 是单调递增的动画秒数，
 * 正式运行时传 coin_art_time()，保留形参让 host 探针能精确指定任意帧。 */
int coin_art_draw(int kind, float cx, float cy, float scale, float alpha, float phase);

/* v234：通用地面掉落物辉光。
 * 战场上的巧克力、禅境盆栽礼盒不是币，走不到 coin_art_draw 的三层分件
 * 链路，但同样需要"地上一件会发光的东西"的辨识度。这里把 CoinGlow.png
 * 单独开放出来：直径按屏幕像素给（caller 按自己的贴图尺寸算），
 * alpha 0..1，返回 1 = 已画、0 = 贴图缺失（调用方忽略即可）。
 * 贴图本身满 alpha 只有 125，所以 size 给大一点才有观感。 */
int coin_art_glow(float cx, float cy, float diameter_px, float alpha);

/* 诊断 / 回归用：当前 phase 落在钻石的哪一帧，以及该帧某层 shine 的 alpha。 */
int coin_art_diamond_frame(float phase);
int coin_art_shine_alpha(int frame, int layer);

#endif
