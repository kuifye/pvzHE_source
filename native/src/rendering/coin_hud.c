#include "asset_path.h"
/* coin_hud.c —— 钱袋 HUD：图标 + "$千分位"余额 + 收入触发显示（v118）
 *
 * 只负责「显示」与「显示时机」。金币到账仍走原有账本
 * （战斗 coin_balance/coin_credit → app.coins，禅境 zen.earned_coins），
 * 飞行实体与延迟入账在 battle_world.c / battle_actions.c，见 coin_hud.h。
 *
 * 显示判定放在 coin_hud_update()，由 app_update() 每帧传入当前余额：
 *   1) income_pending（钱币已点击、正在飞向钱袋）→ 立刻显示「已有的钱」；
 *   2) balance 比上一帧增加（到账 / 胜利 / 禅境产币等收入）→ 刷新显示；
 *   3) 5 秒不透明 → 按 5/s 的 Lerp 淡出；
 *   4) 商店（v120）：app 每帧按 scene 开常驻，钱袋挪到右边距 93px 处并永不淡出，
 *      离开商店按原作 StartHide() 语义把计时归零、接着淡出。
 *
 * v119：显示 / 淡出 / 飞行时长全部对齐杂交版反编译源码，见 coin_hud.h
 * 的数值依据表（CoinBank.cs、TowerDefenseCoinBase.cs）。原先「5s 后硬切隐藏」
 * 与「0.25s 飞行」都不是原作行为。
 */
#include <stdio.h>
#include <string.h>

#include <vita2d.h>
#include "render.h"
#include "coin_hud.h"

static vita2d_texture *s_bank_tex;
static int s_attempted;
static float s_show_timer;
static float s_alpha;          /* 0..1；5s 满显，之后按原作 Lerp 淡出 */
static int s_persistent;
static int s_prev_pending;     /* income_pending 上一帧的值（取上升沿） */
static float s_flight_grace;   /* 飞行收入到账的宽限窗，窗内余额增长不刷新计时 */
static int64_t s_last_balance;
static int s_have_last;
static int s_enabled = 1;      /* v141：当前场景是否允许显示钱袋 */

static vita2d_texture *bank_texture(void) {
	if (!s_attempted) {
		s_attempted = 1;
		s_bank_tex = asset_load_png(COIN_HUD_ASSET);
	}
	return s_bank_tex;
}

void coin_hud_init(void) {
	s_show_timer = 0.0f;
	s_alpha = 0.0f;
	s_persistent = 0;
	s_prev_pending = 0;
	s_flight_grace = 0.0f;
	s_have_last = 0;
	s_last_balance = 0;
	s_enabled = 1;
}

void coin_hud_show(void) {
	s_show_timer = COIN_HUD_SHOW_SEC;   /* CoinBank.cs:192 */
	s_alpha = 1.0f;
}

/* 商店常驻：进 / 出商店各调一次即可；app 每帧按 app.scene 驱动，
 * 因此这里必须幂等——否则每帧都会把 5s 计时重新拉满，离开商店后还会
 * 白亮 5 秒（原作 Shop.cs:398 → CoinBank.cs:202 StartHide() 是 timer=0）。 */
void coin_hud_set_persistent(int on) {
	on = on ? 1 : 0;
	if (s_persistent == on) return;
	s_persistent = on;
	if (on) {
		/* CoinBank.cs:188/189/197 —— 挪位置、Modulate.a=1、停掉淡出。 */
		s_alpha = 1.0f;
		s_show_timer = COIN_HUD_SHOW_SEC;
		s_flight_grace = 0.0f;
	} else {
		/* CoinBank.cs:202 StartHide()：计时归零，alpha 保持 1 由下一帧 Lerp。 */
		s_show_timer = 0.0f;
	}
}

/* v141：场景启用开关。关掉的那一刻立刻把显示状态清干净 —— 结算奖励页
 * （「下一关」按钮那页）如果还挂着战斗里那 5 秒，玩家一路点过去，钱袋
 * 会在完全没有收入提示的页面上抢戏（用户 2026-11-08 反馈）。 */
void coin_hud_set_enabled(int on) {
	on = on ? 1 : 0;
	if (s_enabled == on) return;
	s_enabled = on;
	if (!on) {
		s_show_timer = 0.0f;
		s_alpha = 0.0f;
		s_flight_grace = 0.0f;
	}
}

int coin_hud_visible(void) {
	return s_enabled && (s_persistent || s_alpha > COIN_HUD_HIDE_ALPHA_MIN);
}

float coin_hud_alpha(void) { return s_persistent ? 1.0f : s_alpha; }

/* 两种布局共用同一套绘制，只换原点 x。飞行目标 (554,524) 是战斗专用，
 * 商店没有实体掉币，不随布局移动。 */
static float hud_left(void) {
	return s_persistent ? COIN_HUD_SHOP_LEFT : COIN_HUD_LEFT;
}

float coin_hud_left(void) { return hud_left(); }

void coin_hud_update(float dt, int64_t balance, int income_pending) {
	/* v141：非收入场景（结算奖励页 / 选关 / 主菜单）里不显示也不计时。
	 * 余额基线照样同步，免得回到战斗时拿旧余额比出一次假收入。 */
	if (!s_enabled) {
		s_show_timer = 0.0f;
		s_alpha = 0.0f;
		s_flight_grace = 0.0f;
		s_prev_pending = income_pending ? 1 : 0;
		s_last_balance = balance;
		s_have_last = 1;
		return;
	}
	/* 点击拾取的瞬间钱还在飞，账户没变：先把钱袋亮出来，显示已有余额。
	 * 原作 TowerDefenseCoinBase.Collection():488 只在点击那一刻调一次
	 * ShowCoinBank()；income_pending 是每帧状态，这里取上升沿，否则飞行的
	 * 1 秒里会不停把 5s 计时重置。 */
	int rising = income_pending && !s_prev_pending;
	if (rising) {
		coin_hud_show();
		/* 飞行最多 1s，再留 0.5s 给跨帧结算；窗内那次余额增长就是这枚币到账。 */
		s_flight_grace = COIN_HUD_FLY_SEC + 0.5f;
	}
	/* 原作 AddCoin()（:569 → CoinDropItemHandler.cs:26）只改 num，不重置
	 * timer；因此刚飞到的那枚币带来的余额增长要吞掉，否则钱袋会多亮 1 秒。
	 * 其它收入（胜利结算 / 禅境产币 / 商店找零）落地即刷新 5s。 */
	if (s_have_last && balance > s_last_balance) {
		if (s_flight_grace > 0.0f) s_flight_grace = 0.0f;
		else coin_hud_show();
	}
	s_prev_pending = income_pending ? 1 : 0;
	s_last_balance = balance;
	s_have_last = 1;
	if (s_flight_grace > 0.0f) {
		s_flight_grace -= dt;
		if (s_flight_grace < 0.0f) s_flight_grace = 0.0f;
	}
	if (s_persistent) { s_alpha = 1.0f; return; }
	if (s_show_timer > 0.0f) {
		s_show_timer -= dt;
		if (s_show_timer < 0.0f) s_show_timer = 0.0f;
		s_alpha = 1.0f;
		return;
	}
	/* CoinBank.cs:164 —— Mathf.Lerp(alpha, 0, 5.0*delta)，即指数衰减；
	 * 60Hz 下约 1.3s 降到 0.001（:57 的阈值）后彻底停止绘制。 */
	if (s_alpha > 0.0f) {
		float k = COIN_HUD_HIDE_LERP * dt;
		if (k > 1.0f) k = 1.0f;
		s_alpha -= s_alpha * k;
		if (s_alpha <= COIN_HUD_HIDE_ALPHA_MIN) s_alpha = 0.0f;
	}
}

/* "$" + 十进制千分位。余额为负时按 0 处理（商店不会出现负余额）。 */
void coin_hud_format(char *buf, size_t cap, int64_t value) {
	char digits[32], out[48];
	if (!buf || cap == 0) return;
	if (value < 0) value = 0;
	snprintf(digits, sizeof(digits), "%lld", (long long)value);
	int n = (int)strlen(digits), k = 0;
	out[k++] = '$';
	for (int i = 0; i < n && k < (int)sizeof(out) - 1; i++) {
		if (i > 0 && (n - i) % 3 == 0 && k < (int)sizeof(out) - 1) out[k++] = ',';
		out[k++] = digits[i];
	}
	out[k] = '\0';
	snprintf(buf, cap, "%s", out);
}

void coin_hud_draw(int64_t balance) {
	if (!coin_hud_visible()) return;
	char buf[48];
	/* CoinBank.cs 用 Modulate.a 统一淡出整个节点（横幅 + 数字），这里同理。 */
	int a = (int)(255.0f * coin_hud_alpha());
	if (a < 0) a = 0;
	if (a > 255) a = 255;
	float left = hud_left();
	vita2d_texture *tex = bank_texture();
	if (tex) {
		float w = (float)vita2d_texture_get_width(tex);
		float h = (float)vita2d_texture_get_height(tex);
		float sc = COIN_HUD_HEIGHT / (h > 0.0f ? h : COIN_HUD_ASSET_HEIGHT);
		vita2d_draw_texture_tint_part_scale(tex, left, COIN_HUD_TOP,
			0.0f, 0.0f, w, h, sc, sc, RGBA8(255, 255, 255, a));
	} else {
		/* 贴图缺失兜底：棕色横条，数字照样可读。 */
		vita2d_draw_rectangle(left, COIN_HUD_TOP,
			COIN_HUD_DRAW_WIDTH, COIN_HUD_HEIGHT, RGBA8(156, 66, 19, a));
	}
	coin_hud_format(buf, sizeof(buf), balance);
	/* 无描边：单次 draw_text，默认字体，字高 21px（px*7）。 */
	draw_text(left + COIN_HUD_TEXT_DX, COIN_HUD_TEXT_TOP, COIN_HUD_TEXT_PX,
		RGBA8(COIN_HUD_TEXT_R, COIN_HUD_TEXT_G, COIN_HUD_TEXT_B, a), buf);
}
