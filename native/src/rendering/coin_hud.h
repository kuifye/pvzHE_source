/* coin_hud.h —— 金币收集系统的「钱袋 HUD」（v118 第一种情况 + v120 商店常驻）
 *
 * 维护者给的规格（2026-11-06 23:3x），全部按屏幕像素 960x544：
 *   - 图标左下角贴屏幕下底面，x 距左边缘 524，显示高 37；
 *     素材 coin_bank.png 是 307x72 的 2x 高清图，等比缩放到高 37 后宽约 158，
 *     钱袋图案正好占左侧约 46px。
 *   - 以图标左下角为原点（右为 +x、上为 +y），(46,17) 处向右左对齐显示数字。
 *     17 是数字区域的垂直中心锚点：字高 21、下缘距底 6 → 中心 6+10.5=16.5≈17。
 *   - 数字 = "$" + 十进制千分位；色 r183 g255 b95；无描边；默认字体；
 *     render.c 的 draw_text() 以 px*7 为字高，故 21px 对应 px=3.0。
 *   - 拾取的钱币飞向屏幕坐标 (554,524)（屏幕左上角为原点、y 向下），
 *     即钱袋图案内部；到达才入账。
 *
 * 本头文件刻意不 include vita2d.h：battle_world.c 也要拿飞行目标常量，
 * 而 host 探针只链 battle_world.c，不能把 GPU 头拖进来。
 */
#ifndef COIN_HUD_H
#define COIN_HUD_H

#include <stddef.h>
#include <stdint.h>

/* ---- 图标几何 ---- */
#define COIN_HUD_SCREEN_W        960.0f
#define COIN_HUD_SCREEN_H        544.0f
#define COIN_HUD_LEFT            524.0f   /* 图标左下角距屏幕左边缘 */
#define COIN_HUD_HEIGHT           37.0f   /* 图标显示高度 */
#define COIN_HUD_BOTTOM          COIN_HUD_SCREEN_H
#define COIN_HUD_TOP             (COIN_HUD_BOTTOM - COIN_HUD_HEIGHT)
#define COIN_HUD_ASSET_WIDTH     307.0f   /* 源图 307x72，等比缩放用 */
#define COIN_HUD_ASSET_HEIGHT     72.0f
#define COIN_HUD_DRAW_WIDTH      (COIN_HUD_ASSET_WIDTH * COIN_HUD_HEIGHT / COIN_HUD_ASSET_HEIGHT)

/* ---- 第二种情况：商店常驻（v120，维护者 2026-11-07 00:4x）----
 * 「还是同一个 UI（钱袋 + 数字），距离右边线 93 像素，依然紧贴下屏幕，
 *  只要在商店界面就始终显示」。这里把 93 解释为整个钱袋横幅的右边缘到
 *  屏幕右边线的距离：960 - 93 - 157.76 ≈ 709.24，数字同步右移 46px。
 *  反编译依据（PVZ_Hybrid/pvz_src_decompiled/pvz_src/）：
 *    Shop.cs:235/487        进入 / 从试玩返回商店：
 *                           ShowCoinBank(new Vector2(900f,557f), still:true)
 *    CoinBank.cs:188/197    Position = pos；still → timer=1e10、关 _PhysicsProcess
 *    Shop.cs:398/483        离开商店：CallDeferred("StartHide")
 *    CoinBank.cs:202        StartHide() → timer=0.0，重新走 Lerp 淡出
 *  原作 x=900 是绝对坐标，本工程 960 宽屏照搬会出屏，故按维护者给的相对
 *  口径（右边距 93）右对齐，而不是硬抄 900。
 */
#define COIN_HUD_SHOP_RIGHT_GAP   93.0f
#define COIN_HUD_SHOP_LEFT        (COIN_HUD_SCREEN_W - COIN_HUD_SHOP_RIGHT_GAP - COIN_HUD_DRAW_WIDTH)

/* ---- 数字几何 / 样式 ---- */
#define COIN_HUD_TEXT_DX            46.0f   /* 相对图标左下角右移 */
#define COIN_HUD_TEXT_CENTER_Y      17.0f   /* 相对图标左下角上移（中心锚点） */
#define COIN_HUD_TEXT_HEIGHT        21.0f
#define COIN_HUD_TEXT_BOTTOM_GAP    6.0f   /* 字体下缘距屏幕底边 */
#define COIN_HUD_TEXT_PX            (COIN_HUD_TEXT_HEIGHT / 7.0f)
#define COIN_HUD_TEXT_TOP           (COIN_HUD_BOTTOM - COIN_HUD_TEXT_BOTTOM_GAP - COIN_HUD_TEXT_HEIGHT)
#define COIN_HUD_TEXT_X             (COIN_HUD_LEFT + COIN_HUD_TEXT_DX)
#define COIN_HUD_TEXT_R            183
#define COIN_HUD_TEXT_G            255
#define COIN_HUD_TEXT_B             95

/* ---- 拾取飞行 / 显示时长（2026-11-07 对齐杂交版反编译源码）----
 * 权威来源：PVZ_Hybrid/pvz_src_decompiled/pvz_src/
 *   CoinBank.cs:192              ShowCoinBank() → timer = 5.0
 *   CoinBank.cs:164/57           5s 后 Mathf.Lerp(alpha,0,5.0*delta)，≤0.001 停
 *   CoinBank.cs:197              still=true（商店）→ timer=1e10 且关掉 process
 *   TowerDefenseCoinBase.cs:488  点击瞬间先 ShowCoinBank()，:569 飞行结束才 AddCoin
 *   TowerDefenseCoinBase.cs:493/494  SetEase(1)=EASE_OUT / SetTrans(7)=TRANS_CUBIC
 *   TowerDefenseCoinBase.cs:504  TweenMethod(0→1, 1.0) → 收集飞行 1.0 秒
 *   TowerDefenseCoinBase.cs:575  到达后 modulate:a→0，0.25 秒淡出再 Destroy
 * 注意：v118 初版把 0.25s 当成飞行时长（照抄 v114 阳光），是错的；
 * 0.25s 在原作里是「入账之后金币本体淡出」的时长。
 */
#define COIN_HUD_TARGET_X         554.0f
#define COIN_HUD_TARGET_Y         524.0f
#define COIN_HUD_FLY_SEC           1.0f   /* TowerDefenseCoinBase.cs:504 */
#define COIN_HUD_FADE_SEC          0.25f  /* 到达后的淡出，:575（不是飞行） */
/* v125：币中心进入钱袋图案这个半径即视为「飞进钱袋」，与入账同帧。
 * cubic ease-out 下币在 t≈0.75 就贴到目标上，若死等 t=1 才 AddCoin，
 * 肉眼看着钱已进袋、数字却还要再等约 0.25s。 */
#define COIN_HUD_ARRIVE_R           6.0f
#define COIN_HUD_SHOW_SEC          5.0f   /* CoinBank.cs:192，每次收入刷新计时 */
#define COIN_HUD_HIDE_LERP         5.0f   /* CoinBank.cs:164 的淡出速率 */
#define COIN_HUD_HIDE_ALPHA_MIN    0.001f /* CoinBank.cs:57 HiddenAlphaThreshold */

#define COIN_HUD_ASSET "app0:assets/game/coin_bank.png"

/* 状态机：balance 是当前账户余额；income_pending 表示本帧已点击拾取、
 * 但钱还在飞（余额尚未到账）。两者任一成立都刷新显示。 */
void coin_hud_init(void);
void coin_hud_update(float dt, int64_t balance, int income_pending);
void coin_hud_draw(int64_t balance);
void coin_hud_show(void);
/* 商店常驻开关 + 布局切换；app 每帧按 app.scene 驱动，函数本身幂等。 */
void coin_hud_set_persistent(int on);
/* v141 场景启用开关：钱袋只属于「有金币收入的场景」（战斗 / 禅境 / 商店）。
 * 奖励结算页（「下一关」按钮那页）、选关、主菜单等由 app 每帧关掉，
 * update 会顺手把 5s 计时与 alpha 一起归零，避免从战斗带进结算页继续亮。
 * 函数幂等；未调用时默认开启，保持 v118~v140 的行为。 */
void coin_hud_set_enabled(int on);
int  coin_hud_visible(void);
float coin_hud_alpha(void);              /* 0..1，供绘制/回归观察淡出进度 */
float coin_hud_left(void);               /* 当前布局的图标左侧 x：524 / 709.24 */
void coin_hud_format(char *buf, size_t cap, int64_t value);

#endif
